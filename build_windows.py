#!/usr/bin/env python3
"""Cross-build Veyra for Win64 with Clang and LLVM's COFF linker."""
import argparse
import collections
import hashlib
import os
import pathlib
import re
import shutil
import struct
import subprocess
import sys

Path = pathlib.Path
ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'build' / 'windows'
BIN = OUT / 'Veyra.exe'

def run(cmd, cwd=ROOT):
    subprocess.run([str(x) for x in cmd], cwd=cwd, check=True)

def find_lld():
    """An ordinary LLVM install or the linker shipped with rustup both work."""
    if os.environ.get('VEYRA_LLD'):
        link = Path(os.environ['VEYRA_LLD'])
    elif shutil.which('lld-link'):
        link = Path(shutil.which('lld-link'))
    else:
        rustup = Path(os.environ.get('RUSTUP_HOME', str(Path.home()/'.rustup')))
        candidates = sorted(rustup.glob('toolchains/*/lib/rustlib/*/bin/rust-lld*'))
        if not candidates:
            raise SystemExit('Install LLVM lld-link, or set VEYRA_LLD to the path of rust-lld.')
        link = next((file for file in candidates if 'stable-' in str(file)),candidates[0])
    return [link] if link.stem == 'lld-link' else [link,'-flavor','link']

def libraries(link):
    # The source names the DLL once in each platform declaration.
    # There is no vendored SDK, and no import library redistribution.
    modules=collections.defaultdict(set)
    for line in (ROOT/'src/windows_api.h').read_text().splitlines():
        if line.startswith('IMPORT('):
            dll,_,symbol,_=line[7:].split(',',3)
            modules[dll].add(symbol)
    modules['msvcrt'].update('sin cos sqrt floor pow exp atan2 tan sprintf fopen fread fwrite fclose getenv strlen'.split())
    for dll,symbols in modules.items():
        data=f'LIBRARY {dll}.dll\nEXPORTS\n'+'\n'.join(sorted(symbols))+'\n'
        (OUT/(dll+'.def')).write_text(data)
        run(link+['/lib','/machine:x64','/def:'+dll+'.def','/out:'+dll+'.lib'], OUT)
    return modules

def verify(path):
    """Reject malformed Win64 images and undeclared non-system imports."""
    pe=path.read_bytes()
    def unpack(at,fmt):
        return struct.unpack_from('<'+fmt,pe,at)
    def check(ok,reason):
        if not ok: raise ValueError(reason)
    check(pe[:2]==b'MZ','Missing PE header')
    base=unpack(60,'I')[0]
    check(pe[base:base+4]==b'PE\0\0','Unknown image format')
    machine,count,_,_,_,optional,flags=unpack(base+4,'HHIIIHH')
    check(machine==0x8664 and flags&2 and not flags&0x2000,'Need x86-64 GUI executable')
    start=base+24
    check(unpack(start,'H')[0]==0x20b,'Need PE32+')
    entry=unpack(start+16,'I')[0]
    subsystem,dll_flags=unpack(start+68,'HH')
    check(subsystem==2 and dll_flags&0x160==0x160,'Wrong GUI subsystem or missing image protections')
    sections=[]
    for i in range(count):
        name,size,addr,raw_size,raw_offset,_,_,_,_,attrs=unpack(start+optional+40*i,'8sIIIIIIHHI')
        check(raw_offset+raw_size<=len(pe),'Truncated PE section')
        check(not (attrs&0x20000000 and attrs&0x80000000),'Writable and executable code')
        sections.append((addr,size,raw_size,raw_offset,attrs))
    def offset(rva):
        for addr,size,raw_size,raw_offset,attrs in sections:
            if addr<=rva<addr+raw_size: return raw_offset+rva-addr
        raise ValueError(f'Bad PE address {rva}')
    check(any(addr<=entry<addr+raw_size and attrs&0x20000000 for addr,size,raw_size,_,attrs in sections),'No valid entry point')
    def cstr(n):
        return pe[n:pe.index(bytes(1),n)].decode('ascii')
    pos=offset(unpack(start+120,'I')[0])
    imports={}
    while True:
        thunk,_,_,name,first=unpack(pos,'IIIII')
        if not name: break
        key=cstr(offset(name)).lower()
        cursor=offset(thunk or first)
        symbols=[]
        while True:
            symbol=unpack(cursor,'Q')[0]
            if not symbol: break
            check(not (symbol>>63),'Unexpected ordinal import')
            symbols.append(cstr(offset(symbol)+2))
            cursor+=8
        imports[key]=sorted(symbols)
        pos+=20
    expected={
        'kernel32.dll':{'ExitProcess','CreateThread','GetProcAddress'},
        'user32.dll':{'CreateWindowExA','RegisterRawInputDevices','DispatchMessageA'},
        'gdi32.dll':{'SwapBuffers','ChoosePixelFormat','SetPixelFormat'},
        'opengl32.dll':{'wglGetProcAddress','wglMakeCurrent','wglCreateContext'},
        'winmm.dll':{'waveOutOpen','waveOutWrite','waveOutClose'},
        'msvcrt.dll':{'_wfopen','fread','fwrite','sin','cos'},
    }
    check(imports.keys()==expected.keys(),'Unexpected DLL dependencies')
    for dll,must_have in expected.items():
        check(must_have.issubset(imports[dll]),'Required symbols missing in '+dll)
    for name in [b'wglCreateContextAttribsARB',b'glDrawArraysInstanced',b'glBindVertexArray',b'glGenFramebuffers',b'#version 410 core']:
        check(name in pe,'Missing renderer symbol or shader: '+name.decode())
    check(unpack(start+112+8*2,'I')[0]!=0,'Missing embedded Windows manifest')
    lines=['Veyra.exe | Windows x86-64 | PE32+ | GUI','Static build checks only. Playtest on Windows required.',
           str(len(pe))+' bytes','SHA-256 '+hashlib.sha256(pe).hexdigest()]
    for dll,functions in sorted(imports.items()): lines.append(dll+'  '+', '.join(functions))
    (path.parent/'windows-check.txt').write_text('\n'.join(lines)+'\n')
    print('\n'.join(lines))

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--reuse-packed',action='store_true',help='Use an up-to-date build/packed.h from the Mac build.')
    parser.add_argument('--verify-only',action='store_true',help='Inspect an existing built executable.')
    args=parser.parse_args()
    if not args.verify_only:
        OUT.mkdir(parents=True,exist_ok=True)
        if not args.reuse_packed: run([sys.executable,'bake.py'])
        if not (ROOT/'src/sound.h').exists(): raise SystemExit('Missing shared sound engine')
        compiler=os.environ.get('CXX','clang++')
        link=find_lld()
        run([compiler,'-target','x86_64-pc-windows-msvc','-std=c++17','-O3','-fno-math-errno',
             '-ffp-contract=off','-ffreestanding','-fno-rtti','-fno-exceptions','-funwind-tables',
             '-c','src/windows.cpp','-o','build/windows/veyra.obj'])
        modules=libraries(link)
        run(link+['/entry:startVeyra','/subsystem:windows,6.02','/machine:x64','/nodefaultlib',
                  '/nxcompat','/dynamicbase','/highentropyva','/manifest:embed','/brepro','/opt:ref',
                  '/out:Veyra.exe','veyra.obj']+[dll+'.lib' for dll in modules], OUT)
    verify(BIN)

if __name__=='__main__': main()
