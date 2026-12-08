"""Kjernen for janitor_kit: flater med egne UV-lapper i meter, pakking i atlas. Ren Python + numpy (går i Blender og i venv).

En flate er (punkter, lappnavn, uv i meter). En lapp (PATCH) er et rektangel w x h meter med materiale og maleparametre.
Lappene pakkes i ett 2K-atlas per sett ('A', 'B'); settet 'W' (vannflaten) males ikke og bruker 0..1 direkte.
UV-retning: u x v peker ut av den synlige siden (ingen speilede lapper), så høydekartet kan gjøres om til normalkart rett i atlaset.
LOD: bygg alt én gang med LOD = 0 (lappene registreres), så én gang med LOD = 1 (færre segmenter, samme lapper).
"""
import math
import numpy as np

TEX = 2048
PAD = 3
LOD = 0
REUSE = False          # True mens en variant av samme gjenstand bygges på nytt (samme lapper med vilje)
PATCH = {}
MESHES = {}


def S(n, lo=3):
    """Segmenttall for gjeldende LOD."""
    return n if LOD == 0 else max(lo, int(math.ceil(n * 0.5)))


def mat4(t=(0, 0, 0), r=(0, 0, 0)):
    rx, ry, rz = [math.radians(a) for a in r]
    cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
    Rx = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
    Ry = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    Rz = np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    M = np.eye(4)
    M[:3, :3] = Rz @ Ry @ Rx
    M[:3, 3] = t
    return M


class _At:
    def __init__(s, m, M): s.m, s.M = m, M
    def __enter__(s): s.m.stack.append(s.m.stack[-1] @ s.M)
    def __exit__(s, *a): s.m.stack.pop()


class Mesh:
    def __init__(s, name, tset, slot=None):
        s.name, s.set, s.slot = name, tset, slot
        s.faces = []
        s.stack = [np.eye(4)]
        s.ucx = []          # (min3, max3) bokser i meter
        s.info = {}

    def at(s, t=(0, 0, 0), r=(0, 0, 0), M=None):
        return _At(s, mat4(t, r) if M is None else M)

    def tf(s, P):
        M = s.stack[-1]
        return np.asarray(P, float) @ M[:3, :3].T + M[:3, 3]

    def add(s, pts, key, uvs):
        s.faces.append((s.tf(pts), key, [tuple(map(float, u)) for u in uvs]))


def mesh(name, tset, slot=None):
    m = Mesh(name, tset, slot)
    MESHES.setdefault(LOD, {})[name] = m
    return m


def patch(m, key, w, h, mat, su=1.0, sv=1.0, share=False, **paint):
    if key in PATCH:
        p = PATCH[key]
        assert LOD > 0 or REUSE or share or p['share'], 'lappen finnes: ' + key
        return p
    assert LOD == 0, 'LOD1 laget en ny lapp: ' + key
    p = dict(key=key, set=m.set, w=float(max(w, 1e-4)), h=float(max(h, 1e-4)), mat=mat, su=su, sv=sv, share=share, paint=paint, rects={}, decals=[])
    PATCH[key] = p
    return p


def decal(key, name, rect=None, **params):
    """Etikett eller trykk på en lapp: rect = (u0, v0, u1, v1) i meter, eller navnet på en boksflate."""
    if LOD > 0 or REUSE:
        return
    p = PATCH[key]
    if isinstance(rect, str):
        rect = p['rects'][rect]
    if rect is None:
        rect = (0, 0, p['w'], p['h'])
    p['decals'].append((name, tuple(rect), params))


def _n(v):
    v = np.asarray(v, float)
    l = np.linalg.norm(v)
    return v / l if l > 1e-12 else v


# ---------- løkker ----------
def ring(r, z, n, a0=90.0, c=(0, 0), ry=None):
    """Sirkel i xy-planet, mot klokka sett ovenfra, sømmen bak (+y)."""
    ry = r if ry is None else ry
    return [(c[0] + r * math.cos(math.radians(a0 + 360.0 * i / n)), c[1] + ry * math.sin(math.radians(a0 + 360.0 * i / n)), z) for i in range(n)]


def rrect(sx, sy, rad, z, k, c=(0, 0)):
    """Avrundet rektangel, mot klokka sett ovenfra, start midt på baksiden (+y). 1 + 4(k+1) punkter."""
    hx, hy = sx / 2, sy / 2
    rad = min(rad, hx, hy)
    pts = [(c[0], c[1] + hy, z)]
    for cx, cy, a0 in ((-hx + rad, hy - rad, 90), (-hx + rad, -hy + rad, 180), (hx - rad, -hy + rad, 270), (hx - rad, hy - rad, 0)):
        for i in range(k + 1):
            a = math.radians(a0 + 90.0 * i / max(k, 1)) if k else math.radians(a0 + 45)
            rr = rad if k else rad * math.sqrt(2)
            pts.append((c[0] + cx + rr * math.cos(a), c[1] + cy + rr * math.sin(a), z))
    return pts


def spline(pts, per=3):
    """Catmull-Rom gjennom punktene, per delstykker per segment."""
    P = [np.asarray(p, float) for p in pts]
    Q = [P[0]] + P + [P[-1]]
    out = []
    for i in range(1, len(Q) - 2):
        p0, p1, p2, p3 = Q[i - 1], Q[i], Q[i + 1], Q[i + 2]
        for j in range(per):
            t = j / per
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(P[-1])
    return out


# ---------- primitiver ----------
def loft(m, key, loops, mat, closed=True, flip=False, vs=None, **kw):
    """Flate mellom løkker med like mange punkter. u langs løkka, v fra løkke til løkke. Gir v-verdiene i lappens meter."""
    L = [np.asarray(l, float) for l in loops]
    n = len(L[0])
    assert all(len(l) == n for l in L), key

    def cum(l):
        q = np.vstack([l, l[:1]]) if closed else l
        return np.concatenate([[0.0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    cs = [cum(l) for l in L]
    ref = max(cs, key=lambda c: c[-1])
    W = ref[-1]
    uf = ref / W
    if vs is None:
        d = [max(1e-6, float(np.linalg.norm(L[j + 1] - L[j], axis=1).mean())) for j in range(len(L) - 1)]
        vs = np.concatenate([[0.0], np.cumsum(d)])
    vs = np.asarray(vs, float)
    H = vs[-1]
    p = patch(m, key, W, H, mat, **kw)
    cols = n if closed else n - 1
    for j in range(len(L) - 1):
        for i in range(cols):
            i2 = (i + 1) % n
            pts = [L[j][i], L[j][i2], L[j + 1][i2], L[j + 1][i]]
            u0, u1 = uf[i] * p['w'], uf[i + 1] * p['w']
            v0, v1 = vs[j] / H * p['h'], vs[j + 1] / H * p['h']
            uv = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
            if flip:
                pts = pts[::-1]
                uv = [(p['w'] - u, v) for u, v in uv[::-1]]
            m.add(pts, key, uv)
    return vs / H * p['h']


def lathe(m, key, prof, n, mat, a0=90.0, **kw):
    """Dreid profil [(r, z)] rundt z. v = buelengden langs profilen."""
    vs = [0.0]
    for (r0, z0), (r1, z1) in zip(prof, prof[1:]):
        vs.append(vs[-1] + max(1e-6, math.hypot(r1 - r0, z1 - z0)))
    return loft(m, key, [ring(max(r, 0.0), z, S(n), a0) for r, z in prof], mat, vs=vs, **kw)


def tube(m, key, path, r, n, mat, caps=(False, False), loop=False, **kw):
    """Rør langs en bane. r kan være ett tall eller ett per punkt. loop: banen er lukket (første = siste)."""
    P = np.asarray(path, float)
    k = len(P)
    rr = np.full(k, float(r)) if np.isscalar(r) else np.asarray(r, float)
    full = np.concatenate([[0.0], np.cumsum(np.maximum(1e-6, np.linalg.norm(np.diff(P, axis=0), axis=1)))])
    if LOD > 0 and k > 3:
        idx = sorted(set(range(0, k, 2)) | {k - 1})
        P, rr, full, k = P[idx], rr[idx], full[idx], len(idx)
    tang = []
    for i in range(k):
        if loop:
            a, b = (P[1] if i == k - 1 else P[i + 1]), (P[k - 2] if i == 0 else P[i - 1])
        else:
            a, b = P[min(i + 1, k - 1)], P[max(i - 1, 0)]
        tang.append(_n(a - b))
    t0 = tang[0]
    a = np.array([0, 0, 1.0]) if abs(t0[2]) < 0.9 else np.array([1.0, 0, 0])
    nrm = _n(np.cross(np.cross(t0, a), t0))
    ns = S(n)
    loops = []
    for i in range(k):
        t = tang[i]
        nrm = _n(nrm - t * np.dot(nrm, t))
        b = np.cross(t, nrm)
        loops.append([P[i] + rr[i] * (math.cos(2 * math.pi * j / ns) * nrm + math.sin(2 * math.pi * j / ns) * b) for j in range(ns)])
    if loop:
        loops[-1] = loops[0]
    vs = loft(m, key, loops, mat, vs=full, **kw)
    p = PATCH[key]
    for end, on in ((0, caps[0]), (k - 1, caps[1])):
        if not on:
            continue
        Lp = loops[end]
        v = vs[end]
        vin = min(p['h'], rr[end]) if end == 0 else max(0.0, p['h'] - rr[end])
        for j in range(ns):
            j2 = (j + 1) % ns
            u0, u1 = p['w'] * j / ns, p['w'] * (j + 1) / ns
            tri = [P[end], Lp[j2], Lp[j]] if end == 0 else [P[end], Lp[j], Lp[j2]]
            uv = [((u0 + u1) / 2, vin), (u0, v), (u1, v)] if end == 0 else [((u0 + u1) / 2, vin), (u1, v), (u0, v)]
            m.add(tri, key, uv)
    return vs


def cap(m, key, loop, mat, flip=False, **kw):
    """Plan flate innenfor en løkke. Synlig side: mot klokka (eller med klokka når flip)."""
    L = np.asarray(loop, float)
    c = L.mean(0)
    nrm = np.zeros(3)
    for i in range(len(L)):
        a, b = L[i], L[(i + 1) % len(L)]
        nrm += np.cross(a - c, b - c)
    nrm = _n(nrm)
    if flip:
        nrm = -nrm
    e1 = np.array([1.0, 0, 0]) if abs(nrm[2]) > 0.9 else _n(np.cross([0, 0, 1.0], nrm))
    e1 = _n(e1 - nrm * np.dot(e1, nrm))
    e2 = np.cross(nrm, e1)
    a, b = (L - c) @ e1, (L - c) @ e2
    w, h = a.max() - a.min(), b.max() - b.min()
    p = patch(m, key, w, h, mat, **kw)
    uv = [((ai - a.min()) / w * p['w'], (bi - b.min()) / h * p['h']) for ai, bi in zip(a, b)]
    cuv = ((0 - a.min()) / w * p['w'], (0 - b.min()) / h * p['h'])
    n = len(L)
    if n <= 4:
        idx = list(range(n))[::-1] if flip else list(range(n))
        m.add([L[i] for i in idx], key, [uv[i] for i in idx])
        return p
    for i in range(n):
        i2 = (i + 1) % n
        if flip:
            m.add([c, L[i2], L[i]], key, [cuv, uv[i2], uv[i]])
        else:
            m.add([c, L[i], L[i2]], key, [cuv, uv[i], uv[i2]])
    return p


def quad(m, key, p0, eu, ev, mat, **kw):
    p0, eu, ev = np.asarray(p0, float), np.asarray(eu, float), np.asarray(ev, float)
    p = patch(m, key, np.linalg.norm(eu), np.linalg.norm(ev), mat, **kw)
    m.add([p0, p0 + eu, p0 + eu + ev, p0 + ev], key, [(0, 0), (p['w'], 0), (p['w'], p['h']), (0, p['h'])])
    return p


def box(m, key, size, mat, c=(0, 0, 0), bevel=0.0, top=True, bottom=True, back=True, st=1.0, sb=0.5, mat_tb=None, **kw):
    """Boks med senter c. Lapper: key.s (sidene rundt: front -y, høyre +x, bak +y, venstre -x), key.t (topp), key.b (bunn)."""
    X, Y, Z = size[0] / 2, size[1] / 2, size[2] / 2
    b = 0.0 if LOD > 0 else min(bevel, X * 0.45, Y * 0.45, Z * 0.45)
    c = np.asarray(c, float)
    su, sv = kw.pop('su', 1.0), kw.pop('sv', 1.0)
    BW = 2 * X if back else 0.0          # uten bakside (mot veggen) spares plassen i atlaset
    ps = patch(m, key + '.s', 2 * X + 4 * Y + BW, 2 * Z, mat, su=su, sv=sv, **kw)
    if not ps['rects']:
        ps['rects'] = dict(front=(0, 0, 2 * X, 2 * Z), right=(2 * X, 0, 2 * X + 2 * Y, 2 * Z), left=(2 * X + 2 * Y + BW, 0, 2 * X + 4 * Y + BW, 2 * Z))
        if back:
            ps['rects']['back'] = (2 * X + 2 * Y, 0, 4 * X + 2 * Y, 2 * Z)
    if top:
        pt = patch(m, key + '.t', 2 * X, 2 * Y, mat_tb or mat, su=su * st, sv=sv * st, **kw)
        pt['rects'] = dict(top=(0, 0, 2 * X, 2 * Y))
    if bottom:
        pb = patch(m, key + '.b', 2 * X, 2 * Y, mat_tb or mat, su=su * sb, sv=sv * sb, **kw)
        pb['rects'] = dict(bottom=(0, 0, 2 * X, 2 * Y))
    H = (X, Y, Z)

    def V(face, sg):
        """Punkt på flaten 'face' (akse) i hjørnet sg: de to andre koordinatene trukket inn med b."""
        return np.array([sg[i] * (H[i] - (b if i != face else 0.0)) for i in range(3)])

    def uvf(owner, sgn, p):
        x, y, z = p
        if owner == 1:
            return (key + '.s', (x + X, z + Z)) if sgn < 0 else (key + '.s', (2 * X + 2 * Y + (X - x), z + Z))
        if owner == 0:
            return (key + '.s', (2 * X + (y + Y), z + Z)) if sgn > 0 else (key + '.s', (2 * X + 2 * Y + BW + (Y - y), z + Z))
        return (key + '.t', (x + X, y + Y)) if sgn > 0 else (key + '.b', (x + X, Y - y))

    def emit(pts, owner, sgn):
        if (owner == 2 and ((sgn > 0 and not top) or (sgn < 0 and not bottom))) or (owner == 1 and sgn > 0 and not back):
            return
        pts = [np.asarray(p, float) for p in pts]
        cen = sum(pts) / len(pts)
        nrm = np.cross(pts[1] - pts[0], pts[2] - pts[0])
        if np.dot(nrm, cen) < 0:
            pts = pts[::-1]
        k = uvf(owner, sgn, pts[0])[0]
        m.add([p + c for p in pts], k, [uvf(owner, sgn, p)[1] for p in pts])
    for a in range(3):
        o = [i for i in range(3) if i != a]
        for s in (-1, 1):
            pts = []
            for s1, s2 in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                sg = [0, 0, 0]
                sg[a], sg[o[0]], sg[o[1]] = s, s1, s2
                pts.append(V(a, sg))
            emit(pts, a, s)
    if b > 0:
        for a, bb, cc in ((0, 1, 2), (0, 2, 1), (1, 2, 0)):
            for sa in (-1, 1):
                for sb_ in (-1, 1):
                    def sg(sc):
                        g = [0, 0, 0]
                        g[a], g[bb], g[cc] = sa, sb_, sc
                        return g
                    pts = [V(a, sg(-1)), V(a, sg(1)), V(bb, sg(1)), V(bb, sg(-1))]
                    if cc == 2:
                        emit(pts, 1, sa if a == 1 else sb_)
                    else:
                        emit(pts, 2, sa if a == 2 else sb_)
        for sx_ in (-1, 1):
            for sy_ in (-1, 1):
                for sz_ in (-1, 1):
                    g = [sx_, sy_, sz_]
                    emit([V(0, g), V(1, g), V(2, g)], 2, sz_)
    return key


def prism_x(m, key, poly, x, t, mat, **kw):
    """Plate i yz-planet (poly = [(y, z)] mot klokka sett fra +x), tykkelse t langs x. Lapper key (begge sider) og key.e (kanten)."""
    a = [(x + t / 2, y, z) for y, z in poly]
    b = [(x - t / 2, y, z) for y, z in poly]
    cap(m, key, a, mat, share=True, **kw)
    cap(m, key, b, mat, flip=True, share=True, **kw)
    loft(m, key + '.e', [b, a], mat, share=True, **kw)


# ---------- pakking ----------
def pack(tset, tex=TEX):
    """Hyllepakking med felles piksler per meter, funnet ved halvering. Gir ({key: (x, y, w, h)}, ppm)."""
    ps = [p for p in PATCH.values() if p['set'] == tset]

    def attempt(ppm):
        items = []
        for p in ps:
            pw = min(tex - 2 * PAD, max(6, int(math.ceil(p['w'] * ppm * p['su']))))
            ph = min(tex - 2 * PAD, max(6, int(math.ceil(p['h'] * ppm * p['sv']))))
            items.append((ph, pw, p['key']))
        items.sort(key=lambda t: (-t[0], -t[1], t[2]))
        sky = [(0, 0, tex)]          # silhuett: (x, y, bredde), sortert på x
        out = {}
        for ph, pw, k in items:
            W, Hh = pw + 2 * PAD, ph + 2 * PAD
            best = None
            for i, (sx, sy, sw) in enumerate(sky):
                if sx + W > tex:
                    break
                y, wleft, j = 0, W, i
                while wleft > 0 and j < len(sky):
                    y = max(y, sky[j][1])
                    wleft -= sky[j][2]
                    j += 1
                if wleft > 0 or y + Hh > tex:
                    continue
                if best is None or (y, sx) < best[:2]:
                    best = (y, sx, i)
            if best is None:
                return None
            y, x, i = best
            out[k] = (x + PAD, y + PAD, pw, ph)
            new, end = [(x, y + Hh, W)], x + W
            rest = []
            for sx, sy, sw in sky[i:]:
                if sx + sw <= end:
                    continue
                if sx < end:
                    rest.append((end, sy, sx + sw - end))
                else:
                    rest.append((sx, sy, sw))
            sky = sky[:i] + new + rest
        return out
    lo, hi, best = 40.0, 8000.0, None
    for _ in range(40):
        mid = (lo + hi) / 2
        r = attempt(mid)
        if r:
            best, lo = (r, mid), mid
        else:
            hi = mid
    assert best, 'atlaset ' + tset + ' er fullt'
    return best


def uv01(layout, key, u, v, tex=TEX):
    p = PATCH[key]
    if p['set'] == 'W':
        return (u / p['w'], v / p['h'])
    x, y, pw, ph = layout[key]
    return ((x + u / p['w'] * pw) / tex, 1.0 - (y + (1.0 - v / p['h']) * ph) / tex)
