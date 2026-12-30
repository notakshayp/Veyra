#!/bin/sh
# Build Veyra on RAKT. usage: rakt/app.sh [build/Name.app] [extra flags]
set -eu
cd "$(dirname "$0")/.."
app="${1:-build/Veyra.app}"; [ $# -gt 0 ] && shift
[ -f build/veyra.a ] || sh rakt/build.sh
python3 bake.py; python3 rakt/metalize.py
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
clang++ -O3 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -Wno-macro-redefined -ffp-contract=off -fmodules-cache-path="$PWD/build/cache" -arch arm64 -mmacosx-version-min=15.0 -DVEYRA_RAKT -DVEYRA_BLOOD "$@" src/mac.mm build/veyra.a -framework Cocoa -framework IOKit -framework Metal -framework AudioToolbox -framework QuartzCore -framework ImageIO -o "$app/Contents/MacOS/Veyra"
ident=local.mountains.veyra.native; [ $# -gt 0 ] && ident=local.mountains.veyra.native.test
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict>
<key>CFBundleName</key><string>Veyra RAKT</string><key>CFBundleExecutable</key><string>Veyra</string><key>CFBundleIdentifier</key><string>$ident</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>0.32.1</string><key>CFBundleVersion</key><string>36</string><key>CFBundleIconFile</key><string>Veyra</string><key>LSMinimumSystemVersion</key><string>15.0</string><key>NSHighResolutionCapable</key><true/><key>NSPrincipalClass</key><string>NSApplication</string></dict></plist>
PLIST
r="$app/Contents/Resources"
cp assets/Veyra.icns assets/Surfaces.txt build/veyra.metal "$r/"
cp rakt/kit/LICENSE "$r/RAKT-LICENSE.txt"
rm -rf "$r/field" "$r/soil" "$r/armed" "$r/horde"; cp -R assets/field assets/soil assets/armed assets/horde "$r/"
rm -rf "$r/people" # left by builds before 0.21
cp CREDITS.md LICENSE "$r/"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
