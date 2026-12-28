# ==================================================================================================
# Title:   Flight3D_Textures.py
# Purpose: Create the small textures of Flight3D in the folder of this script. Only the standard library of Python 3 is needed.
# Usage:   python Flight3D_Textures.py
# Note:    The sky, the fields, the trees and the structures come from Flight3D_Pictures.c.
#          Sprites.bin: masks of 128 x 128 BYTEs, smoke and turning propeller.
# ==================================================================================================
import math, os, random, struct, zlib

HERE = os.path.dirname(os.path.abspath(__file__))

def save(name, size, pix):
    raw = b''.join(b'\0' + bytes(pix[y*size*3:(y + 1)*size*3]) for y in range(size))
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    with open(os.path.join(HERE, name), 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', size, size, 8, 2, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
    print(name)

class Noise:
    """Smooth noise that repeats after n cells"""
    def __init__(s, n, seed):
        r = random.Random(seed); s.n, s.v = n, [[r.random() for _ in range(n)] for _ in range(n)]
    def at(s, x, y):
        x *= s.n; y *= s.n; i, j = int(x), int(y); fx, fy = x - i, y - j
        fx, fy = fx*fx*(3 - 2*fx), fy*fy*(3 - 2*fy); n = s.n; i %= n; j %= n; k, l = (i + 1) % n, (j + 1) % n
        a = s.v[j][i] + (s.v[j][k] - s.v[j][i])*fx; b = s.v[l][i] + (s.v[l][k] - s.v[l][i])*fx
        return a + (b - a)*fy

def clip(v): return 0 if v < 0 else 255 if v > 255 else int(v)

def simple(name, size, fn):
    pix = bytearray()
    for y in range(size):
        for x in range(size): pix += bytes(clip(v) for v in fn(x, y, (x + .5)/size, (y + .5)/size))
    save(name, size, pix)

DIGITS = {'3': ('111', '001', '111', '001', '111'), '6': ('111', '100', '111', '101', '111'),
          '1': ('010', '110', '010', '010', '111'), '8': ('111', '101', '111', '101', '111'),
          '0': ('111', '101', '101', '101', '111'), '2': ('111', '001', '111', '100', '111'),
          '5': ('111', '100', '111', '001', '111'), '7': ('111', '001', '001', '010', '010'),
          '9': ('111', '101', '111', '001', '111')}

def runway(text):
    """30 m x 60 m, the front of the approach is the lower edge. text = number, None: only the middle line"""
    tar = Noise(32, 21); fine = Noise(128, 22); r = random.Random(23)
    def fn(x, y, u, v):
        g = 102 + 10*(tar.at(u, v) - .5) + 13*(fine.at(u, v) - .5) + r.uniform(-7, 7)
        a, b = u*30, (1 - v)*60                                 # meters from the left edge, from the beginning
        white = .5 < a < 1.1 or 28.9 < a < 29.5
        if text is None: white |= abs(a - 15) < .35 and 12 < b < 42
        else:
            white |= 3 < b < 24 and (2.4 < a < 12.6 or 17.4 < a < 27.6) and int((a - 2.4)/1.275) % 2 == 0
            for n, ch in enumerate(text):
                i, j = int((a - 9.5 - n*6)/1.45), int((b - 31)/2.2)
                if a - 9.5 - n*6 >= 0 and 0 <= i < 3 and b >= 31 and 0 <= j < 5: white |= DIGITS[ch][4 - j][i] == '1'
            white |= abs(a - 15) < .35 and b > 50
            g -= 16*max(0, 1 - abs(abs(a - 15) - 3.5)/3)*(b > 40)
        w = 212 + 24*(fine.at(v, u) - .5)
        return (w, w, w) if white else (g, g, g*1.03)
    return fn

if __name__ == '__main__':
    puff = Noise(9, 41); fluff = Noise(24, 42); masks = bytearray()
    for y in range(128):
        for x in range(128):
            d = math.hypot(x - 63.5, y - 63.5)/63; n = .6*puff.at(x/128, y/128) + .4*fluff.at(x/128, y/128)
            masks.append(clip(330*max(0, 1 - d)**.8*(.35 + n) if d < 1 else 0))
    for y in range(128):
        for x in range(128):
            d = math.hypot(x - 63.5, y - 63.5)/63
            masks.append(0 if d > 1 else clip(120 + 60*d + (75 if .9 < d < .97 else 0)))
    with open(os.path.join(HERE, 'Sprites.bin'), 'wb') as f: f.write(masks)
    big, mid, small = Noise(8, 31), Noise(32, 32), Noise(128, 33); r = random.Random(34)
    def grass(x, y, u, v):
        f = 1 + .22*(big.at(u, v) - .5) + .35*(mid.at(u, v) - .5) + .4*(small.at(u, v) - .5) + r.uniform(-.09, .09)
        return 102*f, 118*f, 62*f
    simple('Grass.png', 256, grass)
    def asphalt(x, y, u, v):
        g = 112 + 8*(mid.at(u, v) - .5) + 14*(small.at(u, v) - .5) + r.uniform(-8, 8) - (30 if x < 2 or y < 2 else 0)
        return g, g, g*1.02
    simple('Asphalt.png', 256, asphalt)
    def hull(x, y, u, v):                                   # White paint: hardly visible dirt, thin gaps between the sheets
        f = 236 + 14*(big.at(u, v) - .5) + 6*(mid.at(u, v) - .5) + r.uniform(-2, 2)
        if x % 256 == 0 or y % 256 == 0: f -= 34
        elif x % 256 in (3, 253) and y % 16 == 8 or y % 256 in (3, 253) and x % 16 == 8: f -= 14   # rivets
        return f, f, f
    simple('Hull.png', 512, hull)
    simple('Runway.png', 256, runway(None))
    for n in ('36', '18', '05', '23', '09', '27'): simple('Run%s.png' % n, 512, runway(n))
