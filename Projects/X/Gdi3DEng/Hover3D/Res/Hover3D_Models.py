# ==================================================================================================
# Title:   Hover3D_Models.py
# Purpose: Create the gliders of Hover3D: Models.bin in the folder of this script.
#          Only the standard library of Python 3 is needed. The class Model and the format of the file
#          are in Canyon3D\Res\Canyon3D_Models.py.
# Usage:   python Hover3D_Models.py
# Note:    Units: meters, x = right, y = up, z = front. Two models: a fine and a simple
#          shape. The flames begin at (+-1.52, 0.14, -2.3) and (0, 0.32, -2.3).
# ==================================================================================================
import math, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', '..', 'Canyon3D', 'Res'))
from Canyon3D_Models import Model, smooth, GLOSS, GLASS, WHITE, DARK, STEEL, BLACK, GRAY

PAINT = (1020, 1020, 1020)                             # Larger than any color: the game paints these parts
FIRE, TAIL, LAMP = (255, 176, 96), (255, 50, 34), (255, 250, 232)
CARBON = (38, 40, 46)
GLOSS.update({PAINT: .80, WHITE: .62, CARBON: .42, STEEL: .55, GRAY: .5})

def Glider(fine):
    paint = PAINT
    m = Model(3.0, fine=1.0 if fine else .5)
    # Body, canopy, spine
    soft = smooth if fine else list
    m.loft(soft([(3.35, 0, .20, .05, .04, 2), (2.7, 0, .22, .20, .11, 2.2), (1.7, 0, .27, .40, .21, 2.4), (.5, 0, .32, .55, .30, 2.6),
            (-.9, 0, .33, .56, .33, 2.8), (-1.9, 0, .32, .42, .28, 2.8), (-2.15, 0, .32, .34, .24, 2.6)]), paint, 14)
    m.loft(soft([(1.75, 0, .42, .05, .03, 2), (1.25, 0, .52, .22, .16, 2), (.45, 0, .60, .32, .27, 2), (-.3, 0, .62, .27, .24, 2), (-.75, 0, .62, .12, .12, 2)]), GLASS, 12)
    m.loft([(-.45, 0, .62, .20, .18, 2.4), (-.75, 0, .68, .25, .22, 2.6), (-1.5, 0, .62, .18, .16, 2.4), (-2.05, 0, .52, .08, .07, 2)], CARBON, 10)
    # Engines: body with an open front, rings, nozzle
    m.loft([(1.55, 1.52, .14, .27, .25, 2.2), (1.35, 1.52, .14, .33, .31, 2.2), (.6, 1.52, .14, .37, .35, 2.3), (-.7, 1.52, .14, .37, .35, 2.3), (-1.7, 1.52, .14, .31, .30, 2)], paint, 12, mirror=True)
    m.tube((1.52, .14, 1.56), (1.52, .14, 1.50), .22, .22, BLACK, 12, mirror=True)
    m.ball((1.52, .14, 1.50), .12, STEEL, 8, 4, squash=(1, 1, 2.2), mirror=True)
    m.torus_pair((1.52, .14, 1.52), .255, .035, STEEL, 14, 4)
    m.tube((1.52, .14, -1.62), (1.52, .14, -2.22), .30, .24, CARBON, 12, mirror=True)
    m.torus_pair((1.52, .14, -2.22), .225, .035, STEEL, 14, 4)
    m.tube((1.52, .14, -2.235), (1.52, .14, -2.20), .19, .19, FIRE, 14, 1.0, True)
    m.torus_pair((1.52, .14, -.95), .362, .030, STEEL, 14, 4)
    m.tube((0, .32, -2.12), (0, .32, -2.36), .24, .19, CARBON, 14); m.tube((0, .32, -2.375), (0, .32, -2.34), .15, .15, FIRE, 12, 1.0)
    # Wings between body and engines, canards, fins
    m.wing((.42, .30, .75, -1.55, .20), (1.30, .16, .20, -1.45, .13), WHITE)
    m.wing((.62, .285, .30, -1.2, .215), (.86, .245, .16, -1.2, .195), paint)
    m.wing((.30, .24, 2.25, 1.62, .08), (1.12, .16, 1.78, 1.50, .04), WHITE); m.wing((1.10, .06, 1.90, 1.46, .035), (1.14, .34, 1.74, 1.46, .025), paint)
    m.wing((1.52, .42, -.85, -1.95, .10), (1.72, 1.24, -1.75, -2.25, .05), paint); m.wing((1.64, .92, -1.40, -2.13, .085), (1.69, 1.12, -1.62, -2.20, .068), WHITE)
    m.wing((1.70, .02, -.2, -1.5, .10), (2.12, -.16, -.9, -1.5, .04), CARBON)
    if fine:
        m.wing((0, .74, -1.1, -1.95, .07), (0, 1.02, -1.65, -2.05, .03), paint, False)
        m.box(.42, .565, -.55, .50, .60, .35, WHITE, .8, mirror=True)                       # Air slits and rails
        for z in (-.95, -1.12, -1.29, -1.46): m.box(.10, .60, z, .34, .635, z + .06, BLACK, mirror=True)
        for z in (.35, .10, -.15): m.box(1.40, .475, z, 1.64, .505, z + .10, BLACK, mirror=True)
        m.tube((.50, .10, .4), (1.30, .02, .1), .035, .035, STEEL, 8, mirror=True); m.tube((.50, .16, -1.2), (1.30, .02, -1.3), .035, .035, STEEL, 8, mirror=True)
        m.ball((.27, .215, 2.32), .06, LAMP, 6, 4, 1.0, (.8, .6, 1.6), True)               # Head light
        m.box(.28, .47, -2.10, .40, .53, -2.03, TAIL, glow=1.0, mirror=True); m.box(1.69, 1.18, -2.27, 1.73, 1.235, -2.12, TAIL, glow=1.0, mirror=True)
        m.box(.20, -.035, -1.5, .40, -.005, 1.3, DARK, mirror=True); m.box(1.42, -.235, -1.2, 1.62, -.205, .9, DARK, mirror=True)   # Magnets
        m.tube((.12, .84, -.95), (.10, 1.16, -1.15), .012, .006, BLACK, 5)                  # Antenna
    return m

def torus_pair(s, c, R, r, color, n, k):
    s.torus(c, R, r, color, round(n*min(s.fine, 1.2)), k); s.torus((-c[0], c[1], c[2]), R, r, color, round(n*min(s.fine, 1.2)), k)
Model.torus_pair = torus_pair

if __name__ == '__main__':
    head, body = b'', b''; start = 4 + 20*2; start += -start % 16
    for f in (True, False):
        v, i, r = Glider(f).data(); a = start + len(body)
        body += b''.join(struct.pack('<12f', *e) for e in v); b = start + len(body)
        body += struct.pack('<%dH' % len(i), *i); body += b'\0'*(-len(body) % 16)
        head += struct.pack('<4If', len(v), len(i)//3, a, b, r)
        print('%s %5u vertices %5u triangles  radius %.1f' % ('fine  ' if f else 'simple', len(v), len(i)//3, r))
    data = struct.pack('<I', 2) + head
    with open(os.path.join(HERE, 'Models.bin'), 'wb') as f: f.write(data + b'\0'*(start - len(data)) + body)
