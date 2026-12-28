# ==================================================================================================
# Title:      Pinball3D_Render.py
# Author:     G. Friedrich
# Purpose:    Builds the table in Blender and calculates its light, shadows and reflections once.
# Notes:      - blender -b --factory-startup -P Pinball3D_Render.py -- MODE FOLDER [SAMPLES [VIEW]]
#               MODE: table   the whole table with all lamps separately, and the distances
#                     parts   pictures of the flippers, the plunger and the side kickers in motion
#                     more    the same for the spinner and the containers
#                     look    quick look at the whole table: look0.png
#                     blend   saves the table as Pinball3D.blend in FOLDER, with its pictures inside
#                     mirror  what the ball reflects: the table from above and a view all around
#               VIEW: 0 = the whole table, 1 = lower, 2 = from above. One folder for each view.
#             - The results are EXR files in FOLDER. Pinball3D_Pack.py makes the pictures of the game.
#             - Blender 4.5. One view takes half an hour to one hour on 8 threads.
# ==================================================================================================
import bpy, math, os, random, sys
from mathutils import Vector
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.dont_write_bytecode = True
from Pinball3D_Layout import *

args = sys.argv[sys.argv.index('--') + 1:]
MODE, OUT = args[0], args[1]
SAMPLES = int(args[2]) if len(args) > 2 else 256
VIEW = int(args[3]) if len(args) > 3 else 0
CAMERA_POS, CAMERA_TO, FOCAL, FULL, CROP = VIEWS[VIEW]
RECT = PART_RECTS[VIEW]

random.seed(3)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene; col = sc.collection
GROUP = 'base'                                          # Light group of new shapes

# --- Materials -------------------------------------------------------------------------------------
def bsdf(M): return next(x for x in M.node_tree.nodes if x.type == 'BSDF_PRINCIPLED')
def mat(n, c, m=0, r=.4, e=0, tr=0, coat=0):
    M = bpy.data.materials.new(n); M.use_nodes = True; b = bsdf(M)
    b.inputs['Base Color'].default_value = (*c, 1); b.inputs['Metallic'].default_value = m; b.inputs['Roughness'].default_value = r
    b.inputs['Transmission Weight'].default_value = tr; b.inputs['Coat Weight'].default_value = coat
    if e: b.inputs['Emission Color'].default_value = (*c, 1); b.inputs['Emission Strength'].default_value = e
    return M
def lampmat(n, c, e):                                   # Adds light, the picture below stays visible
    M = bpy.data.materials.new(n); M.use_nodes = True; nt = M.node_tree; nt.nodes.clear()
    o = nt.nodes.new('ShaderNodeOutputMaterial'); a = nt.nodes.new('ShaderNodeAddShader')
    t = nt.nodes.new('ShaderNodeBsdfTransparent'); g = nt.nodes.new('ShaderNodeEmission')
    g.inputs[0].default_value = (*c, 1); g.inputs[1].default_value = e
    nt.links.new(t.outputs[0], a.inputs[0]); nt.links.new(g.outputs[0], a.inputs[1]); nt.links.new(a.outputs[0], o.inputs[0])
    return M
def picmat(n, file, strength, **kw):                    # Picture that shines by itself
    M = mat(n, (0, 0, 0), **kw); nt = M.node_tree; b = bsdf(M)
    t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(HERE, file))
    nt.links.new(t.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = strength
    return M
chrome = mat('chrome', (.85,.88,.92), 1, .12); steel = mat('steel', (.5,.55,.62), 1, .3); dark = mat('dark', (.02,.03,.06), .3, .35, coat=.5)
white = mat('white', (.85,.87,.9), 0, .3, coat=.6); rubber = mat('rub', (.02,.02,.025), 0, .6)
coral = mat('coral', (.95,.24,.03), 0, .25, coat=.8); teal = mat('teal', (.02,.45,.6), 0, .25, coat=.8); orange = mat('or', (.95,.28,.04), 0, .3, coat=.6)
lime = mat('lime', (.45,.8,.08), 0, .3, coat=.6)
gice = mat('gice', (.1,.8,1), 0, .3, 2.2); gwhite = mat('gwhite', (.75,.92,1), 0, .3, 1.6); gwarm = mat('gwarm', (1,.72,.4), 0, .3, 6); glime = mat('gl', (.5,1,.1), 0, .3, 1.2)
plice = mat('plice', (.35,.9,1), 0, .08, .25, tr=.75); plclear = mat('plc', (.8,.88,.95), 0, .08, .06, tr=.8); plblue = mat('plb', (.05,.3,.75), 0, .1, .18, tr=.5)
wall = mat('wall', (.05,.09,.2), .6, .3, coat=.7); cab = mat('cab', (.012,.016,.04), .2, .3, coat=1)
GLOW = dict(ice=(.1,.8,1), orange=(1,.42,.06), lime=(.5,1,.1), white=(.8,.95,1), red=(1,.2,.04), warm=(1,.72,.4))

# --- Shapes ----------------------------------------------------------------------------------------
def add(o, m, smooth=False):
    if o.name not in col.objects: col.objects.link(o)
    o.data.materials.append(m); o.lightgroup = GROUP
    if smooth:
        for p in o.data.polygons: p.use_smooth = True
    return o
def bevel(o, w=.03, s=2):
    b = o.modifiers.new('b', 'BEVEL'); b.width = w; b.segments = s; b.limit_method = 'ANGLE'; return o
def prism(pts, z0, z1, m, bv=.03):
    a = sum(pts[i][0]*pts[(i+1) % len(pts)][1] - pts[(i+1) % len(pts)][0]*pts[i][1] for i in range(len(pts)))
    if a < 0: pts = pts[::-1]
    n = len(pts); me = bpy.data.meshes.new('p')
    me.from_pydata([(x, y, z0) for x, y in pts] + [(x, y, z1) for x, y in pts], [], [list(range(n))[::-1], list(range(n, 2*n))] + [(i, (i+1) % n, n + (i+1) % n, n + i) for i in range(n)])
    o = add(bpy.data.objects.new('p', me), m)
    return bevel(o, bv) if bv else o
def cyl(x, y, z0, z1, r, m, r2=None, n=48, bv=0):
    bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r, radius2=r if r2 is None else r2, depth=z1-z0, location=(x, y, (z0+z1)/2)); o = bpy.context.object; add(o, m)
    for p in o.data.polygons: p.use_smooth = len(p.vertices) == 4
    return bevel(o, bv, 3) if bv else o
def sph(x, y, z, r, m, s=(1, 1, 1), seg=48):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=seg//2, radius=r, location=(x, y, z)); o = bpy.context.object; o.scale = s; return add(o, m, True)
def tor(x, y, z, R, r, m, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=r, major_segments=72, minor_segments=14, location=(x, y, z), rotation=rot); return add(bpy.context.object, m, True)
def box(x, y, z, a, b, c, m, rz=0, bv=.03):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, z), rotation=(0, 0, rz)); o = bpy.context.object; o.scale = (a, b, c); bpy.ops.object.transform_apply(location=False, rotation=False, scale=True); add(o, m); return bevel(o, bv) if bv else o
def tube(pts, r, m, cyc=False):
    c = bpy.data.curves.new('c', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 4; s = c.splines.new('POLY'); s.points.add(len(pts)-1); s.use_cyclic_u = cyc; s.use_smooth = True
    for q, p in zip(s.points, pts): q.co = (p[0], p[1], p[2], 1)
    o = bpy.data.objects.new('c', c); col.objects.link(o); c.materials.append(m); o.lightgroup = GROUP; return o
def wallpath(P, w, z0, z1, m):
    a = offset(P, w/2); b = offset(P, -w/2); return prism(a + b[::-1], z0, z1, m, min(.02, w*.3))
def strip(A, B, m, th=.03):
    n = len(A); me = bpy.data.meshes.new('s'); me.from_pydata([tuple(v) for v in A + B], [], [(i, i+1, n+i+1, n+i) for i in range(n-1)]); o = add(bpy.data.objects.new('s', me), m, True)
    s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = th; return o
def sheet(x0, x1, P0, P1, m):                           # Flat picture, P = (y, z) of the lower and the upper edge
    me = bpy.data.meshes.new('f'); me.from_pydata([(x0, *P0), (x1, *P0), (x1, *P1), (x0, *P1)], [], [(0, 1, 2, 3)]); uv = me.uv_layers.new()
    for l, u in zip(uv.data, [(0, 0), (1, 0), (1, 1), (0, 1)]): l.uv = u
    return add(bpy.data.objects.new('f', me), m)
def screw(x, y, z): cyl(x, y, z, z+.05, .07, chrome, bv=.02, n=20)
def capsule(x0, y0, x1, y1, r0, r1, g=0):
    a = math.atan2(y1-y0, x1-x0); L = math.hypot(x1-x0, y1-y0); k = math.acos((r0-r1)/L)
    return [(x0+(r0+g)*math.cos(a+k+(2*math.pi-2*k)*i/16), y0+(r0+g)*math.sin(a+k+(2*math.pi-2*k)*i/16)) for i in range(17)] + \
           [(x1+(r1+g)*math.cos(a-k+2*k*i/12), y1+(r1+g)*math.sin(a-k+2*k*i/12)) for i in range(13)]

CLEAR = []                                              # Clear walls: the ball behind them stays visible
def table(z=0):                                         # Playfield with the hole of the dock
    n = 32; (hx, hy), h = DOCK, DOCK_R
    ring = [(hx + h*math.sin(math.pi*i/n), hy + h*math.cos(math.pi*i/n)) for i in range(n+1)]
    right = [(hx, 0), (10, 0), (10, 20), (hx, 20)] + ring; left = [(hx, 20), (0, 20), (0, 0), (hx, 0)] + [(2*hx - x, y) for x, y in ring[::-1]]
    P = right + left; me = bpy.data.meshes.new('t'); me.from_pydata([(x, y, z) for x, y in P], [], [list(range(len(right))), list(range(len(right), len(P)))]); uv = me.uv_layers.new()
    for l in me.loops: uv.data[l.index].uv = (P[l.vertex_index][0]/10, P[l.vertex_index][1]/20)
    return bpy.data.objects.new('t', me)

# --- Table and cabinet -----------------------------------------------------------------------------
M = mat('field', (1, 1, 1), 0, .16, coat=1); nt = M.node_tree; t = nt.nodes.new('ShaderNodeTexImage')
t.image = bpy.data.images.load(os.path.join(HERE, 'Playfield.png')); nt.links.new(t.outputs[0], bsdf(M).inputs['Base Color'])
add(table(), M)
box(-.25, 9.9, .1, .5, 21.6, 2.4, cab, bv=.08); box(10.05, 9.9, .1, .5, 21.6, 2.4, cab, bv=.08); box(4.9, -.55, -.05, 10.8, .9, 2.1, cab, bv=.1)
for x in (-.25, 10.05): box(x, 9.9, 1.33, .42, 21.6, .07, chrome, bv=.02)
box(4.9, -.55, 1.03, 10.7, .75, .08, chrome, bv=.03)
arc = [(ARC[0]+ARC[2]*math.cos(math.radians(a)), ARC[1]+ARC[2]*math.sin(math.radians(a))) for a in range(0, 181, 3)]
prism([(10, 15), (10, 20.4), (0, 20.4), (0, 15)] + arc[::-1], 0, 1.0, wall, .02)
tube([(x, y, 1.02) for x, y in arc], .05, gice)
wallpath(LANE_WALL, .12, 0, .8, chrome)
box(.1, 7.5, .4, .2, 15, .8, wall); box(9.9, 7.5, .4, .2, 15, .8, wall)
prism([(.2, 3.1), (.2, .1), (8.88, .1), (8.88, 3.1), (6.1, 1.55), (3.0, 1.55)], .42, .55, wall, .04)
tube([(.2, 3.15, .56), (3.0, 1.6, .56), (6.1, 1.6, .56), (8.88, 3.15, .56)], .035, gwhite)
sheet(1.8, 7.3, (.3, .57), (1.125, .57), picmat('kk', 'Card.png', 1.1))
box(4.9, 20.75, 2.0, 10.8, .5, 4.2, cab, bv=.08)
sheet(0, 9.8, (20.48, 1.1), (20.48, 3.95), picmat('bgm', 'Backglass.png', 1.3, r=.2))

# --- Guides, side kickers, bumpers -----------------------------------------------------------------
def sling(k, kicked):
    T = SLING if k == 0 else mirror(SLING)
    made = []
    cx, cy = sum(p[0] for p in T)/3, sum(p[1] for p in T)/3
    R = []
    def nrm(p, q):
        dx, dy = q[0]-p[0], q[1]-p[1]; l = math.hypot(dx, dy); n = (dy/l, -dx/l)
        return n if n[0]*(p[0]-cx) + n[1]*(p[1]-cy) > 0 else (-n[0], -n[1])
    for i in range(3):
        (x, y), pa, pb = T[i], T[i-1], T[(i+1) % 3]
        n1, n2 = nrm(pa, (x, y)), nrm((x, y), pb); a1, a2 = math.atan2(n1[1], n1[0]), math.atan2(n2[1], n2[0]); d = (a2-a1+math.pi) % (2*math.pi) - math.pi
        for j in range(7): R.append((x+.17*math.cos(a1+d*j/6), y+.17*math.sin(a1+d*j/6), .32))
    K = list(R)
    if kicked:                                          # The rubber bends outwards
        n = nrm(T[2], T[0]); a, b = R[-1], R[0]
        for f, w in ((.38, .17), (.5, .2), (.62, .17)): K.append((a[0]+(b[0]-a[0])*f+n[0]*w, a[1]+(b[1]-a[1])*f+n[1]*w, .32))
    made.append(tube(K, .055, white, True))
    return made, R, (cx, cy), T
slings = []
for k in (0, 1):
    wallpath(GUIDE if k == 0 else mirror(GUIDE), .09, 0, .5, chrome)
    made, R, (cx, cy), T = sling(k, False); slings.append(made)
    for x, y in T: cyl(x, y, 0, .62, .13, white)
    f = 1.22; prism([(cx+(p[0]-cx)*f, cy+(p[1]-cy)*f) for p in R], .64, .7, plblue, .015)
    for x, y in T: screw(x, y, .7)
    GROUP = 'sling%d' % k; sph(cx, cy, .3, .13, mat('sling%d' % k, GLOW['warm'], 0, .3, 40)); GROUP = 'base'
for i, (x, y) in enumerate(BUMPERS):
    c = coral if i == 1 else teal; g = mat('bump%d' % i, GLOW['orange' if i == 1 else 'ice'] if i != 1 else (1, .55, .2), 0, .3, 5)
    cyl(x, y, 0, .12, .72, white, bv=.03); cyl(x, y, .1, .5, .42, white); tor(x, y, .2, .62, .05, chrome)
    cyl(x, y, .6, .78, .68, c, .5, bv=.02); tor(x, y, .6, .68, .04, chrome)
    for j in range(6):
        a = math.pi/3*j; box(x+.36*math.cos(a), y+.36*math.sin(a), .8, .3, .07, .05, white, a)
    GROUP = 'bump%d' % i; cyl(x, y, .5, .6, .55, g, .66); sph(x, y, .78, .19, g, (1, 1, .7)); GROUP = 'base'
for x in LANES:
    prism(capsule(x, LANE_Y[0], x, LANE_Y[1], .08, .08001), 0, .55, plice, .02); screw(x, LANE_Y[0], .55); screw(x, LANE_Y[1], .55)
for P in (ORBIT_L, ORBIT_R, COVER_L, COVER_R, COVER_C): wallpath(P, .08, 0, .5, chrome)
for P in (WEDGE_L, WEDGE_R): prism(P, 0, .34, coral, .02)
for x, y in POSTS: cyl(x, y, 0, .5, .09, white); tor(x, y, .3, .12, .05, rubber); screw(x, y, .5)
for x, y in ((3.3, 18.6), (8.0, 17.2), (5.6, 16.55), (2.2, 17.4), (7.35, 16.6), (1.5, 12), (7.6, 12.2)): sph(x, y, .2, .09, gwarm)
tube([(GATE[0][0]+.04, GATE[0][1], .62), (GATE[1][0]-.03, GATE[1][1], .62)], .025, chrome)  # One way gate
for f in (.25, .5, .75): x = GATE[0][0]+f*(GATE[1][0]-GATE[0][0]); y = GATE[0][1]+f*(GATE[1][1]-GATE[0][1]); tube([(x, y, .62), (x-.02, y+.02, .12)], .018, chrome)
tube([(FLAP[0][0], FLAP[0][1], .62), (FLAP[1][0], FLAP[1][1]-.05, .62)], .025, chrome)  # The other gate, at the end of the lanes
for f in (.3, .6, .9): y = FLAP[0][1]+f*(FLAP[1][1]-FLAP[0][1]); tube([(FLAP[0][0], y, .62), (FLAP[0][0]+.03, y, .12)], .018, chrome)

# --- Comet, ramps, containers, rocket --------------------------------------------------------------
def comet(x, y, z, r):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=6, radius=r, location=(x, y, z)); o = bpy.context.object
    M = mat('ice', (.6, .85, .95), 0, .35, coat=.4); nt = M.node_tree; b = bsdf(M)
    n = nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 2.6; n.inputs['Detail'].default_value = 8; c = nt.nodes.new('ShaderNodeValToRGB')
    c.color_ramp.elements[0].position = .38; c.color_ramp.elements[0].color = (.02, .05, .09, 1); c.color_ramp.elements[1].position = .62; c.color_ramp.elements[1].color = (.75, .95, 1, 1)
    tc = nt.nodes.new('ShaderNodeTexCoord'); nt.links.new(tc.outputs['Object'], n.inputs['Vector']); nt.links.new(n.outputs[0], c.inputs[0]); nt.links.new(c.outputs[0], b.inputs['Base Color'])
    v = nt.nodes.new('ShaderNodeTexVoronoi'); v.feature = 'DISTANCE_TO_EDGE'; v.inputs['Scale'].default_value = 2.4; nt.links.new(tc.outputs['Object'], v.inputs['Vector']); w = nt.nodes.new('ShaderNodeValToRGB')
    w.color_ramp.elements[0].color = (.1, .85, 1, 1); w.color_ramp.elements[1].position = .025; w.color_ramp.elements[1].color = (0, 0, 0, 1); nt.links.new(v.outputs[0], w.inputs[0]); nt.links.new(w.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = 1.6
    add(o, M, True)
    for k, (ty, sz, st) in enumerate((('CLOUDS', .9, .38), ('VORONOI', .45, .16), ('CLOUDS', .16, .07))):
        t = bpy.data.textures.new('t%d' % k, ty); t.noise_scale = sz; d = o.modifiers.new('d%d' % k, 'DISPLACE'); d.texture = t; d.strength = st; d.mid_level = .5
cx, cy = COMET
comet(cx, cy, 1.25, .82)
cyl(cx, cy, 0, .1, .5, steel, bv=.03); tor(cx, cy, .1, .5, .05, gice); cyl(cx, cy, .1, .5, .2, chrome)
tor(cx, cy, 1.25, 1.25, .035, chrome, (.35, .25, 0)); tube([(cx+.6, cy+1, 0), (cx+.8, cy+.95, .9), (cx+.95, cy+.75, 1.2)], .06, chrome)
def ramp(P, pl, g):
    S = curve(P); A = S[:RAMP_FLAT]; w = RAMP_W; strip(offset(A, w/2), offset(A, -w/2), pl)
    for s in (1, -1):
        E = offset(A, s*w/2); CLEAR.append(strip(E, [(p[0], p[1], p[2]+.42) for p in E], pl)); tube([(p[0], p[1], p[2]+.43) for p in E], .035, g)
        CLEAR.append(strip([(p[0], p[1], 0) for p in E[:39]], E[:39], pl, .02))  # The side below the ramp, the ball can not get there
    B = S[RAMP_FLAT-2:]
    for d, z in ((.2, .05), (-.2, .05), (.33, .35), (-.33, .35)): tube(offset(B, d, z), .04, chrome)
    for i in range(4, len(B)-2, 9):
        a, b = Vector(B[i-1]), Vector(B[i+1]); t = (b-a).normalized(); n = Vector((-t.y, t.x, 0)).normalized(); c = Vector(B[i]) + Vector((0, 0, .3))
        tube([c + n*.36*math.cos(a) + Vector((0, 0, .36*math.sin(a))) for a in [math.pi*(1+j/12) for j in range(13)]], .03, chrome)
    for i in (int(len(B)*.35), int(len(B)*.8)): tube([(B[i][0], B[i][1], 0), (B[i][0], B[i][1], B[i][2]-.06)], .05, chrome)
    a, b = offset(A, w/2)[0], offset(A, -w/2)[0]        # Thin steel sheet from the table to the ramp
    strip([(a[0], a[1]-.24, .004), (b[0], b[1]-.24, .004)], [(a[0], a[1]+.05, .05), (b[0], b[1]+.05, .05)], steel, .008)
    for p in (a, b): cyl(p[0], p[1]-.02, 0, .52, .05, steel, bv=.01); screw(p[0], p[1]-.02, .52)
ramp(RAMP_L, plclear, gwhite); ramp(RAMP_R, plice, gice)
def containers(state):                                  # State of each one: 0 = up .. CARGO_STEPS-1 = down
    L = []
    for i, ((x, y), m) in enumerate(zip(CARGO, (orange, lime, teal))):
        z = .36 - .712*(state//CARGO_STEPS**i % CARGO_STEPS)/(CARGO_STEPS-1)
        L.append(box(x, y, z, .355, .3, .72, m, -.12, .02))
        for k in (-.11, 0, .11): L.append(box(x+k, y-.158, z, .03, .03, .6, m, -.12, .01))
    return L
def spinner(k):                                         # Turns around its axle
    a = math.pi*k/RADAR_FRAMES; x, y, z = RADAR
    o = box(0, 0, 0, .72, .04, .56, coral, 0, .015); L = [o]
    for s in (1, -1):                                   # Radar screen on both sides
        for r, h in ((.2, .05), (.12, .054)):
            q = tor(0, s*.024, 0, r, .012, gice, (math.pi/2, 0, 0)); L.append(q)
        L.append(sph(0, s*.02, 0, .035, gice, (1, .6, 1), 16))
    p = bpy.data.objects.new('turn', None); col.objects.link(p); L.append(p)
    for o in L[:-1]: o.parent = p
    p.rotation_euler = (a, 0, 0); p.location = (x, y, z)
    return L
box(CARGO[1][0], CARGO[1][1]+.22, .4, 1.2, .08, .8, dark, -.12)
hx, hy = DOCK
ring = [(hx + DOCK_R*math.cos(t*math.pi/24), hy + DOCK_R*math.sin(t*math.pi/24)) for t in range(49)]
strip([(x, y, -1) for x, y in ring], [(x, y, 0) for x, y in ring], steel, .01); cyl(hx, hy, -1.02, -1, DOCK_R + .05, dark)
GROUP = 'dock'; tor(hx, hy, .012, DOCK_R + .03, .035, mat('dock', GLOW['lime'], 0, .3, 2.4)); GROUP = 'base'
tube([(RADAR[0]-.51, RADAR[1], RADAR[2]), (RADAR[0]+.51, RADAR[1], RADAR[2])], .025, chrome)
for s in (-1, 1): box(RADAR[0]+s*.49, RADAR[1], .36, .035, .12, .72, steel, 0, .01)
rx, ry = ROCKET
cyl(rx, ry, 0, .18, .62, steel, bv=.04); cyl(rx, ry, .4, 1.7, .36, white); cyl(rx, ry, 1.7, 2.05, .36, coral, .26); cyl(rx, ry, 2.05, 2.4, .26, coral, .03); cyl(rx, ry, .2, .42, .22, dark, .34); cyl(rx, ry, 1.0, 1.12, .37, coral); sph(rx, ry-.33, 1.42, .11, gice)
for i in range(4):
    a = math.pi/4 + i*math.pi/2; o = prism([(.3, .1), (.72, -.15), (.72, .25), (.3, .95)], -.03, .03, coral, .01); o.rotation_euler = (math.pi/2, 0, a); o.location = (rx, ry, .15)

# --- Lamps under the table -------------------------------------------------------------------------
for name, (shape, x, y, a, c) in LAMPS.items():
    if shape not in ('disc', 'arrow'): continue
    GROUP = name
    if shape == 'disc': P = [(x+a*math.cos(t*math.pi/20), y+a*math.sin(t*math.pi/20)) for t in range(40)]
    else:
        r = -math.radians(a)
        P = [(x+(u*math.cos(r)-v*math.sin(r))/100, y+(u*math.sin(r)+v*math.cos(r))/100) for u, v in ((0,46),(34,-4),(14,-4),(14,-40),(-14,-40),(-14,-4),(-34,-4))]
    me = bpy.data.meshes.new(name); me.from_pydata([(u, v, .004) for u, v in P], [], [list(range(len(P)))])
    add(bpy.data.objects.new(name, me), lampmat(name, GLOW[c], 1.5))
GROUP = 'base'

# --- Moving parts ----------------------------------------------------------------------------------
def flipper(px, py, deg):
    a = math.radians(deg); x, y = px+FLIP_LEN*math.cos(a), py+FLIP_LEN*math.sin(a)
    return [prism(capsule(px, py, x, y, FLIP_R0, FLIP_R1), .12, .52, white, .04), prism(capsule(px, py, x, y, FLIP_R0, FLIP_R1, FLIP_RUBBER), .2, .42, coral, .02),
            cyl(px, py, .5, .58, .15, chrome, bv=.02)]
def flippers(k):
    a = FLIP_REST + (FLIP_UP-FLIP_REST)*k/(FLIP_FRAMES-1)
    return flipper(*FLIP_L, a) + flipper(*FLIP_R, 180-a)
def plunger(k):
    y = PLUNGER_TIP - PLUNGER_WAY*k/(PLUNGER_FRAMES-1); L = []
    for i in range(16): L.append(tor(PLUNGER_X, .85+i*(y-.45-.85)/15, .33, .17, .03, chrome, (math.pi/2, 0, 0)))
    o = cyl(PLUNGER_X, y, 0, .3, .2, coral, bv=.03); o.rotation_euler = (math.pi/2, 0, 0); o.location = (PLUNGER_X, y-.15, .33); L.append(o)
    o = cyl(PLUNGER_X, 1, 0, 3.6, .07, steel); o.rotation_euler = (math.pi/2, 0, 0); o.location = (PLUNGER_X, y-2.0, .33); L.append(o)
    return L
NOW = [None, None]                                      # Containers and spinner in the picture
def more(state, k):
    for L in NOW:
        if L: remove(L)
    NOW[0], NOW[1] = containers(state), spinner(k)
def remove(L):
    for o in L: bpy.data.objects.remove(o, do_unlink=True)

# --- Light -----------------------------------------------------------------------------------------
def area(l, to, s, p, c):
    L = bpy.data.lights.new('l', 'AREA'); L.size = s[0]; L.shape = 'RECTANGLE'; L.size_y = s[1]; L.energy = p; L.color = c; o = bpy.data.objects.new('l', L)
    o.location = l; o.rotation_euler = (Vector(to)-Vector(l)).to_track_quat('-Z', 'Y').to_euler(); o.visible_camera = False; o.visible_glossy = False; col.objects.link(o); o.lightgroup = 'base'
area((-5, 16, 12), (5, 10, 0), (3, 10), 1500, (.75, .9, 1)); area((14, 4, 11), (5, 9, 0), (2, 9), 800, (1, .88, .75)); area((5, 24, 14), (5, 12, 0), (9, 1.5), 900, (1, 1, 1))
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.lightgroup = 'base'; nt = w.node_tree; bg = next(x for x in nt.nodes if x.type == 'BACKGROUND'); bg.inputs[1].default_value = .55
tc = nt.nodes.new('ShaderNodeTexCoord'); cr = nt.nodes.new('ShaderNodeValToRGB'); cr.color_ramp.elements[0].color = (.02, .03, .08, 1); cr.color_ramp.elements[1].color = (.55, .68, .85, 1)
for p, c in ((.45, (.03, .05, .12, 1)), (.5, (.5, .6, .8, 1)), (.56, (.12, .12, .3, 1)), (.66, (1.6, 2.2, 2.6, 1)), (.74, (.14, .2, .35, 1))):
    e = cr.color_ramp.elements.new(p); e.color = c
sp = nt.nodes.new('ShaderNodeSeparateXYZ'); ma = nt.nodes.new('ShaderNodeMath'); ma.operation = 'MULTIPLY_ADD'; ma.inputs[1].default_value = .5; ma.inputs[2].default_value = .5
nt.links.new(tc.outputs['Generated'], sp.inputs[0]); nt.links.new(sp.outputs[2], ma.inputs[0]); nt.links.new(ma.outputs[0], cr.inputs[0]); nt.links.new(cr.outputs[0], bg.inputs[0])

# --- Camera and output -----------------------------------------------------------------------------
c = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', c); col.objects.link(cam); sc.camera = cam; c.sensor_width = 36; c.lens = 36*FOCAL/FULL[0]
cam.location = CAMERA_POS; cam.rotation_euler = (Vector(CAMERA_TO)-Vector(CAMERA_POS)).to_track_quat('-Z', 'Y').to_euler()
r = sc.render; r.engine = 'CYCLES'; cy = sc.cycles; cy.device = 'CPU'; cy.samples = SAMPLES; cy.max_bounces = 8; cy.sample_clamp_indirect = 4; cy.use_adaptive_sampling = True; cy.adaptive_threshold = .02
cy.use_denoising = False; r.use_persistent_data = True; r.resolution_x, r.resolution_y = FULL; r.resolution_percentage = 100; r.threads_mode = 'FIXED'; r.threads = 7
vl = sc.view_layers[0]; vl.use_pass_z = True; vl.cycles.denoising_store_passes = True
groups = ['base'] + (list(LAMPS) if MODE == 'table' else [])
for g in groups: vl.lightgroups.add(name=g)
sc.use_nodes = True; nt = sc.node_tree; nt.nodes.clear(); rl = nt.nodes.new('CompositorNodeRLayers')
fo = nt.nodes.new('CompositorNodeOutputFile'); fo.base_path = OUT; fo.format.file_format = 'OPEN_EXR'; fo.format.color_depth = '32'; fo.format.exr_codec = 'ZIP'; fo.file_slots.clear()
comp = nt.nodes.new('CompositorNodeComposite')
slots = {}
for g in groups:
    d = nt.nodes.new('CompositorNodeDenoise'); nt.links.new(rl.outputs['Combined_' + g], d.inputs['Image']); nt.links.new(rl.outputs['Denoising Normal'], d.inputs['Normal']); nt.links.new(rl.outputs['Denoising Albedo'], d.inputs['Albedo'])
    fo.file_slots.new(g); slots[g] = fo.file_slots[len(fo.file_slots)-1]; nt.links.new(d.outputs[0], fo.inputs[g])
    if g == 'base': nt.links.new(d.outputs[0], comp.inputs[0])
r.film_transparent = True
fo.file_slots.new('alpha'); slots['alpha'] = fo.file_slots[len(fo.file_slots)-1]; nt.links.new(rl.outputs['Alpha'], fo.inputs['alpha'])
fo.file_slots.new('depth'); slots['depth'] = fo.file_slots[len(fo.file_slots)-1]; nt.links.new(rl.outputs['Depth'], fo.inputs['depth'])

def render(name, rect=None):
    for g, s in slots.items(): s.path = '%s_%s_' % (name, g)
    if rect:                                            # Columns and rows, row 0 is on top
        r.use_border = True; r.use_crop_to_border = True
        r.border_min_x = rect[0]/FULL[0]; r.border_max_x = rect[2]/FULL[0]; r.border_min_y = 1-rect[3]/FULL[1]; r.border_max_y = 1-rect[1]/FULL[1]
    bpy.ops.render.render(); print('DONE', name, flush=True)

def far(name, rect):                                    # Only the distances, without the clear walls
    for o in CLEAR: o.hide_render = True
    L = [(l.from_socket, l.to_socket) for s in fo.inputs if s.name != 'depth' for l in s.links]
    for a, b in L: nt.links.remove(b.links[0])          # Saves the time for the other pictures
    cy.samples = 1; render(name, rect); cy.samples = SAMPLES
    for a, b in L: nt.links.new(a, b)
    for o in CLEAR: o.hide_render = False

if MODE != 'more': more(0, 0)
if MODE == 'table':
    flippers(0); plunger(0); far('far', CROP); render('table', CROP)
elif MODE == 'look':                                    # Quick look: one PNG with all lamps
    flippers(0); plunger(0); sc.use_nodes = False; r.resolution_percentage = 60; cy.use_denoising = True; r.filepath = os.path.join(OUT, 'look%d.png' % VIEW); bpy.ops.render.render(write_still=True)
elif MODE == 'blend':                                   # To open the table in Blender, F12 calculates one picture
    flippers(0); plunger(0); sc.use_nodes = False; cy.samples = min(SAMPLES, 128); cy.use_denoising = True; r.threads_mode = 'AUTO'; r.filepath = '//Pinball3D'
    for a, b in dict(rub='rubber', gl='lime glow', gice='ice glow', gwhite='white glow', gwarm='warm glow', plice='ice plastic', plc='clear plastic', plb='blue plastic', cab='cabinet').items():
        if a in bpy.data.materials: bpy.data.materials[a].name = b
    if 'or' in bpy.data.materials: bpy.data.materials['or'].name = 'orange'
    for n, (at, to, focal, full, _) in zip(('camera of the lower view', 'camera above the table'), VIEWS[1:]):
        k = c.copy(); k.lens = 36*focal/full[0]; o = bpy.data.objects.new(n, k); col.objects.link(o)
        o.location = at; o.rotation_euler = (Vector(to)-Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    sets = {}                                           # Lamps, lights and all other shapes in collections
    for n in ('Table', 'Lamps', 'Camera and lights'): sets[n] = bpy.data.collections.new(n); col.children.link(sets[n])
    for o in list(col.objects):
        n = 'Table' if o.type in ('MESH', 'CURVE', 'FONT', 'EMPTY') else 'Camera and lights'
        if n == 'Table' and o.lightgroup not in ('', 'base'): n = 'Lamps'; o.name = 'lamp ' + o.lightgroup
        elif n == 'Table' and o.type != 'EMPTY': o.name = o.data.materials[0].name if o.data.materials else 'shape'
        elif o == cam: o.name = 'camera'
        elif o.type == 'LIGHT': o.name = 'light'
        sets[n].objects.link(o); col.objects.unlink(o)
    for g in LAMPS: vl.lightgroups.add(name=g)
    bpy.ops.file.pack_all(); bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(os.path.join(OUT, 'Pinball3D.blend')), compress=True, relative_remap=True); print('DONE blend', len(bpy.data.objects), flush=True)
elif MODE == 'more':
    flippers(0); plunger(0)
    for k in range(1, RADAR_FRAMES): more(0, k); render('radar%02d' % k, RECT['RADAR']); far('farradar%02d' % k, RECT['RADAR'])
    for k in range(1, CARGO_STEPS**3): more(k, 0); render('cargo%02d' % k, RECT['CARGO']); far('farcargo%02d' % k, RECT['CARGO'])
elif MODE == 'parts':
    P = plunger(0)
    for k in range(1, FLIP_FRAMES):
        F = flippers(k); render('flip%02d' % k, RECT['FLIP']); remove(F)
    F = flippers(0); remove(P)
    for k in range(1, PLUNGER_FRAMES):
        P = plunger(k); render('plunger%02d' % k, RECT['PLUNGER']); remove(P)
    plunger(0)
    for k in (0, 1):
        remove(slings[k]); slings[k] = sling(k, True)[0]
    render('sling01', RECT['SLING'])
elif MODE == 'mirror':
    flippers(0); plunger(0); vl.use_pass_z = True
    cam.visible_camera = True
    r.resolution_x, r.resolution_y = 512, 1024; c.type = 'ORTHO'; c.ortho_scale = 20; cam.location = (5, 10, 30); cam.rotation_euler = (0, 0, 0); render('above')
    r.resolution_x, r.resolution_y = 1024, 512; c.type = 'PANO'; c.panorama_type = 'EQUIRECTANGULAR'; cam.location = (4.55, 6.5, .5); cam.rotation_euler = (math.pi/2, 0, 0); render('around')
