"""Decode the game's ASTC textures for the OpenGL still camera.
Only needed on Macs with no Metal context. Requires texture2ddecoder.
"""
from pathlib import Path
from struct import unpack_from, pack
import texture2ddecoder

def convert(source, output):
    data = source.read_bytes()
    tag, width, height, levels = unpack_from('<4sIII', data)
    assert tag == b'PIC1' and 0 < width <= 4096 and 0 < height <= 4096
    size = ((width + 3) // 4) * ((height + 3) // 4) * 16
    pixels = texture2ddecoder.decode_astc(data[16:16+size], width, height, 4, 4)
    assert len(pixels) == width * height * 4
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('wb') as dst:
        dst.write(pack('<II', width, height))
        dst.write(pixels)

if __name__ == '__main__':
    for folder in ['armed', 'horde']:
        for path in sorted((Path('assets') / folder).glob('*.pic')):
            convert(path, Path('build/gl-preview') / (path.name + '.bgra'))
