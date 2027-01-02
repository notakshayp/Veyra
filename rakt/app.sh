#!/bin/sh
# Build Veyra on RAKT. usage: rakt/app.sh [build/Name.app] [extra flags]
set -eu
cd "$(dirname "$0")/.."
app="${1:-build/Veyra.app}"; [ $# -gt 0 ] && shift
[ build/veyra.a -nt veyra/stage.blood ] || sh rakt/build.sh
. rakt/squad.sh
python3 bake.py; python3 rakt/metalize.py
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
clang++ -O3 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -Wno-macro-redefined -ffp-contract=off -fmodules-cache-path="$PWD/build/cache" -arch arm64 -mmacosx-version-min=15.0 -DVEYRA_RAKT -DVEYRA_BLOOD -DVEYRA_SQUAD -I"$sodium_dir/include" -I"$opus_dir/include/opus" "$@" src/mac.mm build/veyra.a "$sodium_dir/lib/libsodium.a" "$opus_dir/lib/libopus.a" -framework AVFoundation -framework Cocoa -framework IOKit -framework Metal -framework MetalFX -framework AudioToolbox -framework QuartzCore -framework ImageIO -o "$app/Contents/MacOS/Veyra"
ident=local.mountains.veyra.native; [ $# -gt 0 ] && ident=local.mountains.veyra.native.test
name="Veyra"
for flag in "$@"; do
 if [ "$flag" = "-DVEYRA_COOP_PLAYTEST" ]; then
  ident=local.mountains.veyra.coop.playtest
  name="Veyra Co-op Playtest"
 fi
done
version=$(awk '/^#define VEYRA_VERSION / {gsub(/"/,"",$3); print $3}' src/world.h)
test -n "$version"
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict>
<key>CFBundleName</key><string>$name</string><key>CFBundleExecutable</key><string>Veyra</string><key>CFBundleIdentifier</key><string>$ident</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>$version</string><key>CFBundleVersion</key><string>71</string>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
<key>LSSupportsGameMode</key><true/>
<key>GCSupportsGameMode</key><true/>
<key>NSMicrophoneUsageDescription</key><string>Speak to the friends in your Veyra squad using push-to-talk or automatic voice.</string>
<key>NSLocalNetworkUsageDescription</key><string>Host or join a private game and ask your router for a temporary internet connection when hosting online or creating a friend code.</string><key>CFBundleIconFile</key><string>Veyra</string><key>LSMinimumSystemVersion</key><string>15.0</string><key>NSHighResolutionCapable</key><true/><key>NSPrincipalClass</key><string>NSApplication</string></dict></plist>
PLIST
r="$app/Contents/Resources"
cp assets/Veyra.icns assets/Surfaces.txt build/veyra.metal "$r/"
cp rakt/kit/LICENSE "$r/RAKT-LICENSE.txt"
rm -rf "$r/field" "$r/soil" "$r/armed" "$r/horde"; cp -R assets/field assets/soil assets/armed assets/horde "$r/"
rm -rf "$r/people" # left by builds before 0.21
cp "$sodium_dir/LICENSE" "$r/libsodium-LICENSE.txt"
cp "$opus_dir/COPYING" "$r/opus-LICENSE.txt"
cp CREDITS.md LICENSE "$r/"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
