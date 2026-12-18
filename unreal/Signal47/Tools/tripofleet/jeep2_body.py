"""Jeep 2, milestone 2 (first pass): exterior body, wheels, roll bar and rack to Tom's four-view.

Blender 5.2 headless:  blender -b --factory-startup -P jeep2_body.py -- [--render tag] [--no-export]
Builds the cab from jeep2_cab.py too, so the saved jeep2-full.blend is the complete truck.
The cab anchors stay where S47Truck.cpp has them. Wheel hubs keep the drive code's length
positions and rolling radius; only their X becomes symmetric (see anchors-body.json).
Invented design, no real brands. Output is private (never Git).
"""
from pathlib import Path
import argparse
import json
import math
import sys

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector
from mathutils.geometry import tessellate_polygon

sys.path.insert(0, str(Path(__file__).resolve().parent))
import jeep2_cab as K
from jeep2_cab import Part, bar, box, cyl, lathe, plate, quad, rivet, rrect, tube, weld, PREFIX

LEGACY = '--legacy-axles' in sys.argv    # keep the drive code's 2.61 m wheelbase (long bonnet, not the four-view)
HUB_Y = {'F': 1.364 if LEGACY else .95, 'R': -1.249}   # four-view: 2.2 m wheelbase; rear axle line unchanged
HUB_X, HUB_Z, TYRE_R = .75, .445, .445
SIDE_X = .825                           # outer face of the tub sides
# r15 (JEEP2-ROUND2, HalfLength 2.12 against the spare's 2.22): the tail 10 cm shorter (the four-view's rear overhang is .62 m, r14 had
# .68), the spare tight on the gate and its clamp inside the tyre: the truck's farthest point is now within the game's 2.12
TAIL_Y0 = -1.93                         # r14's tail: reference origin offset for SPARE_PIVOT
NOSE_Y, TAIL_Y = HUB_Y['F'] + .66, -1.805
BELT_Z = 1.33
FY, RY = HUB_Y['F'], HUB_Y['R']
Y0, ROLL = .455, .028                   # bonnet: from the cowl to the rolled front edge
# r15 (JEEP2-ROUND2: bonnet and cowl too high, the bonnet level with the fender tops): the four-view's bonnet is 1.38 m at the screen and
# 1.29 at the nose; r14's ran 1.445 down to 1.22 with a 10 cm rolled shoulder. Now 1.385 to 1.285, the wing tops flat out to the
# side with a 3.5 cm roll, and the scuttle level with the bonnet's back edge (SCUTTLE)
HOOD0, HOOD_FALL, SHOULDER = 1.385, .10, .035
SCUTTLE = HOOD0 + .008
Y1 = NOSE_Y - ROLL
ARCH_Z = .965                            # flat top of the wheel openings, clearing the tyres (four-view)
REAR_ARCH = .47                          # rear opening's back foot .47 behind the hub, matching the four-view overhang
GRILLE_Z = .985
DOOR = [(.30, HOOD0 - SHOULDER + .004), (.176, 1.03), (.10, .78), (-.92, .78), (-1.10, BELT_Z)]   # r15: the door's front corner at the wing top
WHEELS = {'FL': (-1, 'F'), 'FR': (1, 'F'), 'RL': (-1, 'R'), 'RR': (1, 'R')}
SPARE = Vector((.245, -1.965, 1.205))    # r16b: raised +5 cm & centered +8.5 cm to clear bumper, right taillight & rack bar, <= 2.12 m
SPARE_PIVOT = Vector((.33, TAIL_Y0 - .145, 1.13))   # keeps S47TripoFleet.cpp pivot unchanged (-2.075)
FLIP = Matrix.Rotation(math.pi, 4, 'Z')
# r9 (Tom, 18 November: "de ekstra lysene skal være modellert og kun settes på når de blir kjøpt"): the lamps the station can buy
AUX = {'RoofBar': [(x, -1.165, 2.246) for x in (-.42, -.14, .14, .42)], 'DrivingLamps': [(x, NOSE_Y + .135, .890) for x in (-.34, .34)]}
AUX_R = {'RoofBar': .095, 'DrivingLamps': .075}
POSTS = (-1.44, -1.605, TAIL_Y + .035)   # rack side posts evenly spaced to the tailgate rail (clear of spare)


def fillet(pts, r, n=6):
    """Round the inner corners of an open (y, z) polyline with arcs of radius r."""
    out = [pts[0]]
    for A, P, B in zip(pts, pts[1:], pts[2:]):
        A, P, B = Vector(A), Vector(P), Vector(B); d1, d2 = (A - P).normalized(), (B - P).normalized()
        half = d1.angle(d2) / 2; t = r / math.tan(half); C = P + (d1 + d2).normalized() * r / math.sin(half)
        a1 = math.atan2(*reversed((P + d1 * t - C)[:])); a2 = math.atan2(*reversed((P + d2 * t - C)[:]))
        da = (a2 - a1 + math.pi) % (2 * math.pi) - math.pi
        out += [(C.x + r * math.cos(a1 + da * k / n), C.y + r * math.sin(a1 + da * k / n)) for k in range(n + 1)]
    return out + [pts[-1]]


def arch(c, front, rear, zf, zr):
    """Wheel opening from the front foot over the flat top to the rear foot: rounded corners matching the four-view."""
    return fillet([(c + front, zf), (c + .43, ARCH_Z), (c - .43, ARCH_Z), (c - rear, zr)], .15, 8)


def hood_h(y):
    return HOOD0 - HOOD_FALL * (min(y, Y1) - Y0) / (Y1 - Y0)   # r15: lower at the screen, higher at the nose (the four-view)


def hood_fade(y):
    """0 at the cowl and at the nose, 1 along the middle: the stamped ribs run out before the edges."""
    t = (min(y, Y1) - Y0) / (Y1 - Y0); f = max(0., min(1., t / .10, (1 - t) / .14)); return f * f * (3 - 2 * f)


def hood_rows():
    """(y, drop) stations of the bonnet from the cowl to the rolled front edge."""
    rows = [(Y0 + (Y1 - Y0) * k / 28, 0.) for k in range(29)]
    return rows + [(Y1 + ROLL * math.sin(math.radians(a)), ROLL * (1 - math.cos(math.radians(a)))) for a in (45, 90)]


def hood_profile(y):
    """Half cross-section (x, dz): centre crease, raised centre panel, flat wing top and a rounded shoulder into the side."""
    w = .50 - .13 * (min(y, Y1) - Y0) / (Y1 - Y0); f = hood_fade(y); c = .30 * w + .05; r = .009 * f
    return [(0, .015 + .007 * f), (.016, .008), (c - .036, .008), (c - .029, .008 + .5 * r), (c - .022, .008 + r),
            (c + .022, .008 + r), (c + .029, .008 + .5 * r), (c + .036, .008),
            (w, .006), (w + .03, .002), (.66, 0.), (.74, -.002), (.785, -.007), (.806, -.014), (.818, -.023), (SIDE_X, -SHOULDER)]


def hood_dz(x, y):
    P = hood_profile(y); x = abs(x)
    for (x0, z0), (x1, z1) in zip(P, P[1:]):
        if x0 <= x <= x1 and x1 > x0: return z0 + (z1 - z0) * (x - x0) / (x1 - x0)
    return P[-1][1]


def seam(b, pts, r=.0018):
    """A panel gap: a fine dark shutline half sunk in the skin (bakes into the body's maps)."""
    tube(b, pts, r, 5, 'Rubber', wear=0.)


def lens(dst, w, half, mat, M, dome=.008, flutes=12, amp=.0016, nz=4, nx=0):
    """Fluted lamp glass in local XZ, bulging along -Y: vertical prism flutes over a shallow dome. half(x) = half height at x."""
    bm = K.nbm(); nx = nx or flutes * 4; cols = []
    for i in range(nx + 1):
        x = -w / 2 + w * i / nx; h = max(half(x), .0015)
        ridge = amp * (.5 - .5 * math.cos(2 * math.pi * flutes * i / nx))
        cols.append([bm.verts.new((x, -(dome * (1 - (2 * x / w) ** 2) * (1 - .7 * (2 * k / nz - 1) ** 2) + ridge), -h + 2 * h * k / nz)) for k in range(nz + 1)])
    for A, B in zip(cols, cols[1:]):
        for k in range(nz): bm.faces.new((A[k], B[k], B[k + 1], A[k + 1]))
    K.put(dst, bm, mat, M, 0.)


def headlamp(b, c):
    """Rectangular sealed beam (200 x 142 mm), seated proud of the nose skin so HeadLens has zero skin intersection."""
    c = Vector(c)
    plate(b, rrect(.212, .156, .02), c + Vector((0, .008, 0)), .016, 'Chrome', .003, rot=Euler((0, 0, math.pi)), inner=rrect(.190, .134, .012), back=False)
    for px, pz in ((-.101, .05), (.101, -.05), (-.101, -.05), (.101, .05)): rivet(b, c + Vector((px, .008, pz)), (0, 1, 0), .003, 'Steel')
    lens(b, .192, lambda x: .068, 'HeadLens', Matrix.Translation(c) @ FLIP, dome=-.017, flutes=1, amp=0., nz=8, nx=16)
    lathe(b, [(.007, 0), (.007, .009), (.005, .013), (0, .014)], c + Vector((0, -.017, 0)), (0, 1, 0), 12, 'HeadLens', wear=0.)
    lens(b, .190, lambda x: .067, 'LampGlass', Matrix.Translation(c + Vector((0, .004, 0))) @ FLIP, dome=.010, flutes=9, amp=.0012)
    for px, pz in ((-.07, .045), (.07, .045), (0, -.05)):
        lathe(b, [(.005, 0), (.005, .005), (.003, .007), (0, .007)], c + Vector((px, .007, pz)), (0, 1, 0), 8, 'LampGlass', wear=0.)


def round_lamp(p, c, r, tilt=0., stud=.016, shell='Grille'):
    """Round auxiliary lamp in a steel yoke: black bucket with a rubber boot, chrome rim, reflector and bulb (the AuxLens slot,
    lit by the game), clear fluted glass. Aimed along +Y and a little down. Returns the foot of its stud."""
    c = Vector(c); M = Matrix.Translation(c) @ FLIP @ Matrix.Rotation(tilt, 4, 'X'); L = M @ Matrix.Rotation(math.pi / 2, 4, 'X')
    lathe(p, [(0, -1.0 * r), (.45 * r, -.97 * r), (.82 * r, -.72 * r), (r, -.28 * r), (r + .004, 0)], None, None, 24, shell, wear=.5, M=L)
    lathe(p, [(r + .004, 0), (r + .010, .003), (r + .010, .014), (r + .003, .019), (r - .008, .019), (r - .010, .008)], None, None, 24, 'Chrome', wear=.4, M=L)
    R = r - .009
    lens(p, 2 * R, lambda x: math.sqrt(max(R * R - x * x, 0.)), 'AuxLens', M @ Matrix.Translation((0, -.004, 0)), dome=-.42 * r, flutes=1, amp=0., nz=8, nx=16)
    lathe(p, [(.0075, 0), (.0075, .014), (.005, .019), (0, .020)], None, None, 10, 'AuxLens', wear=0., M=L @ Matrix.Translation((0, 0, -.42 * r + .004)))
    lens(p, 2 * R, lambda x: math.sqrt(max(R * R - x * x, 0.)), 'LampGlass', M @ Matrix.Translation((0, -.010, 0)), dome=.012, flutes=7, amp=.0008)
    lathe(p, [(.020, 0), (.020, .016), (.012, .030), (.006, .034), (0, .034)], None, None, 10, 'Rubber', wear=.3, M=L @ Matrix.Rotation(math.pi, 4, 'X') @ Matrix.Translation((0, 0, .97 * r)))   # rubber boot
    foot = c + Vector((0, -.25 * r, -r - .010 - stud)); w = r + .016
    yoke = [(-w, -.25 * r, 0), (-w, -.25 * r, -.55 * r), (-.55 * w, -.25 * r, -r - .010), (.55 * w, -.25 * r, -r - .010), (w, -.25 * r, -.55 * r), (w, -.25 * r, 0)]
    tube(p, [c + Vector(q) for q in yoke], .0075, 6, 'Steel', wear=.6)
    for sx in (-1, 1): lathe(p, [(.013, 0), (.013, .008), (.007, .011), (0, .011)], c + Vector((sx * (w + .006), -.25 * r, 0)), (sx, 0, 0), 6, 'Steel', wear=.7)   # pivot bolts
    cyl(p, foot, foot + Vector((0, 0, stud + .004)), .011, 8, 'Steel')
    lathe(p, [(.020, 0), (.020, .009), (.012, .011)], foot, (0, 0, 1), 6, 'Steel', wear=.7)       # lock nut
    return foot


def build_extras():
    """The lamps money can buy, each a part of its own: the game shows a part only when it is owned (S47TripoFleet.cpp InstallJeep2)."""
    rb = Part(PREFIX + 'RoofBar'); hz = 2.07; top = hz + .038                 # the roll hoop's flat top
    box(rb, (0, -1.19, top + .0095), (1.14, .062, .019), 'BarGrey', .003, wear=.6)
    for x in (-.53, .53):                                                      # split clamps round the hoop, two bolts each
        box(rb, (x, -1.19, hz), (.06, .112, .104), 'BarGrey', .006, wear=.6)
        for dy in (-.04, .04): lathe(rb, [(.011, 0), (.011, .009), (0, .009)], (x, -1.19 + dy, hz + .052), (0, 0, 1), 6, 'Steel', wear=.7)
    for c in AUX['RoofBar']: round_lamp(rb, c, AUX_R['RoofBar'], math.radians(4), shell='Chrome')
    wire = [(x, -1.226, top + .010) for x in (-.42, -.14, .14, .42, .57)] + [(.66, -1.232, hz - .02), (.735, -1.232, hz - .16), (.735, -1.232, BELT_Z + .02)]
    tube(rb, wire, .005, 5, 'Rubber')
    for c in AUX['RoofBar']: tube(rb, [Vector(c) + Vector((0, -.118, .0)), Vector(c) + Vector((0, -.10, -.07)), (c[0], -1.226, top + .012)], .004, 5, 'Rubber')
    for x, z in ((.735, 1.75), (.735, 1.50)): box(rb, (x, -1.21, z), (.085, .05, .010), 'DashBlack', .002)   # cable ties round the leg
    dl = Part(PREFIX + 'DrivingLamps')
    for c in AUX['DrivingLamps']:
        foot = round_lamp(dl, c, AUX_R['DrivingLamps'], math.radians(2))
        box(dl, (c[0], NOSE_Y + .100, (foot.z + .730) / 2), (.042, .042, max(.01, foot.z - .730)), 'Steel', .002)
        box(dl, (c[0], NOSE_Y + .100, .733), (.09, .09, .006), 'Steel', .001)     # plate bolted to the bumper's top flange
        for dx in (-.03, .03): rivet(dl, (c[0] + dx, NOSE_Y + .075, .736), (0, 0, 1), .006, 'Steel')
        tube(dl, [Vector(c) + Vector((0, -.10, 0)), Vector(c) + Vector((0, -.115, -.05)), (c[0] * .9, NOSE_Y + .05, .80), (c[0] * .8, NOSE_Y + .01, .79)], .0045, 5, 'Rubber')


def build_bonnet(b):
    bm = K.nbm(); rings = []
    for y, drop in hood_rows():
        half = hood_profile(y); h = hood_h(y) - drop
        rings.append([bm.verts.new((x, y, h + dz)) for x, dz in [(-x, dz) for x, dz in reversed(half[1:])] + half])
    rings.append([bm.verts.new((v.co.x, NOSE_Y, .64)) for v in rings[-1]])      # the flat nose face under the roll
    for A, B in zip(rings, rings[1:]):
        for j in range(len(A) - 1): bm.faces.new((A[j], A[j + 1], B[j + 1], B[j]))
    lay = bm.faces.layers.float['wearf']
    bm.normal_update()
    for f in bm.faces: f[lay] = .62 if .2 < abs(f.normal.x) < .9 and f.calc_center_median().y < Y1 and abs(f.calc_center_median().x) < .5 else .3   # rib and crease flanks chip first
    K.put(b, bm, 'Cream')


def side_plate(b, outline, side, thick=.03):
    """One flat tub side from a concave (y, z) outline, with its edge walls and an inner face."""
    bm = K.nbm(); n = len(outline)
    F = [bm.verts.new((side * SIDE_X, y, z)) for y, z in outline]; B = [bm.verts.new((side * (SIDE_X - thick), y, z)) for y, z in outline]
    for i, j, k in tessellate_polygon([[Vector((0, y, z)) for y, z in outline]]):
        bm.faces.new((F[i], F[j], F[k])); bm.faces.new((B[k], B[j], B[i]))
    lay = bm.faces.layers.float['wearf']
    for i in range(n): bm.faces.new((F[i], F[(i + 1) % n], B[(i + 1) % n], B[i]))[lay] = .7
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    K.put(b, bm, 'Cream')


def flare(b, path, side, centre):
    """Taut 1980s pressed-metal arch lip (11.5 mm proud, 23 mm wide), tapering cleanly at the lower feet."""
    section = [(-.014, 0), (.0095, 0), (.0115, .0025), (.0115, .016), (.0095, .021), (.003, .023), (-.014, .023)]
    bm = K.nbm(); rings = []; n = len(path)
    for i, (y, z) in enumerate(path):
        (ya, za), (yb, zb) = path[max(i - 1, 0)], path[min(i + 1, n - 1)]; L = math.hypot(yb - ya, zb - za)
        ny, nz = -(zb - za) / L, (yb - ya) / L
        if ny * (y - centre[0]) + nz * (z - centre[1]) < 0: ny, nz = -ny, -nz
        taper = min(1., i / 1.5, (n - 1 - i) / 1.5)
        rings.append([bm.verts.new((side * (SIDE_X + (dx * taper if dx > 0 else dx)), y + ny * dn, z + nz * dn)) for dx, dn in section])
    m = len(section); lay = bm.faces.layers.float['wearf']
    for A, B in zip(rings, rings[1:]):
        for k in range(m): bm.faces.new((A[k], A[(k + 1) % m], B[(k + 1) % m], B[k]))[lay] = .5
    bm.faces.new(rings[0]); bm.faces.new(list(reversed(rings[-1])))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    K.put(b, bm, 'Cream')


def rear_wheelhouse(b, side):
    """Closed rear wheelhouse forward of the cargo bulkhead (x in 0.58..0.80, >=22 mm radial & >=29 mm lateral tire clearance)."""
    bm = K.nbm(); x0, x1 = side * .580, side * .798
    R_in, R_out, z_floor = .482, .496, .580
    a0 = math.atan2(z_floor - HUB_Z, -.78 - RY)
    a1 = math.atan2(.940 - HUB_Z, -1.14 - RY)
    steps = 12
    inner_pts = [(RY + R_in * math.cos(a0 + (a1 - a0) * i / steps), HUB_Z + R_in * math.sin(a0 + (a1 - a0) * i / steps)) for i in range(steps + 1)]
    outer_pts = [(RY + R_out * math.cos(a0 + (a1 - a0) * i / steps), HUB_Z + R_out * math.sin(a0 + (a1 - a0) * i / steps)) for i in range(steps + 1)]
    # arched hood from x0 to x1
    ring_in_a = [bm.verts.new((x0, y, z)) for y, z in inner_pts]
    ring_in_b = [bm.verts.new((x1, y, z)) for y, z in inner_pts]
    ring_out_a = [bm.verts.new((x0, y, z)) for y, z in outer_pts]
    ring_out_b = [bm.verts.new((x1, y, z)) for y, z in outer_pts]
    for i in range(steps):
        bm.faces.new((ring_out_a[i], ring_out_a[i + 1], ring_out_b[i + 1], ring_out_b[i]))
        bm.faces.new((ring_in_b[i], ring_in_b[i + 1], ring_in_a[i + 1], ring_in_a[i]))
    bm.faces.new((ring_in_a[0], ring_in_b[0], ring_out_b[0], ring_out_a[0]))
    bm.faces.new((ring_out_a[-1], ring_out_b[-1], ring_in_b[-1], ring_in_a[-1]))
    # vertical inner side wall sealing x0 down to z_floor behind the wheelhouse arch
    wall = [bm.verts.new((x0, -1.15, z_floor)), bm.verts.new((x0, -1.15, inner_pts[-1][1]))] + list(reversed(ring_in_a))
    bm.faces.new(wall)
    for i in range(steps):
        bm.faces.new((ring_in_a[i], ring_in_a[i + 1], ring_out_a[i + 1], ring_out_a[i]))
        bm.faces.new((ring_out_b[i], ring_out_b[i + 1], ring_in_b[i + 1], ring_in_b[i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    K.put(b, bm, 'Cream', wear=.45)


def block(part, c, s, a, mat='Tyre', taper=.8, yaw=0.):
    """Tread block: local Y is radial; the outer face is a little smaller than the foot. yaw turns it on the tread."""
    bm = K.nbm(); bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co.x *= s[0] * (taper if v.co.y > 0 else 1); v.co.z *= s[2] * (taper if v.co.y > 0 else 1); v.co.y *= s[1]
    K.put(part, bm, mat, Matrix.Translation(c) @ Euler((a, 0, 0)).to_matrix().to_4x4() @ Matrix.Rotation(yaw, 4, 'Y'), .3)


def wheel(part, M):
    """Road wheel about local X, outer face +X, hub at the origin. White steel rim with round holes; all-terrain tyre with a
    rounded sidewall, a rim guard and five rows of small staggered blocks (r9: the coarse blocks read as a toy)."""
    R = TYRE_R; C = R - .013
    side = [(.25, .105), (.262, .119), (.285, .128), (.292, .135), (.305, .137), (.312, .132), (.326, .1335), (.329, .1385), (.337, .1385), (.340, .1345),
            (.358, .1355), (.361, .1405), (.369, .1400), (.372, .1345), (.385, .132), (.412, .121), (C - .006, .104)]   # r12: two moulded rings, no lettering
    lathe(part, [(r, -h) for r, h in side] + [(C, -.088), (C, .088)] + list(reversed(side)), (0, 0, 0), (1, 0, 0), 64, 'Tyre', wear=.2)
    N = 30                                # r12: a real pitch: skewed centre chevrons, skewed intermediates, long and short shoulder lugs wrapping the edge
    for i in range(N):
        a = 2 * math.pi * i / N; a2 = a + math.pi / N; rr = C + .004; ring = lambda q, r: (r * math.cos(q), r * math.sin(q))
        for sx in (-1, 1):
            q = a if sx > 0 else a2; q2 = a2 if sx > 0 else a
            block(part, (sx * .020, *ring(q, rr)), (.036, .014, .058), q, taper=.80, yaw=sx * .42)
            block(part, (sx * .060, *ring(q2, rr)), (.030, .014, .050), q2, taper=.80, yaw=-sx * .42)
            long = (i + (sx > 0)) % 2 == 0
            block(part, (sx * .097, *ring(q, rr - .002)), (.036, .016, .074 if long else .050), q, taper=.82, yaw=sx * .12)
            block(part, (sx * .1215, *ring(q, C - (.020 if long else .012))), (.016, .052 if long else .030, .072 if long else .046), q, taper=.86)
    lathe(part, [(.25, .108), (.262, .112), (.266, .122), (.262, .130), (.254, .131), (.250, .122), (.246, .10), (.232, .075), (.212, .058), (.20, .054), (.09, .062), (.08, .07), (.062, .07), (.056, .058)], (0, 0, 0), (1, 0, 0), 48, 'RimWhite', wear=.3)
    lathe(part, [(.056, .058), (.054, .066), (.050, .070), (.046, .094), (.040, .100), (.024, .101), (.022, .108), (0, .109)], (0, 0, 0), (1, 0, 0), 16, 'BarGrey', wear=.6)   # hub with its grease cap
    lathe(part, [(0, -.06), (.25, -.11)], (0, 0, 0), (1, 0, 0), 16, 'DashBlack')
    for i in range(8):                                                    # the rim's ring of eight round openings, dark insets
        a = 2 * math.pi * (i + .5) / 8
        lathe(part, [(.027, 0), (.024, .003), (0, .003)], (.0575, .155 * math.cos(a), .155 * math.sin(a)), (1, 0, 0), 18, 'DashBlack', wear=0.)
    for i in range(5):
        a = 2 * math.pi * i / 5
        lathe(part, [(.015, 0), (.015, .012), (.009, .019), (0, .019)], (.0625, .108 * math.cos(a), .108 * math.sin(a)), (1, 0, 0), 6, 'Steel', wear=.4)
    lathe(part, [(.004, 0), (.004, .03), (0, .031)], (.085, .228, 0), (.7, -.7, 0), 6, 'Rubber', wear=.2)     # valve stem
    bmesh.ops.transform(part.bm, matrix=M, verts=part.bm.verts)


def build_wheels():
    for name, (side, end) in WHEELS.items():
        hub = Vector((side * HUB_X, HUB_Y[end], HUB_Z)); p = Part(PREFIX + 'Wheel' + name, hub)
        wheel(p, Matrix.Translation(hub) @ (Matrix.Rotation(math.pi, 4, 'Z') if side < 0 else Matrix.Identity(4)))
    p = Part(PREFIX + 'SpareWheel', SPARE_PIVOT)   # r15: geometry at SPARE, origin where the game places the part (no code change needed)
    wheel(p, Matrix.Translation(SPARE) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))


def bolt(b, p, n, r=.017):
    lathe(b, [(r * 1.7, 0), (r * 1.7, .004), (r, .005), (r, .013), (r * .7, .017), (0, .017)], p, n, 8, 'Grille', wear=.6)


def bumper(b, y, out, z=.675):
    """Pressed steel channel matching the tyre track width with bevelled ends (four-view)."""
    box(b, (0, y + out * .028, z), (1.78, .010, .11), 'Steel', .006)
    for dz in (-.050, .050): box(b, (0, y, z + dz), (1.78, .064, .010), 'Steel', .006)


def build_body():
    b = K.build_shell(provisional=False, nose=NOSE_Y - .02, tilt=-5.5, bonnet=False, scuttle=SCUTTLE, scuttle_back=Y0)
    del Part.all[b.name]; b.name = PREFIX + 'Body'; Part.all[b.name] = b
    build_bonnet(b)
    box(b, (0, (Y0 + NOSE_Y) / 2 - .05, 1.06), (1.50, NOSE_Y - Y0 - .14, .30), 'DashBlack', 0)      # engine bay filler under the bonnet skin
    slope = Euler((-math.atan(HOOD_FALL / (Y1 - Y0)), 0, 0)); Rw = K.WS.to_3x3(); out = Rw @ Vector((0, 1, 0))
    for x in (-.48, .48):                                                                            # bonnet hinges: barrel, two leaves, bolts
        z = hood_h(.50) + hood_dz(x, .50)                                                            # r15: both leaves flat (the scuttle is level now)
        cyl(b, (x - .052, .458, z + .009), (x + .052, .458, z + .009), .009, 8, 'Steel', .001)
        box(b, (x, .490, z + .0045), (.09, .055, .005), 'Steel', .0015, rot=slope); box(b, (x, .428, SCUTTLE + .0025), (.09, .050, .005), 'Steel', .0015)
        for dx in (-.03, .03): rivet(b, (x + dx, .498, z + .0058), (0, 0, 1), .0055, 'Steel'); rivet(b, (x + dx, .420, SCUTTLE + .005), (0, 0, 1), .0055, 'Steel')
    for x in (-.37, .37): box(b, (x, .440, SCUTTLE + .006), (.030, .022, .012), 'Plastic', .003, wear=.6)       # washer jets on the scuttle
    for x in (-.50, .50):                                                                            # r15: screen hinges at the foot of its rail
        cyl(b, K.WS @ Vector((x - .042, .027, -.088)), K.WS @ Vector((x + .042, .027, -.088)), .009, 8, 'Steel', .001)
        box(b, K.WS @ Vector((x, .0195, -.066)), (.078, .004, .036), 'Steel', .0015, rot=Rw); box(b, (x, .404, SCUTTLE + .0025), (.078, .036, .005), 'Steel', .0015)
        for dx in (-.025, .025): rivet(b, K.WS @ Vector((x + dx, .0215, -.060)), out, .005, 'Steel'); rivet(b, (x + dx, .410, SCUTTLE + .005), (0, 0, 1), .005, 'Steel')
    for x in (-.62, .62):                                                                            # over-centre clamps holding the screen to the dash, inside
        box(b, K.WS @ Vector((x, -.017, .0)), (.042, .010, .036), 'Steel', .002, rot=Rw)
        tube(b, [K.WS @ Vector((x, -.024, .006)), (x, .287, 1.487), (x, .266, 1.476)], .0038, 6, 'Steel')
        box(b, (x, .266, 1.4725), (.042, .05, .005), 'Steel', .0015); box(b, K.WS @ Vector((x, -.034, .030)), (.020, .010, .062), 'Plastic', .003, rot=Rw, wear=.7)
    for x in (-.39, .18):   # r15: each wiper spindle comes out of the screen's lower rail, at the wiper's own pivot (S47TripoFleet.cpp WiperL/R)
        lathe(b, [(.023, 0), (.023, .004), (.015, .007), (.015, .013), (.011, .015)], K.WS @ Vector((x, .018, -.05)), out, 12, 'Chrome', wear=.5)
        lathe(b, [(.030, 0), (.028, .003), (.023, .004)], K.WS @ Vector((x, .0175, -.05)), out, 12, 'Rubber', wear=.4)
    arches = {'F': arch(FY, .51, .51, .62, .56), 'R': arch(RY, .49, REAR_ARCH, .56, .62)}
    shoulder = [(y, hood_h(y) - drop - SHOULDER) for y, drop in hood_rows()]
    outline = ([(NOSE_Y, .62)] + arches['F'] + arches['R'] + [(TAIL_Y + .07, .62), (TAIL_Y, .66), (TAIL_Y, BELT_Z)] + list(reversed(DOOR)) + [(.40, DOOR[0][1])] + shoulder)
    # tub sides: one flat panel each with the wheel openings and the door cut-out, slim pressed arch lips (four-view)
    for side in (-1, 1):
        Y = Vector((-side, 0, 0)); X = Y.cross(Vector((0, 0, 1))); M = Matrix((X, Y, Vector((0, 0, 1)))).transposed().to_4x4()
        side_plate(b, outline, side)
        for end, c in (('F', FY), ('R', RY)):
            flare(b, arches[end], side, (c, HUB_Z))
            for y, z in arches[end][4:-4:4]: rivet(b, (side * (SIDE_X + .0115), y, z + .011 if z > ARCH_Z - .02 else z), (side, 0, 0), .0026, 'Steel')
        tube(b, [(side * (SIDE_X - .015), y, z + .012) for y, z in DOOR + [(TAIL_Y, BELT_Z)]], .016, 8, 'Cream')          # door and belt rail
        quad(b, None, .52, .145, 'Decal', (0, 0, 1, 1), M=Matrix.Translation((side * (SIDE_X + .0008), -1.39, 1.208)) @ M)
        box(b, (side * (SIDE_X + .007), NOSE_Y - .08, 1.07), (.020, .10, .044), 'Amber', .003)                               # front side marker (visible from front edge & side)
        box(b, (side * (SIDE_X + .002), NOSE_Y - .08, 1.07), (.014, .112, .054), 'Grille', .002)
        box(b, (side * (SIDE_X + .004), TAIL_Y + .08, 1.09), (.012, .10, .045), 'TailRed', .003)                             # rear side marker, clear of filler
        box(b, (side * .615, -1.445, .970), (.37, .61, .07), 'Cream', .015, 2)                                                # rear wheel housing behind bulkhead (>=30 mm over tire)
        rear_wheelhouse(b, side)                                                                                               # enclosed curved arch behind seats (>=22 mm tire clearance)
        box(b, (side * .62, FY, .99), (.36, 1.06, .08), 'DashBlack', .02, 2)                                                 # front inner wing
        # door-hinge mirror on the existing live-mirror anchor
        c = Vector((-.876064, .121253, 1.665) if side < 0 else (.864905, .125946, 1.665)); n = Vector((.2749, -.9615, 0) if side < 0 else (-.495, -.869, 0)).normalized()
        Ym = -n; Xm = Ym.cross(Vector((0, 0, 1))).normalized(); Zm = Xm.cross(Ym); R = Matrix((Xm, Ym, Zm)).transposed().to_4x4()
        plate(b, rrect(.165, .225, .02), None, .028, 'Plastic', .005, M=Matrix.Translation(c + n * .004) @ R)
        quad(b, None, .140, .198, 'MirrorL' if side < 0 else 'MirrorR', M=Matrix.Translation(c + n * .0046) @ R)
        tube(b, [c - n * .026, (side * .86, .24, 1.56), (side * .79, .30, 1.50)], .009, 8, 'Steel')
        box(b, (side * .775, .34, 1.50), (.03, .07, .06), 'Steel', .004)                       # screen hinge
        lathe(b, [(.012, 0), (.012, .012), (.030, .014), (.030, .028), (.024, .034), (0, .034)], (side * .79, .34, 1.50), (side, 0, 0), 10, 'Plastic', wear=.6)   # its hand knob
        # boxed sill with ribbed step plate tucked well inside the flat sill floor (x <= 0.811) and clear of the rising rear door curve
        box(b, (side * (SIDE_X - .055), -.36, .7095), (.050, .78, .20), 'Cream', .008, 2)
        box(b, (side * (SIDE_X - .045), -.36, .812), (.062, .76, .005), 'Steel', .0015, wear=.9)
        for i in range(19): box(b, (side * (SIDE_X - .045), -.72 + i * .040, .816), (.042, .012, .004), 'Steel', 0, rot=Euler((0, 0, side * math.radians(32))), wear=1.)
        for y in (-.72, -.36, .00): rivet(b, (side * (SIDE_X - .045), y, .8145), (0, 0, 1), .0048, 'Steel')
        ox = side * SIDE_X; n = (side, 0, 0)
        gy = TAIL_Y + .065
        tube(b, [(ox, gy, 1.00), (ox + side * .042, gy, .985), (ox + side * .042, gy, .875), (ox, gy, .86)], .0085, 7, 'Steel')
        for z in (1.00, .86): lathe(b, [(.017, 0), (.017, .004), (.011, .006)], (ox, gy, z), n, 8, 'Steel', wear=.7)
        # r9 realism pass: panel gaps, bonnet catch, mud flap, drum and damper
        sx = side * (SIDE_X + .0006)
        seam(b, [(side * .72, y, hood_h(y) + hood_dz(.72, y) + .001) for y in [Y0 + .012 + (Y1 - Y0 - .03) * k / 8 for k in range(9)]])     # bonnet to wing
        seam(b, [(sx, y, hood_h(y) - SHOULDER - .045) for y in [Y0 + .02 + (Y1 - Y0 - .05) * k / 6 for k in range(7)]])                      # wing to body side
        seam(b, [(sx, .365, DOOR[0][1] - .012), (sx, .365, .60)])                                                                           # wing to scuttle
        z0 = hood_h(1.22) - SHOULDER - .045
        box(b, (side * (SIDE_X + .006), 1.22, z0), (.010, .026, .085), 'Rubber', .003)                 # rubber bonnet catch
        box(b, (side * (SIDE_X + .005), 1.22, z0 + .042), (.012, .040, .014), 'Steel', .002)
        box(b, (side * (SIDE_X + .005), 1.22, z0 - .047), (.012, .040, .020), 'Steel', .002)
        box(b, (side * .76, RY - REAR_ARCH - .015, .47), (.26, .010, .30), 'Rubber', .003, rot=Euler((math.radians(-6), 0, 0)), wear=.6)   # mud flap
        box(b, (side * .76, RY - REAR_ARCH, .625), (.26, .016, .022), 'Steel', .002)
        for hy in (FY, RY):
            lathe(b, [(0, 0), (.155, 0), (.165, .01), (.165, .06), (.12, .07), (0, .07)], (side * (HUB_X - .19), hy, HUB_Z), (side, 0, 0), 16, 'BarGrey', wear=.4)   # brake drum
            tube(b, [(side * .55, hy + .10, HUB_Z + .01), (side * .46, hy + .15, .80)], .024, 8, 'BarGrey')                                      # damper
            tube(b, [(side * .50, hy + .128, HUB_Z + .30), (side * .46, hy + .15, .80)], .014, 8, 'Steel')
    # nose: unified dark grille bezel with rectangular lamps and 3 horizontal slots, corner amber lamps, flat bolted bumper
    G = GRILLE_Z; flip = Euler((0, 0, math.pi))
    box(b, (0, NOSE_Y - .04, .92), (1.60, .06, .56), 'DashBlack', 0)                             # closes the nose from behind
    plate(b, rrect(1.42, .250, .025), (0, NOSE_Y + .034, G), .034, 'Grille', .004, rot=flip, inner=rrect(1.36, .198, .014), back=False)
    box(b, (0, NOSE_Y + .004, G), (.86, .008, .20), 'DashBlack', 0)                              # dark behind the grille bars only (clear of headlamps)
    for dz in (-.036, .036): box(b, (0, NOSE_Y + .020, G + dz), (.84, .018, .022), 'Grille', .003)   # two bars -> three clean slots
    for x in (-.42, .42): box(b, (x, NOSE_Y + .019, G), (.02, .018, .19), 'Grille', .003)
    for side in (-1, 1):
        plate(b, rrect(.24, .192, .018), (side * .555, NOSE_Y + .034, G), .034, 'Grille', .003, rot=flip, inner=rrect(.208, .154, .012), back=False)
        headlamp(b, (side * .555, NOSE_Y + .028, G))                                             # reflector back at NOSE_Y+.011, 11 mm clear of nose skin
        box(b, (side * .768, NOSE_Y + .006, G + .042), (.044, .014, .056), 'Amber', .003)       # compact corner amber indicator lamp
        lens(b, .042, lambda x: .026, 'Amber', Matrix.Translation((side * .768, NOSE_Y + .013, G + .042)) @ FLIP, dome=.004, flutes=4, amp=.0012, nz=2)
        box(b, (side * .768, NOSE_Y + .004, G + .042), (.054, .010, .066), 'Grille', .002)
        box(b, (side * .45, NOSE_Y + .035, .675), (.07, .07, .07), 'DashBlack', .004)           # bumper irons
    bumper(b, NOSE_Y + .085, 1, .675)
    for x in (-.70, -.33, .33, .70): bolt(b, (x, NOSE_Y + .118, .675), (0, 1, 0), .010)
    for x in (-.55, .55):                                                                       # tow hooks: a plate and an eye
        box(b, (x, NOSE_Y + .135, .670), (.014, .05, .070), 'Steel', .003)
        tube(b, [(x, NOSE_Y + .165 + .025 * math.cos(a), .655 + .025 * math.sin(a)) for a in [2 * math.pi * k / 10 for k in range(11)]], .007, 6, 'Steel', cap=False)
    seam(b, [(x, Y1 - .004, hood_h(Y1) + hood_dz(x, Y1) + .001) for x in [-.72 + 1.44 * k / 12 for k in range(13)]])   # bonnet's front edge
    seam(b, [(x, Y0 + .012, hood_h(Y0) + hood_dz(x, Y0) + .001) for x in [-.72 + 1.44 * k / 12 for k in range(13)]])   # bonnet to scuttle
    seam(b, [(-SIDE_X, NOSE_Y - .02, .80), (-SIDE_X, NOSE_Y + .0006, .80), (SIDE_X, NOSE_Y + .0006, .80), (SIDE_X, NOSE_Y - .02, .80)])   # valance edge-to-edge
    box(b, (0, .335, 1.484), (1.56, .024, .012), 'Rubber', .003)                                                    # screen-to-scuttle seal
    cyl(b, (-.60, FY - .15, HUB_Z - .03), (.60, FY - .15, HUB_Z - .03), .014, 8, 'Steel')                           # track rod
    box(b, (.10, -.10, .50), (.24, .40, .20), 'DashBlack', .02, 2)                                                  # transfer case
    for hy, ty in ((FY - .11, .10), (RY + .11, -.30)): cyl(b, (.16, hy, HUB_Z), (.11, ty, .50), .030, 10, 'BarGrey')   # prop shafts
    # tail: gate, lamps, bumper, spare carrier
    box(b, (0, TAIL_Y + .025, (BELT_Z + .64) / 2), (1.66, .05, BELT_Z - .64), 'Cream', .012, 2)
    plate(b, rrect(1.34, .50, .04), (-.02, TAIL_Y - .006, 1.00), .010, 'Cream', .004, rot=Euler((0, 0, 0)), inner=rrect(1.26, .42, .025), back=False)   # pressed gate panel
    box(b, (-.38, TAIL_Y - .015, 1.17), (.20, .022, .046), 'BarGrey', .005)                         # gate handle, clear of spare
    # spare hold-down: three-armed clamp plate and wing nut inside the wheel dish; hub boss clears the tyre (-1.8245) from the gate (-1.811)
    sy = SPARE.y - .094
    lathe(b, [(0, 0), (.078, 0), (.082, .004), (.082, .009), (.03, .012), (.016, .012), (.016, .03), (0, .03)], (SPARE.x, sy, SPARE.z), (0, -1, 0), 12, 'BarGrey', wear=.7)
    box(b, (SPARE.x, sy - .034, SPARE.z), (.085, .012, .016), 'Steel', .004, rot=Euler((0, math.radians(25), 0)), wear=.8)
    cyl(b, (SPARE.x, TAIL_Y - .005, SPARE.z), (SPARE.x, SPARE.y + .06, SPARE.z), .095, 12, 'BarGrey')   # hub boss inside rim dish
    box(b, (SPARE.x, TAIL_Y - .006, (SPARE.z + .74) / 2), (.14, .018, SPARE.z - .74), 'BarGrey', .004)  # slim carrier arm behind tyre
    for x in (-.55, .05): box(b, (x, TAIL_Y - .008, .665), (.09, .014, .05), 'Steel', .003)         # gate hinges
    lathe(b, [(.038, 0), (.038, .003), (.033, .004), (.033, .010), (.028, .016), (0, .016)], (SIDE_X, TAIL_Y + .08, 1.24), (1, 0, 0), 16, 'Steel', wear=.6)   # fuel filler on right rear
    box(b, (SIDE_X + .018, TAIL_Y + .08, 1.24), (.006, .05, .012), 'Steel', .002, wear=.8)
    tube(b, [(.24, .45, .50), (.28, -.4, .44), (.30, -1.2, .42), (.30, TAIL_Y + .03, .42), (.34, TAIL_Y - .06, .44)], .028, 8, 'Steel')   # exhaust tucked under bumper
    cyl(b, (.30, -.62, .43), (.30, -1.08, .43), .078, 14, 'Steel', .012)                           # muffler
    wy = TAIL_Y + .11
    lathe(b, [(.026, 0), (.026, .010), (.017, .014), (.017, .030), (.007, .034), (.007, .098), (.012, .101), (.012, .112), (.005, .118), (0, .118)], (.76, wy, BELT_Z + .008), (0, 0, 1), 10, 'Steel', wear=.5)  # CB whip base
    tube(b, [(.76 + .0125 * math.cos(k * .785), wy + .0125 * math.sin(k * .785), BELT_Z + .042 + .0011 * k) for k in range(52)], .0032, 4, 'Steel', wear=.7)   # its spring
    box(b, (.775, wy, BELT_Z + .005), (.10, .07, .006), 'Steel', .0015, wear=.8); box(b, (SIDE_X + .004, wy, BELT_Z - .03), (.006, .07, .075), 'Steel', .0015, wear=.8)   # angle bracket
    for dy in (-.02, .02): rivet(b, (SIDE_X + .007, wy + dy, BELT_Z - .045), (1, 0, 0), .0055, 'Steel')
    tube(b, [(.74, wy + .02, BELT_Z + .012), (.70, wy + .04, BELT_Z + .02), (.69, wy + .08, BELT_Z - .06), (.69, wy + .14, .99)], .0045, 5, 'Rubber')   # coax into the bed
    tube(b, [(.76, wy, BELT_Z + .10), (.76, wy - .01, BELT_Z + .7), (.76, wy - .04, BELT_Z + 1.45)], .003, 5, 'Steel', radii=[.004, .003, .002])
    for side in (-1, 1):
        box(b, (side * .755, TAIL_Y - .008, 1.145), (.076, .014, .095), 'Amber', .003)
        box(b, (side * .755, TAIL_Y - .008, 1.035), (.076, .014, .125), 'TailRed', .003)
        lens(b, .072, lambda x: .045, 'Amber', Matrix.Translation((side * .755, TAIL_Y - .0155, 1.145)), dome=.004, flutes=5, amp=.0015, nz=2)
        lens(b, .072, lambda x: .060, 'TailRed', Matrix.Translation((side * .755, TAIL_Y - .0155, 1.035)), dome=.004, flutes=5, amp=.0015, nz=2)
        for z in (1.198, .968): rivet(b, (side * .755, TAIL_Y - .022, z), (0, -1, 0), .0038, 'Steel')
        plate(b, rrect(.096, .240, .010), (side * .755, TAIL_Y - .022, 1.085), .012, 'Grille', .002, inner=rrect(.074, .218, .006), back=False)   # lamp frame
        box(b, (side * .755, TAIL_Y - .019, 1.096), (.076, .006, .007), 'Grille', .001)
        seam(b, [(side * .70, TAIL_Y - .002, .68), (side * .70, TAIL_Y - .002, BELT_Z - .015)])              # gate gap
        box(b, (side * .672, TAIL_Y - .008, BELT_Z - .05), (.05, .014, .035), 'Steel', .003)                # gate latch
    seam(b, [(-.70, TAIL_Y - .002, .68), (.70, TAIL_Y - .002, .68)])
    bumper(b, TAIL_Y - .055, -1, .640)
    for x in (-.70, -.33, .70): bolt(b, (x, TAIL_Y - .088, .640), (0, -1, 0), .010)
    # load bed with pressed ribs
    bed_cy, bed_len = (-1.15 + TAIL_Y + .05) / 2, (-1.15) - (TAIL_Y + .05)
    box(b, (0, bed_cy, .955), (1.60, bed_len, .03), 'Cream', .004)
    for i in range(9): box(b, (-.56 + i * .14, bed_cy, .974), (.045, bed_len - .06, .008), 'Cream', .003)
    box(b, (0, -1.15, .78), (1.60, .03, .38), 'Cream', .004)
    # roll bar with rear braces and the low rack rail, painted grey
    r, y, x, top = .038, -1.19, .735, 1.92; hoop = [(-x, y, BELT_Z - .02), (-x, y, top)]; rail = BELT_Z + .17
    for i in range(1, 6):
        a = math.pi * i / 12; hoop.append((-x + .15 * (1 - math.cos(a)), y, top + .15 * math.sin(a)))
    for i in range(5, -1, -1):
        a = math.pi * i / 12; hoop.append((x - .15 * (1 - math.cos(a)), y, top + .15 * math.sin(a)))
    hoop.append((x, y, BELT_Z - .02))
    tube(b, hoop, r, 12, 'BarGrey')
    ry = TAIL_Y + .035
    for side in (-1, 1):
        tube(b, [(side * .715, y - .02, top - .06), (side * .75, TAIL_Y + .09, rail)], .024, 10, 'BarGrey')
        box(b, (side * x, y, BELT_Z - .02), (.12, .12, .012), 'BarGrey', .003)
        tube(b, [(side * .76, y, rail), (side * .76, ry, rail)], .022, 8, 'BarGrey')
        for py in POSTS: tube(b, [(side * .76, py, BELT_Z), (side * .76, py, rail)], .017, 8, 'BarGrey')
        # welds at joints, four bolts in each foot, slim split clamp where the rail meets the hoop, lashing rings on the rail
        weld(b, (side * x, y, BELT_Z - .011), (0, 0, 1), r + .003); weld(b, (side * .7165, y - .045, top - .078), (.035, -.59, -.42), .026); weld(b, (side * .75, TAIL_Y + .11, rail + .017), (.035, -.59, -.42), .026)
        for py in POSTS: weld(b, (side * .76, py, BELT_Z + .004), (0, 0, 1), .019, .0045); weld(b, (side * .76, py, rail - .021), (0, 0, 1), .018, .004)
        for dx in (-.043, .043):
            for dy in (-.043, .043): lathe(b, [(.009, 0), (.009, .006), (.005, .007), (0, .007)], (side * x + dx, y + dy, BELT_Z - .014), (0, 0, 1), 6, 'Steel', wear=.7)
        box(b, (side * .748, y, rail), (.082, .068, .046), 'BarGrey', .005, wear=.7)
        for dz in (-.014, .014): lathe(b, [(.007, 0), (.007, .005), (0, .006)], (side * .789, y, rail + dz), (side, 0, 0), 6, 'Steel', wear=.7)
        for py in (-1.32, -1.53, -1.71):
            box(b, (side * .76, py, rail), (.052, .022, .052), 'Steel', .003, wear=.8)
            tube(b, [(side * .786, py + .021 * math.cos(q), rail - .034 + .021 * math.sin(q)) for q in [2 * math.pi * k / 8 for k in range(10)]], .0042, 5, 'Steel', cap=False, wear=.8)
        for py in (-1.26, -1.68):
            box(b, (side * .64, py, .9725), (.05, .05, .005), 'Steel', .0015)
            tube(b, [(side * .64 + .019 * math.cos(q), py + .019 * math.sin(q), .9785) for q in [2 * math.pi * k / 8 for k in range(10)]], .004, 5, 'Steel', cap=False, wear=.8)
    tube(b, [(-.76, ry, rail), (.76, ry, rail)], .022, 8, 'BarGrey')
    for px in (-.57, -.19):
        box(b, (px, ry, rail), (.022, .052, .052), 'Steel', .003, wear=.8)
        tube(b, [(px + .021 * math.cos(q), ry + .026, rail - .034 + .021 * math.sin(q)) for q in [2 * math.pi * k / 8 for k in range(10)]], .0042, 5, 'Steel', cap=False, wear=.8)
    for px in (-.38, 0): weld(b, (px, ry, BELT_Z + .004), (0, 0, 1), .019, .0045)
    for px in (-.38, 0): tube(b, [(px, ry, BELT_Z), (px, ry, rail)], .017, 8, 'BarGrey')
    # chassis, axles
    for side in (-1, 1): box(b, (side * .40, (NOSE_Y + TAIL_Y) / 2, .51), (.07, NOSE_Y - TAIL_Y - .16, .08), 'DashBlack', .01)
    for end in ('F', 'R'):
        cyl(b, (-.66, HUB_Y[end], HUB_Z), (.66, HUB_Y[end], HUB_Z), .045, 12, 'BarGrey')
        lathe(b, [(0, -.11), (.07, -.10), (.125, -.04), (.125, .04), (.07, .10), (0, .11)], (.16, HUB_Y[end], HUB_Z), (0, 1, 0), 14, 'BarGrey')
        for side in (-1, 1):                                              # leaf springs
            hy = HUB_Y[end]; sag = lambda y: HUB_Z + .072 + .22 * y * y
            for leaf, half in enumerate((4, 3, 2)):                       # three leaves, the ends curling up to their eyes
                for k in range(-half, half):
                    ym = (k + .5) * .125
                    box(b, (side * .52, hy + ym, sag(ym) - .014 * leaf), (.06, .128, .011), 'BarGrey', .002, rot=Euler((math.atan(.44 * ym), 0, 0)))
            for ey in (-.5, .5):
                cyl(b, (side * .485, hy + ey, sag(ey) + .012), (side * .555, hy + ey, sag(ey) + .012), .022, 10, 'BarGrey')
                box(b, (side * .52, hy + ey, (sag(ey) + .51) / 2 + .01), (.05, .03, .51 - sag(ey)), 'DashBlack', .003)     # hanger / shackle
            for dy in (-.045, .045): tube(b, [(side * .485, hy + dy, HUB_Z - .05), (side * .485, hy + dy, HUB_Z + .09), (side * .555, hy + dy, HUB_Z + .09), (side * .555, hy + dy, HUB_Z - .05)], .007, 5, 'Steel')   # U-bolts
    return b


def bobble_proxy():
    """r15: a stand-in for the dashboard bobblehead (Tools/alienbubblehead, never in this delivery) on its pad, for the stills only:
    11 cm tall as the imported figure, the head on its spring, the same foot S47Bobblehead.cpp gives Jeep 2."""
    p = Part(PREFIX + 'BobbleProxy', K.BOBBLE, export=False); c = Vector(K.BOBBLE)
    lathe(p, [(.022, 0), (.022, .006), (.016, .009), (.010, .030), (.006, .040), (0, .040)], c, (0, 0, 1), 16, 'RimWhite')
    tube(p, [c + Vector((.006 * math.cos(k * .9), .006 * math.sin(k * .9), .040 + .0012 * k)) for k in range(14)], .0012, 4, 'Steel')
    lathe(p, [(0, 0), (.018, .004), (.030, .022), (.034, .040), (.030, .058), (.016, .068), (0, .070)], c + Vector((0, 0, .040)), (0, 0, 1), 16, 'RimWhite')


def render(tag):
    """The three cab stills from jeep2_cab.py plus exterior three-quarter, side, front, rear and a look down at the seats (EEVEE)."""
    bpy.ops.mesh.primitive_plane_add(size=120, location=(0, 0, 0))
    ground = bpy.data.materials.new('Jeep2 yard'); ground.use_nodes = True; gp = ground.node_tree.nodes['Principled BSDF']
    gp.inputs['Base Color'].default_value = (.30, .27, .23, 1); gp.inputs['Roughness'].default_value = .9; bpy.context.object.data.materials.append(ground)
    for at, energy in (((-3., 6., 3.2), 90), ((3.5, -6., 3.), 50), ((-7., -.5, 3.), 50)):   # soft fills so no face goes black
        data = bpy.data.lights.new('Jeep2 fill', 'AREA'); data.energy = energy; data.size = 5.
        obj = bpy.data.objects.new(data.name, data); bpy.context.scene.collection.objects.link(obj); obj.location = at
        obj.rotation_euler = (Vector((0, 0, 1.)) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    for name in (PREFIX + 'Body', PREFIX + 'WheelFL', PREFIX + 'Seats'):
        print('S47_JEEP2_BAKE_APPLIED', name, [s.material.name for s in bpy.data.objects[name].material_slots], flush=True)
    aux = [bpy.data.objects[PREFIX + n] for n in AUX]
    for o in aux: o.hide_render = True                 # the stock truck: bought lamps not fitted
    K.render(tag, sun=3.2, sky=True, extra=[('ext-34', (-4.2, 4.6, 2.5), (0, -.1, .95), 40), ('ext-side', (-11., -.16, 1.25), (0, -.16, 1.12), 24),
                         ('ext-front', (0, 11., 1.3), (0, 0, 1.2), 17), ('ext-rear34', (3.9, -5.4, 2.4), (0, -.2, 1.0), 40),
                         ('ext-rear', (0, -11., 1.3), (0, 0, 1.2), 17), ('ext-lamp', (-1.5, NOSE_Y + 1.5, 1.25), (-.42, NOSE_Y, .93), 30),
                         ('ext-wheel', (-2.6, FY + 1.3, .75), (-.8, FY, .47), 30), ('seats', (-.15, .15, 2.75), (0, -.8, .9), 62),
                         ('xd-hood', (-1.5, 2.3, 2.35), (-.15, .85, 1.38), 38), ('xd-sill', (-2.7, .1, 1.55), (-.8, -.45, .95), 36),
                         ('xd-rear', (2.3, -3.9, 2.0), (.45, -1.7, 1.2), 36), ('xd-screen', (-1.7, 1.5, 2.2), (-.45, .36, 1.55), 30),
                         ('cd-glove', (.20, -.80, 1.42), (.42, .19, 1.02), 52), ('cd-pedals', (-.43, -.62, 1.38), (-.45, .05, .76), 58)])
    for o in aux: o.hide_render = False                # both sets bought
    K.render(tag, setup=False, base=False, extra=[('aux-34', (-4.5, 5.0, 2.9), (0, -.2, 1.15), 44), ('aux-front', (0, 11., 1.5), (0, 0, 1.35), 19), ('aux-lamp', (-1.3, -.2, 2.75), (0, -1.17, 2.2), 40)])
    # dusk, everything switched on: the lens slots glow and each lamp throws a beam
    for data in bpy.data.lights: data.energy *= .22
    bpy.context.scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value = .3
    for name, color, strength in (('M_Jeep2_HeadLens', (1, .90, .70, 1), 5.), ('M_Jeep2_AuxLens', (1, .92, .76, 1), 5.), ('M_Jeep2_Amber', (1, .45, .05, 1), 2.), ('M_Jeep2_TailRed', (1, .03, .02, 1), 2.)):
        p = bpy.data.materials[name].node_tree.nodes['Principled BSDF']; p.inputs['Emission Color'].default_value = color; p.inputs['Emission Strength'].default_value = strength
    for at in [(s * .555, NOSE_Y + .08, GRILLE_Z) for s in (-1, 1)] + [tuple(Vector(c) + Vector((0, .05, 0))) for cs in AUX.values() for c in cs]:
        data = bpy.data.lights.new('Jeep2 beam', 'SPOT'); data.energy = 420; data.spot_size = math.radians(44); data.spot_blend = .5
        obj = bpy.data.objects.new(data.name, data); bpy.context.scene.collection.objects.link(obj); obj.location = at
        obj.rotation_euler = (Vector((at[0], at[1] + 10, at[2] - 1.6)) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    K.render(tag, setup=False, base=False, extra=[('aux-lit', (-4.4, 7.4, 2.6), (0, 1.2, 1.0), 44)])


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--out', type=Path, default=K.OUT); ap.add_argument('--render', default='')
    ap.add_argument('--no-export', action='store_true'); ap.add_argument('--bake', action='store_true')
    ap.add_argument('--bake-preview', type=int, default=0, help='small bake size for a pipeline test')
    ap.add_argument('--bake-group', default='', help='bake only this group and stop (keeps each Blender run short)')
    ap.add_argument('--bake-reuse', action='store_true', help='use the group textures already baked; no baking')
    ap.add_argument('--bake-pass', default='', help='with --bake-group: comma list of base,rough,metal,normal,ao (one short run each for 4K)')
    ap.add_argument('--blend', type=Path, default=None, help='r15: save the truck here (never over the previous round)')
    ap.add_argument('--delivery', type=Path, default=None, help='r15: the delivery folder (manifest.json and jeep2/), default OUT/delivery')
    ap.add_argument('--stills', type=Path, default=None, help='r15: the stills folder, default OUT/stills')
    opt = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    K.OUT = opt.out; K.DELIVERY = opt.delivery; K.STILLS = opt.stills; K.LABELS.update(json.loads((K.OUT / 'labels.json').read_text()))
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    mats = K.materials()
    K.build_dash(); K.build_controls(); K.build_steering(); K.build_faces(); K.build_seats(); build_body(); build_wheels(); build_extras()
    if opt.render: bobble_proxy()                    # r15: stills only, never in a bake (it would shade the pad)
    rows = K.emit(mats); K.anchors(rows)
    K.GROUPS.pop('Shell'); K.GROUPS['Body'] = (4096, ('Body',)); K.GROUPS['Wheels'] = (2048, ('WheelFR',), ('WheelFL', 'WheelRL', 'WheelRR', 'SpareWheel')); K.GROUPS['Extras'] = (1024, tuple(AUX))
    K.unwrap(); baked = {}
    if opt.bake_group:
        K.bake(opt.bake_preview, only=opt.bake_group, kinds=opt.bake_pass.split(',') if opt.bake_pass else None); return
    if opt.bake or opt.bake_preview or opt.bake_reuse:
        baked = K.bake(opt.bake_preview, reuse=opt.bake_reuse)
        for name, row in rows.items(): row['materials'] = [s.material.name for s in bpy.data.objects[name].material_slots]
    body_low_y = round(min(rows[PREFIX + 'Body']['bounds_blender_m'][0][1], rows[PREFIX + 'SpareWheel']['bounds_blender_m'][0][1]), 4)
    body_high_y = round(max(rows[PREFIX + 'Body']['bounds_blender_m'][1][1], rows[PREFIX + 'SpareWheel']['bounds_blender_m'][1][1]), 4)
    body = dict(wheels={name: dict(part=PREFIX + 'Wheel' + name, hub_three_m=K.three((side * HUB_X, HUB_Y[end], HUB_Z)), rolling_radius_m=TYRE_R,
                                   spin_axis_three=[1, 0, 0], mesh_pivot='hub') for name, (side, end) in WHEELS.items()},
                headlamps_three_m=[K.three((s * .555, NOSE_Y + .06, GRILLE_Z)) for s in (-1, 1)],
                tail_lamps_three_m=[K.three((s * .755, TAIL_Y - .02, 1.035)) for s in (-1, 1)],
                side_mirrors=dict(slots=['MI_JeepMirrorGlass_L', 'MI_JeepMirrorGlass_R'], centres_three_m=[[-.876, 1.665, -.12], [.876, 1.665, -.12]]),
                aux_lamps={name: dict(part=PREFIX + name, shown='only when bought (FS47Fleet::SetAuxLamps); hidden on the stock truck', lens_slot='M_Jeep2_AuxLens',
                                      lamps_three_m=[K.three(c) for c in AUX[name]], lens_radius_m=AUX_R[name] - .007) for name in AUX},
                lamp_slots=['M_Jeep2_HeadLens', 'M_Jeep2_Amber', 'M_Jeep2_TailRed'], decal='textures/T_Jeep2_Decal.png',
                bounds_blender_m=dict(length=[body_low_y, body_high_y], half_width=.92, roll_bar_top=2.12, roof_bar_top=2.33))
    (K.OUT / 'anchors-body.json').write_text(json.dumps(body, indent=1))
    bpy.ops.wm.save_as_mainfile(filepath=str(opt.blend or K.OUT / 'jeep2-full.blend'))
    if not opt.no_export:
        data = json.loads((K.OUT / 'anchors.json').read_text()); data['body'] = body; data['parts'] = rows
        (K.OUT / 'anchors.json').write_text(json.dumps(data, indent=1)); K.deliver(rows, baked)
    ext = sum(r['triangles'] for n, r in rows.items() if 'Wheel' in n or n.endswith('Body'))
    print('S47_JEEP2_BODY', json.dumps({n: r['triangles'] for n, r in rows.items() if 'Wheel' in n or n.endswith(('Body', 'RoofBar', 'DrivingLamps'))}), 'exterior_total', ext,
          'all', sum(r['triangles'] for r in rows.values()), flush=True)
    if opt.render: render(opt.render)


if __name__ == '__main__':
    main()
