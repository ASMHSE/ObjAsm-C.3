# ==================================================================================================
# Title:   Canyon3D_Textures.py
# Purpose: Create the textures of Canyon3D and the masks of the sprites in the folder of this script.
#          Only the standard library of Python 3 is needed.
# Usage:   python Canyon3D_Textures.py [Name ...]
# Note:    The pictures repeat without a seam. Hull is gray: the program gives it its color by the
#          light. Ground, rock, water, trees and sky: see Common\Res\Scene_Pictures.c.
# ==================================================================================================
import math, os, random, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor


def noise(n, seed, cx, cy, octaves):
    """Value noise that repeats, as list of rows, 0..1. cx, cy: cells of the first octave."""
    out, amp, total = [[0.0]*n for _ in range(n)], 1.0, 0.0
    for o in range(octaves):
        rnd = random.Random(seed + 31*o)
        g = [[rnd.random() for _ in range(cx)] for _ in range(cy)]
        xs = []
        for x in range(n):
            f = x*cx/n; i = int(f); f -= i
            xs.append((i, (i + 1) % cx, f*f*(3 - 2*f)))
        for y in range(n):
            f = y*cy/n; j = int(f); f -= j; f = f*f*(3 - 2*f)
            a, b, row = g[j], g[(j + 1) % cy], out[y]
            for x, (i, k, t) in enumerate(xs):
                p = a[i] + (a[k] - a[i])*t
                q = b[i] + (b[k] - b[i])*t
                row[x] += amp*(p + (q - p)*f)
        total += amp; amp *= 0.55; cx *= 2; cy *= 2
        if max(cx, cy) > n: break
    return [[v/total for v in row] for row in out]

def smooth(v, a, b):
    t = min(1.0, max(0.0, (v - a)/(b - a)))
    return t*t*(3 - 2*t)

def mix(a, b, t):
    return tuple(p + (q - p)*t for p, q in zip(a, b))

def scale(c, f):
    return tuple(p*f for p in c)

def write(name, color):
    n = len(color)
    raw = b''.join(b'\0' + bytes(max(0, min(255, int(c + 0.5))) for p in row for c in p) for row in color)
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), name + '.png')
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 2, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def gray(v, tint=(1.0, 1.0, 1.0)):
    return tuple(v*t for t in tint)

def Hull():                                             # Painted metal: sheets of different sizes, screws, dirt in the wind
    n = 512; rnd = random.Random(5); a, b = noise(n, 11, 8, 8, 5), noise(n, 12, 48, 5, 4)
    sheets = []
    def cut(x0, y0, x1, y1):
        w, h = x1 - x0, y1 - y0
        if max(w, h) > 200 or max(w, h) > 90 and rnd.random() < 0.72:
            t = rnd.choice((0.35, 0.5, 0.62))
            if w > h: m = int(x0 + w*t); cut(x0, y0, m, y1); cut(m, y0, x1, y1)
            else: m = int(y0 + h*t); cut(x0, y0, x1, m); cut(x0, m, x1, y1)
        else: sheets.append((x0, y0, x1, y1, rnd.random()))
    cut(0, 0, n, n)
    out = [[None]*n for _ in range(n)]
    for x0, y0, x1, y1, p in sheets:
        for y in range(y0, y1):
            for x in range(x0, x1):
                e = min(x - x0, x1 - 1 - x, y - y0, y1 - 1 - y)
                v = 226 + 14*p + 20*(a[y][x] - 0.5) - 46*smooth(b[y][x], 0.56, 0.86)
                if e < 1: v *= 0.52
                elif e < 2: v *= 0.84
                elif 6 <= e < 8 and (x - x0) % 14 in (6, 7) and (y - y0) % 14 in (6, 7): v *= 0.72
                out[y][x] = gray(v)
    return out

def Plain():
    return [[(255, 255, 255)]*16 for _ in range(16)]

def Sprites():
    """8 masks with 128 x 128 bytes: 3 x smoke, glow, ring, flash, soft ball, streak"""
    n = 128; data = bytearray()
    for seed in (71, 72, 73):
        a, b = noise(n, seed, 4, 4, 5), noise(n, seed + 20, 9, 9, 3)
        for y in range(n):
            for x in range(n):
                r = math.hypot(x - 63.5, y - 63.5)/63.5
                v = (1 - smooth(r + 0.62*(a[y][x] - 0.5) + 0.2*(b[y][x] - 0.5), 0.38, 0.86))*(1 - smooth(r, 0.86, 1.0))
                data.append(int(255*v*(0.62 + 0.38*smooth(a[y][x], 0.3, 0.7))))
    ang = [random.Random(9).random() for _ in range(64)]
    for kind in 'glow ring flash ball streak'.split():
        for y in range(n):
            for x in range(n):
                dx, dy = (x - 63.5)/63.5, (y - 63.5)/63.5; r = math.hypot(dx, dy)
                if kind == 'glow': v = max(0, 1 - r)**2.6
                elif kind == 'ring': v = max(0.0, 1 - abs(r - 0.82)/0.14)**1.5 + 0.18*smooth(r, 0.2, 0.82)*(r < 0.82)
                elif kind == 'flash':
                    t = (math.atan2(dy, dx)/math.tau % 1)*32; i = int(t); f = t - i
                    s = ang[i % 32]*(1 - f) + ang[(i + 1) % 32]*f
                    v = max(0, 1 - r/(0.35 + 0.65*s))**1.1*1.3 + max(0, 1 - r)**3
                elif kind == 'ball': v = 1 - smooth(r, 0.55, 1.0)
                else: v = max(0, 1 - abs(dx)*1.05)*max(0, 1 - abs(dy)*14)**1.5 + max(0, 1 - 4*r)
                data.append(int(255*min(1.0, v)))
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Sprites.bin'), 'wb') as f: f.write(data)

NAMES = ('Hull', 'Plain', 'Sprites')

def make(name):
    r = globals()[name]()
    if r: write(name, r)
    return name

if __name__ == '__main__':
    with ProcessPoolExecutor() as pool:
        for n in pool.map(make, sys.argv[1:] or NAMES): print(n)
