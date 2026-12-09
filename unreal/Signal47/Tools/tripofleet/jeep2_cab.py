"""Jeep 2, milestone 1: original cab interior and dashboard for the SARO work truck.

Blender 5.2 headless:  blender -b --factory-startup -P jeep2_cab.py -- [--render] [--no-export]
Run jeep2_labels.py (system python3 + PIL) first; it writes the label atlas this reads.
Everything is written to a private folder outside Git (default ~/scratch-bm/jeep-model-20261117).

Frame: Blender metres, X right, Y forward (nose +Y), Z up; the game's truck space ("three")
is (x, z, -y). Anchors that S47Truck.cpp / S47TripoFleet.cpp already use are kept: driver eye
(-.41,1.70,.65), steering hub (-.41,1.29,.08) and its axis, dial plane three z = -.125, the rear
mirror glass. Every part the code moves or hit-tests is its own object with its pivot as origin.
Invented design, no real brands. --render needs a free GPU (never while the game or a delivery runs).
"""
from pathlib import Path
import argparse
import json
import math
import random
import sys

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

OUT = Path.home() / 'scratch-bm/jeep-model-20261117'
# r15 (22 Nov): where the delivery, the stills and the saved .blend go when not under OUT (round folders: r14 is never overwritten)
DELIVERY = STILLS = BLEND = None
PREFIX = 'SM_Jeep2_'
EYE = Vector((-.41, -.65, 1.70))
HUB = Vector((-.41, -.08, 1.29))
AXIS = Vector((0., -.827475774, .561501419))
FACE_Y, PANEL_Y, PLATE_Y, UNIT_Y = .125, .130, .126, .116
PZ0, PZ1 = 1.13, 1.42
GAUGE_Z, SPEED_Z = 1.325, 1.318
DIALS = {'Speed': dict(x=-.04, z=SPEED_Z, r=.079, px=(256, 88), pr=74),
         'Fuel': dict(x=-.402, z=GAUGE_Z, r=.036, px=(88, 98), pr=44),
         'Temp': dict(x=-.310, z=GAUGE_Z, r=.036, px=(424, 98), pr=44)}
STATIC_DIALS = {'oil': (.092, GAUGE_Z, -28), 'batt': (.185, GAUGE_Z, 8)}
RADIO = dict(x=.435, z=1.331, w=.38, h=.108)
CB = dict(x=.435, z=1.208, w=.38, h=.108)
TOGGLES = (-.013, .054, .117, .177)
TOGGLE_Z, KEY = 1.19, (-.104, 1.172)
LAMPS = [(-.30 + .045 * i, 1.20) for i in range(4)]
CLOCK = dict(x=-.498, z=GAUGE_Z, w=.066, h=.034)
BOBBLE = (-.12, .185, 1.4726)   # r15: the bobblehead's foot, Blender metres (three: -.12, 1.4726, -.185); the pad's top under it
MATS = ['DashBlack', 'Cream', 'Vinyl', 'Rubber', 'Steel', 'Chrome', 'Plastic', 'Glass', 'Lens',
        'Labels', 'LiveAtlas', 'LedRed', 'MirrorRear', 'HeadLens', 'Amber', 'TailRed', 'Decal', 'MirrorL', 'MirrorR', 'Tyre', 'RimWhite', 'Grille', 'BarGrey', 'AuxLens', 'LampGlass']
MI = {name: i for i, name in enumerate(MATS)}
RAKE = math.radians(28.)   # windscreen rake from vertical (the Tripo cab had 37.6; the four-view is more upright)
WS = Matrix(((1, 0, 0, 0), (0, math.cos(RAKE), -math.sin(RAKE), .32), (0, math.sin(RAKE), math.cos(RAKE), 1.48), (0, 0, 0, 1)))  # windscreen plane
WS_H = .55 / math.cos(RAKE)   # the glass reaches the same height as before (top rail at z 2.03)
random.seed(4707)


def three(v):
    return [round(v[0], 5), round(v[2], 5), round(-v[1], 5)]


# ---------------------------------------------------------------- geometry kit
def nbm():
    bm = bmesh.new(); bm.loops.layers.uv.new('UVMap'); bm.faces.layers.float.new('wearf'); return bm


class Part:
    all = {}

    def __init__(self, name, pivot=None, export=True):
        self.name, self.bm, self.pivot, self.export = name, nbm(), Vector(pivot or (0, 0, 0)), export
        Part.all[name] = self


def put(dst, bm, mat, M=None, wear=None):
    dst = dst.bm if isinstance(dst, Part) else dst
    if M is not None: bmesh.ops.transform(bm, matrix=M, verts=bm.verts)
    lay = bm.faces.layers.float['wearf']
    for f in bm.faces:
        f.material_index = MI[mat]; f.smooth = True
        if wear is not None: f[lay] = wear
    me = bpy.data.meshes.new('tmp'); bm.to_mesh(me); bm.free(); dst.from_mesh(me); bpy.data.meshes.remove(me)


def bevel(bm, w, seg=2):
    if w <= 0: return
    edges = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(30)]
    if not edges: return
    made = bmesh.ops.bevel(bm, geom=edges, offset=w, offset_type='OFFSET', segments=seg, profile=.5,
                           affect='EDGES', clamp_overlap=True)
    lay = bm.faces.layers.float['wearf']
    for f in made['faces']: f[lay] = min(1., .0035 / w)   # wide soft bevels are form, not worn arrises


def rotm(rot):
    if rot is None: return Matrix.Identity(4)
    if isinstance(rot, Matrix): return rot.to_4x4()
    return rot.to_matrix().to_4x4()


def box(dst, c, s, mat, bw=.003, seg=2, rot=None, wear=None):
    bm = nbm(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, vec=s, verts=bm.verts); bevel(bm, bw, seg)
    put(dst, bm, mat, Matrix.Translation(c) @ rotm(rot), wear)


def lathe(dst, prof, o, axis, seg, mat, wear=None, M=None):
    """Revolve (r, h) points about +h. Walk the profile counter-clockwise (out, up, in) for outward faces."""
    bm = nbm(); rings = []
    for r, h in prof:
        rings.append([bm.verts.new((0, 0, h))] if r < 1e-7 else
                     [bm.verts.new((r * math.cos(2 * math.pi * i / seg), r * math.sin(2 * math.pi * i / seg), h)) for i in range(seg)])
    for A, B in zip(rings, rings[1:]):
        if len(A) == 1 and len(B) == 1: continue
        for i in range(seg):
            j = (i + 1) % seg
            if len(A) == 1: bm.faces.new((A[0], B[j], B[i]))
            elif len(B) == 1: bm.faces.new((A[i], A[j], B[0]))
            else: bm.faces.new((A[i], A[j], B[j], B[i]))
    if M is None: M = Matrix.Translation(o) @ Vector(axis).normalized().to_track_quat('Z', 'Y').to_matrix().to_4x4()
    put(dst, bm, mat, M, wear)


def cyl(dst, a, b, r, seg, mat, bw=.0, wear=None):
    a, b = Vector(a), Vector(b); L = (b - a).length
    prof = [(0, 0), (r - bw, 0), (r, bw), (r, L - bw), (r - bw, L), (0, L)] if bw else [(0, 0), (r, 0), (r, L), (0, L)]
    lathe(dst, prof, a, b - a, seg, mat, wear)


def tube(dst, pts, r, sides, mat, cap=True, radii=None, wear=None):
    pts = [Vector(p) for p in pts]; n = len(pts); bm = nbm(); rings = []
    t0 = (pts[1] - pts[0]).normalized(); up = Vector((0, 0, 1)) if abs(t0.z) < .9 else Vector((1, 0, 0))
    nrm = (up - t0 * up.dot(t0)).normalized(); prev = t0
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]).normalized()
        nrm = prev.rotation_difference(t) @ nrm; nrm = (nrm - t * nrm.dot(t)).normalized(); prev = t
        b = t.cross(nrm); rr = radii[i] if radii else r
        rings.append([bm.verts.new(p + rr * (math.cos(2 * math.pi * k / sides) * nrm + math.sin(2 * math.pi * k / sides) * b)) for k in range(sides)])
    for A, B in zip(rings, rings[1:]):
        for k in range(sides):
            j = (k + 1) % sides; bm.faces.new((A[k], A[j], B[j], B[k]))
    if cap:
        bm.faces.new(list(reversed(rings[0]))); bm.faces.new(rings[-1])
    put(dst, bm, mat, None, wear)


def rrect(w, h, r, n=4):
    pts = []
    for cx, cz, a0 in ((w / 2 - r, -h / 2 + r, -90), (w / 2 - r, h / 2 - r, 0), (-w / 2 + r, h / 2 - r, 90), (-w / 2 + r, -h / 2 + r, 180)):
        for i in range(n + 1):
            a = math.radians(a0 + 90 * i / n); pts.append((cx + r * math.cos(a), cz + r * math.sin(a)))
    return pts


def plate(dst, outline, c, thick, mat, bw=.002, rot=None, inner=None, back=True, wear=None, M=None):
    """Outline in local XZ, front face at local y=0 looking along -Y, body towards +Y. inner = hole outline."""
    bm = nbm(); n = len(outline)
    F = [bm.verts.new((x, 0, z)) for x, z in outline]; B = [bm.verts.new((x, thick, z)) for x, z in outline]
    for i in range(n):
        j = (i + 1) % n; bm.faces.new((F[i], B[i], B[j], F[j]))
    if inner:
        IF = [bm.verts.new((x, 0, z)) for x, z in inner]; IB = [bm.verts.new((x, thick, z)) for x, z in inner]
        for i in range(n):
            j = (i + 1) % n
            bm.faces.new((F[i], F[j], IF[j], IF[i])); bm.faces.new((IF[j], IB[j], IB[i], IF[i]))
            if back: bm.faces.new((B[j], B[i], IB[i], IB[j]))
    else:
        bm.faces.new(F)
        if back: bm.faces.new(list(reversed(B)))
    bevel(bm, bw)
    put(dst, bm, mat, M if M is not None else Matrix.Translation(c) @ rotm(rot), wear)


def quad(dst, c, w, h, mat, uv=(0, 0, 1, 1), rot=None, M=None):
    """Single face in local XZ looking along -Y. uv = (u0, v0, u1, v1), v0 at the bottom edge."""
    bm = nbm(); lay = bm.loops.layers.uv['UVMap']
    vs = [bm.verts.new(p) for p in ((-w / 2, 0, -h / 2), (w / 2, 0, -h / 2), (w / 2, 0, h / 2), (-w / 2, 0, h / 2))]
    f = bm.faces.new(vs); u0, v0, u1, v1 = uv
    for loop, t in zip(f.loops, ((u0, v0), (u1, v0), (u1, v1), (u0, v1))): loop[lay].uv = t
    put(dst, bm, mat, M if M is not None else Matrix.Translation(c) @ rotm(rot))


def disc(dst, c, r, mat, uvc, uvr, seg=40):
    """Round face in XZ looking along -Y, uv circle (centre, radii) for gauge faces."""
    bm = nbm(); lay = bm.loops.layers.uv['UVMap']; mid = bm.verts.new((0, 0, 0))
    ring = [bm.verts.new((r * math.cos(2 * math.pi * i / seg), 0, r * math.sin(2 * math.pi * i / seg))) for i in range(seg)]
    for i in range(seg):
        f = bm.faces.new((mid, ring[i], ring[(i + 1) % seg]))
        for loop in f.loops:
            p = loop.vert.co; loop[lay].uv = (uvc[0] + p.x / r * uvr[0], uvc[1] + p.z / r * uvr[1])
    put(dst, bm, mat, Matrix.Translation(c))


def rivet(dst, p, n=(0, -1, 0), r=.0042, mat='DashBlack', seg=6):
    lathe(dst, [(r, 0), (r * .86, r * .34), (r * .5, r * .55), (0, r * .6)], p, n, seg, mat, wear=.8)


def bar(dst, pts, w, t, mat, wear=.6):
    """Flat steel bar swept along a path in the YZ plane: w wide along X, t thick."""
    pts = [Vector(q) for q in pts]; bm = nbm(); rings = []
    for i, q in enumerate(pts):
        tan = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized(); nrm = Vector((0, -tan.z, tan.y))
        rings.append([bm.verts.new(q + Vector((sx * w / 2, 0, 0)) + nrm * sn * t / 2) for sx, sn in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    for A, B in zip(rings, rings[1:]):
        for k in range(4): bm.faces.new((A[k], A[(k + 1) % 4], B[(k + 1) % 4], B[k]))
    bm.faces.new(rings[0]); bm.faces.new(list(reversed(rings[-1]))); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    for f in bm.faces: f.smooth = False
    put(dst, bm, mat, None, wear)


def weld(dst, c, axis, r, bead=.006, mat='BarGrey', seg=10):
    """Weld bead: a lumpy ring round a tube joint."""
    c = Vector(c); q = Vector(axis).normalized().to_track_quat('Z', 'Y')
    pts = [c + q @ Vector(((r + random.uniform(-.0012, .0012)) * math.cos(2 * math.pi * i / seg), r * math.sin(2 * math.pi * i / seg), random.uniform(-.0015, .0015))) for i in range(seg)]
    tube(dst, pts + pts[:2], bead, 5, mat, cap=False, wear=1.)


LABELS = {}


def luv(name, sub=None):
    S = LABELS['size']; x0, y0, x1, y1 = LABELS['rects'][name]
    if sub: x0, y0, x1, y1 = x0 + sub[0] * (x1 - x0), y0 + sub[1] * (y1 - y0), x0 + sub[2] * (x1 - x0), y0 + sub[3] * (y1 - y0)
    return (x0 / S, 1 - y1 / S, x1 / S, 1 - y0 / S)


def live_uv(x0, y0, x1, y1):
    return (x0 / 512, 1 - y1 / 256, x1 / 512, 1 - y0 / 256)


# ---------------------------------------------------------------- the cab
def gauge(dst, x, z, r, glass=True):
    o = (x, PLATE_Y, z)  # the face lies 1 mm proud of the plate, inside a raised bezel
    lathe(dst, [(r + .012, 0), (r + .012, .005), (r + .009, .010), (r + .004, .010), (r + .001, .006), (r + .001, .0005)], o, (0, -1, 0), 40 if r > .05 else 28, 'DashBlack', wear=.7)
    if glass: disc(dst, (x, PLATE_Y - .008, z), r + .002, 'Lens', (.5, .5), (.5, .5), 24)


def knob(dst, c, r, length, mat='Plastic', seg=20, skirt=True):
    prof = [(r * 1.18, 0), (r * 1.18, .003), (r, .005), (r, length - .003), (r * .9, length), (r * .45, length), (r * .4, length - .0015), (0, length - .0015)]
    lathe(dst, prof if skirt else prof[2:], c, (0, -1, 0), seg, mat, wear=.35)
    for i in range(seg // 2):  # grip ribs
        a = 2 * math.pi * (i * 2) / seg
        box(dst, (c[0] + math.cos(a) * r, c[1] - length * .55, c[2] + math.sin(a) * r), (.0022, length * .6, .0022), mat, 0, rot=Euler((0, -a, 0)), wear=.6)
    box(dst, (c[0], c[1] - length - .0002, c[2] + r * .45), (.0016, .001, r * .5), 'Chrome', 0)  # index line


def build_dash():
    d = Part(PREFIX + 'Cab')
    plate(d, rrect(1.55, PZ1 - PZ0, .02), (0, PANEL_Y, (PZ0 + PZ1) / 2), .02, 'DashBlack', .003)
    plate(d, rrect(1.55, PZ1 - PZ0, .02), (0, PANEL_Y - .005, (PZ0 + PZ1) / 2), .006, 'DashBlack', .002,
          inner=rrect(1.55 - .03, PZ1 - PZ0 - .03, .012), back=False)
    # r12: a slim steel top rail under a padded vinyl roll instead of the 5 cm brow; the shelf is a thin pressed sheet (top still z 1.470)
    box(d, (0, .128, 1.4335), (1.57, .05, .027), 'DashBlack', .004)             # top rail
    tube(d, [(-.785, .100, 1.4525), (-.52, .100, 1.4525), (0, .100, 1.4525), (.52, .100, 1.4525), (.785, .100, 1.4525)], .0165, 10, 'Vinyl', wear=.8)   # padded edge
    tube(d, [(-.78, .0915, 1.4665), (0, .0915, 1.4665), (.78, .0915, 1.4665)], .0022, 4, 'BarGrey', cap=False, wear=.2)                 # its sewn seam
    for x in (-.60, -.20, .20, .60): box(d, (x, .100, 1.4525), (.012, .036, .036), 'Vinyl', .004, wear=1.)                              # stitched joins
    box(d, (0, .212, 1.466), (1.57, .216, .008), 'DashBlack', .003)             # top shelf to the screen
    box(d, (0, .215, 1.126), (1.55, .19, .012), 'DashBlack', .003)             # under-dash closing lip
    for i in range(22): rivet(d, (-.756 + 1.512 * i / 21, .1025, 1.4285), r=.0052, mat='Steel', seg=8)   # r15: the rail's lap, domed rivets
    tube(d, [(-.785, .1012, 1.4215), (0, .1012, 1.4215), (.785, .1012, 1.4215)], .0024, 6, 'DashBlack', wear=.95)                      # r15: its folded lower edge
    for x in (-.40, .40):                                                             # demister slots
        box(d, (x, .262, 1.4705), (.30, .04, .003), 'Plastic', .001)
        for i in range(10): box(d, (x - .126 + i * .028, .262, 1.4725), (.018, .03, .003), 'DashBlack', .0008)
    # r15 (JEEP2-ROUND2: "dashbordet trenger nagler og soem"): the panel's top and bottom edges are lapped seams, each a pressed bead
    # with a row of domed rivets through it (the small screws read as dots from the seat), and the lower edge is rolled into a hem
    for z, gap in ((PZ1 - .0105, (-.068, -.012)), (PZ0 + .0115, None)):      # (the top one runs behind the speedometer's bezel)
        runs = [(-.770, gap[0]), (gap[1], .770)] if gap else [(-.770, .770)]
        for x0, x1 in runs: tube(d, [(x0, PANEL_Y - .0055, z), ((x0 + x1) / 2, PANEL_Y - .0055, z), (x1, PANEL_Y - .0055, z)], .0028, 8, 'DashBlack', wear=.95)   # the pressed bead
        for i in range(25):
            x = -.744 + 1.488 * i / 24
            if not gap or not gap[0] - .008 < x < gap[1] + .008: rivet(d, (x, PANEL_Y - .0072, z), r=.0056, mat='Steel', seg=8)
    tube(d, [(-.776, PANEL_Y - .002, PZ0 - .0035), (0, PANEL_Y - .002, PZ0 - .0035), (.776, PANEL_Y - .002, PZ0 - .0035)], .0062, 10, 'DashBlack', wear=.9)   # rolled hem
    for x in (-.763, .763):
        for z in (1.20, 1.275, 1.35): rivet(d, (x, PANEL_Y - .005, z), r=.0039, mat='Steel')
    for x in (-.637, .652):                                                            # panel joins: a riveted cover strip over each seam
        plate(d, rrect(.016, PZ1 - PZ0 - .05, .003), (x, PANEL_Y - .0018, (PZ0 + PZ1) / 2), .002, 'DashBlack', .0012, wear=.9)
        for k in range(5): rivet(d, (x, PANEL_Y - .0038, PZ0 + .045 + k * .05), r=.0050, mat='Steel', seg=8)   # r15: domed, as the seams
    # r15 (JEEP2-ROUND2: "vippehodet trenger ny plass"): the bobblehead's pad on the shelf, left of the middle in front of the
    # speedometer's line, clear of the compass (x -.28), the wiper motor and its rods; the game stands the figure on its top (BOBBLE)
    bx, by, bz = BOBBLE
    lathe(d, [(.034, 0), (.034, .0016), (.031, .0026), (0, .0026)], (bx, by, bz - .0026), (0, 0, 1), 20, 'Rubber', wear=.5)
    for k in range(3): rivet(d, (bx + .026 * math.cos(math.radians(90 + 120 * k)), by + .026 * math.sin(math.radians(90 + 120 * k)), bz), (0, 0, 1), .0034, 'Steel')
    # wiper motor on the shelf at the foot of the screen, its link rods running to the two pivots
    box(d, (.05, .262, 1.492), (.085, .05, .040), 'Plastic', .006, wear=.6)
    cyl(d, (.092, .262, 1.494), (.160, .262, 1.494), .020, 12, 'DashBlack', .003)
    lathe(d, [(.020, 0), (.020, .004), (.008, .006), (0, .006)], (.160, .262, 1.494), (1, 0, 0), 12, 'Steel', wear=.6)
    for x in (.02, .08): rivet(d, (x, .237, 1.492), (0, -1, 0), .0036, 'Steel')
    tube(d, [(.008, .283, 1.480), (-.38, .302, 1.478)], .004, 5, 'Steel'); tube(d, [(.16, .283, 1.480), (.19, .302, 1.478)], .004, 5, 'Steel')
    tube(d, [(.05, .237, 1.480), (.05, .21, 1.472), (.05, .125, 1.472)], .0035, 5, 'Rubber')
    for x in (-.39, .18): lathe(d, [(.016, 0), (.016, .01), (.009, .014), (0, .014)], (x, .306, 1.471), (0, 0, 1), 10, 'Plastic', wear=.5)   # pivot housings
    # instrument plate
    cx = (-.458 + .232) / 2; cw = .690
    plate(d, rrect(cw, .158, .012), (cx, PLATE_Y, 1.318), PANEL_Y - PLATE_Y + .001, 'DashBlack', .0015)
    for sx in (-1, -.33, .33, 1):
        for sz in (-1, 1):
            if abs(sx) < 1 and sz < 0: continue
            rivet(d, (cx + sx * (cw / 2 - .012), PLATE_Y, 1.318 + sz * .067), r=.0034, mat='Steel')
    for name, g in DIALS.items():
        gauge(d, g['x'], g['z'], g['r'])
        lathe(d, [(0, 0), (.011 if g['r'] > .05 else .007, 0), (.011 if g['r'] > .05 else .007, .003), (0, .004)], (g['x'], FACE_Y - .0042, g['z']), (0, -1, 0), 16, 'Plastic')
    for name, (x, z, angle) in STATIC_DIALS.items():
        gauge(d, x, z, .036)
        disc(d, (x, FACE_Y, z), .036, 'Labels', ((luv(name)[0] + luv(name)[2]) / 2, (luv(name)[1] + luv(name)[3]) / 2),
             ((luv(name)[2] - luv(name)[0]) / 2, (luv(name)[3] - luv(name)[1]) / 2), 28)
        a = math.radians(angle); pz = z - .012
        box(d, (x + math.sin(a) * .016, FACE_Y - .003, pz + math.cos(a) * .016), (.0022, .0012, .034), 'LedRed', 0, rot=Euler((0, a, 0)))
        lathe(d, [(0, 0), (.006, 0), (.006, .003), (0, .004)], (x, FACE_Y - .0042, pz), (0, -1, 0), 12, 'Plastic')
    # stick-on clock in the wheel's upper gap (same live canvas as the radio)
    plate(d, rrect(CLOCK['w'] + .012, CLOCK['h'] + .012, .004), (CLOCK['x'], PANEL_Y - .009, CLOCK['z']), .01, 'Plastic', .002)
    # warning lamp bezels (the code places its own lamp jewels here)
    for x, z in LAMPS:
        lathe(d, [(.0085, 0), (.0085, .003), (.0065, .004), (.0065, .001)], (x, PANEL_Y, z), (0, -1, 0), 12, 'Chrome', wear=.3)
    # ignition barrel
    kx, kz = KEY
    lathe(d, [(.019, 0), (.019, .003), (.016, .006), (.011, .006), (.011, .009), (0, .009)], (kx, PANEL_Y, kz), (0, -1, 0), 24, 'Chrome', wear=.3)
    # toggle bases and legends
    for i, x in enumerate(TOGGLES):
        lathe(d, [(.0095, 0), (.0095, .004), (.006, .004), (.006, .008), (.0045, .009), (0, .009)], (x, PANEL_Y, TOGGLE_Z), (0, -1, 0), 6, 'Chrome', wear=.3)
        quad(d, (x, PANEL_Y - .0004, TOGGLE_Z + .027), .03, .0075, 'Labels', luv('icons', (i / 4, 0, (i + 1) / 4, 1)))
    # left: light switch, choke pull, service tag
    lx = -.708
    plate(d, rrect(.05, .05, .007), (lx, PANEL_Y - .004, 1.305), .005, 'Plastic', .0015)
    plate(d, rrect(.078, .03, .003), (-.565, PANEL_Y - .0015, 1.165), .002, 'Steel', .0006)
    quad(d, (-.565, PANEL_Y - .0019, 1.165), .076, .0253, 'Labels', luv('tag'))
    for sx in (-1, 1): rivet(d, (-.565 + sx * .0455, PANEL_Y, 1.165), r=.0028, mat='Steel')
    lathe(d, [(.016, 0), (.016, .002), (.008, .003), (.008, .0035)], (lx, PANEL_Y, 1.20), (0, -1, 0), 20, 'Chrome', wear=.3)
    quad(d, (lx, PANEL_Y - .0004, 1.168), .032, .032, 'Labels', luv('pull'))
    # radio and CB sets
    for unit, key in ((RADIO, 'radio'), (CB, 'cb')):
        x, z, w, h = unit['x'], unit['z'], unit['w'], unit['h']
        plate(d, rrect(w + .014, h + .012, .008), (x, PANEL_Y - .006, z), .008, 'DashBlack', .002)
        plate(d, rrect(w, h, .006), (x, UNIT_Y, z), .012, 'Plastic', .0015)
        quad(d, (x, UNIT_Y - .0005, z), w, h, 'Labels', luv(key))
        for sx in (-1, 1):
            for sz in (-1, 1): rivet(d, (x + sx * (w / 2 - .009), UNIT_Y, z + sz * (h / 2 - .009)), r=.003, mat='Steel')
    x, z, w, h = RADIO['x'], RADIO['z'], RADIO['w'], RADIO['h']; rz = z + h / 2
    dw, dh = .225, .225 * 64 / 260; dcx, dcz = x - w / 2 + .5135 * w, rz - .487 * h
    plate(d, rrect(dw + .012, dh + .012, .004), (dcx, UNIT_Y - .004, dcz), .004, 'Chrome', .001, inner=rrect(dw, dh, .002), back=False, wear=.3)
    for i in range(5):
        box(d, (x - w / 2 + .124 + .035 * i, UNIT_Y - .005, rz - .9 * h), (.028, .012, .012), 'Plastic', .002)
    x, z, w, h = CB['x'], CB['z'], CB['w'], CB['h']; cz = z + h / 2
    mx, mz, mw, mh = x - w / 2 + .2335 * w, cz - .5525 * h, .259 * w, .575 * h
    plate(d, rrect(mw + .008, mh + .008, .003), (mx, UNIT_Y - .003, mz), .003, 'Plastic', .001, inner=rrect(mw, mh, .0015), back=False)
    box(d, (mx - .012, UNIT_Y - .0015, mz - .002), (.0012, .0008, .036), 'Plastic', 0, rot=Euler((0, math.radians(-24), 0)))
    ex, ez, ew, eh = x - w / 2 + .499 * w, cz - .53 * h, .0562, .045
    plate(d, rrect(ew + .008, eh + .008, .003), (ex, UNIT_Y - .003, ez), .003, 'Plastic', .001, inner=rrect(ew, eh, .0015), back=False)
    quad(d, (ex, UNIT_Y - .0006, ez), ew, eh, 'LedRed', luv('led19'))
    conn = Vector((x - w / 2 + .88 * w, UNIT_Y, cz - .69 * h))
    lathe(d, [(.012, 0), (.012, .006), (.0105, .008), (.0105, .016), (.008, .018), (.006, .018), (.006, .026), (0, .026)], conn, (0, -1, 0), 16, 'Chrome', wear=.3)
    # microphone hook
    box(d, (.70, PANEL_Y - .006, 1.305), (.022, .012, .03), 'Steel', .002)
    # steering column, shroud, dash clamp
    cyl(d, HUB - AXIS * .5, HUB - AXIS * .028, .024, 20, 'DashBlack')
    cyl(d, HUB - AXIS * .17, HUB - AXIS * .03, .036, 24, 'Plastic', .004)
    cyl(d, HUB - AXIS * .30, HUB - AXIS * .20, .041, 20, 'DashBlack', .004)
    for s in (.215, .285): cyl(d, HUB - AXIS * (s + .005), HUB - AXIS * (s - .005), .044, 20, 'Steel', .001)
    # firewall, floor, tunnel, heater box
    dash = d; d = Part(PREFIX + 'CabFloor')
    box(d, (0, .315, .87), (1.55, .02, .56), 'DashBlack', .003)
    for x in (-.55, -.18, .2, .56): box(d, (x, .302, .87), (.012, .012, .5), 'DashBlack', .004)
    box(d, (0, -.65, .59), (1.55, 1.95, .02), 'DashBlack', .003)
    # under-dash harness, fuse box and column bracket (seen when the player looks down)
    for k, (x0, x1, sag) in enumerate(((-.66, -.50, .05), (-.36, -.12, .07), (-.08, .22, .06))):
        pts = [(x0 + (x1 - x0) * i / 8, .20 + .012 * k, 1.118 - sag * math.sin(math.pi * i / 8)) for i in range(9)]
        tube(d, pts, .006 + .002 * (k % 2), 6, 'Rubber')
    box(d, (-.66, .297, 1.0), (.12, .03, .085), 'Plastic', .006)
    for i in range(2): box(d, (-.66, .281, .985 + i * .03), (.09, .004, .012), 'Steel', .001)
    box(d, (-.41, .215, 1.105), (.11, .15, .008), 'Steel', .002, rot=Euler((math.radians(34), 0, 0)))
    box(d, (.055, -.45, .64), (.34, 1.5, .11), 'DashBlack', .03, 3)
    box(d, (.44, .25, .96), (.46, .12, .22), 'DashBlack', .012, 2)             # glovebox body under the dash
    g = dash                                                                    # its door, latch, hinge and plates (Cab part: it has the label slot)
    plate(g, rrect(.40, .17, .012), (.44, .184, .962), .007, 'DashBlack', .0025, wear=.9)
    plate(g, rrect(.37, .14, .008), (.44, .1815, .962), .003, 'DashBlack', .0015, inner=rrect(.345, .115, .005), back=False, wear=.9)   # pressed frame
    lathe(g, [(.017, 0), (.017, .003), (.013, .006), (.013, .011), (.010, .013), (0, .013)], (.44, .184, 1.028), (0, -1, 0), 16, 'Chrome', wear=.4)   # push-button latch
    box(g, (.44, .1695, 1.028), (.012, .002, .003), 'DashBlack', 0)                                                                    # key slot
    cyl(g, (.25, .181, .876), (.63, .181, .876), .0055, 8, 'Steel')                                                                    # piano hinge
    for x in (.30, .44, .58): cyl(g, (x - .03, .181, .876), (x + .03, .181, .876), .0075, 8, 'Steel', .001)
    plate(g, rrect(.118, .0745, .003), (.345, .1826, .958), .0015, 'Steel', .0004); quad(g, (.345, .1823, .958), .114, .0717, 'Labels', luv('vin'))
    for sx in (-1, 1):
        for sz in (-1, 1): rivet(g, (.345 + sx * .053, .1826, .958 + sz * .0315), r=.0024, mat='Steel')
    quad(g, None, .105, .0595, 'Labels', luv('tyre'), M=Matrix.Translation((.535, .1836, .955)) @ Matrix.Rotation(math.radians(-2.5), 4, 'Y'))
    for x in (.24, .64): box(d, (x, .25, 1.095), (.03, .10, .05), 'Steel', .003)   # hangers to the dash lip
    # r12 harness: loom to the fuse box, speedometer cable, heater hoses, taped joins and a couple of loose wires
    tube(d, [(-.04, .15, 1.24), (-.04, .22, 1.16), (-.10, .28, 1.06), (-.14, .303, .95)], .007, 6, 'Rubber')
    for hx in (.30, .36): tube(d, [(hx, .303, 1.04), (hx, .27, 1.085), (hx + .05, .25, 1.10), (hx + .10, .25, 1.085)], .013, 7, 'Rubber')
    tube(d, [(-.50, .212, 1.10), (-.56, .25, 1.07), (-.63, .285, 1.045)], .010, 6, 'Rubber')
    for k, (x0, x1, sag, col) in enumerate(((-.60, -.30, .10, 'Plastic'), (-.20, .16, .12, 'Rubber'), (.10, .22, .04, 'Plastic'))):
        tube(d, [(x0 + (x1 - x0) * i / 8, .175 + .01 * k, 1.118 - sag * math.sin(math.pi * i / 8) ** .8) for i in range(9)], .0035, 5, col)
    for x, z in ((-.58, 1.079), (-.24, 1.052), (.07, 1.061), (-.43, 1.098)): cyl(d, (x - .011, .204, z), (x + .011, .204, z), .0105, 8, 'BarGrey')   # tape wraps
    for side in (-1, 1):
        fx = side * .47 if side < 0 else .50
        box(d, (fx, -.1, .603), (.5, .7, .008), 'Rubber', .003)
        for i in range(14): box(d, (fx, -.42 + i * .05, .609), (.44, .014, .006), 'Rubber', .0015)
        plate(d, rrect(.52, .72, .03), None, .008, 'Rubber', .003, inner=rrect(.485, .685, .02), back=False, wear=.9,
              M=Matrix.Translation((fx, -.1, .613)) @ Matrix.Rotation(math.radians(-90), 4, 'X'))                    # raised moulded rim
    box(d, (-.46, -.06, .6115), (.30, .20, .009), 'Rubber', .004, wear=.95)                                           # driver's heel pad, worn
    for i in range(9): box(d, (-.585 + i * .031, -.06, .617), (.011, .17, .004), 'Rubber', .001, wear=1.)
    # lever boots
    for bx, by, s in ((-.02, -.2, 1.), (.15, -.1, .78)):
        box(d, (bx, by, .697), (.17 * s, .17 * s, .006), 'Steel', .0015)
        for sx in (-1, 1):
            for sy in (-1, 1): rivet(d, (bx + sx * .072 * s, by + sy * .072 * s, .70), (0, 0, 1), .0036, 'Steel')
        prof = [(.074, 0), (.077, .012), (.06, .02), (.066, .032), (.048, .04), (.054, .052), (.036, .06), (.041, .07), (.023, .08), (.023, .094), (0, .094)]
        lathe(d, [(r * s, h * s) for r, h in prof], (bx, by, .70), (0, 0, 1), 20, 'Rubber', wear=.3)
    d = dash
    # interior rear-view mirror on the existing live-mirror anchor
    n = Vector((-.3337, -.9263, -.175)).normalized(); c = Vector((-.0004, -.176112, 1.91479))
    Y = -n; X = Y.cross(Vector((0, 0, 1))).normalized(); Z = X.cross(Y)
    R = Matrix((X, Y, Z)).transposed().to_4x4()
    plate(d, rrect(.222, .074, .022), None, .024, 'Plastic', .004, M=Matrix.Translation(c + n * .003) @ R)
    quad(d, None, .200, .054, 'MirrorRear', M=Matrix.Translation(c + n * .0036) @ R)
    tube(d, [c - n * .02, c - n * .05 + Vector((0, 0, .03)), WS @ Vector((0, -.02, WS_H - .03))], .006, 8, 'Plastic')
    return d


def build_controls():
    kx, kz = KEY
    key = Part(PREFIX + 'IgnitionKey', (kx, PANEL_Y - .009, kz))
    box(key, (kx, PANEL_Y - .014, kz), (.0022, .012, .008), 'Steel', 0)
    plate(key, rrect(.026, .024, .008), (kx - .0015, PANEL_Y - .033, kz), .003, 'Steel', .0008, rot=Euler((0, 0, math.radians(90))))
    for i, x in enumerate(TOGGLES):
        t = Part(PREFIX + 'Toggle%d' % i, (x, PANEL_Y - .007, TOGGLE_Z))
        a = Vector((x, PANEL_Y - .007, TOGGLE_Z)); dirn = Vector((0, -math.cos(math.radians(28)), -math.sin(math.radians(28))))
        tube(t, [a, a + dirn * .012, a + dirn * .024], .003, 8, 'Chrome', radii=[.0026, .0032, .0042], wear=.3)
        lathe(t, [(.0042, 0), (.003, .003), (0, .0035)], a + dirn * .024, dirn, 8, 'Chrome', wear=.3)
    sw = Part(PREFIX + 'SwitchLights', (-.708, PANEL_Y - .009, 1.305))
    box(sw, (-.708, PANEL_Y - .012, 1.305), (.034, .012, .034), 'Plastic', .003, rot=Euler((math.radians(-7), 0, 0)))
    quad(sw, None, .024, .024, 'Labels', luv('lights'), M=Matrix.Translation((-.708, PANEL_Y - .0185, 1.305)) @ Euler((math.radians(-7), 0, 0)).to_matrix().to_4x4())
    pull = Part(PREFIX + 'KnobPull', (-.708, PANEL_Y - .003, 1.20))
    lathe(pull, [(.0045, 0), (.0045, .018), (.011, .02), (.015, .026), (.015, .032), (.012, .036), (0, .037)], (-.708, PANEL_Y - .003, 1.20), (0, -1, 0), 20, 'Chrome', wear=.3)
    x, z, w, h = RADIO['x'], RADIO['z'], RADIO['w'], RADIO['h']
    for name, u in (('RadioKnobVolume', .114), ('RadioKnobTune', .909)):
        c = (x - w / 2 + u * w, UNIT_Y, z + h / 2 - .60 * h); k = Part(PREFIX + name, c); knob(k, c, .0155, .022)
    x, z, w, h = CB['x'], CB['z'], CB['w'], CB['h']
    c = (x - w / 2 + .704 * w, UNIT_Y, z + h / 2 - .64 * h); k = Part(PREFIX + 'CBKnobSquelch', c); knob(k, c, .0135, .02)
    # handheld microphone on its hook, coiled lead
    mc = Vector((.70, PANEL_Y - .03, 1.262)); mic = Part(PREFIX + 'CBMic', mc)
    plate(mic, rrect(.07, .1, .014), (mc.x, mc.y - .016, mc.z), .032, 'Plastic', .005)
    for i in range(7): box(mic, (mc.x, mc.y - .017, mc.z + .03 - i * .0075), (.05, .003, .0035), 'Plastic', .0008)
    box(mic, (mc.x - .038, mc.y, mc.z + .008), (.008, .016, .044), 'Plastic', .002)            # push-to-talk bar
    cyl(mic, (mc.x, mc.y, mc.z - .05), (mc.x, mc.y, mc.z - .064), .007, 10, 'Rubber')         # strain relief
    cord = Part(PREFIX + 'CBCord')
    p0 = Vector((x - w / 2 + .88 * w, UNIT_Y - .03, z + h / 2 - .69 * h)); p2 = Vector((mc.x, mc.y, mc.z - .064)); p1 = Vector((.655, .03, .93))
    pts = [p0 + Vector((0, .006, 0)), p0]; turns, per = 30, 10; path = []
    for i in range(turns * per + 1):
        t = i / (turns * per); c = (1 - t) ** 2 * p0 + 2 * t * (1 - t) * p1 + t * t * p2
        tan = (2 * (1 - t) * (p1 - p0) + 2 * t * (p2 - p1)).normalized()
        u = tan.cross(Vector((1, 0, 0))).normalized(); v = tan.cross(u)
        a = 2 * math.pi * i / per; rad = .0085 * min(1, i / per, (turns * per - i) / per)
        path.append(c + rad * (math.cos(a) * u + math.sin(a) * v))
    tube(cord, pts + path + [p2, p2 + Vector((0, 0, .004))], .0027, 5, 'Rubber')
    # stalk on the column
    base = HUB - AXIS * .105 + Vector((-.03, 0, 0)); stalk = Part(PREFIX + 'TurnStalk', base)
    tip = base + Vector((-.15, -.012, .012))
    tube(stalk, [base, base.lerp(tip, .5), tip], .0045, 8, 'Steel')
    lathe(stalk, [(.0045, 0), (.0085, .004), (.0085, .03), (.006, .034), (0, .035)], tip, tip - base, 12, 'Plastic', wear=.4)
    # pedals
    for name, px in (('PedalClutch', -.60), ('PedalBrake', -.46)):
        hinge = Vector((px, .27, 1.05)); p = Part(PREFIX + name, hinge); pad = Vector((px, -.01, .775))
        bar(p, [hinge, (px, .225, .93), (px, .16, .835), (px, .06, .785), pad + Vector((0, .02, .008))], .030, .012, 'DashBlack', wear=.75)
        cyl(p, hinge - Vector((.03, 0, 0)), hinge + Vector((.03, 0, 0)), .016, 10, 'Steel', .002)
        R = Euler((math.radians(-37), 0, 0)); Rm = R.to_matrix()
        box(p, pad, (.108, .028, .080), 'Rubber', .005, rot=R, wear=.8)
        box(p, pad + Rm @ Vector((0, .016, 0)), (.100, .005, .072), 'DashBlack', .0015, rot=R)
        for i in range(6): box(p, pad + Rm @ Vector((0, -.0155, -.0275 + i * .011)), (.086, .005, .0052), 'Rubber', .001, rot=R, wear=1.)
        for sx in (-1, 1): box(p, pad + Rm @ Vector((sx * .049, -.0155, 0)), (.006, .005, .072), 'Rubber', .001, rot=R, wear=1.)
    gas = Part(PREFIX + 'PedalGas', (-.30, .03, .615)); R = Euler((math.radians(-42), 0, 0)); gc = Vector((-.30, .085, .70))
    box(gas, gc, (.072, .024, .185), 'Rubber', .005, rot=R, wear=.8)
    box(gas, gc + R.to_matrix() @ Vector((0, .014, 0)), (.064, .005, .176), 'DashBlack', .0015, rot=R)
    for i in range(11): box(gas, gc + R.to_matrix() @ Vector((0, -.0135, -.07 + i * .014)), (.058, .005, .0055), 'Rubber', .001, rot=R, wear=1.)
    tube(gas, [gc + Vector((0, .012, .02)), (-.30, .22, .80), (-.30, .30, .84)], .008, 6, 'DashBlack')
    cyl(gas, (-.345, .03, .618), (-.255, .03, .618), .012, 8, 'DashBlack', .002)                           # floor hinge
    # gear and transfer levers
    for name, b, tip, r, lab in (('GearLever', (-.02, -.2, .77), (-.02, -.31, 1.045), .031, True), ('TransferLever', (.15, -.1, .755), (.155, -.165, .915), .023, False)):
        b, tip = Vector(b), Vector(tip); L = Part(PREFIX + name, b); mid = b.lerp(tip, .55) + Vector((0, .018, 0))
        tube(L, [b, b.lerp(mid, .5), mid, mid.lerp(tip, .5), tip], .0075, 10, 'Steel', radii=[.009, .0085, .008, .0075, .007])
        ax = Vector((0, -.5, .866)); prof = []
        for i in range(9):
            a = math.radians(-90 + i * 16.5); prof.append((max(0, r * math.cos(a)), r * math.sin(a)))
        prof += [(r * .62, r * .80), (0, r * .80)]
        prof[0] = (0, -r)
        lathe(L, prof, tip, ax, 20, 'Plastic', wear=.45)
        lathe(L, [(.011, 0), (.013, .012), (.009, .016), (.009, .0)], tip - ax * (r + .012), ax, 12, 'Steel', wear=.3)
        if lab:
            Rm = Euler((math.radians(-60), 0, 0)).to_matrix().to_4x4()
            quad(L, None, r * 1.2, r * 1.2, 'Labels', luv('shift'), M=Matrix.Translation(tip + ax * (r * .80 + .0004)) @ Rm)
    # wipers, parked low and flush against the outside of the glass
    for name, x0, xc in (('WiperL', -.39, -.15), ('WiperR', .18, .40)):
        piv = WS @ Vector((x0, .028, -.05)); w = Part(PREFIX + name, piv)
        cyl(w, WS @ Vector((x0, .0, -.05)), WS @ Vector((x0, .034, -.05)), .009, 10, 'Plastic')
        tube(w, [piv, WS @ Vector((x0 + .05, .025, -.005)), WS @ Vector((xc - .04, .021, .06)), WS @ Vector((xc, .019, .072))], .004, 6, 'Plastic')
        Rw = WS.to_3x3()
        box(w, WS @ Vector((xc, .0045, .072)), (.40, .008, .011), 'Rubber', .0015, rot=Rw)
        box(w, WS @ Vector((xc, .0125, .072)), (.38, .005, .006), 'Plastic', .001, rot=Rw)
        for sx in (-1, 1):
            tube(w, [WS @ Vector((xc + sx * .14, .014, .072)), WS @ Vector((xc + sx * .07, .020, .072)), WS @ Vector((xc, .020, .072))], .0025, 5, 'Plastic')


def build_steering():
    s = Part(PREFIX + 'Steering', HUB); bm = nbm()
    R, tube_r, rim_z = .185, .018, .042
    # rim
    seg, sides = 56, 10; rings = []
    for i in range(seg):
        a = 2 * math.pi * i / seg; ring = []
        for k in range(sides):
            b = 2 * math.pi * k / sides; rr = R + tube_r * math.cos(b)
            ring.append(bm.verts.new((rr * math.cos(a), rr * math.sin(a), rim_z + tube_r * math.sin(b))))
        rings.append(ring)
    for i in range(seg):
        A, B = rings[i], rings[(i + 1) % seg]
        for k in range(sides):
            j = (k + 1) % sides; bm.faces.new((A[k], B[k], B[j], A[j]))
    put(s, bm, 'Vinyl', None, .9)
    # hub with a large domed pad
    lathe(s, [(0, -.034), (.046, -.034), (.062, -.02), (.068, .004), (.068, .012), (.064, .016)], (0, 0, 0), (0, 0, 1), 36, 'Plastic', wear=.3)
    lathe(s, [(.064, .016), (.063, .024), (.054, .031), (.034, .0355), (0, .037)], (0, 0, 0), (0, 0, 1), 36, 'Vinyl', wear=.2)
    # three drilled flat spokes, T layout so the upper half stays open for the gauges
    s0, s1, t = .058, R - tube_r * .55, .0042; cells = 3; cl = (s1 - s0) / cells
    for phi in (180, 0, 270):
        bm = nbm(); lay = bm.faces.layers.float['wearf']
        hw = lambda q: .030 + (.0185 - .030) * (q - s0) / (s1 - s0)
        zz = lambda q: .006 + (rim_z - .006) * max(0., (q - s0) / (s1 - s0)) ** .8
        made = {}
        def vert(q, b, top):
            keyv = (round(q, 6), round(b, 6), top)
            if keyv not in made: made[keyv] = bm.verts.new((q, b, zz(q) + (t / 2 if top else -t / 2)))
            return made[keyv]
        for c in range(cells):
            sc = s0 + (c + .5) * cl; rh = (.0115, .0098, .0082)[c]; per, hole = [], []
            for i in range(12):
                a = math.radians(15 + 30 * i); m = max(abs(math.cos(a)), abs(math.sin(a)))
                q = sc + math.cos(a) / m * cl / 2
                per.append((q, math.sin(a) / m * hw(q))); hole.append((sc + rh * math.cos(a), rh * math.sin(a)))
            for i in range(12):
                j = (i + 1) % 12
                pT = [vert(*per[i], True), vert(*per[j], True), vert(*hole[j], True), vert(*hole[i], True)]
                pB = [vert(*per[i], False), vert(*per[j], False), vert(*hole[j], False), vert(*hole[i], False)]
                bm.faces.new(pT); bm.faces.new(list(reversed(pB)))
                f = bm.faces.new((pT[3], pT[2], pB[2], pB[3])); f[lay] = 1.
                sq = []
                for k in (i, j):
                    ak = math.radians(15 + 30 * k); mk = max(abs(math.cos(ak)), abs(math.sin(ak))); sq.append((math.cos(ak) / mk, math.sin(ak) / mk))
                long_edge = abs(sq[0][1]) > .999 and abs(sq[1][1]) > .999 and sq[0][1] * sq[1][1] > 0
                end_edge = abs(sq[0][0]) > .999 and abs(sq[1][0]) > .999 and sq[0][0] * sq[1][0] > 0 and ((c == 0 and sq[0][0] < 0) or (c == cells - 1 and sq[0][0] > 0))
                if long_edge or end_edge:   # closed solid, so the normals can be made consistent below
                    f = bm.faces.new((pT[0], pB[0], pB[1], pT[1])); f[lay] = 1.
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        put(s, bm, 'Plastic', Matrix.Rotation(math.radians(phi), 4, 'Z'))
    for f in s.bm.faces: pass
    bmesh.ops.transform(s.bm, matrix=Vector((0, 0, 1)).rotation_difference(AXIS).to_matrix().to_4x4(), verts=s.bm.verts)
    bmesh.ops.translate(s.bm, vec=HUB, verts=s.bm.verts)


def slab(part, depth=.0005, uv=(4 / 512, 1 - 4 / 256)):
    """Give a flat live face a dark back, so its bounds have depth (the importer refuses flat bounds)."""
    bm = part.bm; lay = bm.loops.layers.uv['UVMap']
    for face in list(bm.faces):
        back = bm.faces.new([bm.verts.new(v.co + Vector((0, depth, 0))) for v in reversed(face.verts)])
        back.material_index = face.material_index
        for loop in back.loops: loop[lay].uv = uv


def build_faces():
    for name, g in DIALS.items():
        p = Part(PREFIX + name + 'Face')
        disc(p, (g['x'], FACE_Y, g['z']), g['r'], 'LiveAtlas', (g['px'][0] / 512, 1 - g['px'][1] / 256), (g['pr'] / 512, g['pr'] / 256), 48)
        slab(p)
        n = Part('Preview needle ' + name, export=False); a = math.radians(-118 if name == 'Speed' else -20)
        L = g['r'] * .82
        box(n, (g['x'] + math.sin(a) * L / 2, FACE_Y - .003, g['z'] + math.cos(a) * L / 2), (.0025, .001, L), 'LedRed', 0, rot=Euler((0, a, 0)))
    p = Part(PREFIX + 'RadioFace')
    x, z, w, h = RADIO['x'], RADIO['z'], RADIO['w'], RADIO['h']
    quad(p, (x - w / 2 + .5135 * w, UNIT_Y - .0008, z + h / 2 - .487 * h), .225, .225 * 64 / 260, 'LiveAtlas', live_uv(70, 176, 330, 240))
    quad(p, (CLOCK['x'], PANEL_Y - .0094, CLOCK['z']), CLOCK['w'], CLOCK['h'], 'LiveAtlas', live_uv(384, 178, 500, 238))
    slab(p)


def build_seats():
    s = Part(PREFIX + 'Seats')
    for x in (-.41, .41):
        box(s, (x, -.71, .685), (.39, .42, .17), 'DashBlack', .012)
        Rc = Euler((math.radians(5), 0, 0)); cc = Vector((x, -.69, .86))
        box(s, cc, (.45, .46, .15), 'Vinyl', .045, 3, rot=Rc)
        for i in range(6):
            box(s, cc + Rc.to_matrix() @ Vector((-.145 + i * .058, -.01, .072)), (.052, .34, .03), 'Vinyl', .012, 2, rot=Rc, wear=.88)
        Rb = Euler((math.radians(13), 0, 0)); bc = Vector((x, -1.01, 1.185))
        box(s, bc, (.45, .13, .54), 'Vinyl', .055, 3, rot=Rb)
        box(s, bc + Rb.to_matrix() @ Vector((0, -.02, .235)), (.40, .12, .10), 'Vinyl', .045, 3, rot=Rb, wear=.9)   # rolled top
        for i in range(6):
            box(s, bc + Rb.to_matrix() @ Vector((-.145 + i * .058, -.062, -.05)), (.052, .03, .36), 'Vinyl', .012, 2, rot=Rb, wear=.88)
        # welted piping along the top edges of the cushion and round the face of the back, as sewn vinyl has
        ring = [Vector((px, pz, 0)) for px, pz in rrect(.42, .43, .045, 3)]
        tube(s, [cc + Rc.to_matrix() @ Vector((q.x, q.y, .066)) for q in ring + ring[:1]], .007, 6, 'Vinyl', cap=False, wear=1.)
        ring = [Vector((px, 0, pz)) for px, pz in rrect(.42, .51, .055, 3)]
        tube(s, [bc + Rb.to_matrix() @ Vector((q.x, -.056, q.z)) for q in ring + ring[:1]], .007, 6, 'Vinyl', cap=False, wear=1.)
        for dx in (-.195, .195):                                                                # side bolsters
            box(s, cc + Rc.to_matrix() @ Vector((dx, 0, .03)), (.065, .44, .14), 'Vinyl', .03, 3, rot=Rc, wear=.92)
            box(s, bc + Rb.to_matrix() @ Vector((dx, -.03, -.02)), (.065, .12, .50), 'Vinyl', .03, 3, rot=Rb, wear=.92)
        box(s, bc + Rb.to_matrix() @ Vector((0, -.012, .33)), (.28, .11, .16), 'Vinyl', .045, 3, rot=Rb, wear=.9)   # headrest
        # r12: pale thread along the pleats and inside the piping, as sewn vinyl has
        for i in range(7):
            px = -.174 + i * .058
            tube(s, [cc + Rc.to_matrix() @ Vector((px, y, .0775)) for y in (-.17, 0, .15)], .0024, 4, 'BarGrey', cap=False, wear=.15)
            tube(s, [bc + Rb.to_matrix() @ Vector((px, -.0675, z)) for z in (-.22, -.05, .12)], .0024, 4, 'BarGrey', cap=False, wear=.15)
        tube(s, [bc + Rb.to_matrix() @ Vector((px, -.0685, pz)) for px, pz in ((-.10, .30), (-.10, .36), (.10, .36), (.10, .30), (-.10, .30))], .0022, 4, 'BarGrey', cap=False, wear=.15)   # headrest panel
        for dx in (-.15, .15): box(s, (x + dx, -.71, .607), (.035, .46, .014), 'Steel', .003)      # slide rails
        lathe(s, [(.022, 0), (.022, .012), (.016, .018), (0, .018)], (x + (.230 if x > 0 else -.230), -.95, .84), (1 if x > 0 else -1, 0, 0), 12, 'Plastic', wear=.5)


def build_shell(provisional=True, nose=2.0, tilt=-1.6, bonnet=True, scuttle=None, scuttle_back=.455):
    """Windscreen frame, cowl and bonnet; with provisional=True also stand-in slabs for the body (milestone 2 replaces them)."""
    b = Part(PREFIX + 'CabShell')
    W, H = 1.49, WS_H
    plate(b, rrect(W + .052, H + .052, .07, 5), None, .024, 'Cream', .003, inner=rrect(W - .036, H - .036, .048, 5), M=WS @ Matrix.Translation((0, -.012, H / 2)))
    plate(b, rrect(W - .036, H - .036, .048, 5), None, .012, 'Rubber', .002, inner=rrect(W - .066, H - .066, .036, 5), M=WS @ Matrix.Translation((0, -.006, H / 2)))
    quad(b, None, W - .058, H - .058, 'Glass', M=WS @ Matrix.Translation((0, 0, H / 2)))
    nrm = WS.to_3x3() @ Vector((0, -1, 0))
    line = rrect(W + .008, H + .008, .06, 3); count = 0
    for i, (x, z) in enumerate(line):
        nx, nz = line[(i + 1) % len(line)]; seglen = math.hypot(nx - x, nz - z); steps = max(1, round(seglen / .125))
        for k in range(steps):
            f = k / steps
            if seglen < .05 and k: continue
            rivet(b, WS @ Vector((x + (nx - x) * f, -.012, H / 2 + z + (nz - z) * f)), nrm, .0046, 'Steel'); count += 1
    if scuttle is None:
        box(b, (0, .385, 1.425), (1.60, .15, .11), 'Cream', .02, 3)                   # cowl
    else:
        # r15 (JEEP2-ROUND2: the cowl too high): a low scuttle level with the bonnet's back edge, and the fixed screen (its glass still
        # starts at 1.48: wipers, mirrors and dash keep their anchors) stands on it on a deep lower rail, as a fold-down screen frame does
        box(b, (0, (.31 + scuttle_back) / 2, (1.31 + scuttle) / 2), (1.60, scuttle_back - .31, scuttle - 1.31), 'Cream', .012, 2)
        zl = (scuttle - .012 - 1.48) / math.cos(RAKE)                                  # the rail's foot, a centimetre into the scuttle
        plate(b, rrect(W + .052 - .03, -zl - .004, .018), None, .030, 'Cream', .003, M=WS @ Matrix.Translation((0, -.012, (zl - .004) / 2)))
    mid, length = (.44 + nose) / 2, nose - .44; Rh = Euler((math.radians(tilt), 0, 0)); drop = math.sin(math.radians(-tilt - 1.6)) * length / 2
    if bonnet: box(b, (0, mid, 1.355 - drop), (1.50, length, .17), 'Cream', .035, 3, rot=Rh)  # bonnet (jeep2_body.py lofts its own)
    for side in (-1, 1):
        if provisional:
            box(b, (side * .80, .17, 1.04), (.05, .34, .90), 'Cream', .012, 2)       # hinge pillar
            box(b, (side * .80, -.55, .665), (.05, 1.10, .17), 'Cream', .012, 2)     # sill
            box(b, (side * .80, -1.36, .92), (.05, .54, .68), 'Cream', .012, 2)      # rear quarter
        if bonnet: box(b, (side * .79, mid, 1.30 - drop), (.12, length, .14), 'Cream', .04, 3, rot=Rh)   # wing top
    if provisional: box(b, (0, -1.63, .92), (1.60, .04, .68), 'Cream', .01, 2)
    if bonnet: box(b, (0, mid, 1.438 - drop), (.52, length - .12, .022), 'Cream', .009, 2, rot=Rh)            # pressed centre of the bonnet
    for x in (-.5, .5) if bonnet else (): box(b, (x, .50, 1.452), (.07, .05, .012), 'Steel', .003)       # bonnet hinges
    vz, vy = (1.481, .40) if scuttle is None else (scuttle + .001, .421)
    box(b, (0, vy, vz), (.56, .075 if scuttle is None else .05, .004), 'Plastic', .001)                       # cowl vent
    for i in range(16): box(b, (-.255 + i * .034, vy, vz + .003), (.022, .06 if scuttle is None else .04, .004), 'Cream', .001)
    for side in (-1, 1):
        if provisional:
            for i in range(6): rivet(b, (side * .774, .04 + i * .05, 1.40), (-side, 0, 0), .0048, 'Cream')
    return b


# ---------------------------------------------------------------- materials
WEEP = [6., -2.2]   # gain and offset of the weep lookup


def materials():
    made = {}

    def worn(name, base, rough, metal=0., edge=(.3, .3, .3), edge_metal=0., wear=.5, chips=.3, dust=.4, bump=.3, bscale=900., dustcol=(.30, .235, .15), ground=0., vary=.2,
             rust=0., fade=0., streak=0., crack=0., weep=0., rustcol=(.17, .065, .022), fadecol=(.70, .66, .55)):
        m = bpy.data.materials.new('M_Jeep2_' + name); m.use_nodes = True; nt = m.node_tree; N, L = nt.nodes, nt.links; p = N['Principled BSDF']

        def node(kind, **kw):
            n = N.new(kind)
            for k, v in kw.items(): setattr(n, k, v)
            return n

        def math_(op, a, b=None, c=None, clamp=False):
            n = node('ShaderNodeMath', operation=op, use_clamp=clamp)
            for i, x in enumerate((a, b, c)):
                if x is None: continue
                if isinstance(x, (int, float)): n.inputs[i].default_value = x
                else: L.new(x, n.inputs[i])
            return n.outputs[0]

        def mixc(f, a, b):
            n = node('ShaderNodeMix', data_type='RGBA')
            for idx, x in ((0, f), (6, a), (7, b)):
                if isinstance(x, (int, float)): n.inputs[idx].default_value = x
                elif isinstance(x, tuple): n.inputs[idx].default_value = (*x, 1)
                else: L.new(x, n.inputs[idx])
            return n.outputs[2]

        tc = node('ShaderNodeTexCoord')

        def noise(scale, detail=4.):
            n = node('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = detail
            L.new(tc.outputs['Object'], n.inputs['Vector']); return n.outputs[0]

        att = node('ShaderNodeAttribute', attribute_name='Wear'); sep = node('ShaderNodeSeparateColor'); L.new(att.outputs['Color'], sep.inputs[0])
        big, mid, fine, chip = noise(6, 5), noise(48, 4), noise(bscale, 2), noise(230, 3)

        def runs(sx, sz):   # noise drawn out along Z: runs and weeps
            mp = node('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (sx, sx, sz); L.new(tc.outputs['Object'], mp.inputs['Vector'])
            n = node('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 1.; n.inputs['Detail'].default_value = 3.; L.new(mp.outputs[0], n.inputs['Vector']); return n.outputs[0]
        breakup = math_('MULTIPLY', math_('ADD', mid, chip), .5)
        edge_mask = math_('MULTIPLY', math_('SUBTRACT', math_('MULTIPLY', sep.outputs[0], breakup), .62 - .2 * wear), 6., clamp=True)
        chip_mask = math_('MULTIPLY', math_('SUBTRACT', chip, .76 - .12 * chips), 16., clamp=True)
        worn_mask = math_('MAXIMUM', edge_mask, chip_mask)
        ao = node('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .07; ao.samples = 8
        geo = node('ShaderNodeNewGeometry'); xyz = node('ShaderNodeSeparateXYZ'); L.new(geo.outputs['Normal'], xyz.inputs[0])
        up = math_('MAXIMUM', xyz.outputs[2], 0.)
        cavity = math_('POWER', math_('SUBTRACT', 1., ao.outputs['AO']), 1.6)
        dust_mask = math_('MULTIPLY', math_('ADD', math_('ADD', math_('MULTIPLY', cavity, 1.4), math_('MULTIPLY', up, .55)), math_('MULTIPLY_ADD', big, .9, -.5)), dust, clamp=True)
        if ground:   # road dust thrown up on the lower body and the wheels (object Z is the truck's Z, or the hub's)
            oz = node('ShaderNodeSeparateXYZ'); L.new(tc.outputs['Object'], oz.inputs[0])
            low = math_('MULTIPLY', math_('SUBTRACT', 1.02, oz.outputs[2]), 1.6, clamp=True)
            dust_mask = math_('ADD', dust_mask, math_('MULTIPLY', math_('MULTIPLY', low, math_('ADD', big, .25)), ground), clamp=True)
        c0 = mixc(big, tuple(v * (1 - 1.1 * vary) for v in base), tuple(min(1, v * (1 + .9 * vary)) for v in base))
        extra_rough = 0.; crack_mask = None
        if fade:     # sun on the upward faces: chalky, yellowed, matt patches
            fade_mask = math_('MULTIPLY', math_('MULTIPLY', math_('POWER', up, .7), math_('MULTIPLY_ADD', noise(2.3, 4), 2.2, -.55, clamp=True)), fade, clamp=True)
            c0 = mixc(fade_mask, c0, fadecol); extra_rough = math_('MULTIPLY', fade_mask, .30)
        c1 = mixc(worn_mask, c0, edge)
        if crack:    # cracked vinyl: pale foam showing in a crazed net where the wear is
            vor = node('ShaderNodeTexVoronoi', feature='DISTANCE_TO_EDGE'); vor.inputs['Scale'].default_value = 170.; L.new(tc.outputs['Object'], vor.inputs['Vector'])
            line = math_('MULTIPLY', math_('SUBTRACT', .09, vor.outputs['Distance']), 25., clamp=True)
            crack_mask = math_('MULTIPLY', math_('MULTIPLY', line, math_('MULTIPLY_ADD', math_('ADD', big, mid), 3., -3.2, clamp=True)), crack, clamp=True)
            c1 = mixc(crack_mask, c1, (.05, .042, .033))
        run = runs(60, 2.2); rust_mask = 0.
        if rust:     # rust creeping out of seams and from under hardware
            crev = math_('MULTIPLY_ADD', math_('SUBTRACT', 1., ao.outputs['AO']), 2.6, -.75, clamp=True)   # the one occlusion lookup serves dust and rust (a second one doubled the bake time)
            patch = math_('MULTIPLY_ADD', big, 5., -2.35, clamp=True)
            rust_mask = math_('MULTIPLY', math_('MULTIPLY', math_('MULTIPLY', crev, patch), math_('MULTIPLY_ADD', run, 2.4, -.55, clamp=True)), rust)
        if weep:     # r13: rust running down from whatever hangs just above on an upright panel: an occlusion lookup tilted upwards
            tilt = node('ShaderNodeVectorMath', operation='ADD'); L.new(geo.outputs['Normal'], tilt.inputs[0]); tilt.inputs[1].default_value = (0, 0, .9)
            aim = node('ShaderNodeVectorMath', operation='NORMALIZE'); L.new(tilt.outputs[0], aim.inputs[0])
            above = node('ShaderNodeAmbientOcclusion'); above.inputs['Distance'].default_value = .10; above.samples = 8; L.new(aim.outputs[0], above.inputs['Normal'])
            hang = math_('MULTIPLY_ADD', math_('SUBTRACT', 1., above.outputs['AO']), WEEP[0], WEEP[1], clamp=True)
            flat = math_('POWER', math_('SUBTRACT', 1., math_('ABSOLUTE', xyz.outputs[2])), 3.)
            rust_mask = math_('MAXIMUM', rust_mask, math_('MULTIPLY', math_('MULTIPLY', math_('MULTIPLY', hang, flat), math_('MULTIPLY_ADD', run, 3., -.9, clamp=True)), weep))
        c1 = mixc(math_('MULTIPLY', rust_mask, .8), c1, mixc(mid, rustcol, tuple(v * 1.9 for v in rustcol)))
        if streak:   # rain-washed dirt running down the upright panels
            upright = math_('SUBTRACT', 1., math_('ABSOLUTE', xyz.outputs[2]))
            smask = math_('MULTIPLY', math_('MULTIPLY', math_('POWER', upright, 3.), math_('MULTIPLY_ADD', runs(34, 1.1), 3.4, -1.75, clamp=True)), streak)
            dust_mask = math_('ADD', dust_mask, smask, clamp=True)
        c2 = mixc(math_('MULTIPLY', dust_mask, .7), c1, dustcol)
        L.new(c2, p.inputs['Base Color']); c2.node.name = 'BAKE_base'
        r0 = math_('ADD', math_('MULTIPLY_ADD', mid, .22, rough - .11), math_('MULTIPLY_ADD', big, .26, -.13))
        r0 = math_('ADD', math_('ADD', r0, extra_rough), math_('MULTIPLY', rust_mask, .4)) if rust or weep else math_('ADD', r0, extra_rough)
        r1 = math_('MULTIPLY_ADD', worn_mask, (.42 if edge_metal else rough + .18) - rough, r0)
        r2 = math_('ADD', r1, math_('MULTIPLY', dust_mask, .35), clamp=True); r2.node.name = 'BAKE_rough'; L.new(r2, p.inputs['Roughness'])
        m1 = math_('MULTIPLY_ADD', worn_mask, edge_metal - metal, metal)
        m2 = math_('MULTIPLY', m1, math_('SUBTRACT', 1., dust_mask)); m2.node.name = 'BAKE_metal'; L.new(m2, p.inputs['Metallic'])
        bmp = node('ShaderNodeBump'); bmp.inputs['Strength'].default_value = bump; bmp.inputs['Distance'].default_value = .0008
        height = math_('SUBTRACT', fine, math_('MULTIPLY', worn_mask, .6))
        if crack_mask is not None: height = math_('SUBTRACT', height, math_('MULTIPLY', crack_mask, 1.5))
        L.new(height, bmp.inputs['Height']); L.new(bmp.outputs[0], p.inputs['Normal'])
        made[name] = m; return m

    worn('DashBlack', (.011, .011, .0105), .5, edge=(.085, .08, .072), edge_metal=.5, wear=.68, chips=.5, dust=.6, bump=.35, dustcol=(.19, .145, .095), ground=.8)
    # r12: used white enamel: chipped arrises showing primer, sun-chalked upper faces, weeps under the hardware, dust thick low down
    # r15: cream (JEEP2-ROUND2: "lakken skal vaere kremfarget"), a warm fleet cream (sRGB about 231/220/190) instead of the cold white; the sun chalks it to ivory, not grey
    worn('Cream', (.80, .72, .52), .34, edge=(.20, .115, .07), wear=.9, chips=.22, dust=.2, bump=.05, bscale=500, dustcol=(.36, .27, .165), ground=2.4, vary=.055,
         rust=.9, fade=.75, streak=.5, weep=1., fadecol=(.85, .80, .66))
    worn('BarGrey', (.105, .105, .11), .55, edge=(.24, .23, .22), edge_metal=.5, wear=.55, chips=.5, dust=.36, bump=.12, dustcol=(.3, .24, .17), vary=.12, rust=.85)
    worn('RimWhite', (.78, .775, .73), .4, vary=.05, edge=(.2, .12, .07), wear=.55, chips=.55, dust=.45, bump=.12, bscale=500, dustcol=(.40, .32, .22), ground=.5, rust=.9)
    worn('Grille', (.075, .075, .08), .5, edge=(.2, .2, .2), wear=.5, chips=.4, dust=.25, bump=.15, dustcol=(.2, .17, .13))
    worn('Vinyl', (.013, .012, .0115), .6, edge=(.085, .068, .05), wear=.78, chips=.6, dust=.42, bump=.6, bscale=420, dustcol=(.19, .15, .10), crack=.6)
    worn('Rubber', (.011, .011, .011), .8, edge=(.06, .055, .05), wear=.7, chips=.3, dust=.75, bump=.3, dustcol=(.17, .135, .09), ground=.3)
    worn('Tyre', (.045, .045, .045), .85, edge=(.04, .038, .035), wear=.5, chips=.2, dust=.55, bump=.4, dustcol=(.22, .18, .125), ground=.45)
    worn('Steel', (.33, .33, .32), .42, 1., edge=(.5, .5, .49), edge_metal=1., wear=.5, chips=.3, dust=.3, bump=.15, rust=.6)
    worn('Chrome', (.72, .72, .71), .16, 1., edge=(.6, .58, .55), edge_metal=1., wear=.3, chips=.5, dust=.22, bump=.08)
    worn('Plastic', (.012, .012, .012), .36, edge=(.055, .055, .053), wear=.6, chips=.6, dust=.3, bump=.15, dustcol=(.16, .125, .085))

    def plain(name, color, rough=.5, metal=0., alpha=1., emit=0.):
        m = bpy.data.materials.new(name); m.use_nodes = True; p = m.node_tree.nodes['Principled BSDF']
        p.inputs['Base Color'].default_value = (*color, 1); p.inputs['Roughness'].default_value = rough
        p.inputs['Metallic'].default_value = metal; p.inputs['Alpha'].default_value = alpha
        if alpha < 1: m.surface_render_method = 'BLENDED'
        return m, p

    made['Glass'], _ = plain('M_Jeep2_Glass', (.82, .88, .9), .06, alpha=.07)
    made['Lens'], lens = plain('M_Jeep2_Lens', (.9, .92, .92), .03, alpha=.03); lens.inputs['Specular IOR Level'].default_value = .15
    made['MirrorRear'], _ = plain('MI_JeepMirrorGlass_Rear', (.75, .77, .78), .04, 1.)
    made['MirrorL'], _ = plain('MI_JeepMirrorGlass_L', (.75, .77, .78), .04, 1.)
    made['MirrorR'], _ = plain('MI_JeepMirrorGlass_R', (.75, .77, .78), .04, 1.)
    made['HeadLens'], _ = plain('M_Jeep2_HeadLens', (.86, .87, .86), .3, .35)   # fluted glass over the silvered reflector
    made['AuxLens'], _ = plain('M_Jeep2_AuxLens', (.86, .87, .86), .3, .35)
    made['LampGlass'], glass = plain('M_Jeep2_LampGlass', (.92, .96, .96), .03, alpha=.10)   # clear lamp glass over the reflector
    made['Amber'], _ = plain('M_Jeep2_Amber', (.80, .30, .02), .25)
    made['TailRed'], _ = plain('M_Jeep2_TailRed', (.55, .02, .015), .25)

    def textured(key, name, image, emit=0., alpha=False):
        m, p = plain(name, (1, 1, 1), .5); nt = m.node_tree
        tex = nt.nodes.new('ShaderNodeTexImage'); tex.image = bpy.data.images.load(str(image), check_existing=True)
        nt.links.new(tex.outputs['Color'], p.inputs['Base Color'])
        if emit:
            nt.links.new(tex.outputs['Color'], p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = emit
        if alpha:
            nt.links.new(tex.outputs['Alpha'], p.inputs['Alpha']); m.surface_render_method = 'BLENDED'
        made[key] = m

    textured('Labels', 'M_Jeep2_Labels', OUT / 'textures/T_Jeep2_Labels.png', alpha=True)
    textured('LiveAtlas', 'M_Jeep2_LiveAtlas', OUT / 'textures/T_Jeep2_LivePreview.png', emit=.25)
    textured('LedRed', 'M_Jeep2_LedRed', OUT / 'textures/T_Jeep2_Labels.png', emit=2.2)
    textured('Decal', 'M_Jeep2_Decal', OUT / 'textures/T_Jeep2_Decal.png', alpha=True)
    return [made[name] for name in MATS]


# ---------------------------------------------------------------- scene, export, stills
def emit(mats):
    rows = {}; preview = bpy.data.collections.new('PreviewOnly'); bpy.context.scene.collection.children.link(preview)
    for name, part in Part.all.items():
        bm = part.bm; bm.normal_update()
        col = bm.loops.layers.float_color.new('Wear'); wf = bm.faces.layers.float['wearf']
        for e in bm.edges:
            e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0) < math.radians(38)
        for f in bm.faces:
            for loop in f.loops: loop[col] = (f[wf], 0, 0, 1)
        bmesh.ops.translate(bm, vec=-part.pivot, verts=bm.verts)
        me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
        for m in mats: me.materials.append(m)
        obj = bpy.data.objects.new(name, me); obj.location = part.pivot
        (bpy.context.scene.collection if part.export else preview).objects.link(obj)
        bpy.context.view_layer.objects.active = obj; obj.select_set(True)
        bpy.ops.object.material_slot_remove_unused(); obj.select_set(False)
        me.calc_loop_triangles()
        low = [min(v.co[i] for v in me.vertices) + part.pivot[i] for i in range(3)]; high = [max(v.co[i] for v in me.vertices) + part.pivot[i] for i in range(3)]
        if part.export:
            rows[name] = dict(triangles=len(me.loop_triangles), pivot_three_m=three(part.pivot), pivot_blender_m=[round(v, 5) for v in part.pivot],
                              bounds_blender_m=[[round(v, 4) for v in low], [round(v, 4) for v in high]], materials=[s.material.name for s in obj.material_slots])
    return rows


GROUPS = {'Dash': (4096, ('Cab', 'Steering', 'IgnitionKey', 'Toggle0', 'Toggle1', 'Toggle2', 'Toggle3', 'SwitchLights', 'KnobPull',
                          'RadioKnobVolume', 'RadioKnobTune', 'CBKnobSquelch', 'CBMic', 'CBCord', 'TurnStalk', 'WiperL', 'WiperR')),
          'Floor': (2048, ('CabFloor', 'Seats', 'PedalClutch', 'PedalBrake', 'PedalGas', 'GearLever', 'TransferLever')),
          'Shell': (2048, ('CabShell',))}
WORN = ['M_Jeep2_' + n for n in ('DashBlack', 'Cream', 'Vinyl', 'Rubber', 'Steel', 'Chrome', 'Plastic', 'Tyre', 'RimWhite', 'Grille', 'BarGrey')]


def unwrap():
    """One shared atlas per group for every painted/worn face; label, live and glass faces keep their own UVs."""
    for group, spec in GROUPS.items():
        size, names = spec[0], spec[1]
        objs = [bpy.data.objects[PREFIX + n] for n in names]
        bpy.ops.object.select_all(action='DESELECT')
        for o in objs: o.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.mode_set(mode='EDIT')
        bpy.context.tool_settings.mesh_select_mode = (False, False, True)
        for o in objs:
            bm = bmesh.from_edit_mesh(o.data)
            for f in bm.faces:
                keep = o.material_slots[f.material_index].material.name in WORN
                f.hide_set(not keep); f.select_set(keep)   # hidden faces keep their label/live UVs
            bm.select_flush_mode(); bmesh.update_edit_mesh(o.data)
        bpy.ops.uv.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0., area_weight=0., correct_aspect=True, scale_to_bounds=False)
        bpy.ops.uv.average_islands_scale(); bpy.ops.uv.pack_islands(rotate=True, margin=.0015)
        bpy.ops.mesh.reveal(select=False)
        bpy.ops.object.mode_set(mode='OBJECT')
        for twin in spec[2] if len(spec) > 2 else ():     # identical meshes share the first object's atlas UVs
            src, dst = objs[0].data.uv_layers.active.data, bpy.data.objects[PREFIX + twin].data.uv_layers.active.data
            assert len(src) == len(dst), twin
            for a, b in zip(src, dst): b.uv = a.uv


def bake(preview=0, only=None, reuse=False, kinds=None):
    """Cycles CPU bake of the procedural worn shaders into base colour, normal and AO/roughness/metal per group."""
    import numpy as np
    scene = bpy.context.scene; scene.render.engine = 'CYCLES'; scene.cycles.device = 'CPU'; scene.cycles.samples = 8
    try:   # the GPU keeps each gated Blender run short; CPU if it is not there
        prefs = bpy.context.preferences.addons['cycles'].preferences; prefs.compute_device_type = 'OPTIX'; prefs.get_devices()
        for device in prefs.devices: device.use = device.type == 'OPTIX'
        if any(device.use for device in prefs.devices): scene.cycles.device = 'GPU'
    except Exception as error: print('S47_JEEP2_BAKE_CPU', error)
    scene.render.threads_mode = 'FIXED'; scene.render.threads = 10; scene.render.bake.margin = 8
    scene.render.bake.use_selected_to_active = False
    if not scene.world: scene.world = bpy.data.worlds.new('Jeep2 bake world')
    scene.world.light_settings.distance = .18     # contact occlusion only: the cab is a closed box at the default distance
    dummy = bpy.data.images.new('Jeep2 bake dummy', 8, 8); targets = {}; emits = {}
    for m in bpy.data.materials:
        if not m.node_tree: continue
        node = m.node_tree.nodes.new('ShaderNodeTexImage'); node.name = 'BAKE_target'; node.image = dummy
        m.node_tree.nodes.active = node; node.select = True; targets[m.name] = node
        if m.name in WORN:
            emits[m.name] = m.node_tree.nodes.new('ShaderNodeEmission')
    result = {}
    for group, spec in GROUPS.items():
        size, names = spec[0], spec[1]; twins = list(spec[2]) if len(spec) > 2 else []
        size = preview or size; objs = [bpy.data.objects[PREFIX + n] for n in names]
        bpy.ops.object.select_all(action='DESELECT')
        for o in objs: o.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]; passes = {}
        files = [OUT / 'textures' / ('T_Jeep2_%s_%s.png' % (group, suffix)) for suffix in ('BaseColor', 'Normal', 'ORM')]
        if only and group != only and not reuse: continue
        do_bake = not reuse and (not only or group == only)
        if not do_bake and not all(f.is_file() for f in files): continue      # not baked yet: the group stays procedural
        joined = None
        if do_bake:
            # r12: bake one joined copy of the group instead of object by object (17 dash parts took 100 s a pass; joined it is one bake).
            # The originals are kept out of the bake so they do not occlude their own copy. r13: the copy has no decal, label or glass
            # faces: see-through sheets a millimetre off the paint drew a dirty box under themselves in the occlusion masks.
            copies = []
            for o in objs:
                c = o.copy(); c.data = o.data.copy(); scene.collection.objects.link(c); copies.append(c); o.hide_render = True
                bm = bmesh.new(); bm.from_mesh(c.data)
                clear = {i for i, slot in enumerate(c.material_slots) if slot.material.name in ('M_Jeep2_Decal', 'M_Jeep2_Labels', 'M_Jeep2_LedRed', 'M_Jeep2_Glass', 'M_Jeep2_Lens', 'M_Jeep2_LampGlass')}
                bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index in clear], context='FACES'); bm.to_mesh(c.data); bm.free()
            bpy.ops.object.select_all(action='DESELECT')
            for c in copies: c.select_set(True)
            bpy.context.view_layer.objects.active = copies[0]; joined = copies[0]
            if len(copies) > 1: bpy.ops.object.join()
        for kind in (kinds or ('base', 'rough', 'metal', 'normal', 'ao')) if do_bake else ():
            if kind == 'pack': continue                                     # only pack the passes already on disk
            image = bpy.data.images.new('T_Jeep2_%s_%s' % (group, kind), size, size, alpha=False)
            image.colorspace_settings.name = 'sRGB' if kind == 'base' else 'Non-Color'
            for name in WORN: targets[name].image = image
            scene.cycles.samples = 4 if kind in ('base', 'rough', 'metal') else 8   # the masks carry their own occlusion samples; halves the long emit passes
            if kind in ('base', 'rough', 'metal'):
                for name in WORN:
                    nt = bpy.data.materials[name].node_tree; src = nt.nodes['BAKE_' + kind]
                    nt.links.new(src.outputs[2 if kind == 'base' else 0], emits[name].inputs['Color'])
                    nt.links.new(emits[name].outputs[0], nt.nodes['Material Output'].inputs['Surface'])
                bpy.ops.object.bake(type='EMIT')
                for name in WORN:
                    nt = bpy.data.materials[name].node_tree
                    nt.links.new(nt.nodes['Principled BSDF'].outputs[0], nt.nodes['Material Output'].inputs['Surface'])
            else:
                bpy.ops.object.bake(type='NORMAL' if kind == 'normal' else 'AO')
            suffix = {'base': 'BaseColor', 'normal': 'Normal'}.get(kind, 'pass_' + kind)   # single passes wait on disk for the ORM
            image.filepath_raw = str(OUT / 'textures' / ('T_Jeep2_%s_%s.png' % (group, suffix))); image.file_format = 'PNG'; image.save()
            print('S47_JEEP2_BAKED_PASS', group, kind, size, flush=True)
        if joined:
            bpy.data.objects.remove(joined, do_unlink=True)
            for o in objs: o.hide_render = False
        singles = {kind: OUT / 'textures' / ('T_Jeep2_%s_pass_%s.png' % (group, kind)) for kind in ('ao', 'rough', 'metal')}
        have = {kind: path for kind, path in singles.items() if path.is_file()}
        if do_bake and have and (len(have) == 3 or files[2].is_file()):
            # pack occlusion/roughness/metal; a pass rebaked alone replaces only its channel of the existing ORM
            px = None
            if files[2].is_file():
                old = bpy.data.images.load(str(files[2])); old.colorspace_settings.name = 'Non-Color'; size = old.size[0]
                px = np.array(old.pixels[:], dtype=np.float32).reshape(size, size, 4); bpy.data.images.remove(old)
            for kind, path in have.items():
                loaded = bpy.data.images.load(str(path)); loaded.colorspace_settings.name = 'Non-Color'; size = loaded.size[0]
                data = np.array(loaded.pixels[:], dtype=np.float32).reshape(size, size, 4); bpy.data.images.remove(loaded)
                if px is None or px.shape != data.shape: px = np.ones((size, size, 4), dtype=np.float32)
                px[..., {'ao': 0, 'rough': 1, 'metal': 2}[kind]] = data[..., 0]
            px[..., 3] = 1.
            orm = bpy.data.images.new('T_Jeep2_%s_ORM' % group, size, size, alpha=False); orm.colorspace_settings.name = 'Non-Color'
            orm.pixels.foreach_set(px.ravel()); orm.filepath_raw = str(files[2]); orm.file_format = 'PNG'; orm.save()
            print('S47_JEEP2_BAKED', group, size, sorted(have), flush=True)
            for path in have.values(): path.unlink()
            if only: continue                                              # a one-group run only writes its textures
        elif do_bake:
            continue                                                          # more passes to come in later runs
        # the baked material replaces every worn slot of the group
        m = bpy.data.materials.new('M_Jeep2_Baked' + group); m.use_nodes = True; nt = m.node_tree; p = nt.nodes['Principled BSDF']
        def tex(suffix, srgb):
            n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(str(OUT / 'textures' / ('T_Jeep2_%s_%s.png' % (group, suffix))), check_existing=True)
            n.image.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'; return n
        base, normal, packed = tex('BaseColor', True), tex('Normal', False), tex('ORM', False)
        sep = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(packed.outputs['Color'], sep.inputs[0])
        mix = nt.nodes.new('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.blend_type = 'MULTIPLY'; mix.inputs[0].default_value = .6
        nt.links.new(base.outputs['Color'], mix.inputs[6]); nt.links.new(sep.outputs[0], mix.inputs[7]); nt.links.new(mix.outputs[2], p.inputs['Base Color'])
        nt.links.new(sep.outputs[1], p.inputs['Roughness']); nt.links.new(sep.outputs[2], p.inputs['Metallic'])
        nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(normal.outputs['Color'], nm.inputs['Color']); nt.links.new(nm.outputs[0], p.inputs['Normal'])
        for o in objs + [bpy.data.objects[PREFIX + n] for n in twins]:
            first = None
            for i, slot in enumerate(o.material_slots):
                if slot.material.name in WORN:
                    slot.material = m
                    if first is None: first = i
            remap = {i: first for i, slot in enumerate(o.material_slots) if slot.material == m}
            for poly in o.data.polygons:
                if poly.material_index in remap: poly.material_index = remap[poly.material_index]
            bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
            bpy.ops.object.material_slot_remove_unused()
        result[m.name] = dict(base_color='textures/T_Jeep2_%s_BaseColor.png' % group, normal='textures/T_Jeep2_%s_Normal.png' % group,
                              occlusion_roughness_metallic='textures/T_Jeep2_%s_ORM.png' % group, normal_format='OpenGL', size_px=size, parts=[PREFIX + n for n in list(names) + twins])
    (OUT / 'materials.json').write_text(json.dumps(result, indent=1))
    return result


PROTECTED = ('M_Jeep2_Labels', 'M_Jeep2_LiveAtlas', 'M_Jeep2_LedRed', 'M_Jeep2_Decal', 'M_Jeep2_Glass', 'M_Jeep2_Lens',
             'M_Jeep2_HeadLens', 'M_Jeep2_AuxLens', 'M_Jeep2_LampGlass', 'M_Jeep2_TailRed', 'M_Jeep2_Amber', 'MI_JeepMirrorGlass_Rear', 'MI_JeepMirrorGlass_L', 'MI_JeepMirrorGlass_R')
FLAT = {'DashBlack': ((.03, .03, .029), .55, 0.), 'Cream': ((.80, .72, .52), .55, 0.), 'RimWhite': ((.74, .73, .68), .5, 0.), 'Grille': ((.08, .08, .085), .5, 0.), 'BarGrey': ((.15, .15, .155), .5, 0.), 'Vinyl': ((.03, .028, .026), .55, 0.),
        'Rubber': ((.02, .02, .02), .85, 0.), 'Steel': ((.33, .33, .32), .45, 1.), 'Chrome': ((.72, .72, .71), .2, 1.), 'Plastic': ((.02, .02, .02), .4, 0.), 'Tyre': ((.02, .02, .02), .85, 0.)}
DEST = '/Game/Licensed/TripoFleet/jeep2'


def material_rows(baked):
    """Rows in the format import_assets.py reads (fieldintegration recipe); baked = bake() result or {}."""
    rows = []
    for name, row in baked.items():
        rows.append(dict(name=name, base_color_linear=[1, 1, 1, 1], roughness=1., metallic=1., normal_format='OpenGL', normal_strength=1.,
                         textures=dict(base_color=row['base_color'], normal=row['normal']),
                         packed_metallic_roughness=row['occlusion_roughness_metallic'], occlusion=row['occlusion_roughness_metallic']))
    for key, (color, rough, metal) in FLAT.items():      # only used when a part was exported without the bake
        rows.append(dict(name='M_Jeep2_' + key, base_color_linear=[*color, 1], roughness=rough, metallic=metal, textures={}, normal_format='OpenGL'))
    labels = 'textures/T_Jeep2_Labels.png'
    rows += [dict(name='M_Jeep2_Labels', base_color_linear=[1, 1, 1, 1], roughness=.6, metallic=0., textures=dict(base_color=labels), alpha_mode='MASK', alpha_cutoff=.4, normal_format='OpenGL'),
             dict(name='M_Jeep2_Decal', base_color_linear=[1, 1, 1, 1], roughness=.55, metallic=0., textures=dict(base_color='textures/T_Jeep2_Decal.png'), alpha_mode='MASK', alpha_cutoff=.4, normal_format='OpenGL'),
             dict(name='M_Jeep2_LedRed', base_color_linear=[1, 1, 1, 1], roughness=.4, metallic=0., textures=dict(base_color=labels, emission=labels), emission=[1, .3, .25, 1], emission_strength=4., normal_format='OpenGL'),
             dict(name='M_Jeep2_LiveAtlas', base_color_linear=[.02, .02, .02, 1], roughness=.6, metallic=0., textures={}, normal_format='OpenGL', runtime_live_atlas=True),
             dict(name='M_Jeep2_Glass', base_color_linear=[.82, .88, .9, .07], roughness=.06, metallic=0., textures={}, alpha_mode='BLEND', two_sided=True, normal_format='OpenGL'),
             dict(name='M_Jeep2_Lens', base_color_linear=[.9, .92, .92, .05], roughness=.04, metallic=0., textures={}, alpha_mode='BLEND', normal_format='OpenGL'),
             dict(name='M_Jeep2_LampGlass', base_color_linear=[.92, .96, .96, .10], roughness=.03, metallic=0., textures={}, alpha_mode='BLEND', normal_format='OpenGL'),
             dict(name='M_Jeep2_HeadLens', base_color_linear=[.86, .87, .86, 1], roughness=.3, metallic=.35, textures={}, vehicle_lamps=True, normal_format='OpenGL'),
             dict(name='M_Jeep2_AuxLens', base_color_linear=[.86, .87, .86, 1], roughness=.3, metallic=.35, textures={}, vehicle_lamps=True, normal_format='OpenGL'),
             dict(name='M_Jeep2_TailRed', base_color_linear=[.55, .02, .015, 1], roughness=.25, metallic=0., textures={}, vehicle_lamps=True, normal_format='OpenGL'),
             dict(name='M_Jeep2_Amber', base_color_linear=[.8, .3, .02, 1], roughness=.25, metallic=0., textures={}, normal_format='OpenGL')]
    for key in ('Rear', 'L', 'R'):
        rows.append(dict(name='MI_JeepMirrorGlass_' + key, base_color_linear=[.75, .77, .78, 1], roughness=.04, metallic=1., textures={}, normal_format='OpenGL', runtime_render_target_mirror=key))
    return rows


def deliver(rows, baked):
    """Three LODs per part, measured, as FBX plus manifest/contract/materials for import_jeep2.py (import_assets.py format)."""
    import shutil
    import struct
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import prepare as P
    root = DELIVERY or OUT / 'delivery'; model = root / 'jeep2'
    if model.exists(): shutil.rmtree(model)
    (model / 'exports').mkdir(parents=True); (model / 'textures').mkdir()
    for image in sorted((OUT / 'textures').glob('T_Jeep2_*.png')):
        if 'LivePreview' not in image.name: shutil.copyfile(image, model / 'textures' / image.name)

    def f32(value): return struct.unpack('<f', struct.pack('<f', value))[0]

    def microfaces(obj):
        """Unreal stores float32 centimetres and drops zero-area triangles; remove them here so the counts agree (as interior.py)."""
        bm = bmesh.new(); bm.from_mesh(obj.data); gone = []
        for face in bm.faces:
            xyz = [(f32(v.co.x * 100), f32(-v.co.y * 100), f32(v.co.z * 100)) for v in face.verts]
            a = [f32(xyz[1][i] - xyz[0][i]) for i in range(3)]; b = [f32(xyz[2][i] - xyz[0][i]) for i in range(3)]
            cross = [f32(f32(a[j] * b[k]) - f32(a[k] * b[j])) for j, k in ((1, 2), (2, 0), (0, 1))]
            if face.calc_area() < 1e-10 or len(set(xyz)) < 3 or all(c == 0 for c in cross): gone.append(face)
        if gone:
            bmesh.ops.delete(bm, geom=gone, context='FACES'); bm.to_mesh(obj.data)
        bm.free(); return len(gone)

    parts = {}; used_materials = set()
    for name in rows:
        original = bpy.data.objects[name]; keep = original.location.copy(); original.location = (0, 0, 0)
        heavy = rows[name]['triangles'] > 600
        for lod, ratio in enumerate((1., .5, .25)):
            obj = original.copy(); obj.data = original.data.copy(); bpy.context.scene.collection.objects.link(obj)
            obj.name = name + ('_LOD%d' % lod if lod else '__LOD0'); P.select([obj])
            me = obj.data
            for attr in ('Wear', 'wearf'):
                found = me.attributes.get(attr)
                if found: me.attributes.remove(found)
            if lod and heavy:
                safe = set()
                for poly in me.polygons:
                    if me.materials[poly.material_index].name not in PROTECTED: safe.update(poly.vertices)
                for poly in me.polygons:
                    if me.materials[poly.material_index].name in PROTECTED: safe.difference_update(poly.vertices)
                group = obj.vertex_groups.new(name='lod'); group.add(sorted(safe), 1., 'REPLACE')
                mod = obj.modifiers.new('authored distance detail', 'DECIMATE'); mod.ratio = ratio; mod.vertex_group = 'lod'
                bpy.ops.object.modifier_apply(modifier=mod.name)
            mod = obj.modifiers.new('export triangles', 'TRIANGULATE'); bpy.ops.object.modifier_apply(modifier=mod.name)
            removed = microfaces(obj); me = obj.data
            lamps = me.color_attributes.new(name='S47VehicleLamps', type='BYTE_COLOR', domain='CORNER')
            for poly in me.polygons:
                slot = me.materials[poly.material_index].name
                color = (1, 0, 0, 1) if slot in ('M_Jeep2_HeadLens', 'M_Jeep2_AuxLens') else (0, 1, 0, 1) if slot == 'M_Jeep2_TailRed' else (0, 0, 0, 1)
                for li in poly.loop_indices: lamps.data[li].color = color
            live = name.endswith('Face'); layer = me.uv_layers.active
            export_name = name + ('_LOD%d' % lod if lod else ''); obj.name = export_name
            bpy.context.view_layer.update(); measured = P.measurements(obj); relative = 'exports/' + export_name + '.fbx'
            if live:   # native FBX conversion and the shared live material each flip V (as interior.py)
                for loop in layer.data: loop.uv = (loop.uv[0], 1 - loop.uv[1])
            P.export_fbx(obj, model / relative)
            parts.setdefault(name, dict(measured, asset_folder=DEST, pivot_three_m=rows[name]['pivot_three_m'], lods=[]))['lods'].append(dict(measured, lod=lod, fbx=relative, microfaces_removed=removed))
            used_materials.update(measured['materials'])
            bpy.data.objects.remove(obj, do_unlink=True)
        original.location = keep
    materials = [row for row in material_rows(baked) if row['name'] in used_materials]
    P.require({row['name'] for row in materials} == used_materials, 'A used material has no import row')
    anchor_data = json.loads((OUT / 'anchors.json').read_text())
    P.write_json(model / 'anchors.json', anchor_data); P.write_json(model / 'materials.json', materials)
    P.write_json(model / 'model_contract.json', dict(version=1, coordinates=P.COORDINATES, parts=parts, status='PREPARED_NATIVE_UNVERIFIED',
                                                     scope='Original Jeep 2: cab, body, wheels and the two bought lamp sets (RoofBar, DrivingLamps: shown only when owned); invented design, no source model', anchors=anchor_data))
    P.write_json(root / 'manifest.json', dict(version=1, coordinates=P.COORDINATES, models=[dict(
        id='jeep2', name=PREFIX + 'Body', output_dir=str(model), contract='jeep2/model_contract.json', materials='jeep2/materials.json',
        status='PREPARED_NATIVE_UNVERIFIED')]))
    print('S47_JEEP2_DELIVERY', root / 'manifest.json', {n: [l['triangles'] for l in p['lods']] for n, p in parts.items()}, flush=True)


def anchors(rows):
    radio = RADIO
    data = dict(version=2, frame='three metres: x right, y up, z back (nose -z); blender = (x, -z, y)',
                driver_eye_three_m=three(EYE), parts=rows,
                wheel=dict(part=PREFIX + 'Steering', hub_three_m=three(HUB), axis_three=[0, .561501419, .827475774], rim_radius_m=.185,
                           note='mesh origin is the hub; axis baked; unchanged from SM_TripoJeep_Steering'),
                dials={name: dict(part=PREFIX + name + 'Face', centre_three_m=three((g['x'], FACE_Y, g['z'])), radius_m=g['r'],
                                  needle_centre_three_m=three((g['x'], FACE_Y - .003, g['z'])), needle_length_m=round(g['r'] * 70 / 74 * .88, 4),
                                  atlas_center_px=list(g['px']), atlas_radius_px=g['pr']) for name, g in DIALS.items()},
                radio=dict(part=PREFIX + 'RadioFace', dial_centre_three_m=three((radio['x'] - radio['w'] / 2 + .5135 * radio['w'], UNIT_Y, radio['z'] + radio['h'] / 2 - .487 * radio['h'])),
                           dial_size_m=[.225, round(.225 * 64 / 260, 4)], dial_atlas_px=[70, 176, 330, 240],
                           hit_centre_three_m=three((radio['x'], UNIT_Y, radio['z'])), hit_half_m=[radio['w'] / 2, radio['h'] / 2, .03],
                           clock_centre_three_m=three((CLOCK['x'], PANEL_Y - .0094, CLOCK['z'])), clock_size_m=[CLOCK['w'], CLOCK['h']], clock_atlas_px=[384, 178, 500, 238]),
                cb=dict(hit_centre_three_m=three((CB['x'], UNIT_Y, CB['z'])), hit_half_m=[CB['w'] / 2, CB['h'] / 2, .03],
                        mic_part=PREFIX + 'CBMic', cord_part=PREFIX + 'CBCord'),
                keys_three_m=three((KEY[0], PANEL_Y - .02, KEY[1] - .012)),
                warning_lamps_three_m=[three((x, PANEL_Y - .003, z)) for x, z in LAMPS],
                compass_card_three_m=[-.28, 1.530, -.20], compass_foot_bottom_three_m=[-.28, 1.470, -.20],
                mirror_rear=dict(slot='MI_JeepMirrorGlass_Rear', centre_three_m=[-.0004, 1.91479, .176112], size_m=[.2, .054]),
                wipers=dict(parts=[PREFIX + 'WiperL', PREFIX + 'WiperR'], sweep_axis_three=three(WS.to_3x3() @ Vector((0, 1, 0))), parked='low, blades 7 cm above the lower seal'))
    (OUT / 'anchors.json').write_text(json.dumps(data, indent=1))
    return data


def render(tag, extra=(), sun=2.6, setup=True, base=True, sky=False):
    scene = bpy.context.scene; scene.render.engine = 'BLENDER_EEVEE'
    if not setup: return shoot(tag, extra, base)
    scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = 1280, 720, 100
    scene.eevee.taa_render_samples = 96
    try: scene.eevee.use_raytracing = True
    except Exception: pass
    scene.view_settings.view_transform = 'Standard'
    world = bpy.data.worlds.new('Jeep2 studio'); world.use_nodes = True; scene.world = world
    bg = world.node_tree.nodes['Background']; bg.inputs['Color'].default_value = (.22, .22, .225, 1); bg.inputs['Strength'].default_value = 1.
    if sky:   # outdoor stills: a plain desert sky and ground for the paint, glass and chrome to reflect
        nt = world.node_tree; tc = nt.nodes.new('ShaderNodeTexCoord'); sep = nt.nodes.new('ShaderNodeSeparateXYZ'); ramp = nt.nodes.new('ShaderNodeValToRGB')
        m = nt.nodes.new('ShaderNodeMath'); m.operation = 'MULTIPLY_ADD'; m.inputs[1].default_value = .5; m.inputs[2].default_value = .5
        nt.links.new(tc.outputs['Generated'], sep.inputs[0]); nt.links.new(sep.outputs[2], m.inputs[0]); nt.links.new(m.outputs[0], ramp.inputs[0])
        e = ramp.color_ramp.elements; e[0].position = .47; e[0].color = (.20, .17, .14, 1); e[1].position = .51; e[1].color = (.80, .84, .90, 1)
        z = e.new(.95); z.color = (.16, .32, .68, 1); nt.links.new(ramp.outputs['Color'], bg.inputs['Color']); bg.inputs['Strength'].default_value = .9
    def light(kind, at, target, energy, size=1.):
        data = bpy.data.lights.new('Jeep2 ' + kind, kind); data.energy = energy
        if kind == 'AREA': data.size = size
        obj = bpy.data.objects.new(data.name, data); scene.collection.objects.link(obj); obj.location = at
        obj.rotation_euler = (Vector(target) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    light('SUN', (-2.5, -3, 5), (0, 0, 1.2), sun)
    light('AREA', (0, -1.6, 2.4), (0, .1, 1.25), 160, 2.2)
    light('AREA', (0, -.9, 1.15), (0, .1, 1.0), 25, 1.2)
    cam = bpy.data.cameras.new('Jeep2 camera'); cam.clip_start = .02; cam.clip_end = 200; cam.sensor_fit = 'HORIZONTAL'
    obj = bpy.data.objects.new(cam.name, cam); scene.collection.objects.link(obj); scene.camera = obj
    shoot(tag, extra, base)


def shoot(tag, extra=(), base=True):
    scene = bpy.context.scene; obj = scene.camera; cam = obj.data
    shots = [('ref', (0, -1.3, 1.52), (0, .12, 1.12), 68), ('eye-dash', tuple(EYE), (-.12, .12, 1.27), 75), ('eye-ahead', tuple(EYE), (-.41, 3., 1.62), 75)] * base + list(extra)
    stills = STILLS or OUT / 'stills'; stills.mkdir(parents=True, exist_ok=True)
    for name, at, target, fov in shots:
        cam.angle = math.radians(fov); obj.location = at
        scene.view_settings.exposure = -.75 if name.startswith(('ext', 'aux', 'xd')) else 0.
        obj.rotation_euler = (Vector(target) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str(stills / ('%s-%s.png' % (tag, name))); bpy.ops.render.render(write_still=True)


def main():
    global OUT
    ap = argparse.ArgumentParser(); ap.add_argument('--out', type=Path, default=OUT); ap.add_argument('--render', default='')
    ap.add_argument('--no-export', action='store_true'); ap.add_argument('--bake', action='store_true')
    ap.add_argument('--bake-preview', type=int, default=0, help='small bake size for a pipeline test')
    ap.add_argument('--blend', type=Path, default=None, help='r15: save the cab here (never over the previous round)')
    opt = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    global BLEND
    OUT = opt.out; BLEND = opt.blend; LABELS.update(json.loads((OUT / 'labels.json').read_text()))
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    bpy.context.scene.unit_settings.system = 'METRIC'
    mats = materials()
    build_dash(); build_controls(); build_steering(); build_faces(); build_seats(); build_shell()
    rows = emit(mats); data = anchors(rows); unwrap(); baked = {}
    if opt.bake or opt.bake_preview:
        baked = bake(opt.bake_preview)
        for name, row in rows.items(): row['materials'] = [s.material.name for s in bpy.data.objects[name].material_slots]
        anchors(rows)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND or OUT / 'jeep2-cab.blend'))
    for image in bpy.data.images:
        if image.name.startswith('T_Jeep2_') and not image.filepath_raw: bpy.data.images.remove(image)
    cab = sum(r['triangles'] for n, r in rows.items() if not n.endswith('CabShell'))
    print('S47_JEEP2_CAB', json.dumps({n: r['triangles'] for n, r in rows.items()}), 'cab_total', cab, 'shell', rows[PREFIX + 'CabShell']['triangles'], flush=True)
    if opt.render: render(opt.render)


if __name__ == '__main__':
    main()
