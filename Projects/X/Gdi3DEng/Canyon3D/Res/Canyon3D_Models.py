# ==================================================================================================
# Title:   Canyon3D_Models.py
# Purpose: Create the shapes of Canyon3D: Models.bin in the folder of this script.
#          Only the standard library of Python 3 is needed.
# Usage:   python Canyon3D_Models.py
# Note:    Units: meters, x = right, y = up, z = front. Corners are clockwise, seen from outside.
#          File: DWORD count, then for each model DWORD vertices, triangles, offset of the vertices,
#          offset of the indices (WORDs), REAL4 radius. Vertex: x y z u, nx ny nz v, b g r glow.
#          glow < 0: gloss, the surface reflects the sky.
#          The order of the models is the one of MODEL_xxx in Canyon3D_Models.inc.
# ==================================================================================================
import math, os, random, struct

def sub(a, b): return tuple(p - q for p, q in zip(a, b))
def cross(a, b): return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])
def dot(a, b): return sum(p*q for p, q in zip(a, b))
def unit(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return tuple(p/l for p in a)

def smooth(z):
    """Sections of loft(): add rounder ones between them"""
    if len(z) < 3: return z
    r = []
    for i in range(len(z) - 1):
        a, b, c, d = z[max(i - 1, 0)], z[i], z[i + 1], z[min(i + 2, len(z) - 1)]; r.append(b)
        for t in (1/3, 2/3):
            q = [b[0] + (c[0] - b[0])*t]
            for k in range(1, 6):
                s0 = (c[k] - a[k])/(c[0] - a[0])*(c[0] - b[0]); s1 = (d[k] - b[k])/(d[0] - b[0])*(c[0] - b[0]); e = c[k] - b[k]
                if k > 2:                              # Sizes: no value outside of the two sections
                    s0 = 0 if s0*e <= 0 else math.copysign(min(abs(s0), 3*abs(e)), e); s1 = 0 if s1*e <= 0 else math.copysign(min(abs(s1), 3*abs(e)), e)
                q.append(b[k]*(2*t**3 - 3*t*t + 1) + c[k]*(3*t*t - 2*t**3) + s0*(t**3 - 2*t*t + t) + s1*(t**3 - t*t))
            r.append(tuple(q))
    return r + [z[-1]]

class Model:
    def __init__(s, tile=4.0, crease=42, fine=1.5): s.tris, s.tile, s.limit, s.fine, s.point = [], tile, math.cos(math.radians(crease)), fine, None
    def part(s, faces, color, glow=0.0, mirror=False):
        """faces: closed body of polygons with any orientation that is the same for all of them. color: (r, g, b) or a function of the place"""
        if glow == 0: glow = -GLOSS.get(color, 0.0)
        t = [(f[0], f[i], f[i + 1]) for f in faces for i in range(1, len(f) - 1)]
        c = tuple(sum(p[k] for q in t for p in q)/(3*len(t)) for k in range(3))
        if sum(dot(sub(a, c), cross(sub(b, c), sub(d, c))) for a, b, d in t) < 0: t = [(a, d, b) for a, b, d in t]
        group = object()
        for q in t:
            if dot(*[cross(sub(q[1], q[0]), sub(q[2], q[0]))]*2) > 1e-12: s.tris.append((q, color, glow, group))
        if mirror:
            group = object()
            for a, b, d in t:
                q = tuple((-p[0], p[1], p[2]) for p in (a, d, b))
                if dot(*[cross(sub(q[1], q[0]), sub(q[2], q[0]))]*2) > 1e-12: s.tris.append((q, color, glow, group))
    def rings(s, rings, color, glow=0.0, mirror=False):
        n = len(rings[0])
        f = [tuple(rings[0]), tuple(reversed(rings[-1]))]
        for a, b in zip(rings, rings[1:]):
            for i in range(n):
                k = (i + 1) % n; f += [(a[i], b[i], b[k]), (a[i], b[k], a[k])]
        s.part(f, color, glow, mirror)
    def loft(s, sections, color, n=14, glow=0.0, mirror=False, axis='z'):
        """sections: (z, x, y, half width, half height, exponent). 2 = ellipse, more = rounder box"""
        r = []; n = 2*round(n*s.fine/2); sections = smooth(sections) if s.fine > 1 else sections
        for z, x, y, a, b, e in sections:
            ring = []
            for i in range(n):
                t = math.tau*(i + 0.5)/n; c, d = math.cos(t), math.sin(t)
                p = (x + a*math.copysign(abs(c)**(2/e), c), y + b*math.copysign(abs(d)**(2/e), d), z)
                ring.append(p if axis == 'z' else (z, p[1], p[0]) if axis == 'x' else (p[0], z, p[1]))
            r.append(ring)
        s.rings(r, color, glow, mirror)
    def box(s, x0, y0, z0, x1, y1, z1, color, top=1.0, glow=0.0, mirror=False, shift=(0, 0)):
        mx, mz = (x0 + x1)/2, (z0 + z1)/2; lo, hi = [], []
        for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1)):
            lo.append((x, y0, z)); hi.append((mx + (x - mx)*top + shift[0], y1, mz + (z - mz)*top + shift[1]))
        s.rings([lo, hi], color, glow, mirror)
    def wing(s, root, tip, color, mirror=True, glow=0.0):
        """root, tip: (x, y, z of the front edge, z of the rear edge, thickness), thickness across the span"""
        d = unit(sub(tip[:2], root[:2])); nx, ny = -d[1], d[0]; r = []
        for x, y, f, b, t in (root, tip):
            l = f - b; h = t/2
            r.append([(x, y, f), (x + nx*h, y + ny*h, f - 0.3*l), (x + nx*h*0.7, y + ny*h*0.7, f - 0.7*l), (x, y, b),
                      (x - nx*h*0.7, y - ny*h*0.7, f - 0.7*l), (x - nx*h, y - ny*h, f - 0.3*l)])
        s.rings(r, color, glow, mirror)
    def tube(s, a, b, ra, rb, color, n=12, glow=0.0, mirror=False):
        d = unit(sub(b, a)); u = unit(cross(d, (0, 1, 0) if abs(d[1]) < 0.9 else (1, 0, 0))); v = cross(d, u); r = []; n = round(n*s.fine)
        for p, q in ((a, ra), (b, rb)):
            r.append([tuple(p[k] + q*(u[k]*math.cos(math.tau*i/n) + v[k]*math.sin(math.tau*i/n)) for k in range(3)) for i in range(n)])
        s.rings(r, color, glow, mirror)
    def ball(s, c, r, color, n=12, m=7, glow=0.0, squash=(1, 1, 1), mirror=False, rough=0.0, seed=1):
        rnd = random.Random(seed); rows = []
        if rough == 0: n, m = round(n*s.fine), round(m*s.fine)
        for j in range(m + 1):
            t = math.pi*(j + 0.02*(j == 0) - 0.02*(j == m))/m; row = []
            for i in range(n):
                f = r*(1 + rough*(rnd.random() - 0.5)); a = math.tau*i/n
                row.append((c[0] + squash[0]*f*math.sin(t)*math.cos(a), c[1] + squash[1]*f*math.cos(t), c[2] + squash[2]*f*math.sin(t)*math.sin(a)))
            rows.append(row)
        s.rings(rows, color, glow, mirror)
    def torus(s, c, R, r, color, n=28, m=8, glow=0.0, axis='z'):
        f = []
        def p(i, j):
            a, b = math.tau*(i % n)/n, math.tau*(j % m)/m; q = R + r*math.cos(b)
            v = (q*math.cos(a), q*math.sin(a), r*math.sin(b)); v = v if axis == 'z' else (v[0], v[2], v[1])
            return tuple(k + l for k, l in zip(c, v))
        for i in range(n):
            for j in range(m):
                f += [(p(i, j), p(i + 1, j), p(i + 1, j + 1)), (p(i, j), p(i + 1, j + 1), p(i, j + 1))]
        s.part(f, color, glow)
    def data(s):
        at = {}
        for i, (q, c, g, group) in enumerate(s.tris):
            n = cross(sub(q[1], q[0]), sub(q[2], q[0]))
            for p in q: at.setdefault((group, tuple(round(v, 4) for v in p)), []).append(n)
        verts, index, seen, far = [], [], {}, 0.0
        for q, c, g, group in s.tris:
            n = cross(sub(q[1], q[0]), sub(q[2], q[0])); un = unit(n)
            ax = max(range(3), key=lambda k: abs(n[k]))
            for p in q:
                m = [0.0]*3
                for o in at[(group, tuple(round(v, 4) for v in p))]:
                    if dot(unit(o), un) > s.limit: m = [a + b for a, b in zip(m, o)]
                m = unit(m)
                u, v = {0: (p[2], p[1]), 1: (p[0], p[2]), 2: (p[0], p[1])}[ax]
                q1, q2 = s.point or (u/s.tile, -v/s.tile); k = c(p) if callable(c) else c
                e = (p[0], p[1], p[2], q1, *m, q2, k[2]/255, k[1]/255, k[0]/255, g)
                k = tuple(round(w, 4) for w in e)
                if k not in seen: seen[k] = len(verts); verts.append(e); far = max(far, math.sqrt(dot(p, p)))
                index.append(seen[k])
        assert len(verts) <= 4096, len(verts)
        return verts, index, far

RED, WHITE, GRAY, DARK, STEEL, BLACK = (206, 52, 40), (226, 228, 232), (128, 136, 150), (62, 66, 78), (96, 104, 118), (28, 29, 34)
GLASS, GOLD, SAND, GREEN, NAVY = (34, 60, 98), (238, 176, 52), (176, 148, 104), (92, 104, 70), (52, 66, 96)

# Reflection of the sky: glass, paint, metal
GLOSS = {GLASS: 1.0, WHITE: .42, RED: .50, GOLD: .6, GRAY: .34, STEEL: .40, NAVY: .45, DARK: .22, BLACK: .30}

def Jet():
    m = Model(3.0, fine=2.0)
    m.loft([(9.2, 0, .05, .05, .05, 2), (7.6, 0, .08, .36, .32, 2), (5.2, 0, .18, .68, .62, 2.2), (2.2, 0, .3, .95, .85, 2.4),
            (-1.5, 0, .3, 1.15, .82, 2.6), (-5.4, 0, .25, 1.05, .66, 2.8), (-6.6, 0, .25, .5, .4, 2.6)], WHITE, 16)
    m.loft([(6.0, 0, .62, .05, .05, 2), (4.9, 0, .86, .40, .34, 2), (3.5, 0, 1.02, .52, .52, 2), (1.9, 0, 1.02, .46, .40, 2), (.4, 0, .98, .10, .10, 2)], GLASS, 12)
    m.loft([(.5, 0, 1.0, .12, .10, 2), (-1.0, 0, 1.08, .32, .22, 2.2), (-5.0, 0, .82, .22, .12, 2)], RED, 10)
    m.loft([(3.2, 1.25, .0, .42, .52, 5), (1.0, 1.35, .0, .56, .62, 4), (-3.0, 1.12, .05, .66, .62, 3), (-6.4, .92, .1, .62, .60, 2)], GRAY, 12, mirror=True)
    m.box(.88, -.44, 3.15, 1.62, .44, 3.24, BLACK, mirror=True)
    m.tube((.92, .1, -6.3), (.92, .1, -7.7), .60, .46, DARK, 14, mirror=True)
    m.tube((.92, .1, -7.72), (.92, .1, -7.62), .38, .38, (255, 190, 110), 12, 1.0, True)
    m.wing((1.1, .1, 2.3, -4.6, .34), (5.6, -.12, -2.7, -4.6, .10), WHITE)
    m.wing((3.9, .0, -.72, -4.62, .24), (4.9, -.06, -1.86, -4.62, .20), RED)
    m.wing((1.0, .35, 4.6, 3.3, .12), (2.6, .42, 3.2, 2.7, .06), RED)
    m.wing((1.0, .1, -4.9, -7.3, .16), (3.1, -.05, -6.6, -7.9, .06), WHITE)
    m.wing((.95, .5, -3.3, -6.6, .20), (1.75, 2.9, -5.7, -7.2, .07), RED)
    m.tube((5.62, -.12, -1.6), (5.62, -.12, -4.8), .09, .09, DARK, 8, mirror=True)
    for x in (2.5, 3.6):
        m.box(x - .05, -.35, -3.0, x + .05, .0, -1.2, GRAY, mirror=True)
        m.tube((x, -.45, .2), (x, -.45, -3.6), .13, .13, WHITE, 8, mirror=True)
        m.tube((x, -.45, .8), (x, -.45, .2), .02, .13, GOLD, 8, mirror=True)
    return m

def Fighter():
    m = Model(3.0); A, B, C = (74, 78, 92), (46, 48, 58), (226, 74, 30); GLOSS.update({A: .45, B: .38, C: .6})
    m.loft([(8.0, 0, -.1, .06, .05, 2), (5.5, 0, 0, .62, .36, 2.4), (2.0, 0, .15, 1.2, .62, 3), (-3.0, 0, .15, 1.5, .62, 3.4), (-6.0, 0, .1, 1.0, .4, 3)], A, 14)
    m.loft([(4.8, 0, .32, .06, .05, 2), (3.4, 0, .56, .42, .34, 2), (1.6, 0, .66, .42, .34, 2), (-.6, 0, .62, .08, .06, 2)], C, 10)
    m.wing((1.2, .1, .8, -4.8, .34), (6.4, -.55, 2.6, .9, .08), B)
    m.wing((4.6, -.32, 2.02, -1.0, .20), (5.4, -.42, 2.3, -.1, .16), C)
    m.wing((1.1, .4, -2.9, -6.2, .2), (2.6, 2.3, -5.6, -7.0, .06), B)
    m.wing((1.1, .1, -4.6, -6.4, .16), (3.0, -.8, -6.0, -7.0, .06), B)
    m.tube((.75, .1, -5.6), (.75, .1, -6.9), .52, .40, BLACK, 12, mirror=True)
    m.tube((.75, .1, -6.92), (.75, .1, -6.84), .34, .34, (255, 120, 60), 10, 1.0, True)
    return m

def Heli():
    m = Model(3.0); A, B = (98, 104, 78), (62, 66, 52); GLOSS.update({A: .28, B: .22})
    m.loft([(5.6, 0, -.4, .2, .2, 2), (4.6, 0, -.2, .8, .7, 2.4), (2.4, 0, .1, 1.15, 1.2, 3), (-1.4, 0, .25, 1.15, 1.25, 3), (-3.2, 0, .6, .6, .7, 2.6), (-9.0, 0, 1.0, .22, .26, 2)], A, 14)
    m.loft([(5.2, 0, .1, .1, .1, 2), (4.0, 0, .6, .7, .5, 2), (2.6, 0, 1.0, .8, .62, 2), (1.6, 0, 1.2, .3, .3, 2)], GLASS, 12)
    m.loft([(1.6, 0, 1.6, .3, .2, 3), (.6, 0, 1.75, .8, .45, 3), (-2.2, 0, 1.6, .7, .4, 3), (-3.0, 0, 1.3, .3, .2, 3)], B, 10)
    m.tube((0, 1.8, -.4), (0, 2.75, -.4), .22, .16, DARK)
    m.wing((1.0, .1, .5, -1.0, .24), (3.3, -.25, .1, -.9, .16), A)
    for x in (2.1, 3.0): m.tube((x, -.55, .9), (x, -.55, -1.2), .34, .34, B, 10, mirror=True)
    m.wing((0.0, 1.0, -7.8, -9.2, .16), (0.0, 3.2, -9.2, -9.9, .08), B, False)
    m.wing((.1, 1.1, -8.2, -9.0, .1), (1.8, 1.1, -8.4, -9.0, .06), A)
    m.tube((0, -.9, 4.4), (0, -1.0, 6.2), .12, .10, BLACK, 8)
    m.ball((0, -.75, 4.2), .42, DARK, 10, 6)
    m.tube((1.1, -1.75, 2.6), (1.1, -1.75, -2.4), .08, .08, BLACK, 6, mirror=True)
    m.box(.98, -1.7, 1.2, 1.12, -.8, 1.35, BLACK, mirror=True); m.box(.98, -1.7, -1.4, 1.12, -.8, -1.25, BLACK, mirror=True)
    m.ball((0, 2.0, -2.4), .14, (255, 60, 40), 8, 5, 1.0)
    return m

def Rotor():
    m = Model(3.0); m.tube((0, -.15, 0), (0, .2, 0), .4, .3, DARK, 10)
    for i in range(4):
        a = math.tau*i/4; c, s = math.cos(a), math.sin(a)
        p = lambda r, w, y: (r*c - w*s, y, r*s + w*c)
        m.rings([[p(.3, -.12, 0), p(.3, .12, 0), p(.3, .12, .08), p(.3, -.12, .08)], [p(7.6, -.24, .1), p(7.6, .24, .1), p(7.6, .24, .16), p(7.6, -.24, .16)]], (54, 56, 60))
    return m

def Sam():
    m = Model(3.0); A = SAND
    m.box(-1.5, .9, -4.2, 1.5, 1.7, 3.0, A); m.box(-1.45, 1.0, 3.0, 1.45, 2.9, 5.0, A, .86); m.box(-1.2, 2.0, 4.72, 1.2, 2.7, 4.92, GLASS)
    for z in (-3.2, -1.4, 1.2, 3.8): m.tube((1.0, .75, z), (1.65, .75, z), .75, .75, BLACK, 12, mirror=True)
    m.tube((0, 1.7, -1.6), (0, 2.5, -1.6), .9, .7, DARK)
    for x in (.45, 1.25):
        for y in (0, .8):
            a = (x, 2.5 + y, -4.0 + .5*y); b = (x, 5.0 + y, 1.6 + .5*y)
            m.tube(a, b, .36, .36, GREEN, 10, mirror=True); d = unit(sub(b, a)); e = tuple(p + .7*q for p, q in zip(b, d))
            m.tube(b, e, .26, .03, RED, 10, mirror=True)
    m.tube((0, 1.7, 2.4), (0, 4.6, 2.4), .08, .08, DARK, 6); m.box(-.9, 4.4, 2.3, .9, 5.1, 2.5, GRAY)
    m.ball((0, 5.4, 2.4), .16, (255, 60, 40), 8, 5, 1.0)
    return m

def Bunker():
    m = Model(4.0); r = lambda q, y: [(q*math.cos(math.tau*(i + .5)/8), y, q*math.sin(math.tau*(i + .5)/8)) for i in range(8)]
    m.rings([r(6.4, -5), r(6.0, 0), r(5.0, 2.6), r(3.4, 3.2)], (150, 146, 138)); m.rings([r(3.2, 3.2), r(3.2, 3.7)], DARK)
    for i in range(4):
        a = math.tau*i/4 + math.pi/8; m.box(5.4*math.cos(a) - .4, .9, 5.4*math.sin(a) - .4, 5.4*math.cos(a) + .4, 1.5, 5.4*math.sin(a) + .4, BLACK)
    return m

def Turret():
    m = Model(3.0)
    m.loft([(-2.4, 0, 1.0, 1.1, .8, 3), (-1.2, 0, 1.1, 1.8, 1.1, 3.4), (1.2, 0, 1.0, 1.7, .95, 3.4), (2.6, 0, .9, .9, .6, 3)], STEEL, 12)
    m.tube((0, -.2, 0), (0, .3, 0), 1.7, 1.7, DARK, 14)
    m.tube((.7, 1.0, 2.0), (.7, 1.0, 6.2), .2, .16, DARK, 10, mirror=True); m.tube((.7, 1.0, 5.7), (.7, 1.0, 6.5), .28, .28, BLACK, 10, mirror=True)
    m.box(-.5, 1.9, -1.2, .5, 2.4, .4, RED, .7)
    return m

def Bomber():
    m = Model(6.0, 40); A, B, C = (88, 92, 104), (58, 60, 72), (200, 66, 36); GLOSS.update({A: .42, B: .36, C: .5})
    m.loft([(20, 0, 0, .4, .4, 2), (16, 0, .2, 2.2, 1.8, 2.2), (6, 0, .4, 3.4, 2.8, 2.6), (-12, 0, .4, 3.2, 2.6, 2.6), (-24, 0, 1.6, .8, .8, 2)], A, 16)
    m.loft([(16.5, 0, 1.4, .5, .4, 2), (13.5, 0, 2.5, 1.6, .9, 2.4), (10, 0, 2.9, 1.2, .5, 2.4)], GLASS, 12)
    m.wing((2.6, .8, 9, -9, 1.6), (26, 1.6, -8, -13, .4), A); m.wing((19, 1.35, -3, -11.6, .8), (22.4, 1.48, -5.4, -12.3, .7), C)
    m.wing((0, 2.6, -13, -23, .9), (0, 10, -21, -26, .3), B, False); m.wing((.8, 2.2, -17, -23, .6), (9, 3.0, -21.5, -24.5, .2), A); m.wing((0, 7.2, -18.6, -25, .7), (0, 8.4, -19.7, -25.4, .65), C, False)
    for x, z in ((7.5, 6), (14, 1.5)):
        m.loft([(z + 4, x, -.9, 1.3, 1.3, 2), (z, x, -.9, 1.6, 1.6, 2), (z - 7, x, -.7, 1.3, 1.3, 2), (z - 9.5, x, -.6, .9, .9, 2)], B, 14, mirror=True)
        m.tube((x, -.9, z + 4.02), (x, -.9, z + 3.9), 1.05, 1.05, BLACK, 12, mirror=True); m.tube((x, -.6, z - 9.6), (x, -.6, z - 9.45), .72, .72, (255, 130, 60), 12, 1.0, True)
    m.loft([(8, 0, -2.4, .4, .3, 2), (5, 0, -2.9, 1.0, .8, 2.4), (-2, 0, -2.6, .8, .6, 2.4)], B, 10); m.ball((0, 3.4, -6), 1.2, B, 12, 7)
    m.tube((.4, 3.8, -6.4), (.4, 4.6, -10), .15, .15, BLACK, 8, mirror=True)
    return m

def Missile():
    m = Model(2.0); m.tube((0, 0, -1.7), (0, 0, 1.2), .2, .2, WHITE, 10); m.tube((0, 0, 1.2), (0, 0, 2.0), .2, .02, RED, 10)
    for i in range(4):
        a = math.tau*i/4 + math.pi/4; c, s = math.cos(a), math.sin(a)
        m.wing((.15*c, .15*s, -.9, -1.7, .05), (.75*c, .75*s, -1.4, -1.8, .03), DARK, False); m.wing((.15*c, .15*s, .7, .3, .05), (.45*c, .45*s, .4, .2, .03), DARK, False)
    m.tube((0, 0, -1.75), (0, 0, -1.68), .15, .15, (255, 210, 140), 8, 1.0); return m

def Tracer():
    m = Model(2.0); r = lambda q, z: [(q*math.cos(math.tau*i/6), q*math.sin(math.tau*i/6), z) for i in range(6)]
    m.rings([r(.01, -1), r(1, -.2), r(1, .6), r(.01, 1)], (255, 255, 255), 1.0); return m

def Fort():
    m = Model(16.0, 38); A, B, C = (104, 108, 124), (64, 66, 80), (188, 58, 38); W = (255, 214, 140)
    m.loft([(120, 0, 0, 3, 2, 2.4), (100, 0, 0, 12, 6, 3), (50, 0, 0, 22, 11, 3.4), (-50, 0, 0, 26, 14, 3.6), (-84, 0, 1, 20, 13, 3.6), (-92, 0, 1, 15, 10, 3)], A, 20)
    m.wing((20, 1, 58, -66, 9), (108, 6, -18, -66, 3), A); m.wing((86, 4.6, 0, -66.5, 4.6), (94, 5.2, -7, -66.5, 4.2), C)
    m.wing((104, 6, -14, -70, 2.4), (112, 24, -44, -74, 1), B); m.wing((22, 4, -56, -90, 5), (44, 34, -84, -104, 1.6), B); m.wing((36, 23, -73, -99, 3), (39, 27, -76.6, -101, 2.8), C)
    m.box(-13, 12, -52, 13, 22, -4, B, .82); m.box(-9, 21, -46, 9, 31, -20, A, .80); m.box(-12, 30, -42, 12, 35, -24, B, .86); m.box(-10.6, 31.4, -24.6, 10.6, 33.4, -23.4, W, glow=1.0)
    m.box(-10.6, 31.4, -42.4, 10.6, 33.4, -41.6, W, glow=1.0)
    m.tube((0, 34, -34), (0, 52, -34), .9, .3, DARK, 8); m.tube((6, 34, -36), (6, 46, -36), .5, .2, DARK, 6, mirror=True); m.ball((0, 52, -34), 1.2, (255, 60, 40), 8, 6, 1.0)
    m.torus((0, 41, -34), 6, .6, GRAY, 20, 6, 0, 'y')
    m.box(-7, 9, 10, 7, 14, 64, B, .8); m.box(-3, 13, 20, 3, 15, 56, C, .8)
    for i in range(9):
        z = 34 - 11*i; m.box(24.2 if z < 20 else 22.4, 3.4, z, 26.6 if z < 20 else 24.6, 5.0, z + 5, W, glow=1.0, mirror=True)
    for x in (34, 52, 70): m.box(x, 4, -58 + (x - 34)*.1, x + 9, 8.4, -34, B, .8, mirror=True); m.box(x + 2, 8.2, -52, x + 7, 9.0, -40, W, .9, 1.0, True)
    m.loft([(40, 0, -13, 3, 2, 3), (30, 0, -15, 9, 6, 3), (-40, 0, -16, 10, 7, 3), (-60, 0, -13, 5, 3, 3)], B, 14)
    m.torus((0, 1, -91), 13, 2.0, DARK, 28, 8); m.tube((0, 1, -91), (0, 1, -94), 12, 12, BLACK, 24)
    for x in (58, 90): m.box(x - 3, -9, -52, x + 3, 0, -6, B, .8, mirror=True)
    return m

def FortEngine():
    m = Model(8.0); B = (78, 80, 94)
    m.loft([(26, 0, 0, 6.4, 6.4, 2), (20, 0, 0, 8.4, 8.4, 2), (-10, 0, 0, 8.4, 8.4, 2), (-24, 0, 0, 5.6, 5.6, 2)], B, 20); m.torus((0, 0, 14), 8.3, 1.0, RED, 24, 6); m.torus((0, 0, -8), 8.3, 1.0, DARK, 24, 6)
    m.tube((0, 0, 26.05), (0, 0, 25.6), 5.4, 5.4, BLACK, 18); m.tube((0, 0, -24.3), (0, 0, -23.8), 4.9, 4.9, (255, 150, 70), 18, 1.0)
    for i in range(6):
        a = math.tau*i/6; m.box(8.1*math.cos(a) - .8, 8.1*math.sin(a) - .8, -4, 8.1*math.cos(a) + .8, 8.1*math.sin(a) + .8, 11, STEEL)
    return m

def FortCore():
    m = Model(8.0); m.ball((0, 0, 0), 8.4, (255, 120, 60), 20, 12, 1.0)
    for i in range(3):
        a = math.tau*i/3; m.box(9.0*math.cos(a) - 1, 9.0*math.sin(a) - 1, -7, 9.0*math.cos(a) + 1, 9.0*math.sin(a) + 1, 3, DARK)
    return m

def Ring():
    m = Model(4.0); m.torus((0, 0, 0), 14, .9, (120, 255, 170), 32, 8, 1.0)
    for i in range(8):
        a = math.tau*i/8; x, y = 14*math.cos(a), 14*math.sin(a); m.ball((x, y, 0), 1.7, GOLD, 8, 6, .0)
    m.box(-.9, -2.6, -.5, .9, 2.6, .5, (255, 236, 150), glow=1.0); m.box(-2.6, -.9, -.5, 2.6, .9, .5, (255, 236, 150), glow=1.0); return m

def bumps(p, seed):                                     # Smooth random value of a place, about -1..1
    i = [math.floor(q) for q in p]; f = [q - k for q, k in zip(p, i)]; f = [q*q*(3 - 2*q) for q in f]; v = 0.0
    for x in (0, 1):
        for y in (0, 1):
            for z in (0, 1):
                h = random.Random((i[0] + x)*7919 + (i[1] + y)*104729 + (i[2] + z)*1299709 + seed).random()
                v += h*(f[0] if x else 1 - f[0])*(f[1] if y else 1 - f[1])*(f[2] if z else 1 - f[2])
    return 2*v - 1

def arch(sections, n, depth, seed, rough, color):
    """Opening: half ellipse 1.0 x 1.0, sections: outer edge by the angle"""
    m = Model(1.0, 38, 1.0); rings = []; k = 18
    def worn(p, r):                                     # Layers of different hardness and large bumps
        b = .16*bumps((p[0]*3, p[1]*3, p[2]*5), seed) + .07*bumps((p[0]*8, p[1]*8, p[2]*9), seed + 1) + .05*bumps((.5, p[1]*17, .5), seed + 2)
        return tuple(q + w*rough*b*(1.6 if r > 1.1 else .5) for q, w in zip(p, (p[0]/r, p[1]/r, math.copysign(1, p[2]) if abs(p[2]) > .01 else 0)))
    for i in range(n + 1):
        a = math.pi*i/n; c, s = math.cos(a), math.sin(a); out = sections(a); mid, half = (1.01 + out)/2, (out - 1.01)/2; ring = []
        for q in range(k):
            t = math.tau*(q + .5)/k; u, w = math.cos(t), math.sin(t)
            r = mid + half*math.copysign(abs(u)**.6, u); z = depth*math.copysign(abs(w)**.6, w); ring.append(worn((r*c, r*s, z), r))
        rings.append(ring)
    for e in (0, -1):                                   # Legs down into the ground
        for y in (-.4, -.8, -1.2):
            low = [worn((p[0]*(1 - .05*y), y, p[2]*(1 - .08*y)), 1.0) for p in (rings[0] if e == 0 else rings[-1])]; rings.insert(0 if e == 0 else len(rings), low)
    m.rings(rings, color); return m

def Arch(): return arch(lambda a: 1.34 + .26*abs(math.cos(a)) + .10*math.sin(3*a + 1), 54, .26, 3, .55, (255, 255, 255))
def Spires():
    m = arch(lambda a: 1.26 + .30*abs(math.cos(a)), 32, .20, 8, .9, (255, 255, 255)); rnd = random.Random(2)
    for i in range(9):
        a = math.pi*(i + 1)/10; r = 1.2; x, y = r*math.cos(a), r*math.sin(a); l = .35 + .4*rnd.random()
        x1, y1, z0, z1 = x*(1 + .5*l), y + l, .1*(rnd.random() - .5), .2*(rnd.random() - .5); rings = []
        for j in range(7):                              # A needle of rock
            t = j/6; w = .12*(1 - t)**.8 + .004; p = (x + (x1 - x)*t, y - .05 + (y1 - y + .05)*t, z0 + (z1 - z0)*t); ring = []
            for q in range(8):
                b = math.tau*q/8; f = w*(1 + .55*bumps((3*math.cos(b) + i*7, p[1]*9, 3*math.sin(b)), 77)); ring.append((p[0] + f*math.cos(b), p[1], p[2] + f*math.sin(b)))
            rings.append(ring)
        m.rings(rings, (255, 255, 255))
    return m
def Viaduct():
    m = Model(.4, 34); S, T = (236, 232, 224), (196, 190, 182)
    m.box(-2.2, 1.0, -.10, 2.2, 1.12, .10, S); m.box(-2.2, 1.12, -.10, 2.2, 1.17, -.08, T); m.box(-2.2, 1.12, .08, 2.2, 1.17, .10, T)
    r = lambda x, y, w, d: [(x - w, y, -d), (x + w, y, -d), (x + w, y, d), (x - w, y, d)]
    for x in (1.1, 1.7): m.rings([r(x, -1.2, .12, .16), r(x, .9, .08, .10), r(x, 1.02, .12, .11)], S, mirror=True)
    q = []
    for i in range(13):
        a = math.pi*i/12; q.append([(1.03*math.cos(a), .1 + .9*math.sin(a), -.09), (1.03*math.cos(a), .1 + .9*math.sin(a), .09), (1.10*math.cos(a), .1 + .97*math.sin(a), .09), (1.10*math.cos(a), .1 + .97*math.sin(a), -.09)])
    m.rings(q, T)
    for i in range(1, 6):
        x = .18*i - .54*0; y = .1 + .95*math.sqrt(max(0, 1 - (x/1.05)**2)); m.box(x - .02, y, -.07, x + .02, 1.02, .07, S, mirror=True)
    return m

def Cactus():
    m = Model(2.0); G = (92, 128, 74); m.tube((0, -1, 0), (0, 7, 0), .7, .55, G, 8); m.ball((0, 7, 0), .55, G, 8, 5)
    m.tube((0, 3, 0), (2.0, 3.4, 0), .4, .4, G, 7); m.tube((2.0, 3.1, 0), (2.0, 6, 0), .42, .34, G, 7); m.tube((0, 4, 0), (-1.8, 4.3, 0), .36, .36, G, 7); m.tube((-1.8, 4.0, 0), (-1.8, 6.2, 0), .38, .3, G, 7); return m
def Pine():
    m = Model(4.0); m.tube((0, -1.5, 0), (0, 3, 0), .5, .4, (96, 72, 54), 6)
    for i, (y, r, h) in enumerate(((1.6, 3.4, 5.0), (4.6, 2.6, 4.4), (7.6, 1.8, 4.2))): m.tube((0, y, 0), (0, y + h, 0), r, .02, (52 + 8*i, 92 + 10*i, 66 + 8*i), 7)
    m.tube((0, 9.9, 0), (0, 11.9, 0), .85, .01, (236, 242, 250), 7); return m
def stone(m):                                          # A ball whose sides are cut by random planes
    rnd = random.Random(4); cuts = [(unit((rnd.gauss(0, 1), rnd.gauss(0, .8), rnd.gauss(0, 1))), 1.9 + .8*rnd.random()) for _ in range(13)]; rows = []
    for j in range(13):
        t = math.pi*(j + 0.02*(j == 0) - 0.02*(j == 12))/12; row = []
        for i in range(20):
            a = math.tau*i/20; d = (math.sin(t)*math.cos(a), math.cos(t), math.sin(t)*math.sin(a)); f = 3.0
            for n, h in cuts:
                if dot(n, d) > .2: f = min(f, h/dot(n, d))
            f *= 1 + .05*(rnd.random() - .5); row.append((1.25*f*d[0], .6 + .85*f*d[1], 1.05*f*d[2]))
        rows.append(row)
    m.rings(rows, (255, 255, 255))
def Boulder(): m = Model(4.0, 30); stone(m); return m
def Crystal():
    """Light crystals: no dark sides, no lines of the texture. The glow keeps all sides nearly equal, so the edges are barely seen"""
    m = Model(3.0); rnd = random.Random(6)
    m.point = (284.5/512, 264.5/512)                   # Place in Hull.png without lines and screws
    for i in range(6):
        a = math.tau*i/6; d = .5 + 1.5*rnd.random(); h = 3 + 5*rnd.random()
        low, high = ((236, 112, 50), (255, 214, 160)) if i % 3 == 0 else ((172, 96, 78), (240, 186, 158))
        color = lambda p, low=low, high=high, h=h: tuple(q + (w - q)*min(max((p[1] + 1)/(h + 1), 0), 1)**1.5 for q, w in zip(low, high))
        m.tube((d*math.cos(a)*.5, -1, d*math.sin(a)*.5), (d*math.cos(a)*1.7, h, d*math.sin(a)*1.7), .7, .05, color, 5, .8 if i % 3 == 0 else .5)
    return m
def Depot():
    m = Model(5.0); m.box(-13, -6, -11, 13, .6, 11, (140, 136, 130))
    for x, z in ((-7, -4), (-7, 5), (3, 5)): m.tube((x, .6, z), (x, 8, z), 3.4, 3.4, WHITE, 16); m.ball((x, 8, z), 3.4, WHITE, 16, 7, squash=(1, .35, 1)); m.tube((x, 4.6, z), (x, 5.6, z), 3.5, 3.5, RED, 16)
    m.box(1, .6, -9, 11, 5, -2, SAND, .95); m.box(2, 2.2, -9.2, 10, 3.4, -9, (255, 214, 140), glow=1.0)
    m.tube((9, .6, 6), (9, 17, 6), 1.1, .8, GRAY, 10); m.tube((9, 13, 6), (9, 14.4, 6), 1.1, 1.0, RED, 10); m.ball((9, 17.5, 6), .5, (255, 60, 40), 8, 5, 1.0); m.tube((-7, 6, 5), (3, 6, 5), .4, .4, STEEL, 8); return m
def Debris(): m = Model(2.0, 20); m.ball((0, 0, 0), 1.0, (96, 98, 108), 5, 3, squash=(1.5, .4, 1), rough=.9, seed=5); return m

ORDER = [Jet, Fighter, Heli, Rotor, Sam, Bunker, Turret, Bomber, Missile, Tracer, Fort, FortEngine, FortCore, Ring,
         Arch, Viaduct, Spires, Cactus, Pine, Boulder, Crystal, Depot, Debris]

if __name__ == '__main__':
    head, body = b'', b''; start = 4 + 20*len(ORDER); start += -start % 16
    for f in ORDER:
        v, i, r = f().data(); a = start + len(body)
        body += b''.join(struct.pack('<12f', *e) for e in v); b = start + len(body)
        body += struct.pack('<%dH' % len(i), *i); body += b'\0'*(-len(body) % 16)
        head += struct.pack('<4If', len(v), len(i)//3, a, b, r); print('%-12s %5u vertices %5u triangles  radius %.1f' % (f.__name__, len(v), len(i)//3, r))
    data = struct.pack('<I', len(ORDER)) + head
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Models.bin'), 'wb') as f: f.write(data + b'\0'*(start - len(data)) + body)
