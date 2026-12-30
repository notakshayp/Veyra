#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
if [ ! -f build/veyra.a ] || [ veyra/loopback.blood -nt build/veyra.a ] || [ veyra/squad.blood -nt build/veyra.a ] || ! grep -q veyra_squad_local build/veyra.h; then
  sh rakt/build.sh
fi
if command -v pkg-config >/dev/null && pkg-config --exists opus; then
  set -- $(pkg-config --cflags --libs opus)
else
  prefix=$(brew --prefix opus)
  set -- "-I$prefix/include/opus" "-L$prefix/lib" -lopus
fi
c++ -std=c++17 -O2 tools/squad-radio.cpp build/veyra.a -framework Metal -framework Cocoa -framework QuartzCore "$@" -o build/squad-radio
ffmpeg -v error -y -i assets/horde/radio/boat3.wav -ac 1 -ar 48000 -f s16le build/crew-source.pcm
build/squad-radio <build/crew-source.pcm >build/crew-radio.pcm
ffmpeg -v error -y -f s16le -ar 48000 -ac 1 -i build/crew-radio.pcm build/SquadRadio.wav
build/squad-radio --loopback <build/crew-source.pcm >build/crew-loop.pcm
ffmpeg -v error -y -f s16le -ar 48000 -ac 1 -i build/crew-loop.pcm build/SquadLoopback.wav
