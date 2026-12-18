# Kassedisken i Caliche-butikken: geometri og UV-kart fra tall. Ren Python (ingen bpy, ingen numpy),
# slik at samme modul brukes av build_counter.py (Blender) og paint_counter.py (maling uten Blender).
#
# Lokale akser (Blender, meter): X = byens x, Y = -byens z, Z = hoyde over butikkgulvet FLO.
# Pivot: gulvet, midt i diskens fotavtrykk (by x -18.96, z 2073.04). Samme regel som
# prepare_backyard.local(): (x - px, pz - z, hoyde).
import math

PIVOT_TOWN = (-18.96, 5.4455, 2073.04)      # x, y (FLO), z
TOP = 0.95                                  # disktoppens overkant over FLO (TOPY = FLO + 0.95 = 6.3955)
XW, XA, XWALL = -1.76, -1.06, 1.76          # kundeflate vest, betjentflate langlop, ostveggen
YN, YA, YE = 3.26, 2.59, -3.26              # kundeflate retur, betjentflate retur, fri ende (mot trappa)
UP = (0.0, 0.0, 1.0)
MW, MT, MK = 'M_CalicheLift_CounterWood', 'M_CalicheLift_CounterTop', 'M_CalicheLift_Kick'


def add(*v): return tuple(sum(c) for c in zip(*v))
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def neg(a): return (-a[0], -a[1], -a[2])


def arclen(prof):
    vs = [0.0]
    for (d0, z0), (d1, z1) in zip(prof, prof[1:]):
        vs.append(vs[-1] + math.hypot(d1 - d0, z1 - z0))
    return vs


class Chart:
    def __init__(s, key, cls, kind, O, ud, vd, meta):
        s.key, s.cls, s.kind, s.O, s.ud, s.vd, s.meta = key, cls, kind, O, ud, vd, meta
        s.b = [1e9, -1e9, 1e9, -1e9]          # umin, umax, vmin, vmax (meter)
        s.rect = None                         # x0, y0 (piksler fra venstre/bunn, uten polstring), scale px/m


class Geo:
    """Flater med UV i meter per kart. Hvert kart er et rektangel i atlaset; ingen overlapp."""
    def __init__(s, name, lod=0):
        s.name, s.lod, s.charts, s.faces = name, lod, {}, []

    def chart(s, key, cls, kind, O=(0, 0, 0), ud=(1, 0, 0), vd=(0, 1, 0), **meta):
        assert key not in s.charts, key
        c = s.charts[key] = Chart(key, cls, kind, O, ud, vd, meta)
        return c

    def face(s, ch, pts, uvs, mat):
        a = 0.0
        for i in range(len(uvs)):
            (u0, v0), (u1, v1) = uvs[i], uvs[(i + 1) % len(uvs)]
            a += u0 * v1 - u1 * v0
        assert a > -1e-12, ('speilvendt UV', ch.key, a)
        if a < 1e-10:
            return
        for u, v in uvs:
            ch.b = [min(ch.b[0], u), max(ch.b[1], u), min(ch.b[2], v), max(ch.b[3], v)]
        s.faces.append((pts, uvs, ch, mat))

    def P(s, ch, u, v, off=0.0):
        return add(ch.O, mul(ch.ud, u), mul(ch.vd, v), mul(cross(ch.ud, ch.vd), off))

    def planar(s, ch, uvs, mat, off=0.0):
        offs = off if isinstance(off, (list, tuple)) else [off] * len(uvs)
        s.face(ch, [s.P(ch, u, v, o) for (u, v), o in zip(uvs, offs)], uvs, mat)

    def rect(s, ch, u0, u1, v0, v1, mat, off=0.0):
        s.planar(ch, [(u0, v0), (u1, v0), (u1, v1), (u0, v1)], mat, off)

    def quad(s, key, cls, kind, O, ud, vd, w, h, mat, **meta):
        ch = s.chart(key, cls, kind, O, ud, vd, **meta)
        s.rect(ch, 0, w, 0, h, mat)
        return ch

    # -- profil trukket langs en rett linje. n = flatens utovernormal, t = UP x n er lopsretningen.
    def sweep(s, key, cls, kind, n, P0, a0, a1, prof, mat, m0=0, m1=0, keep=None, cap0=None, cap1=None, **meta):
        t, vs = cross(UP, n), arclen(prof)
        idx = keep if (s.lod and keep) else list(range(len(prof)))
        ch = s.chart(key, cls, kind, P0, t, UP, n=n, **meta)

        def pt(k, end):
            d, z = prof[k]
            a = (a0 - m0 * d) if end == 0 else (a1 + m1 * d)
            return add(P0, mul(t, a), mul(n, d), (0, 0, z)), a
        for i, j in zip(idx, idx[1:]):
            (pa, ua), (pb, ub), (pc, uc), (pd, ud) = pt(i, 0), pt(i, 1), pt(j, 1), pt(j, 0)
            s.face(ch, [pa, pb, pc, pd], [(ua, vs[i]), (ub, vs[i]), (uc, vs[j]), (ud, vs[j])], mat)
        for end, close in ((0, cap0), (1, cap1)):
            if close is None:
                continue
            ring = [prof[k] for k in idx] + list(close)
            a = a0 if end == 0 else a1
            O = add(P0, mul(t, a))
            if end == 1:        # vender +t
                c = s.chart(key + '_c1', cls, 'endcap', O, neg(n), UP, base=kind)
                uv = [(-d, z) for d, z in reversed(ring)]
            else:               # vender -t
                c = s.chart(key + '_c0', cls, 'endcap', O, n, UP, base=kind)
                uv = list(ring)
            s.planar(c, uv, mat)
        return ch

    def sweeps(s, key, cls, kind, n, P0, a0, a1, prof, mat, m0=0, m1=0, maxlen=3.4, **kw):
        k = max(1, math.ceil((a1 - a0) / maxlen))
        for i in range(k):
            b0, b1 = a0 + (a1 - a0) * i / k, a0 + (a1 - a0) * (i + 1) / k
            s.sweep('%s_%d' % (key, i), cls, kind, n, P0, b0, b1, prof, mat, m0 if i == 0 else 0, m1 if i == k - 1 else 0,
                    cap0=kw.get('cap0') if i == 0 else None, cap1=kw.get('cap1') if i == k - 1 else None,
                    **{q: w for q, w in kw.items() if q not in ('cap0', 'cap1')})

    # -- samme profil dreid rundt et hjorne (planradius R ved d = 0), mot klokka sett ovenfra.
    def revolve(s, key, cls, kind, C, th0, th1, R, prof, nseg, mat, keep=None, **meta):
        vs = arclen(prof)
        idx = keep if (s.lod and keep) else list(range(len(prof)))
        ns = max(2, nseg // 2) if s.lod else nseg
        ch = s.chart(key, cls, kind, C, (1, 0, 0), (0, 1, 0), R=R, th0=th0, th1=th1, **meta)

        def pt(k, j):
            th = th0 + (th1 - th0) * j / ns
            d, z = prof[k]
            return (C[0] + (R + d) * math.cos(th), C[1] + (R + d) * math.sin(th), z), R * (th - th0)
        for j in range(ns):
            for i, k in zip(idx, idx[1:]):
                (pa, ua), (pb, ub), (pc, uc), (pd, ud) = pt(i, j), pt(i, j + 1), pt(k, j + 1), pt(k, j)
                s.face(ch, [pa, pb, pc, pd], [(ua, vs[i]), (ub, vs[i]), (uc, vs[k]), (ud, vs[k])], mat)
        return ch

    # -- ror langs en brutt linje (parallelltransportert ramme). u = lengde, v = omkrets.
    def tube(s, key, cls, kind, path, r, nseg, mat, caps=(False, False), **meta):
        if s.lod:
            nseg = 4 if nseg > 4 else nseg
        ch = s.chart(key, cls, kind, **meta)
        T = []
        for i in range(len(path)):
            a, b = path[max(i - 1, 0)], path[min(i + 1, len(path) - 1)]
            d = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
            l = math.sqrt(sum(c * c for c in d))
            T.append(mul(d, 1 / l))
        ref = (0, 0, 1) if abs(T[0][2]) < 0.9 else (1, 0, 0)
        rings, us, u = [], [], 0.0
        for i, p in enumerate(path):
            if i:
                u += math.dist(p, path[i - 1])
            dt = sum(a * b for a, b in zip(ref, T[i]))
            ref = (ref[0] - T[i][0] * dt, ref[1] - T[i][1] * dt, ref[2] - T[i][2] * dt)
            l = math.sqrt(sum(c * c for c in ref))
            ref = mul(ref, 1 / l)
            w = cross(T[i], ref)
            rings.append([add(p, mul(ref, r * math.cos(-2 * math.pi * k / nseg)), mul(w, r * math.sin(-2 * math.pi * k / nseg))) for k in range(nseg + 1)])
            us.append(u)
        circ = 2 * math.pi * r
        for i in range(len(path) - 1):
            for k in range(nseg):
                s.face(ch, [rings[i][k], rings[i + 1][k], rings[i + 1][k + 1], rings[i][k + 1]],
                       [(us[i], circ * k / nseg), (us[i + 1], circ * k / nseg), (us[i + 1], circ * (k + 1) / nseg), (us[i], circ * (k + 1) / nseg)], mat)
        for end, on in enumerate(caps):          # endelokk: en liten vifte, UV i en stripe over roret
            if not on or s.lod:
                continue
            ring = rings[-1 if end else 0][:nseg]
            if end == 1:
                ring = ring[::-1]
            uv0 = us[-1] + 0.002 + end * (2.2 * r)
            cuv = [(uv0 + r + r * math.cos(2 * math.pi * k / nseg), circ + 0.002 + r + r * math.sin(2 * math.pi * k / nseg)) for k in range(nseg)]
            s.face(ch, ring, cuv, mat)
        return ch

    # -- opphoyd felt pa et plant kart: forside, fas og sider brettet ut. h = hoyde, b = fas.
    def boss(s, ch, a0, a1, z0, z1, h, b, mat, off0=0.0, skip=()):
        o, i = (a0, a1, z0, z1), (a0 + b, a1 - b, z0 + b, z1 - b)
        e = (a0 - h, a1 + h, z0 - h, z1 + h)
        def ring(r): return [(r[0], r[2]), (r[1], r[2]), (r[1], r[3]), (r[0], r[3])]
        ri, ro, re = ring(i), ring(o), ring(e)
        s.planar(ch, ri, mat, off0 + h)
        for k in range(4):
            j = (k + 1) % 4
            s.planar(ch, [ro[k], ro[j], ri[j], ri[k]], mat, [off0 + h - b, off0 + h - b, off0 + h, off0 + h])
            if k in skip:
                continue
            s.face(ch, [s.P(ch, *ro[k], off0), s.P(ch, *ro[j], off0), s.P(ch, *ro[j], off0 + h - b), s.P(ch, *ro[k], off0 + h - b)],
                   [re[k], re[j], ro[j], ro[k]], mat)

    # -- nedsenket felt med skra vegger (b bred, h dyp).
    def recess(s, ch, a0, a1, z0, z1, h, b, mat, off0=0.0, inner=True):
        ro = [(a0, z0), (a1, z0), (a1, z1), (a0, z1)]
        ri = [(a0 + b, z0 + b), (a1 - b, z0 + b), (a1 - b, z1 - b), (a0 + b, z1 - b)]
        if inner:
            s.planar(ch, ri, mat, off0 - h)
        for k in range(4):
            j = (k + 1) % 4
            s.planar(ch, [ro[k], ro[j], ri[j], ri[k]], mat, [off0, off0, off0 - h, off0 - h])

    # -- rund knott eller kopp: kjegleformet side og lokk. h > 0 ut, h < 0 inn.
    def knob(s, ch, ca, cz, r0, r1, h, nseg, mat, off0=0.0, dome=0.0, cap=True):
        if s.lod:
            nseg = max(6, nseg // 2)
        def ring(r): return [(ca + r * math.cos(2 * math.pi * k / nseg), cz + r * math.sin(2 * math.pi * k / nseg)) for k in range(nseg)]
        ro, ri = ring(r0), ring(r1)
        for k in range(nseg):
            j = (k + 1) % nseg
            s.planar(ch, [ro[k], ro[j], ri[j], ri[k]], mat, [off0, off0, off0 + h, off0 + h])
        if dome:
            for k in range(nseg):
                j = (k + 1) % nseg
                s.planar(ch, [ri[k], ri[j], (ca, cz)], mat, [off0 + h, off0 + h, off0 + h + dome])
        elif cap:
            s.planar(ch, ri, mat, off0 + h)

    # -- eske som star i et rom: forside med fasede kanter, topp og sider brettet ut i samme kart.
    def box(s, key, cls, kind, n, P0, a0, a1, o_front, o_back, z0, z1, mat, bev=0.004, **meta):
        ch = s.chart(key, cls, kind, P0, cross(UP, n), UP, n=n, a0=a0, a1=a1, z0=z0, z1=z1, h=o_front - o_back, **meta)
        s.boss(ch, a0, a1, z0, z1, o_front - o_back, bev, mat, off0=o_back, skip=(0,))     # bunnen star pa hylla
        return ch


def arc(cd, cz, r, a0, a1, n):
    return [(cd + r * math.cos(math.radians(a0 + (a1 - a0) * k / n)), cz + r * math.sin(math.radians(a0 + (a1 - a0) * k / n))) for k in range(n + 1)]


# ---------------------------------------------------------------- profiler (d ut fra referanselinja, z hoyde)
def nosing_profile():
    """Kantlist i morkt tre, 18 x 38 mm, R 6 mm oppe og R 4 mm nede; underkant av overhenget forst."""
    p = [(-0.030, TOP - 0.038)] + arc(-0.004, TOP - 0.034, 0.004, -90, 0, 4) + arc(-0.006, TOP - 0.006, 0.006, 0, 90, 6) + [(-0.018, TOP)]
    keep = [0, 1, 3, 5, 6, 9, 12, 13]
    return p, keep

COVE = [(0.015, 0.0), (0.0146, 0.003), (0.0105, 0.006), (0.0068, 0.0105), (0.0042, 0.017), (0.003, 0.026), (0.003, 0.0855), (0.0024, 0.0882), (0.0, 0.09)]
COVE_KEEP = [0, 1, 3, 5, 6, 8]
APRON = [(0.0, 0.848), (0.005, 0.8505), (0.0075, 0.854), (0.008, 0.858), (0.008, 0.897), (0.0072, 0.901), (0.0055, 0.9035), (0.005, 0.907), (0.005, 0.918)]
APRON_KEEP = [0, 2, 3, 4, 6, 8]
GROOVE = [(-0.004, 0.0), (-0.0027, -0.0011), (-0.0009, -0.0028), (0.0009, -0.0028), (0.0027, -0.0011), (0.004, 0.0)]
PITCH = 0.10

FACES = {   # utovernormal, startpunkt, lengde. Rekkefolgen gar mot klokka rundt disken.
    'F1': ((-1, 0, 0), (XW, YN, 0), YN - YE),       # kundeflate langlop, fra hjornet ved dora mot trappa
    'F2': ((0, -1, 0), (XW, YE, 0), XA - XW),       # fri ende
    'F3': ((1, 0, 0), (XA, YE, 0), YA - YE),        # betjentflate langlop
    'F4': ((0, -1, 0), (XA, YA, 0), XWALL - XA),    # betjentflate retur
    'F5': ((0, 1, 0), (XWALL, YN, 0), XWALL - XW),  # kundeflate retur, fra veggen mot hjornet ved dora
}
# betjentsiden: (type, bredde); None = resten
SEG3 = [('stile', .04), ('open', None), ('stile', .04), ('doors', .95), ('stile', .04), ('open', .95), ('stile', .04), ('safe', .95), ('stile', .04),
        ('drawers', .50), ('stile', .04), ('open', .95), ('stile', .04), ('blind', .32), ('stile', .04)]
SEG4 = [('stile', .04), ('blind', .32), ('stile', .04), ('open', .95), ('stile', .04), ('doors', .95), ('stile', .04), ('open', .40), ('stile', .04)]
KICK_H, KICK_D, RAIL0, RAIL1, DEPTH = 0.09, 0.06, 0.13, 0.858, 0.30
BODY_TOP = TOP - 0.032


def layout(segs, L):
    rest = L - sum(w for _, w in segs if w)
    out, a = [], 0.0
    for typ, w in segs:
        w = rest if w is None else w
        out.append((typ, round(a, 4), round(a + w, 4)))
        a += w
    assert abs(a - L) < 1e-6
    return out


def panel(g, key, fk, a0, a1, z0, z1, g0, cls='C'):
    """Panel med V-fuger hver 10 cm. UV plant (lopsmeter, hoyde), sa LOD1 uten fuger bruker samme kart."""
    n, P0, L = FACES[fk]
    t = cross(UP, n)
    k = max(1, math.ceil((a1 - a0) / 3.4))
    gs = []
    c = g0
    while c < a1 - 0.005:
        if c > a0 + 0.005:
            gs.append(round(c, 4))
        c += PITCH
    for i in range(k):
        b0, b1 = a0 + (a1 - a0) * i / k, a0 + (a1 - a0) * (i + 1) / k
        if i:   # del midt pa en planke
            b0 = round(b0 / PITCH) * PITCH + g0 % PITCH + PITCH / 2 if False else b0
        ch = g.chart('%s_pan%d' % (key, i), cls, 'panel', P0, t, UP, n=n, g0=g0, grooves=gs, z0=z0, z1=z1, face=fk)
        if g.lod:
            g.rect(ch, b0, b1, z0, z1, MW)
            continue
        cuts = [(b0, 0.0)]
        for c in gs:
            if b0 + 0.004 < c < b1 - 0.004:
                cuts += [(c + d, o) for d, o in GROOVE]
        cuts.append((b1, 0.0))
        for (ua, oa), (ub, ob) in zip(cuts, cuts[1:]):
            g.planar(ch, [(ua, z0), (ub, z0), (ub, z1), (ua, z1)], MW, [oa, ob, ob, oa])


def customer_face(g, fk, m0, m1, g0, cap1=False, lo=0.0, hi=0.0):
    n, P0, L = FACES[fk]
    kw = dict(cap1=[(0.0, 0.0)]) if cap1 else {}
    g.sweeps(fk + '_cove', 'C', 'cove', n, P0, 0, L, COVE, MK, m0, m1, keep=COVE_KEEP, face=fk, **kw)
    panel(g, fk, fk, lo, L - hi, KICK_H, 0.85, g0)
    kw = dict(cap1=[(0.0, 0.918)]) if cap1 else {}
    g.sweeps(fk + '_apron', 'C', 'apron', n, P0, 0, L, APRON, MW, m0, m1, keep=APRON_KEEP, face=fk, **kw)


def pull(g, key, n, P0, ac, z, off):
    """Boylehandtak i forkrommet stal, 96 mm mellom festene."""
    t = cross(UP, n)
    def Q(a, o): return add(P0, mul(t, a), mul(n, o), (0, 0, z))
    r, h, w = 0.008, 0.030, 0.048
    path = [Q(ac - w, off - 0.002), Q(ac - w, off + h - r)]
    path += [Q(ac - w + r - r * math.cos(math.radians(x)), off + h - r + r * math.sin(math.radians(x))) for x in (30, 60, 90)]
    path += [Q(ac + w - r + r * math.sin(math.radians(x)), off + h - r + r * math.cos(math.radians(x))) for x in (0, 30, 60)]
    path += [Q(ac + w, off + h - r), Q(ac + w, off - 0.002)]
    g.tube(key, 'A', 'chrome', path, 0.004, 8, MW)
    ch = g.chart(key + '_rose', 'A', 'chrome', add(P0, (0, 0, 0)), t, UP)
    for sgn in (-1, 1):
        g.knob(ch, ac + sgn * w, z, 0.0085, 0.006, 0.0025, 10, MW, off0=off)


def attendant_face(g, fk, segs, kick_a0, kick_a1, ceil_a0, ceil_a1):
    n, P0, L = FACES[fk]
    t = cross(UP, n)
    def Q(a, o, z): return add(P0, mul(t, a), mul(n, o), (0, 0, z))
    lay = layout(segs, L)
    half = L / 2 if L > 3.6 else 1e9
    regs = [[], []]
    chs = [g.chart(fk + '_frame%d' % i, 'A', 'frame', P0, t, UP, n=n, face=fk, regions=regs[i]) for i in range(2 if L > 3.6 else 1)]
    # sparkefeltet: tilbaketrukket svart plate og taket over
    kc = g.chart(fk + '_kick', 'H', 'kick', P0, t, UP, n=n)
    g.rect(kc, kick_a0, kick_a1, 0, KICK_H, MK, off=-KICK_D)
    g.quad(fk + '_kickceil', 'H', 'kickceil', Q(ceil_a0, -KICK_D, KICK_H), t, n, ceil_a1 - ceil_a0, KICK_D, MK)
    bay = 0
    for typ, a0, a1 in lay:
        i = 0 if (a0 + a1) / 2 < half else 1
        ch, rg = chs[i], regs[i]
        if typ == 'stile':
            g.rect(ch, a0, a1, KICK_H, BODY_TOP, MW)
            rg.append(('stile', a0, a1, KICK_H, BODY_TOP))
            continue
        g.rect(ch, a0, a1, KICK_H, RAIL0, MW)
        g.rect(ch, a0, a1, RAIL1, BODY_TOP, MW)
        rg += [('rail', a0, a1, KICK_H, RAIL0), ('rail', a0, a1, RAIL1, BODY_TOP)]
        key = '%s_b%d' % (fk, bay)
        bay += 1
        if typ == 'blind':
            g.recess(ch, a0, a1, RAIL0, RAIL1, 0.005, 0.005, MW)
            rg.append(('blind', a0, a1, RAIL0, RAIL1))
        elif typ == 'drawers':
            g.rect(ch, a0, a1, RAIL0, RAIL1, MW, off=-0.002)
            rg.append(('gap', a0, a1, RAIL0, RAIL1))
            for k, (z0, z1) in enumerate(((0.136, 0.372), (0.378, 0.612), (0.618, 0.852))):
                dc = g.chart('%s_dr%d' % (key, k), 'A', 'drawer', P0, t, UP, n=n, a0=a0 + 0.006, a1=a1 - 0.006, z0=z0, z1=z1)
                g.boss(dc, a0 + 0.006, a1 - 0.006, z0, z1, 0.016, 0.003, MW)
                pull(g, '%s_pull%d' % (key, k), n, P0, (a0 + a1) / 2, z1 - 0.055, 0.016)
        elif typ == 'doors':
            am = (a0 + a1) / 2
            for z0, z1, sgn in ((RAIL0, RAIL0 + 0.016, 1), (RAIL1 - 0.016, RAIL1, -1)):     # aluminiumsskinner
                g.rect(ch, a0, a1, z0, z1, MW, off=-0.001)
                rg.append(('track', a0, a1, z0, z1))
            zl, zh = RAIL0 + 0.016, RAIL1 - 0.016
            g.planar(ch, [(a0, zl), (a1, zl), (a1, zl + 0.004), (a0, zl + 0.004)], MW, [-0.001, -0.001, -0.024, -0.024])
            g.planar(ch, [(a0, zh - 0.004), (a1, zh - 0.004), (a1, zh), (a0, zh)], MW, [-0.024, -0.024, -0.001, -0.001])
            zl, zh = zl + 0.004, zh - 0.004
            rg += [('track', a0, a1, zl - 0.004, zl), ('track', a0, a1, zh, zh + 0.004)]
            # bakre dor (venstre) og fremre dor (hoyre), 6 mm hardboard; fremre overlapper 4 cm
            g.planar(ch, [(a0, zl), (a0 + 0.004, zl), (a0 + 0.004, zh), (a0, zh)], MW, [0, -0.022, -0.022, 0])
            g.rect(ch, a0 + 0.004, am - 0.024, zl, zh, MW, off=-0.022)
            g.planar(ch, [(am - 0.024, zl), (am - 0.02, zl), (am - 0.02, zh), (am - 0.024, zh)], MW, [-0.022, -0.010, -0.010, -0.022])
            g.rect(ch, am - 0.02, a1 - 0.004, zl, zh, MW, off=-0.010)
            g.planar(ch, [(a1 - 0.004, zl), (a1, zl), (a1, zh), (a1 - 0.004, zh)], MW, [-0.010, 0, 0, -0.010])
            rg += [('door', a0, am - 0.022, zl, zh), ('door', am - 0.022, a1, zl, zh)]
            for k, (ca, o) in enumerate(((a0 + 0.07, -0.022), (a1 - 0.07, -0.010))):
                cc = g.chart('%s_cup%d' % (key, k), 'A', 'cup', P0, t, UP, n=n, ca=ca, cz=0.52)
                g.knob(cc, ca, 0.52, 0.021, 0.0185, 0.0015, 14, MW, off0=o, cap=False)
                g.knob(cc, ca, 0.52, 0.0185, 0.014, -0.007, 14, MW, off0=o + 0.0015)
        else:   # open / safe: apent rom med kryssfinervegger
            c = 0.0025                      # faset kant rundt apningen
            g.recess(ch, a0, a1, RAIL0, RAIL1, c, c, MW, inner=False)
            rg.append(('opening', a0, a1, RAIL0, RAIL1))
            a0, a1, zb, zc, dp = a0 + c, a1 - c, RAIL0 + c, RAIL1 - c, DEPTH - c
            w, hgt = a1 - a0, zc - zb
            m = dict(n=n, bay=key)
            g.quad(key + '_back', 'H', 'ply', Q(a0, -DEPTH, zb), t, UP, w, hgt, MW, side='back', **m)
            g.quad(key + '_floor', 'H', 'ply', Q(a0, -c, zb), t, neg(n), w, dp, MW, side='floor', **m)
            g.quad(key + '_ceil', 'H', 'ply', Q(a0, -DEPTH, zc), t, n, w, dp, MW, side='ceil', **m)
            g.quad(key + '_wl', 'H', 'ply', Q(a0, -c, zb), neg(n), UP, dp, hgt, MW, side='wall', **m)
            g.quad(key + '_wr', 'H', 'ply', Q(a1, -DEPTH, zb), n, UP, dp, hgt, MW, side='wall', **m)
            zs = 0.50
            if w > 0.6:     # hylle, 18 mm, 2 cm inn fra fronten
                g.quad(key + '_sht', 'H', 'ply', Q(a0, -0.02, zs), t, neg(n), w, DEPTH - 0.02, MW, side='shelf', **m)
                sc = g.chart(key + '_she', 'A', 'plyedge', Q(a0, -0.02, 0), t, UP, n=n)
                g.planar(sc, [(0, zs - 0.018), (w, zs - 0.018), (w, zs - 0.0015), (0, zs - 0.0015)], MW)
                g.planar(sc, [(0, zs - 0.0015), (w, zs - 0.0015), (w, zs), (0, zs)], MW, [0, 0, -0.0015, -0.0015])
                g.quad(key + '_shb', 'H', 'ply', Q(a0, -DEPTH, zs - 0.018), t, n, w, DEPTH - 0.02, MW, side='shelfunder', **m)
            yield typ, key, a0, a1, zs, zb


def props(g, fk, typ, key, a0, a1, zs, zb):
    """Det som star under disken: poser, esker og nattsafen. Fa ting, med mening."""
    n, P0, L = FACES[fk]
    t = cross(UP, n)
    def Q(a, o, z): return add(P0, mul(t, a), mul(n, o), (0, 0, z))
    if typ == 'safe':
        # nattsafe: lakkert stalskap boltet til gulvet, innkastluke og sylinderlas
        b0, b1, zf, zt, of, ob = a0 + 0.08, a0 + 0.48, zb, zb + 0.34, -0.04, -0.29
        g.box(key + '_safe', 'B', 'safe', n, P0, b0, b1, of, ob, zf, zt, MW, bev=0.003)
        dc = g.chart(key + '_safedoor', 'A', 'safedoor', P0, t, UP, n=n, a0=b0 + 0.02, a1=b1 - 0.02, z0=zf + 0.02, z1=zt - 0.075)
        g.boss(dc, b0 + 0.02, b1 - 0.02, zf + 0.02, zt - 0.075, 0.008, 0.002, MW, off0=of)
        lc = g.chart(key + '_safelock', 'A', 'chrome', P0, t, UP, n=n)
        g.knob(lc, b0 + 0.09, (zf + zt) / 2 - 0.03, 0.017, 0.014, 0.007, 14, MW, off0=of + 0.008)          # las
        sc = g.chart(key + '_safeslot', 'A', 'safeslot', P0, t, UP, n=n, a0=b0 + 0.07, a1=b1 - 0.07, z0=zt - 0.058, z1=zt - 0.02)
        g.boss(sc, b0 + 0.07, b1 - 0.07, zt - 0.058, zt - 0.02, 0.006, 0.002, MW, off0=of)
        for k, z in enumerate((zf + 0.07, zt - 0.13)):      # hengsler
            g.tube('%s_hinge%d' % (key, k), 'A', 'steel', [Q(b1 - 0.012, of + 0.008, z), Q(b1 - 0.012, of + 0.008, z + 0.05)], 0.006, 8, MW, caps=(True, True))
        g.box(key + '_rolls', 'B', 'carton', n, P0, a0 + 0.56, a0 + 0.84, -0.05, -0.25, zb, zb + 0.16, MW, tone=2)
        g.box(key + '_bags3', 'B', 'kraft', n, P0, a0 + 0.10, a0 + 0.42, -0.04, -0.24, zs, zs + 0.11, MW, tone=1)
        g.box(key + '_tin', 'B', 'carton', n, P0, a0 + 0.55, a0 + 0.77, -0.06, -0.22, zs, zs + 0.13, MW, tone=3)
        return
    if a1 - a0 < 0.6:
        g.box(key + '_ext', 'B', 'carton', n, P0, a0 + 0.07, a0 + 0.33, -0.05, -0.26, zb, zb + 0.40, MW, tone=4)
        return
    i = int(key[-1]) + (3 if fk == 'F4' else 0)
    if i % 2 == 0:
        g.box(key + '_bags1', 'B', 'kraft', n, P0, a0 + 0.06, a0 + 0.40, -0.03, -0.25, zs, zs + 0.15, MW, tone=0)
        g.box(key + '_bags2', 'B', 'kraft', n, P0, a0 + 0.43, a0 + 0.70, -0.04, -0.24, zs, zs + 0.09, MW, tone=1)
        g.box(key + '_case', 'B', 'carton', n, P0, a0 + 0.30, a0 + 0.78, -0.05, -0.28, zb, zb + 0.27, MW, tone=0)
    else:
        g.box(key + '_case', 'B', 'carton', n, P0, a0 + 0.08, a0 + 0.46, -0.04, -0.27, zb, zb + 0.24, MW, tone=1)
        g.box(key + '_case2', 'B', 'carton', n, P0, a0 + 0.50, a0 + 0.82, -0.07, -0.27, zs, zs + 0.19, MW, tone=2)


def build_counter(lod=0):
    g = Geo('SM_CalicheLift_Counter' + ('_LOD1' if lod else ''), lod)
    # ---- topplata: laminat i tre ark (skjoter der ekte ark ville skjotes) og kantlist rundt
    OV_C, OV_A, R, NW = 0.03, 0.02, 0.03, 0.018
    x0, x1, y0, y1, ya = XW - OV_C, XA + OV_A, YE - OV_C, YN + OV_C, YA - OV_A
    prof, keep = nosing_profile()
    ri, ns = R - NW, 8 if not lod else 4
    def carc(cx, cy, d0, d1): return [(cx + ri * math.cos(math.radians(d0 + (d1 - d0) * k / ns)), cy + ri * math.sin(math.radians(d0 + (d1 - d0) * k / ns))) for k in range(ns + 1)]
    xi0, xi1, yi0, yi1, yia = x0 + NW, x1 - NW, y0 + NW, y1 - NW, ya + NW
    SEAM = -1.012
    wear = dict(card=(-1.41, -0.31))
    t1 = g.chart('top_return', 'T', 'laminate', (0, 0, TOP), (1, 0, 0), (0, 1, 0), **wear)
    g.planar(t1, [(xi0, yia), (xi1, yia), (xi1, yi1)] + carc(x0 + R, y1 - R, 90, 180), MT)
    g.rect(t1, xi1, XWALL, yia, yi1, MT)
    t2 = g.chart('top_long_a', 'T', 'laminate', (0, 0, TOP), (0, 1, 0), (-1, 0, 0), **wear)       # u = Y, v = -X
    g.rect(t2, SEAM, yia, -xi1, -xi0, MT)
    t3 = g.chart('top_long_b', 'T', 'laminate', (0, 0, TOP), (0, 1, 0), (-1, 0, 0), **wear)
    pts = [(xi0, SEAM)] + carc(x0 + R, y0 + R, 180, 270) + carc(x1 - R, y0 + R, 270, 360) + [(xi1, SEAM)]
    g.planar(t3, [(y, -x) for x, y in pts], MT)
    N = lambda key, n, P0, a0, a1, m0=0, m1=0: g.sweeps(key, 'N', 'nosing', n, P0, a0, a1, prof, MW, m0, m1, keep=keep)
    N('nose_F1', (-1, 0, 0), (x0, y1, 0), R, (y1 - y0) - R)
    N('nose_F2', (0, -1, 0), (x0, y0, 0), R, (x1 - x0) - R)
    N('nose_F3', (1, 0, 0), (x1, y0, 0), R, ya - y0, 0, -1)
    N('nose_F4', (0, -1, 0), (x1, ya, 0), 0, XWALL - x1, -1, 0)
    N('nose_F5', (0, 1, 0), (XWALL, y1, 0), 0, (XWALL - x0) - R)
    for key, cx, cy, d0 in (('nose_cF', x0 + R, y1 - R, 90), ('nose_cA', x0 + R, y0 + R, 180), ('nose_cB', x1 - R, y0 + R, 270)):
        g.revolve(key, 'N', 'nosing', (cx, cy, 0), math.radians(d0), math.radians(d0 + 90), R, prof, 8, MW, keep=keep)
    # ---- kundesidene: hulkillist i svart vinyl, panel med V-fuger, list under toppen
    customer_face(g, 'F1', 1, 1, 0.06, lo=0.02)          # panelet stopper under hjornebeslaget
    customer_face(g, 'F2', 1, 0, 0.05, cap1=True)
    customer_face(g, 'F5', 0, 1, 0.06, hi=0.02)
    # ---- hjornelist (kvartstaff R 12 mm) pa de to hjornene ved den frie enden
    Rb, pb = 0.012, 0.003
    psi = math.acos((Rb - pb) / Rb)
    for key, cx, cy, d0 in (('bead_A', XW + Rb - pb, YE + Rb - pb, 180), ('bead_B', XA - Rb + pb, YE + Rb - pb, 270)):
        g.revolve(key, 'C', 'bead', (cx, cy, 0), math.radians(d0) - psi, math.radians(d0 + 90) + psi, Rb, [(0.0, KICK_H + 0.001), (0.0, 0.8485)], 8, MW)
    # ---- hjornebeslag i aluminium pa hjornet mot dora, tre skruer i hvert ben
    for fk, lo, hi in (('F1', -0.002, 0.025), ('F5', FACES['F5'][2] - 0.025, FACES['F5'][2] + 0.002)):
        n, P0, L = FACES[fk]
        ch = g.chart(fk + '_guard', 'C', 'guard', P0, cross(UP, n), UP, n=n, lo=lo, hi=hi)
        zg0, zg1, tg = KICK_H + 0.0005, 0.8495, 0.002
        g.rect(ch, lo, hi, zg0, zg1, MW, off=tg)
        e0, e1 = (hi, hi + 0.0015) if fk == 'F1' else (lo - 0.0015, lo)
        g.planar(ch, [(e0, zg0), (e1, zg0), (e1, zg1), (e0, zg1)], MW, [tg, 0, 0, tg] if fk == 'F1' else [0, tg, tg, 0])
        if not lod:
            for k, z in enumerate((0.17, 0.47, 0.77)):
                sc = g.chart('%s_screw%d' % (fk, k), 'C', 'screw', P0, cross(UP, n), UP, n=n, ca=(lo + hi) / 2, cz=z)
                g.knob(sc, (lo + hi) / 2, z, 0.0048, 0.0036, 0.0012, 10, MW, off0=0.002, dome=0.0006)
    # ---- betjentsiden: ramme, apne rom, skuffer, skyvedorer, nattsafe
    L3, L4 = FACES['F3'][2], FACES['F4'][2]
    g.quad('F3_kickside', 'H', 'kick', (XA, YE + 0.04, 0), (-1, 0, 0), UP, KICK_D, KICK_H, MK)
    for fk, segs, ka in (('F3', SEG3, (0.04, L3 + KICK_D, 0.04, L3)), ('F4', SEG4, (-KICK_D, L4, -KICK_D, L4))):
        for bay in list(attendant_face(g, fk, segs, *ka)):
            props(g, fk, *bay)
    return g


def build_rack(lod=0):
    """Godterireol i epoxylakkert trad, 1.90 x 0.25 x 0.90 m, tre hyller pa 0.14, 0.44 og 0.72 m.
    Lokalt: X langs, ryggen mot disken pa +Y, Z opp. Pivot nederst midt i fotavtrykket."""
    g = Geo('SM_CalicheLift_CandyRack' + ('_LOD1' if lod else ''), lod)
    M = 'M_CalicheLift_CandyRack'
    L, D = 1.90, 0.25
    def Q(x, d, z): return (x, D / 2 - d, z)       # d = avstand fra diskens flate
    def bend(pts, r=0.02, n=3):
        out = [pts[0]]
        for a, b, c in zip(pts, pts[1:], pts[2:]):
            la, lc = math.dist(a, b), math.dist(b, c)
            pa = tuple(b[i] + (a[i] - b[i]) * r / la for i in range(3))
            pc = tuple(b[i] + (c[i] - b[i]) * r / lc for i in range(3))
            for k in range(n + 1):
                s = k / n
                out.append(tuple((1 - s) ** 2 * pa[i] + 2 * s * (1 - s) * b[i] + s * s * pc[i] for i in range(3)))
        return out + [pts[-1]]
    shelves = (0.14, 0.44, 0.72)
    for fi, x in enumerate((-0.94, 0.0, 0.94)):
        g.tube('frame%d' % fi, 'R', 'wire', bend([Q(x, 0.016, 0.004), Q(x, 0.016, 0.9), Q(x, 0.243, 0.80), Q(x, 0.243, 0.004)]), 0.006, 8, M)
        for k, d in enumerate((0.016, 0.2415)):
            g.tube('foot%d_%d' % (fi, k), 'R', 'rubber', [Q(x, d, 0.0), Q(x, d, 0.022)], 0.0085, 8, M, caps=(False, True))
        for k, y in enumerate(shelves):
            g.tube('arm%d_%d' % (fi, k), 'R', 'wire', [Q(x, 0.016, y - 0.0132), Q(x, 0.243, y - 0.0132)], 0.004, 4, M)
    step = 0.125 if lod else 0.0625
    for k, y in enumerate(shelves):
        for j, d in enumerate((0.012, 0.085, 0.165, 0.238)):
            g.tube('rail%d_%d' % (k, j), 'R', 'wire', [Q(-L / 2 + 0.004, d, y - 0.0062), Q(L / 2 - 0.004, d, y - 0.0062)], 0.003, 6, M, caps=(True, True))
        g.tube('lip%d' % k, 'R', 'wire', [Q(-L / 2 + 0.004, 0.2432, y + 0.0335), Q(L / 2 - 0.004, 0.2432, y + 0.0335)], 0.003, 6, M, caps=(True, True), lip=1)
        i, x = 0, -0.9375
        while x < 0.94:
            if not lod or i % 2 == 0:
                g.tube('x%d_%d' % (k, i), 'R', 'wire', [Q(x, 0.006, y - 0.0016), Q(x, 0.2432, y - 0.0016), Q(x, 0.2432, y + 0.031)], 0.0016, 4, M, caps=(False, True), lip=1)
            i, x = i + 1, x + 0.0625
        # prislist: kremhvit plastprofil hengt pa forreste trad, med prislapper
        ch = g.chart('ticket%d' % k, 'R', 'ticket', (-L / 2 + 0.01, -D / 2 + 0.0035, 0), (1, 0, 0), UP, shelf=k)
        g.boss(ch, 0, L - 0.02, y - 0.036, y - 0.008, 0.003, 0.001, M)
    return g


# ---------------------------------------------------------------- pakking i atlaset
def pack(charts, W, H, base, cls_fac, fixed=(), pad=6):
    """Hyllepakking uten rotasjon. Klasser i `fixed` holder full tetthet; resten far en felles faktor f."""
    charts = [c for c in charts if c.b[0] < 1e8]

    def attempt(f):
        items = []
        for c in charts:
            sc = base * cls_fac[c.cls] * (1.0 if c.cls in fixed else f)
            w, h = math.ceil((c.b[1] - c.b[0]) * sc) + 2 * pad, math.ceil((c.b[3] - c.b[2]) * sc) + 2 * pad
            if w > W:
                return None
            items.append((h, w, c, sc))
        items.sort(key=lambda it: (-it[0], -it[1], it[2].key))
        rows, y, out = [], 0, {}                  # rows: [y, h, x_used]
        for h, w, c, sc in items:
            for r in rows:
                if r[1] >= h and r[2] + w <= W:
                    out[c.key] = (r[2] + pad, r[0] + pad, sc)
                    r[2] += w
                    break
            else:
                if y + h > H:
                    return None
                rows.append([y, h, w])
                out[c.key] = (pad, y + pad, sc)
                y += h
        return out
    lo, hi, best = 0.05, 1.0, attempt(1.0)
    if best:
        lo = 1.0
    else:
        for _ in range(20):
            mid = (lo + hi) / 2
            r = attempt(mid)
            if r:
                best, lo = r, mid
            else:
                hi = mid
    assert best, 'atlaset er for lite'
    for c in charts:
        c.rect, c.res, c.pad = best[c.key], (W, H), pad
    return lo


def apply_layout(lodgeo, geo0):
    for k, c in lodgeo.charts.items():
        if c.b[0] > 1e8:
            continue
        c0 = geo0.charts[k]
        assert c.b[0] >= c0.b[0] - 1e-6 and c.b[1] <= c0.b[1] + 1e-6 and c.b[2] >= c0.b[2] - 1e-6 and c.b[3] <= c0.b[3] + 1e-6, k
        c.b, c.rect, c.res, c.pad = list(c0.b), c0.rect, c0.res, c0.pad


def final_uv(ch, u, v):
    x0, y0, sc = ch.rect
    return ((x0 + (u - ch.b[0]) * sc) / ch.res[0], (y0 + (v - ch.b[2]) * sc) / ch.res[1])


def mesh_data(geo):
    """Sveiser like hjorner. Gir verts, faces (indekser), uvs (per hjorne), mats (per flate), tris."""
    index, verts, faces, uvs, mats, tris = {}, [], [], [], [], 0
    for pts, fuv, ch, mat in geo.faces:
        f, fu = [], []
        for p, (u, v) in zip(pts, fuv):
            k = (round(p[0], 5), round(p[1], 5), round(p[2], 5))
            if k not in index:
                index[k] = len(verts)
                verts.append(p)
            if f and index[k] in (f[-1], f[0]):       # sammenfalte hjorner (profil dreid om eget punkt)
                continue
            f.append(index[k])
            fu.append(final_uv(ch, u, v))
        if len(set(f)) < 3:
            continue
        faces.append(f)
        uvs.append(fu)
        mats.append(mat)
        tris += len(f) - 2
    return verts, faces, uvs, mats, tris


CLS_BODY = {'N': 1.0, 'A': 1.0, 'C': 0.85, 'H': 0.38, 'B': 0.5}
ATLAS = {'top': (4096, 2048), 'body': (4096, 4096), 'rack': (2048, 2048)}


def atlas_of(ch):
    return 'rack' if ch.cls == 'R' else 'top' if ch.kind == 'laminate' else 'body'


def all_geo():
    c0, c1, r0, r1 = build_counter(0), build_counter(1), build_rack(0), build_rack(1)
    cs = list(c0.charts.values())
    ft = pack([c for c in cs if atlas_of(c) == 'top'], *ATLAS['top'], 1024.0, {'T': 1.0}, pad=8)
    fb = pack([c for c in cs if atlas_of(c) == 'body'], *ATLAS['body'], 1024.0, CLS_BODY, fixed=('N',))
    fr = pack(list(r0.charts.values()), *ATLAS['rack'], 1024.0, {'R': 1.0})
    apply_layout(c1, c0)
    apply_layout(r1, r0)
    return dict(counter=c0, counter_lod1=c1, rack=r0, rack_lod1=r1, f_top=ft, f_body=fb, f_rack=fr)


if __name__ == '__main__':
    G = all_geo()
    for k in ('counter', 'counter_lod1', 'rack', 'rack_lod1'):
        g = G[k]
        v, f, uv, m, tris = mesh_data(g)
        xs, ys, zs = zip(*v)
        print(k, 'tris', tris, 'verts', len(v), 'charts', len(g.charts), 'bounds', [round(q, 4) for q in (min(xs), max(xs), min(ys), max(ys), min(zs), max(zs))])
    print('tetthet px/m: topp %.0f, kropp A %.0f / C %.0f / H %.0f, kantlist 1024, reol %.0f' % (
        1024 * G['f_top'], 1024 * G['f_body'], 1024 * .85 * G['f_body'], 1024 * .38 * G['f_body'], 1024 * G['f_rack']))
    for at, (W, H) in ATLAS.items():
        cs = [c for k in ('counter', 'rack') for c in G[k].charts.values() if c.rect and atlas_of(c) == at]
        print(at, 'atlasbruk %.1f %%' % (100 * sum((c.b[1] - c.b[0]) * (c.b[3] - c.b[2]) * c.rect[2] ** 2 for c in cs) / (W * H)))
