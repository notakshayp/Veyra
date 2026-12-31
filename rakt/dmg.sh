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
more="$stage/Help and credits"; mkdir "$more" "$stage/.background"
cp rakt/friends.txt "$more/Read me first.txt"; cp assets/installer.png "$stage/.background/installer.png"
{ cat assets/Surfaces.txt; printf '\n\n'; cat assets/field/credits.txt; printf '\n\n'; cat assets/field/boots-credits.txt; printf '\n\n'; cat assets/armed/credits.txt; printf '\n\n'; cat assets/horde/credits.txt; printf '\n\n'; cat assets/horde/ROCKETBOX-LICENSE.txt; printf '\n\nRAKT engine\n\n'; cat rakt/kit/LICENSE; } > "$more/Credits.txt"
out="build/Veyra-$v.dmg"; rm -f "$out"
# Finder lays the window out once, on a copy that can be written to.
work="$stage.rw.dmg"; hdiutil create -quiet -volname "Veyra $v" -srcfolder "$stage" -fs HFS+ -format UDRW "$work"
at=$(hdiutil attach -readwrite -noverify -noautoopen "$work" | awk -F'\t' '/\/Volumes\//{print $NF}'); trap 'hdiutil detach -quiet "$at" 2>/dev/null || true; rm -rf "$stage" "$work"' EXIT
cp assets/Veyra.icns "$at/.VolumeIcon.icns"; SetFile -a C "$at" 2>/dev/null || true
cat > "$stage.layout" <<'LAYOUT'
on run argv
 tell application "Finder"
  tell disk (item 1 of argv)
   open
   set w to container window
   set current view of w to icon view
   set toolbar visible of w to false
   set statusbar visible of w to false
   set bounds of w to {220, 140, 940, 628}
   set o to icon view options of w
   set arrangement of o to not arranged
   set icon size of o to 104
   set text size of o to 13
   set background picture of o to file ".background:installer.png"
   set position of item "Veyra.app" of w to {195, 320}
   set position of item "Applications" of w to {525, 320}
   set position of item "Help and credits" of w to {360, 700}
   update without registering applications
   delay 1
   close
  end tell
 end tell
end run
LAYOUT
# Finder can be busy just after a disk appears, most of all on a build machine.
n=0; until osascript "$stage.layout" "$(basename "$at")" >/dev/null; do n=$((n+1)); [ $n -lt 5 ] || { echo "Finder would not lay the window out" >&2; exit 1; }; sleep 4; done; rm -f "$stage.layout"
sync; n=0; until [ -s "$at/.DS_Store" ]; do n=$((n+1)); [ $n -lt 10 ] || exit 1; sleep 1; done; true; hdiutil detach -quiet "$at" || { sleep 2; hdiutil detach -quiet "$at"; }
hdiutil convert -quiet "$work" -format ULFO -o "$out"
hdiutil verify -quiet "$out"
ls -lh "$out"; shasum -a 256 "$out"
