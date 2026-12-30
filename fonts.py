"""Build the interface type: a signed distance field atlas plus metrics.
usage: python3 fonts.py FOLDER   (holding LiberationSans-Regular.ttf and NotoSerif-Regular.ttf)
Only needed when the fonts or the character set change. The results,
assets/text.bin and assets/widths.h, are checked in and used on every platform."""
from pathlib import Path
import subprocess, sys
root = Path(sys.argv[1])
names = ['LiberationSans-Regular.ttf', 'NotoSerif-Regular.ttf']
files = [root / n for n in names]
for f in files:
    if not f.exists():
        raise SystemExit(f'Missing {f}')
Path('build').mkdir(exist_ok=True)
subprocess.run(['clang++', '-O3', '-std=c++17', '-fobjc-arc', 'fonts.mm', '-framework', 'CoreText',
                '-framework', 'CoreGraphics', '-framework', 'Foundation', '-o', 'build/fonts'], check=True)
subprocess.run(['build/fonts', *map(str, files)], check=True)
