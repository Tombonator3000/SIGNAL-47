"""Kjøleveggen i Caliche-butikken: geometri og UV-atlas fra tall (ren Python, uten bpy og numpy).

Koordinater (Blender, meter): X langs veggen (-1,70..+1,70), Y dybde (front -0,40, bak +0,40), Z opp fra gulvet.
Alle flater får et eget rektangel i ett felles 4K-atlas (1024 px/m, innerkledning 512 px/m), og LOD1 bruker de
samme rektanglene. build() gir delene (kasse, dør, hylle) i to LOD-er, atlaset og tallene spillet trenger.
"""
import math

S = 4096          # atlasets side i piksler
PPM = 1024        # piksler per meter ved tetthet 1,0
PAD = 8           # luft mellom rektangler (piksler)

# ---------------------------------------------------------------- mål
W, D, H = 3.40, 0.80, 2.24
XE = 1.65                     # innsiden av endeveggene
YF, YB = -0.40, 0.40          # front (dørplanet) og bakside
KB, KT = 0.14, 1.95           # døråpningens under- og overkant (kildens 5,585..7,396 over FLO 5,4455)
DW = 0.825                    # dørdeling
GAP = 0.003                   # luft mellom dørblad
SHELF_Z = (0.14, 0.50, 0.84, 1.18, 1.52)   # overkant tråd = der varene står (gs_shop.py SHL)
HINGE_Y = -0.407              # hengselaksen ligger 7 mm foran dørplanet
FLOOR_Z = 0.105               # innvendig bunn (senket under terskelen)
YLIN = 0.36                   # innvendig bakvegg
YMF, YMB = -0.358, -0.336     # karmstolpenes front og bakside
TUBE_R, TUBE_Y = 0.013, -0.321
TUBE_Z0, TUBE_Z1 = 0.20, 1.90
SHELF_W, SHELF_Y0, SHELF_Y1 = 0.74, -0.349, 0.339
# varerutenett på hver hylle (hyllens lokale meter: X på tvers, Y innover, Z = 0 er ståflaten)
FACING_W, FACING_D, FACING_COLS, FACING_ROWS = 0.072, 0.072, 10, 9
FACING_X0, FACING_Y0 = -0.324, -0.300      # midten av første plass (kolonne 0, rad 0 = fremst)

SLOT_FRAME, SLOT_LIT, SLOT_GLASS = 'M_CalicheLift_CoolerFrame', 'M_CoolerLit', 'M_CalicheLift_CoolerGlass'


def bay_x(d):
    """Midten av dørfelt d (0..3). Felt 0 er kildens dør 0 (lavest z i byen) og ligger på +X."""
    return XE - (d + 0.5) * DW


def hinge_x(d):
    return XE - d * DW - GAP


# ---------------------------------------------------------------- atlas
class Rect:
    def __init__(self, idx, part, w, h, surf, feat, dens, zmap, info):
        self.idx, self.part, self.w, self.h = idx, part, w, h
        self.surf, self.feat, self.dens, self.zmap, self.info = surf, feat, dens, zmap, info
        self.pw = max(4, int(math.ceil(w * PPM * dens)))
        self.ph = max(4, int(math.ceil(h * PPM * dens)))
        self.px = self.py = None
        self.rot = self.ph > self.pw        # høye rektangler legges på siden, så pakker atlaset tettere

    def uv(self, a, b):
        a = min(max(a, 0.0), self.w) / self.w
        b = min(max(b, 0.0), self.h) / self.h
        if self.rot:        # lagt på siden i atlaset: b langs u, a langs v
            return ((self.px + b * self.ph) / S, 1.0 - (self.py + self.pw - a * self.pw) / S)
        return ((self.px + a * self.pw) / S, 1.0 - (self.py + self.ph - b * self.ph) / S)

    def meta(self):
        return {'id': self.idx, 'part': self.part, 'px': [self.px, self.py, self.pw, self.ph], 'rot': self.rot, 'size_m': [round(self.w, 5), round(self.h, 5)],
                'surf': self.surf, 'feat': self.feat, 'dens': self.dens, 'zmap': self.zmap, 'info': self.info}


class Atlas:
    def __init__(self):
        self.rects = []

    def new(self, part, w, h, surf, feat='', dens=1.0, zmap=None, **info):
        r = Rect(len(self.rects), part, w, h, surf, feat, dens, zmap, info)
        self.rects.append(r)
        return r

    def pack(self):
        """Skyline-pakking: høyeste først, hvert rektangel legges der det kommer lavest."""
        order = sorted(self.rects, key=lambda r: (-min(r.pw, r.ph), -max(r.pw, r.ph), r.idx))
        sky = [[0, 0, S]]            # [x, y, bredde]
        used = 0
        for r in order:
            w, h = max(r.pw, r.ph) + PAD, min(r.pw, r.ph) + PAD
            assert w + PAD <= S, (r.feat, r.pw)
            best = None
            for i, (x, y, sw) in enumerate(sky):
                if x + w + PAD > S:
                    break
                top, j, left = y, i, w
                while left > 0:
                    top = max(top, sky[j][1])
                    left -= sky[j][2]
                    j += 1
                    if j == len(sky) and left > 0:
                        top = None
                        break
                if top is not None and (best is None or top < best[0]):
                    best = (top, x, i)
            assert best is not None, 'atlaset er fullt (%s)' % r.feat
            top, x, i = best
            r.px, r.py = x + PAD, top + PAD
            end, j = x + w, i
            while j < len(sky) and sky[j][0] + sky[j][2] <= end:
                j += 1
            tail = sky[j:]
            if j < len(sky) and sky[j][0] < end:
                tail = [[end, sky[j][1], sky[j][0] + sky[j][2] - end]] + sky[j + 1:]
            sky = sky[:i] + [[x, top + h, w]] + tail
            used = max(used, top + h + PAD)
        assert used <= S, 'atlaset er fullt: %d rader av %d' % (used, S)
        return used


# ---------------------------------------------------------------- mesh
class Mesh:
    def __init__(self, name, slots):
        self.name, self.slots = name, slots
        self.verts, self.faces = [], []     # face: (vertex indices, [(rect, a, b)], slot index, soft)

    def shell(self):
        return Shell(self)

    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)


class Shell:
    """Én sammenhengende del: hjørner med samme plass deles, slik at normalene kan glattes over fasene."""
    def __init__(self, mesh):
        self.m, self.ix = mesh, {}

    def v(self, p):
        k = (round(p[0], 6), round(p[1], 6), round(p[2], 6))
        i = self.ix.get(k)
        if i is None:
            i = self.ix[k] = len(self.m.verts)
            self.m.verts.append(tuple(float(c) for c in p))
        return i

    def face(self, pts, uvs, slot, hint, soft=False):
        n = [0.0, 0.0, 0.0]
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            n[0] += (a[1] - b[1]) * (a[2] + b[2])
            n[1] += (a[2] - b[2]) * (a[0] + b[0])
            n[2] += (a[0] - b[0]) * (a[1] + b[1])
        if n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-18:
            return
        if n[0] * hint[0] + n[1] * hint[1] + n[2] * hint[2] < 0:
            pts, uvs = pts[::-1], uvs[::-1]
        idx = [self.v(p) for p in pts]
        if len(set(idx)) < 3:
            return
        self.m.faces.append((idx, list(uvs), self.m.slots.index(slot), soft))


class Part:
    def __init__(self, name, slots):
        self.name = name
        self.m = [Mesh(name, slots), Mesh(name + '_LOD1', slots)]
        self.ucx = []      # (lo, hi)


def slot_of(surf):
    return SLOT_LIT if surf == 'lit' else SLOT_GLASS if surf == 'glass' else SLOT_FRAME


FACES = {'+x': (0, 1, 2, 1), '-x': (0, 1, 2, -1), '+y': (1, 0, 2, 1), '-y': (1, 0, 2, -1), '+z': (2, 0, 1, 1), '-z': (2, 0, 1, -1)}
PRIO = ['-y', '+y', '+x', '-x', '+z', '-z']


def box(P, at, lo, hi, surf, feat='', ch=0.0015, skip=(), dens=1.0, faces=None, lods=(0, 1)):
    """Avfaset kasse. Hver synlig flate får sitt rektangel; fasene ligger i kantbåndet til flaten som eier dem."""
    faces = faces or {}
    present = [f for f in PRIO if f not in skip]
    rect = {}
    for f in present:
        n, a, b, s = FACES[f]
        o = faces.get(f, {})
        rect[f] = at.new(P.name, hi[a] - lo[a], hi[b] - lo[b], o.get('surf', surf), o.get('feat', feat), o.get('dens', dens),
                         (lo[2], hi[2]) if b == 2 else None, face=f)
    for lod in lods:
        c = ch if lod == 0 else 0.0
        c = min(c, 0.45 * min(hi[i] - lo[i] for i in range(3)))
        sh = P.m[lod].shell()

        def fv(f, sg):          # sg: {akse: fortegn} for flatens to akser
            n, a, b, s = FACES[f]
            p = [0.0, 0.0, 0.0]
            p[n] = hi[n] if s > 0 else lo[n]
            for ax in (a, b):
                nb = ('+' if sg[ax] > 0 else '-') + 'xyz'[ax]
                ins = c if nb in present else 0.0
                p[ax] = hi[ax] - ins if sg[ax] > 0 else lo[ax] + ins
            return tuple(p)

        def uvf(f, p):
            n, a, b, s = FACES[f]
            return (rect[f], p[a] - lo[a], p[b] - lo[b])

        def nrm(f):
            n, a, b, s = FACES[f]
            v = [0, 0, 0]
            v[n] = s
            return v

        for f in present:
            n, a, b, s = FACES[f]
            pts = [fv(f, {a: sa, b: sb}) for sa, sb in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            sh.face(pts, [uvf(f, p) for p in pts], slot_of(rect[f].surf), nrm(f))
        if c <= 0:
            continue
        for i, f in enumerate(present):
            for g in present[i + 1:]:
                nf, ng = FACES[f][0], FACES[g][0]
                if nf == ng:
                    continue
                t = 3 - nf - ng
                sf, sg_ = FACES[f][3], FACES[g][3]
                pts = [fv(f, {ng: sg_, t: -1}), fv(f, {ng: sg_, t: 1}), fv(g, {nf: sf, t: 1}), fv(g, {nf: sf, t: -1})]
                h = [x + y for x, y in zip(nrm(f), nrm(g))]
                sh.face(pts, [uvf(f, p) for p in pts], slot_of(rect[f].surf), h)
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    fs = [('+' if s > 0 else '-') + ax for s, ax in ((sx, 'x'), (sy, 'y'), (sz, 'z'))]
                    if not all(f in present for f in fs):
                        continue
                    sg = {0: sx, 1: sy, 2: sz}
                    own = min(fs, key=PRIO.index)
                    pts = [fv(f, {k: v for k, v in sg.items() if k != FACES[f][0]}) for f in fs]
                    sh.face(pts, [uvf(own, p) for p in pts], slot_of(rect[own].surf), (sx, sy, sz))
    return rect


def prism(P, at, p0, p1, r, seg, surf, feat='', caps=(True, True), seg1=None, dens=1.0, capfeat=None, start=0.0, lods=(0, 1)):
    """Sylinder langs en akse. Sidene er ett rektangel (rundt x langs); endene får hvert sitt."""
    k = max(range(3), key=lambda i: abs(p1[i] - p0[i]))
    i, j = (k + 1) % 3, (k + 2) % 3
    ln = abs(p1[k] - p0[k])
    if p1[k] < p0[k]:
        p0, p1 = p1, p0
        caps = caps[::-1]
    circ = 2 * math.pi * r
    if k == 2:
        side = at.new(P.name, circ, ln, surf, feat, dens, (p0[2], p1[2]), kind='side', axis=k)
    else:
        side = at.new(P.name, ln, circ, surf, feat, dens, None, kind='side', axis=k)
    cr = [at.new(P.name, 2 * r, 2 * r, surf, capfeat or feat, dens, None, kind='cap') if c else None for c in caps]
    if seg1 is None:
        seg1 = max(3, seg // 2)
    for lod in lods:
        n = seg if lod == 0 else seg1
        if not n:
            continue
        sh = P.m[lod].shell()

        def pt(q, e):
            th = start + 2 * math.pi * q / n
            p = [0.0, 0.0, 0.0]
            p[k] = p1[k] if e else p0[k]
            p[i] = p0[i] + r * math.cos(th)
            p[j] = p0[j] + r * math.sin(th)
            return tuple(p)

        def suv(q, e):
            return (side, circ * q / n, ln * e) if k == 2 else (side, ln * e, circ * q / n)

        for q in range(n):
            th = start + 2 * math.pi * (q + 0.5) / n
            h = [0.0, 0.0, 0.0]
            h[i], h[j] = math.cos(th), math.sin(th)
            sh.face([pt(q, 0), pt(q + 1, 0), pt(q + 1, 1), pt(q, 1)], [suv(q, 0), suv(q + 1, 0), suv(q + 1, 1), suv(q, 1)], slot_of(surf), h, soft=True)
        for e in (0, 1):
            if cr[e] is None:
                continue
            h = [0.0, 0.0, 0.0]
            h[k] = 1 if e else -1
            pts = [pt(q, e) for q in range(n)]
            uvs = [(cr[e], r + r * math.cos(start + 2 * math.pi * q / n), r + r * math.sin(start + 2 * math.pi * q / n)) for q in range(n)]
            sh.face(pts, uvs, slot_of(surf), h)
    return side


def frame(P, at, x0, x1, z0, z1, prof, surf, feat='', prof1=None, closed=True, out=None, dens=1.0, lods=(0, 1)):
    """Ramme i XZ-planet av en profil (d innover fra ytterkanten, y dybde), med gjæring i hjørnene.
    Vannrette lister har profilen langs v; loddrette har den langs u og Z langs v."""
    n = len(prof)
    s = [0.0]
    segs = n if closed else n - 1
    for k in range(segs):
        a, b = prof[k], prof[(k + 1) % n]
        s.append(s[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    tot = s[-1]
    if out is None:
        out = (sum(p[0] for p in prof) / n, sum(p[1] for p in prof) / n)
    marks = [round(v, 5) for v in s]
    rc = {'bottom': at.new(P.name, x1 - x0, tot, surf, feat, dens, None, rail='bottom', prof='v', marks=marks),
          'top': at.new(P.name, x1 - x0, tot, surf, feat, dens, None, rail='top', prof='v', marks=marks),
          'left': at.new(P.name, tot, z1 - z0, surf, feat, dens, (z0, z1), rail='left', prof='u', marks=marks),
          'right': at.new(P.name, tot, z1 - z0, surf, feat, dens, (z0, z1), rail='right', prof='u', marks=marks)}
    for lod in lods:
        ids = list(range(n)) if lod == 0 or prof1 is None else prof1
        m = len(ids)
        for rail, r in rc.items():
            sh = P.m[lod].shell()

            def pt(q, e):
                d, y = prof[ids[q % m]]
                if rail == 'bottom':
                    return ((x1 - d) if e else (x0 + d), y, z0 + d)
                if rail == 'top':
                    return ((x1 - d) if e else (x0 + d), y, z1 - d)
                if rail == 'left':
                    return (x0 + d, y, (z1 - d) if e else (z0 + d))
                return (x1 - d, y, (z1 - d) if e else (z0 + d))

            def uv(q, e, wrap):
                sv = tot if wrap else s[ids[q % m]]
                p = pt(q, e)
                return (r, p[0] - x0, sv) if rail in ('bottom', 'top') else (r, sv, p[2] - z0)

            for q in range(m if closed else m - 1):
                a, b = prof[ids[q]], prof[ids[(q + 1) % m]]
                od, oy = (a[0] + b[0]) / 2 - out[0], (a[1] + b[1]) / 2 - out[1]
                h = {'bottom': (0, oy, od), 'top': (0, oy, -od), 'left': (od, oy, 0), 'right': (-od, oy, 0)}[rail]
                wrap = closed and q == m - 1
                sh.face([pt(q, 0), pt(q, 1), pt(q + 1, 1), pt(q + 1, 0)], [uv(q, 0, False), uv(q, 1, False), uv(q + 1, 1, wrap), uv(q + 1, 0, wrap)], slot_of(surf), h)
    return rc


def quad(P, at, pts, size, surf, feat, hint, dens=1.0, zmap=None, lods=(0, 1), **info):
    r = at.new(P.name, size[0], size[1], surf, feat, dens, zmap, **info)
    uvs = [(r, 0, 0), (r, size[0], 0), (r, size[0], size[1]), (r, 0, size[1])]
    for lod in lods:
        P.m[lod].shell().face(list(pts), uvs, slot_of(surf), hint)
    return r


def screw(P, at, c, axis, sign, r=0.0045):
    p0 = list(c)
    p1 = list(c)
    p1[axis] += sign * 0.0016
    prism(P, at, p0, p1, r, 6, 'zinc', 'screwside', caps=(False, True), seg1=0, capfeat='screw', start=0.3 + c[0] * 7 + c[2] * 3)   # lokket ligger i p1, ytterst


# ---------------------------------------------------------------- delene
def build_case(at):
    P = Part('SM_CalicheLift_CoolerCase', [SLOT_FRAME, SLOT_LIT])
    # endevegger (lakkert stål), toppkappe, overskrift med innfelt lysskilt
    for s in (1, -1):
        lo, hi = (XE if s > 0 else -W / 2, YF, 0.0), (W / 2 if s > 0 else -XE, YB, 2.225)
        out, inn = ('+x', '-x') if s > 0 else ('-x', '+x')
        box(P, at, lo, hi, 'enamel', 'end', ch=0.002, skip=(inn, '+y', '-z', '+z'),
            faces={out: {'feat': 'end_a' if s < 0 else 'end_b'}, '-y': {'feat': 'stile'}})
        for y in (-0.365, 0.0, 0.365):
            for z in (0.06, 0.75, 1.48, 2.17):
                screw(P, at, (s * W / 2, y, z), 0, s)
    box(P, at, (-W / 2, YF, 2.225), (W / 2, YB, H), 'darksteel', 'cap', ch=0.002, skip=('+y', '-z'), faces={'+z': {'dens': 0.25, 'feat': 'captop'}})
    bez = [(0.0, YF), (0.026, YF), (0.028, YF + 0.002), (0.028, YF + 0.008)]
    frame(P, at, -XE, XE, KT, 2.225, bez, 'alu', 'bezel', prof1=[0, 1, 3], closed=False, out=(0.014, -0.30))
    sx, sz0, sz1, sy = XE - 0.028, KT + 0.028, 2.225 - 0.028, YF + 0.008
    quad(P, at, [(-sx, sy, sz0), (sx, sy, sz0), (sx, sy, sz1), (-sx, sy, sz1)], (2 * sx, sz1 - sz0), 'lit', 'sign', (0, -1, 0), zmap=(sz0, sz1))   # a øker mot +X, ellers speiles teksten
    for x in (-1.60, -0.80, 0.0, 0.80, 1.60):
        screw(P, at, (x, YF, KT + 0.013), 1, -1, r=0.0035)
        screw(P, at, (x, YF, 2.225 - 0.013), 1, -1, r=0.0035)
    # terskel og sokkel med rist
    box(P, at, (-XE, YF, 0.10), (XE, -0.352, KB), 'blackpaint', 'kick', ch=0.0015, skip=('+x', '-x', '-z'),
        faces={'+z': {'surf': 'alu', 'feat': 'sill'}, '+y': {'surf': 'alu', 'feat': 'sillback'}})
    box(P, at, (-XE, YF, 0.0), (XE, -0.385, 0.02), 'blackpaint', 'kickfoot', ch=0.0015, skip=('+x', '-x', '-z', '+y'))
    for k in range(5):
        c = XE - k * DW
        lo, hi = (max(c - 0.02, -XE), YF, 0.02), (min(c + 0.02, XE), -0.385, 0.10)
        box(P, at, lo, hi, 'blackpaint', 'kickpost', ch=0.0015, skip=('+y', '+z', '-z') + (('+x',) if k == 0 else ('-x',) if k == 4 else ()))
        screw(P, at, ((lo[0] + hi[0]) / 2, YF, 0.035), 1, -1, r=0.0035)
        screw(P, at, ((lo[0] + hi[0]) / 2, YF, 0.085), 1, -1, r=0.0035)
    quad(P, at, [(XE, -0.372, 0.02), (-XE, -0.372, 0.02), (-XE, -0.372, 0.10), (XE, -0.372, 0.10)], (2 * XE, 0.08), 'void', 'void', (0, -1, 0), dens=0.25)
    for d in range(4):
        xa, xb = bay_x(d) + DW / 2 - 0.02, bay_x(d) - DW / 2 + 0.02
        if d == 0:
            xa = XE - 0.02
        if d == 3:
            xb = -XE + 0.02
        for k in range(4):
            z = 0.026 + k * 0.0185
            r = at.new(P.name, xa - xb, 0.032, 'blackpaint', 'louvre', 0.75, None)
            for lod in (0, 1):
                sh = P.m[lod].shell()
                hem = [(xa, -0.398, z - 0.005), (xb, -0.398, z - 0.005), (xb, -0.398, z), (xa, -0.398, z)]
                sh.face(hem, [(r, 0, 0), (r, xa - xb, 0), (r, xa - xb, 0.005), (r, 0, 0.005)], SLOT_FRAME, (0, -1, 0))
                sl = [(xa, -0.398, z), (xb, -0.398, z), (xb, -0.376, z + 0.016), (xa, -0.376, z + 0.016)]
                sh.face(sl, [(r, 0, 0.005), (r, xa - xb, 0.005), (r, xa - xb, 0.032), (r, 0, 0.032)], SLOT_FRAME, (0, -0.6, 0.8))
    box(P, at, (1.30, YF - 0.0015, 0.106), (1.42, YF, 0.134), 'alu', 'nameplate', ch=0.0, skip=('+y',), faces={f: {'feat': 'plateedge'} for f in ('+x', '-x', '+z', '-z')})
    # karmstolper bak dørene, med lysrør og holdere
    cols = [(XE - 0.0225, XE - 0.045, XE, ('+x',), XE - 0.013)] + [(XE - k * DW, XE - k * DW - 0.0225, XE - k * DW + 0.0225, (), XE - k * DW) for k in (1, 2, 3)] + \
           [(-XE + 0.0225, -XE, -XE + 0.045, ('-x',), -XE + 0.013)]
    tubes = []
    for c, xa, xb, sk, tx in cols:
        box(P, at, (xa, YMF, KB), (xb, YMB, KT), 'alu', 'mullion', ch=0.001, skip=('+z', '-z', '+y') + sk, faces={'+x': {'dens': 0.5, 'feat': 'mullionside'}, '-x': {'dens': 0.5, 'feat': 'mullionside'}})
        prism(P, at, (tx, TUBE_Y, TUBE_Z0), (tx, TUBE_Y, TUBE_Z1), TUBE_R, 12, 'lit', 'tube', caps=(False, False), seg1=6, dens=0.5)
        for z0, z1 in ((TUBE_Z0 - 0.035, TUBE_Z0), (TUBE_Z1, TUBE_Z1 + 0.035)):
            box(P, at, (tx - 0.013 if sk else tx - 0.015, YMB, z0), (tx + 0.013 if sk else tx + 0.015, YMB + 0.030, z1), 'plastic', 'holder', ch=0.0015, skip=('-y',) + sk)
        tubes.append([round(tx, 4), TUBE_Y, round((TUBE_Z0 + TUBE_Z1) / 2, 4)])
    # innerkledning (512 px/m): bakvegg, sider, tak og bunn
    L = 0.5
    quad(P, at, [(XE, YLIN, FLOOR_Z), (-XE, YLIN, FLOOR_Z), (-XE, YLIN, KT), (XE, YLIN, KT)], (2 * XE, KT - FLOOR_Z), 'liner', 'back', (0, -1, 0), dens=L, zmap=(FLOOR_Z, KT))
    quad(P, at, [(XE, YLIN, FLOOR_Z), (XE, YMF, FLOOR_Z), (XE, YMF, KT), (XE, YLIN, KT)], (YLIN - YMF, KT - FLOOR_Z), 'liner', 'side', (-1, 0, 0), dens=L, zmap=(FLOOR_Z, KT))
    quad(P, at, [(-XE, YMF, FLOOR_Z), (-XE, YLIN, FLOOR_Z), (-XE, YLIN, KT), (-XE, YMF, KT)], (YLIN - YMF, KT - FLOOR_Z), 'liner', 'side', (1, 0, 0), dens=L, zmap=(FLOOR_Z, KT))
    quad(P, at, [(XE, YMF, KT), (-XE, YMF, KT), (-XE, YLIN, KT), (XE, YLIN, KT)], (2 * XE, YLIN - YMF), 'liner', 'ceil', (0, 0, -1), dens=0.375)
    quad(P, at, [(-XE, -0.352, FLOOR_Z), (XE, -0.352, FLOOR_Z), (XE, YLIN, FLOOR_Z), (-XE, YLIN, FLOOR_Z)], (2 * XE, YLIN + 0.352), 'liner', 'floor', (0, 0, 1), dens=L)
    # hyllestolper på bakveggen, fordamperkasse og termometer
    for c in (XE - 0.018, DW, 0.0, -DW, -XE + 0.018):
        box(P, at, (c - 0.014, YLIN - 0.011, 0.11), (c + 0.014, YLIN, 1.82), 'galv', 'standard', ch=0.0008, skip=('+y', '-z'), faces={'+x': {'feat': 'standardside', 'dens': 0.5}, '-x': {'feat': 'standardside', 'dens': 0.5}, '+z': {'feat': 'standardside'}})
    box(P, at, (-XE + 0.01, 0.17, 1.845), (XE - 0.01, YLIN, KT), 'linerpaint', 'evap', ch=0.003, skip=('+y', '+z'),
        dens=0.5, faces={'-y': {'feat': 'evap_front'}, '-z': {'feat': 'evap_bottom'}})
    prism(P, at, (1.52, YLIN - 0.014, 1.70), (1.52, YLIN, 1.70), 0.035, 12, 'plastic', 'thermoside', caps=(True, False), seg1=8, capfeat='thermo')
    # hengselfester på kassa, ett oppe og ett nede per dør
    for d in range(4):
        hx = hinge_x(d)
        for z0, z1, kz0, kz1 in ((KT + 0.001, KT + 0.035, KT - 0.0005, KT + 0.036), (0.103, 0.139, 0.102, 0.1415)):     # hylsa stikker 1 mm forbi festet
            box(P, at, (hx - 0.028, YF - 0.0045, z0), (hx + 0.003, YF, z1), 'alu', 'hinge', ch=0.0008, skip=('+y',))
            prism(P, at, (hx, HINGE_Y, kz0), (hx, HINGE_Y, kz1), 0.007, 8, 'steel', 'knuckle', seg1=5)
    P.ucx = [((XE, YF, 0), (W / 2, YB, H)), ((-W / 2, YF, 0), (-XE, YB, H)), ((-XE, YF, KT), (XE, YB, H)), ((-XE, YF, 0), (XE, YB, KB)), ((-XE, YLIN, KB), (XE, YB, KT))]
    return P, tubes


def build_door(at):
    """Dørblad i egne koordinater: origo på hengselaksen i gulvhøyde, bladet strekker seg mot -X."""
    P = Part('SM_CalicheLift_CoolerDoor', [SLOT_FRAME, SLOT_GLASS])
    x0, x1, z0, z1 = -(DW - 2 * GAP), 0.0, KB + 0.003, KT - 0.003
    f, b = 0.007, 0.045         # dørens front og bakside målt fra aksen
    prof = [(0.0, f + 0.0015), (0.0015, f), (0.044, f), (0.047, f + 0.003), (0.047, f + 0.013), (0.050, f + 0.013), (0.050, f + 0.023),
            (0.047, f + 0.023), (0.047, b - 0.002), (0.045, b), (0.002, b), (0.0, b - 0.002)]
    frame(P, at, x0, x1, z0, z1, prof, 'alu', 'rail', prof1=[0, 2, 4, 5, 6, 7, 9, 10])
    frame(P, at, x0 + 0.008, x1 - 0.008, z0 + 0.008, z1 - 0.008, [(0.0, b), (0.0, b + 0.004), (0.022, b + 0.004), (0.022, b)], 'rubber', 'gasket', closed=False, out=(0.011, b))
    g = 0.050
    quad(P, at, [(x1 - g, f + 0.018, z0 + g), (x0 + g, f + 0.018, z0 + g), (x0 + g, f + 0.018, z1 - g), (x1 - g, f + 0.018, z1 - g)],
         (x1 - x0 - 2 * g, z1 - z0 - 2 * g), 'glass', 'glass', (0, -1, 0), dens=0.25, zmap=(z0 + g, z1 - g))
    hx = x0 + 0.025
    box(P, at, (hx - 0.013, f - 0.046, 0.70), (hx + 0.013, f - 0.032, 1.50), 'grip', 'handle', ch=0.003)      # langt, svart håndtak på to fester
    for cx in (x0 + 0.024, x1 - 0.024):
        for cz in (z0 + 0.024, z1 - 0.024):
            screw(P, at, (cx, f, cz), 1, -1, r=0.004)
    for za in (0.76, 1.40):
        box(P, at, (hx - 0.008, f - 0.032, za), (hx + 0.008, f, za + 0.04), 'alu', 'standoff', ch=0.0015, skip=('+y', '-y'))
    for za, zb in ((z0 + 0.0015, 0.20), (1.89, z1 - 0.0005)):
        prism(P, at, (0.0, 0.0, za), (0.0, 0.0, zb), 0.007, 10, 'steel', 'knuckle', seg1=5)
        box(P, at, (-0.034, f - 0.0045, za + 0.001), (0.0, f, zb - 0.001), 'alu', 'hinge', ch=0.0008, skip=('+y', '+x'))
    P.ucx = [((x0, f, z0), (x1, b, z1))]
    return P, {'x0': x0, 'x1': x1, 'z0': z0, 'z1': z1, 'front': f, 'back': b}


def build_shelf(at):
    """Trådhylle i egne koordinater: X på tvers (midten av dørfeltet), Y som kassa, Z = 0 er ståflaten."""
    P = Part('SM_CalicheLift_CoolerShelf', [SLOT_FRAME])
    hw = SHELF_W / 2
    for i in range(29):
        x = -0.35 + i * 0.025
        prism(P, at, (x, -0.336, -0.0025), (x, 0.333, -0.0025), 0.0025, 6, 'zinc', 'wire', caps=(False, False), seg1=3, start=math.pi / 2)
    for y in (-0.338, 0.335):
        prism(P, at, (-hw, y, -0.004), (hw, y, -0.004), 0.004, 6, 'zinc', 'rod', seg1=3, start=math.pi / 2)
    for x in (-hw + 0.004, hw - 0.004):
        prism(P, at, (x, -0.338, -0.004), (x, 0.335, -0.004), 0.004, 6, 'zinc', 'rod', caps=(False, False), seg1=3, start=math.pi / 2)
    for y in (-0.17, 0.0, 0.17):
        prism(P, at, (-hw + 0.004, y, -0.009), (hw - 0.004, y, -0.009), 0.004, 6, 'zinc', 'rod', caps=(False, False), seg1=3, start=math.pi / 2)
    box(P, at, (-hw, SHELF_Y0, -0.026), (hw, -0.3418, 0.008), 'plastic', 'railedge', ch=0.0008, skip=('+y',), faces={'-y': {'feat': 'pricerail'}})
    for s in (1, -1):
        lo, hi = (hw - 0.004 if s > 0 else -0.4055, 0.327, -0.014), (0.4055 if s > 0 else -hw + 0.004, 0.349, -0.002)
        box(P, at, lo, hi, 'zinc', 'hook', ch=0.0, skip=('+y',), lods=(0,))
    P.ucx = [((-hw, SHELF_Y0, -0.014), (hw, SHELF_Y1, 0.0))]
    return P


def build():
    at = Atlas()
    case, tubes = build_case(at)
    door, dd = build_door(at)
    shelf = build_shelf(at)
    used = at.pack()
    spec = {
        'tubes_m': tubes,
        'door': dd,
        'doors': [{'door': d, 'hinge_m': [round(hinge_x(d), 4), HINGE_Y, 0.0]} for d in range(4)],
        'shelves': [{'door': d, 'level': k, 'at_m': [round(bay_x(d), 4), 0.0, z]} for d in range(4) for k, z in enumerate(SHELF_Z)],
        'atlas_rows_used': used,
    }
    return {'case': case, 'door': door, 'shelf': shelf}, at, spec


def resolve(mesh):
    """(verts, faces, uvs per hjørne, materialindeks, soft) med ferdige UV-er."""
    return (mesh.verts, [f[0] for f in mesh.faces], [[r.uv(a, b) for r, a, b in f[1]] for f in mesh.faces], [f[2] for f in mesh.faces], [f[3] for f in mesh.faces])


if __name__ == '__main__':
    import json, sys
    parts, at, spec = build()
    for k, p in parts.items():
        for m in p.m:
            xs = [[v[i] for v in m.verts] for i in range(3)]
            print(m.name, 'tris', m.tris(), 'verts', len(m.verts), 'bounds', [(round(min(x), 4), round(max(x), 4)) for x in xs])
    n = {k: (p.m[0].tris(), p.m[1].tris()) for k, p in parts.items()}
    print('samlet i bildet (kasse + 4 dører + 20 hyller): LOD0', n['case'][0] + 4 * n['door'][0] + 20 * n['shelf'][0], 'LOD1', n['case'][1] + 4 * n['door'][1] + 20 * n['shelf'][1])
    print('rektangler', len(at.rects), 'rader brukt', spec['atlas_rows_used'], 'av', S, 'dekning %.1f %%' % (100.0 * sum(r.pw * r.ph for r in at.rects) / S / S))
    # ingen overlapp: hvert rektangel ligger for seg selv
    bx = [(r.px, r.py, r.px + max(r.pw, r.ph), r.py + min(r.pw, r.ph)) for r in at.rects]
    for i, a in enumerate(bx):
        assert a[0] >= 0 and a[1] >= 0 and a[2] <= S and a[3] <= S
        for b in bx[i + 1:]:
            assert b[0] >= a[2] or a[0] >= b[2] or b[1] >= a[3] or a[1] >= b[3], (a, b)
    print('UV-overlapp mellom rektangler: 0')
    if len(sys.argv) > 1:
        json.dump({'size': S, 'ppm': PPM, 'pad': PAD, 'rects': [r.meta() for r in at.rects]}, open(sys.argv[1], 'w'))
        print('skrev', sys.argv[1])
