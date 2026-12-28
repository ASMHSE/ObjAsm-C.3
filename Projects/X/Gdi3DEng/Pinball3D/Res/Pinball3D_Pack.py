# ==================================================================================================
# Title:      Pinball3D_Pack.py
# Author:     G. Friedrich
# Purpose:    Makes the pictures of the game from the results of Pinball3D_Render.py, and writes
#             ..\Pinball3D_Table.inc.
# Notes:      - blender -b --factory-startup -P Pinball3D_Pack.py -- FOLDER
#             - Table.png     the table, all lamps off
#               Depth.png     red, green: distance to the camera, blue: coverage of the table
#               Lamps.png     what each lamp adds to the picture
#               Parts.png     moving parts, PartsDepth.png their distances
#               Around.jpg  surroundings that the ball reflects. Space.jpg  background
# ==================================================================================================
import bpy, math, os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.dont_write_bytecode = True
from Pinball3D_Layout import *
SRC = sys.argv[sys.argv.index('--') + 1]
CX = 600                                                # First column of the table picture

def load(name):                                         # Rows from top to bottom
    im = bpy.data.images.load(os.path.join(SRC, name + '_0001.exr')); w, h = im.size
    a = np.empty(w*h*4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im)
    return a.reshape(h, w, 4)[::-1]
def save(name, a, **kw):                                # a: 0..1, 3 channels
    h, w = a.shape[:2]; im = bpy.data.images.new(name, w, h, alpha=False)
    p = np.ones((h, w, 4), np.float32); p[..., :3] = a[::-1]; im.pixels.foreach_set(p.ravel())
    im.filepath_raw = os.path.join(HERE, name); im.file_format = 'JPEG' if name.endswith('.jpg') else 'PNG'
    im.save(**kw); print(name, w, h, os.path.getsize(im.filepath_raw)//1024, 'KB')
def show(c):                                            # Light to screen: Khronos PBR neutral, then sRGB
    c = np.maximum(c, 0); x = c.min(-1, keepdims=True); c = c - np.where(x < .08, x - 6.25*x*x, .04)
    p = c.max(-1, keepdims=True); s = .76; d = 1 - s; n = 1 - d*d/(p + d - s); k = np.where(p > s, n/np.maximum(p, 1e-6), 1); g = 1 - 1/(.15*(p - n) + 1)
    c = np.where(p > s, c*k*(1-g) + n*g, c)
    return np.clip(np.where(c <= .0031308, 12.92*c, 1.055*np.maximum(c, 1e-6)**(1/2.4) - .055), 0, 1)
def blur(a, s):                                         # Three box filters are almost a Gauss filter
    r = max(1, int(s))
    for axis in (0, 1):
        for _ in range(3):
            pad = [(0, 0)]*a.ndim; pad[axis] = (r+1, r); c = np.cumsum(np.pad(a, pad).astype(np.float64), axis)
            n = a.shape[axis]; a = ((np.take(c, range(2*r+1, 2*r+1+n), axis) - np.take(c, range(0, n), axis))/(2*r+1)).astype(np.float32)
    return a
glow = lambda a: a + .10*blur(a, 7) + .07*blur(a, 24)   # The eye sees a shine around bright lamps
def pack_depth(d, alpha=None):
    v = np.clip((d[..., 0] - 10)*2000, 0, 65535).astype(np.uint32)
    return np.stack([(v >> 8)/255, (v & 255)/255, np.ones_like(d[..., 0]) if alpha is None else np.clip(alpha, 0, 1)], -1)

base = load('table_base')[..., :3]
try: alpha = load('table_alpha')[..., 0]
except Exception: alpha = (load('table_depth')[..., 0] < 100).astype(np.float32)
bright = np.minimum(np.maximum(base - 1, 0), 4); shine = .10*blur(bright, 7) + .07*blur(bright, 24)
base = base + shine
SHOW = show(base); H, W = base.shape[:2]; FAR = pack_depth(load('far_depth'), alpha)
save('Table.png', SHOW); save('Depth.png', FAR)
L = ['', 'PINLAYER struc                                          ;Part of the table picture that can change',
     '  dLeft         DWORD     ?                             ;Place in Table.png [pixel]', '  dTop          DWORD     ?', '  dWidth        DWORD     ?', '  dHigh         DWORD     ?',
     '  dFromX        DWORD     ?                             ;Place in Lamps.png or Parts.png', '  dFromY        DWORD     ?', '  dFrames       DWORD     ?                             ;Pictures, one below the other', 'PINLAYER ends', '']
eq = lambda n, v: L.append('%-20sequ   %s' % (n, v))
eq('TABLE_SIZEX', W); eq('TABLE_SIZEY', H)

# Lamps: difference between the table with and without the lamp
crops = []
for name in LAMPS:
    a = np.maximum(load('table_' + name)[..., :3], 0); a[a.max(-1) < .002] = 0
    d = show(base + glow(a)) - SHOW; m = d.max(-1) > 5/255; ys, xs = np.where(m.any(1))[0], np.where(m.any(0))[0]
    y0, y1, x0, x1 = ys[0], ys[-1]+1, xs[0], xs[-1]+1
    d = np.maximum(d[y0:y1, x0:x1] - 2/255, 0)
    e = np.minimum(1, np.minimum(np.minimum(np.arange(y1-y0), np.arange(y1-y0)[::-1])[:, None], np.minimum(np.arange(x1-x0), np.arange(x1-x0)[::-1])[None])/8)
    crops.append((name, x0, y0, d*e[..., None]))        # No visible border
order = sorted(range(len(crops)), key=lambda i: -crops[i][3].shape[0]); AW = 1360; x = y = row = 0; pos = {}
for i in order:
    h, w = crops[i][3].shape[:2]
    if x + w > AW: x = 0; y += row; row = 0
    pos[i] = (x, y); x += w; row = max(row, h)
atlas = np.zeros((y + row, AW, 3), np.float32)
for i, (x, y) in pos.items(): d = crops[i][3]; atlas[y:y+d.shape[0], x:x+d.shape[1]] = d
save('Lamps.png', atlas)
eq('LAMPS_SIZEY', atlas.shape[0]); eq('LAMP_COUNT', len(crops))
for i, n in enumerate(LAMPS): eq('LAMP_' + n.upper(), i)
rows = []
for i, (n, x, y, d) in enumerate(crops): rows.append('{%d, %d, %d, %d, %d, %d, 1}' % (x, y, d.shape[1], d.shape[0], *pos[i]))

# Moving parts
parts = []; PA, PD, PR = [], [], []
def part(name, files, rect, x0, x1):
    f = np.float32; full = 1440; top, end = (full - int(f(1 - y/full)*f(full)) for y in (rect[1], rect[3]))
    rect = (rect[0], top, rect[2], end)                 # Blender rounds the rows of a part this way
    A, D = [], []
    for f in files:
        c = load(f + '_base')[..., :3] + shine[rect[1]:rect[3], rect[0]-CX:rect[2]-CX]
        c = show(c); old = SHOW[rect[1]:rect[3], rect[0]-CX:rect[2]-CX]; far = pack_depth(load(('far' + f if f[:5] in ('radar', 'cargo') else f) + '_depth')); oldfar = FAR[rect[1]:rect[3], rect[0]-CX:rect[2]-CX]
        m = np.clip(blur((blur(np.abs(c - old).max(-1), 2) > 5/255).astype(np.float32), 3)*4, 0, 1)[..., None]
        A.append((old + (c - old)*m)[:, x0-rect[0]:x1-rect[0]]); D.append(np.where(m > .5, far, oldfar)[:, x0-rect[0]:x1-rect[0]])  # Equal to the table where nothing has moved
    parts.append((name, x0-CX, rect[1], x1-x0, rect[3]-rect[1], len(files))); PA.append(np.concatenate(A)); PD.append(np.concatenate(D))
if os.path.exists(os.path.join(SRC, 'sling01_base_0001.exr')):
    MID = 1243
    part('SLING_L', ['sling01'], SLING_RECT, SLING_RECT[0], MID); part('SLING_R', ['sling01'], SLING_RECT, MID, SLING_RECT[2])
    F = ['flip%02d' % k for k in range(1, FLIP_FRAMES)]
    part('FLIP_L', F, FLIP_RECT, FLIP_RECT[0], MID); part('FLIP_R', F, FLIP_RECT, MID, FLIP_RECT[2])
    part('PLUNGER', ['plunger%02d' % k for k in range(1, PLUNGER_FRAMES)], PLUNGER_RECT, PLUNGER_RECT[0], PLUNGER_RECT[2])
    part('RADAR', ['radar%02d' % k for k in range(1, RADAR_FRAMES)], RADAR_RECT, RADAR_RECT[0], RADAR_RECT[2])
    part('CARGO', ['cargo%02d' % k for k in range(1, CARGO_STEPS**3)], CARGO_RECT, CARGO_RECT[0], CARGO_RECT[2])
    PW, PH = sum(a.shape[1] for a in PA), max(a.shape[0] for a in PA); a = np.zeros((PH, PW, 3), np.float32); d = np.zeros((PH, PW, 3), np.float32); x = 0
    eq('PARTS_SIZEX', PW); eq('PARTS_SIZEY', PH); eq('PART_COUNT', len(parts))
    for i, (p, q, r) in enumerate(zip(PA, PD, parts)):
        a[:p.shape[0], x:x+p.shape[1]] = p; d[:p.shape[0], x:x+p.shape[1]] = q
        eq('PART_' + r[0], i); PR.append('{%d, %d, %d, %d, %d, 0, %d}' % (*r[1:5], x, r[5])); x += p.shape[1]
    save('Parts.png', a); save('PartsDepth.png', d)
    # Room of the player above the table: dim blue walls, a ceiling and four lamps. The lamp at the left is the brightest
    v, u = np.mgrid[0:512, 0:1024]; up = (.5 - (v + .5)/512)*math.pi; turn = ((u + .5)/1024 - .5)*2*math.pi
    dx, dy, dz = np.cos(up)*np.sin(turn), np.cos(up)*np.cos(turn), np.maximum(np.sin(up), 1e-3); x, y = dx/dz, dy/dz
    soft = lambda d, w: np.clip(d/w + .5, 0, 1)
    room = (np.clip(dz, 0, 1)**.6)[..., None]*np.array((.10, .15, .22)) + np.array((.035, .06, .10)) + (np.clip(-dy, 0, 1)*.08*(1 - dz))[..., None]
    for mx, my, wx, wy, c in ((-.83, .67, .16, .55, (2.6, 2.9, 3.2)), (.82, -.45, .16, .50, (1.6, 1.45, 1.2)), (-.83, -1.3, .12, .45, (.5, .56, .62)), (.82, 1.5, .12, .45, (.42, .44, .46))):
        m = soft(wx - abs(x - mx), .08)*soft(wy - abs(y - my), .10); room = room + m[..., None]*np.array(c)
    a = load('around_alpha')[..., :1]; save('Around.jpg', show(load('around_base')[..., :3] + room*(up > 0)[..., None]*(1 - np.clip(a, 0, 1))), quality=92)
L += ['', '.const']
for t, R in (('PinLamps', rows), ('PinParts', PR)):
    for i, s in enumerate(R): L.append('%-15s PINLAYER  %s' % ('' if i else t, s))

# Space around the table: nebula, stars and the planet of the harbour
rng = np.random.default_rng(7); SW, SH = 2560, 1080
def noise(cells, seed):
    g = np.random.default_rng(seed); t = np.zeros((SH, SW), np.float32); amp = .5
    for _ in range(7):
        n = g.random((cells*SH//SW + 3, cells + 3)); u = np.arange(SW)*cells/SW; v = np.arange(SH)*cells/SW; iu, iv = u.astype(int), v.astype(int); fu, fv = u-iu, v-iv
        fu, fv = fu*fu*(3-2*fu), (fv*fv*(3-2*fv))[:, None]
        t += amp*((n[iv][:, iu]*(1-fu)+n[iv][:, iu+1]*fu)*(1-fv)+(n[iv+1][:, iu]*(1-fu)+n[iv+1][:, iu+1]*fu)*fv); cells *= 2; amp *= .5
    return t
yy, xx = np.mgrid[0:SH, 0:SW].astype(np.float32); n1, n2, n3 = noise(5, 1), noise(4, 2), noise(9, 3)
sp = np.array([.0022, .0045, .016])*np.ones((SH, SW, 1)); f = lambda n, a, b: np.clip((n-a)/(b-a), 0, 1)[..., None]
sp += f(n1, .45, .85)**1.6*np.array([.006, .07, .13]) + f(n2, .48, .85)**1.8*np.array([.012, .035, .16]) + f(n1*n3, .3, .5)**2*np.array([.05, .13, .17])
for _ in range(2600):
    x, y = rng.random()*SW, rng.random()*SH; s = .55 + rng.random()**9*1.6; b = .15 + rng.random()**5*3.2; c = np.array([1, .82, .6] if rng.random() < .2 else [.78, .92, 1]); x0, y0 = int(x), int(y)
    ys, xs = slice(max(y0-6, 0), y0+7), slice(max(x0-6, 0), x0+7); g = np.exp(-((xx[ys, xs]-x)**2+(yy[ys, xs]-y)**2)/(2*s*s)); sp[ys, xs] += (g*b)[..., None]*c
px, py, pr = 250., 1010., 420.                          # Planet: center and radius
dx, dy = (xx-px)/pr, (yy-py)/pr; q = dx*dx+dy*dy; z = np.sqrt(np.maximum(1-q, 0)); cover = np.clip((1-np.sqrt(q))*pr+.5, 0, 1)[..., None]
band = (dy*math.cos(.3)-dx*math.sin(.3)); t = np.sin(band*17+3*n2+2.5*np.sin(band*6))*.5+.5; t = .75*t+.25*n3
col = np.array([.80, .50, .22])*(1-t[..., None])+np.array([.36, .17, .075])*t[..., None]; day = np.clip(dx*-.55+dy*-.72+z*.42, 0, 1)[..., None]
sp = sp*(1-cover)+cover*(col*(day**.8*1.15+.006)+np.array([.10, .22, .35])*((1-z)**3)[..., None]*np.clip(day*2+.05, 0, 1))
halo = np.exp(-np.maximum(np.sqrt(q)-1, 0)*14)[..., None]*(1-cover)*np.clip(-dx*.5-dy*.7+.25, 0, 1)[..., None]; sp += halo*np.array([.10, .20, .30])
save('Space.jpg', show(sp.astype(np.float32)), quality=93)
write_inc(os.path.join(HERE, '..', 'Pinball3D_Table.inc'), L)
