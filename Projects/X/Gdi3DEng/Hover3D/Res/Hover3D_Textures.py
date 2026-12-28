# ==================================================================================================
# Title:   Hover3D_Textures.py
# Purpose: Create the textures of Hover3D in the folder of this script.
#          Only the standard library of Python 3 is needed.
# Usage:   python Hover3D_Textures.py [Name ...]
# Note:    512 x 512 pixels, CityWall 1024 x 1024. The pictures repeat without a seam. Ground, rocks
#          and skies are in Common\Res, see Scene_Pictures.c.
# ==================================================================================================
import math, os, random, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor

N = 512
R = range(N)

def noise(n, seed, cx, cy, octaves, keep=0.55):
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
        total += amp; amp *= keep; cx *= 2; cy *= 2
        if max(cx, cy) > n: break
    return [[v/total for v in row] for row in out]

def cells(n, seed, count):
    """Distance to the border between irregular plates [pixels], repeats."""
    rnd = random.Random(seed); s = n/count
    p = {(i, j): ((i + rnd.random())*s, (j + rnd.random())*s) for i in range(count) for j in range(count)}
    out = []
    for y in range(n):
        row = []; j = int(y/s)
        for x in range(n):
            i = int(x/s); a = b = 1e9
            for dj in (-1, 0, 1):
                for di in (-1, 0, 1):
                    q = p[(i + di) % count, (j + dj) % count]
                    qx = q[0] + n*((i + di)//count); qy = q[1] + n*((j + dj)//count); d = math.hypot(qx - x, qy - y)
                    if d < a: a, b = d, a
                    elif d < b: b = d
            row.append(b - a)
        out.append(row)
    return out

def smooth(v, a, b):
    t = min(1.0, max(0.0, (v - a)/(b - a)))
    return t*t*(3 - 2*t)

def mix(a, b, t): return tuple(p + (q - p)*t for p, q in zip(a, b))
def scale(c, f): return tuple(p*f for p in c)

def write(name, color):
    n = len(color)
    raw = b''.join(b'\0' + bytes(max(0, min(255, int(c + 0.5))) for p in row for c in p) for row in color)
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), name + '.png')
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 2, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))

# ---- Roads: x = across, y = along, 16 m --------------------------------------------------------

def road(seed, base, kerb, line, middle, dirt, wear, crack):
    fine, wide, worn, plates = noise(N, seed, 128, 128, 2, .8), noise(N, seed + 1, 4, 3, 6), noise(N, seed + 2, 12, 12, 5), cells(N, seed + 3, 5)
    bent = noise(N, seed + 4, 8, 8, 6)
    out = []
    for y in R:
        row = []
        for x in R:
            u = min(x, N - 1 - x); g = fine[y][x]; w = worn[y][x]
            c = scale(base, 0.62 + 0.34*g + 0.42*wide[y][x])
            c = mix(c, dirt, 0.55*smooth(wide[y][x]*0.6 + w*0.4 + 0.20*smooth(u, 90, 10), 0.50, 0.74))
            lane = math.exp(-((u - 150)/46)**2)                 # Darker where the gliders drive
            c = scale(c, 1 - 0.20*lane)
            d = plates[int(y + 70*(bent[y][x] - 0.5)) % N][int(x + 70*(bent[y][(x + 77) % N] - 0.5)) % N]            # Cracks, filled with tar
            if crack: c = scale(c, 1 - crack*smooth(d, 3.2, 0.4)*smooth(wide[(y + 200) % N][x], 0.40, 0.55))
            paint = smooth(wear + 0.30*(g - 0.5), 0.30, 0.52) if w > 0.62 else 1.0
            if u < 14: c = mix(c, scale(kerb[(y // 64) % 2], 0.76 + 0.3*g), 0.95*max(paint, .55)); c = scale(c, .55 if u >= 12 or y % 64 < 2 else 1)
            elif 22 <= u < 29: c = mix(c, scale(line, 0.80 + 0.25*g), 0.88*paint)
            elif u >= 253 and y % 256 < 128: c = mix(c, scale(middle, 0.80 + 0.25*g), 0.85*paint)
            if y < 3: c = scale(c, 0.70)
            row.append(c)
        out.append(row)
    return out

def Road(): return road(5, (112, 106, 102), ((196, 52, 38), (222, 216, 206)), (226, 220, 204), (226, 190, 84), (168, 136, 100), .55, .55)
def CityRoad(): return road(25, (66, 68, 76), ((226, 60, 170), (70, 30, 68)), (150, 235, 255), (222, 222, 230), (44, 46, 54), .80, .40)
def IceRoad():
    a, b, p, q, t = noise(N, 45, 48, 48, 3), noise(N, 46, 4, 3, 6), cells(N, 47, 4), cells(N, 48, 9), noise(N, 49, 10, 10, 4)
    out = []
    for y in R:
        row = []
        for x in R:
            u = min(x, N - 1 - x); k = t[y][x] - 0.5
            c = mix((62, 92, 124), (128, 164, 194), smooth(b[y][x], 0.30, 0.72)); c = scale(c, 0.86 + 0.26*a[y][x])
            i, j = int(y + 60*k) % N, int(x + 60*(t[y][(x + 77) % N] - 0.5)) % N
            for d, w, s in ((p[i][j], 5, .55), (q[i][j], 2.4, .30)):    # White cracks in the ice
                c = mix(c, (212, 230, 242), s*smooth(d, w, 0))
            c = mix(c, (232, 240, 248), 0.85*smooth(b[(y + 97) % N][x]*0.7 + 0.30*smooth(u, 80, 0), 0.52, 0.70))   # Snow
            if u < 14: c = mix(c, (36, 84, 176) if (y // 64) % 2 else (236, 242, 250), .85)
            elif 22 <= u < 29: c = mix(c, (24, 60, 140), .6)
            elif u >= 253 and y % 256 < 128: c = mix(c, (246, 134, 48), .8)
            row.append(c)
        out.append(row)
    return out

# ---- Barriers: x = height, y = along the track --------------------------------------------------

def barrier(seed, base, stripe, dark, snow=None):
    a, b, f = noise(N, seed, 8, 8, 6), noise(N, seed + 1, 3, 40, 4), noise(N, seed + 2, 128, 128, 2, .8)
    out = []
    for y in R:
        row = []
        for x in R:
            c = scale(base, 0.70 + 0.34*a[y][x] + 0.16*f[y][x])
            c = scale(c, 1 - 0.42*smooth(b[y][x], 0.50, 0.78)*smooth(x, 420, 60))   # Rain marks
            c = scale(c, 0.55 + 0.45*smooth(x, 0, 70))                              # Dirt at the bottom
            if 302 < x < 390:
                s = (y + x*0.6) % 128 < 64
                c = scale(stripe[0 if s else 1], 0.74 + 0.36*a[y][x])
            elif 294 < x < 398: c = dark
            if snow and x > 400: c = mix(c, snow, smooth(a[y][x], .30, .46))
            if y % 256 < 5: c = scale(c, 0.42)                                      # Joints and bolts
            elif y % 256 < 9: c = scale(c, 1.16)
            if (x % 128 - 64)**2 + (y % 256 - 24)**2 < 30: c = scale(c, 0.5)
            row.append(c)
        out.append(row)
    return out

def Barrier(): return barrier(7, (172, 164, 152), ((236, 126, 34), (52, 48, 46)), (46, 44, 44))
def IceBarrier(): return barrier(47, (150, 164, 180), ((40, 92, 184), (232, 238, 246)), (50, 62, 84), (240, 246, 252))
def CityBarrier():
    c = barrier(27, (92, 95, 108), ((92, 95, 108), (92, 95, 108)), (30, 40, 56))
    for y in R:
        for x in range(294, 399):                                                   # Tube of light
            d = abs(x - 346); c[y][x] = mix(scale(c[y][x], .4), (120, 244, 255), smooth(d, 44, 14)) if y % 256 > 8 else (30, 36, 44)
            if d < 8 and y % 256 > 8: c[y][x] = (232, 255, 255)
    return c

# ---- Signs ---------------------------------------------------------------------------------------

def Boost():
    a = noise(N, 61, 32, 32, 4); out = []
    for y in R:
        row = []
        for x in R:
            d = (y + abs(x - 255.5)*0.8) % 170; e = min(d, 78 - d)                  # Arrows in the direction of +y
            c = scale((62, 48, 40), 0.7 + 0.5*a[y][x])
            c = mix(c, (255, 150, 30), 0.65*smooth(e, -26, 2)); c = mix(c, (255, 236, 150), smooth(e, 0, 16))
            if min(x, N - 1 - x) < 18: c = mix((255, 176, 60), (255, 246, 200), smooth(abs(min(x, N - 1 - x) - 9), 9, 2))
            row.append(c)
        out.append(row)
    return out

def Shield():
    a = noise(N, 62, 32, 32, 4); out = []
    for y in R:
        row = []
        for x in R:
            u, v = abs(x - 255.5), abs(y % 256 - 127.5); e = max(min(24 - u, 80 - v), min(24 - v, 80 - u))
            c = scale((24, 58, 54), 0.7 + 0.5*a[y][x])
            c = mix(c, (30, 220, 150), 0.6*smooth(e, -26, 2)); c = mix(c, (214, 255, 236), smooth(e, 0, 14))
            if min(x, N - 1 - x) < 18: c = mix((40, 220, 160), (220, 255, 240), smooth(abs(min(x, N - 1 - x) - 9), 9, 2))
            row.append(c)
        out.append(row)
    return out

def Arrow():
    a = noise(N, 63, 8, 8, 6); out = []
    for y in R:
        row = []
        for x in R:
            d = (x + abs(y - 255.5)*0.8) % 256                                      # Points to the right
            c = (240, 236, 226) if d < 116 else (184, 34, 28)
            if min(x, N - 1 - x, y, N - 1 - y) < 24: c = (48, 48, 54)
            row.append(scale(c, 0.80 + 0.32*a[y][x]))
        out.append(row)
    return out

def Checker():
    a = noise(N, 64, 12, 12, 5)
    return [[scale((232, 232, 226) if (x // 64 + y // 64) % 2 else (32, 32, 36), 0.78 + 0.34*a[y][x]) for x in R] for y in R]

def Plant():                                            # Skin of a cactus: ribs with thorns
    a = noise(N, 9, 16, 8, 5); out = []
    for y in R:
        row = []
        for x in R:
            r = abs(math.sin(x/N*math.pi*10)); c = scale((86, 118, 72), 0.42 + 0.58*r**0.7 + 0.30*a[y][x])
            if r > 0.985 and (y + 13*(x // 51)) % 26 < 5: c = (206, 196, 150)
            row.append(c)
        out.append(row)
    return out

def CityWall():                                         # 16 x 16 windows, 56 m
    n = 1024; rnd = random.Random(23); a, f = noise(n, 24, 8, 8, 6), noise(n, 28, 256, 256, 2, .8); room = {}
    for j in range(16):
        floor = rnd.random() < 0.18                     # Offices: the whole floor has light
        for i in range(16):
            v = rnd.random(); warm = mix((255, 178, 86), (255, 226, 172), rnd.random()); c = None
            if floor: c = (206, 226, 240) if v < 0.86 else None
            elif v < 0.24: c = warm
            elif v < 0.30: c = scale(warm, 0.42)
            elif v < 0.33: c = (110, 160, 230)          # Television
            room[i, j] = (c, rnd.random(), rnd.random())
    out = []
    for y in range(n):
        row = []; j, v = y // 64, y % 64
        for x in range(n):
            i, u = x // 64, x % 64; c = scale((50, 50, 58), 0.62 + 0.55*a[y][x] + 0.18*f[y][x])
            if v < 4: c = scale(c, 1.35)                # Ledge and its shadow
            elif v < 9: c = scale(c, 0.55)
            if 11 <= u < 53 and 13 <= v < 51:
                light, p, q = room[i, j]
                if u < 13 or u >= 51 or v < 15 or v >= 49 or 31 <= u < 33: c = scale(c, 0.45)
                elif light:                             # Ceiling is brighter, some curtains and furniture
                    c = scale(light, 1.0 - 0.40*(v - 15)/34 - 0.12*abs(u - 32)/20)
                    if p < 0.35 and (u - 13 < 38*q*0.5 or 51 - u < 38*q*0.5): c = scale(c, 0.55 + 0.10*(u % 4 < 2))
                    elif p > 0.70 and v > 49 - 16*q and abs(u - 20 - 24*q) < 6: c = scale(c, 0.30)
                else: c = mix((14, 16, 24), (40, 42, 58), smooth(v, 49, 13)*(0.5 + 0.5*q))   # Sky in the glass
            elif 11 <= u < 53 and 51 <= v < 54: c = scale(c, 1.45)
            row.append(c)
        out.append(row)
    return out

def Tunnel():                                           # x = height, y runs along the track
    a, b = noise(N, 52, 8, 8, 6), noise(N, 53, 3, 48, 4); out = []
    for y in R:
        row = []
        for x in R:
            c = scale((146, 146, 148), 0.66 + 0.45*a[y][x]); c = scale(c, 1 - 0.40*smooth(b[y][x], 0.48, 0.78))
            if x % 128 < 5 or y % 256 < 6: c = scale(c, 0.45)
            elif x % 128 < 9 or y % 256 < 10: c = scale(c, 1.18)
            u, v = abs(x % 128 - 64), abs(y % 256 - 128)
            if u < 14 and v < 92: c = mix((60, 60, 62), (255, 244, 212), smooth(u, 13, 8)*smooth(v, 90, 84))
            row.append(c)
        out.append(row)
    return out

def Snow():                                             # Mean value 161 like Soil.jpg, only weak contrast
    a, b, c = noise(N, 301, 5, 5, 6), noise(N, 302, 40, 40, 3), noise(N, 303, 9, 4, 5); out = []
    for y in range(N):
        row = []
        for x in range(N):
            v = 161 + 26*(a[y][x] - 0.5) + 16*(b[y][x] - 0.5) + 20*(c[y][x] - 0.5)
            row.append((v - 2, v, v + 3))
        out.append(row)
    return out

def Lamp():
    return [[(255, 240, 214)]*16 for _ in range(16)]

NAMES = ['Lamp', 'Snow', 'Road', 'Barrier', 'Boost', 'Shield', 'Arrow', 'Checker', 'Plant', 'Tunnel', 'CityWall', 'CityRoad', 'CityBarrier', 'IceRoad', 'IceBarrier']

def make(name):
    write(name, globals()[name]())
    return name

if __name__ == '__main__':
    with ProcessPoolExecutor() as pool:
        for n in pool.map(make, sys.argv[1:] or NAMES): print(n)
