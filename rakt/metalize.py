"""Translate the game's GLSL 4.10 programs into one Metal source file.

The GLSL in shaders/ stays the single source of truth. Each stage becomes a
struct: uniforms, inputs and outputs are its members and the GLSL functions
are its member functions, so the shader text itself passes through unchanged
apart from type names. Unreachable functions and uniforms are dropped.

Writes build/veyra.metal and build/programs.h (uniform tables for rakt/gl.h).
"""
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SH = ROOT / 'shaders'
TYPES = {'vec2': 'float2', 'vec3': 'float3', 'vec4': 'float4', 'ivec2': 'int2', 'ivec3': 'int3', 'ivec4': 'int4',
         'uvec2': 'uint2', 'uvec3': 'uint3', 'uvec4': 'uint4', 'bvec2': 'bool2', 'bvec3': 'bool3', 'bvec4': 'bool4',
         'mat2': 'float2x2', 'mat3': 'float3x3', 'mat4': 'float4x4'}
SAMPLERS = {'sampler2D': ('Tex2D', 'texture2d<float>'), 'sampler2DArray': ('TexArray', 'texture2d_array<float>'),
            'sampler3D': ('Tex3D', 'texture3d<float>'), 'usampler2D': ('TexU', 'texture2d<uint>')}
# Pictures that repeat. Their lookups wrap in the shader, see prelude.metal.
REPEATS = {'grain', 'soils', 'waves', 'foamMap', 'barkMap', 'skinTex', 'bumpTex', 'signTex'}
# base type, components, bytes, alignment. A float3 takes sixteen bytes.
LAYOUT = {'float': (0, 1, 4), 'int': (1, 1, 4), 'uint': (2, 1, 4), 'float2': (0, 2, 8), 'float3': (0, 3, 16),
          'float4': (0, 4, 16), 'int2': (1, 2, 8), 'int4': (1, 4, 16)}
# Words Metal keeps for itself, and structs the shaders define.
RESERVED = {'thread', 'constant', 'device', 'kernel', 'vertex', 'fragment', 'half', 'short', 'long', 'char', 'using', 'template'}
STRUCTS = set()
TOKEN = re.compile(r'0[xX][0-9a-fA-F]+[uU]?|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?[uUfF]?|[A-Za-z_]\w*|<<=|>>=|\+\+|--|&&|\|\||\^\^|<<|>>|[-+*/%&|^<>=!]=|\S')


def text(name):
    return (SH / name).read_text()


def fnv(s):
    h = 0xcbf29ce484222325
    for b in s.encode():
        h = (h ^ b) * 0x100000001b3 & (1 << 64) - 1
    return h


def stages():
    """Every shader string the game hands to the driver, with its stage."""
    out = []
    for p in sorted(SH.glob('*.vert')):
        out.append(('v', p.stem, p.read_text()))
    plain = [p.stem for p in sorted(SH.glob('*.frag'))]
    also = {'land': ['SOLID'], 'blade': ['DEFER'], 'cover': ['DEFER'], 'stone': ['DEFER'], 'set': ['DEFER', 'CUT'],
            'tree': ['DEFER', 'RELIEF', 'RELIEF PLAIN', 'DEFER RELIEF', 'DEFER RELIEF PLAIN', 'OUTLINE']}
    for name in plain:
        for v in [''] + also.get(name, []):
            head = ''.join(f'#define {d}\n' for d in v.split())
            out.append(('f', '_'.join([name] + v.lower().split()), head + text(name + '.frag')))
    # Small programs written inline beside the code that uses them.
    n = 0
    for h in sorted((ROOT / 'src').rglob('*.h')):
        for m in re.finditer(r'program\(quad_vert,\s*"((?:[^"\\]|\\.)*)"\)', h.read_text()):
            out.append(('f', f'inline{n}', m.group(1).encode().decode('unicode_escape')))
            n += 1
    return out


def tokens(stage, src):
    whole = ('#define PIXELS\n' if stage == 'f' else '') + text('common.glsl') + src
    done = subprocess.run(['clang', '-E', '-P', '-x', 'c', '-undef', '-nostdinc', '-Wno-everything', '-'],
                          input=whole, capture_output=True, text=True, check=True).stdout
    return TOKEN.findall(done)


def match(t, i, a, b):
    """Index just past the bracket that closes the one at i."""
    depth = 0
    while True:
        if t[i] == a:
            depth += 1
        elif t[i] == b:
            depth -= 1
            if not depth:
                return i + 1
        i += 1


def split(t, sep=','):
    out, depth, cur = [], 0, []
    for x in t:
        if x in '([{':
            depth += 1
        elif x in ')]}':
            depth -= 1
        if x == sep and not depth:
            out.append(cur)
            cur = []
        else:
            cur.append(x)
    return out + [cur] if cur else out


def join(t):
    s, was = [], ''
    for x in t:
        if was and (re.match(r'[\w.]', x) and re.match(r'[\w.]', was[-1]) and not (x == '.' or was == '.')
                    or was[-1] in '+-&|<>=!*/' and x[0] in '+-&|<>=*/'):
            s.append(' ')
        elif was and was[-1].isdigit() and x == '.':
            s.append(' ')
        s.append(x)
        was = x
        if x in ';{}':
            s.append('\n')
    return ''.join(s)


def shadows(t):
    """GLSL reads the outer x in `vec2 x=x;`, C++ would read the new one."""
    out, i = list(t), 0
    while i < len(out) - 3:
        if out[i] in TYPES or out[i] in ('float', 'int', 'uint', 'bool'):
            j = i + 1
            while j + 1 < len(out) and re.match(r'[A-Za-z_]', out[j]) and out[j + 1] == '=':
                name, k, depth = out[j], j + 2, 0
                while depth or out[k] not in (',', ';'):
                    depth += (out[k] in '([{') - (out[k] in ')]}')
                    if depth < 0:
                        break
                    if out[k] == name and out[k - 1] != '.':
                        out[k] = 'this->' + name
                    k += 1
                if out[k] != ',':
                    break
                j = k + 1
        i += 1
    return out


def body(t, stage, void=False):
    """Rewrite one function body or initialiser."""
    out, i = [], 0
    while i < len(t):
        x = t[i]
        if x == 'discard':
            out += ['{', 'discard_fragment', '(', ')', ';', 'return', ';', '}'] if void else ['discard_fragment', '(', ')']
        elif x in TYPES or x in ('float', 'int', 'uint'):
            y = TYPES.get(x, x)
            if i + 1 < len(t) and t[i + 1] == '[':  # an array constructor
                e = match(t, i + 1, '[', ']')
                if e < len(t) and t[e] == '(':
                    f = match(t, e, '(', ')')
                    out += ['{'] + body(t[e + 1:f - 1], stage) + ['}']
                    i = f
                    continue
            out.append(y)
        elif x == '^^':
            out.append('!=')
        elif x in RESERVED:
            out.append(x + '_')
        elif x in STRUCTS and i + 1 < len(t) and t[i + 1] == '(':
            e = match(t, i + 1, '(', ')')
            out += [x, '{'] + body(t[i + 2:e - 1], stage) + ['}']
            i = e
            continue
        else:
            out.append(x)
        i += 1
    return out


def wrapper(name, kind, vertex):
    return ('V' if vertex else '') + ('R' if name in REPEATS else '') + SAMPLERS[kind][0]


class Shader:
    def __init__(self, stage, name, src):
        self.stage, self.name, self.key = stage, name, fnv(src)
        self.uniforms, self.samplers, self.ins, self.outs = [], [], [], []
        self.consts, self.globals, self.funcs, self.structs = [], [], [], []
        t, i = tokens(stage, src), 0
        while i < len(t):
            loc = None
            if t[i] == 'struct':
                e = match(t, i + 2, '{', '}')
                STRUCTS.add(t[i + 1])
                self.structs.append('struct ' + t[i + 1] + '{' + join(body(t[i + 3:e - 1], stage)) + '};')
                i = e + 1
                continue
            if t[i] == 'layout':
                e = match(t, i + 1, '(', ')')
                loc = int(t[i + 4])
                i = e
            flat = t[i] == 'flat'
            i += flat
            j = i
            while t[j] not in (';', '{', '('):
                if t[j] == '=':
                    while t[j] != ';':
                        j = match(t, j, t[j], {'(': ')', '{': '}', '[': ']'}[t[j]]) if t[j] in '({[' else j + 1
                    break
                j += 1
            if t[j] == '(':
                e = match(t, j, '(', ')')
                if t[e] == ';':
                    i = e + 1
                    continue
                f = match(t, e, '{', '}')
                self.funcs.append((t[j - 1], t[i:j - 1], t[j + 1:e - 1], t[e + 1:f - 1]))
                i = f
                continue
            assert t[j] == ';', (name, t[i:j + 5])
            d = t[i:j]
            i = j + 1
            if not d:
                continue
            kind = d[0] if d[0] in ('uniform', 'in', 'out', 'const') else ''
            d = d[1:] if kind else d
            for part in split(d[1:]):
                if kind == 'uniform':
                    (self.samplers if d[0] in SAMPLERS else self.uniforms).append((part[0], d[0], int(part[2]) if len(part) > 1 else 0))
                elif kind in ('in', 'out'):
                    (self.ins if kind == 'in' else self.outs).append((part[0], TYPES.get(d[0], d[0]), loc, flat or d[0] in ('int', 'uint', 'ivec2', 'uvec4', 'uvec2')))
                else:
                    (self.consts if kind else self.globals).append((part[0], d[0], part[1:]))
        self.reach()

    def reach(self):
        """Keep what main can touch."""
        by = {}
        for f in self.funcs:
            by.setdefault(f[0], []).append(f)
        init = {c[0]: c[2] for c in self.consts + self.globals}
        seen, todo = set(), ['main']
        while todo:
            n = todo.pop()
            if n in seen:
                continue
            seen.add(n)
            for f in by.get(n, []):
                todo += [x for x in f[1] + f[2] + f[3] if x[0].isalpha() or x[0] == '_']
            todo += [x for x in init.get(n, []) if x[0].isalpha() or x[0] == '_']
        self.seen = seen
        for k in ('uniforms', 'samplers', 'consts', 'globals', 'funcs', 'outs') + (('ins',) if self.stage == 'f' else ()):
            setattr(self, k, [x for x in getattr(self, k) if x[0] in seen])

    def layout(self):
        """Offsets of the uniforms in this stage's block."""
        at, out = 0, []
        items = [(n, TYPES.get(t, t), c) for n, t, c in self.uniforms]
        for n, t, c in items:
            base, comp, size = LAYOUT[t]
            align = size if size < 16 else 16
            at = (at + align - 1) // align * align
            out.append((n, t, c, at, base, comp, size))
            at += size * max(c, 1)
        return out, max(16, (at + 15) // 16 * 16)

    def metal(self):
        v, s = self.stage == 'v', []
        fn = f'{self.stage}_{self.name}'
        w = s.append
        block, _ = self.layout()
        w(f'\nnamespace {fn}_ {{\nstruct U{{')
        for n, t, c, *_ in block:
            w(f' {t} {n}{f"[{c}]" if c else ""};')
        if not block:
            w(' float4 none_;')
        w('};')
        for n, t, init in self.consts:
            w(f'constant {TYPES.get(t, t)} {n}{join(body(init, self.stage))};')
        s += self.structs
        w('struct S{')
        for n, t, c in self.samplers:
            w(f' {wrapper(n, t, v)} {n};')
        for n, t, c, *_ in block:
            w(f' constant {t}* {n};' if c else f' {t} {n};')
        for n, t, loc, flat in self.ins + self.outs:
            w(f' {t} {n};')
        for n, t, init in self.globals:
            w(f' {TYPES.get(t, t)} {n}{join(body(init, self.stage))};')
        extra = {'gl_Position': 'float4', 'gl_FragCoord': 'float4', 'gl_FragDepth': 'float', 'gl_FrontFacing': 'bool',
                 'gl_VertexID': 'int', 'gl_InstanceID': 'int'}
        for n, t in extra.items():
            if n in self.seen:
                w(f' {t} {n};')
        if 'gl_ClipDistance' in self.seen:
            w(' float gl_ClipDistance[1];')
        for n, ret, args, code in self.funcs:
            params = []
            for a in split(args):
                a = [x for x in a if x != 'in']
                ref = a and a[0] in ('out', 'inout')
                if ref:
                    a = a[1:]
                a = body(a, self.stage)
                if a and a != ['void']:
                    params.append(('thread ' if ref else '') + a[0] + ('& ' if ref else ' ') + join(a[1:]))
            void = ret == ['void']
            w(f' INLINE {join(body(ret, self.stage))} {"main_" if n == "main" else n}({",".join(params)}){{{join(body(shadows(code), self.stage, void))}}}')
        # Constructor: textures cannot be left empty.
        args = [f'constant U& u'] + [f'{wrapper(n, t, v)} {n}_0' for n, t, c in self.samplers]
        init = [f'{n}({n}_0)' for n, t, c in self.samplers] + [f'{n}(u.{n})' for n, *_ in block]
        w(f' S({",".join(args)}){":" + ",".join(init) if init else ""}{{}}\n}};')
        # Stage structures.
        if v:
            if self.ins:
                w('struct In{')
                for n, t, loc, flat in self.ins:
                    assert loc is not None, (self.name, n)
                    w(f' {t} {n} [[attribute({loc})]];')
                w('};')
            w('struct Out{\n float4 pos_ [[position]];')
            if 'gl_ClipDistance' in self.seen:
                w(' float clip_ [[clip_distance,function_constant(CLIPS)]] [1];')
            for n, t, loc, flat in self.outs:
                w(f' {t} {n} [[user({n}_)]]{" [[flat]]" if flat else ""};')
            w('};')
        else:
            w('struct In{\n float4 pos_ [[position]];')
            for n, t, loc, flat in self.ins:
                w(f' {t} {n} [[user({n}_)]]{" [[flat]]" if flat else ""};')
            w('};\nstruct Out{')
            for n, t, loc, flat in self.outs:
                w(f' {t} {n} [[color({loc or 0})]];')
            if 'gl_FragDepth' in self.seen:
                w(' float depth_ [[depth(any)]];')
            if not self.outs and 'gl_FragDepth' not in self.seen:
                w(' float4 none_ [[color(0)]];')
            w('};')
        w('}')
        a = []
        if self.ins or not v:
            a.append(f'{fn}_::In in [[stage_in]]')
        if v:
            a += ['uint vid [[vertex_id]]', 'uint iid [[instance_id]]']
        elif 'gl_FrontFacing' in self.seen:
            a.append('bool front_ [[front_facing]]')
        a.append(f'constant {fn}_::U& u [[buffer(0)]]')
        for k, (n, t, c) in enumerate(self.samplers):
            a += [f'{SAMPLERS[t][1]} {n}_t [[texture({k})]]', f'sampler {n}_s [[sampler({k})]]']
        w(f'{"vertex" if v else "fragment"} {fn}_::Out {fn}({", ".join(a)}){{')
        w(f' {fn}_::S s({",".join(["u"] + ["{" + n + "_t," + n + "_s}" for n, t, c in self.samplers])});')
        for n, *_ in self.ins:
            w(f' s.{n}=in.{n};')
        if v:
            for n, e in (('gl_VertexID', 'vid'), ('gl_InstanceID', 'iid')):
                if n in self.seen:
                    w(f' s.{n}=int({e});')
        else:
            if 'gl_FragCoord' in self.seen:
                w(' s.gl_FragCoord=in.pos_;')
            if 'gl_FrontFacing' in self.seen:
                w(' s.gl_FrontFacing=front_;')
        for n, t, *_ in self.outs:
            w(f' s.{n}={t}(0);')
        w(f' s.main_();\n {fn}_::Out o;')
        for n, *_ in self.outs:
            w(f' o.{n}=s.{n};')
        if v:
            # Row 0 of every target is the bottom of the picture, as in
            # OpenGL, so each texture lookup and pixel address stays the same.
            w(' o.pos_=float4(s.gl_Position.x,-s.gl_Position.y,.5*(s.gl_Position.z+s.gl_Position.w),s.gl_Position.w);')
            if 'gl_ClipDistance' in self.seen:
                w(' if(CLIPS)o.clip_[0]=s.gl_ClipDistance[0];')
        else:
            if 'gl_FragDepth' in self.seen:
                w(' o.depth_=s.gl_FragDepth;')
            if not self.outs and 'gl_FragDepth' not in self.seen:
                w(' o.none_=float4(0);')
        w(' return o;\n}')
        return '\n'.join(s)


def main():
    all_ = [Shader(*s) for s in stages()]
    b = ROOT / 'build'
    b.mkdir(exist_ok=True)
    metal = (ROOT / 'rakt/prelude.metal').read_text() + ''.join(s.metal() for s in all_)
    (b / 'veyra.metal').write_text(metal)
    with open(b / 'programs.h', 'w') as f:
        p = lambda *a: print(*a, file=f)
        p('// Written by rakt/metalize.py.\n#pragma once')
        for s in all_:
            block, size = s.layout()
            fn = f'{s.stage}_{s.name}'
            p(f'static const gpu::Field {fn}_f[]={{' + ''.join(f'{{"{n}",{at},{base},{comp},{max(c, 1)},{sz}}},' for n, t, c, at, base, comp, sz in block) + '{}};')
            p(f'static const gpu::Slot {fn}_t[]={{' + ''.join(f'{{"{n}",{list(SAMPLERS).index(t)}}},' for n, t, c in s.samplers) + '{}};')
        p('static const gpu::Stage stages_[]={')
        for s in all_:
            block, size = s.layout()
            fn = f'{s.stage}_{s.name}'
            attr = sum(1 << x[2] for x in s.ins) if s.stage == 'v' else 0
            outs = sum(1 << (x[2] or 0) for x in s.outs) if s.stage == 'f' else 0
            p(f' {{0x{s.key:016x}ull,"{fn}",{size},{len(block)},{len(s.samplers)},{attr},{outs},{int("gl_ClipDistance" in s.seen)},{int("gl_FragDepth" in s.seen or "discard" in s.seen)},{fn}_f,{fn}_t}},')
        p('};')
    most = max(all_, key=lambda s: len(s.samplers))
    print(f'{len(all_)} shaders, {len(metal) // 1024} KB of Metal; most textures: {most.name} with {len(most.samplers)}')


if __name__ == '__main__':
    main()
