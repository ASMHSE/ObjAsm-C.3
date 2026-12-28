# ==================================================================================================
# Title:      Pinball3D_Pack.py
# Author:     G. Friedrich
# Purpose:    Makes the pictures of the game from the results of Pinball3D_Render.py, and writes
#             ..\Pinball3D_Table.inc.
# Notes:      - blender -b --factory-startup -P Pinball3D_Pack.py -- FOLDER0 FOLDER1 FOLDER2 [VIEW]
#               One folder for each view. With VIEW only the pictures of this view are made.
#             - Table.jpg     the table, all lamps off
#               Depth.png     red, green: distance to the camera, blue: coverage of the table
#               Lamps.jpg     what each lamp adds to the picture
#               Parts.jpg     moving parts. PartsDepth.png red, green: difference of their distances to
#                             those of the table, blue: 1 where the part differs from the table
#               Blocks.bin    Lamps and Parts consist of blocks of 16 x 16 pixels. Only those that
#                             contain something are stored, one after the other. One bit for each block
#                             of each picture tells if it is there: first all lamps, then all parts
#               The same names with 1 and 2 belong to the lower view and to the view from above.
#               Around.jpg  surroundings that the ball reflects. Space.jpg  background
# ==================================================================================================
import bpy, json, math, os, sys
import OpenImageIO as oiio
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.dont_write_bytecode = True
from Pinball3D_Layout import *
ARGS = sys.argv[sys.argv.index('--') + 1:]
FOLDERS, ONLY = ARGS[:len(VIEWS)], ARGS[len(VIEWS):]

def load(name):                                         # Rows from top to bottom
    im = bpy.data.images.load(os.path.join(SRC, name + '_0001.exr')); w, h = im.size
    a = np.empty(w*h*4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im)
    return a.reshape(h, w, 4)[::-1]
def save(name, a, quality=95):                          # a: 0..1, 3 channels
    h, w = a.shape[:2]; path = os.path.join(HERE, name); s = oiio.ImageSpec(w, h, 3, 'uint8')
    if name.endswith('.jpg'): s.attribute('Compression', 'jpeg:%d' % quality); s.attribute('jpeg:subsampling', '4:4:4'); s.attribute('jpeg:progressive', 1)
    else: s.attribute('png:compressionLevel', 9)
    f = oiio.ImageOutput.create(path); f.open(path, s); f.write_image(np.ascontiguousarray((np.clip(a, 0, 1)*255 + .5).astype(np.uint8))); f.close()
    print(name, w, h, os.path.getsize(path)//1024, 'KB')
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
    v = np.clip((d[..., 0] - 10)*2000, 0, 65535).astype(np.uint32)//4*4   # 1/500 of a unit is enough and makes the file smaller
    return np.stack([(v >> 8)/255, (v & 255)/255, np.ones_like(d[..., 0]) if alpha is None else np.clip(alpha, 0, 1)], -1)

BLOCK, BLOCKS_WIDE = 16, 64                             # Pixels, blocks per row of the stored picture
class Blocks:                                           # Collects the blocks of many pictures
    def __init__(self): self.tiles = []; self.bits = []; self.count = 0
    def add(self, pics, used):                          # pics: pictures of the same size, used: pixels that contain something
        h, w = used.shape; ph, pw = -h % BLOCK, -w % BLOCK; first = (sum(map(len, self.bits)), self.count)
        cut = lambda a: np.pad(a, ((0, ph), (0, pw), (0, 0)), 'edge').reshape((h+ph)//BLOCK, BLOCK, (w+pw)//BLOCK, BLOCK, -1).swapaxes(1, 2)
        there = cut(used[..., None]).any((2, 3, 4)); self.tiles.append([cut(a)[there] for a in pics]); self.bits.append(there.ravel()); self.count += int(there.sum())
        return first                                    # Number of its first bit, number of its first block
    def picture(self, i):                               # All blocks in one picture
        T = np.concatenate([t[i] for t in self.tiles]); rows = -(-len(T)//BLOCKS_WIDE); a = np.zeros((rows*BLOCKS_WIDE, BLOCK, BLOCK, 3), np.float32); a[:len(T)] = T
        return a.reshape(rows, BLOCKS_WIDE, BLOCK, BLOCK, 3).swapaxes(1, 2).reshape(rows*BLOCK, BLOCKS_WIDE*BLOCK, 3)

def make(VIEW):
    global SRC
    SRC = FOLDERS[VIEW]; NAME = str(VIEW) if VIEW else ''; RECT = PART_RECTS[VIEW]; CX = VIEWS[VIEW][4][0]  # First column of the table picture
    base = load('table_base')[..., :3]
    try: alpha = load('table_alpha')[..., 0]
    except Exception: alpha = (load('table_depth')[..., 0] < 100).astype(np.float32)
    bright = np.minimum(np.maximum(base - 1, 0), 4); shine = .10*blur(bright, 7) + .07*blur(bright, 24)
    base = base + shine
    SHOW = show(base); H, W = base.shape[:2]; FAR = pack_depth(load('far_depth'), alpha)
    save('Table%s.jpg' % NAME, SHOW, 92); save('Depth%s.png' % NAME, FAR)

    # Lamps: difference between the table with and without the lamp
    rows = []; LB = Blocks()
    for name in LAMPS:
        a = np.maximum(load('table_' + name)[..., :3], 0); a[a.max(-1) < .002] = 0
        d = show(base + glow(a)) - SHOW; m = d.max(-1) > 5/255; ys, xs = np.where(m.any(1))[0], np.where(m.any(0))[0]
        y0, y1, x0, x1 = ys[0], ys[-1]+1, xs[0], xs[-1]+1
        d = np.maximum(d[y0:y1, x0:x1] - 2/255, 0)
        e = np.minimum(1, np.minimum(np.minimum(np.arange(y1-y0), np.arange(y1-y0)[::-1])[:, None], np.minimum(np.arange(x1-x0), np.arange(x1-x0)[::-1])[None])/8)
        d = d*e[..., None]                              # No visible border
        rows.append('{%d, %d, %d, %d, %d, %d, 1}' % (x0, y0, x1-x0, y1-y0, *LB.add([d], d.max(-1) > 1.5/255)))
    lamps = LB.picture(0); save('Lamps%s.jpg' % NAME, lamps, 90)

    # Moving parts
    parts = []; PR = []; PB = Blocks()
    def part(name, files, rect, x0, x1):
        f = np.float32; full = VIEWS[VIEW][3][1]; top, end = (full - int(f(1 - y/full)*f(full)) for y in (rect[1], rect[3]))
        rect = (rect[0], top, rect[2], end)                 # Blender rounds the rows of a part this way
        first = None
        for f in files:
            c = load(f + '_base')[..., :3] + shine[rect[1]:rect[3], rect[0]-CX:rect[2]-CX]
            c = show(c); old = SHOW[rect[1]:rect[3], rect[0]-CX:rect[2]-CX]; far = pack_depth(load(('far' + f if f[:5] in ('radar', 'cargo') else f) + '_depth')); oldfar = FAR[rect[1]:rect[3], rect[0]-CX:rect[2]-CX]
            m = np.clip(blur((blur(np.abs(c - old).max(-1), 2) > 5/255).astype(np.float32), 3)*4, 0, 1)[..., None]
            new, tab = (np.round(v*255).astype(int) for v in (far, oldfar)); d = ((new[..., 0]-tab[..., 0])*256 + new[..., 1] - tab[..., 1])*(m[..., 0] > .5) & 65535
            d = np.stack([(d >> 8)/255, (d & 255)/255, m[..., 0] > .02], -1).astype(np.float32); cut = slice(x0-rect[0], x1-rect[0])
            n = PB.add([(old + (c - old)*m)[:, cut], d[:, cut]], d[:, cut, 2] > 0); first = first or n   # Equal to the table where nothing has moved
        parts.append(name); PR.append('{%d, %d, %d, %d, %d, %d, %d}' % (x0-CX, rect[1], x1-x0, rect[3]-rect[1], *first, len(files)))
    if os.path.exists(os.path.join(SRC, 'sling01_base_0001.exr')):
        MID = 1243 if VIEW == 0 else int(project(VIEW, WIDE/2, 3, 0)[0])  # Between the flippers
        part('SLING_L', ['sling01'], RECT['SLING'], RECT['SLING'][0], MID); part('SLING_R', ['sling01'], RECT['SLING'], MID, RECT['SLING'][2])
        F = ['flip%02d' % k for k in range(1, FLIP_FRAMES)]
        part('FLIP_L', F, RECT['FLIP'], RECT['FLIP'][0], MID); part('FLIP_R', F, RECT['FLIP'], MID, RECT['FLIP'][2])
        part('PLUNGER', ['plunger%02d' % k for k in range(1, PLUNGER_FRAMES)], RECT['PLUNGER'], RECT['PLUNGER'][0], RECT['PLUNGER'][2])
        part('RADAR', ['radar%02d' % k for k in range(1, RADAR_FRAMES)], RECT['RADAR'], RECT['RADAR'][0], RECT['RADAR'][2])
        part('CARGO', ['cargo%02d' % k for k in range(1, CARGO_STEPS**3)], RECT['CARGO'], RECT['CARGO'][0], RECT['CARGO'][2])
        moving = PB.picture(0); save('Parts%s.jpg' % NAME, moving, 90); save('PartsDepth%s.png' % NAME, PB.picture(1))
        for B in (LB, PB): B.bits = np.packbits(np.concatenate(B.bits), bitorder='little').tobytes()
        LB.bits += bytes(-len(LB.bits) % 4); open(os.path.join(HERE, 'Blocks%s.bin' % NAME), 'wb').write(LB.bits + PB.bits)
        PARTBITS = len(LB.bits)*8; PR = [', '.join([*t[:4], str(int(t[4]) + PARTBITS), *t[5:]]) for t in (p.split(', ') for p in PR)]
    at, to, focal, full, crop = VIEWS[VIEW]; fy, fz = to[1] - at[1], to[2] - at[2]; l = math.hypot(fy, fz); fy /= l; fz /= l
    camera = (*at, fy, fz, -fz, fy, focal, full[0]/2 - crop[0], full[1]/2 - crop[1])
    json.dump(dict(sizes=(W, H, lamps.shape[0], moving.shape[0]), camera=camera, lamps=rows, parts=PR, names=parts), open(os.path.join(SRC, 'layers.json'), 'w'))

def around():                                           # What the ball reflects
    global SRC
    SRC = FOLDERS[0]
    # Room of the player above the table: dim blue walls, a ceiling and four lamps. The lamp at the left is the brightest
    v, u = np.mgrid[0:512, 0:1024]; up = (.5 - (v + .5)/512)*math.pi; turn = ((u + .5)/1024 - .5)*2*math.pi
    dx, dy, dz = np.cos(up)*np.sin(turn), np.cos(up)*np.cos(turn), np.maximum(np.sin(up), 1e-3); x, y = dx/dz, dy/dz
    soft = lambda d, w: np.clip(d/w + .5, 0, 1)
    room = (np.clip(dz, 0, 1)**.6)[..., None]*np.array((.10, .15, .22)) + np.array((.035, .06, .10)) + (np.clip(-dy, 0, 1)*.08*(1 - dz))[..., None]
    for mx, my, wx, wy, c in ((-.83, .67, .16, .55, (2.6, 2.9, 3.2)), (.82, -.45, .16, .50, (1.6, 1.45, 1.2)), (-.83, -1.3, .12, .45, (.5, .56, .62)), (.82, 1.5, .12, .45, (.42, .44, .46))):
        m = soft(wx - abs(x - mx), .08)*soft(wy - abs(y - my), .10); room = room + m[..., None]*np.array(c)
    a = load('around_alpha')[..., :1]; save('Around.jpg', show(load('around_base')[..., :3] + room*(up > 0)[..., None]*(1 - np.clip(a, 0, 1))), quality=92)

def space():                                            # Space around the table: nebula, stars and the planet of the harbour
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

for v in range(len(VIEWS)):
    if not ONLY or v == int(ONLY[0]): make(v)
if not ONLY or ONLY[0] == '0': around(); space()

# Places of the pictures
files = [os.path.join(f, 'layers.json') for f in FOLDERS]
if all(map(os.path.exists, files)):
    D = [json.load(open(f)) for f in files]
    L = ['', 'PINLAYER struc                                          ;Part of the table picture that can change',
         '  dLeft         DWORD     ?                             ;Place in Table.jpg [pixel]', '  dTop          DWORD     ?', '  dWidth        DWORD     ?', '  dHigh         DWORD     ?',
         '  dBit          DWORD     ?                             ;First bit in Blocks.bin', '  dBlock        DWORD     ?                             ;First block in Lamps.jpg or Parts.jpg', '  dFrames       DWORD     ?                             ;Pictures, their blocks follow each other', 'PINLAYER ends', '']
    L += ['PINVIEW struc                                           ;Sizes of the pictures and camera of a view']
    for n, t, c in (('dSizeX', 'DWORD', 'Table.jpg and Depth.png'), ('dSizeY', 'DWORD', ''), ('dLampsY', 'DWORD', 'Rows of Lamps.jpg'),
                    ('dPartsY', 'DWORD', 'Rows of Parts.jpg and PartsDepth.png'), ('r4CamX', 'REAL4', 'Camera'), ('r4CamY', 'REAL4', ''), ('r4CamZ', 'REAL4', ''),
                    ('r4FwdY', 'REAL4', 'Its direction, x = 0'), ('r4FwdZ', 'REAL4', ''), ('r4UpY', 'REAL4', ''), ('r4UpZ', 'REAL4', ''), ('r4Focus', 'REAL4', '[pixel]'),
                    ('r4MidX', 'REAL4', 'Middle of the camera in Table.jpg'), ('r4MidY', 'REAL4', ''), ('pLamps', 'POINTER', '-> PINLAYER array, LAMP_xxx'), ('pParts', 'POINTER', '-> PINLAYER array, PART_xxx')):
        L.append(('  %-13s %-9s ?' % (n, t)).ljust(56 if c else 0) + ((';' + c) if c else ''))
    L += ['PINVIEW ends', '']
    eq = lambda n, v: L.append('%-20sequ   %s' % (n, v))
    eq('VIEW_COUNT', len(D)); eq('BLOCK_SIZE', BLOCK); eq('BLOCKS_WIDE', BLOCKS_WIDE); eq('LAMP_COUNT', len(LAMPS))
    for i, n in enumerate(LAMPS): eq('LAMP_' + n.upper(), i)
    eq('PART_COUNT', len(D[0]['names']))
    for i, n in enumerate(D[0]['names']): eq('PART_' + n, i)
    L += ['', '.const']
    for v, d in enumerate(D):
        for t, R in (('PinLamps%d' % v, d['lamps']), ('PinParts%d' % v, d['parts'])):
            for i, r in enumerate(R): L.append('%-15s PINLAYER  %s' % ('' if i else t, r))
    L.append('align @WordSize')
    for v, d in enumerate(D):
        L.append('%-15s PINVIEW   {%s, %s, offset PinLamps%d, offset PinParts%d}' % ('' if v else 'PinViews', ', '.join('%d' % x for x in d['sizes']), ', '.join('%.6f' % x for x in d['camera']), v, v))
    write_inc(os.path.join(HERE, '..', 'Pinball3D_Table.inc'), L)
