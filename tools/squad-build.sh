#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. rakt/squad.sh
[ build/veyra.a -nt veyra/stage.blood ] || sh rakt/build.sh
python3 bake.py
python3 rakt/metalize.py
clang++ -O2 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -Wno-macro-redefined -ffp-contract=off \
 -arch arm64 -fmodules-cache-path="$PWD/build/cache" -mmacosx-version-min=15.0 \
 -DVEYRA_SQUAD -DVEYRA_RAKT -DVEYRA_BLOOD -I"$sodium_dir/include" -I"$opus_dir/include/opus" shot.mm \
 "$sodium_dir/lib/libsodium.a" "$opus_dir/lib/libopus.a" build/veyra.a -framework Cocoa -framework AudioToolbox -framework Metal -framework MetalFX -framework QuartzCore -framework ImageIO -framework IOKit -o build/squad-check
