"""Pack two dry attacks from the 48 kHz outdoor double take for the gun bank."""
import array
import struct
import sys
import wave
from pathlib import Path

n = 21600
with wave.open(sys.argv[1], "rb") as f:
    assert (f.getnchannels(), f.getframerate(), f.getsampwidth()) == (1, 48000, 2)
    samples = array.array("h", f.readframes(f.getnframes()))
if sys.byteorder != "little":
    samples.byteswap()
data = bytearray(struct.pack("<4sI", b"CRK1", n))
for start in (0, 192000):
    at = next(i for i in range(start, start + 192000) if abs(samples[i]) > 700) - 24
    take = samples[at:at+n]
    assert at >= 0 and len(take) == n
    for i in range(4320):
        t = i / 4320
        take[-1-i] = round(take[-1-i] * t*t*(3-2*t))
    if sys.byteorder != "little":
        take.byteswap()
    data.extend(take.tobytes())
Path("assets/armed/report.bin").write_bytes(data)
