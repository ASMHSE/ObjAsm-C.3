# ==================================================================================================
# Title:   DiskView3D_Textures.py
# Purpose: Create the texture of DiskView3D in the folder of this script.
#          Only the standard library of Python 3 is needed.
# Usage:   python DiskView3D_Textures.py
# Note:    The picture repeats without a seam. It is gray: the program gives it its color.
# ==================================================================================================
import os, random, struct, zlib


def write(name, color):
    n = len(color)
    raw = b''.join(b'\0' + bytes(max(0, min(255, int(c + 0.5))) for p in row for c in p) for row in color)
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), name + '.png')
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 2, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def Plain():
    rnd, n = random.Random(3), 32
    write('Plain', [[(246 + rnd.random()*6,)*3 for _ in range(n)] for _ in range(n)])


if __name__ == '__main__':
    Plain()
