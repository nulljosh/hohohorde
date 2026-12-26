/* The iPhone and iPad app: one view, a finger or a game pad, sound, and a buzz when a house lights.
 * `--check` prints the number every app prints. `--finger` plays by touch through the same path as a real finger. `--bot` plays itself, `--wide` starts on its side.
 * `--film` is the App Review film: the first screens by touch, with a dot where the finger is, and then it plays itself. */
#import <UIKit/UIKit.h>
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <GameController/GameController.h>
#include "hohohorde.h"
#include "../check.h"

static BOOL has(const char *a) { return [NSProcessInfo.processInfo.arguments containsObject:@(a)]; }

@interface GameView : UIView { double last, owed; int w, h, s, lit, hp, frames; AudioQueueRef queue; CALayer *pic, *dot; UIImpactFeedbackGenerator *thud; CADisplayLink *link; UITouch *finger; double slowest, began; }
- (void)rest;
- (void)wake;
- (void)point:(CGPoint)p down:(int)down;
@end
static void more_sound(void *u, AudioQueueRef q, AudioQueueBufferRef b) {
    (void)u; b->mAudioDataByteSize = 1024 * 2; hh_sound(b->mAudioData, 1024, 44100); AudioQueueEnqueueBuffer(q, b, 0, NULL);
}
@implementation GameView
- (instancetype)initWithFrame:(CGRect)r {
    self = [super initWithFrame:r];
    self.backgroundColor = UIColor.blackColor; self.isAccessibilityElement = YES; self.accessibilityLabel = @"Ho Ho Horde"; self.accessibilityTraits = UIAccessibilityTraitAllowsDirectInteraction;
    pic = [CALayer layer]; pic.magnificationFilter = kCAFilterNearest; [self.layer addSublayer:pic];
    hh_boot(has("--finger") || has("--film") ? 9 : (unsigned)time(NULL));
    NSData *kept = [NSUserDefaults.standardUserDefaults dataForKey:@"kept"];
    if (kept) hh_load(kept.bytes, (int)kept.length);
    if (has("--bot")) hh_bot(1);
    if (has("--film")) { dot = [CALayer layer]; dot.bounds = CGRectMake(0, 0, 44, 44); dot.cornerRadius = 22; dot.backgroundColor = [UIColor colorWithWhite:1 alpha:0.6].CGColor; dot.hidden = YES; [self.layer addSublayer:dot]; }
    thud = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
    [AVAudioSession.sharedInstance setCategory:AVAudioSessionCategoryAmbient error:nil];      /* the silent switch silences it, and your own music keeps playing */
    AudioStreamBasicDescription f = {44100, kAudioFormatLinearPCM, kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked, 2, 1, 2, 1, 16, 0};
    if (!AudioQueueNewOutput(&f, more_sound, NULL, CFRunLoopGetMain(), kCFRunLoopCommonModes, 0, &queue))
        for (int i = 0; i < 3; i++) { AudioQueueBufferRef b; AudioQueueAllocateBuffer(queue, 2048, &b); more_sound(NULL, queue, b); }
    link = [CADisplayLink displayLinkWithTarget:self selector:@selector(step)]; link.preferredFramesPerSecond = 60; link.paused = YES;
    [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    [NSNotificationCenter.defaultCenter addObserverForName:AVAudioSessionInterruptionNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *n) {
        if ([n.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue] == AVAudioSessionInterruptionTypeEnded && !self->link.paused) [self wake];
    }];
    return self;
}
- (void)rest {                                             /* a call, the home screen: the night waits */
    if (finger) { finger = nil; hh_touch(-99, -99, 0); }
    hh_keys(0); hh_tick(); if (hh_look(HH_SCENE) == HH_PLAY) { hh_keys(HH_B); hh_tick(); hh_keys(0); }
    [self keep]; link.paused = YES; if (queue) AudioQueuePause(queue);
}
- (void)wake { [AVAudioSession.sharedInstance setActive:YES error:nil]; if (queue) AudioQueueStart(queue, NULL); last = CACurrentMediaTime(); link.paused = NO; }
- (void)keep { if (hh_look(HH_SAVE_DIRTY)) { unsigned char b[64]; int n = hh_save(b); [NSUserDefaults.standardUserDefaults setObject:[NSData dataWithBytes:b length:(NSUInteger)n] forKey:@"kept"]; } }
- (void)layoutSubviews {
    double k = self.window.screen.nativeScale ?: UIScreen.mainScreen.nativeScale, pw = self.bounds.size.width * k, ph = self.bounds.size.height * k;
    if (pw < 1 || ph < 1) return;
    BOOL square = MAX(pw, ph) / MIN(pw, ph) < 1.5;          /* an iPad sees a little more of the town than a phone */
    s = MAX(MAX(1, (int)round(pw > ph ? ph / (square ? 320 : 270) : pw / (square ? 290 : 210))), MAX((int)ceil(pw / 640), (int)ceil(ph / 480)));
    w = (int)ceil(pw / s); h = (int)ceil(ph / s); hh_size(w, h);
    UIEdgeInsets i = self.safeAreaInsets; hh_safe((int)(i.top * k / s), (int)(i.bottom * k / s), (int)(i.left * k / s), (int)(i.right * k / s));
    [CATransaction begin]; [CATransaction setDisableActions:YES]; pic.frame = CGRectMake(0, 0, w * s / k, h * s / k); [CATransaction commit];
}
- (void)safeAreaInsetsDidChange { [super safeAreaInsetsDidChange]; [self setNeedsLayout]; }
- (unsigned)pad {
    GCExtendedGamepad *p = GCController.controllers.firstObject.extendedGamepad;
    if (!p) return 0;
    hh_stick((int)(p.leftThumbstick.xAxis.value * 256), (int)(-p.leftThumbstick.yAxis.value * 256));
    return (p.dpad.up.pressed ? HH_UP : 0) | (p.dpad.down.pressed ? HH_DOWN : 0) | (p.dpad.left.pressed ? HH_LEFT : 0) | (p.dpad.right.pressed ? HH_RIGHT : 0) | (p.buttonA.pressed ? HH_A : 0) | (p.buttonMenu.pressed ? HH_B : 0);
}
- (void)step {
    double now = CACurrentMediaTime(); BOOL ran = NO; unsigned pad = [self pad];
    if (!w) { last = now; return; }
    owed = MIN(owed + (now - last) * 60, 5); last = now;
    if (fabs(owed - 1) < 0.1) owed = 1;                     /* a 60 Hz screen gets one tick a frame, never none and then two */
    while (owed >= 1) { hh_keys(pad); hh_tick(); owed--; ran = YES; }
    if (!ran) return;
    CGColorSpaceRef c = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef d = CGDataProviderCreateWithCFData((__bridge CFDataRef)[NSData dataWithBytes:hh_frame() length:(NSUInteger)(w * h * 4)]);
    CGImageRef i = CGImageCreate((size_t)w, (size_t)h, 8, 32, (size_t)w * 4, c, (CGBitmapInfo)kCGImageAlphaNoneSkipLast, d, NULL, false, kCGRenderingIntentDefault);
    [CATransaction begin]; [CATransaction setDisableActions:YES]; pic.contents = (__bridge id)i; [CATransaction commit];
    CGImageRelease(i); CGDataProviderRelease(d); CGColorSpaceRelease(c);
    int l = hh_look(HH_LIT), p = hh_look(HH_HP);
    if (l > lit) [thud impactOccurred]; else if (p < hp - 4) [thud impactOccurredWithIntensity:0.5];
    lit = l; hp = p; [self keep];
    UIApplication.sharedApplication.idleTimerDisabled = hh_look(HH_SCENE) == HH_PLAY || hh_look(HH_SCENE) == HH_GAME;
    double took = CACurrentMediaTime() - now; slowest = MAX(slowest, took); if (!began) began = now;
    if (++frames % 600 == 0) { printf("FRAMES %d in %.1f s, slowest %.1f ms, %d by %d at %d\n", frames, now - began, slowest * 1000, w, h, s); fflush(stdout); slowest = 0; }
}
- (void)point:(CGPoint)p down:(int)down { double k = self.window.screen.nativeScale ?: UIScreen.mainScreen.nativeScale; hh_touch((int)(p.x * k / s), (int)(p.y * k / s), down);
    [CATransaction begin]; [CATransaction setDisableActions:YES]; dot.position = p; dot.hidden = !down; [CATransaction commit]; }
- (void)touchesBegan:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { (void)e; if (finger) return; finger = t.anyObject; [thud prepare]; [self point:[finger locationInView:self] down:1]; }
- (void)touchesMoved:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { (void)e; if (finger && [t containsObject:finger]) [self point:[finger locationInView:self] down:1]; }
- (void)touchesEnded:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { (void)e; if (finger && [t containsObject:finger]) { [self point:[finger locationInView:self] down:0]; finger = nil; } }
- (void)touchesCancelled:(NSSet<UITouch *> *)t withEvent:(UIEvent *)e { [self touchesEnded:t withEvent:e]; }

/* Title, hero, walk, pause, back, then away and home again: each by touch, each looked at.
 * Seconds here are the game's own, 60 ticks each, so a slow machine takes longer instead of looking before the game has moved. */
- (void)at:(int)tick do:(void (^)(void))b {
    if (hh_look(HH_TICKS) >= tick) b();
    else dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 5 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{ [self at:tick do:b]; });
}
- (void)after:(double)sec do:(void (^)(void))b { [self at:hh_look(HH_TICKS) + (int)(sec * 60 + 0.5) do:b]; }
- (void)tap:(CGPoint)p { [self point:p down:1]; [self after:0.08 do:^{ [self point:p down:0]; }]; }
- (void)expect:(int)scene as:(const char *)what { int is = hh_look(HH_SCENE); printf("%s %s (scene %d)\n", is == scene ? "ok" : "FAIL", what, is); fflush(stdout); if (is != scene) exit(1); }
- (void)fingers {
    CGSize z = self.bounds.size; UIEdgeInsets in = self.safeAreaInsets; CGPoint mid = CGPointMake(z.width / 2, z.height * 0.7), pause = CGPointMake(z.width - in.right - 12, in.top + 14);
    [self expect:HH_TITLE as:"opens on the title"]; [self tap:mid];
    [self after:1.2 do:^{ [self expect:HH_PICK as:"a tap opens the heroes"];
        double k = self.window.screen.nativeScale; [self tap:self->w < 330 ? CGPointMake(40, (self->h / 2 - 20) * self->s / k) : CGPointMake((self->w / 2) * self->s / k, (self->h / 2) * self->s / k)]; }];
    [self after:2.4 do:^{ [self expect:HH_PLAY as:"a tap on one starts the night"]; [self point:mid down:1]; [self point:CGPointMake(mid.x + 60, mid.y) down:1]; }];
    [self after:4.4 do:^{ [self expect:HH_PLAY as:"walking with a thumb"]; [self point:CGPointMake(mid.x + 60, mid.y) down:0]; }];
    [self after:4.8 do:^{ [self tap:pause]; }];
    [self after:5.4 do:^{ [self expect:HH_PAUSE as:"the pause button, clear of the notch, pauses"]; [self tap:mid]; }];
    [self after:6.0 do:^{ [self expect:HH_PLAY as:"a tap goes back"]; [self rest]; [self expect:HH_PAUSE as:"leaving the app pauses the night"]; [self wake]; }];
    [self after:6.6 do:^{ [self tap:mid]; }];
    [self after:7.2 do:^{ [self expect:HH_PLAY as:"and it carries on"]; printf("PASS FINGER\n"); exit(0); }];
}
- (CGPoint)hero { double k = self.window.screen.nativeScale; return w < 330 ? CGPointMake(40, (h / 2 - 20) * s / k) : CGPointMake((w / 2) * s / k, (h / 2) * s / k); }
- (void)press:(CGPoint)p { [self point:p down:1]; [self after:0.3 do:^{ [self point:p down:0]; }]; }
- (void)film {
    CGSize z = self.bounds.size; UIEdgeInsets in = self.safeAreaInsets; CGPoint mid = CGPointMake(z.width / 2, z.height * 0.7), pause = CGPointMake(z.width - in.right - 12, in.top + 14);
    [self press:mid];
    [self after:3.5 do:^{ [self expect:HH_PICK as:"film: the heroes"]; [self press:[self hero]]; }];
    [self after:6.5 do:^{ [self expect:HH_PLAY as:"film: the night"]; [self point:mid down:1]; [self point:CGPointMake(mid.x + 60, mid.y) down:1]; }];
    [self after:7.5 do:^{ [self point:CGPointMake(mid.x, mid.y - 60) down:1]; }];     /* pause before the first doorstep: behind a door there is no pausing */
    [self after:8.3 do:^{ [self point:CGPointMake(mid.x, mid.y - 60) down:0]; }];
    [self after:8.6 do:^{ [self press:pause]; }];
    [self after:10.8 do:^{ [self expect:HH_PAUSE as:"film: paused"]; [self press:mid]; }];
    [self after:12 do:^{ [self expect:HH_PLAY as:"film: carries on, by itself from here"]; hh_bot(1); }];
}
@end

@interface Room : UIViewController
@end
@implementation Room
- (void)loadView { self.view = [[GameView alloc] initWithFrame:UIScreen.mainScreen.bounds]; }
- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeAll; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad ? UIInterfaceOrientationMaskAll : UIInterfaceOrientationMaskAllButUpsideDown; }
@end

@interface Scene : UIResponder <UIWindowSceneDelegate>
@property (strong, nonatomic) UIWindow *window;
@end
@implementation Scene
- (void)scene:(UIScene *)sc willConnectToSession:(UISceneSession *)se options:(UISceneConnectionOptions *)o {
    (void)se; (void)o; self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)sc]; self.window.rootViewController = [Room new]; [self.window makeKeyAndVisible];
    if (has("--wide")) if (@available(iOS 16, *)) [(UIWindowScene *)sc requestGeometryUpdateWithPreferences:[[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:UIInterfaceOrientationMaskLandscapeRight] errorHandler:^(NSError *e) { NSLog(@"%@", e); }];
    if (has("--finger")) dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ [(GameView *)self.window.rootViewController.view fingers]; });
    if (has("--film")) dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 4 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ [(GameView *)self.window.rootViewController.view film]; });
}
- (void)sceneDidBecomeActive:(UIScene *)sc { (void)sc; [(GameView *)self.window.rootViewController.view wake]; }
- (void)sceneWillResignActive:(UIScene *)sc { (void)sc; [(GameView *)self.window.rootViewController.view rest]; }
@end

@interface App : UIResponder <UIApplicationDelegate>
@end
@implementation App
- (UISceneConfiguration *)application:(UIApplication *)a configurationForConnectingSceneSession:(UISceneSession *)s options:(UISceneConnectionOptions *)o {
    (void)a; (void)o; UISceneConfiguration *c = [[UISceneConfiguration alloc] initWithName:nil sessionRole:s.role]; c.delegateClass = Scene.class; return c;
}
@end
int main(int c, char **v) {
    for (int i = 1; i < c; i++) if (!strcmp(v[i], "--check")) return self_check();
    @autoreleasepool { return UIApplicationMain(c, v, nil, NSStringFromClass(App.class)); }
}
