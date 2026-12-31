#!/bin/sh
# Pack the built app for friends. usage: rakt/dmg.sh ["build/Veyra.app"]
# The app is signed for this machine only (no Apple Developer ID), so the first
# launch on another Mac needs one click in System Settings; the note says how.
set -eu
cd "$(dirname "$0")/.."
app="${1:-build/Veyra.app}"
codesign --verify --strict "$app"
v=$(plutil -extract CFBundleShortVersionString raw "$app/Contents/Info.plist")
case "$(plutil -extract CFBundleIdentifier raw "$app/Contents/Info.plist")" in *.test) echo "that is a test build" >&2; exit 1;; esac
stage=$(mktemp -d "$PWD/build/dmg.XXXXXX"); trap 'rm -rf "$stage"' EXIT
ditto --norsrc --noextattr "$app" "$stage/Veyra.app"
ln -s /Applications "$stage/Applications"
cp rakt/friends.txt "$stage/Read me first.txt"
{ cat assets/Surfaces.txt; printf '\n\n'; cat assets/field/credits.txt; printf '\n\n'; cat assets/field/boots-credits.txt; printf '\n\n'; cat assets/armed/credits.txt; printf '\n\n'; cat assets/horde/credits.txt; printf '\n\n'; cat assets/horde/ROCKETBOX-LICENSE.txt; printf '\n\nRAKT engine\n\n'; cat rakt/kit/LICENSE; } > "$stage/Credits.txt"
out="build/Veyra-$v.dmg"; rm -f "$out"
hdiutil create -quiet -volname "Veyra $v" -srcfolder "$stage" -fs HFS+ -format ULFO "$out"
hdiutil verify -quiet "$out"
ls -lh "$out"; shasum -a 256 "$out"
