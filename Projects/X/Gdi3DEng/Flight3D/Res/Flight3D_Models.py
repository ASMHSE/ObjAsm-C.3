# ==================================================================================================
# Title:   Flight3D_Models.py
# Purpose: Create the shapes of Flight3D: Models.bin in the folder of this script.
#          Only the standard library of Python 3 is needed.
# Usage:   python Flight3D_Models.py
# Note:    Units: meters, x = right, y = up, z = front. Corners are clockwise, seen from outside.
#          File: DWORD count, then for each model DWORD vertices, triangles, offset of the vertices,
#          offset of the indices (WORDs), REAL4 radius. Vertex: x y z u, nx ny nz v, b g r glow.
#          glow > 0: shines, < 0: reflects. The light in corners and under covers is part of the color.
#          The order of the models is the one of MODEL_xxx in Flight3D_Models.inc.
#          The class Model comes from Canyon3D_Models.py.
# ==================================================================================================
import math, os, random, struct
from concurrent.futures import ProcessPoolExecutor

def sub(a, b): return tuple(p - q for p, q in zip(a, b))
def cross(a, b): return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])
def dot(a, b): return sum(p*q for p, q in zip(a, b))
def unit(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return tuple(p/l for p in a)

class Model:
    def __init__(s, tile=4.0, crease=42, reach=0.0, dark=.35):
        """reach: distance of parts that take away light, dark: light in a closed corner"""
        s.tris, s.tile, s.limit, s.reach, s.dark = [], tile, math.cos(math.radians(crease)), reach, dark
    def part(s, faces, color, glow=0.0, mirror=False):
        """faces: closed body of polygons with any orientation that is the same for all of them"""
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
        r = []
        for z, x, y, a, b, e in sections:
            ring = []
            for i in range(n):
                t = math.tau*(i + 0.5)/n; c, d = math.cos(t), math.sin(t)
                p = (x + a*math.copysign(abs(c)**(2/e), c), y + b*math.copysign(abs(d)**(2/e), d), z)
                ring.append(p if axis == 'z' else (z, p[1], p[0]) if axis == 'x' else (p[0], z, p[1]))
            r.append(ring)
        s.rings(r, color, glow, mirror)
    def smooth(s, sections, color, n=26, steps=4, **more):
        """loft through sections, rounded along the axis"""
        r = []
        for i in range(len(sections) - 1):
            a, b, c, d = (sections[min(max(i + k, 0), len(sections) - 1)] for k in (-1, 0, 1, 2)); w = c[0] - b[0]
            for k in range(steps):
                t = k/steps; e = []
                for j in range(6):
                    if j == 0: e.append(b[0] + w*t); continue
                    p = (c[j] - a[j])/(c[0] - a[0])*w; q = (d[j] - b[j])/(d[0] - b[0])*w     # slopes
                    e.append((2*t**3 - 3*t*t + 1)*b[j] + (t**3 - 2*t*t + t)*p + (3*t*t - 2*t**3)*c[j] + (t**3 - t*t)*q)
                r.append(tuple(e))
        s.loft(r + [sections[-1]], color, n, **more)
    def box(s, x0, y0, z0, x1, y1, z1, color, top=1.0, glow=0.0, mirror=False, shift=(0, 0)):
        mx, mz = (x0 + x1)/2, (z0 + z1)/2; lo, hi = [], []
        for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1)):
            lo.append((x, y0, z)); hi.append((mx + (x - mx)*top + shift[0], y1, mz + (z - mz)*top + shift[1]))
        s.rings([lo, hi], color, glow, mirror)
    def wing(s, root, tip, color, mirror=True, glow=0.0, cuts=1):
        """root, tip: (x, y, z of the front edge, z of the rear edge, thickness), thickness across the span"""
        d = unit(sub(tip[:2], root[:2])); nx, ny = -d[1], d[0]; r = []
        form = ((0, 0), (.02, .32), (.08, .66), (.2, .94), (.32, 1), (.5, .88), (.72, .55), (1, .04))
        for k in range(cuts + 1):
            x, y, f, b, t = (p + (q - p)*k/cuts for p, q in zip(root, tip)); l = f - b; h = t/2
            r.append([(x + nx*h*q, y + ny*h*q, f - p*l) for p, q in form] + [(x - nx*h*q*.7, y - ny*h*q*.7, f - p*l) for p, q in reversed(form[1:])])
        s.rings(r, color, glow, mirror)
    def tube(s, a, b, ra, rb, color, n=12, glow=0.0, mirror=False):
        d = unit(sub(b, a)); u = unit(cross(d, (0, 1, 0) if abs(d[1]) < 0.9 else (1, 0, 0))); v = cross(d, u); r = []
        for p, q in ((a, ra), (b, rb)):
            r.append([tuple(p[k] + q*(u[k]*math.cos(math.tau*i/n) + v[k]*math.sin(math.tau*i/n)) for k in range(3)) for i in range(n)])
        s.rings(r, color, glow, mirror)
    def ball(s, c, r, color, n=12, m=7, glow=0.0, squash=(1, 1, 1), mirror=False, rough=0.0, seed=1):
        rnd = random.Random(seed); rows = []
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
            v = (q*math.cos(a), q*math.sin(a), r*math.sin(b)); v = v if axis == 'z' else (v[2], v[0], v[1]) if axis == 'x' else (v[0], v[2], v[1])
            return tuple(k + l for k, l in zip(c, v))
        for i in range(n):
            for j in range(m):
                f += [(p(i, j), p(i + 1, j), p(i + 1, j + 1)), (p(i, j), p(i + 1, j + 1), p(i, j + 1))]
        s.part(f, color, glow)
    def split(s, limit, colors, inside=lambda p: True):
        """Divide long edges, the light is calculated in the corners"""
        work, s.tris = [t for t in s.tris if t[1] in colors], [t for t in s.tris if t[1] not in colors]
        def mid(a, b):
            c = tuple((p + q)/2 for p, q in zip(a, b))
            return c if dot(sub(a, b), sub(a, b)) > limit*limit and inside(c) else None
        while work:
            (a, b, c), *more = work.pop(); e = [(mid(p, q), p, q, o) for p, q, o in ((a, b, c), (b, c, a), (c, a, b))]
            cut = [k for k in e if k[0]]
            if not cut: s.tris.append(((a, b, c), *more)); continue
            if len(cut) == 3:
                x, y, z = (k[0] for k in e); new = [(a, x, z), (x, b, y), (z, y, c), (x, y, z)]
            elif len(cut) == 1: m, p, q, o = cut[0]; new = [(p, m, o), (m, q, o)]
            else:
                k = next(i for i in range(3) if not e[i][0]); _, p, q, o = e[k]; m, n = e[(k + 1) % 3][0], e[(k + 2) % 3][0]
                new = [(p, q, m), (p, m, n), (n, m, o)]         # m on q-o, n on o-p
            work += [(t, *more) for t in new]
    def normals(s, tris):
        """Smooth normal vectors in the corners of triangles, [(n, n, n)]"""
        at = {}
        for q, c, g, group, *_ in tris:
            n = cross(sub(q[1], q[0]), sub(q[2], q[0]))
            for p in q: at.setdefault((group, tuple(round(v, 4) for v in p)), []).append(n)
        out = []
        for q, c, g, group, *own in tris:
            if own: out.append(own[0]); continue
            un = unit(cross(sub(q[1], q[0]), sub(q[2], q[0]))); e = []
            for p in q:
                m = [0.0]*3
                for o in at[(group, tuple(round(v, 4) for v in p))]:
                    if dot(unit(o), un) > s.limit: m = [a + b for a, b in zip(m, o)]
                e.append(unit(m))
            out.append(tuple(e))
        return out
    def paint(s, first, last, color, *areas):
        """Give another color to a part of the bodies first..last (count of s.tris before and after them).
           areas: convex bodies, each one a list of planes (a, b, c, d) with a*x + b*y + c*z + d > 0 inside.
           The surface is cut there: two surfaces at the same place would flicker."""
        def cut(poly, pl):
            a, b = [], []
            f = [dot(pl[:3], p) + pl[3] for p, _ in poly]
            for i in range(len(poly)):
                k = (i + 1) % len(poly); u, v = f[i], f[k]
                if u >= -1e-6: a.append(poly[i])
                if u <= 1e-6: b.append(poly[i])
                if (u > 1e-6 and v < -1e-6) or (u < -1e-6 and v > 1e-6):
                    w = u/(u - v); e = tuple(tuple(x + (y - x)*w for x, y in zip(m, n)) for m, n in zip(poly[i], poly[k])); a.append(e); b.append(e)
            return a, b
        def fan(poly):
            out = []
            for i in range(1, len(poly) - 1):
                e = (poly[0], poly[i], poly[i + 1]); n = cross(sub(e[1][0], e[0][0]), sub(e[2][0], e[0][0]))
                if dot(n, n) > 1e-14: out.append(e)
            return out
        part = s.tris[first:last]; work = [(tuple(zip(t[0], n)), t[1], t[2], t[3]) for t, n in zip(part, s.normals(part))]
        for area in areas:
            new = []
            for q, c, g, group in work:
                rest, inner = [], list(q)
                for pl in area:
                    inner, out = cut(inner, pl)
                    if len(out) > 2: rest += fan(out)
                    if len(inner) < 3: inner = []; break
                inner = fan(inner) if inner else []
                new += [(e, color, g, group) for e in inner] + [(e, c, g, group) for e in rest] if inner else [(q, c, g, group)]
            work = new
        done = []                                               # corners on the edge of a neighbour: divide it, no gaps
        corners = {}
        for i, (q, c, g, group) in enumerate(work):             # one point instead of some with less than 0.02 mm between them
            near = corners.setdefault(group, {}); e = []
            for p, n in q:
                m = next((v for v in near.values() if math.dist(v, p) < 2e-5), None)
                if m is None: m = near[p] = p
                e.append((m, n))
            work[i] = (tuple(e), c, g, group)
        work = [w for w in work if len(set(p for p, _ in w[0])) == 3]
        def between(p, a, b):                                   # part of the way from a to b if p is on that line
            d = sub(b, a); e = sub(p, a); l = dot(d, d); w = dot(e, d)/l
            return w if p != a and p != b and 0 < w < 1 and dot(e, e) - w*w*l < 1.6e-9 else None
        while work:
            q, c, g, group = work.pop(); sides = [(q[i], q[(i + 1) % 3], q[(i + 2) % 3]) for i in range(3)]
            if any(between(o[0], a[0], b[0]) for a, b, o in sides): continue        # no area
            for a, b, o in sides:
                hit = next(((p, w) for p, w in ((p, between(p, a[0], b[0])) for p in corners[group].values()) if w), None)
                if hit:
                    h = (hit[0], tuple(x + (y - x)*hit[1] for x, y in zip(a[1], b[1])))
                    work += [((a, h, o), c, g, group), ((h, b, o), c, g, group)]; break
            else: done.append((tuple(p for p, _ in q), c, g, group, tuple(unit(n) for _, n in q)))
        s.tris[first:last] = done
    def shade(s, verts):
        """Part of the light of the surroundings that reaches each corner"""
        rnd = random.Random(5); rays = []
        for i in range(28):                                     # directions around z, more of them ahead
            r = math.sqrt((i + .5)/28); a = i*2.399963; rays.append((r*math.cos(a), r*math.sin(a), math.sqrt(1 - r*r)))
        tris = [(q[0], sub(q[1], q[0]), sub(q[2], q[0])) for q, *_ in s.tris if max(math.dist(q[0], q[1]), math.dist(q[1], q[2]), math.dist(q[2], q[0])) > s.reach*.09]
        balls = []
        for a, e, f in tris:
            c = tuple(p + (u + v)/3 for p, u, v in zip(a, e, f))
            balls.append((c, max(math.dist(c, a), math.dist(c, tuple(p + u for p, u in zip(a, e))), math.dist(c, tuple(p + u for p, u in zip(a, f))))))
        done = {}; out = []
        for e in verts:
            n = e[4:7]; o = tuple(p + .004*q for p, q in zip(e[:3], n)); key = tuple(round(v, 2) for v in o + n)
            if key not in done:
                near = [t for t, (c, r) in zip(tris, balls) if math.dist(c, o) < r + s.reach and dot(sub(c, o), n) > -r]
                u = unit(cross(n, (0, 1, 0) if abs(n[1]) < .9 else (1, 0, 0))); v = cross(n, u); free = 0.0
                for x, y, z in rays:
                    d = tuple(x*p + y*q + z*w for p, q, w in zip(u, v, n)); far = 1.0
                    for a, g, h in near:
                        p = cross(d, h); det = dot(g, p)
                        if abs(det) < 1e-9: continue
                        t = sub(o, a); i = dot(t, p)/det
                        if i < 0 or i > 1: continue
                        q = cross(t, g); j = dot(d, q)/det
                        if j < 0 or i + j > 1: continue
                        k = dot(h, q)/det
                        if .003 < k < s.reach: far = min(far, (k/s.reach)**1.0)
                    free += far
                done[key] = s.dark + (1 - s.dark)*free/len(rays)
            out.append(done[key])
        return out
    def data(s):
        verts, index, seen, far = [], [], {}, 0.0
        for (q, c, g, *_), corner in zip(s.tris, s.normals(s.tris)):
            n = cross(sub(q[1], q[0]), sub(q[2], q[0]))
            ax = max(range(3), key=lambda k: abs(n[k]))
            for p, m in zip(q, corner):
                u, v = {0: (p[2], p[1]), 1: (p[0], p[2]), 2: (p[0], p[1])}[ax]
                e = (p[0], p[1], p[2], u/s.tile, *m, -v/s.tile, c[2]/255, c[1]/255, c[0]/255, g)
                k = tuple(round(w, 4) for w in e)
                if k not in seen: seen[k] = len(verts); verts.append(e); far = max(far, math.sqrt(dot(p, p)))
                index.append(seen[k])
        assert len(verts) <= 4096, len(verts)
        if s.reach: verts = [e[:8] + tuple(c*(1 if e[11] > 0 else k) for c in e[8:11]) + e[11:] for e, k in zip(verts, s.shade(verts))]
        return verts, index, far

RED, WHITE, GRAY, DARK, STEEL, BLACK = (186, 46, 40), (232, 233, 236), (128, 134, 142), (62, 64, 70), (104, 110, 120), (30, 31, 34)
GLASS, CREAM, BRICK, ROOF, WOOD, GREEN = (46, 74, 104), (226, 214, 188), (164, 92, 70), (142, 70, 54), (120, 88, 60), (74, 104, 62)

COAT = (204, 205, 209)
GAP = (140, 142, 147)
PAINT, METAL, SHINE = -.35, -.5, -1.0                          # Negative glow = reflecting surface

def Outside(m, wings=True):
    """Wings and struts, seen from the cockpit too"""
    k = len(m.tris); m.wing((.0, 1.02, .52, -.98, .20), (5.4, 1.14, .40, -.72, .14), COAT, glow=PAINT, cuts=2); m.tris = [q for q in m.tris if any(abs(p[0]) > 1e-6 for p in q[0])]     # without the hidden ends in the middle
    m.paint(k, len(m.tris), RED, *(((x, 0, 0, -4.5),) for x in (1, -1)))
    m.paint(k, len(m.tris), GAP, *(((x, 0, 0, -a), (-x, 0, 0, b), (0, 0, 1, z + .022), (0, 0, -1, .022 - z), (0, 1, 0, -.02222*a - 1.02)) for x in (1, -1) for a, b, z in ((.7, 2.7, .61), (2.76, 4.9, .59))))    # gaps of the flaps and the ailerons, on top
    m.wing((5.4, 1.14, .40, -.72, .14), (5.56, 1.16, .22, -.60, .03), RED, glow=PAINT)
    m.wing((.54, -.36, .32, .16, .04), (2.55, 1.0, .20, .04, .04), COAT, glow=PAINT)

def Plane():
    """The own plane, origin = center of gravity"""
    m = Model(3.0, 42, 1.2, .3)
    body = [(2.30, 0, .02, .20, .19, 2), (2.22, 0, .02, .33, .30, 2.1), (2.02, 0, .01, .43, .38, 2.4), (1.5, 0, .01, .49, .43, 2.8), (.95, 0, .02, .55, .50, 3.2),
            (-.2, 0, .02, .565, .51, 3.3), (-1.2, 0, .03, .54, .50, 3.1), (-2.6, 0, .13, .34, .37, 2.6), (-4.0, 0, .235, .18, .25, 2.3), (-5.35, 0, .32, .05, .13, 2.2)]
    m.smooth(body, COAT, 18, 2, glow=PAINT)
    band = [(2.02, .00, .040), (1.5, -.005, .056), (.95, .0, .066), (-.2, .0, .068), (-1.2, .012, .064), (-2.6, .11, .050), (-4.0, .213, .036), (-5.35, .318, .018)]     # z, middle, half height
    def line(p, q, k):                                          # plane through the edge of the band, k: 1 = lower, -1 = upper edge
        a, b = p[1] - k*p[2], q[1] - k*q[2]; w = (b - a)/(q[0] - p[0]); return (0, k, -k*w, -k*(a - w*p[0]))
    m.paint(0, len(m.tris), RED, *(((0, 0, -1, p[0]), (0, 0, 1, -q[0]), line(p, q, 1), line(p, q, -1)) for p, q in zip(band, band[1:])))
    m.smooth([(1.08, 0, .46, .44, .06, 4), (.80, 0, .60, .465, .18, 4.5), (.45, 0, .71, .475, .25, 5), (-.3, 0, .74, .485, .25, 5), (-1.0, 0, .69, .46, .25, 5), (-1.6, 0, .60, .36, .17, 4), (-2.3, 0, .46, .22, .05, 3)], GLASS, 14, 2, glow=SHINE)
    for z, w in ((.42, .478), (-.42, .488), (-1.05, .456)):      # frames of the windows
        m.box(w - .035, .46, z - .035, w + .012, .96, z + .035, COAT, mirror=True, glow=PAINT)
    m.tube((.452, .47, 1.04), (.467, .945, .47), .026, .026, COAT, 8, mirror=True, glow=PAINT)
    m.box(-.506, .93, -1.0, .506, 1.006, .5, COAT, glow=PAINT)
    Outside(m)
    k = len(m.tris); m.wing((.05, .36, -4.35, -5.35, .11), (1.7, .36, -4.60, -5.35, .07), COAT, glow=PAINT)
    m.paint(k, len(m.tris), GAP, *(((x, 0, 0, -.1), (-x, 0, 0, 1.66), (0, 0, 1, 5.06), (0, 0, -1, -5.02), (0, 1, 0, -.36)) for x in (1, -1)))
    m.wing((.0, .30, -3.7, -5.45, .11), (.0, .62, -4.3, -5.50, .10), COAT, False, PAINT)
    m.wing((.0, .62, -4.3, -5.50, .10), (.0, 1.62, -4.95, -5.70, .06), RED, False, PAINT, 2)
    m.smooth([(2.62, 0, .02, .015, .015, 2), (2.55, 0, .02, .09, .09, 2), (2.42, 0, .02, .15, .15, 2), (2.27, 0, .02, .17, .17, 2)], RED, 14, 2, glow=SHINE)
    for x in (-.2, .2): m.tube((x, .02, 2.12), (x, .02, 2.285), .085, .085, BLACK, 12)                                # air for the engine
    m.tube((.24, -.36, 1.7), (.26, -.56, 1.5), .035, .035, STEEL, 8, glow=METAL)                                      # exhaust
    for x, z, y in ((1.3, -.38, -1.03), (0, 1.35, -1.05)):
        r = 1.25 + y - .02
        m.torus((x, y, z), .148, .062, BLACK, 13, 6, axis='x')
        m.tube((x - .045, y, z), (x + .045, y, z), .10, .10, (150, 154, 160), 12, glow=METAL)
        if x: m.torus((-x, y, z), .148, .062, BLACK, 13, 6, axis='x'); m.tube((-x - .045, y, z), (-x + .045, y, z), .10, .10, (150, 154, 160), 12, glow=METAL)
        if x: m.tube((.45, -.42, z + .05), (x - .05, y + .02, z), .05, .035, STEEL, 8, mirror=True, glow=METAL)
        else: m.tube((0, -.4, 1.5), (0, y + .1, z), .05, .04, STEEL, 8, glow=METAL)
        m.smooth([(z + .36, x, y + .06, .02, .03, 2), (z + .1, x, y + .10, .12, .16, 2.4), (z - .25, x, y + .10, .10, .14, 2.4), (z - .6, x, y + .08, .02, .03, 2)], COAT, 10, 1, mirror=x > 0, glow=PAINT)
    m.tube((5.5, 1.15, .1), (5.62, 1.15, .1), .04, .03, (255, 255, 255), 8, 1.0, True)
    m.tube((0, .95, -.9), (0, 1.32, -1.05), .012, .006, BLACK, 6)
    return m

def Prop():
    """Standing propeller, origin = its center"""
    m = Model(3.0)
    m.wing((.0, 0, .05, -.05, .05), (.95, 0, .03, -.03, .02), BLACK, False); m.wing((-.0, 0, .05, -.05, .05), (-.95, 0, .03, -.03, .02), BLACK, False)
    n = Model(3.0); n.tris = [(tuple((p[0], p[1] + p[2]*1.6, p[2]) for p in q), c, g, k) for q, c, g, k in m.tris]
    return n

def Cowl():
    """Parts of the plane that the pilot sees through the windows"""
    m = Model(3.0, 42)
    m.smooth([(2.24, 0, -.10, .33, .28, 2.2), (2.10, 0, -.08, .42, .35, 2.4), (1.5, 0, -.08, .50, .395, 2.8), (1.04, 0, -.12, .55, .42, 3.2)], COAT, 32, 3, glow=PAINT)
    Outside(m)
    m.smooth([(2.60, 0, -.05, .02, .02, 2), (2.45, 0, -.05, .14, .14, 2), (2.24, 0, -.05, .17, .17, 2)], RED, 16, 2, glow=SHINE)
    return m

def Hangar():
    m = Model(8.0, 42, 6, .4); n = 12; C = (150, 160, 168)
    def arc(r): return [(r*math.cos(math.pi*i/n), 1.5 + .62*r*math.sin(math.pi*i/n)) for i in range(n + 1)]
    def ring(r, z): return [(x, y, z) for x, y in arc(r)] + [(-r, 0, z), (r, 0, z)]
    m.rings([ring(13, -15), ring(13, 15)], C)
    m.rings([ring(13.4, 14.6), ring(13.4, 15.3)], WHITE)
    m.rings([ring(13.4, -15.3), ring(13.4, -14.6)], WHITE)
    m.box(-10.5, 0, 15.1, 10.5, 6.2, 15.45, DARK)
    for i in range(6): m.box(-10.4 + i*3.5, .1, 15.4, -7.1 + i*3.5, 6.0, 15.6, (92, 104, 118) if i not in (2, 3) else BLACK)
    m.box(-7, 6.9, 15.2, 7, 8.4, 15.6, RED)
    return m

def Tower():
    m = Model(6.0, 42, 5, .4)
    m.box(-9, 0, -5, 9, 4.2, 5, CREAM); m.box(-9.4, 4.2, -5.4, 9.4, 4.7, 5.4, DARK)
    m.box(-8, 1.3, 4.9, 8, 3.0, 5.1, GLASS, glow=SHINE); m.box(-8, 1.3, -5.1, 8, 3.0, -4.9, GLASS, glow=SHINE)
    m.box(-2.6, 4, -2.6, 2.6, 11, 2.6, CREAM)
    m.loft([(11, 0, 0, 3.0, 3.0, 8), (11.5, 0, 0, 3.4, 3.4, 8)], DARK, 8, axis='y')
    m.loft([(11.5, 0, 0, 2.9, 2.9, 8), (14.0, 0, 0, 3.5, 3.5, 8)], GLASS, 8, axis='y', glow=SHINE)
    m.loft([(14.0, 0, 0, 3.8, 3.8, 8), (14.7, 0, 0, 3.4, 3.4, 8)], RED, 8, axis='y')
    m.tube((0, 14.7, 0), (0, 19, 0), .1, .05, STEEL, 6)
    return m

def Sock():
    m = Model(4.0); m.tube((0, 0, 0), (0, 6, 0), .09, .07, WHITE, 8)
    for i in range(5): m.tube((0, 5.8 - i*.09, .1 + i*.75), (0, 5.71 - i*.09, .85 + i*.75), .48 - i*.05, .43 - i*.05, RED if i % 2 == 0 else WHITE, 10)
    return m

def House():
    m = Model(5.0, 42, 4, .4); m.box(-5, 0, -4, 5, 3.6, 4, CREAM)
    m.rings([[(x, 3.5, -4.6), (x, 3.5, 4.6), (x, 6.9, 0)] for x in (-5.5, 5.5)], ROOF)
    m.box(2, 5, -1.2, 3, 7.6, -.2, BRICK)
    for z in (4.0, -4.05):
        for x in (-3.4, 0, 3.0): m.box(x - .6, 1.2, z, x + .6, 2.6, z + .05, GLASS, glow=SHINE)
    return m

def Barn():
    m = Model(6.0, 42, 5, .4); m.box(-9, 0, -5.5, 9, 4.6, 5.5, WOOD)
    m.rings([[(x, 4.4, -6.2), (x, 4.4, 6.2), (x, 8.6, 0)] for x in (-9.6, 9.6)], (120, 104, 96))
    m.box(-2.2, 0, 5.4, 2.2, 3.8, 5.6, DARK)
    m.tube((13, 0, 0), (13, 11, 0), 2.4, 2.4, (176, 180, 184), 12); m.tube((13, 11, 0), (13, 12.4, 0), 2.4, .3, GRAY, 12)
    return m

def Church():
    m = Model(6.0, 42, 6, .4); m.box(-5, 0, -9, 5, 7, 9, CREAM)
    m.rings([[(-5.6, 6.9, z), (0, 12, z), (5.6, 6.9, z)] for z in (-9.6, 9.4)], ROOF)
    m.box(-2.8, 0, 9, 2.8, 17, 14.6, CREAM); m.box(-3.1, 17, 8.7, 3.1, 28, 14.9, (86, 92, 104), .02)
    for x in (-5.05, 5.0):
        for z in (-6, -2, 2, 6): m.box(x, 2, z - .6, x + .05, 5.4, z + .6, GLASS, glow=SHINE)
    return m

def Lamp():
    m = Model(1.0); m.box(-.7, .1, -.5, .7, .8, .5, (255, 255, 255), glow=1.0); m.box(-.8, 0, -.3, .8, .12, .3, DARK); return m

def Light():
    m = Model(1.0); m.box(-.16, 0, -.16, .16, .45, .16, (255, 244, 200), glow=1.0); return m

def Truck():
    m = Model(3.0); m.box(-1.2, .5, -3.6, 1.2, 1.1, 3.4, DARK); m.box(-1.1, 1.1, 1.7, 1.1, 2.6, 3.3, (222, 172, 48), .9)
    m.tube((0, 1.9, -3.5), (0, 1.9, 1.4), .95, .95, WHITE, 14); m.box(-.95, 1.8, 3.0, .95, 2.4, 3.32, GLASS, glow=SHINE)
    for z in (-2.6, 2.3): m.tube((1.0, .5, z), (1.3, .5, z), .5, .5, BLACK, 12, mirror=True)
    return m

if __name__ == '__main__':
    models = [f() for f in (Plane, Prop, Cowl, Hangar, Tower, Sock, House, Barn, Church, Lamp, Light, Truck)]
    head, body = b'', b''; start = 4 + 20*len(models)
    with ProcessPoolExecutor() as pool: done = list(pool.map(Model.data, models))
    for v, i, far in done:
        vo = start + len(body)
        body += b''.join(struct.pack('<12f', *e) for e in v); io = start + len(body)
        body += struct.pack('<%dH' % len(i), *i) + b'\0'*(len(i)*2 % 4); head += struct.pack('<4If', len(v), len(i)//3, vo, io, far)
        print(len(v), len(i)//3, round(far, 2))
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Models.bin'), 'wb') as f: f.write(struct.pack('<I', len(models)) + head + body)
