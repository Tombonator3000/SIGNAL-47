"""Disktoppens utstyr i Caliche-butikken (modelloeft A, `checkout_kit`).

Blender 5.2: blender -b --factory-startup -P build_checkout_kit.py -- UTMAPPE [geo]

Alt bygges fra tallene i denne fila (eget arbeid, ingen eksterne teksturer). Fem mesh:
SM_CalicheLift_CheckoutPad, _ScannerBeam, _CardReader, _CashierDisplay, _SidearmTray.
Geometrien skrives i centimeter i Blender-aksene x = hoeyre sett fra betjenten, y = bort fra
betjenten (mot kunden), z = opp. Unreal faar (x, -y, z) gjennom import_recipe.import_mesh.
`geo` hopper over bakingen (bare geometri, UV, FBX og maalerapport).
"""
import bpy, bmesh, sys, os, json, math, time, random
import numpy as np
from math import pi, sin, cos, radians, sqrt
from mathutils import Vector

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0]) if ARGV else os.path.abspath('out')
GEO_ONLY = 'geo' in ARGV[1:]
os.makedirs(OUT, exist_ok=True)
T0 = time.time()
CM = 0.01
TD = 1024            # px per metre (plan: 1024 px/m inne i butikken)
ATLAS = 2048
SHEET = 2048         # trykkarket: 1 m x 1 m
PAD_PX = 8
SEED = 47
MAT_FINAL = 'M_CalicheLift_Checkout'
TEX = 'T_CalicheLift_Checkout'
BUDGET = (800, 2500)
PROBLEMS = []
random.seed(SEED)


def log(*a):
    print('[checkout_kit %6.1fs]' % (time.time() - T0), *a, flush=True)


# ----------------------------------------------------------------------------- geometri
class B:
    """Samler punkter (cm) og flater med bakemateriale."""

    def __init__(self):
        self.v, self.f, self.m, self.fills = [], [], [], []

    def vert(self, p):
        self.v.append((float(p[0]), float(p[1]), float(p[2])))
        return len(self.v) - 1

    def face(self, ids, mat):
        self.f.append(tuple(ids)); self.m.append(mat)

    def fo(self, ids, mat, want):
        """Flate vendt mot retningen `want`."""
        n = Vector((0, 0, 0))
        pts = [Vector(self.v[i]) for i in ids]
        for i, p in enumerate(pts):
            q = pts[(i + 1) % len(pts)]
            n += Vector(((p.y - q.y) * (p.z + q.z), (p.z - q.z) * (p.x + q.x), (p.x - q.x) * (p.y + q.y)))
        self.face(ids if n.dot(Vector(want)) >= 0 else list(reversed(ids)), mat)

    def box(self, x0, x1, y0, y1, z0, z1, mat, skip=''):
        c = [self.vert((x, y, z)) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        sides = {'-z': ((0, 1, 3, 2), (0, 0, -1)), '+z': ((4, 5, 7, 6), (0, 0, 1)),
                 '-y': ((0, 1, 5, 4), (0, -1, 0)), '+y': ((2, 3, 7, 6), (0, 1, 0)),
                 '-x': ((0, 2, 6, 4), (-1, 0, 0)), '+x': ((1, 3, 7, 5), (1, 0, 0))}
        for key, (ids, want) in sides.items():
            if key not in skip.split():
                self.fo([c[i] for i in ids], mat, want)

    def ring_rrect(self, cx, cy, w, d, r, seg, o, z):
        rr = max(r - o, 0.0008)
        hw, hd = w / 2 - o, d / 2 - o
        out = []
        for k, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
            for i in range(seg + 1):
                a = k * pi / 2 + (pi / 2) * i / seg
                out.append(self.vert((cx + sx * (hw - rr) + rr * cos(a), cy + sy * (hd - rr) + rr * sin(a), z)))
        return out

    def sweep(self, cx, cy, w, d, r, seg, profile, mats):
        """Profil (innrykk o, hoyde z) rundt et avrundet rektangel. Gir ringene."""
        rings = [self.ring_rrect(cx, cy, w, d, r, seg, o, z) for o, z in profile]
        n = len(rings[0])
        for i in range(len(rings) - 1):
            mat = mats[i] if isinstance(mats, (list, tuple)) else mats
            for j in range(n):
                k = (j + 1) % n
                self.face((rings[i][j], rings[i][k], rings[i + 1][k], rings[i + 1][j]), mat)
        return rings

    def cap(self, ring, mat, up=True):
        self.face(ring if up else list(reversed(ring)), mat)

    def lathe(self, cx, cy, profile, seg, mat, cap_top=False):
        """Profil (radius, z) rundt z-aksen i (cx, cy)."""
        rings = [[self.vert((cx + r * cos(2 * pi * j / seg), cy + r * sin(2 * pi * j / seg), z)) for j in range(seg)]
                 for r, z in profile]
        for i in range(len(rings) - 1):
            for j in range(seg):
                k = (j + 1) % seg
                self.face((rings[i][j], rings[i][k], rings[i + 1][k], rings[i + 1][j]), mat)
        if cap_top:
            self.face(rings[-1], mat)
        return rings

    def prism_x(self, prof, x0, x1, mat):
        """Profil (y, z) mot klokka sett fra +x, trukket langs x."""
        a = [self.vert((x0, y, z)) for y, z in prof]
        b = [self.vert((x1, y, z)) for y, z in prof]
        n = len(prof)
        for i in range(n):
            k = (i + 1) % n
            self.face((a[i], a[k], b[k], b[i]), mat)
        self.face(b, mat)
        self.face(list(reversed(a)), mat)

    def tube(self, pts, r, seg, mat, caps=True):
        pts = [Vector(p) for p in pts]
        rings, n1 = [], None
        for i, p in enumerate(pts):
            t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
            if n1 is None:
                n1 = t.orthogonal().normalized()
            n1 = (n1 - t * n1.dot(t)).normalized()
            n2 = t.cross(n1)
            rings.append([self.vert(p + r * (cos(2 * pi * j / seg) * n1 + sin(2 * pi * j / seg) * n2)) for j in range(seg)])
        for i in range(len(rings) - 1):
            for j in range(seg):
                k = (j + 1) % seg
                self.face((rings[i][j], rings[i][k], rings[i + 1][k], rings[i + 1][j]), mat)
        if caps:
            self.face(rings[-1], mat)
            self.face(list(reversed(rings[0])), mat)

    def dome(self, c, axis, r, h, seg, mat, rings=3):
        c, t = Vector(c), Vector(axis).normalized()
        n1 = t.orthogonal().normalized(); n2 = t.cross(n1)
        rs = []
        for q in range(rings):
            phi = (pi / 2) * q / rings
            rs.append([self.vert(c + t * (h * sin(phi)) + r * cos(phi) * (cos(2 * pi * j / seg) * n1 + sin(2 * pi * j / seg) * n2))
                       for j in range(seg)])
        top = self.vert(c + t * h)
        for i in range(rings - 1):
            for j in range(seg):
                k = (j + 1) % seg
                self.face((rs[i][j], rs[i][k], rs[i + 1][k], rs[i + 1][j]), mat)
        for j in range(seg):
            self.face((rs[-1][j], rs[-1][(j + 1) % seg], top), mat)

    def window(self, y, sign, outer, inner, depth, m_frame, m_wall, m_floor):
        """Vindu i en flate i planet y, flatenormal (0, sign, 0). outer/inner = (x0, x1, z0, z1)."""
        def rect(r, yy):
            x0, x1, z0, z1 = r
            return [self.vert(p) for p in ((x0, yy, z0), (x1, yy, z0), (x1, yy, z1), (x0, yy, z1))]
        o, i, f = rect(outer, y), rect(inner, y), rect(inner, y - sign * depth)
        cx, cz = (inner[0] + inner[1]) / 2, (inner[2] + inner[3]) / 2
        for k in range(4):
            q = (k + 1) % 4
            self.fo((o[k], o[q], i[q], i[k]), m_frame, (0, sign, 0))
            mid = (Vector(self.v[i[k]]) + Vector(self.v[i[q]])) / 2
            self.fo((i[k], i[q], f[q], f[k]), m_wall, (cx - mid.x, 0, cz - mid.z))
        self.fo(f, m_floor, (0, sign, 0))

    def build(self, name, bevel=None):
        me = bpy.data.meshes.new(name)
        me.from_pydata([tuple(c * CM for c in p) for p in self.v], [], self.f)
        names = list(dict.fromkeys(self.m + [f[2] for f in self.fills]))
        for n in names:
            me.materials.append(bake_mat(n))
        for poly, m in zip(me.polygons, self.m):
            poly.material_index = names.index(m)
        me.update()
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        if self.fills:
            bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
            for outer, inner, mat in self.fills:
                edges = []
                for ring in (outer, inner):
                    for j in range(len(ring)):
                        e = bm.edges.get((bm.verts[ring[j]], bm.verts[ring[(j + 1) % len(ring)]]))
                        assert e is not None, 'fill edge'
                        edges.append(e)
                got = bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=edges, normal=(0, 0, 1))
                faces = [g for g in got['geom'] if isinstance(g, bmesh.types.BMFace)]
                assert faces, 'fill gave nothing'
                for f in faces:
                    f.material_index = names.index(mat)
                    f.normal_update()
                    if f.normal.z < 0:
                        f.normal_flip()
            bm.to_mesh(me); bm.free()
        bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-6)
        bm.to_mesh(me); bm.free()
        if bevel:
            mod = ob.modifiers.new('bevel', 'BEVEL')
            mod.width, mod.segments = bevel[0] * CM, bevel[1]
            mod.limit_method, mod.angle_limit = 'ANGLE', radians(28)
            mod.miter_outer = 'MITER_ARC'
            apply_mod(ob, 'bevel')
        return ob


def select_only(obs, active=None):
    bpy.context.view_layer.update()
    for o in bpy.context.view_layer.objects:
        if o is not None:
            o.select_set(False)
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active or obs[0]


def apply_mod(ob, name):
    select_only([ob])
    bpy.ops.object.modifier_apply(modifier=name)


def chaikin(pts, times=2):
    pts = [Vector(p) for p in pts]
    for _ in range(times):
        out = [pts[0]]
        for a, b in zip(pts, pts[1:]):
            out += [a.lerp(b, .25), a.lerp(b, .75)]
        out.append(pts[-1]); pts = out
    return pts


def join(name, parts):
    select_only(parts, parts[0])
    if len(parts) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name; ob.data.name = name
    me = ob.data
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-6)
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=1e-6)
    bmesh.ops.triangulate(bm, faces=bm.faces, quad_method='BEAUTY', ngon_method='BEAUTY')
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0) > radians(50))
    bm.to_mesh(me); bm.free()
    mod = ob.modifiers.new('wn', 'WEIGHTED_NORMAL')
    mod.keep_sharp, mod.weight, mod.mode = True, 60, 'FACE_AREA'
    apply_mod(ob, 'wn')
    return ob


# -- de fem objektene ---------------------------------------------------------
def build_pad():
    b = B()
    # Staalramme 93 x 47 x 0,5 med 9 mm kant; matta ligger 0,8 mm under kanten.
    b.sweep(0, 0, 93, 47, 1.0, 8, [(0, 0), (0, .42), (.08, .5), (.82, .5), (.9, .44), (.9, .38)], 'paint_frame')
    mat = b.sweep(0, 0, 93, 47, 1.0, 8, [(.9, .38), (.96, .42)], 'rubber_mat')
    # Skannervindu 14 x 10 ved +32,5 / +10,5 (Blender y; Unreal -10,5), topp i flukt med ramma.
    bz = b.sweep(32.5, 10.5, 14, 10, 1.6, 6,
                 [(0, .42), (0, .46), (.04, .5), (1.0, .5), (1.06, .46), (1.06, .30), (1.3, .30), (1.3, .15)],
                 ['stainless'] * 5 + ['rubber', 'rubber'])
    b.cap(bz[-1], 'glass')
    b.fills.append((mat[-1], bz[0], 'rubber_mat'))
    return join('SM_CalicheLift_CheckoutPad', [b.build('pad')])


def build_beam():
    # Roed linse 10,8 x 0,8 x 0,25: halv kapsel med riller, ett spor M_SodaRedLit.
    L, W, H, e = 5.4, .4, .25, .45
    xs = [-L + e * t for t in (0, .08, .25, .5, .75)] + [(-L + e) + (2 * (L - e)) * i / 26 for i in range(27)] + \
         [L - e * t for t in (.75, .5, .25, .08, 0)]
    m = 13
    verts, faces = [], []
    for x in xs:
        u = max(0.0, (abs(x) - (L - e)) / e)
        s = max(sqrt(max(0.0, 1 - u * u)), .06)
        ridge = 1 - .14 * (.5 - .5 * cos(2 * pi * x / .8)) if u == 0 else 1
        for j in range(m):
            t = pi * j / (m - 1)
            verts.append((x * CM, W * cos(t) * s * CM, H * sin(t) * s * ridge * CM))
    for i in range(len(xs) - 1):
        for j in range(m - 1):
            a = i * m + j
            faces.append((a, a + 1, a + m + 1, a + m))
    faces.append(tuple(reversed(range(m))))
    faces.append(tuple(range((len(xs) - 1) * m, len(xs) * m)))
    me = bpy.data.meshes.new('beam'); me.from_pydata(verts, [], faces)
    ob = bpy.data.objects.new('beam', me); bpy.context.scene.collection.objects.link(ob)
    me.materials.append(bpy.data.materials.new('M_SodaRedLit'))
    ob = join('SM_CalicheLift_ScannerBeam', [ob])
    uv = ob.data.uv_layers.new(name='UVMap')
    for l in ob.data.loops:
        p = ob.data.vertices[l.vertex_index].co
        uv.data[l.index].uv = ((p.x / CM + L) / (2 * L), (p.y / CM + W) / (2 * W))
    return ob


READER_SLOPE = math.degrees(math.atan2(4.0 - 2.3, 3.3 + 7.7))


def build_reader():
    # Kortleser 23 x 16 x 4. Kile med sveipespor: innfelt skinne 2,2 bred og 2,5 dyp ved y = +5.
    body = B()
    prof = [(-8, .15), (-8, 2.0), (-7.7, 2.3), (3.3, 4.0), (3.9, 4.0), (4.75, 2.3), (4.85, 2.3), (4.85, 1.5), (5.15, 1.5),
            (5.15, 2.3), (5.25, 2.3), (6.1, 4.0), (7.0, 4.0), (7.0, .15)]
    body.prism_x(list(reversed(prof)), -11.5, 11.5, 'abs_dark')
    ob = body.build('reader_body', bevel=(.10, 2))
    for p in ob.data.polygons:      # foringen i sporet
        c = p.center / CM
        if 3.95 < c.y < 6.05 and c.z < 3.93 and abs(p.normal.x) < .5:
            p.material_index = slot(ob, 'abs_guide')
    ex = B()
    for sx in (-1, 1):
        for y in (-6.4, 5.4):
            ex.lathe(sx * 9.9, y, [(.72, 0), (.72, .19), (.66, .25)], 12, 'rubber')
    # Ledning ut bak, ned i en gjennomfoering i disken.
    cx = 6.5
    ex.tube([(cx, 6.9, 1.9), (cx, 7.28, 1.9)], .40, 10, 'rubber')
    ex.tube(chaikin([(cx, 7.2, 1.9), (cx, 7.5, 1.84), (cx, 7.62, 1.5), (cx, 7.56, .9), (cx, 7.36, .4), (cx, 7.35, .04)], 2),
            .22, 8, 'rubber', caps=False)
    ex.lathe(cx, 7.35, [(.65, 0), (.65, .07), (.58, .13), (.36, .13), (.30, .04)], 16, 'rubber')
    return join('SM_CalicheLift_CardReader', [ob, ex.build('reader_extra')])


def slot(ob, name):
    i = ob.data.materials.find('BK_' + name)
    if i < 0:
        ob.data.materials.append(bake_mat(name)); i = len(ob.data.materials) - 1
    return i


def build_display():
    # Kundedisplay: hus 23 x 3 x 6 paa stamme 4 x 3 x 10,5 med fotplate 10 x 8.
    foot = B()
    r = foot.sweep(0, 0, 10, 8, .8, 5, [(0, 0), (0, .30), (.10, .40)], 'paint_dark')
    foot.cap(r[-1], 'paint_dark')
    collar = B(); collar.box(-2.6, 2.6, -2.1, 2.1, .4, 1.1, 'paint_dark', skip='-z')
    stem = B(); stem.box(-2, 2, -1.5, 1.5, 1.0, 10.6, 'paint_dark', skip='-z +z')
    hs = B()
    x0, x1, z0, z1 = -11.5, 11.5, 10.5, 16.5
    hs.fo([hs.vert(p) for p in ((x0, -1.5, z1), (x1, -1.5, z1), (x1, 1.5, z1), (x0, 1.5, z1))], 'abs_putty', (0, 0, 1))
    hs.fo([hs.vert(p) for p in ((x0, -1.5, z0), (x1, -1.5, z0), (x1, 1.5, z0), (x0, 1.5, z0))], 'abs_putty', (0, 0, -1))
    for x, s in ((x0, -1), (x1, 1)):
        hs.fo([hs.vert(p) for p in ((x, -1.5, z0), (x, 1.5, z0), (x, 1.5, z1), (x, -1.5, z1))], 'abs_putty', (s, 0, 0))
    hs.window(-1.5, -1, (x0, x1, z0, z1), (-10.3, 10.3, 11.8, 15.8), .2, 'abs_putty', 'rubber', 'screen')   # mot betjenten
    hs.window(1.5, 1, (x0, x1, z0, z1), (-7.0, 7.0, 12.0, 15.0), .2, 'abs_putty', 'rubber', 'screen')       # mot kunden
    ex = B()
    cab = chaikin([(2.9, .55, 10.7), (2.9, .55, 9.9), (2.36, .55, 9.2), (2.36, .55, 2.2), (2.36, .55, 1.0)], 2)
    ex.tube(cab, .2, 8, 'rubber', caps=False)
    ex.tube([(2.9, .55, 10.25), (2.9, .55, 10.52)], .34, 10, 'rubber')
    for z in (3.6, 7.4):
        ex.box(1.95, 2.72, .2, .9, z - .22, z + .22, 'paint_dark', skip='-x')
    # Vippeledd mellom stamme og hus, med boltehoder.
    ex.tube([(-2.7, 0, 10.05), (2.7, 0, 10.05)], 1.0, 16, 'paint_dark')
    for sx in (-1, 1):
        ex.dome((sx * 2.7, 0, 10.05), (sx, 0, 0), .5, .22, 10, 'zinc')
    parts = [foot.build('d_foot'), collar.build('d_collar', bevel=(.10, 1)), stem.build('d_stem', bevel=(.14, 1)),
             hs.build('d_house', bevel=(.12, 2)), ex.build('d_extra', bevel=None)]
    return join('SM_CalicheLift_CashierDisplay', parts)


TRAY_FELT_Z = .46


def build_tray():
    # Brett 36 x 24 x 3 i 1,2 mm staalplate: brettede vegger, omlagt kant, filt i bunnen.
    b = B()
    prof = [(.30, .08), (0, .34), (0, 2.78), (.05, 2.92), (.16, 3.0), (.28, 3.0), (.39, 2.92), (.44, 2.78), (.44, 2.45),
            (.12, 2.45), (.12, TRAY_FELT_Z)]
    r = b.sweep(0, 0, 36, 24, .9, 6, prof, 'paint_tray')
    b.cap(r[-1], 'felt')
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.lathe(sx * 15.4, sy * 9.6, [(.9, 0), (.9, .06), (.84, .1)], 16, 'rubber')
            for z in (.95, 1.9):     # nagler i hjoernelaskene
                b.dome((sx * 16.4, sy * 11.88, z), (0, -sy, 0), .27, .11, 10, 'zinc')
    return join('SM_CalicheLift_SidearmTray', [b.build('tray')])


# ----------------------------------------------------------------------------- trykkark
# Ark-cm: region = (origo x, origo y). Laget "lab" paa meshene peker hit.
R_PAD = lambda x, y: (x + 47.5, y + 24.5)
R_READ = lambda x, y: (x + 12.5, y + 58.0)
R_DBACK = lambda x, z: (-x + 38.5, z - 10.5 + 50.0)
R_FOOT = lambda x, y: (x + 58.0, y + 54.0)
DECALS = []
CREAM = (.62, .60, .48)


def dec(ob, col, metal=0., height=0., rough=.5, z=0.):
    ob.location.z = z * .001
    ob['colA'] = col; ob['colB'] = (metal, height * .5 + .5, rough)
    DECALS.append(ob)


def d_mesh(name, pts, faces, pos):
    me = bpy.data.meshes.new(name); me.from_pydata([(x * CM, y * CM, 0) for x, y in pts], [], faces)
    ob = bpy.data.objects.new(name, me); ob.location = (pos[0] * CM, pos[1] * CM, 0)
    return ob


def d_quad(pos, w, h, rot=0.):
    ob = d_mesh('q', [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)], [(0, 1, 2, 3)], pos)
    ob.rotation_euler.z = rot
    return ob


def d_disc(pos, r, n=20):
    return d_mesh('d', [(r * cos(2 * pi * i / n), r * sin(2 * pi * i / n)) for i in range(n)], [tuple(range(n))], pos)


def d_text(s, pos, size, rot=0.):
    cu = bpy.data.curves.new('t', 'FONT'); cu.body = s; cu.size = size * CM
    cu.align_x, cu.align_y = 'CENTER', 'CENTER'
    ob = bpy.data.objects.new('t', cu); ob.location = (pos[0] * CM, pos[1] * CM, 0); ob.rotation_euler.z = rot
    return ob


def screw(pos, r, rng):
    dec(d_disc(pos, r * 1.32), (.02, .02, .02), 0, -.6, .7, z=1)
    dec(d_disc(pos, r), (.50, .49, .45), 1, .35, .36, z=2)
    a = rng.uniform(0, pi)
    for k in (0, pi / 2):
        dec(d_quad(pos, r * 1.25, r * .26, a + k), (.06, .055, .05), 1, -.9, .6, z=3)


def make_decals():
    rng = random.Random(SEED)
    # Matta: slitt silketrykk, vendt mot kunden.
    P = R_PAD
    dec(d_text('CALICHE MOTOR SERVICE', P(-9.5, 1.5), 3.5, pi), CREAM, 0, .05, .6, z=1)
    dec(d_text('THANK YOU - CALL AGAIN', P(-9.5, 5.6), 1.9, pi), CREAM, 0, .05, .6, z=1)
    for (x, y, w, h) in ((-9.5, -1.6, 50, .22), (-9.5, 8.0, 50, .22)):
        dec(d_quad(P(x, y), w, h), CREAM, 0, .05, .6, z=1)
    for x, y in ((-44, -23.05), (44, -23.05), (-44, 23.05), (44, 23.05), (0, -23.05), (0, 23.05), (-46.05, 0), (46.05, 0)):
        screw(P(x, y), .26, rng)
    for sx in (-1, 1):
        for sy in (-1, 1):
            screw(P(32.5 + sx * 5.6, 10.5 + sy * 4.47), .21, rng)
    # Leseren: blank svart etikettplate med kremfarget strek, piler mot sporet, to lysdioder.
    P = R_READ
    dec(d_quad(P(0, -4.3), 21.6, 6.3), CREAM, 0, .1, .4, z=1)
    dec(d_quad(P(0, -4.3), 21.3, 6.0), (.012, .012, .013), 0, .12, .22, z=2)
    for x in (-7.5, -2.5, 2.5):
        ob = d_mesh('a', [(-.9, -.55), (.9, 0), (-.9, .55)], [(0, 1, 2)], P(x, 1.0))
        dec(ob, CREAM, 0, .05, .5, z=1)
    dec(d_quad(P(-2.5, 2.35), 12.5, .12), CREAM, 0, .05, .5, z=1)
    dec(d_disc(P(8.3, 1.0), .34), (.02, .02, .02), 0, -.4, .5, z=1)
    dec(d_disc(P(9.6, 1.0), .34), (.02, .02, .02), 0, -.4, .5, z=1)
    dec(d_disc(P(8.3, 1.0), .24), (.45, .03, .02), 0, .6, .18, z=2)
    dec(d_disc(P(9.6, 1.0), .24), (.05, .22, .06), 0, .6, .18, z=2)
    # Displayets bakside (mot kunden): skruer og typeskilt.
    P = R_DBACK
    for x in (-10.6, 10.6):
        for z in (11.15, 15.85):
            screw(P(x, z), .2, rng)
    dec(d_quad(P(9.25, 13.5), 3.2, 1.3), (.58, .58, .55), 1, .25, .3, z=1)
    dec(d_text('CMS-86', P(9.25, 13.68), .62), (.03, .03, .03), 0, 0, .5, z=2)
    dec(d_quad(P(9.25, 13.18), 2.5, .07), (.03, .03, .03), 0, 0, .5, z=2)
    # Fotplata.
    P = R_FOOT
    for x in (-3.95, 3.95):
        screw(P(x, 0), .27, rng)


def render_sheets():
    sc = bpy.data.scenes.new('Decals')
    for ob in DECALS:
        sc.collection.objects.link(ob)
        m = bpy.data.materials.new('DEC'); m.use_nodes = True
        nt = m.node_tree; nt.nodes.clear()
        em = nt.nodes.new('ShaderNodeEmission'); out = nt.nodes.new('ShaderNodeOutputMaterial')
        nt.links.new(em.outputs[0], out.inputs[0])
        ob.data.materials.append(m)
    cam = bpy.data.objects.new('DecalCam', bpy.data.cameras.new('DecalCam'))
    cam.data.type, cam.data.ortho_scale = 'ORTHO', 1.0
    cam.location = (.5, .5, 1.0); sc.collection.objects.link(cam); sc.camera = cam
    sc.world = bpy.data.worlds.new('DecalWorld')
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 12
    sc.cycles.use_denoising = False; sc.cycles.max_bounces = 0
    sc.render.film_transparent = True
    sc.render.resolution_x = sc.render.resolution_y = SHEET; sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'Standard'; sc.view_settings.look = 'None'
    sc.render.image_settings.file_format = 'PNG'; sc.render.image_settings.color_mode = 'RGBA'
    imgs = []
    for key in ('colA', 'colB'):
        for ob in DECALS:
            c = ob[key]
            ob.data.materials[0].node_tree.nodes['Emission'].inputs[0].default_value = (c[0], c[1], c[2], 1)
        path = os.path.join(OUT, 'work_decal_%s.png' % key)
        sc.render.filepath = path
        bpy.ops.render.render(write_still=True, scene=sc.name)
        img = bpy.data.images.load(path); img.name = 'SHEET_' + key; img.pack()
        imgs.append(img)
    log('decal sheets rendered')
    return imgs


LAB_RULES = {
    'SM_CalicheLift_CheckoutPad': [(lambda c, n: n.z > .7, lambda p: R_PAD(p.x, p.y))],
    'SM_CalicheLift_CardReader': [(lambda c, n: n.z > .7 and c.z > 1.9, lambda p: R_READ(p.x, p.y))],
    'SM_CalicheLift_CashierDisplay': [(lambda c, n: n.y > .7 and c.z > 10.4, lambda p: R_DBACK(p.x, p.z)),
                                      (lambda c, n: n.z > .7 and c.z < .5, lambda p: R_FOOT(p.x, p.y))],
    'SM_CalicheLift_SidearmTray': [],
}


def set_lab(ob):
    me = ob.data
    lab = me.uv_layers.new(name='lab')
    for poly in me.polygons:
        c, n = poly.center / CM, poly.normal
        fn = next((f for pred, f in LAB_RULES[ob.name] if pred(c, n)), None)
        for li in poly.loop_indices:
            if fn:
                a, b = fn(me.vertices[me.loops[li].vertex_index].co / CM)
                lab.data[li].uv = (a / 100, b / 100)
            else:
                lab.data[li].uv = (.985, .985)


# ----------------------------------------------------------------------------- bakematerialer
class G:
    def __init__(self, mat):
        self.t = mat.node_tree; self.l = self.t.links

    def node(self, typ, **kw):
        n = self.t.nodes.new(typ)
        for k, v in kw.items():
            setattr(n, k, v)
        return n

    def put(self, sock, v):
        if isinstance(v, bpy.types.NodeSocket):
            self.l.new(v, sock)
        elif isinstance(v, (tuple, list)):
            sock.default_value = tuple(v) + ((1,) if len(v) == 3 and len(sock.default_value) == 4 else ())
        elif sock.type == 'RGBA':
            sock.default_value = (v, v, v, 1)
        else:
            sock.default_value = v

    def math(self, op, a, b=0., clamp=False):
        n = self.node('ShaderNodeMath', operation=op, use_clamp=clamp)
        self.put(n.inputs[0], a); self.put(n.inputs[1], b)
        return n.outputs[0]

    def add(self, a, b): return self.math('ADD', a, b)
    def mul(self, a, b): return self.math('MULTIPLY', a, b)
    def sub(self, a, b): return self.math('SUBTRACT', a, b)

    def ramp(self, x, lo, hi, a=0., b=1.):
        n = self.node('ShaderNodeMapRange', clamp=True)
        for i, v in enumerate((x, lo, hi, a, b)):
            self.put(n.inputs[i], v)
        return n.outputs[0]

    def mixc(self, f, a, b, blend='MIX'):
        n = self.node('ShaderNodeMix', data_type='RGBA', blend_type=blend)
        col = [i for i in n.inputs if i.type == 'RGBA']
        self.put(n.inputs[0], f); self.put(col[0], a); self.put(col[1], b)
        return [o for o in n.outputs if o.type == 'RGBA'][0]

    def mixf(self, f, a, b):
        n = self.node('ShaderNodeMix', data_type='FLOAT')
        val = [i for i in n.inputs if i.type == 'VALUE']
        self.put(val[0], f); self.put(val[1], a); self.put(val[2], b)
        return [o for o in n.outputs if o.type == 'VALUE'][0]

    def scale(self, col, f):
        return self.mixc(1.0, col, f, 'MULTIPLY')

    def noise(self, vec, scale, detail=2., stretch=None):
        if stretch:
            m = self.node('ShaderNodeVectorMath', operation='MULTIPLY')
            self.put(m.inputs[0], vec); m.inputs[1].default_value = stretch; vec = m.outputs[0]
        n = self.node('ShaderNodeTexNoise')
        self.put(n.inputs['Vector'], vec); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = detail
        return n.outputs[0]


MATS = {}
SHEETS = []
MAT_DEFS = {
    'paint_frame': dict(kind='paint', col=(.085, .088, .082), rough=.5, chips=.9, rim=(.0040, .0050)),
    'paint_tray': dict(kind='paint', col=(.040, .042, .046), rough=.46, chips=1.0, rim=(.0268, .0296)),
    'paint_dark': dict(kind='paint', col=(.050, .050, .054), rough=.5, chips=.5),
    'rubber_mat': dict(kind='rubber_mat', col=(.027, .027, .029)),
    'rubber': dict(kind='rubber', col=(.022, .022, .024), rough=.62),
    'stainless': dict(kind='stainless', col=(.60, .60, .58)),
    'glass': dict(kind='glass', col=(.010, .010, .013)),
    'screen': dict(kind='glass', col=(.012, .020, .016)),
    'abs_dark': dict(kind='abs', col=(.034, .034, .037), rough=.52, tint=(1.0, .98, .94), grain=4e-5, seam=.0105),
    'abs_guide': dict(kind='abs', col=(.018, .018, .019), rough=.3, tint=(1.0, 1.0, 1.0), grain=1e-5, streak=1),
    'abs_putty': dict(kind='abs', col=(.47, .44, .36), rough=.56, tint=(1.05, .95, .74), grain=4e-5, vents=1),
    'felt': dict(kind='felt', col=(.015, .058, .029)),
    'zinc': dict(kind='metal', col=(.50, .49, .45), rough=.42),
}


def bake_mat(name):
    if name in MATS:
        return MATS[name]['mat']
    o = MAT_DEFS[name]
    kind, col, rough = o['kind'], o['col'], o.get('rough', .5)
    m = bpy.data.materials.new('BK_' + name); m.use_nodes = True
    m.node_tree.nodes.clear()
    g = G(m)
    P = g.node('ShaderNodeTexCoord').outputs['Object']
    sep = g.node('ShaderNodeSeparateXYZ'); g.l.new(P, sep.inputs[0]); X, Y, Z = sep.outputs
    big, mid, fine = g.noise(P, 12, 3), g.noise(P, 90, 3), g.noise(P, 480, 2)
    geo = g.node('ShaderNodeNewGeometry')
    bev = g.node('ShaderNodeBevel', samples=6); bev.inputs['Radius'].default_value = .0022
    dot = g.node('ShaderNodeVectorMath', operation='DOT_PRODUCT')
    g.l.new(bev.outputs[0], dot.inputs[0]); g.l.new(geo.outputs['Normal'], dot.inputs[1])
    edge = g.ramp(dot.outputs['Value'], .985, .80)
    ao = g.node('ShaderNodeAmbientOcclusion', samples=6); ao.inputs['Distance'].default_value = .012
    cav = g.sub(1.0, ao.outputs['AO'])
    metal, h, fade = 0.0, 0.0, 1.0
    if kind == 'paint':
        chips = g.mul(g.ramp(g.noise(P, 38, 4), .66, .70), o['chips'])
        wear = g.add(g.mul(edge, g.add(.25, g.mul(mid, 1.5))), g.mul(chips, g.ramp(big, .45, .6)))
        if o.get('rim'):        # haender og ermer sliter lakken paa overkanten
            wear = g.add(wear, g.mul(g.ramp(Z, o['rim'][0], o['rim'][1]), g.ramp(g.noise(P, 30, 4), .40, .62, 0, .75)))
        chip = g.ramp(wear, .42, .58)
        halo = g.sub(g.ramp(wear, .28, .42), chip)          # brunt rustslaar rundt avskallingen
        bc = g.scale(col, g.add(.78, g.mul(big, .44)))
        bc = g.mixc(g.mul(halo, .55), bc, (.10, .045, .02))
        bc = g.mixc(chip, bc, g.scale((.40, .385, .36), g.add(.7, g.mul(mid, .6))))
        bc = g.mixc(g.mul(cav, .7), bc, (.035, .03, .024))
        r = g.add(g.mixf(chip, g.add(rough - .1, g.mul(mid, .2)), .36), g.mul(cav, .25))
        metal = chip
        h = g.add(g.mul(chip, -7e-5), g.mul(g.sub(fine, .5), 2.5e-5))
    elif kind == 'rubber_mat':
        rib = g.math('SINE', g.mul(Y, 2 * pi / .006))
        rib01 = g.add(g.mul(rib, .5), .5)
        polish = g.ramp(g.noise(P, 5, 2), .46, .68)
        scr = g.ramp(g.noise(P, 1, 3, stretch=(260, 14, 1)), .70, .76)
        dx, dy = g.add(X, .215), g.add(Y, .075)
        dist = g.math('SQRT', g.add(g.mul(dx, dx), g.mul(dy, dy)))
        ring = g.mul(g.ramp(g.math('ABSOLUTE', g.sub(dist, .037)), .0036, .0014), g.ramp(g.noise(P, 55, 2), .3, .55))
        bc = g.scale(col, g.add(.75, g.mul(big, .5)))
        bc = g.mixc(g.mul(polish, .22), bc, (.050, .050, .049))
        bc = g.mixc(g.mul(g.mul(g.sub(1.0, rib01), mid), .32), bc, (.15, .135, .105))
        bc = g.mixc(g.mul(scr, .45), bc, (.11, .11, .11))
        bc = g.mixc(g.mul(ring, .6), bc, (.09, .05, .025))
        bc = g.mixc(g.mul(cav, .8), bc, (.13, .115, .09))
        r = g.sub(g.sub(g.add(.85, g.mul(g.sub(mid, .5), .12)), g.mul(polish, .2)), g.mul(ring, .3))
        h = g.sub(g.mul(g.mul(rib, 2.4e-4), g.sub(1.0, g.mul(polish, .55))), g.mul(scr, 1.2e-4))
        fade = g.mul(g.ramp(g.noise(P, 26, 3), .36, .60), g.sub(1.0, g.mul(polish, .65)))
    elif kind == 'rubber':
        bc = g.mixc(g.mul(cav, .5), g.scale(col, g.add(.75, g.mul(big, .5))), (.10, .09, .07))
        r = g.add(rough, g.mul(g.sub(mid, .5), .15))
    elif kind == 'stainless':
        st = g.noise(P, 1, 3, stretch=(7, 520, 7))
        bc = g.scale(col, g.add(.82, g.mul(st, .36)))
        bc = g.mixc(g.mul(cav, .8), bc, (.05, .045, .04))
        r = g.add(g.add(.26, g.mul(st, .2)), g.mul(cav, .35))
        metal = g.sub(1.0, g.mul(cav, .6))
        h = g.mul(g.sub(st, .5), 2e-5)
    elif kind == 'glass':
        sm = g.ramp(g.noise(P, 42, 3), .46, .74)
        speck = g.ramp(g.noise(P, 700, 1), .76, .82)
        bc = g.mixc(g.mul(sm, .07), col, (.07, .07, .066))
        bc = g.mixc(g.mul(speck, .35), bc, (.2, .19, .17))
        bc = g.mixc(g.mul(cav, .6), bc, (.09, .08, .065))
        r = g.add(g.add(.06, g.mul(sm, .13)), g.mul(cav, .4))
    elif kind == 'abs':
        bc = g.mixc(g.ramp(big, .35, .8), col, g.mixc(1.0, col, o['tint'], 'MULTIPLY'))
        bc = g.mixc(g.mul(edge, .22), bc, g.scale(col, 1.5))
        bc = g.mixc(g.mul(cav, g.add(.35, g.mul(mid, .6))), bc, (.045, .038, .03))
        r = g.add(g.sub(g.add(rough, g.mul(g.sub(mid, .5), .12)), g.mul(edge, .2)), g.mul(cav, .2))
        h = g.mul(g.sub(fine, .5), o['grain'])
        if o.get('seam'):                         # delelinja mellom over- og underskall
            sm = g.mul(g.ramp(g.math('ABSOLUTE', g.sub(Z, o['seam'])), .0010, .0004), g.ramp(Z, .0, .001))
            bc = g.mixc(g.mul(sm, .8), bc, (.008, .008, .008)); h = g.sub(h, g.mul(sm, 3e-4))
        if o.get('vents'):                        # luftespalter i toppen av displayhuset
            vt = g.mul(g.mul(g.ramp(g.math('SINE', g.mul(X, 2 * pi / .007)), .1, .5), g.ramp(g.math('ABSOLUTE', X), .072, .069)),
                       g.mul(g.ramp(g.math('ABSOLUTE', Y), .0085, .0075), g.ramp(Z, .1640, .1646)))
            bc = g.mixc(vt, bc, (.012, .012, .012)); h = g.sub(h, g.mul(vt, 4e-4)); r = g.mixf(vt, r, .7)
        if o.get('streak'):                       # kortet har slipt blanke striper langs sporet
            st = g.ramp(g.noise(P, 1, 2, stretch=(6, 900, 900)), .5, .7)
            bc = g.mixc(g.mul(st, .5), bc, (.09, .09, .09))
            r = g.sub(r, g.mul(st, .12))
    elif kind == 'felt':
        fib = g.noise(P, 760, 2)
        patch = g.ramp(g.noise(P, 6.5, 2), .50, .68)
        lint = g.ramp(g.noise(P, 1500, 1), .75, .80)
        bc = g.scale(col, g.add(.62, g.mul(fib, .76)))
        bc = g.mixc(g.mul(patch, .62), bc, g.scale(col, .3))
        bc = g.mixc(g.mul(lint, .5), bc, (.42, .42, .36))
        bc = g.mixc(g.mul(cav, .55), bc, (.15, .14, .10))
        r = g.sub(.96, g.mul(patch, .14))
        h = g.mul(g.sub(fib, .5), 9e-5)
    else:
        bc = g.scale(col, g.add(.8, g.mul(mid, .4)))
        bc = g.mixc(g.mul(cav, .6), bc, (.05, .045, .04))
        r = g.add(rough, g.mul(g.sub(mid, .5), .2)); metal = g.sub(1.0, g.mul(cav, .4))
    # trykkarket
    uv = g.node('ShaderNodeUVMap', uv_map='lab').outputs[0]
    sa = g.node('ShaderNodeTexImage', image=SHEETS[0], extension='CLIP'); g.l.new(uv, sa.inputs[0])
    sb = g.node('ShaderNodeTexImage', image=SHEETS[1], extension='CLIP'); g.l.new(uv, sb.inputs[0])
    sbx = g.node('ShaderNodeSeparateColor'); g.l.new(sb.outputs['Color'], sbx.inputs[0])
    a = g.mul(sa.outputs['Alpha'], fade)
    bc = g.mixc(a, bc, sa.outputs['Color'])
    r = g.mixf(a, r, sbx.outputs[2])
    metal = g.mixf(a, metal, sbx.outputs[0])
    h = g.add(h, g.mul(a, g.mul(g.sub(sbx.outputs[1], .5), 9e-4)))
    bump = g.node('ShaderNodeBump'); bump.inputs['Distance'].default_value = 1.0; bump.inputs['Strength'].default_value = 1.0
    g.put(bump.inputs['Height'], h)
    pb = g.node('ShaderNodeBsdfPrincipled')
    g.put(pb.inputs['Base Color'], bc); g.put(pb.inputs['Roughness'], r); g.put(pb.inputs['Metallic'], metal)
    g.l.new(bump.outputs[0], pb.inputs['Normal'])
    em = g.node('ShaderNodeEmission')
    out = g.node('ShaderNodeOutputMaterial')
    tgt = g.node('ShaderNodeTexImage'); tgt.name = 'BAKE'
    MATS[name] = dict(mat=m, g=g, bc=bc, r=r, metal=metal, pb=pb, em=em, out=out, tgt=tgt)
    return m


def set_pass(key, image):
    for d in MATS.values():
        g = d['g']
        for l in list(d['out'].inputs[0].links):
            g.l.remove(l)
        for l in list(d['em'].inputs[0].links):
            g.l.remove(l)
        if key in ('bc', 'r', 'metal'):
            g.put(d['em'].inputs[0], d[key] if isinstance(d[key], bpy.types.NodeSocket) else (d[key],) * 3 + (1,))
            g.l.new(d['em'].outputs[0], d['out'].inputs[0])
        else:
            g.l.new(d['pb'].outputs[0], d['out'].inputs[0])
        d['tgt'].image = image
        g.t.nodes.active = d['tgt']


# ----------------------------------------------------------------------------- UV
def unwrap(ob):
    select_only([ob])
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=radians(32), island_margin=0.0, area_weight=0.0, correct_aspect=True,
                             scale_to_bounds=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    ob.data.uv_layers[0].name = 'UVMap'


def islands_of(ob):
    me = ob.data
    bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); bm.faces.index_update()
    uv = bm.loops.layers.uv['UVMap']
    par = list(range(len(bm.faces)))

    def find(i):
        while par[i] != i:
            par[i] = par[par[i]]; i = par[i]
        return i
    for e in bm.edges:
        if len(e.link_loops) == 2:
            l1, l2 = e.link_loops
            u1 = {l1.vert.index: l1[uv].uv, l1.link_loop_next.vert.index: l1.link_loop_next[uv].uv}
            u2 = {l2.vert.index: l2[uv].uv, l2.link_loop_next.vert.index: l2.link_loop_next[uv].uv}
            if all((u1[k] - u2[k]).length < 1e-5 for k in u1):
                par[find(l1.face.index)] = find(l2.face.index)
    groups = {}
    for f in bm.faces:
        groups.setdefault(find(f.index), []).append(f)
    out = []
    for faces in groups.values():
        a3 = sum(f.calc_area() for f in faces)
        auv, pts = 0., {}
        for f in faces:
            p = [l[uv].uv.copy() for l in f.loops]
            auv += .5 * abs(sum(p[i].x * p[(i + 1) % len(p)].y - p[(i + 1) % len(p)].x * p[i].y for i in range(len(p))))
            for l, li in zip(f.loops, me.polygons[f.index].loop_indices):
                pts[li] = l[uv].uv.copy()
        s = sqrt(a3 / auv) * TD if auv > 1e-12 and a3 > 1e-12 else 0.
        xs = [p.x * s for p in pts.values()]; ys = [p.y * s for p in pts.values()]
        x0, y0, w, hh = min(xs), min(ys), max(xs) - min(xs), max(ys) - min(ys)
        rot = hh > w
        px = {k: ((p.y * s - y0, (x0 + w) - p.x * s) if rot else (p.x * s - x0, p.y * s - y0)) for k, p in pts.items()}
        out.append(dict(ob=ob, px=px, w=hh if rot else w, h=w if rot else hh, area=a3))
    bm.free()
    return out


def pack(objs):
    isl = [i for ob in objs for i in islands_of(ob)]
    isl.sort(key=lambda i: -i['h'])
    x = y = PAD_PX; row = 0
    for i in isl:
        w, h = math.ceil(i['w']) + PAD_PX, math.ceil(i['h']) + PAD_PX
        if x + w > ATLAS:
            x = PAD_PX; y += row; row = 0
        assert y + h <= ATLAS, 'atlas full'
        i['x'], i['y'] = x, y
        x += w; row = max(row, h)
        uv = i['ob'].data.uv_layers['UVMap'].data
        for li, (u, v) in i['px'].items():
            uv[li].uv = ((i['x'] + u) / ATLAS, (i['y'] + v) / ATLAS)
    used = (y + row) / ATLAS
    log('packed %d islands, atlas height used %.0f%%' % (len(isl), used * 100))
    return isl, used


def uv_stats(ob):
    me = ob.data; uv = me.uv_layers['UVMap'].data
    a3 = auv = 0.
    for p in me.polygons:
        a3 += p.area
        q = [uv[i].uv for i in p.loop_indices]
        auv += .5 * abs(sum(q[i].x * q[(i + 1) % len(q)].y - q[(i + 1) % len(q)].x * q[i].y for i in range(len(q))))
    return a3, auv * ATLAS * ATLAS


def overlap_fraction(objs, n=1024):
    """Andel teksler dekket av mer enn en trekant (punktproeve i tekselmidten)."""
    cnt = np.zeros((n, n), np.uint8)
    for ob in objs:
        uv = ob.data.uv_layers['UVMap'].data
        for p in ob.data.polygons:
            t = np.array([uv[i].uv[:] for i in p.loop_indices]) * n
            x0, y0 = np.floor(t.min(0)).astype(int); x1, y1 = np.ceil(t.max(0)).astype(int)
            x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, n - 1), min(y1, n - 1)
            if x1 < x0 or y1 < y0:
                continue
            xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5)
            d = (t[1, 1] - t[2, 1]) * (t[0, 0] - t[2, 0]) + (t[2, 0] - t[1, 0]) * (t[0, 1] - t[2, 1])
            if abs(d) < 1e-9:
                continue
            a = ((t[1, 1] - t[2, 1]) * (xs - t[2, 0]) + (t[2, 0] - t[1, 0]) * (ys - t[2, 1])) / d
            b = ((t[2, 1] - t[0, 1]) * (xs - t[2, 0]) + (t[0, 0] - t[2, 0]) * (ys - t[2, 1])) / d
            inside = (a > 1e-4) & (b > 1e-4) & (1 - a - b > 1e-4)
            cnt[y0:y1 + 1, x0:x1 + 1] += inside.astype(np.uint8)
    return float((cnt > 1).sum()) / max(1, int((cnt > 0).sum())), float((cnt > 0).sum()) / (n * n)


# ----------------------------------------------------------------------------- baking
def new_img(name, data):
    img = bpy.data.images.new(name, ATLAS, ATLAS, alpha=False, is_data=data)
    if data:
        img.colorspace_settings.name = 'Non-Color'
    return img


def get_px(img):
    a = np.empty(ATLAS * ATLAS * 4, np.float32); img.pixels.foreach_get(a)
    return a.reshape(ATLAS, ATLAS, 4)


def save_px(img, a, name):
    img.pixels.foreach_set(np.clip(a, 0, 1).astype(np.float32).ravel()); img.update()
    img.filepath_raw = os.path.join(OUT, name + '.png'); img.file_format = 'PNG'; img.save()


def bake_all(objs):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.use_denoising = False
    sc.render.bake.margin = 4; sc.render.bake.margin_type = 'EXTEND'
    sc.render.bake.use_selected_to_active = False
    if sc.world is None:
        sc.world = bpy.data.worlds.new('World')
    sc.world.light_settings.distance = .03
    imgs = {}
    for key, typ, data, spp in (('bc', 'EMIT', False, 12), ('r', 'EMIT', True, 12), ('metal', 'EMIT', True, 12),
                                ('n', 'NORMAL', True, 6), ('ao', 'AO', True, 48)):
        img = imgs[key] = new_img('bake_' + key, data)
        img.generated_color = {'n': (.5, .5, 1, 1), 'ao': (1, 1, 1, 1), 'r': (.6, .6, .6, 1), 'bc': (.1, .1, .1, 1),
                               'metal': (0, 0, 0, 1)}[key]
        set_pass(key, img)
        sc.cycles.samples = spp
        t = time.time()
        for ob in objs:
            ob.data.uv_layers.active = ob.data.uv_layers['UVMap']
            ob.data.uv_layers['UVMap'].active_render = True
            select_only([ob])
            if typ == 'NORMAL':
                bpy.ops.object.bake(type='NORMAL', normal_space='TANGENT', use_clear=False, margin=4, margin_type='EXTEND')
            else:
                bpy.ops.object.bake(type=typ, use_clear=False, margin=4, margin_type='EXTEND')
        log('baked', key, '%.1fs' % (time.time() - t))
    bc, r, me, n, ao = (get_px(imgs[k]) for k in ('bc', 'r', 'metal', 'n', 'ao'))
    occ = 1 - ao[..., :1]
    bc[..., :3] *= (1 - .55 * occ)
    r[..., :3] = np.clip(r[..., :3] + .10 * occ, 0, 1)
    save_px(imgs['bc'], bc, TEX + '_BC')
    save_px(imgs['r'], r, TEX + '_R')
    save_px(imgs['metal'], me, TEX + '_M')
    save_px(imgs['n'], n, TEX + '_N')                       # OpenGL (+Y), som planen sier
    dx = n.copy(); dx[..., 1] = 1 - dx[..., 1]
    save_px(new_img('bake_ndx', True), dx, TEX + '_N_DX')   # DirectX (-Y), det import_recipe.material() venter
    return imgs


def final_material(imgs):
    m = bpy.data.materials.new(MAT_FINAL); m.use_nodes = True
    nt = m.node_tree; pb = nt.nodes['Principled BSDF']
    def tex(img):
        n = nt.nodes.new('ShaderNodeTexImage'); n.image = img
        return n
    nt.links.new(tex(imgs['bc']).outputs[0], pb.inputs['Base Color'])
    nt.links.new(tex(imgs['r']).outputs[0], pb.inputs['Roughness'])
    nt.links.new(tex(imgs['metal']).outputs[0], pb.inputs['Metallic'])
    nm = nt.nodes.new('ShaderNodeNormalMap')
    nt.links.new(tex(imgs['n']).outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], pb.inputs['Normal'])
    return m


# ----------------------------------------------------------------------------- eksport og kontroll
EXPECT = {  # ytre maal i cm (Blender x, y, z)
    'SM_CalicheLift_CheckoutPad': (93, 47, .5),
    'SM_CalicheLift_ScannerBeam': (10.8, .8, .25),
    'SM_CalicheLift_CardReader': (23, 16, 4),
    'SM_CalicheLift_CashierDisplay': (23, 8, 16.5),
    'SM_CalicheLift_SidearmTray': (36, 24, 3),
}


def measure(ob):
    co = np.array([v.co[:] for v in ob.data.vertices]) / CM
    return co.min(0), co.max(0)


def export(ob):
    keep = ob.location.copy(); ob.location = (0, 0, 0)
    select_only([ob])
    path = os.path.join(OUT, ob.name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                             mesh_smooth_type='FACE', use_tspace=True)
    ob.location = keep
    return path


def readback(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    assert len(new) == 1, new
    ob = new[0]; bpy.context.view_layer.update()
    pts = np.array([(ob.matrix_world @ v.co)[:] for v in ob.data.vertices]) / CM
    res = dict(name=ob.name, size_cm=[round(float(x), 3) for x in (pts.max(0) - pts.min(0))],
               min_cm=[round(float(x), 3) for x in pts.min(0)], max_cm=[round(float(x), 3) for x in pts.max(0)],
               tris=sum(len(p.vertices) - 2 for p in ob.data.polygons), slots=[s.name for s in ob.material_slots],
               uv_layers=[u.name for u in ob.data.uv_layers])
    bpy.data.objects.remove(ob)
    return res


def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    make_decals()
    SHEETS.extend(render_sheets())
    builders = (build_pad, build_reader, build_display, build_tray)
    objs = [f() for f in builders]
    beam = build_beam()
    report = dict(texel_density_px_per_m=TD, atlas=ATLAS, seed=SEED, meshes={})
    for ob in objs + [beam]:
        lo, hi = measure(ob)
        size = hi - lo
        tris = len(ob.data.polygons)
        exp = EXPECT[ob.name]
        ok = all(abs(size[i] - exp[i]) < .002 for i in range(3)) and abs(lo[2]) < 1e-4 and \
            abs(lo[0] + hi[0]) < .002 and abs(lo[1] + hi[1]) < .002
        log(ob.name, 'size cm', np.round(size, 3), 'min', np.round(lo, 3), 'tris', tris, 'OK' if ok else 'MISMATCH')
        report['meshes'][ob.name] = dict(size_cm=[round(float(x), 3) for x in size], expected_cm=list(exp), tris=tris,
                                         pivot_bottom_centre=bool(ok))
        if not ok:
            PROBLEMS.append('%s maal/pivot: %s min %s max %s' % (ob.name, size, lo, hi))
        if not BUDGET[0] <= tris <= BUDGET[1]:
            PROBLEMS.append('%s trekanter %d utenfor %s' % (ob.name, tris, BUDGET))
    total = sum(m['tris'] for m in report['meshes'].values())
    report['tris_total'] = total
    if total >= 8000:
        PROBLEMS.append('sum trekanter %d' % total)
    for ob in objs:
        unwrap(ob)
    isl, used = pack(objs)
    for ob in objs:
        set_lab(ob)
        a3, apx = uv_stats(ob)
        report['meshes'][ob.name].update(surface_m2=round(a3, 4), px_per_m=round(sqrt(apx / a3), 1))
    ov, cover = overlap_fraction(objs)
    report.update(uv_islands=len(isl), uv_overlap_fraction=round(ov, 5), atlas_coverage=round(cover, 3),
                  atlas_rows_used=round(used, 3))
    log('uv overlap fraction', ov, 'coverage', cover)
    if ov >= .002:
        PROBLEMS.append('UV-overlapp %.4f' % ov)
    for i, ob in enumerate(objs + [beam]):      # fra hverandre under baking (AO og kantmaske)
        ob.location = (i * 1.3, 0, 0)
    bpy.context.view_layer.update()
    if not GEO_ONLY:
        imgs = bake_all(objs)
        fm = final_material(imgs)
        report['textures'] = {k: TEX + '_' + k + '.png' for k in ('BC', 'N', 'N_DX', 'R', 'M')}
    else:
        fm = bpy.data.materials.new(MAT_FINAL)
    for ob in objs:
        ob.data.materials.clear(); ob.data.materials.append(fm)
        ob.data.uv_layers.remove(ob.data.uv_layers['lab'])
        for p in ob.data.polygons:
            p.material_index = 0
    red = beam.data.materials[0]; red.use_nodes = True
    pb = red.node_tree.nodes['Principled BSDF']
    pb.inputs['Base Color'].default_value = (.6, .02, .01, 1)
    pb.inputs['Emission Color'].default_value = (1, .05, .02, 1); pb.inputs['Emission Strength'].default_value = 6
    for o in list(bpy.data.objects):
        if o not in objs and o != beam:
            bpy.data.objects.remove(o)
    report['fbx'] = {}
    paths = [export(ob) for ob in objs + [beam]]
    for ob, path in zip(objs + [beam], paths):
        rb = readback(path)
        exp = EXPECT[ob.name]
        raw = open(path, 'rb').read()
        rb['fbx_has_suffix_names'] = b'.001' in raw
        if not all(abs(rb['size_cm'][i] - exp[i]) < .01 for i in range(3)) or rb['tris'] != report['meshes'][ob.name]['tris'] \
                or rb['fbx_has_suffix_names']:
            PROBLEMS.append('readback %s' % rb)
        report['fbx'][os.path.basename(path)] = rb
        log('readback', rb)
    report['reader_slope_deg'] = round(READER_SLOPE, 2)
    report['tray_felt_top_cm'] = TRAY_FELT_Z
    report['problems'] = PROBLEMS
    json.dump(report, open(os.path.join(OUT, 'checkout_kit_report.json'), 'w'), indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'checkout_kit.blend'))
    log('DONE tris total', total, 'PROBLEMS', PROBLEMS)


main()
