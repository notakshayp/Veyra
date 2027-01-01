#!/bin/sh
# Build the windowless camera twice: on OpenGL (the reference) and on RAKT.
set -eu
cd "$(dirname "$0")/.."
[ build/veyra.a -nt veyra/stage.blood ] || sh rakt/build.sh
python3 bake.py; python3 rakt/metalize.py
F="-O2 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -Wno-macro-redefined -ffp-contract=off -arch arm64 -fmodules-cache-path=$PWD/build/cache"
clang++ $F -mmacosx-version-min=13.0 shot.mm -framework Cocoa -framework AudioToolbox -framework OpenGL -framework QuartzCore -framework ImageIO -framework IOKit -o build/shot-gl &
gl_pid=$!
clang++ $F -mmacosx-version-min=15.0 -DVEYRA_RAKT -DVEYRA_BLOOD shot.mm build/veyra.a -framework Cocoa -framework AudioToolbox -framework Metal -framework MetalFX -framework QuartzCore -framework ImageIO -framework IOKit -o build/shot-rakt
wait "$gl_pid"
