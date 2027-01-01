"""Bake Ajian 6.5 standalone motions. Usage: python3 tools/bake-ajian.py /path/to/ajian-motion"""
import csv
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

# Windows in seconds. Both loops start with the left heel arriving as in MOV1/2.
# Entries must stay in sync with armed::motion::Take.
TAKES = [
    ("move/naturalRun", .292, .977, True),
    ("move/HardBrake", .272, .858, True),
    ("move/HardBrake", 1.98, 2.82, False),
    ("reverse/ApprovedReverse", 1.52, 2.56, False),
    ("passby/YieldRight14", 1.64, 2.64, False),
    ("balance/TripVeer", 1.31, 2.47, False),
    ("regain/CatchFromRush14", 2.14, 3.41, False),
    ("jump/Spring", .53, 1.99, False),
]
SLOTS = [*range(9), *range(24, 28), *range(43, 51)]
PARENTS = [-1, 0, 1, 2, 3, 2, 5, 6, 7, 2, 9, 10, 11, 0, 13, 14, 15, 0, 17, 18, 19]
N = 48
IDENTITY = (0, 0, 0, 1)


def add(a, b):
    return tuple(i+j for i, j in zip(a, b))


def sub(a, b):
    return tuple(i-j for i, j in zip(a, b))


def unit(a):
    length = math.hypot(*a)
    return tuple(x/length for x in a)


def mul(a, b):
    x, y, z, w = a
    X, Y, Z, W = b
    return (w*X+x*W+y*Z-z*Y, w*Y-x*Z+y*W+z*X,
            w*Z+x*Y-y*X+z*W, w*W-x*X-y*Y-z*Z)


def rotate(q, v):
    x, y, z, w = q
    return mul(mul(q, (*v, 0)), (-x, -y, -z, w))[:3]


def align(a, b):
    x, y, z = unit(a)
    X, Y, Z = unit(b)
    return unit((y*Z-z*Y, z*X-x*Z, x*Y-y*X, 1+x*X+y*Y+z*Z))


def mix(a, b, t):
    return tuple(i+(j-i)*t for i, j in zip(a, b))


def nlerp(a, b, t):
    if sum(x*y for x, y in zip(a, b)) < 0:
        b = tuple(-x for x in b)
    return unit(mix(a, b, t))


def bake(root, dest):
    rig = json.loads((root/'rig.json').read_text())
    ids = [rig['ids'][i] for i in SLOTS]
    if [-1]+[ids.index(rig['parent'][i]) for i in ids[1:]] != PARENTS:
        raise ValueError('unexpected body hierarchy')
    rest = [(-rig['rest'][i][0], *rig['rest'][i][1:]) for i in ids]
    with (root/'Motions/index.csv').open() as f:
        checks = {r[0]: r[10] for r in csv.reader(f)}
    # The source rests with sloping arms. The infected rest in a T.
    basis = [IDENTITY]*21
    for j in (5, 6, 7, 9, 10, 11, 13, 14, 17, 18):
        axis = (0, -1, 0) if j >= 13 else (1 if j < 9 else -1, 0, 0)
        basis[j] = align(axis, sub(rest[j+1], rest[j]))
    basis[8], basis[12] = basis[7], basis[11]
    leg = math.dist(rest[13], rest[14])+math.dist(rest[14], rest[15])
    data = bytearray(struct.pack('<4sIII', b'AJM1', len(TAKES), N, 100))
    for name, start, stop, loop in TAKES:
        raw = (root/'Motions/JSON'/f'{name}.json').read_bytes()
        if hashlib.sha256(raw).hexdigest() != checks[name]:
            raise ValueError(name)
        m = json.loads(raw)
        poses = m['poses']
        if stop > m['duration'] or any(len(p) != 207 or not all(map(math.isfinite, p)) for p in poses):
            raise ValueError(name)
        offset = poses[round(start*(len(poses)-1)/m['duration'])][0]

        def sample(t):
            frame = t*(len(poses)-1)/m['duration']
            k = int(frame)
            a, b, u = poses[k], poses[k+1], frame-k
            x, y, z = mix(a[:3], b[:3], u)
            pos, rotations = [(-x, y, z)], []
            for j, slot in enumerate(SLOTS):
                s = 3+4*slot
                X, Y, Z, W = nlerp(a[s:s+4], b[s:s+4], u)
                q = (X, -Y, -Z, W)
                if j:
                    h = PARENTS[j]
                    q = mul(rotations[h], q)
                    pos.append(add(pos[h], rotate(rotations[h], sub(rest[j], rest[h]))))
                elif name.startswith('reverse/'):
                    # The simulation owns heading. Keep the plant and counterrotation.
                    facing = rotate(q, (0, 0, 1))
                    half = -.5*math.atan2(facing[0], facing[2])
                    q = mul((0, math.sin(half), 0, math.cos(half)), q)
                rotations.append(q)
            # Root translation stays in gameplay. Retain small lateral recoil and heave.
            hip = (max(-.045, min(.045, offset-x))/leg,
                   y/leg, 0, max(0, min(pos[j][1]-rest[j][1] for j in (15,16,19,20)))/leg if loop else 0)
            targets = []
            for j in (14, 15, 18, 19):
                targets.extend(((pos[j][0]-pos[0][0])/leg, (pos[j][1]-rest[15][1])/leg,
                                (pos[j][2]-pos[0][2])/leg))
            return hip, [mul(q, r) for q, r in zip(rotations, basis)], targets
        for i in range(N):
            phase = i/(N if loop else N-1)
            t = start+phase*(stop-start)
            hip, angles, targets = sample(t)
            # Crossfade with the following cycle around the seam. Never wrap a one-shot.
            if loop and (phase < .1 or phase > .9):
                earlier = phase > .9
                other = sample(t+(start-stop if earlier else stop-start))
                f = (.1-(1-phase if earlier else phase))*5
                hip = mix(hip, other[0], f)
                angles = [nlerp(a, b, f) for a, b in zip(angles, other[1])]
                targets = mix(targets, other[2], f)
            data.extend(struct.pack('<100f', *hip, *(x for q in angles for x in q), *targets))
        print(name, len(poses), 'poses ->', N)
    (dest/'motion.bin').write_bytes(data)
    (dest/'AJIAN-LICENSE.txt').write_bytes((root/'Motions/LICENSE').read_bytes())


if __name__ == '__main__':
    bake(Path(sys.argv[1]), Path(__file__).resolve().parents[1]/'assets/horde')
