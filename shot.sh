#!/bin/sh
# Build and run the windowless renderer in this copy. Queues for the GPU, so
# several copies can be tested at once without disturbing each other's timings.
set -eu
cd "$(dirname "$0")"
mkdir -p build
python3 bake.py
clang++ -O2 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -ffp-contract=off -fmodules-cache-path="$PWD/build/cache" -arch arm64 -mmacosx-version-min=13.0 shot.mm -framework Cocoa -framework OpenGL -framework QuartzCore -framework ImageIO -o build/shot
lock="${VEYRA_GPU_LOCK:-build/gpu.lock}"
while ! mkdir "$lock" 2>/dev/null; do
 p=$(cat "$lock/pid" 2>/dev/null || echo 0)
 if [ "$p" != 0 ] && ! kill -0 "$p" 2>/dev/null; then rm -f "$lock/pid"; rmdir "$lock" 2>/dev/null || true; fi
 sleep 0.5
done
echo $$ > "$lock/pid"
trap 'rm -f "$lock/pid"; rmdir "$lock" 2>/dev/null || true' EXIT INT TERM
timeout 150 build/shot "$@"
