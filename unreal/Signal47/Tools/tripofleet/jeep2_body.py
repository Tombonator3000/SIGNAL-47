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
from jeep2_cab import Part, box, cyl, lathe, plate, quad, rivet, rrect, tube, PREFIX

LEGACY = '--legacy-axles' in sys.argv    # keep the drive code's 2.61 m wheelbase (long bonnet, not the four-view)
HUB_Y = {'F': 1.364 if LEGACY else .95, 'R': -1.249}   # four-view: 2.2 m wheelbase; rear axle line unchanged
HUB_X, HUB_Z, TYRE_R = .75, .445, .445
SIDE_X = .825                           # outer face of the tub sides
NOSE_Y, TAIL_Y = HUB_Y['F'] + .66, -1.93
BELT_Z = 1.33
FY, RY = HUB_Y['F'], HUB_Y['R']
Y0, ROLL = .455, .045                   # bonnet: from the cowl to the rolled front edge
Y1 = NOSE_Y - ROLL
GRILLE_Z = .955
DOOR = [(.30, 1.44), (.176, 1.03), (.10, .78), (-.92, .78), (-1.10, BELT_Z)]
WHEELS = {'FL': (-1, 'F'), 'FR': (1, 'F'), 'RL': (-1, 'R'), 'RR': (1, 'R')}
SPARE = Vector((.33, TAIL_Y - .145, 1.06))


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
    """Wheel opening from the front foot over the flat top to the rear foot: flat-topped with rounded corners."""
    return fillet([(c + front, zf), (c + .46, 1.03), (c - .46, 1.03), (c - rear, zr)], .11)


def hood_h(y):
    return 1.45 - .19 * (min(y, Y1) - Y0) / (Y1 - Y0)


def hood_rows():
    """(y, drop) stations of the bonnet from the cowl to the rolled front edge."""
    rows = [(Y0 + (Y1 - Y0) * k / 6, 0.) for k in range(7)]
    return rows + [(Y1 + ROLL * math.sin(math.radians(a)), ROLL * (1 - math.cos(math.radians(a)))) for a in (45, 90)]


def hood_profile(y):
    """Half cross-section (x, dz): centre crease, raised centre panel, flat wing top and a rounded shoulder into the side."""
    w = .50 - .13 * (min(y, Y1) - Y0) / (Y1 - Y0)
    return [(0, .026), (.014, .012), (w, .012), (w + .014, -.006), (.70, -.012), (.79, -.02), (.815, -.034), (SIDE_X, -.06), (SIDE_X, -.10)]


def build_bonnet(b):
    bm = K.nbm(); rings = []
    for y, drop in hood_rows():
        half = hood_profile(y); h = hood_h(y) - drop
        rings.append([bm.verts.new((x, y, h + dz)) for x, dz in [(-x, dz) for x, dz in reversed(half[1:])] + half])
    rings.append([bm.verts.new((v.co.x, NOSE_Y, .64)) for v in rings[-1]])      # the flat nose face under the roll
    for A, B in zip(rings, rings[1:]):
        for j in range(len(A) - 1): bm.faces.new((A[j], A[j + 1], B[j + 1], B[j]))
    lay = bm.faces.layers.float['wearf']
    for f in bm.faces: f[lay] = .25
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
    """Body-coloured flare swept along the wheel opening: a flat band with a rounded outer edge."""
    section = [(-.03, 0), (.044, 0), (.048, .005), (.048, .056), (.04, .068), (0, .072), (-.03, .072)]
    bm = K.nbm(); rings = []; n = len(path)
    for i, (y, z) in enumerate(path):
        (ya, za), (yb, zb) = path[max(i - 1, 0)], path[min(i + 1, n - 1)]; L = math.hypot(yb - ya, zb - za)
        ny, nz = -(zb - za) / L, (yb - ya) / L
        if ny * (y - centre[0]) + nz * (z - centre[1]) < 0: ny, nz = -ny, -nz
        rings.append([bm.verts.new((side * (SIDE_X + dx), y + ny * dn, z + nz * dn)) for dx, dn in section])
    m = len(section); lay = bm.faces.layers.float['wearf']
    for A, B in zip(rings, rings[1:]):
        for k in range(m): bm.faces.new((A[k], A[(k + 1) % m], B[(k + 1) % m], B[k]))[lay] = .5
    bm.faces.new(rings[0]); bm.faces.new(list(reversed(rings[-1])))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    K.put(b, bm, 'Cream')


def block(part, c, s, a, mat='Tyre', taper=.8):
    """Tread block: local Y is radial; the outer face is a little smaller than the foot."""
    bm = K.nbm(); bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co.x *= s[0] * (taper if v.co.y > 0 else 1); v.co.z *= s[2] * (taper if v.co.y > 0 else 1); v.co.y *= s[1]
    K.put(part, bm, mat, Matrix.Translation(c) @ Euler((a, 0, 0)).to_matrix().to_4x4(), .3)
    

def wheel(part, M):
    """Road wheel about local X, outer face +X, hub at the origin. White steel rim with round holes, block-tread tyre."""
    R = TYRE_R; C = R - .02
    lathe(part, [(.25, -.11), (.33, -.13), (.40, -.128), (C - .012, -.105), (C, -.08), (C, .08), (C - .012, .105), (.40, .128), (.33, .13), (.25, .11)],
          (0, 0, 0), (1, 0, 0), 32, 'Tyre', wear=.2)
    N = 22
    for i in range(N):
        a = 2 * math.pi * i / N; a2 = a + math.pi / N; cs, sn, c2, s2 = math.cos(a), math.sin(a), math.cos(a2), math.sin(a2)
        block(part, (0, (C + .008) * c2, (C + .008) * s2), (.05, .028, .082), a2)                       # centre row, staggered
        for side in (-1, 1):
            block(part, (side * .068, (C + .008) * cs, (C + .008) * sn), (.066, .028, .086), a)     # shoulder blocks
            block(part, (side * .113, (C - .028) * cs, (C - .028) * sn), (.024, .07, .07), a, taper=.9)   # lugs down the sidewall
    lathe(part, [(.25, .11), (.258, .119), (.249, .10), (.232, .075), (.212, .058), (.20, .054), (.085, .06), (.075, .068), (.055, .074)], (0, 0, 0), (1, 0, 0), 32, 'RimWhite', wear=.3)
    lathe(part, [(.055, .074), (.05, .092), (.036, .098), (0, .099)], (0, 0, 0), (1, 0, 0), 16, 'BarGrey', wear=.4)
    lathe(part, [(0, -.06), (.25, -.11)], (0, 0, 0), (1, 0, 0), 16, 'DashBlack')
    for i in range(10):                                                   # the rim's ring of round openings, dark insets
        a = 2 * math.pi * (i + .5) / 10
        lathe(part, [(.019, 0), (.017, .002), (0, .002)], (.057, .158 * math.cos(a), .158 * math.sin(a)), (1, 0, 0), 10, 'DashBlack', wear=0.)
    for i in range(5):
        a = 2 * math.pi * i / 5
        lathe(part, [(.011, 0), (.011, .012), (.007, .016), (0, .016)], (.0615, .105 * math.cos(a), .105 * math.sin(a)), (1, 0, 0), 6, 'Steel', wear=.4)
    bmesh.ops.transform(part.bm, matrix=M, verts=part.bm.verts)


def build_wheels():
    for name, (side, end) in WHEELS.items():
        hub = Vector((side * HUB_X, HUB_Y[end], HUB_Z)); p = Part(PREFIX + 'Wheel' + name, hub)
        wheel(p, Matrix.Translation(hub) @ (Matrix.Rotation(math.pi, 4, 'Z') if side < 0 else Matrix.Identity(4)))
    p = Part(PREFIX + 'SpareWheel', SPARE)
    wheel(p, Matrix.Translation(SPARE) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))


def bolt(b, p, n, r=.017):
    lathe(b, [(r * 1.7, 0), (r * 1.7, .004), (r, .005), (r, .013), (r * .7, .017), (0, .017)], p, n, 8, 'Grille', wear=.6)


def build_body():
    b = K.build_shell(provisional=False, nose=NOSE_Y - .02, tilt=-5.5, bonnet=False)
    del Part.all[b.name]; b.name = PREFIX + 'Body'; Part.all[b.name] = b
    build_bonnet(b)
    box(b, (0, (Y0 + NOSE_Y) / 2 - .05, 1.06), (1.50, NOSE_Y - Y0 - .14, .30), 'DashBlack', 0)      # engine bay filler under the bonnet skin
    for x in (-.5, .5): box(b, (x, .50, hood_h(.50) + .016), (.07, .05, .012), 'Steel', .003)       # bonnet hinges
    arches = {'F': arch(FY, .53, .53, .62, .56), 'R': arch(RY, .50, .53, .56, .62)}
    shoulder = [(y, hood_h(y) - drop - .10) for y, drop in hood_rows()]
    outline = ([(NOSE_Y, .62)] + arches['F'] + arches['R'] + [(TAIL_Y + .09, .62), (TAIL_Y, .66), (TAIL_Y, BELT_Z)] + list(reversed(DOOR)) + [(.40, 1.44)] + shoulder)
    # tub sides: one flat panel each with the wheel openings and the door cut-out, flat-topped rounded flares
    for side in (-1, 1):
        Y = Vector((-side, 0, 0)); X = Y.cross(Vector((0, 0, 1))); M = Matrix((X, Y, Vector((0, 0, 1)))).transposed().to_4x4()
        side_plate(b, outline, side)
        for end, c in (('F', FY), ('R', RY)):
            flare(b, arches[end], side, (c, HUB_Z))
            for y, z in arches[end][4:-4:4]: rivet(b, (side * (SIDE_X + .048), y, z + .034 if z > 1. else z), (side, 0, 0), .006, 'Steel')
        tube(b, [(side * (SIDE_X - .015), y, z + .012) for y, z in DOOR + [(TAIL_Y, BELT_Z)]], .016, 8, 'Cream')          # door and belt rail
        quad(b, None, .58, .145, 'Decal', (0, 0, 1, 1), M=Matrix.Translation((side * (SIDE_X + .0008), -1.42, 1.208)) @ M)
        box(b, (side * (SIDE_X + .004), NOSE_Y - .11, 1.155), (.012, .11, .05), 'Amber', .003)          # front side marker
        box(b, (side * (SIDE_X + .004), -1.84, 1.17), (.012, .11, .05), 'TailRed', .003)       # rear side marker
        box(b, (side * .62, -1.44, .98), (.36, .62, .12), 'Cream', .02, 2)                     # rear wheel housing behind the seat back
        box(b, (side * .735, -.93, .98), (.13, .44, .12), 'Cream', .02, 2)                    # and its narrow front beside the seat
        box(b, (side * .62, FY, 1.0), (.36, 1.10, .12), 'DashBlack', .02, 2)                 # front inner wing
        # door-hinge mirror on the existing live-mirror anchor
        c = Vector((-.876064, .121253, 1.665) if side < 0 else (.864905, .125946, 1.665)); n = Vector((.2749, -.9615, 0) if side < 0 else (-.495, -.869, 0)).normalized()
        Ym = -n; Xm = Ym.cross(Vector((0, 0, 1))).normalized(); Zm = Xm.cross(Ym); R = Matrix((Xm, Ym, Zm)).transposed().to_4x4()
        plate(b, rrect(.165, .225, .02), None, .028, 'Plastic', .005, M=Matrix.Translation(c + n * .004) @ R)
        quad(b, None, .140, .198, 'MirrorL' if side < 0 else 'MirrorR', M=Matrix.Translation(c + n * .0046) @ R)
        tube(b, [c - n * .026, (side * .86, .24, 1.56), (side * .79, .30, 1.50)], .009, 8, 'Steel')
        box(b, (side * .775, .34, 1.50), (.03, .07, .06), 'Steel', .004)                       # screen hinge
        box(b, (side * (SIDE_X - .01), -.41, .792), (.05, 1.0, .006), 'Steel', .002)           # sill tread plate
    # nose: dark bezel with square lamps and a barred grille, amber corner lamps, flat bolted bumper
    G = GRILLE_Z; flip = Euler((0, 0, math.pi))
    box(b, (0, NOSE_Y - .04, .90), (1.60, .06, .56), 'DashBlack', 0)                             # closes the nose from behind
    plate(b, rrect(1.40, .245, .03), (0, NOSE_Y + .034, G), .034, 'Grille', .005, rot=flip, inner=rrect(1.35, .195, .018), back=False)
    box(b, (0, NOSE_Y + .004, G), (1.36, .008, .21), 'DashBlack', 0)                             # the dark behind the bars
    for dz in (-.05, 0, .05): box(b, (0, NOSE_Y + .018, G + dz), (.82, .02, .024), 'Grille', .004)   # horizontal bars only
    for x in (-.42, .42): box(b, (x, NOSE_Y + .017, G), (.02, .018, .19), 'Grille', .003)
    for side in (-1, 1):
        plate(b, rrect(.24, .185, .02), (side * .555, NOSE_Y + .028, G), .026, 'Grille', .004, rot=flip)
        plate(b, rrect(.20, .145, .016), (side * .555, NOSE_Y + .034, G), .008, 'Chrome', .003, rot=flip)
        for dx in (-.045, 0, .045): box(b, (side * .555 + dx, NOSE_Y + .039, G), (.004, .003, .12), 'Chrome', 0)   # lens fluting
        box(b, (side * .555, NOSE_Y + .039, G), (.175, .003, .004), 'Chrome', 0)
        plate(b, rrect(.185, .13, .014), (side * .555, NOSE_Y + .0375, G), .004, 'HeadLens', .002, rot=flip, back=False)
        box(b, (side * .775, NOSE_Y + .008, G + .055), (.06, .02, .09), 'Amber', .004)
        box(b, (side * .45, NOSE_Y + .05, .72), (.07, .10, .09), 'DashBlack', .004)            # bumper irons
    box(b, (0, NOSE_Y + .115, .72), (1.84, .07, .13), 'Steel', .016, 2)
    for x in (-.70, -.33, .33, .70): bolt(b, (x, NOSE_Y + .15, .72), (0, 1, 0))
    box(b, (0, NOSE_Y - .01, .60), (1.20, .05, .10), 'DashBlack', .01, rot=Euler((math.radians(-30), 0, 0)))   # skid plate
    for x in (-.52, .52): box(b, (x, NOSE_Y + .17, .70), (.03, .05, .09), 'Steel', .006)       # tow hooks
    # tail: gate, lamps, bumper, spare carrier
    box(b, (0, TAIL_Y + .02, (BELT_Z + .64) / 2), (1.66, .05, BELT_Z - .64), 'Cream', .012, 2)
    plate(b, rrect(1.30, .48, .03), (-.02, TAIL_Y - .008, 1.01), .006, 'Cream', .003, rot=Euler((0, 0, 0)))
    box(b, (-.30, TAIL_Y - .02, 1.19), (.16, .022, .04), 'BarGrey', .005)                          # gate handle
    box(b, (SPARE.x, TAIL_Y - .03, SPARE.z), (.34, .05, .34), 'BarGrey', .01)                      # spare bracket
    for x in (-.55, .05): box(b, (x, TAIL_Y - .012, .665), (.09, .016, .05), 'Steel', .003)   # gate hinges
    lathe(b, [(.045, 0), (.045, .012), (.038, .02), (0, .02)], (-SIDE_X, -1.86, 1.25), (-1, 0, 0), 16, 'Steel', wear=.4)   # fuel filler
    tube(b, [(.30, -1.2, .42), (.30, -1.9, .42), (.34, TAIL_Y - .12, .44)], .028, 8, 'Steel')   # exhaust
    lathe(b, [(.022, 0), (.022, .03), (.012, .04), (.012, .10), (.006, .11), (0, .11)], (.76, -1.80, BELT_Z), (0, 0, 1), 10, 'Steel', wear=.3)  # CB whip base
    tube(b, [(.76, -1.80, BELT_Z + .10), (.76, -1.81, BELT_Z + .7), (.76, -1.84, BELT_Z + 1.45)], .003, 5, 'Steel', radii=[.004, .003, .002])
    for side in (-1, 1):
        box(b, (side * .755, TAIL_Y - .012, 1.18), (.085, .02, .10), 'Amber', .004)
        box(b, (side * .755, TAIL_Y - .012, 1.07), (.085, .02, .11), 'TailRed', .004)
    box(b, (0, TAIL_Y - .10, .72), (1.84, .07, .13), 'Steel', .016, 2)
    for x in (-.70, -.33, .70): bolt(b, (x, TAIL_Y - .135, .72), (0, -1, 0))
    box(b, (SPARE.x, TAIL_Y - .05, SPARE.z - .2), (.20, .10, .52), 'BarGrey', .006)
    # load bed with pressed ribs
    box(b, (0, -1.54, .955), (1.60, .80, .03), 'Cream', .004)
    for i in range(9): box(b, (-.56 + i * .14, -1.54, .974), (.045, .74, .008), 'Cream', .003)
    box(b, (0, -1.15, .78), (1.60, .03, .38), 'Cream', .004)
    # roll bar with rear braces and the low rack rail, painted grey
    r, y, x, top = .045, -1.19, .735, 1.92; hoop = [(-x, y, BELT_Z - .02), (-x, y, top)]; rail = BELT_Z + .17
    for i in range(1, 6):
        a = math.pi * i / 12; hoop.append((-x + .15 * (1 - math.cos(a)), y, top + .15 * math.sin(a)))
    for i in range(5, -1, -1):
        a = math.pi * i / 12; hoop.append((x - .15 * (1 - math.cos(a)), y, top + .15 * math.sin(a)))
    hoop.append((x, y, BELT_Z - .02))
    tube(b, hoop, r, 12, 'BarGrey')
    for side in (-1, 1):
        tube(b, [(side * .715, y - .02, top - .06), (side * .75, -1.80, rail)], .024, 10, 'BarGrey')
        box(b, (side * x, y, BELT_Z - .02), (.12, .12, .012), 'BarGrey', .003)
        tube(b, [(side * .76, y, rail), (side * .76, -1.90, rail)], .017, 8, 'BarGrey')
        for py in (-1.44, -1.68, -1.90): tube(b, [(side * .76, py, BELT_Z), (side * .76, py, rail)], .013, 8, 'BarGrey')
    tube(b, [(-.76, -1.90, rail), (.76, -1.90, rail)], .017, 8, 'BarGrey')
    for px in (-.38, 0): tube(b, [(px, -1.90, BELT_Z), (px, -1.90, rail)], .013, 8, 'BarGrey')
    # chassis, axles
    for side in (-1, 1): box(b, (side * .40, (NOSE_Y + TAIL_Y) / 2, .50), (.07, NOSE_Y - TAIL_Y - .1, .11), 'DashBlack', .01)
    for end in ('F', 'R'):
        cyl(b, (-.66, HUB_Y[end], HUB_Z), (.66, HUB_Y[end], HUB_Z), .045, 12, 'DashBlack')
        lathe(b, [(0, -.11), (.07, -.10), (.125, -.04), (.125, .04), (.07, .10), (0, .11)], (.16, HUB_Y[end], HUB_Z), (0, 1, 0), 14, 'DashBlack')
        for side in (-1, 1):                                              # leaf springs
            box(b, (side * .52, HUB_Y[end], HUB_Z + .08), (.06, 1.0, .03), 'DashBlack', .004)
    return b


def render(tag):
    """The three cab stills from jeep2_cab.py plus exterior three-quarter, side, front, rear and a look down at the seats (EEVEE)."""
    bpy.ops.mesh.primitive_plane_add(size=60, location=(0, 0, 0))
    for at, energy in (((-3., 6., 3.2), 220), ((3.5, -6., 3.), 120), ((-7., -.5, 3.), 120)):   # soft fills so no face goes black
        data = bpy.data.lights.new('Jeep2 fill', 'AREA'); data.energy = energy; data.size = 5.
        obj = bpy.data.objects.new(data.name, data); bpy.context.scene.collection.objects.link(obj); obj.location = at
        obj.rotation_euler = (Vector((0, 0, 1.)) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    for name in (PREFIX + 'Body', PREFIX + 'WheelFL', PREFIX + 'Seats'):
        print('S47_JEEP2_BAKE_APPLIED', name, [s.material.name for s in bpy.data.objects[name].material_slots], flush=True)
    K.render(tag, sun=1.5, extra=[('ext-34', (-4.2, 4.6, 2.5), (0, -.1, .95), 40), ('ext-side', (-11., -.16, 1.25), (0, -.16, 1.12), 24),
                         ('ext-front', (0, 11., 1.3), (0, 0, 1.2), 17), ('ext-rear34', (3.9, -5.4, 2.4), (0, -.2, 1.0), 40),
                         ('seats', (-.15, .15, 2.75), (0, -.8, .9), 62)])


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--out', type=Path, default=K.OUT); ap.add_argument('--render', default='')
    ap.add_argument('--no-export', action='store_true'); ap.add_argument('--bake', action='store_true')
    ap.add_argument('--bake-preview', type=int, default=0, help='small bake size for a pipeline test')
    ap.add_argument('--bake-group', default='', help='bake only this group and stop (keeps each Blender run short)')
    ap.add_argument('--bake-reuse', action='store_true', help='use the group textures already baked; no baking')
    ap.add_argument('--bake-pass', default='', help='with --bake-group: comma list of base,rough,metal,normal,ao (one short run each for 4K)')
    opt = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    K.OUT = opt.out; K.LABELS.update(json.loads((K.OUT / 'labels.json').read_text()))
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    mats = K.materials()
    K.build_dash(); K.build_controls(); K.build_steering(); K.build_faces(); K.build_seats(); build_body(); build_wheels()
    rows = K.emit(mats); K.anchors(rows)
    K.GROUPS.pop('Shell'); K.GROUPS['Body'] = (4096, ('Body',)); K.GROUPS['Wheels'] = (2048, ('WheelFR',), ('WheelFL', 'WheelRL', 'WheelRR', 'SpareWheel'))
    K.unwrap(); baked = {}
    if opt.bake_group:
        K.bake(opt.bake_preview, only=opt.bake_group, kinds=opt.bake_pass.split(',') if opt.bake_pass else None); return
    if opt.bake or opt.bake_preview or opt.bake_reuse:
        baked = K.bake(opt.bake_preview, reuse=opt.bake_reuse)
        for name, row in rows.items(): row['materials'] = [s.material.name for s in bpy.data.objects[name].material_slots]
    body = dict(wheels={name: dict(part=PREFIX + 'Wheel' + name, hub_three_m=K.three((side * HUB_X, HUB_Y[end], HUB_Z)), rolling_radius_m=TYRE_R,
                                   spin_axis_three=[1, 0, 0], mesh_pivot='hub') for name, (side, end) in WHEELS.items()},
                headlamps_three_m=[K.three((s * .555, NOSE_Y + .04, GRILLE_Z)) for s in (-1, 1)],
                tail_lamps_three_m=[K.three((s * .755, TAIL_Y - .02, 1.07)) for s in (-1, 1)],
                side_mirrors=dict(slots=['MI_JeepMirrorGlass_L', 'MI_JeepMirrorGlass_R'], centres_three_m=[[-.876, 1.665, -.12], [.876, 1.665, -.12]]),
                lamp_slots=['M_Jeep2_HeadLens', 'M_Jeep2_Amber', 'M_Jeep2_TailRed'], decal='textures/T_Jeep2_Decal.png',
                bounds_blender_m=dict(length=[TAIL_Y - .29, NOSE_Y + .16], half_width=.93, roll_bar_top=2.12))
    (K.OUT / 'anchors-body.json').write_text(json.dumps(body, indent=1))
    bpy.ops.wm.save_as_mainfile(filepath=str(K.OUT / 'jeep2-full.blend'))
    if not opt.no_export:
        data = json.loads((K.OUT / 'anchors.json').read_text()); data['body'] = body; data['parts'] = rows
        (K.OUT / 'anchors.json').write_text(json.dumps(data, indent=1)); K.deliver(rows, baked)
    ext = sum(r['triangles'] for n, r in rows.items() if 'Wheel' in n or n.endswith('Body'))
    print('S47_JEEP2_BODY', json.dumps({n: r['triangles'] for n, r in rows.items() if 'Wheel' in n or n.endswith('Body')}), 'exterior_total', ext,
          'all', sum(r['triangles'] for r in rows.values()), flush=True)
    if opt.render: render(opt.render)


if __name__ == '__main__':
    main()
