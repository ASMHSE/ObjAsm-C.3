# ==================================================================================================
# Title:      DxSpaceGame_Ships.py
# Author:     G. Friedrich
# Version:    See DxSpaceGame.asm
# Purpose:    Generator of the ship models of DxSpaceGame ("Kestrel").
#             Writes Kestrel.x, Merlin.x, VorrRaider.x and VorrBastion.x (DirectX text format) into
#             ObjAsm\Resources\X, where the game loads them at startup, and with the argument
#             "preview" a PNG with four views of each ship (pure Python, no packages).
# Usage:      python DxSpaceGame_Ships.py [preview [file.png]]
# Notes:      Forward is +z, up is +y, right is +x. A part is built on the right side (x >= 0) or
#             on the center line; the MIRROR flag of a triangle copies it to the left side when
#             the .x file is written. Material w (stored as the power of the .x material):
#             < 2 = gloss, 2..10 = light, >= 10 = engine (glows with the throttle).
# ==================================================================================================

import math, os, struct, sys, zlib

MIRROR = 0x80


class Ship:
    def __init__(self, name):
        self.name = name
        self.points = []
        self.index = {}
        self.tris = []
        self.mats = []

    def mat(self, r, g, b, w):
        self.mats.append((r, g, b, w))
        return len(self.mats) - 1

    def pt(self, p):
        x, y, z = (round(c, 4) for c in p)
        if abs(x) < 1e-4:
            x = 0.0
        key = (x, y, z)
        if key not in self.index:
            self.index[key] = len(self.points)
            self.points.append(key)
        return self.index[key]

    def tri(self, a, b, c, m, mirror=True):
        ia, ib, ic = self.pt(a), self.pt(b), self.pt(c)
        if len({ia, ib, ic}) < 3:
            return
        self.tris.append((ia, ib, ic, m | (MIRROR if mirror else 0)))

    def quad(self, a, b, c, d, m, mirror=True):
        self.tri(a, b, c, m, mirror)
        self.tri(a, c, d, m, mirror)

    # A body of rings along z. sec = (z, cx, cy, w, h); prof = ring in unit coordinates.
    # half: the profile goes from the top (x = 0) around the right side to the bottom (x = 0)
    # and the part is mirrored; otherwise the profile is a closed ring and the whole part is
    # mirrored if cx <> 0. matf(seg, facet) gives the material of a facet.
    def loft(self, secs, prof, matf, half=True, nose=None, tail=None, nosemat=None, tailmat=None,
             axis='z'):
        def P(sec, u):
            z, cx, cy, w, h = sec
            if axis == 'z':
                return (cx + u[0] * w, cy + u[1] * h, z)
            return (z, cy + u[1] * h, cx + u[0] * w)        # Along x: (x, y, z)

        mirror = half or abs(secs[0][1]) > 1e-4 or axis == 'x'
        n = len(prof) if not half else len(prof) - 1
        self.facets = {}
        for s in range(len(secs) - 1):
            for f in range(n):
                u0, u1 = prof[f], prof[(f + 1) % len(prof)]
                q = (P(secs[s], u0), P(secs[s], u1), P(secs[s + 1], u1), P(secs[s + 1], u0))
                self.facets[(s, f)] = (q, mirror)
                self.quad(q[0], q[1], q[2], q[3], matf(s, f), mirror)
        for end, tip, m in ((secs[0], nose, nosemat), (secs[-1], tail, tailmat)):
            if tip is None:
                continue
            for f in range(n):
                u0, u1 = prof[f], prof[(f + 1) % len(prof)]
                self.tri(P(end, u0), P(end, u1), tip, m if m is not None else matf(0, f), mirror)

    # A wing panel from stations; each station = (LE point, TE point, thickness)
    def wing(self, stations, mtop, mbot=None, tipmat=None, mirror=True, ridge=0.4):
        if mbot is None:
            mbot = mtop

        def ring(st):
            le, te, t = st
            mid = [le[i] + (te[i] - le[i]) * ridge for i in range(3)]
            return (le, (mid[0], mid[1] + t, mid[2]), te, (mid[0], mid[1] - t * 0.6, mid[2]))

        rings = [ring(s) for s in stations]
        for s in range(len(rings) - 1):
            a, b = rings[s], rings[s + 1]
            mt = mtop[s] if isinstance(mtop, list) else mtop
            mb = mbot[s] if isinstance(mbot, list) else mbot
            self.quad(a[0], a[1], b[1], b[0], mt, mirror)
            self.quad(a[1], a[2], b[2], b[1], mt, mirror)
            self.quad(a[2], a[3], b[3], b[2], mb, mirror)
            self.quad(a[3], a[0], b[0], b[3], mb, mirror)
        t = rings[-1]
        m = tipmat if tipmat is not None else (mtop[-1] if isinstance(mtop, list) else mtop)
        self.quad(t[0], t[1], t[2], t[3], m, mirror)

    # A small quad on a facet of the last loft: across the facet from a0 to a1, along it from
    # b0 to b1 (0..1), lifted a bit along the normal so that it is drawn over the facet
    def decal(self, seg, facet, a0, a1, b0, b1, m, lift=0.012):
        (q, mirror) = self.facets[(seg, facet)]

        def at(a, b):
            p = [q[0][i] + (q[1][i] - q[0][i]) * a for i in range(3)]
            r = [q[3][i] + (q[2][i] - q[3][i]) * a for i in range(3)]
            return [p[i] + (r[i] - p[i]) * b for i in range(3)]
        u = [q[1][i] - q[0][i] for i in range(3)]
        v = [q[3][i] - q[0][i] for i in range(3)]
        n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        c = [sum(p[i] for p in q) / 4 for i in range(3)]
        if n[0] * c[0] + n[1] * c[1] < 0:                    # Outwards from the z axis
            n = [-x for x in n]
        nl = math.sqrt(sum(x * x for x in n)) or 1
        n = [x / nl * lift for x in n]
        pts = [at(a0, b0), at(a1, b0), at(a1, b1), at(a0, b1)]
        pts = [tuple(p[i] + n[i] for i in range(3)) for p in pts]
        self.quad(pts[0], pts[1], pts[2], pts[3], m, mirror)

    # A flat plate (fin), seen from both sides
    def plate(self, pts, m, mirror=True):
        for i in range(1, len(pts) - 1):
            self.tri(pts[0], pts[i], pts[i + 1], m, mirror)

    # A cylinder along z: barrel or nozzle
    def tube(self, cx, cy, z0, z1, r0, r1, m, sides=6, capmat=None, mirror=True):
        ring = [(math.cos(2 * math.pi * i / sides), math.sin(2 * math.pi * i / sides))
                for i in range(sides)]
        for i in range(sides):
            u0, u1 = ring[i], ring[(i + 1) % sides]
            self.quad((cx + u0[0] * r0, cy + u0[1] * r0, z0), (cx + u1[0] * r0, cy + u1[1] * r0, z0),
                      (cx + u1[0] * r1, cy + u1[1] * r1, z1), (cx + u0[0] * r1, cy + u0[1] * r1, z1),
                      m, mirror)
            if capmat is not None:
                self.tri((cx + u0[0] * r1, cy + u0[1] * r1, z1), (cx + u1[0] * r1, cy + u1[1] * r1, z1),
                         (cx, cy, z1), capmat, mirror)


# Profiles: half rings from the top (x = 0) to the bottom (x = 0), full rings for side bodies
HULL = [(0, 1), (0.55, 0.85), (0.95, 0.35), (1.0, -0.2), (0.7, -0.75), (0, -1)]
ROUND = [(0, 1), (0.71, 0.71), (1, 0), (0.71, -0.71), (0, -1)]
BLOCK = [(0, 1), (0.75, 0.95), (1, 0.45), (1, -0.4), (0.75, -0.9), (0, -1)]
CANOPY = [(0, 1), (0.65, 0.75), (1, 0)]
POD = [(math.cos(a), math.sin(a)) for a in (math.pi / 2 - i * math.pi / 4 for i in range(8))]


# Half profile with a chine line: top, shoulder, side, chine, lower side, belly
HULL2 = [(0, 1), (0.38, 0.93), (0.72, 0.64), (0.97, 0.18), (1.0, -0.08), (0.80, -0.48),
         (0.42, -0.86), (0, -1)]
BOX = [(-1, 1), (1, 1), (1, -1), (-1, -1)]
POD12 = [(math.cos(a), math.sin(a)) for a in (math.pi / 2 - i * math.pi / 6 for i in range(12))]


def kestrel():
    s = Ship("Kestrel")
    white = s.mat(0.82, 0.84, 0.88, 0.40)
    blue = s.mat(0.08, 0.26, 0.80, 0.50)
    grey = s.mat(0.34, 0.35, 0.38, 0.25)
    glass = s.mat(0.04, 0.12, 0.24, 1.7)
    engine = s.mat(0.30, 0.80, 1.00, 13.0)
    dark = s.mat(0.08, 0.08, 0.10, 0.45)
    orange = s.mat(0.95, 0.42, 0.08, 0.40)
    light = s.mat(0.40, 0.90, 1.00, 4.0)
    metal = s.mat(0.55, 0.56, 0.60, 1.2)
    amber = s.mat(1.00, 0.65, 0.20, 3.0)

    # Fuselage, 10 sections: grey radome, anti-glare panel, orange band, blue spine stripe,
    # dark engine bay at the back
    secs = [(4.0, 0, -0.02, 0.10, 0.08), (3.4, 0, 0.00, 0.24, 0.17), (2.7, 0, 0.04, 0.38, 0.27),
            (2.0, 0, 0.07, 0.50, 0.36), (1.2, 0, 0.09, 0.60, 0.43), (0.3, 0, 0.10, 0.70, 0.47),
            (-0.6, 0, 0.10, 0.74, 0.48), (-1.5, 0, 0.09, 0.70, 0.45), (-2.2, 0, 0.07, 0.56, 0.36),
            (-2.6, 0, 0.06, 0.44, 0.28)]

    def fmat(seg, f):
        if seg == 0:
            return grey
        if seg == len(secs) - 2:
            return dark
        if f >= 5:
            return grey
        if seg == 1:
            return white
        if seg == 2:
            return dark if f == 0 else (orange if f <= 3 else white)
        if f == 0:
            return blue
        return white
    # Flat end plate in the plane of the last ring: one normal for the whole cap, so the flat
    # shading of the game shows no triangles there (a pointed or sunken tail shows every one)
    s.loft(secs, HULL2, fmat, nose=(0, -0.03, 4.55), tail=(0, 0.06, -2.6), tailmat=grey)
    # Markings on the last loft: formation light strips, side number block, belly landing light
    s.decal(5, 3, 0.35, 0.65, 0.05, 0.95, light)
    s.decal(6, 3, 0.35, 0.65, 0.05, 0.60, light)
    s.decal(3, 2, 0.15, 0.75, 0.15, 0.45, orange)
    s.decal(1, 6, 0.0, 0.8, 0.30, 0.70, amber)
    for seg in (4, 5, 6, 7):                              # Access panels on the belly
        s.decal(seg, 5, 0.15, 0.85, 0.15, 0.85, dark, 0.008)
    # Recessed dark panel on the end plate with an APU exhaust in the middle
    s.plate([(u[0] * 0.44 * 0.72, 0.06 + u[1] * 0.28 * 0.72, -2.612) for u in HULL2], dark)
    s.tube(0, 0.04, -2.612, -2.70, 0.075, 0.065, metal, sides=8, capmat=dark, mirror=False)

    # Canopy with two frame ribs and a blue spine behind it
    csecs = [(2.15, 0, 0.30, 0.16, 0.08), (1.75, 0, 0.40, 0.26, 0.17), (1.62, 0, 0.42, 0.28, 0.19),
             (1.10, 0, 0.48, 0.32, 0.22), (0.98, 0, 0.48, 0.32, 0.22), (0.30, 0, 0.46, 0.30, 0.19),
             (-0.5, 0, 0.42, 0.22, 0.13), (-1.4, 0, 0.36, 0.14, 0.08), (-2.2, 0, 0.30, 0.10, 0.05)]

    def cmat(seg, f):
        if seg in (1, 3):
            return white
        if seg >= 6:
            return blue
        return glass
    s.loft(csecs, CANOPY, cmat, nose=(0, 0.25, 2.45), tail=(0, 0.28, -2.4), tailmat=blue)
    # Sensor blade and dorsal antenna
    s.plate([(0, 0.40, -1.55), (0, 0.38, -2.15), (0, 0.80, -2.35), (0, 0.82, -2.0)], dark,
            mirror=False)
    s.tube(0, 0.62, -0.6, -0.3, 0.06, 0.06, metal, sides=6, capmat=amber, mirror=False)

    # Cheek intakes: open box with a dark fan face inside and an orange lip
    s.loft([(1.40, 0.68, -0.02, 0.15, 0.19), (1.30, 0.68, -0.02, 0.16, 0.20),
            (0.60, 0.70, -0.02, 0.18, 0.22), (-0.5, 0.74, 0.00, 0.16, 0.20)], BOX,
           lambda a, b: orange if a == 0 else (white if b in (0, 1) else grey), half=False)
    s.plate([(0.55, 0.18, 1.20), (0.85, 0.18, 1.20), (0.85, -0.22, 1.20), (0.55, -0.22, 1.20)], dark)
    s.tube(0.70, -0.02, 1.21, 1.22, 0.10, 0.0, metal, sides=8)

    # Canards
    s.wing([((0.40, 0.10, 2.35), (0.45, 0.10, 1.55), 0.04), ((1.05, 0.13, 1.80), (1.10, 0.13, 1.45), 0.02)],
           white, grey, tipmat=blue)

    # Engine nacelles: 12 sides, blue band, dark heat sink ring, flared nozzle petals
    nsecs = [(0.5, 1.05, 0.04, 0.16, 0.14), (-0.2, 1.05, 0.04, 0.31, 0.28), (-0.9, 1.05, 0.04, 0.35, 0.31),
             (-1.15, 1.05, 0.04, 0.35, 0.31), (-1.8, 1.05, 0.04, 0.35, 0.31), (-2.0, 1.05, 0.04, 0.36, 0.32),
             (-2.25, 1.05, 0.04, 0.36, 0.32), (-2.45, 1.05, 0.04, 0.32, 0.28)]

    def nmat(seg, f):
        if seg == 2:
            return blue
        if seg == 4:
            return dark
        if seg == 5:
            return metal
        return grey if f in (5, 6, 7) else white
    s.loft(nsecs, POD12, nmat, half=False, nose=(1.05, 0.02, 0.85), nosemat=grey)
    for i in range(12):                                   # Nozzle petals
        a0, a1 = 2 * math.pi * i / 12, 2 * math.pi * (i + 1) / 12
        c0, s0, c1, s1 = math.cos(a0), math.sin(a0), math.cos(a1), math.sin(a1)
        m = metal if i % 2 else dark
        s.quad((1.05 + c0 * 0.32, 0.04 + s0 * 0.28, -2.45), (1.05 + c1 * 0.32, 0.04 + s1 * 0.28, -2.45),
               (1.05 + c1 * 0.30, 0.04 + s1 * 0.28, -2.85), (1.05 + c0 * 0.30, 0.04 + s0 * 0.28, -2.85), m)
    s.tube(1.05, 0.04, -2.84, -2.84, 0.29, 0.21, dark, sides=12)          # Inner rim
    s.tube(1.05, 0.04, -2.84, -2.55, 0.21, 0.0, engine, sides=12)        # Hot core

    # Cranked delta wing: white root, orange chevron, blue outer panel
    s.wing([((0.62, 0.0, 1.3), (0.70, 0.0, -2.3), 0.14),
            ((1.60, -0.02, -0.10), (1.72, -0.02, -2.32), 0.10),
            ((2.45, -0.04, -0.80), (2.58, -0.04, -2.28), 0.07),
            ((2.62, -0.04, -0.92), (2.74, -0.04, -2.27), 0.065),
            ((3.30, -0.05, -1.38), (3.42, -0.05, -2.22), 0.05)],
           [white, white, orange, blue], [grey, grey, grey, grey], tipmat=dark)
    # Flaps: a dark line along the trailing edge
    s.plate([(1.75, 0.03, -2.05), (2.5, 0.01, -2.05), (2.5, 0.01, -2.12), (1.75, 0.03, -2.12)], dark)
    # Wing fence
    s.plate([(2.0, 0.0, -0.45), (2.0, 0.0, -2.2), (2.0, 0.16, -2.1), (2.0, 0.12, -0.9)], grey)

    # Wing tip cannons: shroud, cooling rings, barrel, muzzle
    s.tube(3.42, -0.05, -2.30, -0.20, 0.11, 0.10, grey, sides=8, capmat=dark)
    s.tube(3.42, -0.05, -1.10, -0.95, 0.13, 0.13, dark, sides=8)
    s.tube(3.42, -0.05, -0.70, -0.55, 0.13, 0.13, dark, sides=8)
    s.tube(3.42, -0.05, -0.20, 0.80, 0.05, 0.05, metal, sides=6)
    s.tube(3.42, -0.05, 0.75, 0.97, 0.075, 0.07, dark, sides=6, capmat=dark)

    # Torpedo under each wing on a pylon
    s.plate([(2.0, -0.07, -0.55), (2.0, -0.07, -1.65), (2.0, -0.22, -1.55), (2.0, -0.22, -0.75)], grey)
    s.tube(2.0, -0.32, -1.80, -0.30, 0.09, 0.09, white, sides=8, capmat=dark)
    s.tube(2.0, -0.32, -0.30, 0.10, 0.09, 0.0, orange, sides=8)
    s.tube(2.0, -0.32, -0.62, -0.55, 0.095, 0.095, blue, sides=8)
    for fy, fx in ((0.18, 0.0), (-0.18, 0.0), (0.0, 0.18), (0.0, -0.18)):
        s.plate([(2.0, -0.32, -1.45), (2.0, -0.32, -1.80), (2.0 + fx, -0.32 + fy, -1.85),
                 (2.0 + fx, -0.32 + fy, -1.65)], grey)

    # Canted tail fins on the nacelles: blue fin, grey rudder, orange tip; ventral fins
    s.plate([(1.05, 0.31, -1.0), (1.05, 0.31, -2.35), (1.42, 1.10, -2.55), (1.40, 1.08, -2.05)], blue)
    s.plate([(1.05, 0.31, -2.35), (1.05, 0.31, -2.62), (1.45, 1.13, -2.80), (1.42, 1.10, -2.55)], grey)
    s.plate([(1.38, 1.02, -2.02), (1.42, 1.10, -2.05), (1.47, 1.20, -2.82), (1.45, 1.13, -2.80),
             (1.42, 1.10, -2.55)], orange)
    s.plate([(1.05, -0.24, -1.4), (1.05, -0.24, -2.4), (1.14, -0.72, -2.62), (1.12, -0.68, -2.05)], grey)
    return s


def raider():
    s = Ship("Raider")
    red = s.mat(0.50, 0.06, 0.07, 0.55)
    black = s.mat(0.07, 0.06, 0.08, 0.35)
    green = s.mat(0.35, 1.00, 0.40, 3.5)
    engine = s.mat(0.50, 1.00, 0.30, 12.5)
    bone = s.mat(0.55, 0.50, 0.42, 0.3)

    def bmat(seg, f):
        if f >= 2:
            return black
        return red
    s.loft([(1.7, 0, 0.0, 0.30, 0.26), (1.0, 0, 0.02, 0.62, 0.52), (0.0, 0, 0.05, 0.82, 0.68),
            (-0.9, 0, 0.05, 0.66, 0.58), (-1.55, 0, 0.0, 0.42, 0.38)],
           ROUND, bmat, nose=(0, -0.05, 2.45), tail=(0, 0, -1.4), tailmat=engine)
    s.decal(0, 0, 0.25, 0.85, 0.35, 0.75, green)          # Eyes
    s.decal(0, 1, 0.1, 0.5, 0.5, 0.9, green)
    s.decal(2, 1, 0.2, 0.8, 0.2, 0.4, black)              # Vents
    s.decal(2, 1, 0.2, 0.8, 0.5, 0.7, black)
    s.tube(0, 0, -1.55, -1.85, 0.40, 0.30, black, sides=8, mirror=False)
    s.tube(0, 0, -1.85, -1.72, 0.30, 0.0, engine, sides=8, mirror=False)
    # Forward swept claw wings
    s.wing([((0.72, 0.05, 0.55), (0.70, 0.05, -0.75), 0.14),
            ((1.75, 0.25, 0.45), (1.95, 0.20, -0.85), 0.10),
            ((2.45, 0.45, 1.55), (2.75, 0.32, 0.60), 0.06),
            ((2.50, 0.55, 2.75), (2.62, 0.50, 2.30), 0.03)],
           [red, black, red], [black, black, black], tipmat=bone)
    # Upper and lower blades
    s.plate([(0.25, 0.55, 0.2), (0.25, 0.50, -1.0), (0.75, 1.30, -1.45), (0.60, 1.25, -0.9)], black)
    s.plate([(0.62, 1.22, -0.92), (0.75, 1.30, -1.45), (0.70, 1.40, -1.55)], green)
    s.plate([(0, -0.62, -0.3), (0, -0.55, -1.3), (0, -1.65, -1.75), (0, -1.45, -1.0)], red, mirror=False)
    # Gun tips glow
    s.tube(2.50, 0.55, 2.3, 2.85, 0.07, 0.04, green, sides=4)
    return s


def bastion():
    s = Ship("Bastion")
    hull = s.mat(0.38, 0.35, 0.32, 0.4)
    red = s.mat(0.55, 0.10, 0.08, 0.4)
    green = s.mat(0.35, 1.00, 0.40, 4.0)
    engine = s.mat(0.40, 1.00, 0.30, 13.0)
    dark = s.mat(0.12, 0.11, 0.12, 0.3)
    metal = s.mat(0.50, 0.50, 0.52, 0.8)

    def hmat(seg, f):
        if f == 0 and seg in (1, 3):
            return red
        if f >= 4:
            return dark
        return hull
    s.loft([(4.2, 0, -0.05, 0.45, 0.30), (3.0, 0, 0.0, 1.30, 0.80), (1.0, 0, 0.0, 1.85, 1.15),
            (-1.6, 0, 0.0, 2.05, 1.25), (-3.4, 0, 0.0, 1.75, 1.10), (-3.9, 0, 0.0, 1.45, 0.95)],
           BLOCK, hmat, nose=(0, -0.1, 4.75), tail=(0, 0, -3.7), tailmat=dark)
    for seg in (1, 2, 3):                                   # Rows of windows
        for k in range(5):
            s.decal(seg, 2, 0.35, 0.6, 0.08 + k * 0.18, 0.16 + k * 0.18, green)
    s.decal(0, 0, 0.1, 0.9, 0.2, 0.8, dark)                 # Prow plates
    s.decal(2, 1, 0.15, 0.85, 0.1, 0.9, dark, 0.02)
    # Engines
    s.loft([(-2.6, 1.05, 0.10, 0.50, 0.50), (-3.6, 1.05, 0.10, 0.62, 0.62),
            (-4.3, 1.05, 0.10, 0.58, 0.58)],
           POD, lambda a, b: metal, half=False, tail=(1.05, 0.1, -4.1), tailmat=engine)
    s.tube(1.05, 0.10, -4.3, -4.5, 0.58, 0.50, dark, sides=8)
    s.tube(1.05, 0.10, -4.5, -4.35, 0.50, 0.0, engine, sides=8)
    # Armored sponsons with cannons
    s.wing([((1.80, 0.0, 2.2), (1.95, 0.0, -2.2), 0.55),
            ((3.20, 0.0, 1.9), (3.35, 0.0, -1.6), 0.45),
            ((3.70, 0.0, 1.5), (3.75, 0.0, -1.0), 0.35)],
           [hull, red], [dark, dark], tipmat=hull, ridge=0.35)
    s.tube(3.80, 0.0, -0.6, 1.2, 0.30, 0.28, metal, sides=6)
    s.tube(3.80, 0.0, 1.2, 2.7, 0.14, 0.12, dark, sides=6, capmat=green)
    # Bridge tower
    s.loft([(-0.4, 0, 1.15, 0.45, 0.30), (-0.9, 0, 1.60, 0.62, 0.40), (-2.3, 0, 1.65, 0.62, 0.42),
            (-2.9, 0, 1.25, 0.45, 0.30)], BLOCK,
           lambda a, b: green if (a == 1 and b == 2) else (red if b == 0 else hull),
           nose=(0, 1.05, 0.2), tail=(0, 1.1, -3.2))
    # Antenna fin and ventral keel
    s.plate([(0, 2.0, -1.5), (0, 2.0, -2.5), (0, 3.0, -2.9), (0, 2.9, -2.4)], dark, mirror=False)
    s.plate([(0, -1.2, 2.5), (0, -1.25, -2.8), (0, -1.9, -2.2), (0, -1.75, 1.5)], red, mirror=False)
    return s


def merlin():
    # Second player fighter: a worn out frontier fighter. Long slim nose, framed canopy, split
    # wings (forward swept upper pair, back swept lower pair), open engine pods with bare turbine
    # rings between the wings, cannons on all four wing tips. Sand paint over olive, rust
    # red squadron bands, soot and bare metal where the paint is worn off.
    s = Ship("Merlin")
    sand = s.mat(0.70, 0.64, 0.50, 0.35)
    olive = s.mat(0.30, 0.33, 0.27, 0.30)
    rust = s.mat(0.58, 0.20, 0.10, 0.40)
    dark = s.mat(0.07, 0.07, 0.08, 0.40)
    soot = s.mat(0.15, 0.13, 0.11, 0.20)
    metal = s.mat(0.50, 0.50, 0.53, 1.2)
    glass = s.mat(0.05, 0.10, 0.14, 1.7)
    engine = s.mat(1.00, 0.50, 0.22, 13.0)
    red = s.mat(1.00, 0.25, 0.12, 4.0)
    amber = s.mat(1.00, 0.65, 0.20, 3.0)
    worn = s.mat(0.58, 0.55, 0.48, 0.9)                   # Paint worn down to the primer

    # Fuselage: dark sensor tip, rust squadron band behind it, olive spine and belly
    secs = [(4.6, 0, -0.04, 0.12, 0.10), (4.0, 0, -0.02, 0.20, 0.16), (3.6, 0, 0.00, 0.25, 0.20),
            (3.0, 0, 0.02, 0.31, 0.25), (2.0, 0, 0.06, 0.40, 0.32), (1.0, 0, 0.08, 0.50, 0.40),
            (0.0, 0, 0.08, 0.56, 0.44), (-1.0, 0, 0.08, 0.56, 0.44), (-1.9, 0, 0.06, 0.50, 0.40),
            (-2.4, 0, 0.04, 0.40, 0.32)]

    def fmat(seg, f):
        if seg == 0:
            return dark
        if seg == 2:
            return rust
        if seg == len(secs) - 2:
            return soot
        if f >= 5 or (f == 0 and seg >= 3):
            return olive
        return sand
    s.loft(secs, HULL2, fmat, nose=(0, -0.05, 4.95), nosemat=dark, tail=(0, 0.04, -2.75), tailmat=soot)
    # Weathering on the last loft: worn paint, soot, patched panels, a red warning light
    s.decal(1, 2, 0.2, 0.8, 0.2, 0.7, worn)
    s.decal(3, 3, 0.1, 0.9, 0.55, 0.95, worn)
    s.decal(4, 2, 0.15, 0.55, 0.15, 0.45, olive)
    s.decal(4, 3, 0.10, 0.90, 0.10, 0.30, dark, 0.008)
    s.decal(5, 3, 0.20, 0.80, 0.25, 0.80, worn)
    s.decal(6, 2, 0.30, 0.90, 0.10, 0.50, olive)
    s.decal(6, 3, 0.15, 0.85, 0.60, 0.90, soot)
    s.decal(7, 3, 0.05, 0.95, 0.05, 0.95, soot)
    s.decal(7, 2, 0.20, 0.60, 0.30, 0.90, worn)
    s.decal(3, 4, 0.2, 0.8, 0.3, 0.6, red)
    for seg in (4, 5, 6, 7):                              # Belly panels
        s.decal(seg, 5, 0.15, 0.85, 0.15, 0.85, dark, 0.008)
    for k in range(3):                                    # Kill marks under the canopy
        s.decal(5, 2, 0.15, 0.40, 0.10 + k * 0.12, 0.17 + k * 0.12, rust)

    # Framed canopy with an olive spine behind it
    csecs = [(2.30, 0, 0.30, 0.10, 0.05), (1.90, 0, 0.36, 0.22, 0.16), (1.60, 0, 0.40, 0.26, 0.20),
             (1.20, 0, 0.43, 0.28, 0.22), (1.05, 0, 0.43, 0.28, 0.22), (0.60, 0, 0.44, 0.27, 0.21),
             (0.45, 0, 0.44, 0.27, 0.21), (-0.20, 0, 0.42, 0.22, 0.14), (-1.20, 0, 0.36, 0.12, 0.07)]

    def cmat(seg, f):
        if seg == 0:
            return sand
        if seg in (3, 5):
            return olive
        if seg >= 6:
            return olive
        return glass
    s.loft(csecs, CANOPY, cmat, nose=(0, 0.27, 2.55), nosemat=sand, tail=(0, 0.33, -1.5), tailmat=olive)
    # Dorsal fin with a rust tip and a whip antenna
    s.plate([(0, 0.44, -1.0), (0, 0.40, -2.25), (0, 0.98, -2.55), (0, 1.0, -2.05)], olive, mirror=False)
    s.plate([(0, 0.98, -2.05), (0, 0.96, -2.55), (0, 1.12, -2.68), (0, 1.14, -2.3)], rust, mirror=False)
    s.tube(0, 0.40, -0.3, -0.25, 0.012, 0.012, metal, sides=4, mirror=False)
    s.plate([(0, 0.44, -0.30), (0, 0.44, -0.26), (0, 1.05, -0.55)], metal, mirror=False)

    # Upper wings: forward swept, rising; sand with a rust band near the tip, olive below
    def up(x):
        t = (x - 0.35) / 2.55
        return ((x, 0.22 + 0.68 * t, 0.30 + 0.45 * t), (x, 0.22 + 0.68 * t, -1.70 + 1.15 * t),
                0.10 - 0.05 * t)
    s.wing([up(0.35), up(1.5), up(2.2), up(2.45), up(2.9)],
           [sand, worn, rust, sand], [olive, olive, olive, olive], tipmat=dark)

    # Lower wings: back swept, falling; carry the cannons
    def lo(x):
        t = (x - 0.35) / 2.95
        return ((x, -0.20 - 0.60 * t, 0.70 - 1.30 * t), (x, -0.20 - 0.60 * t, -1.50 - 0.10 * t),
                0.10 - 0.05 * t)
    s.wing([lo(0.35), lo(1.5), lo(2.5), lo(2.75), lo(3.3)],
           [sand, sand, rust, olive], [olive, olive, olive, olive], tipmat=dark)
    # Flaps: dark lines along the trailing edges
    s.plate([(1.8, 0.62, -0.97), (2.6, 0.83, -0.61), (2.6, 0.83, -0.68), (1.8, 0.62, -1.04)], dark)
    s.plate([(1.8, -0.50, -1.55), (2.9, -0.72, -1.59), (2.9, -0.72, -1.50), (1.8, -0.50, -1.46)], dark)

    # Open engine pods between the wings: intake lip, cowling, rust band, bare turbine rings,
    # heat stained tail cone
    EX, EY = 1.5, 0.04
    nsecs = [(1.30, EX, EY, 0.26, 0.26), (1.20, EX, EY, 0.30, 0.30), (0.60, EX, EY, 0.31, 0.31),
             (0.40, EX, EY, 0.31, 0.31), (0.10, EX, EY, 0.31, 0.31), (-0.05, EX, EY, 0.26, 0.26),
             (-0.25, EX, EY, 0.31, 0.31), (-0.40, EX, EY, 0.26, 0.26), (-0.60, EX, EY, 0.31, 0.31),
             (-0.75, EX, EY, 0.26, 0.26), (-0.95, EX, EY, 0.31, 0.31), (-1.75, EX, EY, 0.31, 0.31),
             (-2.10, EX, EY, 0.29, 0.29)]

    def nmat(seg, f):
        if seg == 0:
            return dark
        if seg == 2:
            return rust
        if 4 <= seg <= 9:
            return metal if seg % 2 else dark
        if seg == 11:
            return soot
        return olive if f in (5, 6, 7) else sand
    s.loft(nsecs, POD12, nmat, half=False)
    s.decal(1, 1, 0.1, 0.9, 0.2, 0.6, worn)
    s.decal(10, 2, 0.0, 1.0, 0.2, 0.9, soot)
    s.decal(10, 0, 0.2, 0.8, 0.3, 0.7, worn)
    s.tube(EX, EY, 1.24, 1.23, 0.27, 0.0, dark, sides=12)             # Fan face
    s.tube(EX, EY, 1.24, 1.50, 0.09, 0.0, metal, sides=8)             # Spinner
    s.tube(EX, EY, -2.10, -2.45, 0.29, 0.25, metal, sides=12)         # Nozzle
    s.tube(EX, EY, -2.44, -2.44, 0.25, 0.17, dark, sides=12)          # Inner rim
    s.tube(EX, EY, -2.44, -2.18, 0.17, 0.0, engine, sides=12)         # Hot core
    # Pylons to the wings
    s.plate([(EX, 0.33, 0.60), (EX, 0.33, -1.20), (EX, 0.54, -1.10), (EX, 0.54, 0.45)], olive)
    s.plate([(EX, -0.25, 0.15), (EX, -0.25, -1.45), (EX, -0.45, -1.50), (EX, -0.45, 0.10)], olive)

    # Cannons on the lower wing tips: housing, cooling rings, barrel, flash hider
    GX, GY = 3.3, -0.80
    s.tube(GX, GY, -1.75, 0.05, 0.12, 0.11, olive, sides=8, capmat=dark)
    s.tube(GX, GY, -1.85, -1.75, 0.10, 0.12, dark, sides=8)
    for z in (-0.55, -0.25, 0.05):
        s.tube(GX, GY, z, z + 0.12, 0.135, 0.135, dark, sides=8)
    s.tube(GX, GY, 0.05, 1.90, 0.045, 0.045, metal, sides=6)
    s.tube(GX, GY, 1.85, 2.15, 0.075, 0.07, dark, sides=6, capmat=dark)
    s.tube(GX, GY, 0.10, 0.35, 0.07, 0.07, soot, sides=6)

    # Cannons on the upper wing tips too (four guns), lighter, with a red light at the back
    UX, UY = 2.95, 0.90
    s.tube(UX, UY, -1.05, 0.60, 0.10, 0.09, olive, sides=8, capmat=dark)
    s.tube(UX, UY, -1.15, -1.05, 0.07, 0.10, dark, sides=8)
    s.tube(UX, UY, -1.15, -1.22, 0.05, 0.0, red, sides=6)
    for z in (-0.35, -0.05):
        s.tube(UX, UY, z, z + 0.10, 0.115, 0.115, dark, sides=8)
    s.tube(UX, UY, 0.60, 2.05, 0.04, 0.04, metal, sides=6)
    s.tube(UX, UY, 2.00, 2.28, 0.065, 0.06, dark, sides=6, capmat=dark)
    s.tube(UX, UY, 0.62, 0.85, 0.06, 0.06, soot, sides=6)
    return s


# Output --------------------------------------------------------------------------------------------

def write_x(s, path):
    # DirectX text .x file: one frame with one mesh. The mirrored triangles are expanded, so the
    # file holds the whole ship. Material: faceColor = albedo, power = the material w of the game
    # (< 2 gloss, 2..10 light, >= 10 engine), specular and emissive only for other viewers.
    verts, index, faces = [], {}, []

    def vi(p):
        key = tuple(round(c, 4) + 0.0 for c in p)
        if key not in index:
            index[key] = len(verts)
            verts.append(key)
        return index[key]
    for P, m in triangles(s):
        faces.append(([vi(p) for p in P], m))
    normals = []
    for (a, b, c), m in faces:
        A, B, C = verts[a], verts[b], verts[c]
        u = [B[i] - A[i] for i in range(3)]
        v = [C[i] - A[i] for i in range(3)]
        n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        nl = math.sqrt(sum(x * x for x in n)) or 1
        normals.append([x / nl + 0.0 for x in n])
    n = s.name
    out = ["xof 0302txt 0032",
           "// %s, generated by DxSpaceGame_Ships.py. Forward +z, up +y, right +x." % n,
           "// Material power = DxSpaceGame material w: < 2 gloss, 2..10 light, >= 10 engine.",
           "",
           "Frame %s {" % n,
           " FrameTransformMatrix {",
           "  1.000000,0.000000,0.000000,0.000000,0.000000,1.000000,0.000000,0.000000,"
           "0.000000,0.000000,1.000000,0.000000,0.000000,0.000000,0.000000,1.000000;;",
           " }",
           " Mesh %sMesh {" % n,
           "  %u;" % len(verts)]
    out += ["  %.4f;%.4f;%.4f;%s" % (p[0], p[1], p[2], "," if i < len(verts) - 1 else ";")
            for i, p in enumerate(verts)]
    out.append("  %u;" % len(faces))
    out += ["  3;%u,%u,%u;%s" % (f[0][0], f[0][1], f[0][2], "," if i < len(faces) - 1 else ";")
            for i, f in enumerate(faces)]
    out += ["  MeshNormals {", "   %u;" % len(normals)]
    out += ["   %.4f;%.4f;%.4f;%s" % (v[0], v[1], v[2], "," if i < len(normals) - 1 else ";")
            for i, v in enumerate(normals)]
    out.append("   %u;" % len(faces))
    out += ["   3;%u,%u,%u;%s" % (i, i, i, "," if i < len(faces) - 1 else ";") for i in range(len(faces))]
    out += ["  }", "  MeshMaterialList {", "   %u;" % len(s.mats), "   %u;" % len(faces)]
    out += ["   %u%s" % (f[1], "," if i < len(faces) - 1 else ";") for i, f in enumerate(faces)]
    for r, g, b, w in s.mats:
        spec = 0.6 if w < 2 else 0.0
        emis = (r, g, b) if w >= 2 else (0.0, 0.0, 0.0)
        out += ["   Material {",
                "    %.4f;%.4f;%.4f;1.0000;;" % (r, g, b),
                "    %.4f;" % w,
                "    %.4f;%.4f;%.4f;;" % (spec, spec, spec),
                "    %.4f;%.4f;%.4f;;" % emis,
                "   }"]
    out += ["  }", " }", "}", ""]
    with open(path, "w", newline="\r\n") as f:
        f.write("\n".join(out))
    return len(verts), len(faces)


def triangles(s):
    for a, b, c, m in s.tris:
        P = [s.points[a], s.points[b], s.points[c]]
        yield P, m & 0x7F
        if m & MIRROR:
            yield [(-p[0], p[1], p[2]) for p in reversed(P)], m & 0x7F


def render(s, W, H, yaw, pitch, dist):
    zbuf = [1e9] * (W * H)
    img = bytearray(b"\x10\x10\x18" * (W * H))
    cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
    L = (0.5, 0.7, 0.5)
    ln = math.sqrt(sum(c * c for c in L))
    L = tuple(c / ln for c in L)

    def view(p):
        x, y, z = p
        x, z = x * cy - z * sy, x * sy + z * cy
        y, z = y * cp - z * sp, y * sp + z * cp
        return x, y, z + dist

    f = W * 0.9
    for P, m in triangles(s):
        V = [view(p) for p in P]
        a = [P[1][i] - P[0][i] for i in range(3)]
        b = [P[2][i] - P[0][i] for i in range(3)]
        n = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
        nl = math.sqrt(sum(c * c for c in n)) or 1
        n = tuple(c / nl for c in n)
        va = [V[1][i] - V[0][i] for i in range(3)]
        vb = [V[2][i] - V[0][i] for i in range(3)]
        vn = (va[1] * vb[2] - va[2] * vb[1], va[2] * vb[0] - va[0] * vb[2], va[0] * vb[1] - va[1] * vb[0])
        cen = [sum(v[i] for v in V) / 3 for i in range(3)]
        if sum(vn[i] * cen[i] for i in range(3)) > 0:         # Face the viewer
            n = tuple(-c for c in n)
        r, g, bl, w = s.mats[m]
        if w >= 10:
            col = (r, g, bl)
        elif w >= 2:
            col = (min(1, r * 1.2), min(1, g * 1.2), min(1, bl * 1.2))
        else:
            d = max(0.0, sum(n[i] * L[i] for i in range(3)))
            k = 0.25 + 0.85 * d
            col = (r * k, g * k, bl * k)
        S = [(W / 2 + v[0] * f / v[2], H / 2 - v[1] * f / v[2], v[2]) for v in V]
        x0 = max(0, int(min(p[0] for p in S)))
        x1 = min(W - 1, int(max(p[0] for p in S)) + 1)
        y0 = max(0, int(min(p[1] for p in S)))
        y1 = min(H - 1, int(max(p[1] for p in S)) + 1)
        area = (S[1][0] - S[0][0]) * (S[2][1] - S[0][1]) - (S[2][0] - S[0][0]) * (S[1][1] - S[0][1])
        if abs(area) < 1e-9:
            continue
        rgb = bytes(int(max(0, min(1, c)) ** (1 / 2.2) * 255) for c in col)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                px, py = x + 0.5, y + 0.5
                w0 = ((S[1][0] - px) * (S[2][1] - py) - (S[2][0] - px) * (S[1][1] - py)) / area
                w1 = ((S[2][0] - px) * (S[0][1] - py) - (S[0][0] - px) * (S[2][1] - py)) / area
                w2 = 1 - w0 - w1
                if w0 < 0 or w1 < 0 or w2 < 0:
                    continue
                z = w0 * S[0][2] + w1 * S[1][2] + w2 * S[2][2]
                i = y * W + x
                if z < zbuf[i]:
                    zbuf[i] = z
                    img[i * 3:i * 3 + 3] = rgb
    return img


def write_png(path, W, H, rgb):
    raw = b"".join(b"\x00" + bytes(rgb[y * W * 3:(y + 1) * W * 3]) for y in range(H))

    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def preview(ships, path):
    W, H = 300, 220
    views = [(2.5, -0.45), (math.pi / 2, 0.0), (math.pi, -1.5), (3.6, 0.35)]
    big = bytearray(W * len(views) * H * len(ships) * 3)
    BW = W * len(views)
    for r, s in enumerate(ships):
        size = max(max(abs(c) for c in p) for p in s.points)
        for c, (yaw, pitch) in enumerate(views):
            img = render(s, W, H, yaw, pitch, size * 2.6)
            for y in range(H):
                o = ((r * H + y) * BW + c * W) * 3
                big[o:o + W * 3] = img[y * W * 3:(y + 1) * W * 3]
    write_png(path, BW, H * len(ships), big)


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    ships = [kestrel(), raider(), bastion(), merlin()]
    for s in ships:
        if len(s.points) > 65535:
            raise SystemExit(s.name + ": too many points")
    res = os.path.join(here, "..", "..", "..", "..", "..", "Resources", "X")   # From DxSpaceGame\Res
    for s, file in zip(ships, ("Kestrel.x", "VorrRaider.x", "VorrBastion.x", "Merlin.x")):
        nv, nf = write_x(s, os.path.join(res, file))
        print("%-14s %5u vertices %5u triangles" % (file, nv, nf))
    if len(sys.argv) > 1:
        preview(ships, sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "Ships.png"))
