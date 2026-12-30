#!/bin/sh
# Run in the source root on an Apple silicon Mac. Independent checks run side
# by side; each writes its own log under build/final. Shader lint is optional.
set -u
mkdir -p build/field build/boots build/soundtest build/final
python3 bake.py
if command -v glslc >/dev/null; then sh shadercheck.sh || exit 1; else echo 'glslc unavailable. The app still compiles all GLSL on launch.'; fi
fail=0; O="-O3 -std=c++17 -ffp-contract=off -I."
for t in bootstest fieldtest soundtest foleytest falltest waterwalk divetest grasscheck rocktest overlooktest crowncheck hollowtest src/survey; do
 clang++ $O "$t.cpp" -o "build/final/$(basename "$t")" || exit 1
done
clang++ -O2 -std=c++17 lamptest.cpp -framework OpenGL -o build/final/lamptest || exit 1
clang++ -O2 -std=c++17 metertest.cpp -framework OpenGL -o build/final/metertest || exit 1
run(){ log="build/final/$1.log"; shift; "$@" > "$log" 2>&1; echo "exit $?" >> "$log"; }
for n in 7321 42 420; do
 ( run "survey-$n" build/final/survey "$n" full; run "hollowtest-$n" build/final/hollowtest "$n"
   for t in waterwalk divetest grasscheck rocktest falltest overlooktest crowncheck; do run "$t-$n" "build/final/$t" "$n"; done ) &
done
( run bootstest build/final/bootstest; run fieldtest build/final/fieldtest; run soundtest build/final/soundtest; run foleytest build/final/foleytest ) &
( run resume python3 verify_resume.py; run swim python3 verify_swim_save.py; run metertest build/final/metertest; run lamptest build/final/lamptest ) &
wait
for f in build/final/*.log; do if ! tail -1 "$f" | grep -q 'exit 0'; then echo "FAILED $f"; grep -i 'fail\|error' "$f" | head -5; fail=1; fi; done
for n in 7321 42 420; do r=$(grep -c PASS "build/final/survey-$n.log"); h=$(grep -c PASS "build/final/hollowtest-$n.log"); echo "island $n: $r of 20 routes, $h of 20 cave walks"; [ "$r" = 20 ] && [ "$h" = 20 ] || fail=1; done
[ $fail = 0 ] && echo 'Every check passed.'; exit $fail
