"""Geometri for bay_kit: verkstedets loese utstyr i Caliche Night Shift (boelge 5).

Alt bygges fra tall med bmesh. Meter, Blender z opp, front = -y. Importeres som (x, -y, z) i Unreal.
Hver bygger returnerer en B (bmesh + materialnavn + trykk-UV 'lab'). build_bay_kit.py lager objekter, UV og kart.
"""
import contextlib
import math
import random
from math import pi, sin, cos, sqrt, atan2, radians

import bmesh
from mathutils import Matrix, Vector

NOLAB = (0.995, 0.005)
REG = {}          # fylles av build_bay_kit.py fra label_regions.json


class B:
    def __init__(self, name, mset, td=1.0):
        self.name, self.mset, self.td = name, mset, td
        self.bm = bmesh.new()
        self.lab = self.bm.loops.layers.uv.new('lab')
        self.mats = []
        self.M = Matrix.Identity(4)

    # ------------------------------------------------------------ grunnleggende
    @contextlib.contextmanager
    def at(self, M):
        old = self.M
        self.M = old @ M
        try:
            yield
        finally:
            self.M = old

    def mi(self, m):
        if m not in self.mats:
            self.mats.append(m)
        return self.mats.index(m)

    def V(self, co):
        return self.bm.verts.new(self.M @ Vector(co))

    def F(self, vs):
        out = []
        for v in vs:
            if not out or v is not out[-1]:
                out.append(v)
        if len(out) > 1 and out[0] is out[-1]:
            out.pop()
        if len(set(out)) < 3 or len(set(out)) != len(out):
            return None
        if self.M.determinant() < 0:
            out.reverse()
        try:
            return self.bm.faces.new(out)
        except ValueError:
            return None

    def fin(self, faces, mat, lab=None, smooth=True):
        i = self.mi(mat)
        faces = [f for f in faces if f is not None and f.is_valid]
        for f in faces:
            f.material_index = i
            f.smooth = smooth
            for l in f.loops:
                l[self.lab].uv = NOLAB
        if lab:
            reg, fn = lab
            u0, v0, u1, v1 = REG[reg]['uv']
            for f in faces:
                f.normal_update()
                c = f.calc_center_median()
                uv = [fn(l.vert.co, c, f.normal) for l in f.loops]
                if any(q is None for q in uv):
                    continue
                for l, (a, b) in zip(f.loops, uv):
                    l[self.lab].uv = (u0 + (u1 - u0) * a, v0 + (v1 - v0) * b)
        return faces

    # ------------------------------------------------------------ former
    def box(self, lo, hi, mat, bev=0.0, lab=None, smooth=False):
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        tmp = bmesh.new()
        v = [tmp.verts.new(p) for p in ((x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
                                        (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))]
        for q in ((0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
            tmp.faces.new([v[i] for i in q])
        if bev > 0:
            bmesh.ops.bevel(tmp, geom=list(tmp.edges), offset=bev, segments=1, affect='EDGES', profile=0.5)
        cache, fs = {}, []
        for f in tmp.faces:
            vs = []
            for tv in f.verts:
                if tv not in cache:
                    cache[tv] = self.V(tv.co)
                vs.append(cache[tv])
            fs.append(self.F(vs))
        tmp.free()
        return self.fin(fs, mat, lab, smooth)

    def ring(self, r, h, n, a0=0.0):
        if r < 1e-7:
            v = self.V((0, 0, h))
            return [v] * n
        return [self.V((r * cos(a0 + 2 * pi * j / n), r * sin(a0 + 2 * pi * j / n), h)) for j in range(n)]

    def lathe(self, prof, n, mat, lab=None, smooth=True, a0=0.0):
        """Profil (r, h) rundt z. Utsiden er til hoeyre for kjoereretningen (r mot hoeyre, h opp)."""
        rings = [self.ring(r, h, n, a0) for r, h in prof]
        fs = []
        for i in range(len(rings) - 1):
            A, Bn = rings[i], rings[i + 1]
            for j in range(n):
                k = (j + 1) % n
                fs.append(self.F([A[j], A[k], Bn[k], Bn[j]]))
        return self.fin(fs, mat, lab, smooth)

    def cyl(self, p0, p1, r, n, mat, r1=None, caps=True, lab=None, smooth=True):
        p0, p1 = Vector(p0), Vector(p1)
        d = p1 - p0
        L = d.length
        M = Matrix.Translation(p0) @ Vector((0, 0, 1)).rotation_difference(d.normalized()).to_matrix().to_4x4()
        r1 = r if r1 is None else r1
        prof = ([(0, 0)] if caps else []) + [(r, 0), (r1, L)] + ([(0, L)] if caps else [])
        with self.at(M):
            return self.lathe(prof, n, mat, lab, smooth)

    def ball(self, c, r, mat, n=10, m=6, squash=1.0):
        prof = [(r * sin(pi * i / m), -r * cos(pi * i / m) * squash) for i in range(m + 1)]
        prof[0] = (0, prof[0][1])
        prof[-1] = (0, prof[-1][1])
        with self.at(Matrix.Translation(Vector(c))):
            return self.lathe(prof, n, mat)

    def sweep(self, path, sec, mat, closed=False, caps=True, binormal=None, lab=None, smooth=True):
        """Snitt (a, b) mot klokka i (N, B)-planet langs en bane. Med fast binormal er N = B x T (utover i en sloeyfe mot klokka sett fra -B)."""
        P = [Vector(p) for p in path]
        n = len(P)
        T = []
        for i in range(n):
            a = P[i - 1] if (i > 0 or closed) else P[i]
            b = P[(i + 1) % n] if (i < n - 1 or closed) else P[i]
            T.append((b - a).normalized())
        frames = []
        if binormal is not None:
            Bv = Vector(binormal).normalized()
            for t in T:
                frames.append((Bv.cross(t).normalized(), Bv))
        else:
            t = T[0]
            ref = Vector((0, 0, 1)) if abs(t.z) < .9 else Vector((1, 0, 0))
            N = (ref - t * ref.dot(t)).normalized()
            for t in T:
                N = (N - t * N.dot(t)).normalized()
                frames.append((N, t.cross(N)))
        R = [[self.V(P[i] + frames[i][0] * a + frames[i][1] * b) for a, b in sec] for i in range(n)]
        m = len(sec)
        fs = []
        for i in range(n if closed else n - 1):
            A, Bn = R[i], R[(i + 1) % n]
            for k in range(m):
                k1 = (k + 1) % m
                fs.append(self.F([A[k], A[k1], Bn[k1], Bn[k]]))
        if caps and not closed:
            fs.append(self.F(list(reversed(R[0]))))
            fs.append(self.F(R[-1]))
        return self.fin(fs, mat, lab, smooth)

    def tube(self, path, r, n, mat, closed=False, caps=True, binormal=None, smooth=True):
        sec = [(r * cos(2 * pi * k / n), r * sin(2 * pi * k / n)) for k in range(n)]
        return self.sweep(path, sec, mat, closed, caps, binormal, None, smooth)

    def bar(self, p0, p1, w, t, mat, binormal=(0, 1, 0)):
        """Flattstaal mellom to punkter: w i planet, t langs binormalen."""
        sec = [(-w / 2, -t / 2), (w / 2, -t / 2), (w / 2, t / 2), (-w / 2, t / 2)]
        return self.sweep([p0, p1], sec, mat, binormal=binormal, smooth=False)

    def prism(self, loops, y0, y1, mat, lab=None, smooth=False):
        """Omriss i xz-planet (foerste sloeyfe er ytterkanten, resten er hull), trukket fra y0 til y1."""
        fs, rings = [], []
        for y in (y0, y1):
            edges, rr = [], []
            for lp in loops:
                vs = [self.V((x, y, z)) for x, z in lp]
                rr.append(vs)
                for i in range(len(vs)):
                    edges.append(self.bm.edges.new((vs[i], vs[(i + 1) % len(vs)])))
            r = bmesh.ops.triangle_fill(self.bm, use_beauty=True, use_dissolve=False, edges=edges)
            fs += [g for g in r['geom'] if isinstance(g, bmesh.types.BMFace)]
            rings.append(rr)
        for la, lb in zip(*rings):
            m = len(la)
            for i in range(m):
                k = (i + 1) % m
                f = self.F([la[i], la[k], lb[k], lb[i]])
                if f:
                    fs.append(f)
        fs = [f for f in fs if f.is_valid]
        bmesh.ops.recalc_face_normals(self.bm, faces=fs)
        return self.fin(fs, mat, lab, smooth)

    def tris(self):
        return sum(len(f.verts) - 2 for f in self.bm.faces)


# ---------------------------------------------------------------------------- hjelpere
def T(x=0, y=0, z=0):
    return Matrix.Translation((x, y, z))


def RZ(deg):
    return Matrix.Rotation(radians(deg), 4, 'Z')


def RX(deg):
    return Matrix.Rotation(radians(deg), 4, 'X')


def RY(deg):
    return Matrix.Rotation(radians(deg), 4, 'Y')


def circle(cx, cz, r, n, a0=0.0):
    return [(cx + r * cos(a0 + 2 * pi * i / n), cz + r * sin(a0 + 2 * pi * i / n)) for i in range(n)]


def arc(cx, cz, r, a0, a1, n):
    return [(cx + r * cos(a0 + (a1 - a0) * i / n), cz + r * sin(a0 + (a1 - a0) * i / n)) for i in range(n + 1)]


def rrect(cx, cz, w, h, r, n=3):
    pts = []
    for (sx, sz, a) in ((1, 1, 0), (-1, 1, pi / 2), (-1, -1, pi), (1, -1, 3 * pi / 2)):
        pts += arc(cx + sx * (w / 2 - r), cz + sz * (h / 2 - r), r, a, a + pi / 2, n)
    return pts


def cyl_lab(z0, z1, shift=0.0):
    """Trykk rundt en sylinder om z: a = vinkel / 2 pi (+ shift), b = hoeyde."""
    def fn(co, c, nrm):
        if abs(nrm.z) > .5:
            return None
        ac = atan2(c.y, c.x)
        a = atan2(co.y, co.x)
        while a - ac > pi:
            a -= 2 * pi
        while a - ac < -pi:
            a += 2 * pi
        ac0 = (ac / (2 * pi) + shift) % 1.0
        return (ac0 + (a - ac) / (2 * pi), (co.z - z0) / (z1 - z0))
    return fn


def front_lab(x0, x1, z0, z1):
    """Plant trykk paa flater som vender mot -y."""
    def fn(co, c, nrm):
        if nrm.y > -.5 or not (x0 - 1e-4 <= c.x <= x1 + 1e-4 and z0 - 1e-4 <= c.z <= z1 + 1e-4):
            return None
        return ((co.x - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
    return fn


def hook(b, x, z, length=.04, r=.0025):
    b.tube([(x, 0, z), (x, -length, z), (x, -length - .006, z + .012)], r, 6, 'zinc')
    b.cyl((x, 0, z + .025), (x, -.004, z + .025), r, 6, 'zinc')      # oevre feste i hullet over
    b.tube([(x, -.001, z), (x, -.001, z + .025)], r * .9, 5, 'zinc')


def screw(b, p, r=.006, axis=(0, -1, 0), mat='zinc'):
    p = Vector(p)
    a = Vector(axis)
    b.cyl(p, p + a * r * .45, r, 8, mat)


def caster(b, x, y, wheel_r=.035, width=.022, yaw=0.0, top=None, mat='steel'):
    """Svinghjul med gaffel. Hjulet staar paa z = 0; top er undersiden av det hjulet baerer."""
    top = wheel_r * 2 + .02 if top is None else top
    with b.at(T(x, y, 0) @ RZ(yaw)):
        b.cyl((-width / 2, 0, wheel_r), (width / 2, 0, wheel_r), wheel_r, 12, 'rubber')
        b.cyl((-width / 2 - .004, 0, wheel_r), (width / 2 + .004, 0, wheel_r), wheel_r * .35, 8, mat)
        for sx in (-1, 1):
            b.box((sx * (width / 2 + .002) - .0015, -.012, wheel_r - .006), (sx * (width / 2 + .002) + .0015, .012, top - .006), mat)
        b.box((-width / 2 - .005, -.02, top - .008), (width / 2 + .005, .02, top - .003), mat)
        b.cyl((0, 0, top - .003), (0, 0, top), .02, 10, mat)


# ============================================================================ OLJE
DRUM_R, DRUM_H = 0.286, 0.88
BUNG = (0.0, -0.19)        # stort spuns foran (mot -y), lufting bak


def build_drum(name, body):
    b = B(name, 'oil')
    n = 40
    plain = body + '_plain'
    b.lathe([(.270, .014), (.276, 0), (.290, 0), (.290, .016), (.286, .022)], n, plain)
    b.lathe([(.286, .022), (.286, .268), (.294, .283), (.294, .303), (.286, .318), (.286, .562), (.294, .577),
             (.294, .597), (.286, .612), (.286, .858)], n, body, lab=('drum' + name[-1], cyl_lab(0, DRUM_H)))
    b.lathe([(.286, .858), (.290, .864), (.290, .880), (.278, .880), (.274, .866), (.272, .860), (.14, .860), (0, .860)], n, plain)
    bx, by = BUNG
    b.cyl((bx, by, .860), (bx, by, .870), .036, 14, 'zinc')
    b.cyl((bx, by, .870), (bx, by, .880), .022, 6, 'zinc')
    b.cyl((-bx, -by, .860), (-bx, -by, .868), .021, 10, 'zinc')
    b.cyl((-bx, -by, .868), (-bx, -by, .876), .012, 6, 'zinc')
    return b


def build_pump():
    """Roterende fatpumpe. Origo = midt i spunset paa lokket. Tut mot -y, sveiv paa +x."""
    b = B('DrumPump', 'oil')
    b.cyl((0, 0, 0), (0, 0, .03), .033, 12, 'zinc')
    b.cyl((0, 0, .03), (0, 0, .045), .026, 8, 'zinc')
    b.cyl((0, 0, .045), (0, 0, .20), .017, 10, 'steel')
    # pumpehuset: en tykk skive med aksen langs x
    with b.at(T(-.032, 0, .262) @ RY(90)):
        b.lathe([(0, 0), (.068, 0), (.076, .006), (.076, .058), (.068, .064), (.03, .064), (.026, .072), (0, .072)], 20, 'paint_red',
                lab=None)
    for k in range(6):
        a = pi / 6 + k * pi / 3
        b.cyl((.032, .058 * cos(a), .262 + .058 * sin(a)), (.037, .058 * cos(a), .262 + .058 * sin(a)), .006, 6, 'zinc')
    b.box((-.022, -.04, .185), (.022, .04, .21), 'paint_red', bev=.003)
    # merkeplata paa baksiden av huset mot betjenten (-x er skjult mot fatet, saa den sitter paa +x under navet)
    b.box((.032, -.026, .195), (.034, .026, .225), 'zinc',
          lab=('pumpplate', lambda co, c, nrm: None if nrm.x < .5 else ((co.y + .026) / .052, (co.z - .195) / .03)))
    # tuten
    b.tube([(0, -.045, .305), (0, -.09, .345), (0, -.16, .362), (0, -.225, .345), (0, -.258, .30), (0, -.265, .215)], .0145, 10,
           'steel')
    b.cyl((0, -.265, .215), (0, -.265, .195), .018, 10, 'zinc')
    b.cyl((0, -.03, .30), (0, -.05, .312), .022, 10, 'paint_red')
    return b


def build_crank():
    """Sveiva. Origo = navet paa pumpehuset (aksen langs x)."""
    b = B('DrumPumpCrank', 'oil')
    b.cyl((0, 0, 0), (.022, 0, 0), .017, 10, 'steel')
    b.box((.022, -.011, -.016), (.029, .011, .165), 'steel', bev=.002)
    b.cyl((.029, 0, .15), (.036, 0, .15), .009, 8, 'steel')
    with b.at(T(.036, 0, .15) @ RY(90)):
        b.lathe([(0, 0), (.011, 0), (.014, .012), (.0155, .045), (.013, .08), (.009, .09), (0, .09)], 10, 'wood_x')
    return b


def build_pan():
    b = B('DrainPan', 'oil')
    n = 32
    b.lathe([(0, 0), (.195, 0), (.24, .105), (.247, .112), (.245, .118), (.238, .115), (.233, .105), (.192, .012), (0, .012)], n, 'galv')
    b.lathe([(.2065, .045), (.10, .045), (0, .045)], n, 'oil')
    for sx in (-1, 1):
        b.tube([(sx * .244, -.05, .10), (sx * .272, -.05, .082), (sx * .272, .05, .082), (sx * .244, .05, .10)], .004, 6, 'steel')
    # pouring lip
    b.box((-.03, -.262, .098), (.03, -.236, .112), 'galv', bev=.003)
    return b


CADDY_TOP = 0.695


def build_caddy():
    b = B('OilCaddy', 'oil')
    n = 28
    b.lathe([(0, .13), (.19, .13), (.19, .36), (.19, .49), (.19, .64), (.172, .67), (.10, .69), (.03, CADDY_TOP), (0, CADDY_TOP)], n, 'paint_green',
            lab=('caddyplate', _caddy_lab))
    for k in range(3):
        a = radians(90 + 120 * k)
        x, y = .185 * cos(a), .185 * sin(a)
        with b.at(T(x, y, 0) @ RZ(90 + 120 * k - 90)):
            b.box((-.025, -.03, .095), (.025, .03, .135), 'paint_green')
        caster(b, x, y, wheel_r=.0375, width=.024, yaw=(25, -40, 70)[k], top=.097)
    # loeftehylsa med klemskrue
    b.cyl((0, 0, CADDY_TOP - .005), (0, 0, .80), .024, 12, 'steel')
    b.cyl((.024, 0, .775), (.055, 0, .775), .005, 6, 'zinc')
    b.cyl((.055, -.022, .775), (.055, .022, .775), .005, 6, 'zinc')
    # haandtak bak
    b.tube([(-.10, .16, .52), (-.10, .255, .56), (.10, .255, .56), (.10, .16, .52)], .011, 8, 'steel')
    # nivaaglass og tappekran
    b.cyl((.196, 0, .22), (.196, 0, .58), .006, 6, 'brass')
    for z in (.22, .58):
        b.cyl((.185, 0, z), (.205, 0, z), .009, 6, 'brass')
    b.cyl((-.06, -.18, .16), (-.06, -.235, .16), .014, 8, 'brass')
    b.box((-.066, -.225, .16), (-.054, -.213, .205), 'paint_red')
    return b


def _caddy_lab(co, c, nrm):
    if not (.36 <= c.z <= .49) or abs(nrm.z) > .3:
        return None
    da = atan2(c.y, c.x) + pi / 2
    if da > pi:
        da -= 2 * pi
    half = 3 * 2 * pi / 28          # tre flater til hver side av -y
    if abs(da) > half:
        return None
    a = atan2(co.y, co.x) + pi / 2
    if a > pi:
        a -= 2 * pi
    return ((a + half) / (2 * half), (co.z - .36) / .13)


def build_caddy_funnel():
    """Roer og trakt som loeftes. Origo = toppen av tanken (0, 0, CADDY_TOP); loeft langs z."""
    b = B('OilCaddyFunnel', 'oil')
    n = 24
    b.cyl((0, 0, .005), (0, 0, .527), .017, 10, 'steel', caps=False)
    b.lathe([(.017, .525), (.03, .535), (.20, .62), (.21, .635), (.205, .638), (.195, .625), (.03, .545), (.012, .545)], n, 'paint_green')
    b.lathe([(.19, .622), (.10, .578), (.012, .546)], n, 'oil')       # oljefilm i trakta
    return b


BIN_HINGE = (0.0, 0.186, 0.452)


def build_bin():
    b = B('RagsBin', 'oil')
    n = 28
    b.lathe([(.150, 0), (.186, 0), (.186, .010), (.178, .07)], n, 'paint_black')
    b.lathe([(0, .07), (.175, .07), (.18, .075)], n, 'paint_red')
    b.lathe([(.18, .075), (.18, .17), (.18, .43), (.18, .44), (.184, .447), (.180, .452), (.172, .446), (.172, .09), (0, .09)], n, 'paint_red',
            lab=('binband', lambda co, c, nrm: None if ((nrm.x * c.x + nrm.y * c.y) < 0 or not .17 < c.z < .43) else cyl_lab(.17, .43, .75)(co, c, nrm)))
    fs = b.lathe([(.171, .22), (.14, .27), (.10, .30), (.05, .32), (0, .325)], 14, 'rag_dirty')
    rng = random.Random(5)
    for v in {v for f in fs for v in f.verts}:
        if sqrt(v.co.x ** 2 + v.co.y ** 2) < .165:
            v.co.z += rng.uniform(-.03, .028)
            v.co.x += rng.uniform(-.008, .008)
            v.co.y += rng.uniform(-.008, .008)
    # pedal og loeftestang
    b.box((-.045, -.275, .022), (.045, -.195, .030), 'steel', bev=.002)
    b.tube([(0, -.20, .026), (0, -.10, .03), (0, .17, .03), (0, .196, .05), (0, .196, .43)], .005, 6, 'steel')
    b.cyl((-.045, .186, .452), (.045, .186, .452), .008, 8, 'steel')
    for sx in (-1, 1):
        b.tube([(sx * .178, -.03, .34), (sx * .205, -.03, .33), (sx * .205, .03, .33), (sx * .178, .03, .34)], .005, 6, 'steel')
    return b


def build_bin_lid():
    """Lokket. Origo = hengselaksen (langs x) bak paa boksen."""
    b = B('RagsBinLid', 'oil')
    n = 28
    with b.at(T(0, -BIN_HINGE[1], 0)):
        b.lathe([(.188, -.012), (.191, 0), (.185, .008), (.10, .04), (.03, .048), (0, .048)], n, 'paint_red')
        b.lathe([(0, .044), (.10, .036), (.183, .004), (.188, -.012)], n, 'paint_red')
        b.cyl((0, 0, .047), (0, 0, .062), .012, 8, 'steel')
        b.ball((0, 0, .07), .018, 'paint_black', 10, 6, squash=.6)
    b.box((-.03, -.012, -.004), (.03, .01, .006), 'steel')
    return b


def build_rag():
    b = B('ShopRag', 'oil')
    rng = random.Random(7)
    nx, ny = 12, 11
    W, D = .36, .30
    ph = [rng.uniform(0, 6.28) for _ in range(6)]
    vs = []
    for j in range(ny + 1):
        row = []
        for i in range(nx + 1):
            u, v = i / nx, j / ny
            x, y = (u - .5) * W, (v - .5) * D
            z = .012 + .013 * sin(u * 11 + ph[0]) * sin(v * 7 + ph[1]) + .010 * sin(u * 5 + v * 9 + ph[2]) + .006 * sin(v * 17 + ph[3])
            edge = min(u, 1 - u, v, 1 - v)
            z = max(.0015, z * min(1.0, edge * 6))
            x += .012 * sin(v * 6 + ph[4]) * (1 - edge)
            y += .010 * sin(u * 7 + ph[5]) * (1 - edge)
            row.append(b.V((x, y, z)))
        vs.append(row)
    fs = []
    for j in range(ny):
        for i in range(nx):
            fs.append(b.F([vs[j][i], vs[j][i + 1], vs[j + 1][i + 1], vs[j + 1][i]]))
    b.fin(fs, 'rag')
    return b


# ============================================================================ DEKK
TYRE_R, TYRE_W = 0.33, 0.208


def _tyre_lab(co, c, nrm):
    if abs(nrm.x) < .5 or nrm.x * c.x < 0 or not (.2 < sqrt(c.y * c.y + c.z * c.z) < .325):
        return None
    s = 1 if nrm.x > 0 else -1
    return ((s * co.y + .35) / .70, (co.z + .35) / .70)


def tyre_into(b, n=32):
    prof = [(.190, -.088), (.207, -.099), (.25, -.104), (.292, -.100), (.316, -.088), (.327, -.070), (.33, -.045), (.33, .045),
            (.327, .070), (.316, .088), (.292, .100), (.25, .104), (.207, .099), (.190, .088),
            (.202, .080), (.27, .090), (.308, .070), (.316, .0), (.308, -.070), (.27, -.090), (.202, -.080), (.190, -.088)]
    with b.at(RY(90)):
        b.lathe(prof, n, 'tyre')
    # trykket legges etter at flatene staar i objektkoordinater
    u0, v0, u1, v1 = REG['sidewall']['uv']
    for f in b.bm.faces:
        f.normal_update()
        c = f.calc_center_median()
        uv = [_tyre_lab(l.vert.co, c, f.normal) for l in f.loops]
        if any(q is None for q in uv):
            continue
        for l, (a, bb) in zip(f.loops, uv):
            l[b.lab].uv = (u0 + (u1 - u0) * a, v0 + (v1 - v0) * bb)


def build_tyre():
    b = B('Tyre', 'tyre')
    tyre_into(b)
    return b


RACK_RAIL_Y, RACK_TIERS = 0.18, (0.22, 1.02)
RACK_REST = sqrt((TYRE_R + .017) ** 2 - RACK_RAIL_Y ** 2)        # dekkets senter over skinnenes akse
# dekkene i stativet: (lag, x, rull i grader, helning i grader)
RACK_LOAD = ((1, -.60, 10, 0), (1, -.375, 130, 0), (1, -.15, 250, 0), (1, .08, 40, 0), (1, .31, 310, 0),
             (0, -.60, 200, 0), (0, -.37, 75, 0), (0, .52, 20, -7))


def build_rack():
    b = B('TyreRack', 'tyre', td=.8)
    H = 1.80
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx * .74, sy * .23
            b.box((x - .02, y - .02, 0), (x + .02, y + .02, H), 'paint_blue', bev=.003)
            b.box((x - .045, y - .045, 0), (x + .045, y + .045, .005), 'steel')
            b.cyl((x + sx * .032, y, .005), (x + sx * .032, y, .013), .008, 6, 'zinc')
        for z in RACK_TIERS:
            b.box((sx * .74 - .02, -.21, z - .057), (sx * .74 + .02, .21, z - .017), 'paint_blue', bev=.003)
        b.box((sx * .74 - .02, -.21, H - .04), (sx * .74 + .02, .21, H), 'paint_blue', bev=.003)
    for z in RACK_TIERS:
        for sy in (-1, 1):
            b.cyl((-.72, sy * RACK_RAIL_Y, z), (.72, sy * RACK_RAIL_Y, z), .017, 10, 'steel')
    b.box((-.72, .21, H - .04), (.72, .25, H), 'paint_blue', bev=.003)
    b.box((-.72, -.25, H - .04), (.72, -.21, H), 'paint_blue', bev=.003)
    b.bar((-.72, .252, .22), (.72, .252, 1.02), .03, .004, 'steel')
    b.bar((-.72, .257, 1.02), (.72, .257, .22), .03, .004, 'steel')
    b.cyl((0, .25, .62), (0, .262, .62), .008, 6, 'zinc')
    # skiltet foran oeverst
    b.box((-.72, -.2535, 1.60), (.72, -.2515, 1.78), 'sign', lab=('racksign', front_lab(-.72, .72, 1.60, 1.78)))
    for sx in (-1, 1):
        for z in (1.62, 1.76):
            screw(b, (sx * .70, -.2535, z), .005)
        b.box((sx * .70 - .012, -.2515, 1.60), (sx * .70 + .012, -.25, 1.78), 'steel')
    return b


def build_balancer():
    b = B('Balancer', 'tyre')
    n = 32
    b.lathe([(0, 0), (.26, 0), (.26, .012), (.22, .03), (.07, .05), (.055, .07), (.045, .08)], n, 'paint_red')
    b.lathe([(.045, .08), (.045, .60)], 16, 'chrome')
    b.lathe([(.045, .60), (.06, .62), (.085, .64), (.085, .70), (.06, .72), (.02, .725)], n, 'paint_red')
    b.lathe([(.02, .73), (.15, .735), (.15, .75), (.085, .752), (.085, .77), (.065, .775), (.065, .795), (.045, .80), (.045, .82),
             (.036, .825), (.036, .84)], n, 'steel')
    b.lathe([(.036, .84), (.018, .84), (0, .84)], n, 'steel',
            lab=('bubble', lambda co, c, nrm: ((co.x + .036) / .072, (co.y + .036) / .072)))
    b.cyl((0, 0, .722), (0, 0, .732), .018, 10, 'steel')
    # vektskaal med blylodd
    b.lathe([(.045, .38), (.16, .38), (.168, .425), (.160, .425), (.154, .392), (.045, .392)], n, 'paint_red')
    rng = random.Random(3)
    for k in range(7):
        a = rng.uniform(0, 2 * pi)
        r = rng.uniform(.075, .13)
        with b.at(T(r * cos(a), r * sin(a), .392) @ RZ(rng.uniform(0, 180))):
            L = rng.choice((.03, .045, .06))
            b.box((-L / 2, -.008, 0), (L / 2, .008, .012), 'lead', bev=.002)
            b.box((-.006, -.011, .002), (.006, -.007, .016), 'zinc')
    # laasespak
    b.cyl((.08, 0, .67), (.19, 0, .695), .007, 8, 'steel')
    b.ball((.198, 0, .697), .016, 'rubber', 10, 6)
    # merkeplate
    b.box((-.05, -.052, .455), (.05, -.046, .505), 'steel', bev=.001, lab=('balplate', front_lab(-.05, .05, .455, .505)))
    return b


def build_creeper():
    b = B('Creeper', 'tyre')
    for sy in (-1, 1):
        b.box((-.51, sy * .20 - .02, .055), (.51, sy * .20 + .02, .095), 'wood_x', bev=.004)
    for x in (-.485, 0, .485):
        b.box((x - .022, -.18, .055), (x + .022, .18, .083), 'wood_x', bev=.002)
    for k in range(4):
        y0 = -.18 + k * .09
        b.box((-.463, y0 + .002, .068), (.463, y0 + .088, .080), 'wood_slat', bev=.0015)
    b.box((.29, -.155, .080), (.495, .155, .128), 'vinyl', bev=.014)
    for x in (.31, .475):
        for y in (-.14, .14):
            screw(b, (x, y, .082), .005, axis=(0, 0, 1))
    rng = random.Random(11)
    for x in (-.46, 0, .46):
        for sy in (-1, 1):
            caster(b, x, sy * .20, wheel_r=.024, width=.018, yaw=rng.uniform(-80, 80), top=.055)
    return b


STAND_SLEEVE_TOP = 0.275


def build_stand():
    b = B('JackStand', 'tyre')
    s2 = sqrt(2)
    b.lathe([(.118 * s2, 0), (.043 * s2, .245), (.036 * s2, .245), (.108 * s2, .004), (.118 * s2, 0)], 4, 'paint_red', smooth=False,
            a0=pi / 4)
    with b.at(T(0, -.0803, .125) @ RX(-17.3)):
        b.box((-.03, -.0012, -.015), (.03, 0, .015), 'sign', lab=('standlabel', front_lab(-.03, .03, .125 - .0143, .125 + .0143)))
    # fotplater i hjoernene
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box((sx * .112 - .022, sy * .112 - .022, 0), (sx * .112 + .022, sy * .112 + .022, .004), 'paint_red')
    b.box((-.026, -.026, .10), (.026, .026, STAND_SLEEVE_TOP), 'paint_red', bev=.002)
    b.box((-.05, -.03, .245), (.05, .03, .250), 'paint_red')
    # sperrehake og spak
    b.cyl((-.026, -.02, .225), (-.026, .02, .225), .007, 8, 'steel')
    b.tube([(-.03, .022, .225), (-.075, .022, .245), (-.12, .022, .25)], .005, 6, 'steel')
    b.ball((-.125, .022, .25), .011, 'rubber', 8, 5)
    return b


def build_stand_post():
    """Tannstanga med sadel. Origo = toppen av hylsa naar stanga er helt nede; loeft langs z."""
    b = B('JackStandPost', 'tyre')
    b.box((-.016, -.016, -.16), (.016, .016, .10), 'steel', bev=.002)
    for k in range(9):
        z = -.13 + k * .024
        b.prism([[(-.016, z), (-.024, z + .004), (-.016, z + .02)]], -.012, .012, 'steel')
    b.box((-.04, -.022, .10), (.04, .022, .113), 'steel', bev=.002)
    for sx in (-1, 1):
        b.box((sx * .04 - .006, -.022, .113), (sx * .04 + .006, .022, .137), 'steel', bev=.002)
    return b


# ============================================================================ VEGG
def t_ballpeen(b, k=1.0):
    with b.at(Matrix.Scale(k, 4)):
        b.lathe([(0, -.30), (.012, -.30), (.0145, -.25), (.011, -.10), (.0095, -.012), (0, -.012)], 10, 'wood')
        b.cyl((-.045, 0, 0), (.03, 0, 0), .0135, 10, 'tool_steel')
        b.cyl((-.052, 0, 0), (-.04, 0, 0), .0165, 10, 'tool_steel')
        b.ball((.034, 0, 0), .0135, 'tool_steel', 10, 6)
        b.box((-.011, -.008, -.014), (.011, .008, .014), 'tool_steel')
    return .0165 * k


def t_mallet(b):
    b.lathe([(0, -.29), (.012, -.29), (.014, -.24), (.011, -.10), (.0105, -.028), (0, -.028)], 10, 'wood')
    b.cyl((-.058, 0, 0), (.058, 0, 0), .031, 14, 'rubber')
    return .031


def t_pliers(b, k=1.0, jaw=1.0, nose=1.0, grip='vinyl_red', tk=.005):
    def P(x, z):
        if z > .012:
            return (x * k * nose, (.012 + (z - .012) * jaw) * k)
        return (x * k, z * k)
    half = [(-.001, .060), (-.011, .058), (-.014, .015), (-.010, -.010), (.004, -.030), (.013, -.070), (.019, -.150),
            (.027, -.150), (.022, -.065), (.014, -.022), (.010, .006), (-.001, .012)]
    grp = [(.0105, -.068), (.0170, -.152), (.0290, -.152), (.0245, -.066)]
    t = tk * k
    for i, sx in enumerate((1, -1)):
        y0 = -i * t
        b.prism([[P(sx * x, z) for x, z in half]], y0, y0 - t, 'tool_steel')
        b.prism([[P(sx * x, z) for x, z in grp]], y0 + .0015, y0 - t - .0015, grip)
    b.cyl((0, .0012, 0), (0, -2 * t - .0012, 0), .0055 * k, 8, 'tool_steel')
    return t      # halv tykkelse (to lag)


def t_hacksaw(b):
    b.box((-.19, -.004, -.006), (.135, .004, .006), 'tool_steel')
    b.box((-.19, -.004, -.10), (-.178, .004, .006), 'tool_steel')
    b.box((-.186, -.0005, -.099), (.14, .0005, -.086), 'chrome')
    b.prism([[(.13, .012), (.215, .012), (.225, -.02), (.20, -.115), (.165, -.115), (.13, -.095)],
             [(.150, -.005), (.195, -.005), (.20, -.02), (.185, -.09), (.165, -.09), (.15, -.075)]], -.011, .011, 'paint_red')
    b.cyl((-.198, 0, -.092), (-.186, 0, -.092), .006, 6, 'zinc')
    b.box((-.205, -.012, -.094), (-.198, .012, -.090), 'zinc')
    return .011


def t_snips(b):
    blade = [(0, .09), (-.016, .012), (-.012, -.012), (.004, -.014), (.007, .01)]
    for i, sx in enumerate((1, -1)):
        y0 = -i * .004
        b.prism([[(sx * x, z) for x, z in blade]], y0, y0 - .004, 'tool_steel')
        yc = y0 - .002
        path = [(sx * .004, yc, -.01), (sx * .022, yc, -.07), (sx * .03, yc, -.14), (sx * .026, yc, -.175), (sx * .014, yc, -.186)]
        b.tube(path, .0042, 6, 'tool_steel')
        b.tube(path[1:4], .0062, 6, 'vinyl_red')
    b.cyl((0, .001, 0), (0, -.009, 0), .006, 8, 'tool_steel')
    return .004


def t_wrench(b, L=.20, k=1.0):
    ro, rr = .017 * k, .0135 * k        # ringen oeverst (origo), aapen kjeft nederst
    sl = .0068 * k
    outer = arc(0, 0, rr, radians(-68), radians(248), 12) + arc(0, -L, ro, radians(110), radians(246), 6)
    outer += [(-sl, -L - .003 * k), (sl, -L - .003 * k)] + arc(0, -L, ro, radians(294), radians(430), 6)
    b.prism([outer, circle(0, 0, rr * .6, 10)], -.003 * k, .003 * k, 'chrome')
    return .003 * k


def t_screwdriver(b):
    b.lathe([(0, 0), (.009, 0), (.014, -.012), (.0145, -.07), (.011, -.085), (.009, -.10), (0, -.10)][::-1], 10, 'acetate')
    b.cyl((0, 0, -.10), (0, 0, -.25), .003, 6, 'chrome', caps=True)
    return .0145


# (navn, bygger, argumenter, (x, z) for opphenget paa plata, krokavstander)
PANEL_W, PANEL_H = 1.22, 1.22
TOOLS = (
    ('ToolBallPeen', t_ballpeen, {}, (-.46, .96), ((-.026, -.016), (.02, -.016))),
    ('ToolMallet', t_mallet, {}, (-.25, .96), ((-.022, -.033), (.022, -.033))),
    ('ToolHacksaw', t_hacksaw, {}, (.30, .97), ((-.10, -.0085), (.06, -.0085))),
    ('ToolPliersSlip', t_pliers, {}, (-.49, .50), ((0, -.021),)),
    ('ToolPliersGroove', t_pliers, dict(k=1.45, jaw=.9, grip='vinyl_blue'), (-.36, .52), ((0, -.03),)),
    ('ToolPliersNeedle', t_pliers, dict(k=1.05, jaw=1.6, nose=.55, grip='vinyl_red'), (-.22, .49), ((0, -.022),)),
    ('ToolSnips', t_snips, {}, (-.06, .50), ((0, -.02),)),
    ('ToolWrench', t_wrench, dict(L=.24, k=1.15), (.30, .56), ((0, .0068),)),
)
MISSING = (
    (t_ballpeen, dict(k=1.12), (-.04, .96), ((-.03, -.018), (.022, -.018))),
    (t_wrench, dict(L=.19, k=.95), (.14, .56), ((0, .0052),)),
    (t_wrench, dict(L=.29, k=1.35), (.47, .56), ((0, .0084),)),
    (t_screwdriver, {}, (.09, .30), ((-.007, -.104), (.007, -.104))),
    (t_screwdriver, {}, (.17, .30), ((-.007, -.104), (.007, -.104))),
)
TOOL_GAP = .005        # luft mellom plata og verktoeyets bakside


def tool_y(th):
    return -(th + TOOL_GAP)


def build_tool(name, fn, kw):
    """Ett verktoey som eget mesh. Origo = opphenget paa plateflata (y = 0), verktoeyet henger foran."""
    b = B(name, 'wall')
    tmp = B('tmp', 'wall')
    th = fn(tmp, **kw)
    tmp.bm.free()
    front_only = fn is t_pliers or fn is t_snips
    with b.at(T(0, -TOOL_GAP if front_only else tool_y(th), 0)):
        fn(b, **kw)
    return b


def outline_into(dest, fn, kw, x, z, grow=.0045, y=-.0005):
    """Malt omriss: verktoeyets forside flatet ned paa plata og blaast litt opp."""
    tmp = B('tmp', 'wall')
    fn(tmp, **kw)
    tmp.bm.normal_update()
    cache = {}
    fs = []
    for f in tmp.bm.faces:
        if f.normal.y > -.05:
            continue
        vs = []
        for v in f.verts:
            if v not in cache:
                nx, nz = v.normal.x, v.normal.z
                l = sqrt(nx * nx + nz * nz)
                g = grow / max(l, 1.0)
                cache[v] = dest.V((x + v.co.x + nx * g, y, z + v.co.z + nz * g))
            vs.append(cache[v])
        fs.append(dest.F(vs))
    tmp.bm.free()
    dest.fin(fs, 'outline', smooth=False)


def build_peg_dress():
    """Kroker, malte omriss (ogsaa for verktoey som mangler) og blikkskiltet. Origo = platas nedre midtpunkt, y = 0 er plateflata."""
    b = B('PegHooks', 'wall')
    o = B('PegOutline', 'wall')     # eget bakeobjekt: omrissene ligger oppaa hverandre og skal ikke faa AO; flettes inn etterpaa
    for name, fn, kw, (x, z), hooks in TOOLS:
        outline_into(o, fn, kw, x, z)
        for hx, hz in hooks:
            hook(b, x + hx, z + hz)
    for fn, kw, (x, z), hooks in MISSING:
        outline_into(o, fn, kw, x, z)
        for hx, hz in hooks:
            hook(b, x + hx, z + hz)
    b.box((-.24, -.003, 1.075), (.24, -.0005, 1.195), 'sign', lab=('toolsign', front_lab(-.24, .24, 1.075, 1.195)))
    for sx in (-1, 1):
        for z in (1.087, 1.183):
            screw(b, (sx * .225, -.003, z), .004)
    return b, o


BELTS = (   # (x, z for kroken, y, hoeyde paa sloeyfa, bredde, ermenummer, bredde paa reima)
    (-.47, 1.12, -.014, .49, .10, 0, .0095), (-.47, 1.12, -.032, .53, .115, 1, .0095),
    (-.25, 1.12, -.014, .65, .12, 2, .0125), (-.25, 1.12, -.034, .45, .095, 3, .0095),
    (-.03, 1.12, -.016, .71, .13, 4, .0125),
)


def belt_into(b, hx, hz, y, Lh, w, sleeve, bw):
    rt = .014
    cz = hz - Lh + w / 2
    path = [(hx + w / 2 * cos(a), y, cz + w / 2 * sin(a)) for a in [pi + pi * i / 10 for i in range(11)]]
    path += [(hx + rt * cos(a), y, hz - rt + rt * sin(a)) for a in [pi * i / 6 for i in range(7)]]
    hw, ht = bw / 2, bw * .4
    sec = [(ht, -hw), (ht, hw), (-ht, hw * .55), (-ht, -hw * .55)]
    b.sweep(path, sec, 'belt', closed=True, binormal=(0, 1, 0), smooth=False)
    zm = hz - Lh * .52
    name = 'sleeve%d' % sleeve
    b.box((hx - .08, y - bw / 2 - .002, zm - .025), (hx + .08, y + bw / 2 + .002, zm + .025), 'card',
          lab=(name, front_lab(hx - .08, hx + .08, zm - .025, zm + .025)))


def build_peg_belts():
    """Kileremmer og pakninger paa kroker. Origo = platas nedre midtpunkt, y = 0 er plateflata."""
    b = B('PegBelts', 'wall')
    for (hx, hz, y, Lh, w, sl, bw) in BELTS:
        belt_into(b, hx, hz, y, Lh, w, sl, bw)
    for hx in (-.47, -.25, -.03):
        hook(b, hx, 1.12 - .0075, length=.055, r=.003)
    # topp-pakning (firesylindret), hengt i et bolthull
    cx, top = .33, 1.10
    holes = [circle(cx, top - .075 - i * .105, .044, 20) for i in range(4)]
    bolts = [circle(cx + sx * .075, top - .022 - i * .105, .006, 8) for i in range(5) for sx in (-1, 1)]
    b.prism([rrect(cx, top - .2325, .19, .465, .018, 3)] + holes + bolts, -.006, -.0045, 'gasket')
    for h in range(4):
        b.prism([circle(cx, top - .075 - h * .105, .0475, 20), circle(cx, top - .075 - h * .105, .0442, 20)], -.0066, -.0060, 'copper')
    hook(b, cx - .075, top - .022 + .0035, length=.03)
    # ringpakninger paa en krok
    for i, (ro, ri, mat) in enumerate(((.050, .038, 'cork'), (.040, .029, 'copper'), (.031, .021, 'cork'))):
        b.prism([circle(.13, .66 - ri + .0025, ro, 20), circle(.13, .66 - ri + .0025, ri, 16)], -.008 - i * .004, -.0065 - i * .004, mat)
    hook(b, .13, .66, length=.03)
    # eksosflens-pakning
    lobe = [((.034 + .036 * abs(cos(a)) ** 3) * cos(a) + .13, (.034 + .004 * abs(cos(a)) ** 3) * sin(a) + .40)
            for a in [2 * pi * i / 28 for i in range(28)]]
    b.prism([lobe, circle(.13, .40, .023, 16), circle(.13 - .053, .40, .005, 8), circle(.13 + .053, .40, .005, 8)], -.007, -.005, 'gasket')
    hook(b, .13 - .053, .4025, length=.025)
    # pakningssett paa kort
    cx, cz = .44, .36
    b.prism([rrect(cx, cz, .20, .25, .006, 2), circle(cx, cz + .112, .005, 8)], -.006, -.0045, 'card',
            lab=('gasketcard', front_lab(cx - .10, cx + .10, cz - .125, cz + .125)))
    b.prism([rrect(cx, cz - .03, .165, .105, .02, 4), rrect(cx, cz - .03, .143, .083, .012, 4)], -.008, -.006, 'cork')
    hook(b, cx, cz + .1145, length=.025)
    # prislapp
    b.box((.02, -.003, 1.135), (.26, -.0005, 1.195), 'sign', lab=('belttag', front_lab(.02, .26, 1.135, 1.195)))
    for sx in (.03, .25):
        screw(b, (sx, -.003, 1.165), .004)
    return b
