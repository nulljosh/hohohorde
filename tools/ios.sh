#!/bin/sh
# Builds the iPhone and iPad app, not signed. `sh tools/ios.sh` for the store: build/ios/Payload/HoHoHorde.app. `sh tools/ios.sh sim` for a simulator.
# No Xcode project: the app is three files. The store wants Xcode 26 or later; an older one is fine to try it. BUILD=2 for a second upload of one version.
set -e
cd "$(dirname "$0")/.."
V=$(sed -n 's/.*HH_VERSION "\(.*\)".*/\1/p' core/hohohorde.h); B=${BUILD:-1}
if [ "$1" = sim ]; then SDK=iphonesimulator; NAME=iPhoneSimulator; ARCH="-arch x86_64 -arch arm64"; MIN=-mios-simulator-version-min=15.0
else SDK=iphoneos; NAME=iPhoneOS; ARCH="-arch arm64"; MIN=-miphoneos-version-min=15.0; fi
W=build/ios; A="$W/Payload/HoHoHorde.app"; rm -rf "${W:?}"; mkdir -p "$A" "$W/Assets.xcassets/AppIcon.appiconset" "$W/Assets.xcassets/Night.colorset"
ROOT=$(xcrun --sdk $SDK --show-sdk-path); SV=$(xcrun --sdk $SDK --show-sdk-version); SB=$(xcrun --sdk $SDK --show-sdk-build-version)
XV=$(xcodebuild -version | awk 'NR==1{split($2, a, "."); printf "%02d%d%d", a[1], a[2], a[3]}'); XB=$(xcodebuild -version | awk 'NR==2{print $3}')
T="-O2 $ARCH $MIN -isysroot $ROOT -Icore"
xcrun --sdk $SDK clang -std=c99 $T -c core/hohohorde.c -o $W/core.o
xcrun --sdk $SDK clang -fobjc-arc -Wall -Wextra $T shells/ios/main.m $W/core.o -framework UIKit -framework QuartzCore -framework CoreGraphics -framework Foundation -framework AVFoundation -framework AudioToolbox -framework GameController -o "$A/HoHoHorde"
python3 tools/art.py --ios $W/Assets.xcassets/AppIcon.appiconset/icon.png >/dev/null
I='"info":{"author":"xcode","version":1}'
echo "{$I}" > $W/Assets.xcassets/Contents.json
echo "{\"images\":[{\"filename\":\"icon.png\",\"idiom\":\"universal\",\"platform\":\"ios\",\"size\":\"1024x1024\"}],$I}" > $W/Assets.xcassets/AppIcon.appiconset/Contents.json
echo "{\"colors\":[{\"idiom\":\"universal\",\"color\":{\"color-space\":\"srgb\",\"components\":{\"red\":\"0.106\",\"green\":\"0.153\",\"blue\":\"0.337\",\"alpha\":\"1\"}}}],$I}" > $W/Assets.xcassets/Night.colorset/Contents.json
cat > "$A/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>HoHoHorde</string><key>CFBundleIdentifier</key><string>com.jaybulb.hohohorde</string><key>CFBundleName</key><string>Ho Ho Horde</string><key>CFBundleDisplayName</key><string>Ho Ho Horde</string>
<key>CFBundlePackageType</key><string>APPL</string><key>CFBundleInfoDictionaryVersion</key><string>6.0</string><key>CFBundleDevelopmentRegion</key><string>en</string>
<key>CFBundleShortVersionString</key><string>$V</string><key>CFBundleVersion</key><string>$B</string><key>MinimumOSVersion</key><string>15.0</string><key>LSRequiresIPhoneOS</key><true/>
<key>CFBundleSupportedPlatforms</key><array><string>$NAME</string></array><key>UIDeviceFamily</key><array><integer>1</integer><integer>2</integer></array><key>UIRequiredDeviceCapabilities</key><array><string>arm64</string></array>
<key>UILaunchScreen</key><dict><key>UIColorName</key><string>Night</string></dict><key>UIStatusBarHidden</key><true/>
<key>UIApplicationSceneManifest</key><dict><key>UIApplicationSupportsMultipleScenes</key><false/></dict>
<key>UISupportedInterfaceOrientations</key><array><string>UIInterfaceOrientationPortrait</string><string>UIInterfaceOrientationLandscapeLeft</string><string>UIInterfaceOrientationLandscapeRight</string></array>
<key>UISupportedInterfaceOrientations~ipad</key><array><string>UIInterfaceOrientationPortrait</string><string>UIInterfaceOrientationPortraitUpsideDown</string><string>UIInterfaceOrientationLandscapeLeft</string><string>UIInterfaceOrientationLandscapeRight</string></array>
<key>GCSupportsControllerUserInteraction</key><true/><key>GCSupportedGameControllers</key><array><dict><key>ProfileName</key><string>ExtendedGamepad</string></dict></array>
<key>ITSAppUsesNonExemptEncryption</key><false/><key>LSApplicationCategoryType</key><string>public.app-category.action-games</string><key>NSHumanReadableCopyright</key><string>Jaybulb. Apache 2.0.</string>
<key>DTPlatformName</key><string>$SDK</string><key>DTPlatformVersion</key><string>$SV</string><key>DTPlatformBuild</key><string>$SB</string><key>DTSDKName</key><string>$SDK$SV</string><key>DTSDKBuild</key><string>$SB</string><key>DTXcode</key><string>$XV</string><key>DTXcodeBuild</key><string>$XB</string><key>DTCompiler</key><string>com.apple.compilers.llvm.clang.1_0</string><key>BuildMachineOSBuild</key><string>$(sw_vers -buildVersion)</string>
</dict></plist>
P
cat > "$A/PrivacyInfo.xcprivacy" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>NSPrivacyTracking</key><false/><key>NSPrivacyTrackingDomains</key><array/><key>NSPrivacyCollectedDataTypes</key><array/><key>NSPrivacyAccessedAPITypes</key><array><dict><key>NSPrivacyAccessedAPIType</key><string>NSPrivacyAccessedAPICategoryUserDefaults</string><key>NSPrivacyAccessedAPITypeReasons</key><array><string>CA92.1</string></array></dict></array></dict></plist>
P
xcrun actool "$W/Assets.xcassets" --compile "$A" --platform $SDK --minimum-deployment-target 15.0 --target-device iphone --target-device ipad --app-icon AppIcon --output-partial-info-plist $W/icon.plist --output-format human-readable-text --errors --warnings
/usr/libexec/PlistBuddy -c "Merge $W/icon.plist" "$A/Info.plist"; plutil -convert binary1 "$A/Info.plist"; plutil -lint "$A/Info.plist" "$A/PrivacyInfo.xcprivacy"
[ "$1" = sim ] && codesign --force -s - "$A"
if [ "$1" != sim ]; then BUILD=$B sh tools/watch.sh "$W/watch" && mkdir -p "$A/Watch" && cp -R "$W/watch/HoHoHordeWatch.app" "$A/Watch/"; fi
ls "$A"; lipo -archs "$A/HoHoHorde"; du -sh "$A" | cut -f1
