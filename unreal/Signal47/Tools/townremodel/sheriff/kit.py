"""Geometrisett for lensmannskontoret: prosjektets egne meshkit-primitiver (Tools/substation/meshkit.py) med M_TR_Sheriff_-plasser,
LOD-nivå per flate, bokser med materiale per side og hjelp til vegger med ekte åpninger. Ingen Blender-avhengighet.

Alt bygges rett i rammen B (plan.py): x mot øst (gata), y mot nord, z opp.
"""
import importlib.util
import math
from contextlib import contextmanager
from pathlib import Path

_p = Path(__file__).resolve().parent.parent.parent / 'substation/meshkit.py'
_s = importlib.util.spec_from_file_location('s47_sheriff_base_meshkit', _p)
base = importlib.util.module_from_spec(_s)
_s.loader.exec_module(base)
add, sub, mul, dot, cross, unit = base.add, base.sub, base.mul, base.dot, base.cross, base.unit
PRE = 'M_TR_Sheriff_'
import materials as _MT  # noqa: E402
STUCCO_H = 4.2   # pussteksturen har mørk sokkel og gjentas bare vannrett: v går fra z -0,2 til 4,0


def seg(lod, hi=12):
    return max(5, [hi, hi * 2 // 3, hi // 2][lod])


class Mesh(base.Mesh):
    def __init__(self, name, lod=0):
        super().__init__(name)
        self.lod = lod
        self.keep = 2          # flater legges bare til når lod <= keep
        self.ucx = []          # (x0, x1, y0, y1, z0, z1) konvekse kollisjonsbokser

    @contextmanager
    def only(self, keep):
        old, self.keep = self.keep, min(self.keep, keep)
        try:
            yield
        finally:
            self.keep = old

    def face(self, ps, mat, uv=None, smooth=False):
        if self.lod > self.keep:
            return
        ps = list(ps)
        n = cross(sub(ps[1], ps[0]), sub(ps[2], ps[0]))
        assert dot(n, n) > 1e-16, (self.name, self.tag, 'degenerate face', ps)
        if uv is None:
            axis = max(range(3), key=lambda k: abs(n[k]))
            a, b = ([1, 2] if axis == 0 else [0, 2] if axis == 1 else [0, 1])
            if mat == 'Stucco' and axis != 2:
                uv = [(p[a] / STUCCO_H, (p[2] + .2) / STUCCO_H) for p in ps]
                off = [math.floor(min(t[0] for t in uv)), 0]
            else:
                uv = [(p[a], p[b]) for p in ps]
                off = [math.floor(min(t[k] for t in uv)) for k in (0, 1)]
            uv = [(t[0] - off[0], t[1] - off[1]) for t in uv]
        if mat == 'Upholstery':
            mat = 'UpholsteryRed'
        if mat in _MT.SWATCH:        # ensfarget: UV midt i fargekartets rute
            mat, idx = _MT.SWATCH[mat]
            uv = [_MT.swatch_uv(idx)] * len(ps)
        elif mat in _MT.ATLAS:       # trykk: UV 0..1 inn i arkets rute
            cx, cy = _MT.ATLAS[mat]
            uv = [((cx + min(1, max(0, t[0]))) / _MT.ATLAS_N[0], (cy + min(1, max(0, t[1]))) / _MT.ATLAS_N[1]) for t in uv]
            mat = 'Prints'
        mat = _MT.ALIAS.get(mat, mat)
        start = len(self.v)
        self.v.extend(ps)
        self.f.append(list(range(start, start + len(ps))))
        self.uv.append(list(uv))
        self.mat.append(PRE + mat)
        self.smooth.append(smooth)
        self.tags.append(self.tag)

    def bx(self, tag, x0, x1, y0, y1, z0, z1, mat, ucx=False, **sides):
        """Boks fra grenser. sides: xn, xp, yn, yp, zn, zp = materialnavn eller False (flaten utelates)."""
        if x1 - x0 < 1e-5 or y1 - y0 < 1e-5 or z1 - z0 < 1e-5:
            return
        self.tag = tag
        v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
        for key, ids in (('zn', (0, 3, 2, 1)), ('zp', (4, 5, 6, 7)), ('yn', (0, 1, 5, 4)), ('xp', (1, 2, 6, 5)), ('yp', (2, 3, 7, 6)), ('xn', (3, 0, 4, 7))):
            m = sides.get(key, mat)
            if m:
                self.face([v[i] for i in ids], m)
        if ucx:
            self.ucx.append((x0, x1, y0, y1, z0, z1))

    def cb(self, tag, c, size, mat, **sides):
        """Boks fra senter og størrelse."""
        self.bx(tag, c[0] - size[0] / 2, c[0] + size[0] / 2, c[1] - size[1] / 2, c[1] + size[1] / 2, c[2] - size[2] / 2, c[2] + size[2] / 2, mat, **sides)

    def quad(self, tag, ps, mat, uv=None, two=False):
        # two: flaten skal ses fra begge sider. Materialet er tosidig (materials.py); en dobbel flate ville blitt sveiset bort.
        self.tag = tag
        self.face(ps, mat, uv)

    def hull(self, tag, ring_a, ring_b, mat, caps=True, smooth=False):
        """Flater mellom to like lange ringer (konveks utdraging); flatene vendes ut fra midten."""
        self.tag = tag
        n = len(ring_a)
        c = mul(tuple(sum(p[k] for p in ring_a + ring_b) for k in range(3)), 1 / (2 * n))
        faces = [[ring_a[i], ring_a[(i + 1) % n], ring_b[(i + 1) % n], ring_b[i]] for i in range(n)]
        if caps:
            faces += [list(ring_a), list(ring_b)]
        for f in faces:
            nn = None
            for k in range(len(f) - 2):   # første ikke-degenererte hjørne gir normalen
                nn = cross(sub(f[k + 1], f[k]), sub(f[k + 2], f[k]))
                if dot(nn, nn) > 1e-14:
                    break
            fc = mul(tuple(sum(p[k] for p in f) for k in range(3)), 1 / len(f))
            if dot(nn, sub(fc, c)) < 0:
                f = f[::-1]
            self.face(f, mat, smooth=smooth)

    def prism(self, tag, pts, lo, hi, mat, axis='x', caps=True):
        """Utdraging av et konvekst polygon. axis 'x': pts er (y, z); 'y': pts er (x, z); 'z': pts er (x, y)."""
        def p3(a, b, t):
            return (t, a, b) if axis == 'x' else (a, t, b) if axis == 'y' else (a, b, t)
        self.hull(tag, [p3(a, b, lo) for a, b in pts], [p3(a, b, hi) for a, b in pts], mat, caps)

    def cyl(self, tag, c, r, h, mat, n=12, axis=(0, 0, 1), caps=True):
        self.tube(tag, c, add(c, mul(unit(axis), h)), r, mat, n, caps)

    def merge(self, other, offset=(0, 0, 0), yaw=0.0):
        c, s = math.cos(yaw), math.sin(yaw)
        start = len(self.v)
        self.v.extend((offset[0] + p[0] * c - p[1] * s, offset[1] + p[0] * s + p[1] * c, offset[2] + p[2]) for p in other.v)
        self.f.extend([[i + start for i in f] for f in other.f])
        self.mat.extend(other.mat)
        self.uv.extend(other.uv)
        self.smooth.extend(other.smooth)
        self.tags.extend(other.tags)

    def take(self, pred, name):
        """Flytt flatene der pred(plass uten prefiks, merke) er sann over i en ny Mesh (felles punktliste; løse punkter ryddes ved eksport)."""
        out = Mesh(name, self.lod)
        out.v = list(self.v)
        keep = [[], [], [], [], []]
        for f, uv, mat, sm, tag in zip(self.f, self.uv, self.mat, self.smooth, self.tags):
            dst = (out.f, out.uv, out.mat, out.smooth, out.tags) if pred(mat[len(PRE):], tag) else keep
            for lst, val in zip(dst, (f, uv, mat, sm, tag)):
                lst.append(val)
        self.f, self.uv, self.mat, self.smooth, self.tags = keep
        return out

    def tris(self):
        return sum(len(f) - 2 for f in self.f)

    def bounds(self):
        return [[min(p[k] for p in self.v) for k in range(3)], [max(p[k] for p in self.v) for k in range(3)]]


YAW = {'S': 0.0, 'E': math.pi / 2, 'N': math.pi, 'W': 3 * math.pi / 2, 'EW': math.pi / 2}


def place(m, g, fn, rect, facing, **kw):
    """Bygg et møbel i lokal ramme (front mot -y, origo midt i rektangelet på gulvet) og sett det inn i planaksen.
    m = romdelen, g = armaturdelen (lysende flater). fn(a, b, w, d, **kw) der w er bredden langs fronten."""
    x0, x1, y0, y1 = rect
    w, d = (x1 - x0, y1 - y0) if facing in ('S', 'N') else (y1 - y0, x1 - x0)
    a, b = Mesh('local', m.lod), Mesh('local_glow', g.lod if g else 0)
    a.keep, b.keep = m.keep, (g.keep if g else 2)
    fn(a, b, w, d, **kw)
    off = ((x0 + x1) / 2, (y0 + y1) / 2, kw.get('z0', 0.0) if False else 0.0)
    m.merge(a, off, YAW[facing])
    if g is not None:
        g.merge(b, off, YAW[facing])


def spans(lo, hi, openings, z0, z1):
    """Del et veggstykke i (fra, til, [(z fra, z til) massive bånd]) rundt åpninger (a, b, zlo, zhi)."""
    cuts = sorted(set([lo, hi] + [max(lo, min(hi, v)) for o in openings for v in o[:2]]))
    out = []
    for a, b in zip(cuts, cuts[1:]):
        if b - a < 1e-6:
            continue
        mid = (a + b) / 2
        holes = sorted((max(z0, o[2]), min(z1, o[3])) for o in openings if o[0] < mid < o[1] and o[3] > z0 and o[2] < z1)
        bands, last = [], z0
        for h0, h1 in holes:
            if h0 - last > 1e-6:
                bands.append((last, h0))
            last = max(last, h1)
        if z1 - last > 1e-6:
            bands.append((last, z1))
        out.append((a, b, bands, bool(holes)))
    return out


def wall(m, w, z0, z1, mat_n, mat_p, reveal, cap_lo=False, cap_hi=False, top=False, ucx=False, tag='Wall'):
    """Vegg med ekte åpninger gjennom hele tykkelsen. mat_n/mat_p = flaten mot lavere/høyere koordinat på tvers."""
    t = w['thick'] / 2
    sp = spans(w['lo'], w['hi'], w['openings'], z0, z1)
    for k, (a, b, bands, holed) in enumerate(sp):
        for h0, h1 in bands:
            full = not holed
            lo_face = (cap_lo if a <= w['lo'] + 1e-6 else reveal) if full else False
            hi_face = (cap_hi if b >= w['hi'] - 1e-6 else reveal) if full else False
            zn = reveal if (holed and h0 > z0 + 1e-6) else False
            zp = reveal if (holed and h1 < z1 - 1e-6) else (top if h1 >= z1 - 1e-6 else False)
            if w['along'] == 'x':
                m.bx(tag, a, b, w['at'] - t, w['at'] + t, h0, h1, mat_n, ucx=ucx, yn=mat_n, yp=mat_p, xn=lo_face, xp=hi_face, zn=zn, zp=zp)
            else:
                m.bx(tag, w['at'] - t, w['at'] + t, a, b, h0, h1, mat_n, ucx=ucx, xn=mat_n, xp=mat_p, yn=lo_face, yp=hi_face, zn=zn, zp=zp)


def panels(m, w, side, lo, hi, z0, z1, t, mat, tag='Lining', top=None):
    """Kledning/list på én veggflate (side +1/-1), klippet til [lo, hi], med utsparing for åpninger."""
    f = w['at'] + side * w['thick'] / 2
    n0, n1 = (f, f + t) if side > 0 else (f - t, f)
    ops = [o for o in w['openings']]
    if min(hi, w['hi']) - max(lo, w['lo']) < 1e-4:
        return
    for a, b, bands, holed in spans(max(lo, w['lo']), min(hi, w['hi']), ops, z0, z1):
        for h0, h1 in bands:
            kw = dict(zn=False, zp=(top or mat))
            if w['along'] == 'x':
                m.bx(tag, a, b, n0, n1, h0, h1, mat, **kw, **({'yn': False} if side > 0 else {'yp': False}))
            else:
                m.bx(tag, n0, n1, a, b, h0, h1, mat, **kw, **({'xn': False} if side > 0 else {'xp': False}))
