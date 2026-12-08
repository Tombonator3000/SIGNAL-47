# Pumpeoya paa forplassen i Caliche (MODEL-PLAN punkt 9): geometri og UV-kart fra tall. Ren Python (ingen bpy, ingen numpy),
# slik at samme modul brukes av build_pump_island.py (Blender), pump_paint.py (maling) og pump_soft.py (kontrollbilder).
#
# Akser i alle nett (Blender, meter): X = byens x (ost), Y = -byens z (nord; byens +z er sor), Z = opp.
# Etter import (import_recipe.import_mesh): UE lokal (X, Y, Z) cm = (x, -y, z) * 100 = byens (dx, dz, dy) * 100, ingen rotasjon.
import math

# ---------------------------------------------------------------- bakken (forplassens betong slik spillet har den)
# Tallene er forplassens hoydenett fra stasjonens egen kilde (~/Assets/signal47-free/own/gas_station/src/gs_ground.py, Toms arbeid).
AX = [-17.6, -15.89, -14.17, -12.46, -10.74, -9.03, -7.31, -5.6]
AZ0 = 2040
AY = [
    [4.156, 4.264, 4.264, 4.264, 4.264, 4.264, 4.264, 4.284], [4.162, 4.264, 4.264, 4.264, 4.264, 4.264, 4.264, 4.284],
    [4.167, 4.264, 4.264, 4.264, 4.264, 4.264, 4.264, 4.284], [4.172, 4.265, 4.265, 4.265, 4.265, 4.265, 4.265, 4.285],
    [4.178, 4.272, 4.271, 4.271, 4.271, 4.271, 4.271, 4.292], [4.181, 4.285, 4.284, 4.283, 4.283, 4.282, 4.283, 4.304],
    [4.217, 4.305, 4.303, 4.302, 4.301, 4.301, 4.301, 4.322], [4.252, 4.332, 4.329, 4.327, 4.326, 4.325, 4.326, 4.347],
    [4.288, 4.365, 4.362, 4.359, 4.358, 4.357, 4.357, 4.378], [4.322, 4.406, 4.402, 4.399, 4.397, 4.396, 4.395, 4.416],
    [4.354, 4.455, 4.449, 4.446, 4.443, 4.441, 4.441, 4.461], [4.427, 4.510, 4.504, 4.500, 4.496, 4.494, 4.493, 4.513],
    [4.499, 4.573, 4.566, 4.561, 4.557, 4.554, 4.552, 4.572], [4.572, 4.643, 4.635, 4.629, 4.624, 4.621, 4.619, 4.638],
    [4.643, 4.720, 4.712, 4.704, 4.699, 4.694, 4.692, 4.710], [4.710, 4.804, 4.794, 4.786, 4.780, 4.775, 4.771, 4.789],
    [4.814, 4.894, 4.884, 4.875, 4.867, 4.862, 4.857, 4.874], [4.918, 4.990, 4.979, 4.969, 4.961, 4.955, 4.949, 4.966],
    [5.022, 5.093, 5.080, 5.070, 5.061, 5.053, 5.047, 5.062], [5.125, 5.200, 5.186, 5.175, 5.165, 5.157, 5.150, 5.164],
    [5.224, 5.311, 5.297, 5.285, 5.274, 5.265, 5.257, 5.271], [5.346, 5.427, 5.412, 5.399, 5.387, 5.377, 5.368, 5.381],
    [5.469, 5.546, 5.530, 5.516, 5.503, 5.492, 5.483, 5.494], [5.592, 5.668, 5.651, 5.636, 5.622, 5.610, 5.600, 5.610],
    [5.713, 5.790, 5.773, 5.757, 5.743, 5.730, 5.718, 5.728], [5.831, 5.914, 5.896, 5.879, 5.864, 5.850, 5.838, 5.846],
]


def ground(x, z):
    """Forplassens overflate i byens meter (x er byens x, altsaa tre-verden minus 8000)."""
    x = min(max(x, AX[0]), AX[-1])
    z = min(max(z, AZ0), AZ0 + 2 * (len(AY) - 1))
    i = 0
    while i < len(AX) - 2 and AX[i + 1] <= x:
        i += 1
    j = max(0, min(len(AY) - 2, int((z - AZ0) // 2)))
    fx, fz = (x - AX[i]) / (AX[i + 1] - AX[i]), (z - AZ0 - 2 * j) / 2.0
    a, b, c, d = AY[j][i], AY[j][i + 1], AY[j + 1][i], AY[j + 1][i + 1]
    return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz


# ---------------------------------------------------------------- dagens maal (gas_station.py, S47MidnightStation.cpp)
IX_TOWN, IX = -10.25, 7989.75            # oyas midtlinje (byens x / tre-verdenens x); IslandX i koden
ISL_Z0, ISL_Z1, ISL_HW = 2046.6, 2063.4, 0.8
ISL_ZC = (ISL_Z0 + ISL_Z1) / 2           # 2055.0
ISL_TOP = 0.24                           # oyas topp over forplassen
PUMP_Z = (2052.4, 2057.6)                # REGULAR (PumpService/PumpService2), den andre pumpa
ISL_Y0 = ground(IX_TOWN, ISL_ZC)         # oyas pivot: forplassen midt under oya


def isl(z):
    return ground(IX_TOWN, z) + ISL_TOP


# ---------------------------------------------------------------- vektorer
def add(*v): return tuple(sum(c) for c in zip(*v))
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def length(a): return math.sqrt(dot(a, a))
def unit(a):
    l = length(a)
    return (a[0] / l, a[1] / l, a[2] / l) if l > 1e-12 else (0.0, 0.0, 0.0)
X, Y, Z = (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)
ID = ((0.0, 0.0, 0.0), X, Y, Z)
SQ2 = math.sqrt(2.0)


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return tuple(n)


class Chart:
    def __init__(s, key, kind, typ, dens, meta):
        s.key, s.kind, s.typ, s.dens, s.meta = key, kind, typ, dens, meta
        s.b = [1e9, -1e9, 1e9, -1e9]      # umin, umax, vmin, vmax (meter)
        s.rect = None                     # x0, y0 (piksler fra venstre/bunn), skala px/m
        s.geo = None

    def uv(s, u, v, W, H):
        x0, y0, sc = s.rect
        return ((x0 + (u - s.b[0]) * sc) / W, (y0 + (v - s.b[2]) * sc) / H)


class Geo:
    """Flater med UV i meter per kart. Hvert kart blir et rektangel i atlaset; ingen overlapp."""
    def __init__(s, name, pre, lod=0):
        s.name, s.pre, s.lod, s.charts, s.faces, s.info = name, pre, lod, {}, [], {}

    def chart(s, key, kind, typ, dens=1.0, **meta):
        key = s.pre + key
        assert key not in s.charts, key
        c = s.charts[key] = Chart(key, kind, typ, dens, meta)
        c.geo = s.name
        return c

    def face(s, ch, pts, uvs, mat=0, nh=None):
        P, U = [], []
        for p, q in zip(pts, uvs):
            if P and length(sub(p, P[-1])) < 1e-7:
                continue
            P.append(p); U.append(q)
        if len(P) > 1 and length(sub(P[0], P[-1])) < 1e-7:
            P.pop(); U.pop()
        if len(P) < 3:
            return
        a = 0.0
        for i in range(len(U)):
            (u0, v0), (u1, v1) = U[i], U[(i + 1) % len(U)]
            a += u0 * v1 - u1 * v0
        assert a > -1e-12, ('speilvendt UV', ch.key, a)
        if a < 1e-11:
            return
        if nh is not None:
            assert dot(newell(P), nh) > 0, ('flaten vender feil vei', ch.key)
        for u, v in U:
            ch.b = [min(ch.b[0], u), max(ch.b[1], u), min(ch.b[2], v), max(ch.b[3], v)]
        s.faces.append((P, U, ch, mat))

    def tris(s):
        return sum(len(f[0]) - 2 for f in s.faces)

    def bounds(s):
        lo = [min(p[i] for f in s.faces for p in f[0]) for i in range(3)]
        hi = [max(p[i] for f in s.faces for p in f[0]) for i in range(3)]
        return lo, hi


# ---------------------------------------------------------------- byggeklosser
def poly(g, key, kind, pts, dens=1.0, mat=0, up=Z, nh=None, ch=None, **meta):
    """Plan flate (hjornene mot klokka sett utenfra). Eget plant kart, eller et kart som finnes (samme plan)."""
    n = unit(newell(pts))
    if ch is None:
        vd = sub(up, mul(n, dot(up, n)))
        if length(vd) < 1e-6:
            vd = sub(Y, mul(n, dot(Y, n)))
        vd = unit(vd)
        ch = g.chart(key, kind, 'planar', dens, O=pts[0], ud=cross(vd, n), vd=vd, **meta)
    O, ud, vd = ch.meta['O'], ch.meta['ud'], ch.meta['vd']
    g.face(ch, pts, [(dot(sub(p, O), ud), dot(sub(p, O), vd)) for p in pts], mat, nh if nh is not None else None)
    return ch


def quadp(g, key, kind, O, ud, vd, w, h, dens=1.0, mat=0, **meta):
    """Rektangel fra O langs ud (seerens hoyre) og vd (opp); normalen er ud x vd."""
    ch = g.chart(key, kind, 'planar', dens, O=O, ud=ud, vd=vd, **meta)
    g.face(ch, [O, add(O, mul(ud, w)), add(O, mul(ud, w), mul(vd, h)), add(O, mul(vd, h))], [(0, 0), (w, 0), (w, h), (0, h)], mat, cross(ud, vd))
    return ch


def rrect(hx, hy, r=0.0, n=0, cx=0.0, cy=0.0, sub_len=None):
    """Avrundet rektangel mot klokka sett ovenfra, med u som ekte buelengde. Gir (punkter [(u, x, y)], omkrets, flater {navn: u i midten})."""
    pts, u, faces = [], 0.0, {}
    start = [(hx, -(hy - r)), (hx - r, hy), (-hx, hy - r), (-(hx - r), -hy)]
    way = [(0, 1), (-1, 0), (0, -1), (1, 0)]
    straight = [2 * (hy - r), 2 * (hx - r), 2 * (hy - r), 2 * (hx - r)]
    cen = [(hx - r, hy - r), (-(hx - r), hy - r), (-(hx - r), -(hy - r)), (hx - r, -(hy - r))]
    for k in range(4):
        faces['+x +y -x -y'.split()[k]] = u + straight[k] / 2
        if straight[k] > 1e-9:
            m = max(1, math.ceil(straight[k] / sub_len - 1e-9)) if sub_len else 1
            for j in range(m):
                t = straight[k] * j / m
                pts.append((u + t, cx + start[k][0] + way[k][0] * t, cy + start[k][1] + way[k][1] * t))
        u += straight[k]
        if r > 0:
            for j in range(n if straight[(k + 1) % 4] > 1e-9 else n):
                a = k * math.pi / 2 + (math.pi / 2) * j / n
                if j == 0 and straight[k] <= 1e-9 and pts and abs(pts[-1][0] - u) < 1e-9:
                    continue
                pts.append((u + r * (math.pi / 2) * j / n, cx + cen[k][0] + r * math.cos(a), cy + cen[k][1] + r * math.sin(a)))
            u += r * math.pi / 2
    return pts, u, faces


def inset(outline, b):
    if not b:
        return outline
    n, out = len(outline), []
    for i in range(n):
        (_, x0, y0), (u, x1, y1), (_, x2, y2) = outline[i - 1], outline[i], outline[(i + 1) % n]
        l1, l2 = math.hypot(x1 - x0, y1 - y0), math.hypot(x2 - x1, y2 - y1)
        n1, n2 = ((y1 - y0) / l1, -(x1 - x0) / l1), ((y2 - y1) / l2, -(x2 - x1) / l2)
        mx, my = n1[0] + n2[0], n1[1] + n2[1]
        ml = math.hypot(mx, my)
        mx, my = mx / ml, my / ml
        k = b / max(mx * n1[0] + my * n1[1], 0.3)
        out.append((u, x1 - mx * k, y1 - my * k))
    return out


def prism(g, key, kind, outline, L, z0, z1, fr=ID, bt=0.0, bb=0.0, top=None, bot=None, dens=1.0, mat=0, split=1, **meta):
    """Omrisset (mot klokka sett fra +ez) trukket fra z0 til z1 langs ez. Sidene er ett kart rundt (u = omkrets, v = hoyde);
    bt/bb er faser oppe og nede, top/bot er lokkenes kart-type."""
    O, ex, ey, ez = fr
    n = len(outline)
    def P(q, z): return add(O, mul(ex, q[1]), mul(ey, q[2]), mul(ez, z))
    rows, v = [], 0.0
    it, ib = inset(outline, bt), inset(outline, bb)
    if bb:
        rows.append((ib, z0, 0.0)); v = bb * SQ2
    rows.append((outline, z0 + bb, v))
    v += (z1 - bt) - (z0 + bb)
    rows.append((outline, z1 - bt, v))
    if bt:
        v += bt * SQ2; rows.append((it, z1, v))
    cuts = [round(n * j / split) for j in range(split + 1)]
    for j in range(split):
        ch = g.chart(key if split == 1 else '%s_%d' % (key, j), kind, 'wrap', dens, outline=outline, L=L, fr=fr,
                     rows=[(r[1], r[2]) for r in rows], **meta)
        for i in range(cuts[j], cuts[j + 1]):
            a, b = i, (i + 1) % n
            ua, ub = outline[a][0], (outline[b][0] if b else L)
            for r0, r1 in zip(rows, rows[1:]):
                g.face(ch, [P(r0[0][a], r0[1]), P(r0[0][b], r0[1]), P(r1[0][b], r1[1]), P(r1[0][a], r1[1])],
                       [(ua, r0[2]), (ub, r0[2]), (ub, r1[2]), (ua, r1[2])], mat)
    if top:
        ch = g.chart(key + '_t', top, 'planar', dens, O=P((0, 0, 0), z1), ud=ex, vd=ey, **meta)
        g.face(ch, [P(q, z1) for q in it], [(q[1], q[2]) for q in it], mat, ez)
    if bot:
        ch = g.chart(key + '_b', bot, 'planar', dens, O=P((0, 0, 0), z0), ud=ex, vd=mul(ey, -1), **meta)
        g.face(ch, [P(q, z0) for q in reversed(ib)], [(q[1], -q[2]) for q in reversed(ib)], mat, mul(ez, -1))


def bx(g, key, kind, lo, hi, bev=0.003, top=True, bot=False, dens=1.0, mat=0, n=1, **meta):
    """Boks med fasede kanter, staaende langs Z."""
    lo, hi = [min(a, b) for a, b in zip(lo, hi)], [max(a, b) for a, b in zip(lo, hi)]
    o, L, f = rrect((hi[0] - lo[0]) / 2, (hi[1] - lo[1]) / 2, bev, n if bev else 0, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2)
    prism(g, key, kind, o, L, lo[2], hi[2], bt=bev if top else 0, bb=bev if bot else 0, top=kind if top else None, bot=kind if bot else None,
          dens=dens, mat=mat, faces=f, **meta)


def arclen(prof):
    vs = [0.0]
    for (a0, b0), (a1, b1) in zip(prof, prof[1:]):
        vs.append(vs[-1] + math.hypot(a1 - a0, b1 - b0))
    return vs


def revolve(g, key, kind, O, ax, ref, prof, nseg, dens=1.0, mat=0, rref=None, **meta):
    """Profil [(radius, hoyde langs aksen)] dreid rundt aksen. u = vinkel * R, v = buelengde langs profilen."""
    third = cross(ax, ref)
    vs, R = arclen(prof), rref or max(r for r, h in prof)
    ch = g.chart(key, kind, 'rev', dens, O=O, ax=ax, ref=ref, prof=prof, R=R, **meta)
    def pt(k, j):
        th, (r, h) = 2 * math.pi * j / nseg, prof[k]
        return add(O, mul(ax, h), mul(ref, r * math.cos(th)), mul(third, r * math.sin(th)))
    for j in range(nseg):
        u0, u1 = R * 2 * math.pi * j / nseg, R * 2 * math.pi * (j + 1) / nseg
        for k in range(len(prof) - 1):
            g.face(ch, [pt(k, j), pt(k, j + 1), pt(k + 1, j + 1), pt(k + 1, j)], [(u0, vs[k]), (u1, vs[k]), (u1, vs[k + 1]), (u0, vs[k + 1])], mat)
    return ch


def stud(g, key, kind, O, n, r, h, seg=8, dens=1.0):
    ref = unit(cross(n, Z)) if abs(n[2]) < 0.9 else X
    ref = unit(sub(ref, mul(n, dot(ref, n))))
    revolve(g, key, kind, O, n, ref, [(r, 0.0), (r, h * 0.6), (r * 0.8, h), (0.0, h)], seg, dens)


def frames(path, up=Z):
    """Parallellforte rammer langs en polylinje."""
    n = len(path)
    T = [unit(sub(path[min(k + 1, n - 1)], path[max(k - 1, 0)])) for k in range(n)]
    N = sub(up, mul(T[0], dot(up, T[0])))
    if length(N) < 1e-4:
        N = sub(X, mul(T[0], dot(X, T[0])))
    N, out = unit(N), []
    for k in range(n):
        N = unit(sub(N, mul(T[k], dot(N, T[k]))))
        out.append((T[k], N, cross(T[k], N)))
    return out


def tube(g, key, kind, path, rad, nseg=8, dens=1.0, mat=0, caps=(None, None), section=None, split_len=None, up=Z, **meta):
    """Ror langs en polylinje. u = lengde, v = rundt. rad er ett tall eller ett per punkt; section er et eget tverrsnitt [(a, b)]
    (med klokka sett fra +T) som skaleres med rad."""
    n = len(path)
    rad = rad if isinstance(rad, (list, tuple)) else [rad] * n
    sec = section or [(math.cos(-2 * math.pi * j / nseg), math.sin(-2 * math.pi * j / nseg)) for j in range(nseg)]
    m = len(sec)
    rr = max(rad)
    vs = [0.0]
    for j in range(m):
        (a0, b0), (a1, b1) = sec[j], sec[(j + 1) % m]
        vs.append(vs[-1] + rr * math.hypot(a1 - a0, b1 - b0))
    if not section:
        vs = [2 * math.pi * rr * j / m for j in range(m + 1)]
    fr = frames(path, up)
    ss = [0.0]
    for k in range(1, n):
        ss.append(ss[-1] + length(sub(path[k], path[k - 1])))
    def pt(k, j):
        T, N, B = fr[k]
        a, b = sec[j % m]
        return add(path[k], mul(N, a * rad[k]), mul(B, b * rad[k]))
    pieces = max(1, math.ceil(ss[-1] / split_len)) if split_len else 1
    chs = [g.chart(key if pieces == 1 else '%s_%d' % (key, i), kind, 'tube', dens, path=path, ss=ss, **meta) for i in range(pieces)]
    for k in range(n - 1):
        ch = chs[min(pieces - 1, int((ss[k] + ss[k + 1]) / 2 / ss[-1] * pieces))]
        for j in range(m):
            g.face(ch, [pt(k, j), pt(k + 1, j), pt(k + 1, j + 1), pt(k, j + 1)], [(ss[k], vs[j]), (ss[k + 1], vs[j]), (ss[k + 1], vs[j + 1]), (ss[k], vs[j + 1])], mat)
    if caps[0]:
        poly(g, key + '_c0', caps[0], [pt(0, j) for j in range(m)], dens, mat, nh=mul(fr[0][0], -1))
    if caps[1]:
        poly(g, key + '_c1', caps[1], [pt(n - 1, j) for j in reversed(range(m))], dens, mat, nh=fr[-1][0])
    return chs


def bars(g, key, kind, O, ur, vu, a, b, w, d, dens=1.0, mat=0):
    """Ramme av fire gjaerede lister rundt en aapning (halvmaal a, b) paa planet gjennom O; bredde w, hoyde d ut av planet."""
    n = cross(ur, vu)
    for k in range(4):
        r, s = (ur, vu) if k == 0 else (vu, mul(ur, -1)) if k == 1 else (mul(ur, -1), mul(vu, -1)) if k == 2 else (mul(vu, -1), ur)
        aa, bb = (a, b) if k % 2 == 0 else (b, a)
        def P(x, y, h): return add(O, mul(r, x), mul(s, y), mul(n, h))
        ch = g.chart('%s_%d' % (key, k), kind, 'strip', dens)
        g.face(ch, [P(-aa, bb, 0), P(aa, bb, 0), P(aa, bb, d), P(-aa, bb, d)], [(-aa, 0), (aa, 0), (aa, d), (-aa, d)], mat, mul(s, -1))
        g.face(ch, [P(-aa, bb, d), P(aa, bb, d), P(aa + w, bb + w, d), P(-aa - w, bb + w, d)], [(-aa, d), (aa, d), (aa + w, d + w), (-aa - w, d + w)], mat, n)
        g.face(ch, [P(-aa - w, bb + w, d), P(aa + w, bb + w, d), P(aa + w, bb + w, 0), P(-aa - w, bb + w, 0)],
               [(-aa - w, d + w), (aa + w, d + w), (aa + w, 2 * d + w), (-aa - w, 2 * d + w)], mat, s)


def catmull(P, n):
    P = [P[0]] * 1 + list(P) + [P[-1]]
    P[0] = sub(mul(P[1], 2), P[2]); P[-1] = sub(mul(P[-2], 2), P[-3])
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for k in range(n):
            t = k / n
            out.append(tuple(0.5 * (2 * p1[c] + (-p0[c] + p2[c]) * t + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t * t
                                    + (-p0[c] + 3 * p1[c] - 3 * p2[c] + p3[c]) * t ** 3) for c in range(3)))
    out.append(tuple(P[-2]))
    return out


# ================================================================ PUMPA (SM_CalicheLift_Dispenser)
# Pivot: midt i fotavtrykket, paa oyas topp. Flatene spilleren jobber ved er x = +-0.315 (hodet) og +-0.30 (skapet), som i dag.
D_HEAD_X, D_CAB_X, D_GLASS_X = 0.315, 0.30, 0.317
D_WIN = (0.27, 1.33, 1.84)               # vinduets halvbredde og hoyder over oytoppen (som i dag)
D_BOOT_Y, D_OUT_Y, D_OUT_Z = 0.32, -0.40, 1.56     # pistolhylsa og slangeuttaket for side +1 (side -1: 180 grader om Z)
NOZ_PIVOT = (0.340, D_BOOT_Y, 0.900)     # pistolens pivot i pumpas koordinater (side +1)
HOSE_TOP = (0.375, D_OUT_Y, 1.469)       # slangens ovre ende (svivelen paa pumpa)
HOSE_END = add(NOZ_PIVOT, (0.0935, 0.0, -0.300))   # slangens nedre ende (pistolens innlop)
GRADES = {'Regular': ('REGULAR', '899', (0.42, 0.028, 0.022)), 'Unleaded': ('UNLEADED', '949', (0.035, 0.11, 0.30)),
          'Diesel': ('DIESEL', '929', (0.04, 0.19, 0.07))}


def dispenser(lod=0):
    g = Geo('SM_CalicheLift_Dispenser' + ('_LOD1' if lod else ''), 'd_', lod)
    nc = 3 if lod else 7
    o, L, f = rrect(0.33, 0.50, 0.006, 1)
    prism(g, 'plinth', 'steel_dark', o, L, -0.02, 0.10, bt=0.004, top='steel_dark', faces=f)
    o, L, f = rrect(D_CAB_X, 0.47, 0.022, nc)
    prism(g, 'cab', 'body', o, L, 0.10, 1.22, faces=f)
    o, L, f = rrect(0.308, 0.478, 0.026, nc)
    prism(g, 'band', 'stainless', o, L, 1.22, 1.26, bt=0.003, bb=0.003, faces=f)
    o, L, f = rrect(D_HEAD_X, 0.48, 0.028, nc)
    prism(g, 'head', 'body', o, L, 1.26, 1.90, bb=0.004, faces=f)
    o, L, f = rrect(0.322, 0.492, 0.022, nc)
    prism(g, 'crown', 'trim', o, L, 1.90, 2.07, faces=f)
    o, L, f = rrect(0.33, 0.50, 0.03, nc)
    prism(g, 'cap', 'capmetal', o, L, 2.07, 2.086, bb=0.004, faces=f)
    o2 = inset(o, 0.006)
    prism(g, 'cap2', 'capmetal', o2, L, 2.086, 2.10, bt=0.009, top='capmetal', faces=f)
    for s, sfx in ((1, 'e'), (-1, 'w')):
        def R(p): return (s * p[0], s * p[1], p[2])
        RX, RY = R(X), R(Y)
        y0, z0, z1 = D_WIN
        zc, hb = (z0 + z1) / 2, (z1 - z0) / 2
        # det glasserte ansiktet: telleverket er tekstur paa denne flaten
        quadp(g, 'glass' + sfx, 'face', R((D_GLASS_X, -y0, z0)), RY, Z, 2 * y0, z1 - z0, dens=2.0, side=s)
        bars(g, 'bez' + sfx, 'stainless', R((D_HEAD_X, 0, zc)), RY, Z, y0, hb, 0.02, 0.012)
        if not lod:
            for i, (yy, zz) in enumerate([(a * 0.28, zc + b * 0.16) for a in (-1, 1) for b in (-1, 1)] + [(a * 0.16, zc + b * (hb + 0.01)) for a in (-1, 1) for b in (-1, 1)]):
                stud(g, 'bezs%s%d' % (sfx, i), 'zinc', R((D_HEAD_X + 0.012, yy, zz)), RX, 0.0045, 0.002)
        # skjermen over vinduet
        vt, vl, hw = 1.878, 1.866, 0.30
        poly(g, 'visT' + sfx, 'stainless', [R((D_HEAD_X, -hw, vt)), R((0.358, -hw, vl)), R((0.358, hw, vl)), R((D_HEAD_X, hw, vt))], nh=Z)
        poly(g, 'visF' + sfx, 'stainless', [R((0.358, -hw, vl)), R((0.358, -hw, vl - 0.008)), R((0.358, hw, vl - 0.008)), R((0.358, hw, vl))], nh=RX)
        poly(g, 'visB' + sfx, 'pocket', [R((D_HEAD_X, -hw, vt - 0.008)), R((D_HEAD_X, hw, vt - 0.008)), R((0.358, hw, vl - 0.008)), R((0.358, -hw, vl - 0.008))], nh=(0, 0, -1))
        if not lod:
            poly(g, 'visE0' + sfx, 'stainless', [R((D_HEAD_X, hw, vt)), R((0.358, hw, vl)), R((0.358, hw, vl - 0.008)), R((D_HEAD_X, hw, vt - 0.008))], nh=RY)
            poly(g, 'visE1' + sfx, 'stainless', [R((D_HEAD_X, -hw, vt - 0.008)), R((0.358, -hw, vl - 0.008)), R((0.358, -hw, vl)), R((D_HEAD_X, -hw, vt))], nh=mul(RY, -1))
        # lysskiltet i kronen: eget materialspor (1)
        quadp(g, 'sign' + sfx, 'sign', R((0.3235, -0.44, 1.915)), RY, Z, 0.88, 0.14, dens=2.0, mat=1, side=s)
        bars(g, 'sbez' + sfx, 'stainless', R((0.322, 0, 1.985)), RY, Z, 0.44, 0.07, 0.012, 0.005)
        # slangeuttaket: flens, bend og svivel
        oy, oz = D_OUT_Y, D_OUT_Z
        revolve(g, 'outf' + sfx, 'zinc', R((D_HEAD_X, oy, oz)), RX, Z, [(0.036, 0.0), (0.036, 0.007), (0.0215, 0.007)], 8 if lod else 14)
        na = 2 if lod else 6
        path = [R((0.318, oy, oz)), R((0.343, oy, oz))] + [R((0.343 + 0.032 * math.sin(math.pi / 2 * i / na), oy, oz - 0.032 + 0.032 * math.cos(math.pi / 2 * i / na))) for i in range(1, na + 1)] + [R((0.375, oy, 1.505))]
        tube(g, 'elbow' + sfx, 'brass', path, 0.0185, 6 if lod else 10, up=RY)
        revolve(g, 'swiv' + sfx, 'zinc', R((0.375, oy, 1.505)), (0, 0, -1), RX, [(0.0235, 0.0), (0.0235, 0.03), (0.0175, 0.03), (0.0175, 0.036)], 6)
        if not lod:
            for i in range(4):
                a = math.pi / 4 + i * math.pi / 2
                stud(g, 'outs%s%d' % (sfx, i), 'zinc', R((D_HEAD_X + 0.007, oy + 0.029 * math.cos(a), oz + 0.029 * math.sin(a))), RX, 0.0042, 0.003, 6)
        # pistolhylsa: stopt hette, aapen ned; pistolens tut staar opp i den
        yb, bw = D_BOOT_Y, 0.075
        prof = [(D_CAB_X, 1.085), (0.350, 1.078), (0.380, 1.045), (0.392, 0.985), (0.392, 0.905), (D_CAB_X, 0.880)]
        for i, kind in enumerate(('boot', 'boot', 'boot', 'boot', 'pocket')):
            (xa, za), (xb, zb) = prof[i], prof[i + 1]
            poly(g, 'boot%s%d' % (sfx, i), kind, [R((xa, yb - bw, za)), R((xb, yb - bw, zb)), R((xb, yb + bw, zb)), R((xa, yb + bw, za))], up=Z if i < 4 else RX)
        poly(g, 'bootP' + sfx, 'boot', [R((x, yb + bw, z)) for x, z in [prof[5]] + prof[:5]], nh=RY)
        poly(g, 'bootN' + sfx, 'boot', [R((x, yb - bw, z)) for x, z in reversed([prof[5]] + prof[:5])], nh=mul(RY, -1))
        lo, hi = R((D_CAB_X, yb - 0.03, 0.772)), R((0.350, yb + 0.03, 0.788))
        bx(g, 'rest' + sfx, 'steel_dark', lo, hi, 0.002, bot=True)
        # nullstillingsspaken: lager, arm og knott
        py, pz = 0.19, 1.00
        revolve(g, 'lvb' + sfx, 'zinc', R((D_CAB_X, py, pz)), RX, Z, [(0.024, 0.0), (0.024, 0.012), (0.013, 0.014), (0.013, 0.032), (0.0, 0.032)], 8 if lod else 12)
        a0, a1 = R((0.322, py + 0.012, pz + 0.005)), R((0.322, py - 0.105, pz - 0.048))
        rect = [(1.0, 0.4), (1.0, -0.4), (-1.0, -0.4), (-1.0, 0.4)]
        tube(g, 'lva' + sfx, 'chrome', [a0, a1], 0.011, section=rect, caps=('chrome', 'chrome'), up=Z)
        k0, k1 = R((0.322, py - 0.100, pz - 0.0458)), R((0.322, py - 0.150, pz - 0.0685))
        kp = [add(k0, mul(sub(k1, k0), t)) for t in (0.0, 0.15, 0.5, 0.85, 1.0)]
        tube(g, 'lvk' + sfx, 'knob', kp, [0.009, 0.0135, 0.0145, 0.0135, 0.008], 6 if lod else 10, caps=('knob', 'knob'))
        # skapdora: laas, hengsler, lameller, skilt
        stud(g, 'lock' + sfx, 'zinc', R((D_CAB_X, 0.355, 0.62)), RX, 0.015, 0.011, 8 if lod else 12)
        if not lod:
            bx(g, 'lockT' + sfx, 'zinc', R((D_CAB_X + 0.011, 0.349, 0.596)), R((D_CAB_X + 0.017, 0.361, 0.644)), 0.0015)
            for i, hz in enumerate((0.26, 0.66, 1.06)):
                revolve(g, 'hinge%s%d' % (sfx, i), 'zinc', R((D_CAB_X + 0.004, -0.408, hz - 0.035)), Z, RX, [(0.0, 0.0), (0.0075, 0.0), (0.0075, 0.07), (0.0, 0.07)], 8)
            for i in range(7):
                zi = 0.185 + i * 0.034
                poly(g, 'louT%s%d' % (sfx, i), 'louvre', [R((D_CAB_X, -0.23, zi + 0.024)), R((D_CAB_X + 0.011, -0.23, zi)), R((D_CAB_X + 0.011, 0.23, zi)), R((D_CAB_X, 0.23, zi + 0.024))], nh=Z)
                poly(g, 'louB%s%d' % (sfx, i), 'pocket', [R((D_CAB_X, -0.23, zi)), R((D_CAB_X, 0.23, zi)), R((D_CAB_X + 0.011, 0.23, zi)), R((D_CAB_X + 0.011, -0.23, zi))], nh=(0, 0, -1))
            for i, (yy, zz) in enumerate(((-0.385, 0.18), (0.385, 0.18), (-0.385, 1.14), (0.385, 1.14), (0.0, 1.14), (0.0, 0.135))):
                stud(g, 'door%s%d' % (sfx, i), 'zinc', R((D_CAB_X, yy, zz)), RX, 0.005, 0.0025, 6)
        quadp(g, 'grade' + sfx, 'plate_grade', R((D_CAB_X + 0.0015, -0.15, 1.095)), RY, Z, 0.30, 0.085, dens=2.0, side=s)
        quadp(g, 'pay' + sfx, 'plate_pay', R((D_CAB_X + 0.0015, -0.21, 0.70)), RY, Z, 0.26, 0.12, dens=2.0, side=s)
        # fabrikkskiltet paa hodets ende (flate med normal R(-Y) for side +1)
        quadp(g, 'maker' + sfx, 'plate_maker', R((-0.09, -0.4815, 1.50)), RX, Z, 0.18, 0.06, dens=2.0, side=s)
        if not lod:
            for i, (xx, yy) in enumerate(((0.316, 0.44), (0.316, -0.44), (0.316, 0.0))):
                stud(g, 'anc%s%d' % (sfx, i), 'zinc', R((xx, yy, 0.10)), Z, 0.009, 0.007, 6)
            for i, yy in enumerate((-0.42, -0.14, 0.14, 0.42)):
                stud(g, 'bnd%s%d' % (sfx, i), 'zinc', R((0.308, yy, 1.24)), RX, 0.0045, 0.002, 6)
            for i, (yy, zz) in enumerate([(a * 0.30, 1.985 + b * 0.076) for a in (-1, 0, 1) for b in (-1, 1)]):
                stud(g, 'sgs%s%d' % (sfx, i), 'zinc', R((0.327, yy, zz)), RX, 0.0035, 0.0015, 6)
    g.charts['d_plinth_t'].dens, g.charts['d_cap2_t'].dens = 0.5, 0.75
    g.info = {'ucx': [((-0.33, -0.50, 0.0), (0.33, 0.50, 2.10))], 'slots': ['M_CalicheLift_Dispenser', 'M_CalicheLift_PumpLit']}
    return g


# ================================================================ PISTOLEN (SM_CalicheLift_PumpNozzle)
# Pivot: der tuten henger i hylsa (NOZ_PIVOT i pumpas koordinater). Modellert slik den henger paa side +1: tuten opp, slangen ned.
def nozzle():
    g = Geo('SM_CalicheLift_PumpNozzle', 'n_')
    sp = catmull([(-0.016, 0, 0.125), (-0.014, 0, 0.07), (-0.004, 0, 0.015), (0.016, 0, -0.035), (0.038, 0, -0.068)], 2)
    tube(g, 'spout', 'spout', sp, 0.0105, 10, caps=('pocket', None), up=Y)
    tube(g, 'collar', 'alu_cast', [sp[-2], sp[-1]], 0.0135, 10, up=Y)
    body = catmull([(0.038, 0, -0.068), (0.058, 0, -0.105), (0.074, 0, -0.150), (0.085, 0, -0.200), (0.091, 0, -0.250)], 2)
    rad = [0.0150, 0.0205, 0.0245, 0.0265, 0.0265, 0.0245, 0.0215, 0.0185, 0.0170]
    tube(g, 'body', 'vinyl', body, rad, 12, caps=('alu_cast', None), up=Y)
    tube(g, 'inlet', 'alu_cast', [(0.091, 0, -0.250), (0.0925, 0, -0.266)], 0.0175, 10, up=Y)
    revolve(g, 'swivel', 'ferrule', (0.0925, 0, -0.266), unit((0.03, 0, -1)), Y, [(0.0205, 0.0), (0.0205, 0.022), (0.0165, 0.022), (0.0165, 0.034)], 6)
    # boylen (haandvernet) mot pumpa, og avtrekkeren inni
    rect = [(1.0, 0.33), (1.0, -0.33), (-1.0, -0.33), (-1.0, 0.33)]
    guard = catmull([(0.030, 0, -0.082), (-0.006, 0, -0.100), (-0.024, 0, -0.140), (-0.022, 0, -0.205), (0.010, 0, -0.245), (0.062, 0, -0.262)], 2)
    tube(g, 'guard', 'alu_cast', guard, 0.009, section=rect, caps=('alu_cast', 'alu_cast'), up=Y)
    lev = [(0.036, 0, -0.098), (0.020, 0, -0.130), (0.012, 0, -0.175), (0.016, 0, -0.222)]
    tube(g, 'lever', 'lever_steel', lev, 0.0075, section=[(1.0, 0.25), (1.0, -0.25), (-1.0, -0.25), (-1.0, 0.25)], caps=('lever_steel', 'lever_steel'), up=Y)
    # holdeklaffen og en liten bolt i leddet
    stud(g, 'pinP', 'ferrule', (0.036, 0.011, -0.098), Y, 0.004, 0.003, 6)
    stud(g, 'pinN', 'ferrule', (0.036, -0.011, -0.098), (0, -1, 0), 0.004, 0.003, 6)
    return g


def hose_path():
    P = [HOSE_TOP, (0.375, -0.400, 1.30), (0.379, -0.397, 0.92), (0.392, -0.372, 0.54), (0.408, -0.262, 0.265), (0.420, -0.040, 0.175),
         (0.430, 0.170, 0.235), (0.436, 0.292, 0.395), HOSE_END]
    return catmull(P, 5)


def hose():
    """Slangen i hvilestilling paa side +1, i pumpas koordinater (samme pivot som pumpa)."""
    g = Geo('SM_CalicheLift_PumpHose', 'h_')
    path = hose_path()
    tube(g, 'hose', 'rubber', path, 0.0145, 8, split_len=0.9, up=X)
    for key, k0, k1 in (('f0', 0, 1), ('f1', len(path) - 2, len(path) - 1)):
        a, b = path[k0], path[k1]
        d = unit(sub(b, a))
        p0, p1 = (a, add(a, mul(d, 0.045))) if k0 == 0 else (add(b, mul(d, -0.045)), b)
        tube(g, key, 'ferrule', [p0, p1], 0.0172, 8, caps=('ferrule', 'ferrule'), up=X)
    return g


# ================================================================ OYA (SM_CalicheLift_PumpIsland)
# Pivot: forplassen midt under oya (tre-verden IX, ISL_Y0, ISL_ZC). Toppen folger forplassen + 0,24 m som i dag, omrisset er dagens.
ISL_ROWS = [(0.004, -0.29), (0.004, -0.064), (0.0, -0.060), (0.0, -0.008), (0.008, 0.0), (0.064, 0.0)]
ISL_ROWS_LOD = [(0.004, -0.29), (0.0, -0.060), (0.0, 0.0), (0.064, 0.0)]


def isl_top(x, y):
    return ground(IX_TOWN + x, ISL_ZC - y) + ISL_TOP - ISL_Y0


def island(lod=0):
    g = Geo('SM_CalicheLift_PumpIsland' + ('_LOD1' if lod else ''), 'i_', lod)
    hy = (ISL_Z1 - ISL_Z0) / 2
    o, L, f = rrect(ISL_HW, hy, ISL_HW, 8 if lod else 24, sub_len=0.95)
    n = len(o)
    rows = ISL_ROWS_LOD if lod else ISL_ROWS
    full = arclen(ISL_ROWS)
    vs = [full[0], full[2], full[4], full[5]] if lod else full
    outs = [inset(o, d) for d, dz in rows]
    def P(k, i): return (outs[k][i][1], outs[k][i][2], isl_top(o[i][1], o[i][2]) + rows[k][1])
    SP = 14
    o0 = o if not lod else rrect(ISL_HW, hy, ISL_HW, 24, sub_len=0.95)[0]
    def piece(ua, ub): return min(SP - 1, int((ua + ub) / 2 / L * SP))
    own = [piece(o0[i][0], o0[i + 1][0] if i + 1 < len(o0) else L) for i in range(len(o0))]
    cuts = [o0[i][0] for i in range(1, len(o0)) if own[i] != own[i - 1]]       # kartgrensene (LOD0 sine hjorner)
    chs = [g.chart('side_%d' % j, 'isl_side', 'wrap', 1.0, outline=o, L=L, rows=ISL_ROWS, vs=full) for j in range(SP)]
    def lerp(p, q, t): return tuple(p[c] + (q[c] - p[c]) * t for c in range(3))
    for i in range(n):
        a, b = i, (i + 1) % n
        ua, ub = o[a][0], (o[b][0] if b else L)
        stops = [ua] + [c for c in cuts if ua + 1e-6 < c < ub - 1e-6] + [ub]
        for u0, u1 in zip(stops, stops[1:]):
            t0, t1 = (u0 - ua) / (ub - ua), (u1 - ua) / (ub - ua)
            ch = chs[own[max(j for j in range(len(o0)) if o0[j][0] <= (u0 + u1) / 2)]]
            for k in range(len(rows) - 1):
                A, B, C, D = P(k, a), P(k, b), P(k + 1, b), P(k + 1, a)
                g.face(ch, [lerp(A, B, t0), lerp(A, B, t1), lerp(D, C, t1), lerp(D, C, t0)], [(u0, vs[k]), (u1, vs[k]), (u1, vs[k + 1]), (u0, vs[k + 1])])
    # toppen: sju plane kart langs oya, u = y, v = -x
    TP, kt = 7, len(rows) - 1
    tops = [g.chart('top_%d' % j, 'isl_top', 'planar', 1.0, O=(0, 0, 0), ud=Y, vd=(-1, 0, 0)) for j in range(TP)]
    def tface(idx_or_pts):
        pts = [P(kt, i) if isinstance(i, int) else i for i in idx_or_pts]
        yc = sum(p[1] for p in pts) / len(pts)
        ch = tops[min(TP - 1, max(0, int((yc + hy) / (2 * hy) * TP)))]
        g.face(ch, pts, [(p[1], -p[0]) for p in pts], 0, Z)
    yn = hy - ISL_HW
    east = sorted([i for i in range(n) if o[i][1] > ISL_HW - 1e-6 and abs(o[i][2]) <= yn + 1e-6], key=lambda i: o[i][2])
    west = sorted([i for i in range(n) if o[i][1] < -ISL_HW + 1e-6 and abs(o[i][2]) <= yn + 1e-6], key=lambda i: o[i][2])
    assert len(east) == len(west)
    for j in range(len(east) - 1):
        tface([west[j], east[j], east[j + 1], west[j + 1]])
    north = [i for i in range(n) if o[i][2] >= yn - 1e-6]
    north.sort(key=lambda i: -o[i][1])            # fra ost mot vest over nordnesa (mot klokka)
    south = [i for i in range(n) if o[i][2] <= -yn + 1e-6]
    south.sort(key=lambda i: o[i][1])             # fra vest mot ost over sornesa (mot klokka)
    for ring, yc in ((north, yn), (south, -yn)):
        c = (0.0, yc, isl_top(0, yc))
        for a, b in zip(ring, ring[1:]):
            tface([c, P(kt, a), P(kt, b)])
    # kollisjon: fem konvekse deler som folger hellingen
    hulls = []
    for ya, yb in ((-yn, -yn / 3), (-yn / 3, yn / 3), (yn / 3, yn)):
        hulls.append([(sx * ISL_HW, yy, zz) for yy in (ya, yb) for sx in (-1, 1) for zz in (isl_top(0, yy) - 0.29, isl_top(0, yy))])
    for sgn in (1, -1):
        ring = [(ISL_HW * math.cos(a), sgn * (yn + ISL_HW * math.sin(a))) for a in [math.pi * i / 6 for i in range(7)]]
        hulls.append([(x, y, isl_top(0, y) + dz) for x, y in ring for dz in (-0.29, 0.0)])
    g.info = {'ucx_hulls': hulls, 'slots': ['M_CalicheLift_PumpIsland']}
    return g


# ================================================================ OYAS UTSTYR (ett materiale: M_CalicheLift_IslandKit)
def bollard():
    g = Geo('SM_CalicheLift_IslandBollard', 'b_')
    bx(g, 'plate', 'bollard_plate', (-0.10, -0.10, 0.0), (0.10, 0.10, 0.012), 0.003)
    revolve(g, 'pipe', 'bollard', (0, 0, 0), Z, X, [(0.057, 0.012), (0.057, 0.30), (0.057, 0.60), (0.057, 0.885), (0.054, 0.905), (0.044, 0.922), (0.026, 0.932), (0.0, 0.935)], 16)
    revolve(g, 'weld', 'bollard_plate', (0, 0, 0), Z, X, [(0.066, 0.012), (0.057, 0.021)], 16)
    for i in range(4):
        sx, sy = (1, 1, -1, -1)[i], (1, -1, -1, 1)[i]
        stud(g, 'nut%d' % i, 'zinc', (sx * 0.078, sy * 0.078, 0.012), Z, 0.011, 0.011, 6)
    return g


def drum():
    g = Geo('SM_CalicheLift_TrashDrum', 't_')
    R, H = 0.292, 0.90
    prof = [(R - 0.012, 0.0), (R, 0.012), (R, 0.285)]
    for hz in (0.30, 0.60):
        prof += [(R + 0.010, hz - 0.006), (R + 0.010, hz + 0.006), (R, hz + 0.021)]
        prof.append((R, hz + 0.285 if hz < 0.5 else H - 0.016))
    prof += [(R + 0.011, H - 0.008), (R + 0.011, H + 0.004), (R + 0.002, H + 0.010), (R - 0.008, H + 0.004), (R - 0.008, H - 0.14)]
    revolve(g, 'shell', 'drum', (0, 0, 0), Z, X, prof, 20, v_out=arclen(prof)[-2])
    # sekken: kraget over kanten og sunket ned i midten
    n, ring0, ring1 = 20, [], []
    for i in range(n):
        a = 2 * math.pi * i / n
        r0 = R - 0.010
        ring0.append((r0 * math.cos(a), r0 * math.sin(a), H - 0.13 + 0.012 * math.sin(3 * a + 1.0)))
        r1 = 0.16 + 0.03 * math.sin(2 * a + 0.5)
        ring1.append((r1 * math.cos(a) + 0.02, r1 * math.sin(a) - 0.015, H - 0.20 + 0.03 * math.sin(4 * a)))
    ch = g.chart('bag', 'bag', 'planar', 1.0, O=(0, 0, 0), ud=X, vd=Y)
    c = (0.02, -0.015, H - 0.235)
    for i in range(n):
        j = (i + 1) % n
        g.face(ch, [ring0[i], ring0[j], ring1[j], ring1[i]], [(p[0], p[1]) for p in (ring0[i], ring0[j], ring1[j], ring1[i])])
        g.face(ch, [c, ring1[i], ring1[j]], [(p[0], p[1]) for p in (c, ring1[i], ring1[j])])
    return g


def bucket():
    """Vindusvaskboetta: galvanisert spann med skittent vann, hank og nal med svamp."""
    g = Geo('SM_CalicheLift_SqueegeeBucket', 'q_')
    rb, rt, H = 0.098, 0.128, 0.235
    prof = [(rb - 0.006, 0.0), (rb, 0.006), (rb + (rt - rb) * 0.18, H * 0.18), (rb + (rt - rb) * 0.20 + 0.003, H * 0.20), (rb + (rt - rb) * 0.22, H * 0.22),
            (rt, H - 0.006), (rt + 0.005, H - 0.003), (rt + 0.005, H + 0.002), (rt - 0.002, H + 0.002), (rt - 0.004, H - 0.004), (rb + (rt - rb) * 0.62 - 0.003, H * 0.62)]
    revolve(g, 'pail', 'pail', (0, 0, 0), Z, X, prof, 16, v_out=arclen(prof)[-3])
    wr = rb + (rt - rb) * 0.62 - 0.003
    poly(g, 'water', 'water', [(wr * math.cos(2 * math.pi * i / 16), wr * math.sin(2 * math.pi * i / 16), H * 0.62) for i in range(16)], nh=Z)
    # hanken ligger ned langs siden (mot -y)
    bail = [(rt + 0.004, 0.0, H - 0.03)] + [((rt + 0.012) * math.cos(a), -(rt + 0.012) * math.sin(a) * 0.98, H - 0.03 - 0.085 * math.sin(a)) for a in [math.pi * i / 10 for i in range(1, 10)]] + [(-rt - 0.004, 0.0, H - 0.03)]
    tube(g, 'bail', 'wire', bail, 0.003, 4, up=Z)
    # nalen: skaftet lener seg mot kanten, hodet nede i vannet med svampen opp
    a, b = (0.035, 0.03, H * 0.62 - 0.03), (-0.105, -0.085, H + 0.30)
    tube(g, 'shaft', 'wood', [a, add(a, mul(sub(b, a), 0.5)), b], 0.011, 8, caps=(None, 'wood'), up=X)
    d = unit(sub(b, a))
    side = unit(cross(d, Z))
    hc = add(a, mul(d, 0.075))
    rect = [(1.0, 0.45), (1.0, -0.45), (-1.0, -0.45), (-1.0, 0.45)]
    tube(g, 'head', 'sponge', [add(hc, mul(side, -0.10)), add(hc, mul(side, 0.10))], 0.024, section=rect, caps=('sponge', 'sponge'), up=d)
    return g


def stand():
    """Vindusvaskstativet: stolpe paa fotplate med hylle og ring til boetta, skilt paa toppen."""
    g = Geo('SM_CalicheLift_WasherStand', 's_')
    bx(g, 'foot', 'stand', (-0.09, -0.09, 0.0), (0.09, 0.09, 0.010), 0.003)
    bx(g, 'post', 'stand', (-0.022, -0.022, 0.010), (0.022, 0.022, 1.06), 0.004, n=2)
    for i in range(4):
        sx, sy = (1, 1, -1, -1)[i], (1, -1, -1, 1)[i]
        stud(g, 'nut%d' % i, 'zinc', (sx * 0.066, sy * 0.066, 0.010), Z, 0.009, 0.009, 6)
    cy, hz = -0.175, 0.60                           # boettas plass: sor for stolpen
    o = [(2 * math.pi * 0.115 * i / 14, 0.115 * math.cos(2 * math.pi * i / 14), cy + 0.115 * math.sin(2 * math.pi * i / 14)) for i in range(14)]
    prism(g, 'shelf', 'stand', o, 2 * math.pi * 0.115, hz - 0.006, hz, top='stand', bot='stand')
    ring = [(0.139 * math.cos(2 * math.pi * i / 16), cy + 0.139 * math.sin(2 * math.pi * i / 16), hz + 0.15) for i in range(17)]
    tube(g, 'ring', 'stand', ring, 0.006, 5, up=Z)
    bx(g, 'arm0', 'stand', (-0.012, cy + 0.10, hz - 0.03), (0.012, -0.022, hz - 0.006), 0.002, top=False)
    bx(g, 'arm1', 'stand', (-0.012, cy + 0.133, hz + 0.138), (0.012, -0.022, hz + 0.162), 0.002, bot=True)
    for i, sx in enumerate((-1, 1)):
        tube(g, 'rod%d' % i, 'stand', [(sx * 0.105, cy - 0.045, hz - 0.003), (sx * 0.128, cy - 0.055, hz + 0.15)], 0.005, 5, up=Y)
    # skiltet paa toppen, lesbart fra begge kjorefelt (flater mot ost og vest)
    bx(g, 'sign', 'stand_sign', (-0.006, -0.17, 1.06), (0.006, 0.17, 1.20), 0.002, bot=True, dens=1.5)
    return g


def towel_box():
    """Papirkassa: malt staalkasse med lokk og laas, papiret trekkes ut av spalten nede. Pivot: bak, nede, midt paa (festes paa stolpen)."""
    g = Geo('SM_CalicheLift_TowelBox', 'p_')
    W, Dp, H = 0.29, 0.125, 0.30
    o, L, f = rrect(Dp / 2, W / 2, 0.008, 3, cx=Dp / 2)
    prism(g, 'box', 'towel_box', o, L, 0.0, H - 0.03, bb=0.004, bot='towel_box', faces=f, dens=1.5)
    o2, L2, f2 = rrect(Dp / 2 + 0.004, W / 2 + 0.004, 0.010, 3, cx=Dp / 2 + 0.002)
    prism(g, 'lid', 'towel_box', o2, L2, H - 0.03, H, bt=0.006, top='towel_box', faces=f2, dens=1.5)
    # spalten nede i fronten og papiret som henger ut
    quadp(g, 'slot', 'pocket', (Dp + 0.0008, -0.10, 0.028), Y, Z, 0.20, 0.034)
    pa = [(Dp + 0.001, -0.07, 0.056), (Dp + 0.022, -0.074, 0.030), (Dp + 0.030, -0.07, -0.022), (Dp + 0.030, 0.062, -0.030), (Dp + 0.022, 0.066, 0.026), (Dp + 0.001, 0.07, 0.056)]
    ch = g.chart('paper', 'paper', 'planar', 1.5, O=(Dp, -0.08, -0.04), ud=Y, vd=Z)
    def uv(p): return (p[1] + 0.08, p[2] + 0.04 + (p[0] - Dp) * 0.8)
    for quad in ([pa[0], pa[1], pa[4], pa[5]], [pa[1], pa[2], pa[3], pa[4]]):
        g.face(ch, quad, [uv(p) for p in quad])
    stud(g, 'lock', 'zinc', (Dp + 0.004, 0.0, H - 0.016), X, 0.009, 0.006, 8)
    for i, yy in enumerate((-0.09, 0.09)):
        revolve(g, 'hinge%d' % i, 'zinc', (0.004, yy - 0.025, H - 0.030), Y, Z, [(0.0, 0.0), (0.006, 0.0), (0.006, 0.05), (0.0, 0.05)], 6)
    bx(g, 'brk', 'stand', (-0.012, -0.03, 0.05), (0.0, 0.03, 0.25), 0.002, bot=True)
    return g


# ================================================================ atlas
SETS = {
    'island': {'tex': 'T_CalicheLift_PumpIsland', 'size': (4096, 4096), 'base': 512.0, 'mats': ['M_CalicheLift_PumpIsland']},
    'disp': {'tex': 'T_CalicheLift_Dispenser', 'size': (2048, 2048), 'base': 512.0, 'mats': ['M_CalicheLift_Dispenser', 'M_CalicheLift_PumpLit']},
    'hose': {'tex': 'T_CalicheLift_PumpHose', 'size': (1024, 1024), 'base': 512.0, 'mats': ['M_CalicheLift_PumpHose']},
    'kit': {'tex': 'T_CalicheLift_IslandKit', 'size': (2048, 2048), 'base': 512.0, 'mats': ['M_CalicheLift_IslandKit']},
}
PAD = 6


def pack(charts, W, H, base, fmax=1.0):
    def attempt(f):
        items = []
        for c in charts:
            s = base * c.dens * f
            w, h = max(2, math.ceil((c.b[1] - c.b[0]) * s)), max(2, math.ceil((c.b[3] - c.b[2]) * s))
            items.append((h, w, c, s))
        items.sort(key=lambda t: (-t[0], -t[1], t[2].key))
        shelves, ytop, out = [], 0, []            # hyller [y, hoyde, x]; hvert kart legges i forste hylle det faar plass i
        for h, w, c, s in items:
            if w + 2 * PAD > W:
                return None
            for sh in shelves:
                if h + 2 * PAD <= sh[1] and sh[2] + w + 2 * PAD <= W:
                    break
            else:
                sh = [ytop, h + 2 * PAD, 0]
                shelves.append(sh)
                ytop += h + 2 * PAD
                if ytop > H:
                    return None
            out.append((c, sh[2] + PAD, sh[0] + PAD, s))
            sh[2] += w + 2 * PAD
        return out
    lo, hi, best = 0.2, fmax, attempt(fmax)
    f = fmax
    if best is None:
        for _ in range(22):
            mid = (lo + hi) / 2
            r = attempt(mid)
            if r:
                lo, best, f = mid, r, mid
            else:
                hi = mid
    assert best, 'atlaset er for lite'
    for c, x, y, s in best:
        c.rect = (x, y, s)
    return f


def mesh_data(g, W, H):
    """Hjorner slaatt sammen paa posisjon (glatte normaler over kartgrenser), UV per flatehjorne i atlaset."""
    vid, verts, faces, uvs, mats = {}, [], [], [], []
    for pts, fuv, ch, mat in g.faces:
        idx = []
        for p in pts:
            k = (round(p[0], 5), round(p[1], 5), round(p[2], 5))
            if k not in vid:
                vid[k] = len(verts); verts.append(p)
            idx.append(vid[k])
        if len(set(idx)) < len(idx):
            continue
        faces.append(idx); uvs.append([ch.uv(u, v, W, H) for u, v in fuv]); mats.append(mat)
    return verts, faces, uvs, mats


_CACHE = {}


def all_geo():
    """{'sets': {navn: {..., 'geos': [Geo], 'lods': {navn: Geo}, 'f': tetthetsfaktor}}}; kartene er pakket."""
    if _CACHE:
        return _CACHE
    S = {k: dict(v) for k, v in SETS.items()}
    S['island']['geos'], S['island']['lods'] = [island()], [island(1)]
    S['disp']['geos'], S['disp']['lods'] = [dispenser()], [dispenser(1)]
    S['hose']['geos'], S['hose']['lods'] = [nozzle(), hose()], []
    S['kit']['geos'], S['kit']['lods'] = [bollard(), drum(), bucket(), stand(), towel_box()], []
    for k, s in S.items():
        charts = [c for g in s['geos'] for c in g.charts.values() if c.b[1] > c.b[0]]
        s['f'] = pack(charts, s['size'][0], s['size'][1], s['base'], 2.0 if k == 'hose' else 1.0)
        s['charts'] = {c.key: c for c in charts}
        for lg in s['lods']:
            for c in lg.charts.values():
                if c.b[1] <= c.b[0]:
                    continue
                src = s['charts'][c.key]
                e = 0.004
                assert c.b[0] >= src.b[0] - e and c.b[1] <= src.b[1] + e and c.b[2] >= src.b[2] - e and c.b[3] <= src.b[3] + e, c.key
                c.b, c.rect = src.b, src.rect
    _CACHE.update(S)
    return _CACHE


if __name__ == '__main__':
    S = all_geo()
    for k, s in S.items():
        print(k, 'faktor %.3f -> %.0f px/m, %d kart' % (s['f'], s['base'] * s['f'], len(s['charts'])))
        for g in s['geos'] + s['lods']:
            lo, hi = g.bounds()
            print('   %-34s %5d tris  %s .. %s' % (g.name, g.tris(), [round(v, 3) for v in lo], [round(v, 3) for v in hi]))
