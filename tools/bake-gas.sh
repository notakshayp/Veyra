#!/bin/sh
# Run the fluid solver again and pack its four sheets. Takes a few minutes.
set -eu
cd "$(dirname "$0")/.."; mkdir -p build/gas
clang++ -std=c++17 -O3 -ffast-math -fblocks tools/fluid.cpp -o build/fluid
for s in lick billow burst smoke; do build/fluid $s build/gas/$s.rgb; sz=2048; [ $s = smoke ] && sz=1024
 ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 2048x2048 -i build/gas/$s.rgb -vf "scale=${sz}:${sz}:flags=area" assets/armed/gas-$s.png; done
