"""ANYMACHINE-20261120 object 2: the array dish as code (geometry, parts, pivots).

Original procedural geometry, built from Codex' reference sheets (turn.png, close1-3.png in
~/scratch-bm/refs/anymachine-20261120/dish/). No sheet pixels and no outside meshes are used.

Frame (metres, Blender Z up): +Y is north, the way the dish faces at azimuth 0 and low
elevation; +X is east. This is the game's frame through the measured FBX policy
(Blender (x,y,z) -> UE cm (x,-y,z)*100) and S47Three (three (x,y,z) -> UE (x,z,y)).

Parts and the pivots the game turns (AS47Web::DrawDishes):
  Base       level 0, origin on the ground at the dish's centre; never moves.
  Azimuth    level 1, origin on the vertical axis at H_AZ; turns Rz(-az).
  Elevation  level 2, origin on the elevation axle at H_EL; tilts Rx(-(90-el)).
  Dish       level 2, same origin as Elevation (the reflector, ribs, feed and lamp).
At rest (az 0, el 90) the reflector opens to +Z; lowering the elevation tips it towards +Y.
"""
import math
import random
import bmesh
from mathutils import Matrix, Vector

# ---------------------------------------------------------------- contract
H_AZ = 0.62          # azimuth bearing: top of the fixed drum
H_EL = 2.62          # elevation axle over the ground
DISH_R = 2.0         # 4 m reflector
FOCAL = 1.52         # f/D 0.38
VERTEX = 0.55        # reflector vertex ahead of the elevation axle (clears the pedestal down to el -5)
SHELL = 0.012        # panel thickness
RIM_Z = VERTEX + DISH_R ** 2 / (4 * FOCAL)   # rim plane over the axle (the bowl's centre)
BEACON_Z = 2.45      # the red lamp on the feed, over the axle along the boresight
EL_RANGE = (-5.0, 90.0)   # AS47Web::PointDish clamps the target elevation to this
DUST_EL = 32.0       # the export's resting elevation: dust is laid for this pose


def z_front(r):
    return VERTEX + r * r / (4 * FOCAL)


def z_back(r):
    return z_front(r) - SHELL


def pose(az_deg, el_deg):
    """The game's Dish.matrices in Blender terms: base, azimuth and elevation frames."""
    base = Matrix.Identity(4)
    az = Matrix.Translation((0, 0, H_AZ)) @ Matrix.Rotation(math.radians(-az_deg), 4, 'Z')
    el = az @ Matrix.Translation((0, 0, H_EL - H_AZ)) @ Matrix.Rotation(math.radians(-(90 - el_deg)), 4, 'X')
    return base, az, el


def dust_up(level):
    """World up in a part's own frame at the resting pose (dust settles on what faces it)."""
    if level < 2:
        return Vector((0, 0, 1))
    a = math.radians(90 - DUST_EL)
    return Vector((0, -math.sin(a), math.cos(a)))


# ---------------------------------------------------------------- part builder
class Part:
    def __init__(self, name, level, atlas):
        self.name, self.level, self.atlas = name, level, atlas
        self.bm = bmesh.new()
        self.drop = self.bm.faces.layers.int.new('lod_drop')
        self.looks = []

    def slot(self, look):
        if look not in self.looks:
            self.looks.append(look)
        return self.looks.index(look)

    def add(self, verts, faces, looks, m=None, drop=False):
        """verts: list of xyz; faces: index tuples; looks: one look or one per face."""
        m = m or Matrix.Identity(4)
        vs = [self.bm.verts.new(m @ Vector(v)) for v in verts]
        for i, f in enumerate(faces):
            look = looks if isinstance(looks, str) else looks[i]
            if len(set(f)) < 3:
                continue
            try:
                face = self.bm.faces.new([vs[k] for k in f])
            except ValueError:
                continue
            face.material_index = self.slot(look)
            face[self.drop] = 1 if drop else 0
        return vs

    def finish(self, sharp_deg=50.0):
        bm = self.bm
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bmesh.ops.triangulate(bm, faces=bm.faces, quad_method='BEAUTY', ngon_method='EAR_CLIP')
        lim = math.radians(sharp_deg)
        for f in bm.faces:
            f.smooth = True
        for e in bm.edges:
            e.smooth = not (len(e.link_faces) != 2 or e.calc_face_angle(math.pi) > lim)
        return bm


# ---------------------------------------------------------------- primitives (local, then a matrix)
def frame(p0, p1, up=None):
    """Matrix with local Z from p0 to p1 and local X across (towards `up` when given)."""
    p0, p1 = Vector(p0), Vector(p1)
    z = (p1 - p0).normalized()
    ref = Vector(up) if up is not None else (Vector((0, 0, 1)) if abs(z.z) < 0.9 else Vector((1, 0, 0)))
    x = (ref - ref.dot(z) * z)
    if x.length < 1e-6:
        x = Vector((1, 0, 0)) - Vector((1, 0, 0)).dot(z) * z
    x.normalize()
    y = z.cross(x)
    m = Matrix((x, y, z)).transposed().to_4x4()
    m.translation = p0
    return m


def lathe(profile, n, start=0.0):
    """Rings around local Z from (r, z) points; r == 0 closes to one vertex.
    Returns verts, faces and the profile segment index of each face."""
    verts, rings = [], []
    for r, z in profile:
        if r < 1e-9:
            rings.append([len(verts)])
            verts.append((0.0, 0.0, z))
        else:
            ring = []
            for j in range(n):
                a = start + 2 * math.pi * j / n
                ring.append(len(verts))
                verts.append((r * math.cos(a), r * math.sin(a), z))
            rings.append(ring)
    faces, seg = [], []
    for i in range(len(rings) - 1):
        A, B = rings[i], rings[i + 1]
        if len(A) == 1 and len(B) == 1:
            continue
        for j in range(n):
            j2 = (j + 1) % n
            if len(A) == 1:
                faces.append((A[0], B[j2], B[j]))
            elif len(B) == 1:
                faces.append((A[j], A[j2], B[0]))
            else:
                faces.append((A[j], A[j2], B[j2], B[j]))
            seg.append(i)
    return verts, faces, seg


def cylinder(part, p0, p1, r, n, look, drop=False, up=None, caps=True, start=None):
    L = (Vector(p1) - Vector(p0)).length
    prof = ([(0, 0)] if caps else []) + [(r, 0), (r, L)] + ([(0, L)] if caps else [])
    v, f, _ = lathe(prof, n, start if start is not None else math.pi / n)
    part.add(v, f, look, frame(p0, p1, up), drop)


def star_cylinder(part, p0, p1, r_out, r_in, fins, look, drop=False):
    """A motor body: cooling fins as an alternating radius, capped."""
    L = (Vector(p1) - Vector(p0)).length
    verts = [(0, 0, 0), (0, 0, L)]
    ring0, ring1 = [], []
    for j in range(2 * fins):
        a = math.pi * j / fins
        r = r_out if j % 2 == 0 else r_in
        ring0.append(len(verts)); verts.append((r * math.cos(a), r * math.sin(a), 0))
        ring1.append(len(verts)); verts.append((r * math.cos(a), r * math.sin(a), L))
    faces = []
    n = len(ring0)
    for j in range(n):
        j2 = (j + 1) % n
        faces.append((ring0[j], ring0[j2], ring1[j2], ring1[j]))
        faces.append((0, ring0[j2], ring0[j]))
        faces.append((1, ring1[j], ring1[j2]))
    part.add(verts, faces, look, frame(p0, p1), drop)


def box(part, lo, hi, look, drop=False, m=None):
    (x0, y0, z0), (x1, y1, z1) = lo, hi
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    part.add(v, f, look, m, drop)


def chamfer_box(part, hx, hy, z0, z1, c, look):
    v = []
    for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        v.append((sx * hx, sy * hy, z0))
    for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        v.append((sx * hx, sy * hy, z1 - c))
    for (sx, sy) in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        v.append((sx * (hx - c), sy * (hy - c), z1))
    f = [(0, 3, 2, 1), (8, 9, 10, 11)]
    for i in range(4):
        j = (i + 1) % 4
        f.append((i, j, 4 + j, 4 + i))
        f.append((4 + i, 4 + j, 8 + j, 8 + i))
    part.add(v, f, look)


def tube(part, points, profile, look, drop=False, up=None, caps=True):
    """Sweep a closed 2D profile [(u, v)] along a polyline with parallel-transported frames."""
    P = [Vector(p) for p in points]
    T = []
    for i in range(len(P)):
        a, b = P[max(i - 1, 0)], P[min(i + 1, len(P) - 1)]
        T.append((b - a).normalized())
    ref = Vector(up) if up is not None else (Vector((0, 0, 1)) if abs(T[0].z) < 0.9 else Vector((1, 0, 0)))
    N = (ref - ref.dot(T[0]) * T[0]).normalized()
    verts, rings = [], []
    for i in range(len(P)):
        if i > 0:
            N = T[i - 1].rotation_difference(T[i]) @ N
            N = (N - N.dot(T[i]) * T[i]).normalized()
        B = T[i].cross(N)
        ring = []
        for (u, v) in profile:
            ring.append(len(verts))
            verts.append(tuple(P[i] + u * N + v * B))
        rings.append(ring)
    n = len(profile)
    faces = []
    for i in range(len(P) - 1):
        A, Bq = rings[i], rings[i + 1]
        for j in range(n):
            j2 = (j + 1) % n
            faces.append((A[j], A[j2], Bq[j2], Bq[j]))
    if caps:
        faces.append(tuple(reversed(rings[0])))
        faces.append(tuple(rings[-1]))
    part.add(verts, faces, look, None, drop)


def circle(r, n):
    return [(r * math.cos(2 * math.pi * j / n), r * math.sin(2 * math.pi * j / n)) for j in range(n)]


def rect(w, h):
    return [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)]


def beam(part, p0, p1, w, h, look, up=(0, 0, 1), drop=False):
    """A box beam from p0 to p1: `w` across (towards up x along), `h` towards `up`."""
    tube(part, [p0, p1], [(-h / 2, -w / 2), (h / 2, -w / 2), (h / 2, w / 2), (-h / 2, w / 2)], look, drop, up)


def nut(part, centre, axis, r, h, look, rng, drop=True):
    a0 = rng.random() * math.pi / 3
    c = Vector(centre)
    m = frame(c, c + Vector(axis).normalized() * h)
    v, f, _ = lathe([(0, 0), (r, 0), (r, h), (0, h)], 6, a0)
    part.add(v, f, look, m, drop)


def ring_gear(part, r_in, r_root, r_tip, teeth, z0, z1, look, m=None):
    """A gear ring in local XY: top, outer toothed side and inner side (bottom left open)."""
    n = 2 * teeth
    outer, inner = [], []
    for j in range(n):
        a = 2 * math.pi * j / n
        r = r_tip if j % 2 else r_root
        outer.append((r * math.cos(a), r * math.sin(a)))
        inner.append((r_in * math.cos(a), r_in * math.sin(a)))
    verts = [(x, y, z0) for x, y in outer] + [(x, y, z1) for x, y in outer] + \
            [(x, y, z0) for x, y in inner] + [(x, y, z1) for x, y in inner]
    O0, O1, I0, I1 = 0, n, 2 * n, 3 * n
    faces = []
    for j in range(n):
        j2 = (j + 1) % n
        faces.append((O0 + j, O0 + j2, O1 + j2, O1 + j))      # outer side
        faces.append((I1 + j, I1 + j2, O1 + j2, O1 + j))      # top
        faces.append((I0 + j, I1 + j, I1 + j2, I0 + j2))      # inner side
    part.add(verts, faces, look, m)


def sector_gear(part, x0, x1, r_hub, r_root, r_tip, a0, a1, teeth, look):
    """A toothed sector in the elevation frame's YZ plane (angles from +Y towards +Z)."""
    n = 2 * teeth + 1
    outer, inner = [], []
    for j in range(n):
        a = math.radians(a0 + (a1 - a0) * j / (n - 1))
        r = r_tip if j % 2 else r_root
        outer.append((r * math.cos(a), r * math.sin(a)))
        inner.append((r_hub * math.cos(a), r_hub * math.sin(a)))
    verts = []
    for x in (x0, x1):
        verts += [(x, y, z) for y, z in outer]
        verts += [(x, y, z) for y, z in inner]
    O0, I0, O1, I1 = 0, n, 2 * n, 3 * n
    faces = []
    for j in range(n - 1):
        faces.append((O0 + j, O0 + j + 1, O1 + j + 1, O1 + j))
        faces.append((I0 + j, I1 + j, I1 + j + 1, I0 + j + 1))
        faces.append((I0 + j, I0 + j + 1, O0 + j + 1, O0 + j))
        faces.append((I1 + j, O1 + j, O1 + j + 1, I1 + j + 1))
    faces.append((O0, O1, I1, I0))
    faces.append((O0 + n - 1, I0 + n - 1, I1 + n - 1, O1 + n - 1))
    part.add(verts, faces, look)


# ---------------------------------------------------------------- the four parts
def build(seed=1986):
    rng = random.Random(seed)
    base = Part('SM_AnyDish_Base', 0, 'Mech')
    azim = Part('SM_AnyDish_Azimuth', 1, 'Mech')
    elev = Part('SM_AnyDish_Elevation', 2, 'Mech')
    dish = Part('SM_AnyDish_Dish', 2, 'Dish')

    # ------------------------------------------------ Base: concrete foot, plate, drum, azimuth drive
    chamfer_box(base, 0.85, 0.85, 0.0, 0.30, 0.03, 'concrete')
    box(base, (-0.60, -0.60, 0.30), (0.60, 0.60, 0.335), 'steel_grey')
    anchors = [(sx * 0.52, sy * 0.52) for sx in (-1, 1) for sy in (-1, 1)] + [(0.52, 0.30), (-0.52, -0.30), (0.30, -0.52), (-0.30, 0.52)]
    for x, y in anchors:
        p = Vector((x, y, 0.335))
        nut(base, p, (0, 0, 1), 0.028, 0.03, 'bolt', rng)
        cylinder(base, p, p + Vector((0, 0, 0.055)), 0.013, 6, 'bolt', drop=True)
    v, f, _ = lathe([(0, 0.335), (0.50, 0.335), (0.50, 0.36), (0.44, 0.36), (0.44, 0.58),
                     (0.47, 0.58), (0.47, 0.62), (0, 0.62)], 20)
    base.add(v, f, 'steel_grey')
    for k in range(8):   # gussets from plate to drum
        a = math.radians(22.5 + 45 * k)
        d = Vector((math.cos(a), math.sin(a), 0))
        s = Vector((-d.y, d.x, 0)) * 0.006
        p_in, p_out = d * 0.43, d * 0.58
        pts = [p_in + Vector((0, 0, 0.335)), p_out + Vector((0, 0, 0.335)), p_in + Vector((0, 0, 0.55))]
        verts = [tuple(p - s) for p in pts] + [tuple(p + s) for p in pts]
        base.add(verts, [(0, 2, 1), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], 'steel_grey')
    # azimuth drive (fixed): gearbox on the drum's east side, pinion up into the turning ring gear
    box(base, (0.53, -0.09, 0.40), (0.69, 0.09, 0.58), 'olive')
    box(base, (0.45, -0.07, 0.43), (0.53, 0.07, 0.55), 'steel_grey')            # mounting lug
    cylinder(base, (0.515, 0, 0.58), (0.515, 0, 0.676), 0.036, 12, 'gear_steel')  # pinion
    cylinder(base, (0.69, 0, 0.49), (0.725, 0, 0.49), 0.024, 8, 'steel_grey', drop=True)  # hand crank socket
    star_cylinder(base, (0.61, -0.09, 0.49), (0.61, -0.36, 0.49), 0.072, 0.062, 10, 'motor_grey')
    cylinder(base, (0.61, -0.36, 0.49), (0.61, -0.39, 0.49), 0.058, 12, 'steel_grey')   # brake
    box(base, (0.57, -0.26, 0.555), (0.65, -0.16, 0.60), 'motor_grey', drop=True)        # terminal box
    box(base, (0.44, 0.09, 0.56), (0.50, 0.15, 0.61), 'junction_grey', drop=True)       # limit switch
    # conduit: out of the drum on the west side, over the foot and down into the ground
    tube(base, [(-0.43, 0.15, 0.44), (-0.58, 0.15, 0.44), (-0.70, 0.15, 0.40), (-0.78, 0.15, 0.345),
                (-0.86, 0.15, 0.33), (-0.905, 0.15, 0.28), (-0.91, 0.15, 0.15), (-0.91, 0.15, -0.20)],
         circle(0.022, 8), 'conduit')
    cylinder(base, (-0.425, 0.15, 0.44), (-0.465, 0.15, 0.44), 0.034, 8, 'conduit', drop=True)  # gland

    # ------------------------------------------------ Azimuth: ring gear, column, ladder, yoke, drives, box
    ring_gear(azim, 0.36, 0.445, 0.47, 36, 0.002, 0.058, 'gear_steel')
    oct_r = 0.30 / math.cos(math.radians(22.5))
    v, f, _ = lathe([(0, 0.058), (0.34 / math.cos(math.radians(22.5)), 0.058),
                     (0.34 / math.cos(math.radians(22.5)), 0.10), (oct_r, 0.10), (oct_r, 1.16),
                     (0.36 / math.cos(math.radians(22.5)), 1.16), (0.36 / math.cos(math.radians(22.5)), 1.22),
                     (0, 1.22)], 8, math.radians(22.5))
    azim.add(v, f, 'steel_grey')
    for k in range(4):  # column stiffeners on the corners
        a = math.radians(45 + 90 * k)
        d = Vector((math.cos(a), math.sin(a), 0))
        beam(azim, d * (oct_r - 0.01) + Vector((0, 0, 0.10)), d * (oct_r - 0.01) + Vector((0, 0, 1.16)),
             0.05, 0.06, 'steel_grey', up=tuple(d))
    v, f, _ = lathe([(0, 1.22), (0.40, 1.22), (0.40, 1.28), (0, 1.28)], 16)
    azim.add(v, f, 'steel_grey')
    zc = H_EL - H_AZ   # the elevation axle in this frame (2.0)
    for sx in (-1, 1):
        beam(azim, (sx * 0.30, 0, 1.28), (sx * 1.10, 0, zc - 0.31), 0.22, 0.08, 'steel_grey', up=(0, 0, 1))
        # broad cheek plates under the bearings (the sheet's yoke ears), clear of the reflector's sweep
        box(azim, (min(sx * 1.08, sx * 1.22), -0.16, zc - 0.36), (max(sx * 1.08, sx * 1.22), 0.16, zc - 0.13), 'steel_grey')
        box(azim, (min(sx * 1.07, sx * 1.23), -0.13, zc - 0.14), (max(sx * 1.07, sx * 1.23), 0.13, zc - 0.085), 'steel_grey')
        # bearing: a tube the axle runs through (bore 72 mm, axle 65 mm)
        v, f, _ = lathe([(0.072, 0.0), (0.11, 0.0), (0.11, 0.16), (0.072, 0.16), (0.072, 0.0)], 14)
        azim.add(v, f, 'steel_grey', frame((sx * 1.07, 0, zc), (sx * 1.23, 0, zc)))
        for dy in (-0.10, 0.10):
            nut(azim, (sx * 1.15 + 0.04 * sx, dy, zc - 0.085), (0, 0, 1), 0.016, 0.018, 'bolt', rng)
            nut(azim, (sx * 1.15 - 0.04 * sx, dy, zc - 0.085), (0, 0, 1), 0.016, 0.018, 'bolt', rng)
    box(azim, (-1.15, -0.09, zc - 0.34), (1.15, 0.09, zc - 0.20), 'steel_grey')   # crossbar
    box(azim, (-0.22, -0.095, zc - 0.32), (0.22, -0.09, zc - 0.22), 'stencil', drop=True)  # number plate (blank)
    # elevation drive (east): bracket, gearbox, pinion, motor, brake, limit switches
    box(azim, (1.22, -0.08, zc - 0.60), (1.315, 0.08, zc - 0.52), 'steel_grey')
    box(azim, (1.315, -0.10, zc - 0.60), (1.49, 0.10, zc - 0.38), 'olive')
    cylinder(azim, (1.265, 0, zc - 0.47), (1.315, 0, zc - 0.47), 0.038, 12, 'gear_steel')
    star_cylinder(azim, (1.49, 0, zc - 0.49), (1.80, 0, zc - 0.49), 0.085, 0.074, 10, 'motor_grey')
    cylinder(azim, (1.80, 0, zc - 0.49), (1.83, 0, zc - 0.49), 0.062, 12, 'steel_grey')
    box(azim, (1.58, -0.05, zc - 0.41), (1.68, 0.05, zc - 0.36), 'motor_grey', drop=True)
    cylinder(azim, (1.49, 0.10, zc - 0.44), (1.49, 0.13, zc - 0.44), 0.022, 8, 'steel_grey', drop=True)  # crank socket
    for zz in (zc - 0.30, zc - 0.20):   # limit switches on the post, clear of the sector
        box(azim, (1.10, 0.16, zz - 0.03), (1.19, 0.22, zz + 0.03), 'junction_grey', drop=True)
    # ladder with cage on the back (-Y), turning with the column
    ly = -0.42
    for sx in (-1, 1):
        box(azim, (sx * 0.20 - 0.006, ly - 0.03, 0.08), (sx * 0.20 + 0.006, ly + 0.03, 1.62), 'steel_grey')
        for zz in (0.20, 1.10):
            box(azim, (sx * 0.20 - 0.02, ly + 0.03, zz - 0.02), (sx * 0.20 + 0.02, -0.29, zz + 0.02), 'steel_grey')
    for k in range(5):
        zz = 0.30 + 0.27 * k
        cylinder(azim, (-0.20, ly, zz), (0.20, ly, zz), 0.012, 6, 'steel_grey')
    hoop = []
    for k in range(11):
        a = math.radians(180 + 18 * k)
        hoop.append((0.30 * math.cos(a), ly - 0.02 + 0.32 * math.sin(a)))
    for zz in (0.62, 1.10, 1.55):
        pts = [(-0.20, ly, zz), (-0.30, ly - 0.02, zz)] + [(x, y, zz) for x, y in hoop[1:-1]] + [(0.30, ly - 0.02, zz), (0.20, ly, zz)]
        tube(azim, pts, rect(0.04, 0.008), 'steel_grey', up=(0, 0, 1))
    for k in (3, 5, 7):
        x, y = hoop[k]
        tube(azim, [(x, y, 0.62), (x, y, 1.55)], rect(0.008, 0.035), 'steel_grey', up=(x, y - ly, 0))
    # junction box on the column's west face, its conduit down into the drum (cable wrap)
    box(azim, (-0.47, -0.14, 0.35), (-0.31, 0.14, 0.73), 'junction_grey')
    box(azim, (-0.478, -0.125, 0.365), (-0.47, 0.125, 0.715), 'junction_grey')
    for zz in (0.42, 0.66):
        cylinder(azim, (-0.476, 0.132, zz - 0.03), (-0.476, 0.132, zz + 0.03), 0.009, 6, 'steel_grey', drop=True)
    box(azim, (-0.49, -0.12, 0.52), (-0.478, -0.08, 0.57), 'steel_grey', drop=True)
    tube(azim, [(-0.40, 0.0, 0.35), (-0.40, 0.0, 0.20), (-0.385, 0.0, 0.14), (-0.355, 0.0, 0.11), (-0.35, 0.0, 0.08)],
         circle(0.018, 8), 'conduit')
    cylinder(azim, (-0.40, 0.0, 0.35), (-0.40, 0.0, 0.32), 0.026, 8, 'conduit', drop=True)
    # signal cable: out of the west axle end, a slack loop, down the arm and column into the box
    tube(azim, [(-1.312, 0.0, zc), (-1.33, 0.02, zc - 0.06), (-1.31, 0.06, zc - 0.20), (-1.22, 0.10, zc - 0.31),
                (-1.10, 0.13, zc - 0.36), (-0.70, 0.13, zc - 0.55), (-0.48, 0.13, 1.34), (-0.48, 0.13, 1.20),
                (-0.40, 0.12, 1.12), (-0.335, 0.12, 1.05), (-0.335, 0.10, 0.95), (-0.37, 0.08, 0.80), (-0.40, 0.07, 0.735)],
         circle(0.011, 6), 'cable')

    # ------------------------------------------------ Elevation: axle, cradle, sector gear (origin on the axle)
    cylinder(elev, (-1.285, 0, 0), (1.27, 0, 0), 0.065, 14, 'steel_grey')
    cylinder(elev, (-1.30, 0, 0), (-1.285, 0, 0), 0.085, 14, 'steel_grey')                # west end cap (cable gland)
    for sx in (-1, 1):
        cylinder(elev, (sx * 0.29, 0, 0), (sx * 0.21, 0, 0), 0.10, 14, 'steel_grey')      # clamps
        box(elev, (min(sx * 0.22, sx * 0.28), -0.14, 0.02), (max(sx * 0.22, sx * 0.28), 0.14, 0.36), 'steel_grey')
    box(elev, (-0.36, -0.36, 0.32), (0.36, 0.36, 0.365), 'steel_grey')                    # hub mount
    for sx in (-1, 1):
        for sy in (-1, 1):
            nut(elev, (sx * 0.30, sy * 0.30, 0.32), (0, 0, -1), 0.018, 0.02, 'bolt', rng)
    sector_gear(elev, 1.27, 1.30, 0.09, 0.40, 0.425, -100.0, 15.0, 18, 'gear_steel')
    cylinder(elev, (1.265, 0, 0), (1.305, 0, 0), 0.11, 14, 'steel_grey')                  # sector hub

    # ------------------------------------------------ Dish: reflector, ribs, hub, feed, lamp, cable
    rings = [0.0, 0.35, 0.70, 1.05, 1.40, 1.70, 2.0]
    prof = [(r, z_front(r)) for r in rings]
    prof += [(2.035, RIM_Z + 0.004), (2.04, RIM_Z - 0.035), (1.985, RIM_Z - 0.04)]
    prof += [(r, z_back(r)) for r in reversed(rings[:-1])]
    v, f, seg = lathe(prof, 48, 0.0)
    looks = ['reflector' if s < len(rings) - 1 or s >= len(rings) + 2 else 'paint_white' for s in seg]
    dish.add(v, f, looks)
    # ribs behind the 16 panel seams
    for k in range(16):
        a = 2 * math.pi * k / 16
        d, s = Vector((math.cos(a), math.sin(a), 0)), Vector((-math.sin(a), math.cos(a), 0)) * 0.025
        rs = [0.32, 0.75, 1.20, 1.60, 1.975]
        verts, faces = [], []
        for r in rs:
            depth = 0.15 - (0.10 * (r - 0.32) / (1.975 - 0.32))
            top, bot = d * r + Vector((0, 0, z_back(r) - 0.002)), d * r + Vector((0, 0, z_back(r) - depth))
            verts += [tuple(top - s), tuple(top + s), tuple(bot + s), tuple(bot - s)]
        for i in range(len(rs) - 1):
            a0, b0 = 4 * i, 4 * (i + 1)
            faces += [(a0 + 0, a0 + 3, b0 + 3, b0 + 0), (a0 + 1, b0 + 1, b0 + 2, a0 + 2), (a0 + 3, a0 + 2, b0 + 2, b0 + 3)]
            faces.append((a0 + 0, b0 + 0, b0 + 1, a0 + 1))
        e = 4 * (len(rs) - 1)
        faces.append((e, e + 1, e + 2, e + 3))
        faces.append((3, 2, 1, 0))
        dish.add(verts, faces, 'paint_white')
    # ring rib at 1.15 m
    verts, faces = [], []
    n = 48
    for j in range(n):
        a = 2 * math.pi * (j + 0.5) / n
        d = Vector((math.cos(a), math.sin(a), 0))
        for r, dz in ((1.125, 0.0), (1.175, 0.0), (1.175, -0.10), (1.125, -0.10)):
            p = d * r + Vector((0, 0, z_back(r) - 0.002 + dz))
            verts.append(tuple(p))
    for j in range(n):
        a0, b0 = 4 * j, 4 * ((j + 1) % n)
        faces += [(a0 + 0, a0 + 3, b0 + 3, b0 + 0), (a0 + 1, b0 + 1, b0 + 2, a0 + 2), (a0 + 3, a0 + 2, b0 + 2, b0 + 3),
                  (a0 + 0, b0 + 0, b0 + 1, a0 + 1)]
    dish.add(verts, faces, 'paint_white')
    # hub drum and its bolt circle
    v, f, _ = lathe([(0, 0.365), (0.33, 0.365), (0.33, z_back(0.33) - 0.003), (0, z_back(0.33) - 0.003)], 24)
    dish.add(v, f, 'paint_white')
    for k in range(12):   # bolt circle round the hub's side flange
        a = 2 * math.pi * (k + 0.5) / 12
        nut(dish, (0.33 * math.cos(a), 0.33 * math.sin(a), 0.47), (math.cos(a), math.sin(a), 0), 0.014, 0.012, 'bolt', rng)
    # rim bolts on the lip (they read at array distance as a dotted edge)
    for k in range(24):
        a = 2 * math.pi * (k + 0.5) / 24
        p = Vector((2.041 * math.cos(a), 2.041 * math.sin(a), RIM_Z - 0.018))
        nut(dish, p, (math.cos(a), math.sin(a), 0), 0.010, 0.008, 'bolt', rng)
    # feed horn (mouth towards the reflector), collar, three struts, LNA box, red lamp
    horn = [(0.0, 2.19), (0.045, 2.19), (0.145, 1.975), (0.152, 1.975), (0.160, 1.985), (0.055, 2.20),
            (0.055, 2.26), (0.085, 2.26), (0.085, 2.28), (0.0, 2.28)]
    v, f, seg = lathe(horn, 16)
    dish.add(v, f, ['horn_inside' if s < 2 else 'cast_alu' for s in seg])
    z_col = 2.06
    r_horn = 0.160 + (0.055 - 0.160) * (z_col - 1.985) / (2.20 - 1.985)
    v, f, _ = lathe([(r_horn + 0.002, z_col - 0.03), (0.175, z_col - 0.03), (0.175, z_col + 0.03), (r_horn - 0.012, z_col + 0.03),
                     (r_horn + 0.002, z_col - 0.03)], 16)
    dish.add(v, f, 'paint_white')
    strut_a = [-90.0, 30.0, 150.0]
    for a in strut_a:
        d = Vector((math.cos(math.radians(a)), math.sin(math.radians(a)), 0))
        p0 = d * 2.0 + Vector((0, 0, RIM_Z - 0.01))
        p1 = d * 0.17 + Vector((0, 0, z_col))
        tube(dish, [p0, p1], circle(0.022, 8), 'paint_white')
        box(dish, (-0.03, -0.035, -0.02), (0.03, 0.035, 0.03), 'paint_white', drop=True, m=frame(p0, p0 + Vector((0, 0, 1)), up=tuple(d)))
    box(dish, (-0.065, -0.055, 2.28), (0.065, 0.055, 2.40), 'junction_grey')                # LNA box
    cylinder(dish, (0, 0, 2.40), (0, 0, 2.43), 0.036, 12, 'cable')
    v, f, _ = lathe([(0.0, 2.43), (0.035, 2.43), (0.031, 2.452), (0.018, 2.468), (0.0, 2.474)], 12)
    dish.add(v, f, 'lamp_red')
    # coax: from the LNA down the top strut (-Y), round the rim and along the rib to the hub
    d = Vector((0, -1, 0))
    pts = [Vector((0.03, -0.05, 2.30)), Vector((0.035, -0.16, 2.10))]
    for t in (0.15, 0.35, 0.55, 0.75, 0.93):
        p = (d * 0.17 + Vector((0, 0, z_col))).lerp(d * 2.0 + Vector((0, 0, RIM_Z - 0.01)), t)
        pts.append(p + Vector((0.035, 0, 0.02)))
    pts += [Vector((0.04, -2.06, RIM_Z - 0.02)), Vector((0.045, -2.0, RIM_Z - 0.09))]
    for r in (1.85, 1.55, 1.25, 0.95, 0.65, 0.40):
        pts.append(Vector((0.045, -r, z_back(r) - 0.03)))
    pts.append(Vector((0.045, -0.33, 0.40)))
    tube(dish, pts, circle(0.010, 6), 'cable')
    for t in (0.35, 0.75):   # clips on the strut
        p = (d * 0.17 + Vector((0, 0, z_col))).lerp(d * 2.0 + Vector((0, 0, RIM_Z - 0.01)), t)
        box(dish, (-0.008, -0.012, -0.02), (0.06, 0.012, 0.035), 'steel_grey', drop=True, m=Matrix.Translation(p))

    parts = [base, azim, elev, dish]
    for p in parts:
        p.finish()
    return parts


ORIGINS = {'SM_AnyDish_Base': (0, 0, 0), 'SM_AnyDish_Azimuth': (0, 0, H_AZ),
           'SM_AnyDish_Elevation': (0, 0, H_EL), 'SM_AnyDish_Dish': (0, 0, H_EL)}
LEVELS = {'SM_AnyDish_Base': 0, 'SM_AnyDish_Azimuth': 1, 'SM_AnyDish_Elevation': 2, 'SM_AnyDish_Dish': 2}
