#!/bin/sh
# Builds the Apple Watch app, not signed. `sh tools/watch.sh <dir>` makes <dir>/HoHoHordeWatch.app for the store; `sh tools/watch.sh <dir> sim` for a simulator.
set -e
cd "$(dirname "$0")/.."
OUT=$1; [ -n "$OUT" ] || { echo "usage: sh tools/watch.sh <dir> [sim]"; exit 1; }
V=$(sed -n 's/.*HH_VERSION "\(.*\)".*/\1/p' core/hohohorde.h); B=${BUILD:-1}
if [ "$2" = sim ]; then SDK=watchsimulator; NAME=WatchSimulator; ARCHS="x86_64 arm64"; SUFFIX=-simulator
else SDK=watchos; NAME=WatchOS; ARCHS="arm64 arm64_32"; SUFFIX=; fi
W="$OUT/obj-watch"; A="$OUT/HoHoHordeWatch.app"; rm -rf "${W:?}" "${A:?}"; mkdir -p "$A" "$W/Assets.xcassets/AppIcon.appiconset"
ROOT=$(xcrun --sdk $SDK --show-sdk-path); SV=$(xcrun --sdk $SDK --show-sdk-version); SB=$(xcrun --sdk $SDK --show-sdk-build-version)
XV=$(xcodebuild -version | awk 'NR==1{split($2, a, "."); printf "%02d%d%d", a[1], a[2], a[3]}'); XB=$(xcodebuild -version | awk 'NR==2{print $3}')
BINS=
for a in $ARCHS; do
  t=$a-apple-watchos10.0$SUFFIX
  xcrun --sdk $SDK clang -std=c99 -O2 -target $t -isysroot "$ROOT" -Icore -c core/hohohorde.c -o "$W/core-$a.o"
  xcrun --sdk $SDK swiftc -O -parse-as-library -target $t -sdk "$ROOT" -import-objc-header shells/watch/bridge.h -Xcc -Icore shells/watch/App.swift "$W/core-$a.o" -o "$W/app-$a"
  BINS="$BINS $W/app-$a"
done
lipo -create $BINS -output "$A/HoHoHordeWatch"
python3 tools/art.py --ios "$W/Assets.xcassets/AppIcon.appiconset/icon.png" >/dev/null
I='"info":{"author":"xcode","version":1}'
echo "{$I}" > "$W/Assets.xcassets/Contents.json"
echo "{\"images\":[{\"filename\":\"icon.png\",\"idiom\":\"universal\",\"platform\":\"watchos\",\"size\":\"1024x1024\"}],$I}" > "$W/Assets.xcassets/AppIcon.appiconset/Contents.json"
cat > "$A/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>HoHoHordeWatch</string><key>CFBundleIdentifier</key><string>com.jaybulb.hohohorde.watchkitapp</string><key>CFBundleName</key><string>Ho Ho Horde</string><key>CFBundleDisplayName</key><string>Ho Ho Horde</string>
<key>CFBundlePackageType</key><string>APPL</string><key>CFBundleInfoDictionaryVersion</key><string>6.0</string><key>CFBundleDevelopmentRegion</key><string>en</string>
<key>CFBundleShortVersionString</key><string>$V</string><key>CFBundleVersion</key><string>$B</string><key>MinimumOSVersion</key><string>10.0</string>
<key>CFBundleSupportedPlatforms</key><array><string>$NAME</string></array><key>UIDeviceFamily</key><array><integer>4</integer></array>
<key>WKApplication</key><true/><key>WKCompanionAppBundleIdentifier</key><string>com.jaybulb.hohohorde</string>
<key>ITSAppUsesNonExemptEncryption</key><false/>
<key>DTPlatformName</key><string>$SDK</string><key>DTPlatformVersion</key><string>$SV</string><key>DTPlatformBuild</key><string>$SB</string><key>DTSDKName</key><string>$SDK$SV</string><key>DTSDKBuild</key><string>$SB</string><key>DTXcode</key><string>$XV</string><key>DTXcodeBuild</key><string>$XB</string><key>DTCompiler</key><string>com.apple.compilers.llvm.clang.1_0</string><key>BuildMachineOSBuild</key><string>$(sw_vers -buildVersion)</string>
</dict></plist>
P
cat > "$A/PrivacyInfo.xcprivacy" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>NSPrivacyTracking</key><false/><key>NSPrivacyTrackingDomains</key><array/><key>NSPrivacyCollectedDataTypes</key><array/><key>NSPrivacyAccessedAPITypes</key><array><dict><key>NSPrivacyAccessedAPIType</key><string>NSPrivacyAccessedAPICategoryUserDefaults</string><key>NSPrivacyAccessedAPITypeReasons</key><array><string>CA92.1</string></array></dict></array></dict></plist>
P
xcrun actool "$W/Assets.xcassets" --compile "$A" --platform $SDK --minimum-deployment-target 10.0 --target-device watch --app-icon AppIcon --output-partial-info-plist "$W/icon.plist" --output-format human-readable-text --errors --warnings
/usr/libexec/PlistBuddy -c "Merge $W/icon.plist" "$A/Info.plist"; plutil -convert binary1 "$A/Info.plist"; plutil -lint "$A/Info.plist" "$A/PrivacyInfo.xcprivacy"
[ "$2" = sim ] && codesign --force -s - "$A"
lipo -archs "$A/HoHoHordeWatch"
