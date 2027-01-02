# Close infected models

The checked-in HRD2 file is ready to run. Rebuild it offline on an Apple silicon
Mac with the command line tools and Blender (tested with 5.3.1). Run from the
Veyra source root. The source hash check prevents baking on top of a previous bake.

```sh
set -eu
dir=$(mktemp -d)
git show 58b3b7f:assets/horde/horde.bin > "$dir/original.bin"
clang++ -O2 -std=c++17 -fobjc-arc -framework Foundation -framework Metal tools/portrait/read-atlas.mm -o "$dir/unpack"
root=$PWD
(cd "$dir" && ./unpack "$root"/assets/horde/z*_a.pic)
/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -t 3 --python-exit-code 2 -P tools/portrait/bake.py -- "$dir/original.bin" "$dir" "$dir/new.bin"
cmp "$dir/new.bin" assets/horde/horde.bin
```

Metal expands the base mip to RGBA8 for cloth masking. Blender provides the
surface queries for hair placement. Only level zero is edited. Other levels
are copied byte for byte. Keep additions in the existing solid and two-sided
draw ranges. Mesh U coordinates outside the atlas mark lower and upper teeth
(2 and 3), hair (4), gums (6 and 7) and canvas slings (8). The slings follow
the four strongest interpolated influences from the underlying clothing.
Keep those ranges in sync with the
facial rig, mesh refinement and horde shaders. Run `sh tools/check-mission.sh`
after changing them. See `assets/horde/credits.txt` for the source license.
