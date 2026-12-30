#!/bin/sh
set -eu
mkdir -p build
python3 bake.py
app="${1:-build/Veyra.app}"
flag="${2:-}"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
clang++ -O3 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -ffp-contract=off -fmodules-cache-path="$PWD/build/cache" -arch arm64 -mmacosx-version-min=13.0 $flag src/mac.mm -framework Cocoa -framework IOKit -framework OpenGL -framework AudioToolbox -framework QuartzCore -framework ImageIO -o "$app/Contents/MacOS/Veyra"
ident=local.mountains.veyra
if [ -n "$flag" ];then ident=local.mountains.test;fi
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict>
<key>CFBundleName</key><string>Veyra</string><key>CFBundleExecutable</key><string>Veyra</string><key>CFBundleIdentifier</key><string>$ident</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>0.12.0</string><key>CFBundleVersion</key><string>15</string><key>CFBundleIconFile</key><string>Veyra</string><key>LSMinimumSystemVersion</key><string>13.0</string><key>NSHighResolutionCapable</key><true/><key>NSPrincipalClass</key><string>NSApplication</string></dict></plist>
PLIST
if [ -f assets/Veyra.icns ]; then cp assets/Veyra.icns "$app/Contents/Resources/"; fi
cp assets/Surfaces.txt "$app/Contents/Resources/"
cp -R assets/field "$app/Contents/Resources/"
cp -R assets/soil "$app/Contents/Resources/"
rm -rf "$app/Contents/Resources/people"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
