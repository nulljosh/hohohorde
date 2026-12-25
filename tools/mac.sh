#!/bin/sh
# Builds build/Ho Ho Horde.app for Intel and Apple silicon, and checks it with no window. SIGN="Developer ID Application: ..." to sign for release.
set -e
cd "$(dirname "$0")/.."
V=$(sed -n 's/.*HH_VERSION "\(.*\)".*/\1/p' core/hohohorde.h)
A="build/Ho Ho Horde.app"; rm -rf "${A:?}"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
T="-O2 -arch x86_64 -arch arm64 -mmacosx-version-min=11.0 -Icore"
clang -std=c99 $T -c core/hohohorde.c -o build/core.o
clang -fobjc-arc $T shells/mac/main.m build/core.o -framework Cocoa -framework AudioToolbox -framework GameController -framework QuartzCore -o "$A/Contents/MacOS/HoHoHorde"
python3 tools/art.py --icns build/icon.iconset >/dev/null && iconutil -c icns build/icon.iconset -o "$A/Contents/Resources/icon.icns"
cat > "$A/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>HoHoHorde</string><key>CFBundleIdentifier</key><string>com.jaybulb.hohohorde</string><key>CFBundleName</key><string>Ho Ho Horde</string><key>CFBundleIconFile</key><string>icon</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>$V</string><key>CFBundleVersion</key><string>$V</string><key>LSMinimumSystemVersion</key><string>11.0</string><key>NSHighResolutionCapable</key><true/><key>ITSAppUsesNonExemptEncryption</key><false/><key>LSApplicationCategoryType</key><string>public.app-category.action-games</string><key>NSHumanReadableCopyright</key><string>Jaybulb. Apache 2.0.</string></dict></plist>
P
codesign --force --options runtime ${SIGN:+--timestamp} -s "${SIGN:--}" "$A"
"$A/Contents/MacOS/HoHoHorde" --check; lipo -archs "$A/Contents/MacOS/HoHoHorde"; du -sh "$A" | cut -f1
