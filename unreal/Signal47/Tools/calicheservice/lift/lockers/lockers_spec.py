"""Garderobeskap og benk til Caliche Night Shift (bølge 5, 8. des 2026): geometri, UV-øyer og mål.

Ren Python (ingen bpy, ingen numpy). Brukes av paint_lockers.py (kart), build_lockers.py (Blender) og make_config.py.
Alle mål i meter. Skaplokalt: x = bredde (hengsel på -x, lås på +x), y = dybde med fronten på -y, z opp fra gulvet.
Unreal etter import_recipe.import_mesh: (x, -y, z) * 100, altså fronten mot +Y.
"""
import math

SIZE = 2048
PAD = 3

# ---------- mål ----------
W, D, BASE, H = 0.36, 0.45, 0.10, 1.83
TOP = BASE + H
YF, YB = -D / 2, D / 2
CH = 0.002                       # avfasing på skrogets ytterkanter
KICK_IN = 0.015                  # sokkelen er trukket inn foran og bak
FS, FT, FB = 0.016, 0.022, 0.022  # karm: stolper, topp, bunn
FRAME_D = 0.016
GAP = 0.0025
OX, OZ0, OZ1 = W / 2 - FS, BASE + FB, TOP - FT
DX0, DX1, DZ0, DZ1 = -OX + GAP, OX - GAP, OZ0 + GAP, OZ1 - GAP
DOOR_REC, DOOR_T, DOOR_C = 0.003, 0.018, 0.0015
YD = YF + DOOR_REC               # dørplatas front
YG = YF + 0.012                  # bunnen av fuga rundt døra (rekkeskapet)
T_SHEET = 0.0015
LOUVRE_HALF, LOUVRE_H, LOUVRE_HOOD, LOUVRE_OUT, LOUVRE_PITCH = 0.10, 0.014, 0.008, 0.008, 0.030
LOUVRES_UP = [1.43 + LOUVRE_PITCH * i for i in range(6)]     # overkant av hver spalte
LOUVRES_LOW = [0.25 + LOUVRE_PITCH * i for i in range(6)]
LOUVRES = LOUVRES_LOW + LOUVRES_UP
RX0, RX1, RZ0, RZ1 = 0.090, 0.146, 0.935, 1.090             # forsenket grep
RXC = (RX0 + RX1) / 2
PAN_D, PAN_IN = 0.014, 0.005
PULL = ((RXC - 0.015, YD + 0.002, 1.034), (RXC + 0.015, YD + PAN_D, 1.078))     # løftegrep: kile med leppa nederst
HASP = ((RXC - 0.002, YD + 0.0005, 0.990), (RXC + 0.002, YD + PAN_D, 1.009))
PADLOCK_AT = (RXC, YD + 0.006, 0.998)
NUM_PLATE = (0.0, 1.800, 0.050, 0.024)     # x, z, bredde, høyde (malt, ikke geometri)
NAME_STRIP = (0.0, 1.745, 0.085, 0.026)
HINGE_X, HINGE_Y, HINGE_R, HINGE_H = -OX + 0.001, YF - 0.004, 0.004, 0.06
HINGE_Z = [0.30, 1.015, 1.73]
# innvendig (heroskapet)
IX = W / 2 - T_SHEET
IY0, IY1 = YF + FRAME_D, YB - T_SHEET
IZ0, IZ1 = OZ0, TOP - T_SHEET
SHELF_Z0, SHELF_Z1, SHELF_Y0 = 1.630, 1.644, YF + 0.040
ROD_Y, ROD_Z, ROD_R = 0.06, 1.585, 0.008
HOOK_Y, HOOK_Z = 0.11, 1.50
HIDE_CAMERA = (0.0, YF + 0.15, 1.50)
SLOPE_RISE = 0.16
# benk
BENCH_L, BENCH_D, BENCH_H, SLAT_W, SLAT_T, SLAT_GAP, SLAT_C = 1.20, 0.30, 0.44, 0.092, 0.032, 0.012, 0.004
PED_X, PED_R, PED_FLANGE_R, PED_FLANGE_T = 0.40, 0.0225, 0.07, 0.006
SLOT = 'M_CalicheLift_LockersBlue'

# nominell tetthet (px/m); pakkeren skalerer alt med samme faktor til arket er fullt
DN_FRONT, DN_SHELL, DN_IN, DN_SMALL, DN_WOOD = 600, 480, 360, 420, 540


def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def unit(a):
    n = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i, p in enumerate(pts):
        q = pts[(i + 1) % len(pts)]
        n[0] += (p[1] - q[1]) * (p[2] + q[2])
        n[1] += (p[2] - q[2]) * (p[0] + q[0])
        n[2] += (p[0] - q[0]) * (p[1] + q[1])
    return tuple(n)


class Island:
    def __init__(self, name, kind, w, h, dens, origin, ua, va, par):
        self.name, self.kind, self.w, self.h, self.dens = name, kind, w, h, dens
        self.origin, self.ua, self.va, self.par = origin, ua, va, par
        self.px = None

    def st(self, p):
        d = sub(p, self.origin)
        return (dot(d, self.ua), dot(d, self.va))

    def uv(self, s, t):
        x, y, wp, hp = self.px
        assert -2e-4 <= s <= self.w + 2e-4 and -2e-4 <= t <= self.h + 2e-4, (self.name, s, t, self.w, self.h)
        s, t = min(max(s, 0.0), self.w), min(max(t, 0.0), self.h)
        return ((x + s / self.w * wp) / SIZE, 1.0 - (y + (1.0 - t / self.h) * hp) / SIZE)


class Atlas:
    def __init__(self):
        self.isl = {}
        self.scale = None

    def get(self, name, kind, w, h, dens, origin=(0, 0, 0), ua=(1, 0, 0), va=(0, 0, 1), **par):
        if name in self.isl:
            i = self.isl[name]
            assert abs(i.w - w) < 1e-6 and abs(i.h - h) < 1e-6 and i.kind == kind, name
            return i
        self.isl[name] = Island(name, kind, w, h, dens, origin, ua, va, par)
        return self.isl[name]

    def _try(self, k):
        items = sorted(self.isl.values(), key=lambda i: (-i.h * i.dens, -i.w * i.dens, i.name))
        sky = [[0, 0, SIZE]]            # x, y, w
        out = {}
        for it in items:
            wp, hp = max(4, int(round(it.w * it.dens * k))), max(4, int(round(it.h * it.dens * k)))
            bw, bh = wp + 2 * PAD, hp + 2 * PAD
            best = None
            for a in range(len(sky)):
                x = sky[a][0]
                if x + bw > SIZE:
                    continue
                y, left, b = 0, bw, a
                while left > 0 and b < len(sky):
                    y = max(y, sky[b][1])
                    left -= sky[b][2]
                    b += 1
                if left > 0 or y + bh > SIZE:
                    continue
                if best is None or (y, x) < best[:2]:
                    best = (y, x, a)
            if best is None:
                return None
            y, x, a = best
            out[it.name] = (x + PAD, y + PAD, wp, hp)
            new, end = [[x, y + bh, bw]], x + bw
            keep = sky[:a]
            for s in sky[a:]:
                if s[0] + s[2] <= end:
                    continue
                if s[0] < end:
                    new.append([end, s[1], s[0] + s[2] - end])
                else:
                    new.append(s)
            sky = keep + new
        return out

    def pack(self):
        k = 1.40
        while k > 0.5:
            out = self._try(k)
            if out:
                for n, r in out.items():
                    self.isl[n].px = r
                self.scale = k
                return k
            k -= 0.01
        raise RuntimeError('arket er for lite')

    def fill(self):
        return sum(i.px[2] * i.px[3] for i in self.isl.values()) / float(SIZE * SIZE)


ATLAS = Atlas()
AXES = {'-y': ((1, 0, 0), (0, 0, 1)), '+y': ((-1, 0, 0), (0, 0, 1)), '+x': ((0, 1, 0), (0, 0, 1)), '-x': ((0, -1, 0), (0, 0, 1)),
        '+z': ((1, 0, 0), (0, 1, 0)), '-z': ((1, 0, 0), (0, -1, 0))}
NORMAL = {'-x': (-1, 0, 0), '+x': (1, 0, 0), '-y': (0, -1, 0), '+y': (0, 1, 0), '-z': (0, 0, -1), '+z': (0, 0, 1)}


def plane(name, kind, face, lo, hi, dens, **par):
    """Plan øy på en akseflate av boksen lo..hi. u x v peker ut av flaten, så ingen UV er speilvendt."""
    ua, va = AXES[face]
    ax = 'xyz'.index(face[1])
    o = []
    for i in range(3):
        if i == ax:
            o.append(hi[i] if face[0] == '+' else lo[i])
        elif ua[i] + va[i] < 0:
            o.append(hi[i])
        else:
            o.append(lo[i])
    ext = [hi[i] - lo[i] for i in range(3)]
    w = sum(abs(ua[i]) * ext[i] for i in range(3))
    h = sum(abs(va[i]) * ext[i] for i in range(3))
    return ATLAS.get(name, kind, w, h, dens, tuple(o), ua, va, face=face, **par)


class Mesh:
    def __init__(self, name):
        self.name, self.verts, self.key, self.faces, self.ucx, self.meta = name, [], {}, [], [], {}

    def v(self, p):
        k = (round(p[0], 5), round(p[1], 5), round(p[2], 5))
        if k not in self.key:
            self.key[k] = len(self.verts)
            self.verts.append(k)
        return self.key[k]

    def face(self, pts, isl, hint=None, uvp=None, st=None, smooth=False, uvoff=None):
        pts = [tuple(p) for p in pts]
        if st is None:
            src = [tuple(p) for p in (uvp if uvp is not None else pts)]
            if uvoff:
                src = [add(p, uvoff) for p in src]
            st = [isl.st(p) for p in src]
        st = list(st)
        n = newell(pts)
        if dot(n, n) < 1e-18:
            return
        if hint is not None and dot(n, hint) < 0:
            pts, st = pts[::-1], st[::-1]
        idx, out_st = [], []
        for p, q in zip(pts, st):
            i = self.v(p)
            if idx and (i == idx[-1]):
                continue
            idx.append(i)
            out_st.append(q)
        if len(idx) > 1 and idx[0] == idx[-1]:
            idx.pop()
            out_st.pop()
        if len(idx) < 3:
            return
        self.faces.append((tuple(idx), isl, tuple(out_st), smooth))

    def add(self, other, off=(0, 0, 0)):
        for idx, isl, st, smooth in other.faces:
            self.faces.append((tuple(self.v(add(other.verts[i], off)) for i in idx), isl, st, smooth))

    def moved(self, off, name):
        m = Mesh(name)
        m.add(self, off)
        m.ucx = [[add(p, off) for p in hull] for hull in self.ucx]
        m.meta = dict(self.meta)
        return m

    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)

    def bounds(self):
        return ([min(v[i] for v in self.verts) for i in range(3)], [max(v[i] for v in self.verts) for i in range(3)])

    def data(self):
        """verts, faces, uv per hjørne, glatt per flate, antall speilvendte UV-flater."""
        F, UV, S, mirrored = [], [], [], 0
        for idx, isl, st, smooth in self.faces:
            uv = [isl.uv(s, t) for s, t in st]
            area = sum(uv[i][0] * uv[(i + 1) % len(uv)][1] - uv[(i + 1) % len(uv)][0] * uv[i][1] for i in range(len(uv)))
            mirrored += area < -1e-9
            F.append(idx)
            UV.extend(uv)
            S.append(smooth)
        return self.verts, F, UV, S, mirrored


def box_hull(lo, hi):
    return [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]


# ---------- byggeklosser ----------
PRIORITY = ['-y', '+y', '-x', '+x', '+z', '-z']


def cbox(m, lo, hi, c, isl, custom=(), uvoff=None):
    """Boks med avfasede kanter. isl: flate -> øy for flatene som lages. custom: flater som finnes, men bygges av andre
    (kanten mot dem fases likevel). Flater som verken er i isl eller custom er åpne: ingen fas mot dem."""
    uvoff = uvoff or {}
    present = set(isl) | set(custom)

    def fid(a, s):
        return ('-' if s < 0 else '+') + 'xyz'[a]

    def vert(a, sa, signs):
        p = [hi[i] if signs[i] > 0 else lo[i] for i in range(3)]
        if c > 0 and fid(a, sa) in present:
            for b in range(3):
                if b != a and fid(b, signs[b]) in present:
                    p[b] -= signs[b] * c
        return tuple(p)

    def owner(faces):
        for f in PRIORITY:
            if f in faces and f in isl:
                return f
        return None

    for a in range(3):
        for sa in (-1, 1):
            f = fid(a, sa)
            if f not in isl:
                continue
            b1, b2 = [b for b in range(3) if b != a]
            pts = []
            for s1, s2 in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                sg = [0, 0, 0]
                sg[a], sg[b1], sg[b2] = sa, s1, s2
                pts.append(vert(a, sa, sg))
            m.face(pts, isl[f], hint=NORMAL[f], uvoff=uvoff.get(f))
    if c <= 0:
        return vert
    for a in range(3):
        for b in range(a + 1, 3):
            e = 3 - a - b
            for sa in (-1, 1):
                for sb in (-1, 1):
                    fa, fb = fid(a, sa), fid(b, sb)
                    if fa not in present or fb not in present:
                        continue
                    o = owner((fa, fb))
                    if not o:
                        continue
                    sg0, sg1 = [0, 0, 0], [0, 0, 0]
                    sg0[a], sg0[b], sg0[e] = sa, sb, -1
                    sg1[a], sg1[b], sg1[e] = sa, sb, 1
                    pts = [vert(a, sa, sg0), vert(a, sa, sg1), vert(b, sb, sg1), vert(b, sb, sg0)]
                    m.face(pts, isl[o], hint=add(NORMAL[fa], NORMAL[fb]), uvoff=uvoff.get(o))
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                fs = (fid(0, sx), fid(1, sy), fid(2, sz))
                if not all(f in present for f in fs):
                    continue
                o = owner(fs)
                if not o:
                    continue
                sg = (sx, sy, sz)
                pts = [vert(0, sx, sg), vert(1, sy, sg), vert(2, sz, sg)]
                m.face(pts, isl[o], hint=(sx, sy, sz), uvoff=uvoff.get(o))
    return vert


def autobox(m, prefix, kind, lo, hi, c, dens, faces=('-x', '+x', '-y', '+y', '-z', '+z'), **par):
    """Boks der hver flate får sin egen øy (små deler)."""
    isl = {f: plane('%s%s' % (prefix, f), kind, f, lo, hi, dens, **par) for f in faces}
    cbox(m, lo, hi, c, isl)


def cyl(m, prefix, kind, p0, axis, r, length, n, dens, caps=(True, True), **par):
    """Sylinder langs en akse fra p0. Siden er glatt og brettes ut til en stripe; lokkene er egne øyer."""
    a = 'xyz'.index(axis)
    b1, b2 = [(1, 2), (2, 0), (0, 1)][a]
    circ = 2 * math.pi * r
    side = ATLAS.get(prefix + 's', kind, circ, length, dens, **par)

    def pt(i, t):
        ang = 2 * math.pi * i / n
        p = list(p0)
        p[b1] += r * math.cos(ang)
        p[b2] += r * math.sin(ang)
        p[a] += t
        return tuple(p)

    for i in range(n):
        mid = 2 * math.pi * (i + 0.5) / n
        hint = [0, 0, 0]
        hint[b1], hint[b2] = math.cos(mid), math.sin(mid)
        m.face([pt(i, 0), pt(i + 1, 0), pt(i + 1, length), pt(i, length)], side, hint=hint,
               st=[(circ * i / n, 0), (circ * (i + 1) / n, 0), (circ * (i + 1) / n, length), (circ * i / n, length)], smooth=True)
    for end, on in enumerate(caps):
        if not on:
            continue
        cap = ATLAS.get(prefix + 'c%d' % end, kind + '_cap', 2 * r, 2 * r, dens, **par)
        hint = [0, 0, 0]
        hint[a] = 1 if end else -1
        order = range(n) if end else range(n - 1, -1, -1)
        st = [(r + r * math.cos(2 * math.pi * i / n) * (1 if end else -1), r + r * math.sin(2 * math.pi * i / n)) for i in order]
        m.face([pt(i, length if end else 0) for i in order], cap, hint=hint, st=st)


def strip(m, A, B, isl_of, hint_of, uv_of=None, closed=True):
    """Firkanter mellom to like lange punktrekker (løkker)."""
    n = len(A)
    for i in range(n if closed else n - 1):
        j = (i + 1) % n
        isl, uvp = isl_of(A[i], A[j], B[j], B[i])
        m.face([A[i], A[j], B[j], B[i]], isl, hint=hint_of(A[i], A[j]), uvp=uvp)


def rect_pts(x0, x1, z0, z1, y):
    return [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]


def gap_xz(x, z, f, x0=DX0, x1=DX1, z0=DZ0, z1=DZ1):
    """Punkt på dørkanten flyttet ut i fuga: f = 1 er dørkanten, f = 0 er karmkanten. Gir en unik stripe i front-øya."""
    g = (1 - f) * GAP
    if abs(x - x0) < 1e-6 or abs(x + OX) < 1e-6:
        x = x0 - g
    elif abs(x - x1) < 1e-6 or abs(x - OX) < 1e-6:
        x = x1 + g
    if abs(z - z0) < 1e-6 or abs(z - OZ0) < 1e-6:
        z = z0 - g
    elif abs(z - z1) < 1e-6 or abs(z - OZ1) < 1e-6:
        z = z1 + g
    return (x, YF, z)


def side_hint(p, q, x0, x1, z0, z1, inward=False):
    s = -1 if inward else 1
    if abs(p[0] - q[0]) < 1e-9:
        return (s * (1 if p[0] > (x0 + x1) / 2 else -1), 0, 0)
    return (0, 0, s * (1 if p[2] > (z0 + z1) / 2 else -1))


def side_name(p, q, x0, x1, z0, z1):
    if abs(p[0] - q[0]) < 1e-9:
        return 'r' if p[0] > (x0 + x1) / 2 else 'l'
    return 't' if p[2] > (z0 + z1) / 2 else 'b'


def front_island(letter):
    return plane('front_' + letter, 'front', '-y', (-W / 2, YF, BASE), (W / 2, YF, TOP), DN_FRONT, letter=letter)


def door_cuts(lod):
    xs = sorted({DX0 + DOOR_C, -LOUVRE_HALF, RX0, LOUVRE_HALF, RX1, DX1 - DOOR_C}) if lod == 0 else [DX0, RX0, RX1, DX1]
    zs = [DZ0 + DOOR_C if lod == 0 else DZ0, RZ0, RZ1, DZ1 - DOOR_C if lod == 0 else DZ1]
    holes = [(RX0, RX1, RZ0, RZ1)]
    if lod == 0:
        for zt in LOUVRES:
            zs += [zt - LOUVRE_H, zt]
            holes.append((-LOUVRE_HALF, LOUVRE_HALF, zt - LOUVRE_H, zt))
    return xs, sorted(zs), holes


def grid(m, isl, y, xs, zs, holes, hint, uvoff=None):
    for i in range(len(xs) - 1):
        for j in range(len(zs) - 1):
            cx, cz = (xs[i] + xs[i + 1]) / 2, (zs[j] + zs[j + 1]) / 2
            if any(h[0] < cx < h[1] and h[2] < cz < h[3] for h in holes):
                continue
            m.face([(xs[i], y, zs[j]), (xs[i + 1], y, zs[j]), (xs[i + 1], y, zs[j + 1]), (xs[i], y, zs[j + 1])], isl, hint=hint)


def loop_of(xs, zs, y):
    pts = [(x, y, zs[0]) for x in xs] + [(xs[-1], y, z) for z in zs[1:]] + [(x, y, zs[-1]) for x in xs[-2::-1]] + [(xs[0], y, z) for z in zs[-2:0:-1]]
    return pts


def snap_loop(loop, xs, zs, y, x0=DX0, x1=DX1, z0=DZ0, z1=DZ1):
    out = []
    for p in loop:
        x = x0 if abs(p[0] - xs[0]) < 1e-9 else x1 if abs(p[0] - xs[-1]) < 1e-9 else p[0]
        z = z0 if abs(p[2] - zs[0]) < 1e-9 else z1 if abs(p[2] - zs[-1]) < 1e-9 else p[2]
        out.append((x, y, z))
    return out


def pan(m, isl, y, hint_y, lod):
    """Det forsenkede grepet: skrå vegger og bunn, projisert rett inn i øya."""
    a = rect_pts(RX0, RX1, RZ0, RZ1, y)
    b = rect_pts(RX0 + PAN_IN, RX1 - PAN_IN, RZ0 + PAN_IN, RZ1 - PAN_IN, y + PAN_D)
    cx, cz = RXC, (RZ0 + RZ1) / 2
    for i in range(4):
        j = (i + 1) % 4
        mid = ((a[i][0] + a[j][0]) / 2 - cx, (a[i][2] + a[j][2]) / 2 - cz)
        hint = (-mid[0] * hint_y * -1, hint_y, -mid[1] * hint_y * -1) if hint_y < 0 else (mid[0], hint_y, mid[1])
        m.face([a[i], a[j], b[j], b[i]], isl, hint=hint)
    m.face(b, isl, hint=(0, hint_y, 0))


def hoods(m, isl, y, outside=True, back=None):
    for zt in LOUVRES:
        zb, zl = zt - LOUVRE_H, zt - LOUVRE_HOOD
        tl, tr = (-LOUVRE_HALF, y, zt), (LOUVRE_HALF, y, zt)
        ll, lr = (-LOUVRE_HALF + 0.004, y - LOUVRE_OUT, zl), (LOUVRE_HALF - 0.004, y - LOUVRE_OUT, zl)
        s = 1 if outside else -1
        m.face([tl, tr, lr, ll], isl, hint=(0, -s, s))
        m.face([tl, ll, (-LOUVRE_HALF, y, zb)], isl, hint=(-s, -s * 0.2, 0))
        m.face([tr, lr, (LOUVRE_HALF, y, zb)], isl, hint=(s, -s * 0.2, 0))
        if back is not None:        # mørk plate bak spalten (rekkeskapet har ikke hull tvers gjennom)
            e = 0.012
            pts = rect_pts(-LOUVRE_HALF - e, LOUVRE_HALF + e, zb - e, zt + e, y + back)
            uvp = rect_pts(-LOUVRE_HALF + 0.004, LOUVRE_HALF - 0.004, zb, zl, YF)
            m.face(pts, isl, hint=(0, -1, 0), uvp=uvp)


def door_front(m, letter, lod, mode):
    """Dørplata sett forfra. mode 'bank': fast dør i rekkeskapet. mode 'hero': løs dør med hull tvers gjennom."""
    isl = front_island(letter)
    xs, zs, holes = door_cuts(lod)
    if lod == 1 and mode == 'bank':          # flat front: døra fyller hele åpningen i karmplanet
        xs, zs = [-OX, RX0, RX1, OX], [OZ0, RZ0, RZ1, OZ1]
        grid(m, isl, YF, xs, zs, holes, (0, -1, 0))
        pan(m, isl, YF, -1, lod)
        return
    grid(m, isl, YD, xs, zs, holes, (0, -1, 0))
    pan(m, isl, YD, -1, lod)
    if lod == 1:
        return
    hoods(m, isl, YD, True, back=0.006 if mode == 'bank' else None)
    G = loop_of(xs, zs, YD)
    R = snap_loop(G, xs, zs, YD + DOOR_C)
    strip(m, G, R, lambda a, b, c, d: (isl, None), lambda p, q: (0, -1, 0))
    yb = YG if mode == 'bank' else YD + DOOR_T
    Bk = [(p[0], yb, p[2]) for p in R]
    if mode == 'bank':
        strip(m, R, Bk, lambda a, b, c, d: (isl, [gap_xz(a[0], a[2], 1.0), gap_xz(b[0], b[2], 1.0), gap_xz(c[0], c[2], 0.68), gap_xz(d[0], d[2], 0.68)]),
              lambda p, q: side_hint(p, q, DX0, DX1, DZ0, DZ1))
    else:
        lo, hi = (DX0, YD + DOOR_C, DZ0), (DX1, YD + DOOR_T, DZ1)
        fo = {'l': plane('dfo_l', 'enamel', '-x', (DX0, lo[1], DZ0), (DX0, hi[1], DZ1), DN_IN), 'r': plane('dfo_r', 'enamel', '+x', (DX1, lo[1], DZ0), (DX1, hi[1], DZ1), DN_IN),
              't': plane('dfo_t', 'enamel', '+z', (DX0, lo[1], DZ1), (DX1, hi[1], DZ1), DN_IN), 'b': plane('dfo_b', 'enamel', '-z', (DX0, lo[1], DZ0), (DX1, hi[1], DZ0), DN_IN)}
        strip(m, R, Bk, lambda a, b, c, d: (fo[side_name(a, b, DX0, DX1, DZ0, DZ1)], None), lambda p, q: side_hint(p, q, DX0, DX1, DZ0, DZ1))


def door_inside(m, lod):
    """Innsiden av den løse døra: plate, flens og baksiden av grep og spalter."""
    isl = plane('door_in', 'door_in', '+y', (DX0, YD, DZ0), (DX1, YD, DZ1), DN_IN)
    yi, yb = YD + DOOR_C, YD + DOOR_T
    if lod == 1:
        m.face(rect_pts(DX0, DX1, DZ0, DZ1, yi), isl, hint=(0, 1, 0))
        return
    xs, zs, holes = door_cuts(0)
    grid(m, isl, yi, xs, zs, holes, (0, 1, 0))
    pan(m, isl, yi, 1, lod)
    hoods(m, isl, yi, False)
    G = loop_of(xs, zs, yi)
    Gb = [(p[0], yb, p[2]) for p in G]
    x0, x1, z0, z1 = xs[0], xs[-1], zs[0], zs[-1]
    fi = {'l': plane('dfi_l', 'enamel', '+x', (x0, yi, z0), (x0, yb, z1), DN_IN), 'r': plane('dfi_r', 'enamel', '-x', (x1, yi, z0), (x1, yb, z1), DN_IN),
          't': plane('dfi_t', 'enamel', '-z', (x0, yi, z1), (x1, yb, z1), DN_IN), 'b': plane('dfi_b', 'enamel', '+z', (x0, yi, z0), (x1, yb, z0), DN_IN)}
    strip(m, G, Gb, lambda a, b, c, d: (fi[side_name(a, b, x0, x1, z0, z1)], None), lambda p, q: side_hint(p, q, x0, x1, z0, z1, inward=True))
    Rb = snap_loop(Gb, xs, zs, yb)
    strip(m, Gb, Rb, lambda a, b, c, d: (isl, None), lambda p, q: (0, 1, 0))


def small_parts(m, letter):
    (x0, y0, z0), (x1, y1, z1) = PULL
    lip = 0.007
    fr = plane('pull_%s_f' % letter, 'zinc', '-y', (x0, y0, z0), (x1, y0, z1), DN_SMALL * 1.5, part='pull')
    bt = plane('pull_%s_b' % letter, 'zinc', '-z', (x0, y0, z0), (x1, y1, z0), DN_SMALL)
    sl = plane('pull_%s_l' % letter, 'zinc', '-x', (x0, y0, z0), (x0, y1, z1), DN_SMALL)
    sr = plane('pull_%s_r' % letter, 'zinc', '+x', (x1, y0, z0), (x1, y1, z1), DN_SMALL)
    a0, a1 = (x0, y0, z0), (x1, y0, z0)                    # leppa foran nederst
    b0, b1 = (x0, y0, z0 + lip), (x1, y0, z0 + lip)
    c0, c1 = (x0, y1, z1), (x1, y1, z1)                    # øverst, inne ved bunnen av forsenkningen
    d0, d1 = (x0, y1, z0), (x1, y1, z0)
    m.face([a0, a1, b1, b0], fr, hint=(0, -1, 0))
    m.face([b0, b1, c1, c0], fr, hint=(0, -1, 0.3))
    m.face([a0, a1, d1, d0], bt, hint=(0, 0, -1))
    m.face([a0, b0, c0, d0], sl, hint=(-1, 0, 0))
    m.face([a1, b1, c1, d1], sr, hint=(1, 0, 0))
    autobox(m, 'hasp_%s' % letter, 'zinc', HASP[0], HASP[1], 0.001, DN_SMALL, faces=('-x', '+x', '-y', '-z', '+z'))


def hinges(m, letter):
    for i, z in enumerate(HINGE_Z):
        cyl(m, 'hinge_%s%d' % (letter, i), 'zinc', (HINGE_X, HINGE_Y, z - HINGE_H / 2), 'z', HINGE_R, HINGE_H, 8, DN_SMALL)


def frame(m, letter, cl, cr, ct):
    isl = front_island(letter)
    o = rect_pts(-W / 2 + cl, W / 2 - cr, BASE, TOP - ct, YF)
    i = rect_pts(-OX, OX, OZ0, OZ1, YF)
    for k in range(4):
        j = (k + 1) % 4
        m.face([o[k], o[j], i[j], i[k]], isl, hint=(0, -1, 0))


def unit_front(letter, cl, cr, ct, lod):
    """Fronten på ett fast skap i en rekke (lokale koordinater)."""
    m = Mesh('unit')
    isl = front_island(letter)
    frame(m, letter, cl, cr, ct)
    door_front(m, letter, lod, 'bank')
    if lod == 0:
        op, opb = rect_pts(-OX, OX, OZ0, OZ1, YF), rect_pts(-OX, OX, OZ0, OZ1, YG)
        dr = rect_pts(DX0, DX1, DZ0, DZ1, YG)
        for k in range(4):
            j = (k + 1) % 4
            hint = side_hint(op[k], op[j], -OX, OX, OZ0, OZ1, inward=True)
            m.face([op[k], op[j], opb[j], opb[k]], isl, hint=hint,
                   uvp=[gap_xz(op[k][0], op[k][2], 0.0), gap_xz(op[j][0], op[j][2], 0.0), gap_xz(op[j][0], op[j][2], 0.32), gap_xz(op[k][0], op[k][2], 0.32)])
            m.face([opb[k], opb[j], dr[j], dr[k]], isl, hint=(0, -1, 0),
                   uvp=[gap_xz(op[k][0], op[k][2], 0.36), gap_xz(op[j][0], op[j][2], 0.36), gap_xz(dr[j][0], dr[j][2], 0.64), gap_xz(dr[k][0], dr[k][2], 0.64)])
        small_parts(m, letter)
        hinges(m, letter)
    return m


def shell(m, n, lod, uvx=0.0):
    """Skroget: ender, rygg, topp og sokkel for n skap i bredden. uvx flytter UV inn i treskaps-øyene."""
    wb = n * W
    x0, x1 = -wb / 2, wb / 2
    b0, b1 = -1.5 * W, 1.5 * W
    isl = {'-x': plane('side_l', 'side', '-x', (b0, YF, BASE), (b0, YB, TOP), DN_SHELL, end='l'),
           '+x': plane('side_r', 'side', '+x', (b1, YF, BASE), (b1, YB, TOP), DN_SHELL, end='r'),
           '+y': plane('back', 'back', '+y', (b0, YB, BASE), (b1, YB, TOP), DN_SHELL),
           '+z': plane('top', 'top', '+z', (b0, YF, TOP), (b1, YB, TOP), DN_SHELL * 0.8)}
    c = CH if lod == 0 else 0.0
    off = {'+y': (b1 - x1 - uvx, 0, 0), '+z': (b0 - x0 + uvx, 0, 0)}
    cbox(m, (x0, YF, BASE), (x1, YB, TOP), c, isl, custom=('-y',), uvoff=off)
    k0, k1 = (x0, YF + KICK_IN, 0.0), (x1, YB - KICK_IN, BASE)
    kb0, kb1 = (b0, YF + KICK_IN, 0.0), (b1, YB - KICK_IN, BASE)
    kis = {'-y': plane('kick_f', 'kick', '-y', kb0, kb1, DN_SHELL), '+y': plane('kick_b', 'kick', '+y', kb0, kb1, DN_SHELL),
           '-x': plane('kick_l', 'kick', '-x', kb0, kb1, DN_SHELL), '+x': plane('kick_r', 'kick', '+x', kb0, kb1, DN_SHELL)}
    cbox(m, k0, k1, 0.0, kis, uvoff={'-y': (b0 - x0 + uvx, 0, 0), '+y': (b1 - x1 - uvx, 0, 0)})
    # undersiden av overhenget foran og bak (ses når man ligger på gulvet)
    return c


def build_bank(name, letters, lod):
    n = len(letters)
    m = Mesh(name)
    c = shell(m, n, lod)
    for i, letter in enumerate(letters):
        u = unit_front(letter, c if i == 0 else 0.0, c if i == n - 1 else 0.0, c, lod)
        m.add(u, ((i - (n - 1) / 2) * W, 0, 0))
    m.ucx = [box_hull((-n * W / 2, YF, 0), (n * W / 2, YB, TOP))]
    return m


def build_hero_body(lod):
    m = Mesh('SM_CalicheLift_LockerHeroBody')
    c = shell(m, 1, lod)
    frame(m, HERO_FRONT, c, c, c)
    ins = ('in',)
    # åpningens kanter
    rv = {'l': plane('rv_l', 'enamel', '+x', (-OX, YF, OZ0), (-OX, IY0, OZ1), DN_IN), 'r': plane('rv_r', 'enamel', '-x', (OX, YF, OZ0), (OX, IY0, OZ1), DN_IN),
          't': plane('rv_t', 'enamel', '-z', (-OX, YF, OZ1), (OX, IY0, OZ1), DN_IN), 'b': plane('rv_b', 'enamel', '+z', (-OX, YF, OZ0), (OX, IY0, OZ0), DN_IN)}
    a, b = rect_pts(-OX, OX, OZ0, OZ1, YF), rect_pts(-OX, OX, OZ0, OZ1, IY0)
    for k in range(4):
        j = (k + 1) % 4
        m.face([a[k], a[j], b[j], b[k]], rv[side_name(a[k], a[j], -OX, OX, OZ0, OZ1)], hint=side_hint(a[k], a[j], -OX, OX, OZ0, OZ1, inward=True))
    # innsiden
    lo, hi = (-IX, IY0, IZ0), (IX, IY1, IZ1)
    inner = {'-x': plane('in_l', 'inside', '+x', lo, (-IX, IY1, IZ1), DN_IN, wall='l'), '+x': plane('in_r', 'inside', '-x', (IX, IY0, IZ0), hi, DN_IN, wall='r'),
             '+y': plane('in_back', 'inside', '-y', (-IX, IY1, IZ0), hi, DN_IN, wall='back'), '-z': plane('in_floor', 'inside', '+z', lo, (IX, IY1, IZ0), DN_IN, wall='floor'),
             '+z': plane('in_ceil', 'inside', '-z', (-IX, IY0, IZ1), hi, DN_IN, wall='ceil')}
    for f, isl in inner.items():
        ax = 'xyz'.index(f[1])
        b1, b2 = [q for q in range(3) if q != ax]
        pts = []
        for s1, s2 in ((0, 0), (1, 0), (1, 1), (0, 1)):
            p = [0, 0, 0]
            p[ax] = hi[ax] if f[0] == '+' else lo[ax]
            p[b1] = hi[b1] if s1 else lo[b1]
            p[b2] = hi[b2] if s2 else lo[b2]
            pts.append(tuple(p))
        m.face(pts, isl, hint=tuple(-q for q in NORMAL[f]))
    # karmens bakside (sees innenfra)
    fb = plane('frame_back', 'enamel', '+y', (-IX, IY0, IZ0), (IX, IY0, IZ1), DN_IN * 0.6)
    P = {'bl': (-IX, IY0, IZ0), 'br': (IX, IY0, IZ0), 'tl': (-IX, IY0, IZ1), 'tr': (IX, IY0, IZ1),
         'obl': (-OX, IY0, OZ0), 'obr': (OX, IY0, OZ0), 'otl': (-OX, IY0, OZ1), 'otr': (OX, IY0, OZ1)}
    m.face([P['bl'], P['obl'], P['otl'], P['tl']], fb, hint=(0, 1, 0))
    m.face([P['br'], P['obr'], P['otr'], P['tr']], fb, hint=(0, 1, 0))
    m.face([P['tl'], P['otl'], P['otr'], P['tr']], fb, hint=(0, 1, 0))
    # hylle, stang og kroker
    sh = {'+z': plane('shelf_top', 'inside', '+z', (-IX, SHELF_Y0, SHELF_Z1), (IX, IY1, SHELF_Z1), DN_IN, wall='shelf'),
          '-z': plane('shelf_bot', 'inside', '-z', (-IX, SHELF_Y0, SHELF_Z0), (IX, IY1, SHELF_Z0), DN_IN, wall='shelfbot'),
          '-y': plane('shelf_edge', 'enamel', '-y', (-IX, SHELF_Y0, SHELF_Z0), (IX, SHELF_Y0, SHELF_Z1), DN_IN)}
    cbox(m, (-IX, SHELF_Y0, SHELF_Z0), (IX, IY1, SHELF_Z1), 0.0, sh)
    if lod == 0:
        cyl(m, 'rod', 'zinc', (-IX, ROD_Y, ROD_Z), 'x', ROD_R, 2 * IX, 8, DN_IN, caps=(False, False))
        for sx, tag in ((-1, 'l'), (1, 'r')):
            x_w = sx * IX
            xa, xb = sorted((x_w, x_w - sx * 0.004))
            autobox(m, 'hook_%s_p' % tag, 'zinc', (xa, HOOK_Y - 0.012, HOOK_Z - 0.02), (xb, HOOK_Y + 0.012, HOOK_Z + 0.02), 0.0, DN_IN,
                    faces=('-y', '+y', '-z', '+z', '+x' if sx < 0 else '-x'))
            xa, xb = sorted((x_w - sx * 0.004, x_w - sx * 0.040))
            autobox(m, 'hook_%s_a' % tag, 'zinc', (xa, HOOK_Y - 0.004, HOOK_Z - 0.012), (xb, HOOK_Y + 0.004, HOOK_Z - 0.004), 0.0, DN_IN,
                    faces=('-y', '+y', '-z', '+z'))
            xa, xb = sorted((x_w - sx * 0.040, x_w - sx * 0.048))
            autobox(m, 'hook_%s_t' % tag, 'zinc', (xa, HOOK_Y - 0.004, HOOK_Z - 0.012), (xb, HOOK_Y + 0.004, HOOK_Z + 0.014), 0.0, DN_IN)
        hinges(m, HERO_FRONT)
    t = 0.02
    m.ucx = [box_hull((-W / 2, YF, 0), (W / 2, YB, OZ0)), box_hull((-W / 2, YF, OZ0), (-W / 2 + t, YB, TOP)), box_hull((W / 2 - t, YF, OZ0), (W / 2, YB, TOP)),
             box_hull((-W / 2 + t, YB - t, OZ0), (W / 2 - t, YB, TOP)), box_hull((-W / 2 + t, YF, TOP - t), (W / 2 - t, YB - t, TOP))]
    return m


def build_hero_door(lod):
    m = Mesh('door')
    door_front(m, HERO_FRONT, lod, 'hero')
    door_inside(m, lod)
    if lod == 0:
        small_parts(m, HERO_FRONT)
    m.ucx = [box_hull((DX0, YD, DZ0), (DX1, YD + DOOR_T, DZ1))]
    return m.moved((-HINGE_X, -HINGE_Y, 0.0), 'SM_CalicheLift_LockerHeroDoor')


def build_slope(name, n, lod, uvx=0.0):
    m = Mesh(name)
    b0, b1 = -1.5 * W, 1.5 * W
    x0, x1 = -n * W / 2, n * W / 2
    ln = math.hypot(D, SLOPE_RISE)
    va = (0, D / ln, SLOPE_RISE / ln)
    sl = ATLAS.get('slope', 'top', 3 * W, ln, DN_SHELL, (b0, YF, TOP), (1, 0, 0), va, slope=True)
    bk = plane('slope_back', 'back', '+y', (b0, YB, TOP), (b1, YB, TOP + SLOPE_RISE), DN_SHELL, slope=True)
    el = plane('slope_l', 'side', '-x', (b0, YF, TOP), (b0, YB, TOP + SLOPE_RISE), DN_SHELL, slope=True)
    er = plane('slope_r', 'side', '+x', (b1, YF, TOP), (b1, YB, TOP + SLOPE_RISE), DN_SHELL, slope=True)
    A, B, C, Dd, E, F = (x0, YF, TOP), (x1, YF, TOP), (x1, YB, TOP + SLOPE_RISE), (x0, YB, TOP + SLOPE_RISE), (x0, YB, TOP), (x1, YB, TOP)
    m.face([A, B, C, Dd], sl, hint=(0, -1, 2), uvoff=(b0 - x0 + uvx, 0, 0))
    m.face([E, F, C, Dd], bk, hint=(0, 1, 0), uvoff=(b1 - x1 - uvx, 0, 0))
    m.face([A, E, Dd], el, hint=(-1, 0, 0))
    m.face([B, F, C], er, hint=(1, 0, 0))
    m.ucx = [[(A[0], A[1], A[2] - 0.02), (B[0], B[1], B[2] - 0.02), C, Dd, (E[0], E[1], E[2] - 0.02), (F[0], F[1], F[2] - 0.02)]]
    m.meta['z_offset'] = TOP
    return m.moved((0, 0, -TOP), name)


def tube(m, isl, path, r, n):
    """Rør langs en bane i xz-planet (bøylen på hengelåsen)."""
    circ, acc, rings = 2 * math.pi * r, 0.0, []
    for i, p in enumerate(path):
        a, b = path[max(i - 1, 0)], path[min(i + 1, len(path) - 1)]
        t = unit(sub(b, a))
        side = cross(t, (0, 1, 0))
        if i:
            acc += math.sqrt(dot(sub(p, path[i - 1]), sub(p, path[i - 1])))
        ring = []
        for k in range(n + 1):
            ang = 2 * math.pi * k / n
            ring.append((add(p, (side[0] * r * math.cos(ang), r * math.sin(ang), side[2] * r * math.cos(ang))), (circ * (1 - k / n), acc), (side[0] * math.cos(ang), math.sin(ang), side[2] * math.cos(ang))))
        rings.append(ring)
    for i in range(len(rings) - 1):
        for k in range(n):
            a, b, c, d = rings[i][k], rings[i][k + 1], rings[i + 1][k + 1], rings[i + 1][k]
            m.face([a[0], b[0], c[0], d[0]], isl, hint=a[2], st=[a[1], b[1], c[1], d[1]], smooth=True)
    return acc


def build_padlock(lod):
    m = Mesh('SM_CalicheLift_LockerPadlock')
    rt, ra, leg = 0.0028, 0.011, 0.012
    zc = rt - ra
    path = [(-ra, 0, zc - leg - 0.004), (-ra, 0, zc)]
    seg = 6 if lod == 0 else 3
    for i in range(1, seg):
        ang = math.pi - math.pi * i / seg
        path.append((ra * math.cos(ang), 0, zc + ra * math.sin(ang)))
    path += [(ra, 0, zc), (ra, 0, zc - leg - 0.004)]
    ln = 2 * (leg + 0.004) + math.pi * ra
    isl = ATLAS.get('pad_shackle', 'chrome', 2 * math.pi * rt, ln + 0.002, DN_FRONT)
    tube(m, isl, path, rt, 6 if lod == 0 else 4)
    zt = zc - leg
    autobox(m, 'pad_body', 'brass', (-0.019, -0.008, zt - 0.028), (0.019, 0.008, zt), 0.002 if lod == 0 else 0.0, DN_FRONT)
    return m


def build_bench(lod):
    m = Mesh('SM_CalicheLift_LockerBench')
    z0, z1 = BENCH_H - SLAT_T, BENCH_H
    for i in range(3):
        yc = (i - 1) * (SLAT_W + SLAT_GAP)
        lo, hi = (-BENCH_L / 2, yc - SLAT_W / 2, z0), (BENCH_L / 2, yc + SLAT_W / 2, z1)
        isl = {'+z': plane('slat%d_top' % i, 'wood', '+z', lo, hi, DN_WOOD, part='top', i=i), '-z': plane('slat%d_bot' % i, 'wood', '-z', lo, hi, DN_WOOD * 0.5, part='bot', i=i),
               '-y': plane('slat%d_f' % i, 'wood', '-y', lo, hi, DN_WOOD, part='side', i=i), '+y': plane('slat%d_b' % i, 'wood', '+y', lo, hi, DN_WOOD, part='side', i=i + 3),
               '-x': plane('slat%d_l' % i, 'wood', '-x', lo, hi, DN_WOOD, part='end', i=i), '+x': plane('slat%d_r' % i, 'wood', '+x', lo, hi, DN_WOOD, part='end', i=i + 3)}
        cbox(m, lo, hi, SLAT_C if lod == 0 else 0.0, isl)
    n = 14 if lod == 0 else 8
    for sx, tag in ((-1, 'l'), (1, 'r')):
        x = sx * PED_X
        autobox(m, 'ped_%s_bar' % tag, 'pedestal', (x - 0.028, -0.142, z0 - 0.006), (x + 0.028, 0.142, z0), 0.0015 if lod == 0 else 0.0, DN_SMALL, faces=('-x', '+x', '-y', '+y', '-z'))
        cyl(m, 'ped_%s_top' % tag, 'pedestal', (x, 0, z0 - 0.012), 'z', 0.05, 0.006, n, DN_SMALL, caps=(True, False))
        cyl(m, 'ped_%s_tube' % tag, 'pedestal', (x, 0, PED_FLANGE_T), 'z', PED_R, z0 - 0.012 - PED_FLANGE_T, n, DN_SMALL, caps=(False, False), part='tube')
        cyl(m, 'ped_%s_foot' % tag, 'pedestal', (x, 0, 0), 'z', PED_FLANGE_R, PED_FLANGE_T, n, DN_SMALL, caps=(False, True), part='foot')
    m.ucx = [box_hull((-BENCH_L / 2, -BENCH_D / 2, z0 - 0.006), (BENCH_L / 2, BENCH_D / 2, z1)),
             box_hull((-PED_X - 0.07, -0.07, 0), (-PED_X + 0.07, 0.07, z0 - 0.006)), box_hull((PED_X - 0.07, -0.07, 0), (PED_X + 0.07, 0.07, z0 - 0.006))]
    return m


BANKS = {'SM_CalicheLift_Locker3A': ('A', 'B', 'C'), 'SM_CalicheLift_Locker3B': ('D', 'E', 'F'), 'SM_CalicheLift_Locker1': ('E',)}
HERO_FRONT = 'D'
_CACHE = None


def build_all():
    """name -> (LOD0, LOD1). Øyene pakkes til slutt, så UV er klare når data() kalles."""
    global _CACHE
    if _CACHE:
        return _CACHE
    out = {}
    for name, letters in BANKS.items():
        out[name] = tuple(build_bank(name, letters, lod) for lod in (0, 1))
    out['SM_CalicheLift_LockerHeroBody'] = (build_hero_body(0), build_hero_body(1))
    out['SM_CalicheLift_LockerHeroDoor'] = (build_hero_door(0), build_hero_door(1))
    out['SM_CalicheLift_LockerPadlock'] = (build_padlock(0), build_padlock(1))
    out['SM_CalicheLift_LockerSlopeTop3'] = (build_slope('SM_CalicheLift_LockerSlopeTop3', 3, 0), build_slope('SM_CalicheLift_LockerSlopeTop3', 3, 1))
    out['SM_CalicheLift_LockerSlopeTop1'] = (build_slope('SM_CalicheLift_LockerSlopeTop1', 1, 0), build_slope('SM_CalicheLift_LockerSlopeTop1', 1, 1))
    out['SM_CalicheLift_LockerBench'] = (build_bench(0), build_bench(1))
    ATLAS.pack()
    _CACHE = out
    return out


if __name__ == '__main__':
    meshes = build_all()
    print('skala %.2f, fyll %.3f, %d øyer' % (ATLAS.scale, ATLAS.fill(), len(ATLAS.isl)))
    tot = [0, 0]
    for name, (m0, m1) in meshes.items():
        d0, d1 = m0.data(), m1.data()
        lo, hi = m0.bounds()
        tot[0] += m0.tris()
        tot[1] += m1.tris()
        print('%-34s %5d %5d  speilet %d/%d  %s %s' % (name, m0.tris(), m1.tris(), d0[4], d1[4], [round(x, 4) for x in lo], [round(x, 4) for x in hi]))
    print('sum', tot)
    for n in ('front_A', 'side_l', 'back', 'in_l', 'slat0_top', 'door_in'):
        i = ATLAS.isl[n]
        print(n, i.px, '%.0f px/m' % (i.px[2] / i.w))
