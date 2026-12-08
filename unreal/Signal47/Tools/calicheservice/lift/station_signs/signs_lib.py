"""Station signs (Caliche model lift): what geometry and paint share. Plain Python, no bpy, no numpy.

Atlas: regions in metres packed by a skyline; a region's s runs along +u and its t along +v (nothing is turned), so a
painter's height slopes are the normal map's red and green as they stand.
Mesh: faces as (points, uvs, slot), each given its UV as it is made. Units metres, Z up.
Every sign is modelled in its own frame: width along +X, its front looking down -Y, Z up.
"""
import math

PAD = 6


class Atlas:
    def __init__(self, name, width_px, height_px, density):
        self.name, self.W, self.H, self.density = name, width_px, height_px, density
        self.regions = {}
        self.sky = [0] * width_px

    def add(self, key, w_m, h_m, scale=1.0, kind=None, **info):
        w = int(math.ceil(w_m * self.density * scale)) + 2 * PAD
        h = int(math.ceil(h_m * self.density * scale)) + 2 * PAD
        assert w <= self.W, (key, w)
        best = None
        for x in range(0, self.W - w + 1, 4):
            y = max(self.sky[x:x + w])
            if best is None or y < best[0]:
                best = (y, x)
        y, x = best
        assert y + h <= self.H, ('atlas full', self.name, key, w, h, y)
        for i in range(x, x + w):
            self.sky[i] = y + h
        r = dict(key=key, x=x + PAD, y=y + PAD, w_px=w - 2 * PAD, h_px=h - 2 * PAD, w=w_m, h=h_m,
                 ppm=self.density * scale, kind=kind or key, **info)
        self.regions[key] = r
        return r

    def uv(self, key, s, t):
        """Atlas uv (v up) of a point s, t metres into a region (t = 0 at its lower edge)."""
        r = self.regions[key]
        return ((r['x'] + s * r['ppm']) / self.W, 1.0 - (r['y'] + r['h_px'] - t * r['ppm']) / self.H)

    def fill(self):
        return sum((r['w_px'] + 2 * PAD) * (r['h_px'] + 2 * PAD) for r in self.regions.values()) / float(self.W * self.H)


# ------------------------------------------------------------------ vectors
def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def unit(a):
    n = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2])
        n[1] += (a[2] - b[2]) * (a[0] + b[0])
        n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return tuple(n)


def centroid(pts):
    return tuple(sum(p[k] for p in pts) / len(pts) for k in range(3))


def rot_z(p, deg, about=(0.0, 0.0, 0.0)):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    x, y = p[0] - about[0], p[1] - about[1]
    return (about[0] + x * c - y * s, about[1] + x * s + y * c, p[2])


def rot_x(p, deg, about=(0.0, 0.0, 0.0)):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    y, z = p[1] - about[1], p[2] - about[2]
    return (p[0], about[1] + y * c - z * s, about[2] + y * s + z * c)


def rot_y(p, deg, about=(0.0, 0.0, 0.0)):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    x, z = p[0] - about[0], p[2] - about[2]
    return (about[0] + x * c + z * s, p[1], about[2] - x * s + z * c)


class Mesh:
    def __init__(self, name, slots):
        self.name, self.slots, self.faces = name, list(slots), []
        self.xf = None                       # an optional point transform applied to every face as it is added

    def face(self, pts, uvs, slot, out=None, away=None):
        """A polygon wound so that it faces `out` (a direction) or away from the point `away`."""
        pts, uvs = [tuple(p) for p in pts], [tuple(u) for u in uvs]
        if self.xf:
            pts = [self.xf(p) for p in pts]
            if out is not None:
                o = self.xf((0.0, 0.0, 0.0))
                out = sub(self.xf(out), o)
            if away is not None:
                away = self.xf(away)
        n = newell(pts)
        if dot(n, n) < 1e-20:
            return
        want = out if out is not None else sub(centroid(pts), away)
        if dot(n, want) < 0:
            pts, uvs = pts[::-1], uvs[::-1]
        self.faces.append((pts, uvs, self.slots.index(slot)))

    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)

    def bounds(self):
        ps = [p for f in self.faces for p in f[0]]
        return [min(p[k] for p in ps) for k in range(3)], [max(p[k] for p in ps) for k in range(3)]


# ------------------------------------------------------------------ shapes
def box(M, A, key, lo, hi, slot, skip=(), s0=0.0, t0=0.0, wrap=None):
    """An axis box, each face mapped flat into region `key` from (s0, t0). A trim region (painted to tile) takes any
    box; wrap = (w, h) folds the mapping back into a tile of that size."""
    x0, y0, z0 = lo
    x1, y1, z1 = hi
    faces = {
        '+x': ([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], (1, 0, 0), lambda p: (p[1] - y0, p[2] - z0)),
        '-x': ([(x0, y0, z0), (x0, y1, z0), (x0, y1, z1), (x0, y0, z1)], (-1, 0, 0), lambda p: (y1 - p[1], p[2] - z0)),
        '+y': ([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], (0, 1, 0), lambda p: (x1 - p[0], p[2] - z0)),
        '-y': ([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], (0, -1, 0), lambda p: (p[0] - x0, p[2] - z0)),
        '+z': ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], (0, 0, 1), lambda p: (p[0] - x0, p[1] - y0)),
        '-z': ([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], (0, 0, -1), lambda p: (p[0] - x0, y1 - p[1])),
    }
    for name, (pts, out, f) in faces.items():
        if name in skip:
            continue
        st = [f(p) for p in pts]
        if wrap:
            ms, mt = max(s for s, _ in st), max(t for _, t in st)
            ks, kt = min(1.0, wrap[0] / ms) if ms > 0 else 1.0, min(1.0, wrap[1] / mt) if mt > 0 else 1.0
            st = [(s * ks, t * kt) for s, t in st]
        M.face(pts, [A.uv(key, s0 + s, t0 + t) for s, t in st], slot, out=out)


def tube(M, A, key, centres, r, n, slot, s0=0.0, ref=(1.0, 0.0, 0.0), cap_start=False, cap_end=False, s_fit=None, t_fit=None, phase=0.0):
    """A round tube along centres; s along it from s0 (s_fit: squeezed into that length), t round it (t_fit: the
    region's height taken by the whole turn, else the true girth). Returns the rings."""
    rings, s_at = [], [s0]
    for i, c in enumerate(centres):
        a, b = centres[max(0, i - 1)], centres[min(len(centres) - 1, i + 1)]
        tan = unit(sub(b, a))
        rf = ref if abs(dot(tan, ref)) < 0.99 else ((0.0, 1.0, 0.0) if abs(tan[1]) < 0.9 else (0.0, 0.0, 1.0))
        u = unit(cross(tan, rf))
        v = cross(tan, u)
        rr = r[i] if isinstance(r, (list, tuple)) else r
        rings.append([add(c, add(mul(u, rr * math.cos(2 * math.pi * (k + phase) / n)), mul(v, rr * math.sin(2 * math.pi * (k + phase) / n)))) for k in range(n)])
        if i:
            d = sub(c, centres[i - 1])
            s_at.append(s_at[-1] + math.sqrt(dot(d, d)))
    if s_fit and s_at[-1] > s0:
        k = s_fit / (s_at[-1] - s0)
        s_at = [s0 + (s - s0) * k for s in s_at]
    rr0 = max(r) if isinstance(r, (list, tuple)) else r
    girth = t_fit if t_fit else 2 * math.pi * rr0
    for i in range(len(centres) - 1):
        for k in range(n):
            k2 = (k + 1) % n
            pts = [rings[i][k], rings[i + 1][k], rings[i + 1][k2], rings[i][k2]]
            t0, t1 = girth * k / n, girth * (k + 1) / n
            uvs = [A.uv(key, s_at[i], t0), A.uv(key, s_at[i + 1], t0), A.uv(key, s_at[i + 1], t1), A.uv(key, s_at[i], t1)]
            M.face(pts, uvs, slot, away=mul(add(centres[i], centres[i + 1]), 0.5))
    if cap_start:
        M.face(rings[0], [A.uv(key, s_at[0], 0.0)] * n, slot, out=unit(sub(centres[0], centres[1])))
    if cap_end:
        M.face(rings[-1], [A.uv(key, s_at[-1], 0.0)] * n, slot, out=unit(sub(centres[-1], centres[-2])))
    return rings


def lathe(M, A, key, profile, n, slot, axis_at=(0.0, 0.0, 0.0), s_span=None, t0=0.0, flip=False, arc=1.0, xform=None):
    """Turn a profile [(radius, z), ...] round the Z axis at axis_at. s runs round (0..s_span, default the widest
    girth), t runs along the profile from t0. xform(p) places each point afterwards."""
    rmax = max(p[0] for p in profile)
    span = s_span if s_span else 2 * math.pi * rmax
    t_at = [t0]
    for a, b in zip(profile[:-1], profile[1:]):
        t_at.append(t_at[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    steps = n if arc >= 1.0 else max(1, int(round(n * arc)))

    def pt(i, k):
        ang = 2 * math.pi * arc * k / steps
        p = (axis_at[0] + profile[i][0] * math.cos(ang), axis_at[1] + profile[i][0] * math.sin(ang), axis_at[2] + profile[i][1])
        return xform(p) if xform else p
    for i in range(len(profile) - 1):
        for k in range(steps):
            k2 = k + 1
            pts = [pt(i, k), pt(i + 1, k), pt(i + 1, k2), pt(i, k2)]
            sa, sb = span * k / steps, span * k2 / steps
            uvs = [A.uv(key, sa, t_at[i]), A.uv(key, sa, t_at[i + 1]), A.uv(key, sb, t_at[i + 1]), A.uv(key, sb, t_at[i])]
            ra, rb = profile[i], profile[i + 1]
            # the outward side of a profile walked upwards is away from the axis
            mid_r = (ra[0] + rb[0]) / 2
            ang = 2 * math.pi * arc * (k + 0.5) / steps
            nrm = (rb[1] - ra[1], -(rb[0] - ra[0]))            # (radial, z) normal of the profile segment
            if flip:
                nrm = (-nrm[0], -nrm[1])
            o = (nrm[0] * math.cos(ang), nrm[0] * math.sin(ang), nrm[1])
            if xform:
                z = xform((0.0, 0.0, 0.0))
                o = sub(xform(o), z)
            if len({pts[0], pts[3]}) == 1:
                pts, uvs = pts[:3], uvs[:3]
            elif len({pts[1], pts[2]}) == 1:
                pts, uvs = [pts[0], pts[1], pts[3]], [uvs[0], uvs[1], uvs[3]]
            xf, M.xf = M.xf, None
            M.face(pts, uvs, slot, out=o)
            M.xf = xf


def plane(M, A, key, origin, ux, uy, w, h, slot, out, s0=0.0, t0=0.0, flip_s=False, cuts_s=None, cuts_t=None):
    """A flat panel from origin along ux (w) and uy (h), mapped s, t = metres along them (flip_s: s runs backwards,
    for a face seen from behind). cuts: extra edges, so a part can be bent or given another slot."""
    ss = sorted(set([0.0, w] + [c for c in (cuts_s or []) if 0 < c < w]))
    ts = sorted(set([0.0, h] + [c for c in (cuts_t or []) if 0 < c < h]))
    for a0, a1 in zip(ss[:-1], ss[1:]):
        for b0, b1 in zip(ts[:-1], ts[1:]):
            pts = [add(origin, add(mul(ux, a), mul(uy, b))) for a, b in ((a0, b0), (a1, b0), (a1, b1), (a0, b1))]
            st = [(a, b) for a, b in ((a0, b0), (a1, b0), (a1, b1), (a0, b1))]
            if flip_s:
                st = [(w - a, b) for a, b in st]
            M.face(pts, [A.uv(key, s0 + a, t0 + b) for a, b in st], slot, out=out)


def hexnut(M, A, key, at, r, h, slot, axis='z', n=6):
    """A nut or bolt head: a prism on `axis` from `at`, mapped into a trim region."""
    ring = []
    for k in range(n):
        a = 2 * math.pi * (k + 0.5) / n
        ring.append((r * math.cos(a), r * math.sin(a)))

    def p(c, d):
        if axis == 'z':
            return (at[0] + c[0], at[1] + c[1], at[2] + d)
        if axis == 'y':
            return (at[0] + c[0], at[1] + d, at[2] + c[1])
        return (at[0] + d, at[1] + c[0], at[2] + c[1])
    mid = p((0, 0), h / 2)
    for k in range(n):
        a, b = ring[k], ring[(k + 1) % n]
        M.face([p(a, 0), p(b, 0), p(b, h), p(a, h)], [A.uv(key, 0.01, 0.01), A.uv(key, 0.03, 0.01), A.uv(key, 0.03, 0.03), A.uv(key, 0.01, 0.03)], slot, away=mid)
    M.face([p(c, h) for c in ring], [A.uv(key, 0.02 + c[0] * 0.5, 0.02 + c[1] * 0.5) for c in ring], slot, away=mid)
