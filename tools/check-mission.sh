#!/bin/sh
# Check solo gameplay in memory. No window, user saves or reference images.
set -eu
cd "$(dirname "$0")/.."
sh rakt/build.sh
python3 bake.py
clang++ -O2 -std=c++17 -fobjc-arc -Wno-deprecated-declarations -Wno-macro-redefined \
  -ffp-contract=off -arch arm64 -mmacosx-version-min=15.0 -DVEYRA_RAKT -DVEYRA_BLOOD \
  shot.mm build/veyra.a -framework Cocoa -framework AudioToolbox -framework Metal -framework MetalFX \
  -framework QuartzCore -framework ImageIO -framework IOKit -o build/checks-runner
mkdir -p build/checks
echo "Running RADIO"
RADIO=1 MIXTEST=1 build/checks-runner build/checks --selftest --size 480x300 >build/checks/RADIO.log 2>&1 || { cat build/checks/RADIO.log; exit 1; }
tail -1 build/checks/RADIO.log
for suite in HUNT RAID MANY FALLS MAN ARMS POWERS SOUNDS; do
  echo "Running $suite"
  env SIMULATE=1 "$suite"=1 build/checks-runner build/checks --selftest --size 480x300 >"build/checks/$suite.log" 2>&1 || {
    cat "build/checks/$suite.log"
    exit 1
  }
  tail -1 "build/checks/$suite.log"
done
