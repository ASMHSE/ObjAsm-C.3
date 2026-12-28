# ==================================================================================================
# Title:   Maze3D_Hands.py
# Purpose: Create the hands of the player: Models.bin in the folder of this script.
#          Only the standard library of Python 3 is needed. It takes about 20 seconds.
# Usage:   python Maze3D_Hands.py
# Note:    Units: cells, x = right, y = up, z = front, the same as in Maze3D_Models.inc.
#          A hand is one smooth surface around a skeleton of round bones. The surface is the place where
#          a distance function is 0. It is divided into a grid of cubes, each cube that contains the
#          surface gets a corner (surface nets). Sleeve and nails are surfaces of their own.
#          Format of the file: see Common\SceneModels.inc. Models: 0 = right hand, 1 = left hand.
# ==================================================================================================
import math, os, struct
HERE = os.path.dirname(os.path.abspath(__file__))
SKIN, FOLD, NAIL, CLOTH, CUFF = (238, 184, 150), (196, 112, 84), (250, 214, 194), (104, 124, 88), (80, 98, 68)

def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]
def unit(a): l = math.sqrt(dot(a, a)) or 1.0; return (a[0]/l, a[1]/l, a[2]/l)

def bone(a, b, ra, rb):
    """Round bone from a to b, the radius changes from ra to rb"""
    d = sub(b, a); q = dot(d, d)
    def f(p):
        e = sub(p, a); t = max(0.0, min(1.0, dot(e, d)/q)); c = (e[0] - d[0]*t, e[1] - d[1]*t, e[2] - d[2]*t)
        return math.sqrt(dot(c, c)) - (ra + (rb - ra)*t)
    r = max(ra, rb); f.low = [min(a[k], b[k]) - r for k in (0, 1, 2)]; f.high = [max(a[k], b[k]) + r for k in (0, 1, 2)]
    return f

def pipe(a, b, r, edge):
    """Cylinder with rounded ends"""
    d = sub(b, a); l = math.sqrt(dot(d, d)); d = unit(d)
    def f(p):
        e = sub(p, a); t = dot(e, d); c = (e[0] - d[0]*t, e[1] - d[1]*t, e[2] - d[2]*t)
        x = math.sqrt(dot(c, c)) - r + edge; y = abs(t - l/2) - l/2 + edge
        return min(max(x, y), 0.0) + math.hypot(max(x, 0.0), max(y, 0.0)) - edge
    f.low = [min(a[k], b[k]) - r for k in (0, 1, 2)]; f.high = [max(a[k], b[k]) + r for k in (0, 1, 2)]
    return f

def join(parts):
    """Smooth sum of (function, width of the soft seam)"""
    def f(p):
        v = 1.0
        for g, k in parts:
            w = g(p); h = max(k - abs(v - w), 0.0)/k; v = min(v, w) - h*h*k/4
        return v
    f.low = [min(g.low[k] for g, _ in parts) for k in (0, 1, 2)]; f.high = [max(g.high[k] for g, _ in parts) for k in (0, 1, 2)]
    return f

class Model:
    def __init__(s): s.v, s.i, s.r = [], [], 0.0

    def surface(s, f, step, color, fold=None, gloss=-.05, reach=.0035):
        n = [int((f.high[k] - f.low[k])/step) + 4 for k in (0, 1, 2)]; o = [f.low[k] - 1.5*step for k in (0, 1, 2)]
        D = {}; far = 1.8*step
        for x in range(n[0]):                                                               # Distances, large steps through empty space
            for y in range(n[1]):
                z = 0
                while z < n[2]:
                    d = D[x, y, z] = f((o[0] + x*step, o[1] + y*step, o[2] + z*step))
                    skip = int((abs(d) - far)/step)
                    for q in range(1, skip + 1): D[x, y, z + q] = d
                    z += max(1, skip + 1)
        first = len(s.v); N = {}
        def slope(p, h=step*.2):
            return unit(tuple(f(tuple(p[k] + h*(k == a) for k in (0, 1, 2))) - f(tuple(p[k] - h*(k == a) for k in (0, 1, 2))) for a in (0, 1, 2)))
        C = [(a, b, c) for a in (0, 1) for b in (0, 1) for c in (0, 1)]
        E = [(a, b) for a in C for b in C if a < b and sum(map(abs, sub(a, b))) == 1]
        for x in range(n[0] - 1):
            for y in range(n[1] - 1):
                for z in range(n[2] - 1):
                    if D[x, y, z] > far*2: continue
                    w = {c: D[x + c[0], y + c[1], z + c[2]] for c in C}
                    if all(e > 0 for e in w.values()) or all(e <= 0 for e in w.values()): continue
                    q = []
                    for a, b in E:
                        if (w[a] > 0) != (w[b] > 0): t = w[a]/(w[a] - w[b]); q.append(tuple(a[k] + (b[k] - a[k])*t for k in (0, 1, 2)))
                    m = [sum(e[k] for e in q)/len(q) for k in (0, 1, 2)]; p = tuple(o[k] + ((x, y, z)[k] + m[k])*step for k in (0, 1, 2))
                    for _ in (0, 1): g = slope(p); d = f(p); p = tuple(p[k] - g[k]*d for k in (0, 1, 2))   # Exactly to the surface
                    g = slope(p); c = color
                    if fold:                                                                 # Darker and redder between the fingers
                        a = max(0.0, min(1.0, f(tuple(p[k] + g[k]*reach for k in (0, 1, 2)))/reach)); a = a*a*(3 - 2*a)
                        c = tuple(fold[k]*(.55 + .45*a)*(1 - a) + color[k]*a for k in (0, 1, 2))
                    N[x, y, z] = len(s.v); s.v.append((*p, p[0]*.1, *g, p[1]*.1, c[2]/255, c[1]/255, c[0]/255, gloss)); s.r = max(s.r, math.sqrt(dot(p, p)))
        for (x, y, z) in N:                                                                  # A rectangle around each edge that crosses the surface
            for a in (0, 1, 2):
                e = [x, y, z]; e[a] += 1
                if (D[x, y, z] > 0) == (D[tuple(e)] > 0): continue
                b, c = (a + 1) % 3, (a + 2) % 3
                def at(i, j): k = [x, y, z]; k[b] -= i; k[c] -= j; return N[tuple(k)]
                q = [at(0, 0), at(1, 0), at(1, 1), at(0, 1)]
                for t in ((q[0], q[1], q[2]), (q[0], q[2], q[3])):
                    P = [s.v[k][:3] for k in t]; A, B = sub(P[1], P[0]), sub(P[2], P[0])
                    g = (A[1]*B[2] - A[2]*B[1], A[2]*B[0] - A[0]*B[2], A[0]*B[1] - A[1]*B[0])
                    s.i += t if dot(g, s.v[t[0]][4:7]) > 0 else (t[0], t[2], t[1])           # Clockwise from outside
        return s

    def nail(s, c, along, up, long, wide):
        """Flat half ball on a finger"""
        up = unit(up); along = unit(sub(along, tuple(up[k]*dot(along, up) for k in (0, 1, 2))))
        side = (up[1]*along[2] - up[2]*along[1], up[2]*along[0] - up[0]*along[2], up[0]*along[1] - up[1]*along[0]); first = len(s.v); K = 14
        for ring, (r, h) in enumerate(((0, 1), (.6, .8), (1, 0))):
            for k in range(K if ring else 1):
                a = 2*math.pi*k/K; x, y = r*math.copysign(abs(math.cos(a))**.7, math.cos(a)), r*math.copysign(abs(math.sin(a))**.7, math.sin(a))
                p = tuple(c[j] + along[j]*x*long + side[j]*y*wide + up[j]*(h*.35*wide) for j in (0, 1, 2)); g = unit(tuple(up[j] + side[j]*y*.7 + along[j]*x*.3 for j in (0, 1, 2)))
                s.v.append((*p, p[0]*.1, *g, p[1]*.1, NAIL[2]/255, NAIL[1]/255, NAIL[0]/255, -.35))
        T = [(first, first + 1 + k, first + 1 + (k + 1) % K) for k in range(K)]
        for k in range(K): a, b = first + 1 + k, first + 1 + (k + 1) % K; T += [(a, a + K, b), (b, a + K, b + K)]
        for t in T:
            P = [s.v[k][:3] for k in t]; A, B = sub(P[1], P[0]), sub(P[2], P[0]); g = (A[1]*B[2] - A[2]*B[1], A[2]*B[0] - A[0]*B[2], A[0]*B[1] - A[1]*B[0])
            s.i += t if dot(g, up) > 0 else (t[0], t[2], t[1])

    def sleeve(s, wrist, elbow, r):
        d = unit(sub(elbow, wrist)); at = lambda t: tuple(wrist[k] + d[k]*t for k in (0, 1, 2))
        s.surface(join([(pipe(at(.004), elbow, r, .002), .001), (bone(at(.030), at(.031), r*1.03, r*1.03), .006), (bone(at(.052), at(.053), r*1.04, r*1.04), .006)]), .0056, CLOTH, tuple(e*.6 for e in CLOTH), -.02)
        s.surface(pipe(at(0), at(.0085), r*1.09, .0018), .0036, CUFF, None, -.02)

def chain(points, seam):
    return [(bone(a[:3], b[:3], a[3], b[3]), seam) for a, b in zip(points, points[1:])]

def Right():
    """Around a grip: x = -0.0072..0.0072, tilted by 10 degrees"""
    m = Model(); W = (0, -.0300, -.0440)
    p = [(bone((-.0040, -.0290, -.050), (-.0040, -.0260, -.034), .0080, .0080), .004), (bone((.0040, -.0310, -.050), (.0045, -.0270, -.034), .0082, .0082), .008)]
    p += chain([(-.0045, -.0290, -.031, .0080), (.0060, -.0290, -.028, .0084)], .010) + chain([(-.0040, -.0200, -.0270, .0070), (.0065, -.0200, -.0250, .0072)], .010)
    p += chain([(-.0088, -.0148, -.0185, .0052), (.0090, -.0140, -.0170, .0050)], .008)                                    # Between thumb and forefinger
    p += chain([(-.0040, -.0260, -.0360, .0066), (-.0098, -.0150, -.0165, .0056), (-.0122, -.0082, .0000, .0042), (-.0116, -.0056, .0125, .0037)], .0045)      # Thumb
    p += chain([(.0060, -.0220, -.0340, .0058), (.0116, -.0125, -.0050, .0046), (.0122, -.0105, .0070, .0039), (.0088, -.0106, .0165, .0036), (.0020, -.0112, .0178, .0033)], .0040)
    for k, (y, z) in enumerate(((-.0196, .0100), (-.0268, .0088), (-.0334, .0076))):
        r = (.0040, .0039, .0035)[k]
        p += chain([(.0060, -.0250 - .002*k, -.0320, .0056), (.0126 - .0006*k, y - .0004, -.0050, r + .0005), (.0112, y, z, r), (-.0084, y - .0004, z + .0004, r - .0003), (-.0116, y - .0008, z - .0075, r - .0006)], .0014)
    m.surface(join(p), .00200, SKIN, FOLD)
    m.nail((-.0137, -.0030, .0128), (0, .15, 1), (-.62, .78, -.05), .0031, .0023)
    m.sleeve((0, -.0292, -.0430), (0, -.0440, -.1020), .0162)
    return m

def Left():
    """Below the barrel: the thumb is on the left side, the other fingers on the right side"""
    m = Model()
    p = [(bone((-.0135, -.0330, .0220), (-.0090, -.0220, .0430), .0088, .0078), .004), (bone((-.0070, -.0360, .0250), (-.0030, -.0240, .0460), .0085, .0076), .008)]
    p += chain([(-.0080, -.0185, .0460, .0066), (-.0060, -.0165, .0640, .0058)], .008) + chain([(.0000, -.0185, .0490, .0062), (.0010, -.0165, .0660, .0056)], .008)
    p += chain([(-.0090, -.0220, .0420, .0066), (-.0126, -.0140, .0510, .0052), (-.0130, -.0062, .0590, .0041), (-.0121, .0002, .0690, .0036)], .0045)
    for k in range(4):
        z = .0470 + .0074*k; r = (.0034, .0038, .0039, .0037)[k]
        p += chain([(.0010, -.0180, z, .0052), (.0095, -.0138, z, r + .0004), (.0131, -.0062, z + .0004, r), (.0118, .0022, z + .0008, r - .0005)], .0014)
    m.surface(join(p), .00200, SKIN, FOLD)
    m.nail((-.0150, .0016, .0690), (.05, .55, 1), (-.92, .38, .05), .0031, .0023)
    m.sleeve((-.0102, -.0295, .0320), (-.0125, -.0640, -.0330), .0158)
    return m

if __name__ == '__main__':
    head, body = b'', b''; start = 4 + 20*2; start += -start % 16
    for f in (Right, Left):
        m = f(); a = start + len(body); assert len(m.v) <= 4096, len(m.v)                       # Largest mesh of the camera
        body += b''.join(struct.pack('<12f', *e) for e in m.v); b = start + len(body)
        body += struct.pack('<%dH' % len(m.i), *m.i); body += b'\0'*(-len(body) % 16)
        head += struct.pack('<4If', len(m.v), len(m.i)//3, a, b, m.r); print('%-6s %5u vertices %5u triangles  radius %.3f' % (f.__name__, len(m.v), len(m.i)//3, m.r))
    data = struct.pack('<I', 2) + head
    with open(os.path.join(HERE, 'Models.bin'), 'wb') as o: o.write(data + b'\0'*(start - len(data)) + body)
