# Bilheisen i verkstedet (Caliche Night Shift): geometri- og UV-verktoy. Ren Python (ingen bpy, ingen numpy), slik at samme modul
# brukes av build_car_lift.py (Blender) og lift_paint.py (maling utenfor Blender).
#
# Alle flater ligger i rektangulaere UV-kart ("chart") med kjent avbildning til 3D. Hvert kart har U x V = flatens normal (ikke speilet,
# ikke rotert i pakkingen), saa maleren kan regne normalkart rett fra en hoydeflate og legge slitasje der kantene er.
# Akser i alle nett (Blender, meter): X = byens x (ost), Y = -byens z, Z = opp. UE lokal (X, Y, Z) cm = (x, -y, z) * 100.
import math

TEX = 4096
GUT = 4                     # piksler mellom kart
X, Y, Z = (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)


def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def length(a): return math.sqrt(dot(a, a))
def unit(a):
    l = length(a)
    return (a[0] / l, a[1] / l, a[2] / l) if l > 1e-12 else (0.0, 0.0, 0.0)
def lerp(a, b, t): return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return tuple(n)


def perp_frame(d):
    """e1, e2 med e1 x e2 = d."""
    d = unit(d)
    a = X if abs(d[0]) < 0.9 else Y
    e1 = unit(cross(a, d))
    return e1, cross(d, e1), d


CH = {}                     # nokkel -> Chart (felles for LOD0 og LOD1)


class Chart:
    def __init__(s, key, mesh, w, h, mat, segs, dens, kind, meta):
        s.key, s.mesh, s.w, s.h, s.mat, s.segs, s.dens, s.kind, s.meta = key, mesh, w, h, mat, segs, dens, kind, meta
        s.x = s.y = s.W = s.H = 0

    def uv(s, st):
        return ((s.x + st[0] / s.w * s.W) / TEX, (s.y + st[1] / s.h * s.H) / TEX)


class Geo:
    def __init__(s, name, lod=0, floor=0.0):
        s.base, s.lod, s.floor = name, lod, floor
        s.name = name + ('_LOD1' if lod else '')
        s.faces, s.stack, s.prim, s.used, s.ucx = [], [((0.0, 0.0, 0.0), (X, Y, Z))], 0, set(), []

    def push(s, o=(0, 0, 0), yaw=0.0, basis=None):
        if basis is None:
            c, n = math.cos(yaw), math.sin(yaw)
            basis = ((c, n, 0.0), (-n, c, 0.0), Z)
        s.stack.append((s.P(o), tuple(s.D(b) for b in basis)))

    def pop(s): s.stack.pop()

    def P(s, p):
        o, B = s.stack[-1]
        return tuple(o[i] + p[0] * B[0][i] + p[1] * B[1][i] + p[2] * B[2][i] for i in range(3))

    def D(s, v):
        B = s.stack[-1][1]
        return tuple(v[0] * B[0][i] + v[1] * B[1][i] + v[2] * B[2][i] for i in range(3))

    def chart(s, k, w, h, mat, segs, dens=1.0, kind='ustrip', **meta):
        key = s.base + '/' + k
        assert key not in s.used, 'kart brukt to ganger: ' + key
        s.used.add(key)
        if key in CH:
            return CH[key]
        tsegs = [dict(s0=g['s0'], s1=g['s1'], o=s.P(g['o']), u=s.D(g['u']), v=s.D(g['v']), n=s.D(g['n'])) for g in segs]
        if 'path' in meta:
            meta['path'] = [s.P(p) for p in meta['path']]
        c = CH[key] = Chart(key, s.base, max(w, 1e-4), max(h, 1e-4), mat, tsegs, dens, kind, dict(meta, floor=s.floor))
        return c

    def face(s, pts, ch, sts, hint=None):
        pts, sts = list(pts), list(sts)
        if hint is not None and dot(newell(pts), hint) < 0:
            pts.reverse(); sts.reverse()
        s.faces.append(([s.P(p) for p in pts], ch, sts, s.prim))


def seg(s0, s1, o, u, v, n): return dict(s0=s0, s1=s1, o=o, u=u, v=v, n=n)


FACE_UV = {(0, 1): (Y, Z), (0, 0): ((0, -1.0, 0), Z), (1, 1): ((-1.0, 0, 0), Z), (1, 0): (X, Z), (2, 1): (X, Y), (2, 0): (X, (0, -1.0, 0))}
BITS = [(a, b, c) for a in (0, 1) for b in (0, 1) for c in (0, 1)]


def box(g, k, lo, hi, mat='enamel', bev=0.0, skip=(), dens=1.0, mats=None, fm=None, **meta):
    """Akseparallell boks med avfasede kanter (bev). Fasene ligger i randen av eierflatens kart. skip: '+x', '-z' osv."""
    g.prim += 1
    c = 0.0 if g.lod else bev
    cen = lerp(lo, hi, 0.5)

    def vert(bits, a):
        p = [hi[i] if bits[i] else lo[i] for i in range(3)]
        for i in range(3):
            if i != a:
                p[i] += -c if bits[i] else c
        return tuple(p)
    faces = {}
    for a in range(3):
        for side in (0, 1):
            nm = '-+'[side] + 'xyz'[a]
            if nm in skip:
                continue
            U, V = FACE_UV[(a, side)]
            P0 = tuple((hi[i] if side else lo[i]) if i == a else (lo[i] if (U[i] + V[i]) > 0 else hi[i]) for i in range(3))
            w = abs(dot(sub(hi, lo), U)); h = abs(dot(sub(hi, lo), V))
            n = tuple((1.0 if side else -1.0) if i == a else 0.0 for i in range(3))
            m = dict(meta); m.update((fm or {}).get(nm, {})); m.setdefault('bev', bev)
            ch = g.chart(k + '/' + nm, w, h, (mats or {}).get(nm, mat), [seg(0, w, P0, U, V, n)], m.pop('dens', dens), **m)
            faces[(a, side)] = (ch, P0, U, V, n)

    def st(f, p):
        d = sub(p, f[1])
        return (dot(d, f[2]), dot(d, f[3]))
    for (a, side), f in faces.items():
        vs = [vert(b, a) for b in BITS if b[a] == side]
        ss = [st(f, p) for p in vs]
        cs, ct = sum(x[0] for x in ss) / 4, sum(x[1] for x in ss) / 4
        order = sorted(range(4), key=lambda i: math.atan2(ss[i][1] - ct, ss[i][0] - cs))
        g.face([vs[i] for i in order], f[0], [ss[i] for i in order], f[4])
    if c > 0:
        for e in range(3):
            b, cx = [i for i in range(3) if i != e]
            for sb in (0, 1):
                for sc in (0, 1):
                    owner = faces.get((b, sb)) or faces.get((cx, sc))
                    if not owner:
                        continue
                    b0 = [0, 0, 0]; b0[b] = sb; b0[cx] = sc
                    b1 = list(b0); b1[e] = 1
                    pts = [vert(b0, b), vert(b1, b), vert(b1, cx), vert(b0, cx)]
                    g.face(pts, owner[0], [st(owner, p) for p in pts], sub(lerp(pts[0], pts[2], 0.5), cen))
        for bits in BITS:
            owner = next((faces[(a, bits[a])] for a in range(3) if (a, bits[a]) in faces), None)
            if not owner:
                continue
            pts = [vert(bits, a) for a in range(3)]
            g.face(pts, owner[0], [st(owner, p) for p in pts], sub(pts[0], cen))


def lathe(g, k, base, axis, prof, n, mat='steel', mats=None, dens=1.0, densf=None, **meta):
    """Dreid profil [(r, z)...] om aksen fra base. Profilen gaar slik at utsiden er til hoyre: normal = (dz, -dr)."""
    g.prim += 1
    e1, e2, d = perp_frame(axis)
    if g.lod:
        n = max(6, n // 2) if n > 6 else n

    def P(r, z, j):
        a = 2 * math.pi * (j % n) / n
        return add(add(base, mul(d, z)), add(mul(e1, r * math.cos(a)), mul(e2, r * math.sin(a))))
    for i in range(len(prof) - 1):
        (r0, z0), (r1, z1) = prof[i], prof[i + 1]
        if r0 <= 0 and r1 <= 0:
            continue
        dr, dz = r1 - r0, z1 - z0
        L = math.hypot(dr, dz)
        m = mats[i] if mats else mat
        dn = densf[i] if densf else dens
        if m is None:
            continue
        R = max(r0, r1)
        if abs(dz) >= abs(dr):
            w = 2 * math.pi * R
            segs = []
            for j in range(n):
                a0, a1 = P(r0 or r1, z0, j), P(r0 or r1, z0, j + 1)
                u = unit(sub(a1, a0))
                v = unit(sub(lerp(P(r1, z1, j), P(r1, z1, j + 1), 0.5), lerp(P(r0, z0, j), P(r0, z0, j + 1), 0.5)))
                segs.append(seg(j * w / n, (j + 1) * w / n, P(r0, z0, j), u, v, unit(cross(u, v))))
            ch = g.chart('%s/s%d' % (k, i), w, L, m, segs, dn, **dict(meta, round=R))
            for j in range(n):
                pts = [P(r0, z0, j), P(r0, z0, j + 1), P(r1, z1, j + 1), P(r1, z1, j)]
                sts = [(j * w / n, 0), ((j + 1) * w / n, 0), ((j + 1) * w / n, L), (j * w / n, L)]
                if r0 <= 0: pts, sts = pts[1:], [((j + 0.5) * w / n, 0)] + sts[2:]
                elif r1 <= 0: pts, sts = pts[:3], sts[:2] + [((j + 0.5) * w / n, L)]
                g.face(pts, ch, sts)
        else:
            sign = 1.0 if dr < 0 else -1.0
            U, V = e1, mul(e2, sign)
            c0 = add(base, mul(d, z0))
            o = sub(sub(c0, mul(U, R)), mul(V, R))
            ch = g.chart('%s/f%d' % (k, i), 2 * R, 2 * R, m, [seg(0, 2 * R, o, U, V, mul(d, sign))], dn, **dict(meta, disc=(min(r0, r1), R)))
            for j in range(n):
                pts = [P(r0, z0, j), P(r0, z0, j + 1), P(r1, z1, j + 1), P(r1, z1, j)]
                if r0 <= 0: pts = pts[1:]
                elif r1 <= 0: pts = pts[:3]
                g.face(pts, ch, [(dot(sub(p, o), U), dot(sub(p, o), V)) for p in pts])


def cyl(g, k, a, b, r, n, mat='steel', caps=(True, True), dens=1.0, **meta):
    L = length(sub(b, a))
    prof = ([(0, 0)] if caps[0] else []) + [(r, 0), (r, L)] + ([(0, L)] if caps[1] else [])
    lathe(g, k, a, sub(b, a), prof, n, mat, dens=dens, **meta)


def catmull(path, sub_n):
    if sub_n <= 1 or len(path) < 3:
        return list(path)
    P = [path[0]] + list(path) + [path[-1]]
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for q in range(sub_n):
            t = q / sub_n
            out.append(tuple(0.5 * ((2 * p1[c]) + (-p0[c] + p2[c]) * t + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t * t + (-p0[c] + 3 * p1[c] - 3 * p2[c] + p3[c]) * t ** 3) for c in range(3)))
    out.append(path[-1])
    return out


def tube(g, k, path, r, n, mat='hose', dens=1.0, smooth=1, **meta):
    """Roer langs en bane. Kartet er rullet ut: U rundt, V langs. LOD1 bruker banens egne punkter og faerre sider."""
    g.prim += 1
    full = catmull(path, smooth)
    pts = list(path) if g.lod else full
    if g.lod:
        n = max(3, n // 2)
    def lens(pp):
        out = [0.0]
        for i in range(1, len(pp)):
            out.append(out[-1] + length(sub(pp[i], pp[i - 1])))
        return out
    Ltot = lens(full)[-1]
    cum = lens(pts)
    cum = [c * Ltot / cum[-1] for c in cum]
    w = 2 * math.pi * r
    e1, e2, _ = perp_frame(sub(pts[1], pts[0]))
    ch = g.chart(k, w, Ltot, mat, [seg(0, w, pts[0], e1, unit(sub(pts[1], pts[0])), e2)], dens, kind='vpath', path=list(full), **dict(meta, round=r))
    rings = []
    for i, p in enumerate(pts):
        t = unit(sub(pts[min(i + 1, len(pts) - 1)], pts[max(i - 1, 0)]))
        e1 = unit(sub(e1, mul(t, dot(e1, t))))
        e2 = cross(t, e1)
        rings.append([add(p, add(mul(e1, r * math.cos(2 * math.pi * j / n)), mul(e2, r * math.sin(2 * math.pi * j / n)))) for j in range(n)])
    for i in range(len(pts) - 1):
        for j in range(n):
            j1 = (j + 1) % n
            g.face([rings[i][j], rings[i][j1], rings[i + 1][j1], rings[i + 1][j]], ch,
                   [(j * w / n, cum[i]), ((j + 1) * w / n, cum[i]), ((j + 1) * w / n, cum[i + 1]), (j * w / n, cum[i + 1])])


def prof(g, k, pts, E, e0, e1, mat='enamel', dens=1.0, hint=None, **meta):
    """Aapen profil (3D-punkter i ett plan) trukket langs E fra e0 til e1. Normalen er u x E; hint snur rekkefolgen om den peker feil."""
    g.prim += 1
    pts = list(pts)
    if hint is not None and dot(cross(sub(pts[1], pts[0]), E), hint) < 0:
        pts.reverse()
    s, segs = [0.0], []
    for i in range(len(pts) - 1):
        u = unit(sub(pts[i + 1], pts[i]))
        s.append(s[-1] + length(sub(pts[i + 1], pts[i])))
        segs.append(seg(s[i], s[i + 1], add(pts[i], mul(E, e0)), u, E, unit(cross(u, E))))
    h = e1 - e0
    ch = g.chart(k, s[-1], h, mat, segs, dens, folds=s[1:-1], **meta)
    for i in range(len(pts) - 1):
        a, b = add(pts[i], mul(E, e0)), add(pts[i + 1], mul(E, e0))
        g.face([a, b, add(b, mul(E, h)), add(a, mul(E, h))], ch, [(s[i], 0), (s[i + 1], 0), (s[i + 1], h), (s[i], h)])
    return ch


def quad(g, k, center, n, up, w, h, mat, dens=1.0, **meta):
    """Flat plate (merke, skilt) med normal n og oppretning up."""
    g.prim += 1
    U = cross(up, n)
    o = sub(sub(center, mul(U, w / 2)), mul(up, h / 2))
    ch = g.chart(k, w, h, mat, [seg(0, w, o, U, up, n)], dens, **meta)
    g.face([o, add(o, mul(U, w)), add(add(o, mul(U, w)), mul(up, h)), add(o, mul(up, h))], ch, [(0, 0), (w, 0), (w, h), (0, h)])


def slab(g, k, poly, n, thick, mat='enamel', dens=1.0, back=True, **meta):
    """Plan mangekant (mot klokka sett fra n) med tykkelse bakover."""
    g.prim += 1
    n = unit(n)
    U = unit(sub(poly[1], poly[0])); V = cross(n, U)
    us = [dot(sub(p, poly[0]), U) for p in poly]; vs = [dot(sub(p, poly[0]), V) for p in poly]
    u0, v0, w, h = min(us), min(vs), max(us) - min(us), max(vs) - min(vs)
    o = add(poly[0], add(mul(U, u0), mul(V, v0)))
    ch = g.chart(k + '/f', w, h, mat, [seg(0, w, o, U, V, n)], dens, **meta)
    g.face(poly, ch, [(us[i] - u0, vs[i] - v0) for i in range(len(poly))])
    bp = [sub(p, mul(n, thick)) for p in poly]
    if back:
        ob = add(sub(o, mul(n, thick)), mul(V, h))
        ch = g.chart(k + '/b', w, h, mat, [seg(0, w, ob, U, mul(V, -1), mul(n, -1))], dens, **meta)
        g.face(bp[::-1], ch, [(us[i] - u0, h - (vs[i] - v0)) for i in range(len(poly))][::-1])
    s, segs = [0.0], []
    for i in range(len(poly)):
        a, b = bp[i], bp[(i + 1) % len(poly)]
        u = unit(sub(b, a))
        s.append(s[-1] + length(sub(b, a)))
        segs.append(seg(s[i], s[i + 1], a, u, n, cross(u, n)))
    ch = g.chart(k + '/e', s[-1], thick, mat, segs, dens, **meta)
    for i in range(len(poly)):
        j = (i + 1) % len(poly)
        g.face([bp[i], bp[j], poly[j], poly[i]], ch, [(s[i], 0), (s[i + 1], 0), (s[i + 1], thick), (s[i], thick)])


# ---------------------------------------------------------------- pakking (skyline, ingen rotasjon)
def _try_pack(rects, S):
    sky = [[0, 0, S]]
    out = {}
    for key, w, h in rects:
        best = None
        for i in range(len(sky)):
            x = sky[i][0]
            if x + w > S:
                break
            y, ww, j = 0, w, i
            while ww > 0:
                y = max(y, sky[j][1]); ww -= sky[j][2]; j += 1
            if y + h > S:
                continue
            if best is None or y < best[0]:
                best = (y, x, i)
        if best is None:
            return None
        y, x, i = best
        out[key] = (x, y)
        new = [x, y + h, w]
        end = x + w
        j = i
        while j < len(sky) and sky[j][0] + sky[j][2] <= end:
            j += 1
        tail = sky[j:]
        if tail and tail[0][0] < end:
            tail[0] = [end, tail[0][1], tail[0][0] + tail[0][2] - end]
        sky = sky[:i] + [new] + tail
    return out


def pack(charts, S=TEX):
    """Finner den storste tettheten (px/m) der alle kartene faar plass, og setter x, y, W, H paa hvert kart."""
    def rects(D):
        r = []
        for c in charts:
            W, H = max(4, int(math.ceil(c.w * D * c.dens))), max(4, int(math.ceil(c.h * D * c.dens)))
            r.append((c.key, W + GUT, H + GUT))
        r.sort(key=lambda t: (-t[2], -t[1], t[0]))
        return r
    lo, hi, best = 100.0, 2400.0, None
    for _ in range(22):
        D = (lo + hi) / 2
        res = _try_pack(rects(D), S)
        if res:
            lo, best = D, (D, res)
        else:
            hi = D
    D, res = best
    by = {c.key: c for c in charts}
    for key, w, h in rects(D):
        c = by[key]
        c.x, c.y, c.W, c.H = res[key][0] + GUT // 2, res[key][1] + GUT // 2, w - GUT, h - GUT
    return D


def mesh_data(g):
    """Sveiser hjorner per primitiv. Gir verts, flater (indekser) og UV per flatehjorne."""
    idx, verts, faces, uvs = {}, [], [], []
    for pts, ch, sts, prim in g.faces:
        f = []
        for p in pts:
            key = (prim, round(p[0], 5), round(p[1], 5), round(p[2], 5))
            if key not in idx:
                idx[key] = len(verts); verts.append(p)
            f.append(idx[key])
        if len(set(f)) < 3:
            continue
        faces.append(f)
        uvs.append([ch.uv(st) for st in sts])
    return verts, faces, uvs


def tri_count(g):
    return sum(len(f[0]) - 2 for f in g.faces)
