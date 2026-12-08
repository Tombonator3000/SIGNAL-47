"""Dørfamilien til Caliche-stasjonen (MODEL-PLAN punkt 8, bølge 2, 8. des 2026): all geometri og alle UV-er fra tall.

Ren Python (ingen bpy, ingen numpy), slik at tre skript deler nøyaktig samme tall:
  build_doors.py  (Blender)  bygger mesh, eksporterer FBX, forhåndsviser og kontrollerer
  paint_doors.py  (venv)     maler kartene inn i rektanglene herfra
  make_config.py  (python3)  skriver Config/Props/caliche_lift/doors.json

Rom og akser
  Forfatterrom per mesh er (a, S, U): a langs bladet, S mot svingsiden (trekksiden), U opp fra gulvet.
  Innerdørenes blad bruker a = L, avstanden fra LÅSKANTEN mot hengselet: da ligger knott, slitasje og sparkeplate likt for alle
  bredder, og bladene deler ett flatefelt i atlaset (smalere dører bruker venstre del). Karmene bruker a = L', avstand fra
  låssidens nominelle åpningskant. Inngangsdøra bruker a = A fra hengselet.
  Blender: innerdør (x, y, z) = (A, -hand*S, U); inngangsdør (x, y, z) = (-S, -A, U), altså Toms egne stasjonsakser.
  UE etter import_recipe.import_mesh: (x, -y, z) * 100.
Alle flater har egne hjørner og egne normaler (vektet over fasene), så ingenting avhenger av glatting i Blender.
"""
import math

PPM_IN, PPM_OUT = 1024, 512
T_SLAB = 0.045          # synlig bladtykkelse; kodens kollisjonsboks er 0,061
BOX_T = 0.061           # S47MidnightBackrooms.cpp: Leaves[I]=Box(...,{.061,2.09,Width})
LEAF_H = 2.09
EDGE = 0.013            # kodens blad er D.Width-.026 bredt, sentrert i åpningen
HEAD = 2.103            # karmens overligger: fals på 2,093 (3 mm over bladet)
SLOT_GLASS_FRONT = 'M_GlassNight'               # S47StationWindow/S47StationSurfaces slår opp dette navnet
SLOT_GLASS_WIRE = 'M_CalicheLift_DoorWireGlass'

# ---------- inngangsdøra: Toms kilde (gas_station.py:236-296) i tall ----------
F1 = 5.4175
FLO = F1 + 0.028                    # butikkgulvet og trappetoppen
DZ0, DZ1 = 2066.65, 2067.75         # åpningen, 1,10 m
DY0, DY1 = F1 + 0.02, F1 + 2.22
FX = -17.0 + 0.025                  # stukkaturens ytterflate
HX = FX + 0.03 + 0.0225             # bladets midtplan = hengsellinja i town.json (-0.267 lokalt)
STATION_AT = (7983.3441, 3.94, 2064.9075)   # town.json gasStation/gasDoor "at"
F_OPEN_W = DZ1 - DZ0
F_OPEN_TOP = DY1 - FLO              # 2,192 over gulvet
F_LEAF = (0.005, F_OPEN_W - 0.005, 0.010, DY1 - 0.005 - FLO)   # A0, A1, U0, U1
F_FRAME_S = (-(FX + 0.10 - HX), -(FX - HX))                     # karmens dybde i S: -0,0475 .. +0,0525

# ---------- innerdørene: S47MidnightBackrooms.cpp Doors[] ----------
SHOP_FLOOR, BAY = 5.446, 6.158
REAR, STOCK_SOUTH = 7965.60, 2072.20
DOORS = [   # X, Z, Width, Floor, Hinge, Swing, name, AlongX
    (7970.61, 2067.72, 0.96, SHOP_FLOOR, 1, -1, 'washroom door', False),
    (7970.61, 2070.57, 0.96, SHOP_FLOOR, 1, -1, 'washroom door', False),
    (7973.01, 2075.81, 1.35, SHOP_FLOOR, -1, -1, 'stockroom door', False),
    (7973.01, 2067.48, 1.00, SHOP_FLOOR, -1, -1, 'restroom hall door', False),
    (REAR + 0.07, 2076.00, 1.50, SHOP_FLOOR, 1, -1, 'receiving door', False),
    (7973.01, 2084.48, 1.25, BAY, -1, -1, 'parts room door', False),
    (7966.63, STOCK_SOUTH, 0.86, SHOP_FLOOR, -1, 1, 'janitor door', True),
]
# én mesh per bredde; hver bredde har én hånd (hand +1: svinger mot lokal +Y i UE, åpner med +90 grader)
KINDS = {
    'Wood086': dict(fam='wood', W=0.86, hand=+1, deep=False, feat=('knob', 'louvre'), doors=[6]),
    'Wood096': dict(fam='wood', W=0.96, hand=-1, deep=False, feat=('knob', 'louvre'), doors=[0, 1]),
    'Wood100': dict(fam='wood', W=1.00, hand=+1, deep=True, feat=('knob', 'light', 'kick'), doors=[3]),
    'Wood135': dict(fam='wood', W=1.35, hand=+1, deep=True, feat=('knob', 'light', 'kick'), doors=[2]),
    'Steel125': dict(fam='steel', W=1.25, hand=+1, deep=True, feat=('lever', 'light', 'kick', 'hasp'), doors=[5]),
    'Steel150': dict(fam='steel', W=1.50, hand=-1, deep=False, feat=('exit', 'pull', 'kick', 'drip'), doors=[4]),
}
WMAX = {'wood': 1.35, 'steel': 1.50}
KNOB_L, KNOB_U = 0.087, 1.07        # kodens grep: Point(D.Width-.1, 1.07) = 0,087 fra bladets låskant
GRIP_HALF = 0.068                   # kodens grepboks er 0,136 dyp


# ---------- små vektorhjelpere ----------
def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def nrm(a):
    l = math.sqrt(dot(a, a))
    return (a[0] / l, a[1] / l, a[2] / l) if l > 1e-12 else (0.0, 0.0, 1.0)


def perp(d):
    """To enhetsvektorer vinkelrett på d, alltid samme valg."""
    ref = (0.0, 0.0, 1.0) if abs(d[2]) < 0.9 else (1.0, 0.0, 0.0)
    u = nrm(cross(ref, d))
    return u, cross(d, u)


def axis(i, s=1.0):
    v = [0.0, 0.0, 0.0]
    v[i] = s
    return tuple(v)


# ---------- atlas ----------
class Rect:
    def __init__(self, key, w, h, tag, ppm, frame, n, params):
        self.key, self.w, self.h, self.tag, self.ppm = key, w, h, tag, ppm
        self.frame, self.n, self.params = frame, n, params
        self.x = self.y = None
        self.rot = False

    def at(self, px, py):
        """Atlaspiksel for feltets egen piksel (px, py). Et rotert felt ligger som numpy.rot90(felt, 1)."""
        if self.rot:
            return self.x + py, self.y + (self.w - px)
        return self.x + px, self.y + py

    def uv(self, px, py):
        ax, ay = self.at(px, py)
        return ax / self.atlas.size[0], 1.0 - ay / self.atlas.size[1]


class Atlas:
    GUT = 8      # luft mellom felt; maleren fyller 4 px utenfor hvert felt

    def __init__(self, name, sizes):
        self.name, self.sizes, self.rects, self.size = name, sizes, {}, None

    def rect(self, key, w_m, h_m, ppm, tag, frame=None, n=None, params=None):
        w, h = max(4, int(math.ceil(w_m * ppm))), max(4, int(math.ceil(h_m * ppm)))
        r = self.rects.get(key)
        if r is None:
            r = self.rects[key] = Rect(key, w, h, tag, ppm, frame, n, dict(params or {}))
        else:
            assert r.w >= w and r.h >= h and r.tag == tag and r.ppm == ppm, ('felt delt med ulike mål', key, (r.w, r.h), (w, h))
        return r

    def pack(self):
        """MaxRects (beste korte side), med 90 graders rotasjon der det hjelper. Samme rekkefølge hver gang."""
        G = self.GUT
        order = sorted(self.rects.values(), key=lambda r: (-max(r.w, r.h), -min(r.w, r.h), r.key))
        for size in self.sizes:
            W, H = size
            free = [(G // 2, G // 2, W - G // 2, H - G // 2)]
            ok = True
            for r in order:
                best = None
                for rot in (False, True):
                    w, h = (r.h, r.w) if rot else (r.w, r.h)
                    w, h = w + G, h + G
                    for (x, y, fw, fh) in free:
                        if w <= fw and h <= fh:
                            score = (min(fw - w, fh - h), y, x, rot)
                            if best is None or score < best[0]:
                                best = (score, x, y, w, h, rot)
                if best is None:
                    ok = False
                    break
                _, x, y, w, h, rot = best
                r.x, r.y, r.rot = x + G // 2, y + G // 2, rot
                nxt = []
                for (fx, fy, fw, fh) in free:
                    if x >= fx + fw or x + w <= fx or y >= fy + fh or y + h <= fy:
                        nxt.append((fx, fy, fw, fh))
                        continue
                    if x > fx:
                        nxt.append((fx, fy, x - fx, fh))
                    if x + w < fx + fw:
                        nxt.append((x + w, fy, fx + fw - x - w, fh))
                    if y > fy:
                        nxt.append((fx, fy, fw, y - fy))
                    if y + h < fy + fh:
                        nxt.append((fx, y + h, fw, fy + fh - y - h))
                free = [a for a in nxt if not any(a != b and b[0] <= a[0] and b[1] <= a[1] and b[0] + b[2] >= a[0] + a[2] and b[1] + b[3] >= a[1] + a[3] for b in nxt)]
                free = sorted(set(free))
            if ok:
                self.size = size
                self.used = sum(r.w * r.h for r in order) / float(W * H)
                return
        raise AssertionError('atlas %s får ikke plass i %s' % (self.name, self.sizes))


# ---------- mesh ----------
class Mesh:
    """Flater i forfatterrom; M (3 rader) og T gir Blender-koordinater."""

    def __init__(self, name, atlas, M, T, lod=0, slot=None):
        self.name, self.atlas, self.M, self.T, self.lod = name, atlas, M, T, lod
        self.slot = slot
        self.faces = []
        self.stack = [((0.0, 0.0, 0.0), axis(0), axis(1), axis(2))]
        self.ucx = []

    # lokalt delrom (for skråstilte bokser)
    def push(self, o, ax, ay, az):
        self.stack.append((self.pt(o), self.vec(ax), self.vec(ay), self.vec(az)))

    def pop(self):
        self.stack.pop()

    def pt(self, p):
        o, ax, ay, az = self.stack[-1]
        return add(o, add(mul(ax, p[0]), add(mul(ay, p[1]), mul(az, p[2]))))

    def vec(self, v):
        _, ax, ay, az = self.stack[-1]
        return add(mul(ax, v[0]), add(mul(ay, v[1]), mul(az, v[2])))

    def frame(self, o, dx, dy):
        return (self.pt(o), self.vec(dx), self.vec(dy))

    def face(self, pts, nrms, rect, pxs, slot=None):
        self.faces.append(([self.pt(p) for p in pts], [nrm(self.vec(n)) for n in nrms], rect, list(pxs), slot or self.slot))

    def to_blender(self, p):
        return tuple(dot(self.M[i], p) + self.T[i] for i in range(3))

    def dir_blender(self, v):
        return tuple(dot(self.M[i], v) for i in range(3))

    def from_blender_dir(self, v):      # M er ortonormal: invers = transponert
        return tuple(self.M[0][i] * v[0] + self.M[1][i] * v[1] + self.M[2][i] * v[2] for i in range(3))

    def data(self):
        """(verts, faces[idx], loop_normals, loop_uvs, face_slots) i Blender-rom, vinding rettet etter normalene."""
        V, F, N, UV, S = [], [], [], [], []
        for pts, nrms, rect, pxs, slot in self.faces:
            P = [self.to_blender(p) for p in pts]
            Nb = [self.dir_blender(n) for n in nrms]
            g = cross(sub(P[1], P[0]), sub(P[2], P[0]))
            if len(P) > 3:
                g = add(g, cross(sub(P[2], P[0]), sub(P[3], P[0])))
            avg = (sum(n[0] for n in Nb), sum(n[1] for n in Nb), sum(n[2] for n in Nb))
            uv = [rect.uv(px, py) for px, py in pxs]
            if dot(g, avg) < 0:
                P, Nb, uv = P[::-1], Nb[::-1], uv[::-1]
            base = len(V)
            V += P
            F.append(list(range(base, base + len(P))))
            N += Nb
            UV += uv
            S.append(slot)
        return V, F, N, UV, S

    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)

    def bounds(self):
        P = [self.to_blender(p) for f in self.faces for p in f[0]]
        return [min(p[i] for p in P) for i in range(3)], [max(p[i] for p in P) for i in range(3)]


def _rect(m, key, w_m, h_m, ppm, tag, frame, n, params, atlas=None):
    a = atlas or m.atlas
    r = a.rect(key, w_m, h_m, ppm, tag, frame, n, params)
    r.atlas = a
    return r


# ---------- primitiver ----------
FACES = ('+0', '-0', '+1', '-1', '+2', '-2')


def box(m, key, lo, hi, tag, ch=0.0, skip=(), ppm=PPM_IN, ppmf=None, tags=None, rk=None, rkf=None, rmax=None, holes=None,
        prio=(1, 0, 2), params=None, slot=None, keep=False):
    """Akseparallell boks med faser (ch) mot alle naboflater som ikke er hoppet over. Hver flate får sitt felt; fasene og
    hjørnetrekantene ligger i kantstripa til eierflata (prio), så kantslitasjen i kartet treffer fasene."""
    if m.lod and not keep:
        ch = 0.0
    ppmf, tags, rkf, rmax, holes = ppmf or {}, tags or {}, rkf or {}, rmax or {}, holes or {}
    present = [f for f in FACES if f not in skip]
    b = {'+': hi, '-': lo}

    def tang(f):
        n = int(f[1])
        return (0, 1) if n == 2 else ((1 - n), 2)

    def fppm(f):
        return ppmf.get(f, ppm)

    def pix(f, p):
        t1, t2 = tang(f)
        q = fppm(f)
        return ((p[t1] - lo[t1]) * q, (hi[2] - p[2]) * q if t2 == 2 else (p[t2] - lo[t2]) * q)

    rects = {}
    for f in present:
        n, sg = int(f[1]), (1.0 if f[0] == '+' else -1.0)
        t1, t2 = tang(f)
        w_m, h_m = rmax.get(f, (hi[t1] - lo[t1], hi[t2] - lo[t2]))
        o = [0.0, 0.0, 0.0]
        o[n], o[t1], o[t2] = b[f[0]][n], lo[t1], (hi[t2] if t2 == 2 else lo[t2])
        q = fppm(f)
        fr = m.frame(tuple(o), axis(t1, 1.0 / q), axis(t2, (-1.0 if t2 == 2 else 1.0) / q))
        p2 = dict(params or {})
        p2['face'] = f
        rects[f] = _rect(m, rkf.get(f, (rk or key) + f), w_m, h_m, q, tags.get(f, tag), fr, nrm(m.vec(axis(n, sg))), p2)

    def owner(fs):
        return min(fs, key=lambda f: prio.index(int(f[1])))

    def inset(f, ax_, side):   # hvor mye flata f trekkes inn mot naboflata side+ax_
        return ch if (side + str(ax_)) in present else 0.0

    for f in present:
        n, sg = int(f[1]), (1.0 if f[0] == '+' else -1.0)
        t1, t2 = tang(f)
        a0, a1 = lo[t1] + inset(f, t1, '-'), hi[t1] - inset(f, t1, '+')
        b0, b1 = lo[t2] + inset(f, t2, '-'), hi[t2] - inset(f, t2, '+')

        def P(a, c):
            p = [0.0, 0.0, 0.0]
            p[n], p[t1], p[t2] = b[f[0]][n], a, c
            return tuple(p)
        nv = axis(n, sg)
        cells = [(a0, a1, b0, b1)]
        if f in holes:
            h0, h1, g0, g1 = holes[f]
            cells = [(a0, a1, b0, g0), (a0, a1, g1, b1), (a0, h0, g0, g1), (h1, a1, g0, g1)]
        for (x0, x1, y0, y1) in cells:
            pts = [P(x0, y0), P(x1, y0), P(x1, y1), P(x0, y1)]
            m.face(pts, [nv] * 4, rects[f], [pix(f, p) for p in pts], slot)
    if ch > 0:
        for i, f in enumerate(present):
            for g in present[i + 1:]:
                nf, ng = int(f[1]), int(g[1])
                if nf == ng:
                    continue
                e = 3 - nf - ng
                sf, sg_ = (1.0 if f[0] == '+' else -1.0), (1.0 if g[0] == '+' else -1.0)
                e0, e1 = lo[e] + inset(f, e, '-'), hi[e] - inset(f, e, '+')

                def Q(on_f, ee):
                    p = [0.0, 0.0, 0.0]
                    p[e] = ee
                    p[nf] = b[f[0]][nf] - (0.0 if on_f else sf * ch)
                    p[ng] = b[g[0]][ng] - (sg_ * ch if on_f else 0.0)
                    return tuple(p)
                pts = [Q(True, e0), Q(True, e1), Q(False, e1), Q(False, e0)]
                ow = owner((f, g))
                m.face(pts, [axis(nf, sf), axis(nf, sf), axis(ng, sg_), axis(ng, sg_)], rects[ow], [pix(ow, p) for p in pts], slot)
        for s0 in '+-':
            for s1 in '+-':
                for s2 in '+-':
                    fs = (s0 + '0', s1 + '1', s2 + '2')
                    if any(f not in present for f in fs):
                        continue
                    pts, ns = [], []
                    for f in fs:
                        p = [b[fs[k][0]][k] - (1.0 if fs[k][0] == '+' else -1.0) * ch for k in range(3)]
                        p[int(f[1])] = b[f[0]][int(f[1])]
                        pts.append(tuple(p))
                        ns.append(axis(int(f[1]), 1.0 if f[0] == '+' else -1.0))
                    ow = owner(fs)
                    m.face(pts, ns, rects[ow], [pix(ow, p) for p in pts], slot)
    return rects


def _segs(m, seg):
    return max(6, int(seg * 0.6 + 0.5)) if m.lod else seg


def cyl(m, key, p0, p1, r, seg, tag, caps=(True, True), ppm=PPM_IN, params=None, rk=None):
    seg = _segs(m, seg)
    d = nrm(sub(p1, p0))
    u, v = perp(d)
    L = math.sqrt(dot(sub(p1, p0), sub(p1, p0)))
    w_m = 2 * math.pi * r
    rs = _rect(m, (rk or key) + 's', w_m, L, ppm, tag, m.frame(p1, (0, 0, 0), mul(d, -1.0 / ppm)), None, dict(params or {}, round=1))
    ring = [add(mul(u, math.cos(2 * math.pi * i / seg)), mul(v, math.sin(2 * math.pi * i / seg))) for i in range(seg + 1)]
    for i in range(seg):
        n0, n1 = ring[i], ring[i + 1]
        pts = [add(p0, mul(n0, r)), add(p0, mul(n1, r)), add(p1, mul(n1, r)), add(p1, mul(n0, r))]
        x0, x1 = i / seg * w_m * ppm, (i + 1) / seg * w_m * ppm
        m.face(pts, [n0, n1, n1, n0], rs, [(x0, L * ppm), (x1, L * ppm), (x1, 0), (x0, 0)])
    for end, (c, sg) in enumerate(((p0, -1.0), (p1, 1.0))):
        if not caps[end]:
            continue
        rc = _rect(m, (rk or key) + 'c%d' % end, 2 * r, 2 * r, ppm, tag, m.frame(sub(c, add(mul(u, r), mul(v, r))), mul(u, 1.0 / ppm), mul(v, 1.0 / ppm)), nrm(m.vec(mul(d, sg))), dict(params or {}, cap=1))
        nv = mul(d, sg)
        for i in range(seg):
            pts = [c, add(c, mul(ring[i], r)), add(c, mul(ring[i + 1], r))]
            px = [(r * ppm, r * ppm)] + [((1 + dot(k, u)) * r * ppm, (1 + dot(k, v)) * r * ppm) for k in (ring[i], ring[i + 1])]
            m.face(pts, [nv] * 3, rc, px)


def lathe(m, key, o, d, prof, seg, tag, ppm=PPM_IN, params=None, rk=None):
    """Dreid form rundt d fra o; prof = [(t, r)], t langs aksen. Glatt rundt, og glatt langs profilen under 40 grader."""
    seg = _segs(m, seg)
    u, v = perp(d)
    rmax = max(r for _, r in prof)
    sn, s = [], [0.0]
    for (t0, r0), (t1, r1) in zip(prof, prof[1:]):
        l = math.hypot(t1 - t0, r1 - r0)
        sn.append((-(r1 - r0) / l, (t1 - t0) / l))        # (aksedel, radialdel)
        s.append(s[-1] + l)
    w_m = 2 * math.pi * rmax
    rs = _rect(m, rk or key, w_m, s[-1], ppm, tag, m.frame(o, (0, 0, 0), mul(d, 1.0 / ppm)), None, dict(params or {}, round=1, lathe=1))
    ang = [2 * math.pi * i / seg for i in range(seg + 1)]
    rad = [add(mul(u, math.cos(a)), mul(v, math.sin(a))) for a in ang]

    def smooth(j, end):     # normalen i profilpunktet ved start (0) eller slutt (1) av segment j
        k = j - 1 if end == 0 else j + 1
        if 0 <= k < len(sn) and sn[j][0] * sn[k][0] + sn[j][1] * sn[k][1] > 0.766:
            a = (sn[j][0] + sn[k][0], sn[j][1] + sn[k][1])
            l = math.hypot(*a)
            return (a[0] / l, a[1] / l)
        return sn[j]
    for j in range(len(prof) - 1):
        (t0, r0), (t1, r1) = prof[j], prof[j + 1]
        na, nb = smooth(j, 0), smooth(j, 1)
        for i in range(seg):
            def P(t, r, k): return add(o, add(mul(d, t), mul(rad[k], r)))
            def N(n2, k): return add(mul(d, n2[0]), mul(rad[k], n2[1]))
            x0, x1 = i / seg * w_m * ppm, (i + 1) / seg * w_m * ppm
            quad = [(P(t0, r0, i), N(na, i), (x0, s[j] * ppm)), (P(t0, r0, i + 1), N(na, i + 1), (x1, s[j] * ppm)),
                    (P(t1, r1, i + 1), N(nb, i + 1), (x1, s[j + 1] * ppm)), (P(t1, r1, i), N(nb, i), (x0, s[j + 1] * ppm))]
            if r0 < 1e-9:
                quad = [quad[0], quad[2], quad[3]]
            elif r1 < 1e-9:
                quad = quad[:3]
            m.face([q[0] for q in quad], [q[1] for q in quad], rs, [q[2] for q in quad])


def round_path(pts, radius, n):
    """Runder hjørnene i en polylinje med n delstykker per bue."""
    out = [pts[0]]
    for a, b, c in zip(pts, pts[1:], pts[2:]):
        d0, d1 = nrm(sub(b, a)), nrm(sub(c, b))
        p0, p1 = sub(b, mul(d0, radius)), add(b, mul(d1, radius))
        for k in range(n + 1):
            t = k / n
            # kvadratisk Bézier gjennom hjørnet: nær nok en sirkelbue for 90 grader
            q = add(mul(p0, (1 - t) ** 2), add(mul(b, 2 * t * (1 - t) * 0.83 + 0.0), mul(p1, t ** 2)))
            q = add(q, mul(add(p0, p1), t * (1 - t) * 0.17))
            out.append(q)
    out.append(pts[-1])
    return out


def tube(m, key, path, r, seg, tag, ppm=PPM_IN, params=None, caps=(False, False)):
    seg = _segs(m, seg)
    n = len(path)
    tans = []
    for i in range(n):
        a = nrm(sub(path[i], path[i - 1])) if i > 0 else None
        b = nrm(sub(path[i + 1], path[i])) if i < n - 1 else None
        tans.append(a if b is None else b if a is None else nrm(add(a, b)))
    u, _ = perp(tans[0])
    rings, s = [], [0.0]
    for i in range(n):
        t = tans[i]
        u = nrm(sub(u, mul(t, dot(u, t))))
        v = cross(t, u)
        rings.append([add(mul(u, math.cos(2 * math.pi * k / seg)), mul(v, math.sin(2 * math.pi * k / seg))) for k in range(seg + 1)])
        if i:
            s.append(s[-1] + math.sqrt(dot(sub(path[i], path[i - 1]), sub(path[i], path[i - 1]))))
    w_m = 2 * math.pi * r
    rs = _rect(m, key, w_m, s[-1], ppm, tag, m.frame(path[0], (0, 0, 0), mul(nrm(sub(path[-1], path[0])) if dot(sub(path[-1], path[0]), sub(path[-1], path[0])) > 1e-9 else (0, 0, 1), 1.0 / ppm)), None, dict(params or {}, round=1, length=s[-1]))
    for i in range(n - 1):
        for k in range(seg):
            pts = [add(path[i], mul(rings[i][k], r)), add(path[i], mul(rings[i][k + 1], r)), add(path[i + 1], mul(rings[i + 1][k + 1], r)), add(path[i + 1], mul(rings[i + 1][k], r))]
            x0, x1 = k / seg * w_m * ppm, (k + 1) / seg * w_m * ppm
            m.face(pts, [rings[i][k], rings[i][k + 1], rings[i + 1][k + 1], rings[i + 1][k]], rs, [(x0, s[i] * ppm), (x1, s[i] * ppm), (x1, s[i + 1] * ppm), (x0, s[i + 1] * ppm)])
    for end, i in enumerate((0, n - 1)):
        if caps[end]:
            c, sg = path[i], (-1.0 if end == 0 else 1.0)
            rc = _rect(m, key + 'c%d' % end, 2 * r, 2 * r, ppm, tag, None, None, dict(params or {}, cap=1))
            for k in range(seg):
                m.face([c, add(c, mul(rings[i][k], r)), add(c, mul(rings[i][k + 1], r))], [mul(tans[i], sg)] * 3, rc,
                       [(r * ppm, r * ppm), ((1 + math.cos(2 * math.pi * k / seg)) * r * ppm, (1 + math.sin(2 * math.pi * k / seg)) * r * ppm),
                        ((1 + math.cos(2 * math.pi * (k + 1) / seg)) * r * ppm, (1 + math.sin(2 * math.pi * (k + 1) / seg)) * r * ppm)])


def prism(m, key, prof, o3, ep, eq, ek, k0, k1, tag, m0=0.0, m1=0.0, ppm=PPM_IN, rk=None, rlen=None, kref=None, top=True, params=None, slots=None):
    """Profil [(p, q, synlig)] trukket langs ek. Massen ligger til VENSTRE for gangretningen i (p, q); normalen er (dq, -dp).
    Endene skjæres på gjæring: k = k0 + m0*p og k1 + m1*p. Feltet er profilen brettet ut (x) ganger lengden (y)."""
    seg = [math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(prof, prof[1:])]
    s0 = [0.0]
    for l in seg[:-1]:
        s0.append(s0[-1] + l)
    if slots is not None:       # en smalere profil lagt i en bredere profils felt, stykke for stykke: (starter, total)
        s0 = list(slots[0])
        assert len(s0) == len(seg) and all(s0[i] >= -1e-9 and s0[i] + seg[i] <= (s0[i + 1] if i + 1 < len(seg) else slots[1]) + 1e-9 for i in range(len(seg))), key
    total = slots[1] if slots is not None else s0[-1] + seg[-1]
    ks = [k0 + m0 * p[0] for p in prof] + [k1 + m1 * p[0] for p in prof]
    kmin, kmax = min(ks), max(ks)
    if kref is None:
        kref = kmax if top else kmin
    length = rlen if rlen is not None else kmax - kmin
    corners = [round(x, 5) for x in s0] + [round(total, 5)]
    fr = m.frame(add(o3, mul(ek, kref)), (0, 0, 0), mul(ek, (-1.0 if top else 1.0) / ppm))
    rs = _rect(m, rk or key, total, length, ppm, tag, fr, None, dict(dict(prism=1, corners=corners), **dict(params or {}, seglen=[round(x, 5) for x in seg], prof=[(p[0], p[1]) for p in prof], top=top, kref=kref)))
    for i in range(len(prof) - 1):
        a, b = prof[i], prof[i + 1]
        if len(a) > 2 and not a[2]:
            continue
        l = math.hypot(b[0] - a[0], b[1] - a[1])
        n3 = add(mul(ep, (b[1] - a[1]) / l), mul(eq, -(b[0] - a[0]) / l))
        pts, px = [], []
        for (pp, kk, ss) in ((a, k0 + m0 * a[0], s0[i]), (b, k0 + m0 * b[0], s0[i] + l), (b, k1 + m1 * b[0], s0[i] + l), (a, k1 + m1 * a[0], s0[i])):
            pts.append(add(o3, add(mul(ep, pp[0]), add(mul(eq, pp[1]), mul(ek, kk)))))
            px.append((ss * ppm, ((kref - kk) if top else (kk - kref)) * ppm))
        m.face(pts, [n3] * 4, rs, px)
    return rs


def decal(m, key, c, side, w, h, tag, ppm=PPM_IN, slot=None, atlas=None, params=None, full=False):
    """Lesbart rektangel (tekst rett vei sett forfra) med normal side*S. Høyre for betrakteren regnes i Blender-rom."""
    n = axis(1, float(side))
    right = m.from_blender_dir(cross((0.0, 0.0, 1.0), m.dir_blender(n)))
    up = axis(2)
    r = _rect(m, key, w, h, ppm, tag, m.frame(add(c, add(mul(right, -w / 2), mul(up, h / 2))), mul(right, 1.0 / ppm), mul(up, -1.0 / ppm)), n, params, atlas)
    W, H = (r.w, r.h) if full else (w * ppm, h * ppm)
    pts = [add(c, add(mul(right, sx * w / 2), mul(up, sy * h / 2))) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    m.face(pts, [n] * 4, r, [(0, H), (W, H), (W, 0), (0, 0)], slot)
    return r


def ring_frame(m, key, l0, l1, u0, u1, face_s, side, prof, tag, rk=None, ppm=PPM_IN, params=None):
    """Fire gjærede lister rundt et rektangel i bladets plan; prof = (o' inn fra ytterkanten, h over flata)."""
    eq = axis(1, float(side))
    for name, o3, ep, ek, k0, k1 in (
            ('l', (l0, face_s, 0), axis(0), axis(2), u0, u1),
            ('r', (l1, face_s, 0), axis(0, -1.0), axis(2), u0, u1),
            ('b', (0, face_s, u0), axis(2), axis(0), l0, l1),
            ('t', (0, face_s, u1), axis(2, -1.0), axis(0), l0, l1)):
        prism(m, key + name, prof, o3, ep, eq, ek, k0, k1, tag, m0=1.0, m1=-1.0, ppm=ppm, rk=(rk + name) if rk else None, params=params)


# ---------- inngangsdøra ----------
def M_front():
    return ((0.0, -1.0, 0.0), (-1.0, 0.0, 0.0), (0.0, 0.0, 1.0)), (0.0, 0.0, 0.0)


BEAD_IN = [(0.0, 0.003, 1), (0.012, 0.003, 1), (0.012, 0.007, 1), (0.004, 0.0225, 1), (-0.0015, 0.0225, 1)]       # mot +S (massen til venstre)
BEAD_OUT = [(-0.0015, -0.0225, 1), (0.004, -0.0225, 1), (0.012, -0.007, 1), (0.012, -0.003, 1), (0.0, -0.003, 1)]  # mot -S
FRONT_PROF = [(0.0, 0.0525, 1), (0.0, -0.0245, 1), (-0.013, -0.0245, 1), (-0.013, -0.0460, 1), (-0.0115, -0.0475, 1), (0.0495, -0.0475, 1),
              (0.051, -0.0460, 1), (0.051, -0.0075, 1), (0.095, -0.0075, 1), (0.095, 0.0525, 1)]
LITES = ((0.075, 1.025, 0.265, 0.992), (0.075, 1.025, 1.072, 2.097))
DECALS = [  # navn, A, U, bredde, høyde, forside (tagg, vender mot S-fortegn), bakside
    ('flyer', 0.37, 1.442, 0.216, 0.279, ('stk:flyer', -1), ('stk:back_paper', +1)),
    ('card', 0.79, 1.612, 0.22, 0.09, ('stk:closed', -1), ('stk:open', +1)),
    ('hours', 0.60, 1.852, 0.36, 0.055, ('stk:hours', -1), ('stk:back_black', +1)),
    ('charge', 0.955, 1.26, 0.09, 0.058, ('stk:charge', -1), ('stk:back_white', +1)),
    ('chex', 0.955, 1.19, 0.09, 0.058, ('stk:chex', -1), ('stk:back_white', +1)),
    ('noshirt', 0.26, 1.17, 0.20, 0.10, ('stk:noshirt', -1), ('stk:back_white', +1)),
    ('thanks', 0.55, 1.985, 0.30, 0.07, ('stk:back_white', -1), ('stk:thanks', +1)),
]


def front_leaf(atlas, lod=0):
    M, T = M_front()
    m = Mesh('SM_CalicheLift_DoorFrontLeaf', atlas, M, T, lod, 'M_CalicheLift_DoorFront')
    A0, A1, U0, U1 = F_LEAF
    h = T_SLAB / 2
    ext = {'-1': PPM_OUT}
    P = dict(part='front')
    box(m, 'fl_stileh', (A0, -h, U0), (0.075, h, U1), 'alu', ch=0.0015, skip=('-2',), ppmf=ext, params=P)
    box(m, 'fl_stilel', (1.025, -h, U0), (A1, h, U1), 'alu', ch=0.0015, skip=('-2',), ppmf=ext, params=dict(P, latch=1))
    box(m, 'fl_top', (0.0735, -h, 2.097), (1.0265, h, U1), 'alu', ch=0.0015, skip=('+0', '-0'), ppmf=ext, params=P)
    box(m, 'fl_bot', (0.0735, -h, U0), (1.0265, h, 0.265), 'alu', ch=0.0015, skip=('+0', '-0', '-2'), ppmf=ext, params=dict(P, bottom=1))
    box(m, 'fl_mid', (0.0735, -h, 0.992), (1.0265, h, 1.072), 'alu', ch=0.0015, skip=('+0', '-0'), ppmf=ext, params=P)
    dummy = _rect(m, 'glass_dummy', 0.008, 0.008, PPM_IN, 'none', None, None, None)
    for i, (a0, a1, u0, u1) in enumerate(LITES):
        for side in (1, -1):
            s = 0.003 * side
            pts = [(a0, s, u0), (a1, s, u0), (a1, s, u1), (a0, s, u1)]
            m.face(pts, [axis(1, float(side))] * 4, dummy, [(1, 1), (7, 1), (7, 7), (1, 7)], SLOT_GLASS_FRONT)
        if True:
            for side, prof, q in ((1, BEAD_IN, PPM_IN), (-1, BEAD_OUT, PPM_OUT)):
                for name, o3, ep, ek, k0, k1 in (('l', (a0, 0, 0), axis(0), axis(2), u0, u1), ('r', (a1, 0, 0), axis(0, -1.0), axis(2), u0, u1),
                                                 ('b', (0, 0, u0), axis(2), axis(0), a0, a1), ('t', (0, 0, u1), axis(2, -1.0), axis(0), a0, a1)):
                    prism(m, 'fl_bead%d%s%s' % (i, 'i' if side > 0 else 'o', name), prof, o3, ep, axis(1), ek, k0, k1, 'alu_bead', m0=1.0, m1=-1.0, ppm=q,
                          params=dict(P, gasket=(0.0, 0.016) if side > 0 else (0.02294, 0.03894)))
    # skyvebøylen ute: fra stolpe til stolpe, bøyd inn mot bladet i begge ender
    arc = 2 if lod else 4
    bar = round_path([(0.040, -h, 1.032), (0.040, -0.0775, 1.032), (1.060, -0.0775, 1.032), (1.060, -h, 1.032)], 0.030, arc)
    tube(m, 'fl_pushbar', bar, 0.014, 16, 'chrome_bar', ppm=PPM_OUT, params=dict(P, polish=0.66))
    for i, a in enumerate((0.040, 1.060)):
        lathe(m, 'fl_pushrose%d' % i, (a, -h, 1.032), axis(1, -1.0), [(0.0, 0.024), (0.003, 0.024), (0.006, 0.019), (0.006, 0.0138)], 14, 'chrome', ppm=PPM_OUT, params=P)
    # trekkhåndtaket inne: klaring 85 mm bak grepet, så butikkens pakkelekt (5 x 116 x 7 cm på 0,97-1,04) går gjennom
    grip = round_path([(1.060, h, 0.90), (1.060, 0.1185, 0.90), (1.060, 0.1185, 1.20), (1.060, h, 1.20)], 0.032, arc)
    tube(m, 'fl_pull', grip, 0.011, 14, 'chrome_pull', params=dict(P, polish=0.5))
    for i, u in enumerate((0.90, 1.20)):
        lathe(m, 'fl_pullrose%d' % i, (1.060, h, u), axis(1), [(0.0, 0.021), (0.003, 0.021), (0.006, 0.016), (0.006, 0.0108)], 12, 'chrome', params=P)
    for side, q in ((1, PPM_IN), (-1, PPM_OUT)):
        lathe(m, 'fl_lock%d' % (side > 0), (1.060, h * side, 0.80), axis(1, float(side)), [(0.0, 0.0165), (0.004, 0.0165), (0.007, 0.0135), (0.007, 0.0)], 12, 'brass_cyl', ppm=q, params=P)
    # dørlukkeren på skyvesiden (ute), parallellarm: huset og armen følger bladet, festet sitter i karmen
    box(m, 'fl_closer', (0.11, -0.0725, 2.100), (0.34, -h, 2.164), 'closer', ch=0.004, skip=('+1',), ppm=PPM_OUT, params=P)
    cyl(m, 'fl_spindle', (0.165, -0.050, 2.164), (0.165, -0.050, 2.1665), 0.012, 10, 'closer_arm', caps=(False, True), ppm=PPM_OUT, params=P)
    for name, (a0, s0), (a1, s1), u0 in (('fl_arm1', (0.165, -0.050), (0.500, -0.058), 2.1665), ('fl_arm2', (0.500, -0.058), (0.300, -0.036), 2.1715)):
        d = nrm((a1 - a0, s1 - s0, 0.0))
        L = math.hypot(a1 - a0, s1 - s0)
        m.push((a0, s0, u0), d, cross((0, 0, 1), d), (0, 0, 1))
        box(m, name, (-0.012, -0.011, 0.0), (L + 0.012, 0.011, 0.005), 'closer_arm', ch=0.001, ppm=PPM_OUT, params=P)
        m.pop()
    # sparkeplata og børstelista ute
    box(m, 'fl_kick', (0.022, -h - 0.0015, 0.032), (1.078, -h, 0.252), 'kick_ss', skip=('+1',), ppm=PPM_OUT, params=dict(P, plate=1))
    box(m, 'fl_sweep', (0.008, -h - 0.006, 0.004), (1.092, -h, 0.028), 'sweep', skip=('+1',), ppm=PPM_OUT, params=P)
    # merker: PUSH ute og PULL inne på låsstolpen, og lappene innenfor glasset
    decal(m, 'fl_push', (1.060, -h - 0.0004, 1.20), -1, 0.056, 0.024, 'stk:push', ppm=PPM_IN)
    decal(m, 'fl_pulltxt', (1.060, h + 0.0004, 1.32), +1, 0.056, 0.024, 'stk:pull', ppm=PPM_IN)
    for name, a, u, w, hh, (t0, s0), (t1, s1) in DECALS:
        decal(m, 'fl_d_%s_f' % name, (a, 0.0034 if s0 < 0 else 0.0035, u), s0, w, hh, t0, params=dict(name=name))
        decal(m, 'fl_d_%s_b' % name, (a, 0.0034 if s1 < 0 else 0.0035, u), s1, w, hh, t1, params=dict(name=name))
    m.ucx = [((A0, -h, U0), (A1, h, U1))]
    return m


def front_frame(atlas, lod=0):
    M, T = M_front()
    m = Mesh('SM_CalicheLift_DoorFrontFrame', atlas, M, T, lod, 'M_CalicheLift_DoorFront')
    W, top = F_OPEN_W, F_OPEN_TOP
    P = dict(part='frontframe')
    prof = FRONT_PROF if not lod else [p for i, p in enumerate(FRONT_PROF) if i not in (4, 6)]
    prism(m, 'ff_jambh', prof, (0, 0, 0), axis(0, -1.0), axis(1), axis(2), -0.01, top, 'alu_frame', m1=1.0, ppm=PPM_OUT, params=dict(P, member='hinge'))
    prism(m, 'ff_jambl', prof, (W, 0, 0), axis(0), axis(1), axis(2), -0.01, top, 'alu_frame', m1=1.0, ppm=PPM_OUT, params=dict(P, member='latch'))
    prism(m, 'ff_head', prof, (0, 0, top), axis(2), axis(1), axis(0), 0.0, W, 'alu_frame', m0=-1.0, m1=1.0, ppm=PPM_OUT, top=False, params=dict(P, member='head'))
    # terskelen: lav aluminiumssadel på gulvet, innenfor karmdybden
    sad = [(0.052, 0.0, 1), (0.041, 0.008, 1), (-0.036, 0.008, 1), (-0.047, 0.0, 1)]
    prism(m, 'ff_saddle', sad, (0, 0, 0), axis(1), axis(2), axis(0), 0.0, W, 'saddle', ppm=PPM_OUT, top=False, params=P)
    # tre hengsler på trekksiden (inne); tappene står i karmen og blir stående når bladet svinger
    for i, u in enumerate((0.30, 1.10, 1.90)):
        cyl(m, 'ff_hinge%d' % i, (0.0025, 0.0285, u - 0.05), (0.0025, 0.0285, u + 0.05), 0.006, 10, 'alu_hinge', params=P)
    # lukkerens feste under stopplista i overliggeren
    box(m, 'ff_shoe', (0.272, -0.0475, 2.1765), (0.328, -0.0245, top - 0.013), 'closer_arm', ppm=PPM_OUT, skip=('+2',), params=P)
    return m


# ---------- innerdørene ----------
def M_leaf(kind):
    k = KINDS[kind]
    a1 = k['W'] - EDGE
    return ((-1.0, 0.0, 0.0), (0.0, -float(k['hand']), 0.0), (0.0, 0.0, 1.0)), (a1, 0.0, 0.0)


def M_frame(kind):
    k = KINDS[kind]
    return ((-1.0, 0.0, 0.0), (0.0, -float(k['hand']), 0.0), (0.0, 0.0, 1.0)), (k['W'], 0.0, 0.0)


LOUVRE_PROF = [(0.022, 0.0, 1), (0.022, 0.006, 1), (0.020, 0.008, 1), (0.004, 0.008, 1), (0.0, 0.006, 1), (0.0, 0.0, 1)]
KIT_PROF = [(0.025, 0.0, 1), (0.025, 0.005, 1), (0.021, 0.008, 1), (0.005, 0.008, 1), (0.0, 0.004, 1), (0.0, 0.0, 1)]
LIGHT = (0.170, 0.270, 1.14, 1.74)      # glasset i (L, U): smal trådglassrute ved låssiden
KNOB_PROF = [(0.0, 0.0325), (0.003, 0.0325), (0.0065, 0.028), (0.0065, 0.0135), (0.019, 0.0125), (0.024, 0.021), (0.030, 0.0262),
             (0.037, 0.0268), (0.0425, 0.0215), (0.0455, 0.012), (0.0455, 0.0)]


def leaf(kind, atlas, glass, lod=0):
    k = KINDS[kind]
    fam, W, feat = k['fam'], k['W'], k['feat']
    M, T = M_leaf(kind)
    m = Mesh('SM_CalicheLift_Door%sLeaf' % kind, atlas, M, T, lod, 'M_CalicheLift_Door' + fam.title())
    Wl, Wm, h = W - 2 * EDGE, WMAX[fam] - 2 * EDGE, T_SLAB / 2
    paint = fam[0] + 'paint'
    P = dict(part='leaf', fam=fam)
    ext = kind == 'Steel150'       # varedøra: trekksiden er ute
    holes = {}
    if 'light' in feat:
        holes = {'+1': LIGHT, '-1': LIGHT}
    box(m, kind + '_slab', (0.0, -h, 0.0), (Wl, h, LEAF_H), paint, ch=0.002, skip=('-2',), rk=fam + '_slab',
        rkf={'+1': fam + '_slab_ext+1'} if ext else None, ppmf={'+1': PPM_OUT} if ext else None,
        tags={'+1': 'spaint_ext'} if ext else None,
        rmax={'+1': ((1.25 - 2 * EDGE) if fam == 'steel' and not ext else (0.755 / 0.512 if ext else Wm), LEAF_H), '-1': (Wm, LEAF_H), '+2': (Wm, T_SLAB), '-0': (T_SLAB, LEAF_H), '+0': (T_SLAB, LEAF_H)}, holes=holes, params=P, keep=True)
    if 'knob' in feat:
        for side in (1, -1):
            lathe(m, kind + '_knob%d' % (side > 0), (KNOB_L, h * side, KNOB_U), axis(1, float(side)), KNOB_PROF, 14, 'knob', rk=fam + '_knob%d' % (side > 0), params=P)
    if 'lever' in feat:
        for side in (1, -1):
            s = float(side)
            sd = 'ab'[side > 0]
            m.push((0, h * s, 0), axis(0), axis(1, s), axis(2))
            box(m, kind + '_esc' + sd, (KNOB_L - 0.0225, 0.0, KNOB_U - 0.105), (KNOB_L + 0.0225, 0.006, KNOB_U + 0.085), 'lever_plate', ch=0.0015, skip=('-1',), params=P)
            lathe(m, kind + '_hub' + sd, (KNOB_L, 0.006, KNOB_U), axis(1), [(0.0, 0.021), (0.010, 0.019), (0.016, 0.014), (0.016, 0.008)], 12, 'lever', params=P)
            path = round_path([(KNOB_L, 0.016, KNOB_U), (KNOB_L, 0.0355, KNOB_U), (KNOB_L + 0.118, 0.0355, KNOB_U)], 0.016, 1 if lod else 3)
            tube(m, kind + '_lever' + sd, path, 0.0095, 12, 'lever', caps=(False, True), params=P)
            m.pop()
    if 'exit' in feat:      # panikkbeslag på skyvesiden (inne): to hus og en tverrstang
        f = -h
        for i, l0 in enumerate((0.05, Wl - 0.17)):
            box(m, kind + '_case%d' % i, (l0, f - 0.032, 0.92), (l0 + 0.07, f, 1.08), 'exit_case', ch=0.004, skip=('+1',), params=P)
        cyl(m, kind + '_crossbar', (0.085, f - 0.0335, 1.0), (Wl - 0.135, f - 0.0335, 1.0), 0.011, 16, 'exit_bar', params=dict(P, polish=0.45))
        # skyvelås over panikkbeslaget: plate, to føringer, bolt og knott
        box(m, kind + '_boltplate', (0.035, f - 0.003, 1.455), (0.20, f, 1.505), 'lever_plate', ch=0.001, skip=('+1',), params=P)
        for i, l0 in enumerate((0.055, 0.15)):
            box(m, kind + '_boltguide%d' % i, (l0, f - 0.019, 1.462), (l0 + 0.022, f - 0.003, 1.498), 'exit_case', ch=0.002, skip=('+1',), params=P)
        cyl(m, kind + '_boltrod', (0.04, f - 0.011, 1.48), (0.19, f - 0.011, 1.48), 0.0065, 10, 'exit_bar', params=dict(P, polish=0.5))
        cyl(m, kind + '_boltknob', (0.115, f - 0.011, 1.48), (0.115, f - 0.034, 1.48), 0.006, 8, 'exit_bar', caps=(False, True), params=dict(P, polish=0.9))
    if 'hasp' in feat:      # overfall og åpen hengelås på verkstedsiden
        f = -h
        box(m, kind + '_haspbase', (0.04, f - 0.003, 1.32), (0.10, f, 1.40), 'lever_plate', ch=0.001, skip=('+1',), params=P)
        box(m, kind + '_haspleaf', (0.098, f - 0.006, 1.335), (0.142, f - 0.003, 1.385), 'lever_plate', ch=0.001, params=P)
        tube(m, kind + '_staple', round_path([(0.07, f - 0.003, 1.345), (0.07, f - 0.024, 1.345), (0.07, f - 0.024, 1.375), (0.07, f - 0.003, 1.375)], 0.008, 2), 0.004, 8, 'exit_bar', params=dict(P, polish=0.5))
        box(m, kind + '_padlock', (0.048, f - 0.034, 1.262), (0.092, f - 0.014, 1.30), 'padlock', ch=0.003, params=P)
        tube(m, kind + '_shackle', round_path([(0.058, f - 0.024, 1.30), (0.058, f - 0.024, 1.352), (0.082, f - 0.024, 1.352), (0.082, f - 0.024, 1.318)], 0.011, 3), 0.0035, 8, 'exit_bar', caps=(False, True), params=dict(P, polish=0.5))
    if 'pull' in feat:      # trekkhåndtak og sylinder ute
        f = h
        box(m, kind + '_pullplate', (0.06, f, 0.90), (0.115, f + 0.003, 1.24), 'lever_plate', ch=0.001, skip=('-1',), ppm=PPM_OUT, params=dict(P, ext=1))
        path = round_path([(0.0875, f + 0.003, 0.95), (0.0875, f + 0.036, 0.95), (0.0875, f + 0.036, 1.19), (0.0875, f + 0.003, 1.19)], 0.018, 1 if lod else 3)
        tube(m, kind + '_pullgrip', path, 0.009, 10, 'lever', ppm=PPM_OUT, params=dict(P, ext=1, polish=0.5))
        lathe(m, kind + '_cyl', (0.0875, f, 1.33), axis(1), [(0.0, 0.017), (0.005, 0.017), (0.008, 0.014), (0.008, 0.0)], 12, 'brass_cyl', ppm=PPM_OUT, params=P)
    if 'pull' in feat:      # låsbeskytter ute ved låskanten
        box(m, kind + '_guard', (0.002, h, 0.95), (0.042, h + 0.004, 1.21), 'lever_plate', ch=0.001, skip=('-1',), ppm=PPM_OUT, params=dict(P, ext=1, guard=1))
    if 'drip' in feat:      # dryppnese over varedøra ute
        f = h
        prism(m, kind + '_drip', [(f, 2.046, 1), (f + 0.008, 2.046, 1), (f + 0.008, 2.052, 1), (f, 2.060, 1)], (0, 0, 0), axis(1), axis(2), axis(0), 0.01, Wl - 0.01,
              'drip', ppm=PPM_OUT, top=False, params=P)
    if 'kick' in feat:      # sparkeplate på skyvesiden
        f = -h
        kh = 0.27 if fam == 'steel' else 0.22
        box(m, kind + '_kick', (0.03, f - 0.0012, 0.02), (Wl - 0.03, f, kh), 'kick_ss' if fam == 'wood' else 'kick_galv', skip=('+1',), rk=fam + '_kick',
            rmax={'-1': (Wm - 0.06, kh - 0.02), '+2': (Wm - 0.06, 0.0012), '-2': (Wm - 0.06, 0.0012)}, params=dict(P, plate=1))
    if 'louvre' in feat:
        lc = Wl / 2
        l0, l1, u0, u1 = lc - 0.225, lc + 0.225, 0.20, 0.50
        for side in (1, -1):
            s = float(side)
            sd = 'ab'[side > 0]
            ring_frame(m, kind + '_louvf' + sd, l0, l1, u0, u1, h * s, s, LOUVRE_PROF if not lod else [LOUVRE_PROF[i] for i in (0, 1, 4, 5)], 'louvre_frame', rk=fam + '_louvf' + sd, params=P)
            m.push((lc, h * s, 0.0), axis(0), axis(1, s), axis(2))
            vr = _rect(m, fam + '_louvvoid' + sd, 0.406, 0.256, PPM_IN, 'void', None, None, P)
            pts = [(-0.203, 0.0008, u0 + 0.022), (0.203, 0.0008, u0 + 0.022), (0.203, 0.0008, u1 - 0.022), (-0.203, 0.0008, u1 - 0.022)]
            m.face(pts, [axis(1)] * 4, vr, [(0, vr.h), (vr.w, vr.h), (vr.w, 0), (0, 0)])
            n = 7
            pitch = 0.256 / n
            for b in range(n):
                ut = u1 - 0.022 - b * pitch - 0.003
                top, out, lip = (0.0015, ut), (0.0075, ut - pitch * 0.72), (0.0075, ut - pitch * 0.72 - 0.006)
                sl = math.hypot(out[0] - top[0], out[1] - top[1])
                rb = _rect(m, fam + '_louvb%s%d' % (sd, b), 0.406, sl + 0.006, PPM_IN, 'louvre',
                           m.frame((-0.203, top[0], top[1]), axis(0, 1.0 / PPM_IN), (0.0, (out[0] - top[0]) / sl / PPM_IN, (out[1] - top[1]) / sl / PPM_IN)), None, dict(P, lip=sl))
                nb = nrm((0.0, top[1] - out[1], out[0] - top[0]))
                pts = [(-0.203, out[0], out[1]), (0.203, out[0], out[1]), (0.203, top[0], top[1]), (-0.203, top[0], top[1])]
                m.face(pts, [nb] * 4, rb, [(0, sl * PPM_IN), (rb.w, sl * PPM_IN), (rb.w, 0), (0, 0)])
                if not lod:
                    pts = [(-0.203, lip[0], lip[1]), (0.203, lip[0], lip[1]), (0.203, out[0], out[1]), (-0.203, out[0], out[1])]
                    m.face(pts, [axis(1)] * 4, rb, [(0, rb.h), (rb.w, rb.h), (rb.w, sl * PPM_IN), (0, sl * PPM_IN)])
            m.pop()
    if 'light' in feat:
        l0, l1, u0, u1 = LIGHT
        box(m, kind + '_reveal', (l0, -h, u0), (l1, h, u1), paint, skip=('+1', '-1'), rk=fam + '_reveal', params=dict(P, inner=1))
        # boksen over vender ut; snu flatene inn mot ruta ved å bytte normalene
        for f in m.faces[-4:]:
            f[1][:] = [mul(n, -1.0) for n in f[1]]
        for side in (1, -1):
            s = float(side)
            sd = 'ab'[side > 0]
            ring_frame(m, kind + '_kit' + sd, l0 - 0.025, l1 + 0.025, u0 - 0.025, u1 + 0.025, h * s, s, KIT_PROF if not lod else [KIT_PROF[i] for i in (0, 1, 4, 5)], 'kit', rk=fam + '_kit' + sd, params=P)
            decal(m, 'wire', ((l0 + l1) / 2, 0.003 * s, (u0 + u1) / 2), side, l1 - l0, u1 - u0, 'wire', slot=SLOT_GLASS_WIRE, atlas=glass, full=True)
    m.ucx = [((0.0, -BOX_T / 2, 0.0), (Wl, BOX_T / 2, LEAF_H))]
    return m


def jamb_prof(deep):
    """Karmprofilen i (o ut fra åpningskanten, S). Ytterflata inne i veggen er utelatt: bare omleggene på hver side er med."""
    s0, s1, h0, h1 = (0.122, -0.224, 0.033, -0.182) if deep else (0.100, -0.100, 0.058, -0.058)
    return [(0.048, h0, 1), (0.048, s0, 1), (-0.008, s0, 1), (-0.010, s0 - 0.002, 1), (-0.010, -0.0245, 1), (-0.029, -0.0245, 1), (-0.029, -0.0625, 1),
            (-0.010, -0.0625, 1), (-0.010, s1 + 0.002, 1), (-0.008, s1, 1), (0.048, s1, 1), (0.048, h1, 1)]


def jamb_slots(deep):
    """Feltet er den dype profilen brettet ut. Den tynne profilen legges i samme felt: stykkene 0-3 (trekksiden) ender der den
    dypes ender (ved stopplista), resten starter der den dypes starter. Da ligger sluttstykke, hengsler og hjørner likt."""
    def lens(p): return [math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(p, p[1:])]
    big, own = lens(jamb_prof(True)), lens(jamb_prof(deep))
    start = [0.0]
    for l in big:
        start.append(start[-1] + l)
    starts = [start[i] + (big[i] - own[i] if i <= 3 else 0.0) for i in range(len(big))]
    return (starts, start[-1]), [round(x, 5) for x in start]


def frame(kind, atlas, lod=0):
    k = KINDS[kind]
    fam, W, deep = k['fam'], k['W'], k['deep']
    M, T = M_frame(kind)
    m = Mesh('SM_CalicheLift_Door%sFrame' % kind, atlas, M, T, lod, 'M_CalicheLift_Door' + fam.title())
    prof = jamb_prof(deep)
    slots, corners = jamb_slots(deep)
    tag, rk = fam[0] + 'frame', fam + '_frame'
    hk = fam + ('_deep' if deep else '_thin')
    P = dict(part='frame', fam=fam, corners=corners)
    prism(m, kind + '_jl', prof, (0, 0, 0), axis(0, -1.0), axis(1), axis(2), 0.0, HEAD, tag, m1=1.0, rk=rk + '_jl', slots=slots, params=dict(P, member='latch'))
    prism(m, kind + '_jh', prof, (W, 0, 0), axis(0), axis(1), axis(2), 0.0, HEAD, tag, m1=1.0, rk=rk + '_jh', slots=slots, params=dict(P, member='hinge'))
    prism(m, kind + '_hd', prof, (0, 0, HEAD), axis(2), axis(1), axis(0), 0.0, W, tag, m0=-1.0, m1=1.0, rk=rk + '_hd', rlen=WMAX[fam] + 0.096, kref=-0.048, top=False, slots=slots,
          params=dict(P, member='head'))
    if deep:
        # Den originale veggen er skåret til 2,18 (prepare_backyard.py cut), karmtoppen er 2,151: en list dekker glipa på begge sider.
        # Butikksiden: 2 mm utenpå veggflata (S -0.194), altså bak skiltplanet, så teksten over døra ikke dekkes.
        box(m, kind + '_fill', (-0.048, -0.196, HEAD + 0.040), (W + 0.048, 0.122, HEAD + 0.105), fam[0] + 'fill', ch=0.002, skip=('-2',), params=dict(P, member='fill'))
    for i, u in enumerate((0.25, 1.045, 1.84)):
        c = (W - 0.0115, 0.029, u)
        cyl(m, kind + '_hinge%d' % i, add(c, (0, 0, -0.057)), add(c, (0, 0, 0.057)), 0.0065, 10, 'hinge', rk=hk + '_hinge%d' % i, params=P)
    return m


# ---------- alt samlet ----------
def build_all():
    atlases = {
        'Front': Atlas('Front', [(2048, 2048), (4096, 2048), (4096, 4096)]),
        'Wood': Atlas('Wood', [(4096, 4096)]),
        'Steel': Atlas('Steel', [(4096, 4096)]),
        'WireGlass': Atlas('WireGlass', [(128, 1024)]),
    }
    meshes = {}

    def put(fn, *a):
        pair = [fn(*a, lod=0), fn(*a, lod=1)]
        meshes[pair[0].name] = pair
    put(front_leaf, atlases['Front'])
    put(front_frame, atlases['Front'])
    for kind, k in KINDS.items():
        at = atlases[k['fam'].title()]
        put(leaf, kind, at, atlases['WireGlass'])
        put(frame, kind, at)
    for a in atlases.values():
        a.pack()
    return atlases, meshes


def instances():
    """Hver dør i spillet: mesh, hengselpunkt, lukket og åpen gir. Three-verden er (x, y opp, z); UE er (x, z, y) * 100."""
    out = []
    hx, hz = STATION_AT[0] + (HX - (STATION_AT[0] - 8000.0)), DZ0
    out.append(dict(
        id='gasDoor', name='front door', leaf='SM_CalicheLift_DoorFrontLeaf', frame='SM_CalicheLift_DoorFrontFrame',
        hinge_three_world_m=[round(hx, 4), round(FLO, 4), hz], hinge_ue_cm=[round(hx * 100, 2), hz * 100, round(FLO * 100, 2)],
        opening_width_m=round(F_OPEN_W, 3), opening_height_m=round(F_OPEN_TOP, 3), leaf_width_m=round(F_LEAF[1] - F_LEAF[0], 3), leaf_thickness_m=T_SLAB,
        hinge_side='z min (DZ0 2066.65)', closed_yaw_ue=0.0, open_yaw_ue=95.0, swing_sign=+1,
        swing='town.json gasDoor deg 95: positiv gir i UE, låskanten går mot -x (inn i butikken)',
        town_json={'at': [round(hx, 4), round(FLO, 4), hz], 'door': {'use': 'gasDoor', 'hinge': [0.0, 0.0], 'deg': 95,
                   'block': [round(STATION_AT[0] - 0.344 - hx, 4), round(STATION_AT[0] - 0.194 - hx, 4), 0.0, round(F_OPEN_W, 3)]}}))
    for kind, k in KINDS.items():
        for i in k['doors']:
            X, Z, W, floor, hinge, swing, name, along_x = DOORS[i]
            assert abs(W - k['W']) < 1e-9
            hp = (X + (hinge * W / 2 if along_x else 0.0), floor, Z + (0.0 if along_x else hinge * W / 2))
            closed = 0.0 if along_x else (-90.0 if hinge > 0 else 90.0)
            # åpen: bladet peker langs Across*Swing (koden setter 90 grader på kuben)
            opened = (90.0 if swing > 0 else -90.0) if along_x else (0.0 if swing > 0 else 180.0)
            delta = (opened - closed + 180.0) % 360.0 - 180.0
            assert abs(delta - 90.0 * k['hand']) < 1e-9, (kind, i, delta)
            out.append(dict(
                id='midnight:backrooms:door%d' % (i + 1), index=i, name=name, leaf='SM_CalicheLift_Door%sLeaf' % kind, frame='SM_CalicheLift_Door%sFrame' % kind,
                centre_three_world_m=[X, floor, Z], hinge_three_world_m=[round(hp[0], 4), floor, round(hp[2], 4)],
                hinge_ue_cm=[round(hp[0] * 100, 2), round(hp[2] * 100, 2), round(floor * 100, 2)],
                opening_width_m=W, leaf_width_m=round(W - 2 * EDGE, 3), leaf_height_m=LEAF_H, code_box_thickness_m=BOX_T, visible_slab_thickness_m=T_SLAB,
                hinge=hinge, hinge_side=('+' if hinge > 0 else '-') + ('x' if along_x else 'z'), swing=swing, swing_towards=('+' if swing > 0 else '-') + ('z' if along_x else 'x'),
                along_x=along_x, closed_yaw_ue=closed, open_yaw_ue=closed + 90.0 * k['hand'], swing_sign=k['hand'], wall='original vestvegg' if k['deep'] else 'tynn vegg'))
    return out
