#!/bin/sh
# Same views from both renderers, side by side, in separate groups at once.
# usage: rakt/compare.sh OUT "a,b,c" "d,e,f" ...
out=$1; shift; mkdir -p "$out/gl" "$out/rakt"; cd "$(dirname "$0")/.."; n=0
one(){ for r in gl rakt; do timeout 140 build/shot-$r "$out/$r" --shots "$1" --size 1280x720 > "$out/$r-$2.log" 2>&1 || echo "$r group $2 failed"; done; }
for g in "$@"; do n=$((n+1)); one "$g" $n & done; wait
python3 - "$out" <<'P'
import subprocess,sys,pathlib,re
o=pathlib.Path(sys.argv[1]);rows=[]
for a in sorted((o/'gl').glob('*.jpg')):
    b=o/'rakt'/a.name
    if not b.exists():print('missing',a.name);continue
    r=subprocess.run(['ffmpeg','-hide_banner','-i',str(a),'-i',str(b),'-lavfi','[0][1]psnr;[0][1]ssim','-f','null','-'],capture_output=True,text=True).stderr
    p=re.search(r'PSNR.*average:(\S+)',r);s=re.search(r'SSIM.*All:(\S+)',r);rows.append((float(s.group(1)),a.stem,p.group(1)))
for s,n,p in sorted(rows):print(f'{n:14s} similarity {s:.3f}  psnr {p}')
P
