# ==================================================================================================
# Title:      Pinball3D_Layout.py
# Author:     G. Friedrich
# Purpose:    Places of all parts of the table. Pinball3D_Render.py builds the shapes from them, and
#             the collision table of the game (Pinball3D_Table.inc) comes from the same numbers.
# Notes:      - 1 unit = 50 mm. The table is 10 units wide and 20 units long, a ball has a radius of
#               0.27. x = right, y = away from the player, z = up.
#             - python Pinball3D_Layout.py writes ..\Pinball3D_Table.inc. The second part of that
#               file (places in the pictures) is written by Pinball3D_Render.py, see layers.json.
# ==================================================================================================
import json, math, os, sys

BALL = 0.27
WIDE = 9.1                                              # The right side is the mirror image: x -> WIDE - x
FLIP_LEN, FLIP_R0, FLIP_R1, FLIP_RUBBER = 1.35, 0.24, 0.13, 0.05
FLIP_L, FLIP_R = (2.85, 3.0), (6.25, 3.0)
FLIP_REST, FLIP_UP = -27.0, 25.0                        # Degrees of the left flipper
FLIP_FRAMES = 14                                        # Pictures from rest to up
PLUNGER_X, PLUNGER_TIP, PLUNGER_WAY = 9.4, 3.2, 0.9
PLUNGER_FRAMES = 10

ARC = (5.0, 15.0, 4.8)                                  # Upper end of the table: center and radius
BUMPERS = [(4.3, 15.5), (6.3, 15.7), (5.35, 13.9)]
BUMPER_R = 0.62
LANES = [4.1, 5.1, 6.1, 7.1]                            # Posts between the lanes I, C, E
LANE_Y = (17.45, 18.25)
COMET, COMET_R = (4.05, 11.6), .52
ROCKET = (2.9, 14.75)
DOCK = (2.95, 13.2)                                     # Hole that holds the ball
DOCK_R = 0.36
RADAR = (0.73, 11.0, 0.62)                              # Spinner in the left lane: middle of its axle
RADAR_FRAMES = 12                                       # Pictures of half a turn
ORBIT_Y = 11.0                                          # Switch in the right lane
CARGO = [(5.55, 10.98), (5.93, 10.935), (6.31, 10.89)]  # Containers, they drop when they are hit
CARGO_STEPS = 3                                         # Pictures of each: up, half way, down
CARGO_BACK = [(5.354, 11.225), (6.506, 11.085)]         # Frame behind them

GUIDE = [(0.82, 7.0), (0.88, 6.4), (0.88, 4.63), (1.02, 4.412), (2.6, 3.44)]  # Between the side lanes, the outer one is narrow. It ends at the upper edge of the flipper
SLING = [(1.85, 6.95), (1.85, 5.1), (2.9, 4.4)]         # Side kicker
SLING_R = 0.225
POSTS = [(1.25, 9.55), (7.85, 9.55), (3.0, 9.75), (3.35, 16.4), (7.4, 17.0)]
POST_R = 0.17

ORBIT_L = [(1.25, 9.7), (1.25, 13.2), (1.45, 14.8), (2.1, 16.3)]
ORBIT_R = [(7.85, 9.7), (7.85, 13.4), (7.75, 14.8), (7.6, 16.0)]
COVER_L = [(2.1, 16.3), (3.45, 15.27)]                  # Rails that keep the ball out of dead corners
COVER_R = [(7.6, 16.0), (6.9, 14.35)]
COVER_C = [(6.78, 12.55), (5.35, 11.62)]
WEDGE_L = [(0.2, 9.0), (0.62, 8.15), (0.2, 7.5)]        # Leads the ball from the outer lane to the middle
WEDGE_R = [(8.89, 9.0), (8.48, 8.15), (8.89, 7.5)]
LANE_WALL = [(8.95, 1.0), (8.95, 14.3)]
FLAP = [(3.62, 19.6), (3.62, 18.85)]                    # Stops a launched ball above the lanes, lets the others pass to the right
GATE = [(8.95, 14.36), (9.8, 14.95)]                    # One way: out of the launch lane
APRON_L = [(0.2, 3.1), (3.0, 1.55)]
APRON_R = [(6.1, 1.55), (8.88, 3.1)]

RAMP_W = 0.86
RAMP_L = [(2.5,9.7,.03),(2.3,11.2,.45),(2.05,12.8,1.1),(1.9,14.6,1.6),(1.6,16.0,1.75),(1.0,16.2,1.72),
          (.68,15.2,1.66),(.62,12.6,1.45),(.65,10,1.2),(.95,8.3,1.0),(1.45,7.45,.8)]
RAMP_R = [(6.7,9.7,.03),(6.95,11.2,.45),(7.2,12.8,1.1),(7.35,14.5,1.6),(7.65,15.7,1.75),(8.15,15.8,1.72),
          (8.42,14.8,1.66),(8.45,12.3,1.45),(8.42,10,1.2),(8.15,8.3,1.0),(7.65,7.45,.8)]
RAMP_FLAT = 50                                          # The first points of the curve are the ramp, the rest is the wire rail
RAMP_TOP = 60                                           # From here the ball can not roll back

# Views: camera, the place it looks at, focal length [pixel], size of the picture, the used part of it
VIEWS = [((4.9, -12.5, 19.0), (4.9, 9.4, 0.0), 2560, (2560, 1440), (600, 0, 1960, 1440)),   # The whole table
         ((4.9, -11.0, 13.0), (4.9, 7.6, 0.0), 3000, (2400, 2000), (120, 0, 2280, 1800)),   # Lower, it follows the ball
         ((4.9, 10.0, 40.0), (4.9, 10.0, 0.0), 2560, (2560, 1440), (880, 0, 1680, 1440))]   # Straight from above

def project(view, x, y, z):                             # Place in the picture and distance
    (cx, cy, cz), to, focal, full, _ = VIEWS[view]
    fy, fz = to[1] - cy, to[2] - cz; l = math.hypot(fy, fz); fy /= l; fz /= l
    d = (y - cy)*fy + (z - cz)*fz; u = -(y - cy)*fz + (z - cz)*fy
    return full[0]/2 + focal*(x - cx)/d, full[1]/2 - focal*u/d, d

# Parts of the picture that change: columns and rows
PART_RECTS = [dict(FLIP=(1000, 1040, 1480, 1250), PLUNGER=(1712, 1060, 1840, 1430), SLING=(920, 800, 1580, 1100),
                   RADAR=(850, 520, 1010, 710), CARGO=(1280, 530, 1470, 710))]
PART_BOX = dict(FLIP=(2.1, 1.7, 7.0, 4.6, .6), PLUNGER=(8.95, 0, 9.9, 4.3, .9), SLING=(.95, 3.8, 8.2, 8.1, .7),
                RADAR=(0, 9.6, 1.5, 13.0, 1.3), CARGO=(4.9, 9.6, 7.2, 12.4, .9))  # Left, front, right, back, height
for v in range(1, len(VIEWS)):
    R, crop = {}, VIEWS[v][4]
    for n, (x0, y0, x1, y1, h) in PART_BOX.items():
        P = [project(v, x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (0, h)]
        R[n] = (max(int(min(p[0] for p in P)), crop[0]), max(int(min(p[1] for p in P)), crop[1]),
                min(int(max(p[0] for p in P)) + 1, crop[2]), min(int(max(p[1] for p in P)) + 1, crop[3]))
    PART_RECTS.append(R)

LAMPS = {}                                              # Name: (shape, x, y, size or angle, color)
for i in range(8):
    t = math.pi*.5 - 2*math.pi*(i + .5)/8
    LAMPS['ring%d' % i] = ('disc', 4.55 + 1.38*math.cos(t), 6.75 + 1.38*math.sin(t), .17, 'ice')
for i, x in enumerate((4.6, 5.6, 6.6)):
    LAMPS['lane%d' % i] = ('disc', x, 17.05, .2, 'ice')
LAMPS['side0'] = ('disc', .55, 5.2, .17, 'orange')      # Outer lanes
LAMPS['side1'] = ('disc', 1.32, 5.55, .17, 'lime')      # Inner lanes
LAMPS['side2'] = ('disc', WIDE - 1.32, 5.55, .17, 'lime')
LAMPS['side3'] = ('disc', WIDE - .55, 5.2, .17, 'orange')
for i, (x, y, a, c) in enumerate(((.68, 9.6, 0, 'ice'), (2.5, 8.75, -8, 'orange'), (4.05, 9.75, 0, 'white'),
                                  (5.65, 9.7, 8, 'red'), (6.6, 8.95, 10, 'orange'), (8.45, 9.6, 0, 'ice'),
                                  (3.37, 10.6, -6, 'lime'))):
    LAMPS['arrow%d' % i] = ('arrow', x, y, a, c)        # Radar, drill ramp, comet, cargo, tug rail, orbit, dock
for i in range(3):
    LAMPS['bump%d' % i] = ('bump', *BUMPERS[i], 0, 'orange' if i == 1 else 'ice')
for i in range(2):
    LAMPS['sling%d' % i] = ('sling', 0, 0, 0, 'warm')
for i in range(6):                                      # Missions, in a bow above the ring
    t = math.radians(60 - 24*i)
    LAMPS['mission%d' % i] = ('disc', 4.55 - 1.85*math.sin(t), 6.75 + 1.85*math.cos(t), .14, 'lime')
LAMPS['save'] = ('disc', 4.55, 4.45, .19, 'orange')     # The ball comes back
LAMPS['dock'] = ('dock', *DOCK, DOCK_R + .02, 'lime')   # Glowing ring around the hole

def mirror(P): return [(WIDE - x, y) for x, y in P]

def curve(P, n=14):                                     # Smooth curve through the points
    P = [tuple(p) for p in P]
    Q = [tuple(2*a - b for a, b in zip(P[0], P[1]))] + P + [tuple(2*a - b for a, b in zip(P[-1], P[-2]))]
    o = []
    for i in range(1, len(Q) - 2):
        for k in range(n):
            t = k/n
            o.append(tuple(.5*(2*b + (c - a)*t + (2*a - 5*b + 4*c - d)*t*t + (3*b - a - 3*c + d)*t**3)
                           for a, b, c, d in zip(*Q[i-1:i+3])))
    return o + [P[-1]]

def offset(P, d, dz=0):                                 # Parallel curve
    o = []
    for i, p in enumerate(P):
        a, b = P[max(i-1, 0)], P[min(i+1, len(P)-1)]
        tx, ty = b[0] - a[0], b[1] - a[1]
        l = math.hypot(tx, ty)
        o.append((p[0] - ty/l*d, p[1] + tx/l*d) + ((p[2] + dz,) if len(p) > 2 else ()))
    return o

# --- Collision shapes: capsules (x0, y0, x1, y1, radius, kind, number) -----------------------------
KINDS = ['WALL', 'RUBBER', 'BUMPER', 'SLING', 'METAL', 'GATE', 'CARGO', 'COMET', 'FLAP']

def shapes():
    S = []
    def line(P, r, kind, n=0):
        for a, b in zip(P, P[1:]): S.append((a[0], a[1], b[0], b[1], r, kind, n))
    def dot(p, r, kind, n=0): S.append((p[0], p[1], p[0], p[1], r, kind, n))
    line([(0.1, 0), (0.1, 15.0)], .1, 'WALL')           # Left side
    line([(9.9, 0), (9.9, 15.0)], .1, 'WALL')           # Right side
    line(LANE_WALL, .06, 'METAL')
    line(APRON_L, .03, 'METAL'); line(APRON_R, .03, 'METAL')
    line(GUIDE, .045, 'METAL'); line(mirror(GUIDE), .045, 'METAL')
    for k, T in enumerate((SLING, mirror(SLING))):
        # The long side kicks, the others are rubber. Its ends are posts and do not kick
        a, b = T[0], T[2]
        c0 = tuple(a[i] + (b[i] - a[i])*.14 for i in (0, 1)); c1 = tuple(a[i] + (b[i] - a[i])*.86 for i in (0, 1))
        line([a, c0], SLING_R, 'RUBBER'); line([c1, b], SLING_R, 'RUBBER')
        line([c0, c1], SLING_R, 'SLING', k)
        line([T[0], T[1], T[2]], SLING_R, 'RUBBER')
    for i, b in enumerate(BUMPERS): dot(b, BUMPER_R, 'BUMPER', i)
    for x in LANES: line([(x, LANE_Y[0]), (x, LANE_Y[1])], .08, 'METAL')
    for p in POSTS: dot(p, POST_R, 'RUBBER')
    for P in (ORBIT_L, ORBIT_R, COVER_L, COVER_R, COVER_C): line(P, .04, 'METAL')
    for P in (WEDGE_L, WEDGE_R): line(P, .02, 'WALL')
    line(GATE, .03, 'GATE')
    line(FLAP, .03, 'FLAP')
    dot(COMET, COMET_R, 'COMET')
    dot(ROCKET, .64, 'WALL')
    for i, (x, y) in enumerate(CARGO): line([(x - .06, y + .007), (x + .06, y - .007)], .15, 'CARGO', i)
    line(CARGO_BACK, .04, 'METAL')
    for R in (RAMP_L, RAMP_R):                          # The sides reach down to the table
        A = curve(R)[:RAMP_FLAT]
        for s in (1, -1):
            E = offset(A, s*RAMP_W/2)
            line([E[i][:2] for i in (0, 14, 28, 38)], .035, 'METAL')
    return S

def paths():                                            # Way of the ball over the ramps
    O = []
    for R in (RAMP_L, RAMP_R):
        P = curve(R); n = len(P); far = 0; D = []
        for i, p in enumerate(P):
            a, b = P[max(i-1, 0)], P[min(i+1, n-1)]; l = math.hypot(b[0]-a[0], b[1]-a[1]); side = (-(b[1]-a[1])/l, (b[0]-a[0])/l)
            q, o = (P[i+1], p) if i < n-1 else (p, P[i-1]); m = math.dist(q, o); way = [(u - v)/m for u, v in zip(q, o)]
            bend = 0
            if 0 < i < n-1:
                t0, t1 = math.atan2(p[1]-a[1], p[0]-a[0]), math.atan2(b[1]-p[1], b[0]-p[0]); bend = ((t1-t0+math.pi) % (2*math.pi) - math.pi)/(l/2)
            room = RAMP_W/2 - .02 - BALL                # Free space beside the ball, almost nothing between the wires
            room += (.04 - room)*min(max((i - RAMP_FLAT + 8)/12, 0), 1)
            D.append((*p, far, *way, *side, bend, room)); far += m if i < n-1 else 0
        O.append(D)
    return O

def write_inc(path, layers=None):
    S = shapes()
    T = []
    T.append('; ' + '='*98)
    T.append('; Title:      Pinball3D_Table.inc')
    T.append('; Author:     G. Friedrich')
    T.append('; Version:    See Pinball3D.asm')
    T.append('; Purpose:    Places of the walls and of the pictures.')
    T.append('; Notes:      - Made by Res\\Pinball3D_Layout.py. Change the numbers there, not here.')
    T.append(';             - 1 unit = 50 mm. x = right, y = away from the player, z = up.')
    T.append('; ' + '='*98)
    T.append(''); T.append('')
    e = lambda n, v, c='': T.append(('%-20sequ   %s' % (n, v)).ljust(56 if c else 0) + ((';' + c) if c else ''))
    for i, k in enumerate(KINDS): e('SHAPE_' + k, i)
    e('SHAPE_COUNT', len(S)); T.append('')
    T.append('PINSHAPE struc                                          ;Line with round ends')
    for n, c in (('r4X0', 'Start'), ('r4Y0', ''), ('r4DirX', 'Direction, length 1'), ('r4DirY', ''),
                 ('r4Length', '0 = circle'), ('r4Radius', '')):
        T.append(('  %-13s REAL4     ?' % n).ljust(56 if c else 0) + ((';' + c) if c else ''))
    T.append('  dKind         DWORD     ?                             ;SHAPE_xxx')
    T.append('  dNumber       DWORD     ?                             ;Which one of its kind')
    T.append('PINSHAPE ends'); T.append('')
    W = paths(); e('PATH_POINTS', len(W[0]), 'Per ramp'); e('PATH_WIRE', RAMP_FLAT, 'First point of the wire rail'); e('PATH_TOP', RAMP_TOP, 'From here the ball can not roll back')
    e('RADAR_FRAMES', RADAR_FRAMES, 'Pictures of half a turn'); e('CARGO_STEPS', CARGO_STEPS, 'Pictures of each container: up, half way, down'); T.append('')
    T.append('PINPATH struc                                           ;Point of a ramp')
    for n, c in (('r4X', 'Surface'), ('r4Y', ''), ('r4Z', ''), ('r4Far', 'Way from the entrance'), ('r4DirX', 'Direction to the next point, length 1'), ('r4DirY', ''), ('r4DirZ', ''),
                 ('r4SideX', 'Horizontal direction to the left side'), ('r4SideY', ''), ('r4Bend', '1/radius, positive = to the left'), ('r4Room', 'The ball can move so far to each side')):
        T.append(('  %-13s REAL4     ?' % n).ljust(56 if c else 0) + ((';' + c) if c else ''))
    T.append('PINPATH ends'); T.append(''); T.append('.const')
    first = 'PinShapes'
    for x0, y0, x1, y1, r, k, n in S:
        l = math.hypot(x1 - x0, y1 - y0)
        dx, dy = ((x1 - x0)/l, (y1 - y0)/l) if l else (1.0, 0.0)
        T.append('%-15s PINSHAPE  {%s, %s, %s, %s, %s, %s, SHAPE_%s, %d}' % (first, *(('%.5f' % v) for v in (x0, y0, dx, dy, l, r)), k, n))
        first = ''
    c = lambda n, v, t='': T.append(('%-15s REAL4     %s' % (n, v)).ljust(56 if t else 0) + ((';' + t) if t else ''))
    T.append('')
    f = lambda v: '%.6f' % v
    c('r4BallR', f(BALL)); c('r4ArcX', f(ARC[0]), 'Upper end of the table'); c('r4ArcY', f(ARC[1])); c('r4ArcR', f(ARC[2]))
    c('r4FlipRest', f(math.radians(FLIP_REST)), 'Angle of the left flipper [rad]'); c('r4FlipUp', f(math.radians(FLIP_UP)))
    c('r4FlipLen', f(FLIP_LEN)); c('r4FlipR0', f(FLIP_R0 + FLIP_RUBBER)); c('r4FlipR1', f(FLIP_R1 + FLIP_RUBBER))
    k = math.asin((FLIP_R0 - FLIP_R1)/FLIP_LEN)
    c('r4FlipTan', f(math.tan(k)), 'The flipper gets thinner: tangent of the angle of its sides')
    c('FlipPlaces', ', '.join(map(f, FLIP_L + FLIP_R)), 'Left x, y, right x, y')
    c('LanePlaces', ', '.join(f((a + b)/2) for a, b in zip(LANES, LANES[1:])), 'x of the lanes I, C, E')
    c('r4LaneY', f(sum(LANE_Y)/2))
    c('SidePlaces', ', '.join(map(f, (.55, 1.4, WIDE - 1.4, WIDE - .55))), 'x of the side lanes')
    c('BumperPlaces', ', '.join(f(v) for b in BUMPERS for v in b))
    c('r4CometX', f(COMET[0]), 'Magnet'); c('r4CometY', f(COMET[1])); c('r4CometR', f(COMET_R))
    c('r4DockX', f(DOCK[0]), 'Hole of the dock'); c('r4DockY', f(DOCK[1])); c('r4DockR', f(DOCK_R)); c('r4RadarY', f(RADAR[1]), 'Spinner in the left lane'); c('r4OrbitY', f(ORBIT_Y), 'Switch in the right lane')
    c('r4PlungerX', f(PLUNGER_X)); c('r4PlungerTip', f(PLUNGER_TIP), 'Upper end of the plunger'); c('r4PlungerWay', f(PLUNGER_WAY))
    T.append('')
    for k, D in enumerate(W):
        for i, p in enumerate(D): T.append('%-15s PINPATH   {%s}' % ('PinPaths' if k + i == 0 else '', ', '.join('%.5f' % v for v in p)))
    if layers: T += layers
    with open(path, 'w', newline='\r\n') as o: o.write('\n'.join(T) + '\n')

if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__))
    write_inc(sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', 'Pinball3D_Table.inc'))
