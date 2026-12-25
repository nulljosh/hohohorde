/* The Mac app: a window, a game loop, keys, a game pad and sound. `HoHoHorde --check` plays with no window and says PASS. */
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <AudioToolbox/AudioToolbox.h>
#import <GameController/GameController.h>
#include "hohohorde.h"

@interface GameView : NSView { unsigned held, tapped; double last, owed; int w, h; AudioQueueRef queue; }
@end
static void more_sound(void *u, AudioQueueRef q, AudioQueueBufferRef b) {
    (void)u; b->mAudioDataByteSize = 1024 * 2; hh_sound(b->mAudioData, 1024, 44100); AudioQueueEnqueueBuffer(q, b, 0, NULL);
}
@implementation GameView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isFlipped { return YES; }
- (BOOL)wantsUpdateLayer { return YES; }
- (instancetype)initWithFrame:(NSRect)r {
    self = [super initWithFrame:r];
    self.wantsLayer = YES; self.layer.magnificationFilter = kCAFilterNearest; self.layer.backgroundColor = NSColor.blackColor.CGColor;
    hh_boot((unsigned)time(NULL));
    NSData *kept = [NSUserDefaults.standardUserDefaults dataForKey:@"kept"];
    if (kept) hh_load(kept.bytes, (int)kept.length);
    AudioStreamBasicDescription f = {44100, kAudioFormatLinearPCM, kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked, 2, 1, 2, 1, 16, 0};
    if (!AudioQueueNewOutput(&f, more_sound, NULL, CFRunLoopGetMain(), kCFRunLoopCommonModes, 0, &queue)) {
        for (int i = 0; i < 3; i++) { AudioQueueBufferRef b; AudioQueueAllocateBuffer(queue, 2048, &b); more_sound(NULL, queue, b); }
        AudioQueueStart(queue, NULL);
    }
    last = CACurrentMediaTime();
    NSTimer *t = [NSTimer timerWithTimeInterval:1 / 120.0 target:self selector:@selector(step) userInfo:nil repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:t forMode:NSRunLoopCommonModes];
    [NSNotificationCenter.defaultCenter addObserverForName:NSApplicationDidResignActiveNotification object:nil queue:nil usingBlock:^(NSNotification *n) { (void)n; self->held = 0; if (hh_look(HH_SCENE) == HH_PLAY) self->tapped |= HH_B; }];
    return self;
}
- (unsigned)pad {
    GCExtendedGamepad *p = GCController.controllers.firstObject.extendedGamepad;
    if (!p) return 0;
    hh_stick((int)(p.leftThumbstick.xAxis.value * 256), (int)(-p.leftThumbstick.yAxis.value * 256));
    return (p.dpad.up.pressed ? HH_UP : 0) | (p.dpad.down.pressed ? HH_DOWN : 0) | (p.dpad.left.pressed ? HH_LEFT : 0) | (p.dpad.right.pressed ? HH_RIGHT : 0) | (p.buttonA.pressed ? HH_A : 0) | (p.buttonMenu.pressed ? HH_B : 0);
}
- (void)step {
    double now = CACurrentMediaTime(); BOOL ran = NO; unsigned pad = [self pad];
    owed = MIN(owed + (now - last) * 60, 5); last = now;
    while (owed >= 1) { hh_keys(held | tapped | pad); hh_tick(); tapped = 0; owed--; ran = YES; }
    if (!ran) return;
    double k = self.window.backingScaleFactor, pw = self.bounds.size.width * k, ph = self.bounds.size.height * k, s = MAX(MAX(1, round(ph / 270)), MAX(ceil(pw / 640), ceil(ph / 480)));
    w = (int)(pw / s); h = (int)(ph / s); hh_size(w, h);
    CGColorSpaceRef c = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef d = CGDataProviderCreateWithCFData((__bridge CFDataRef)[NSData dataWithBytes:hh_frame() length:(NSUInteger)(w * h * 4)]);
    CGImageRef i = CGImageCreate((size_t)w, (size_t)h, 8, 32, (size_t)w * 4, c, kCGImageAlphaNoneSkipLast, d, NULL, false, kCGRenderingIntentDefault);
    [CATransaction begin]; [CATransaction setDisableActions:YES]; self.layer.contents = (__bridge id)i; [CATransaction commit];
    CGImageRelease(i); CGDataProviderRelease(d); CGColorSpaceRelease(c);
    if (hh_look(HH_SAVE_DIRTY)) { unsigned char b[64]; int n = hh_save(b); [NSUserDefaults.standardUserDefaults setObject:[NSData dataWithBytes:b length:(NSUInteger)n] forKey:@"kept"]; }
}
static unsigned bit_of(unsigned short k) {
    switch (k) {
    case 126: case 13: return HH_UP; case 125: case 1: return HH_DOWN; case 123: case 0: return HH_LEFT; case 124: case 2: return HH_RIGHT;
    case 36: case 49: case 76: return HH_A; case 53: case 35: return HH_B; case 18: return HH_1; case 19: return HH_2; case 20: return HH_3; case 46: return HH_MUTE;
    }
    return 0;
}
- (void)keyDown:(NSEvent *)e { if (!e.isARepeat) { held |= bit_of(e.keyCode); tapped |= bit_of(e.keyCode); } }
- (void)keyUp:(NSEvent *)e { held &= ~bit_of(e.keyCode); }
- (void)mouse:(NSEvent *)e down:(int)down { NSPoint p = [self convertPoint:e.locationInWindow fromView:nil]; hh_touch((int)(p.x * w / self.bounds.size.width), (int)(p.y * h / self.bounds.size.height), down); }
- (void)mouseDown:(NSEvent *)e { [self mouse:e down:1]; }
- (void)mouseDragged:(NSEvent *)e { [self mouse:e down:1]; }
- (void)mouseUp:(NSEvent *)e { [self mouse:e down:0]; }
@end

@interface App : NSObject <NSApplicationDelegate> { NSWindow *win; }
@end
@implementation App
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    (void)n;
    win = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 1200, 675) styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
    win.title = @"Ho Ho Horde"; win.minSize = NSMakeSize(480, 300); win.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary; win.releasedWhenClosed = NO;
    win.contentView = [[GameView alloc] initWithFrame:NSMakeRect(0, 0, 1200, 675)];
    [win center]; [win setFrameAutosaveName:@"game"]; [win makeFirstResponder:win.contentView]; [win makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)a { (void)a; return YES; }
@end
int main(int c, const char **v) {
    if (c > 1 && !strcmp(v[1], "--check")) {
        hh_boot(9); hh_size(480, 270); hh_bot(1); unsigned all = 0;
        for (int i = 0; i < 3600; i++) { hh_tick(); if (i % 60 == 0) { hh_frame(); all = all * 31 + hh_hash(); } }
        printf("%s %08x\n", hh_look(HH_KILLS) > 0 ? "PASS" : "FAIL", all);
        return hh_look(HH_KILLS) <= 0;
    }
    @autoreleasepool {
        NSApplication *a = NSApplication.sharedApplication; App *d = [App new]; a.delegate = d; a.activationPolicy = NSApplicationActivationPolicyRegular;
        NSMenu *bar = [NSMenu new], *m = [NSMenu new]; NSMenuItem *i = [NSMenuItem new]; [bar addItem:i]; i.submenu = m;
        [m addItemWithTitle:@"About Ho Ho Horde" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""]; [m addItem:NSMenuItem.separatorItem];
        [m addItemWithTitle:@"Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"]; [m addItemWithTitle:@"Quit Ho Ho Horde" action:@selector(terminate:) keyEquivalent:@"q"];
        a.mainMenu = bar; [a run];
    }
    return 0;
}
