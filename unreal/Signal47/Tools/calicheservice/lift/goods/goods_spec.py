"""Varene som enkeltenheter (bølge 2, objekt `goods`): alle tall, all geometri, UV-lapper og atlaspakking. Ren Python.

  python3 goods_spec.py            skriver ut enheter, trekanter, lapper og atlasfyll (ingen Blender)

Akser (Blender, meter): X bredde langs hyllekanten, Y dybde, Z opp. Pivot nederst i midten av fotavtrykket.
Forsiden (hovedetiketten) vender mot -Y. Etter FBX-import (samme regel som bølge 1) blir det Unreal +Y.
Flater er (punkter, lapp, uv i meter i lappen, v opp). Alle enheter deler ett atlas og ett materiale.
"""
import math

SEED = 1986
TEX = 4096
PAD = 5                     # piksler luft rundt hver lapp (fylles med kantfargen)
UNIT_PPM = 3072             # px/m på enhetene (se README: hvorfor ikke 1024)
CARTON_PPM = 1024           # px/m på kartongene (butikkens fellesmål)
MAT = 'M_CalicheLift_Goods'
TSET = 'T_CalicheLift_Goods'
PREFIX = 'SM_CalicheLift_Goods_'

# hyllene fra bølge 1 (gondola.json facing_grid, cooler_wall.json facing_grid)
FACING_W = 0.11
DEPTHS = dict(gondola_side_shelf=0.39, gondola_side_base=0.41, gondola_cap_shelf=0.25, gondola_cap_base=0.27)
COOLER_CELL = 0.072
COOLER_COLS, COOLER_ROWS = 10, 9
COOLER_CLEAR = 0.325
GAP_X, GAP_Y = 0.004, 0.003  # luft mellom naboer i bredde og dybde

PATCH = {}                  # nøkkel -> dict(w, h, ppm)


def patch(key, w, h, ppm=None):
    ppm = ppm or UNIT_PPM
    if key in PATCH:
        p = PATCH[key]
        assert abs(p['w'] - w) < 1e-9 and abs(p['h'] - h) < 1e-9, key
    else:
        PATCH[key] = dict(w=w, h=h, ppm=ppm)
    return key


# ------------------------------------------------------------------ former
def add(a, b, s=1.0):
    return (a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s)


def box(pre, w, d, h, c=0.0015, lod=0, ppm=None, keys=None):
    """Avfaset eske, 44 trekanter (LOD1: 12). Lapper: front, back, left, right, top, bottom."""
    k = dict(front=pre + '.front', back=pre + '.back', right=pre + '.right', left=pre + '.left', top=pre + '.top', bottom=pre + '.bottom')
    k.update(keys or {})
    F = dict(
        front=((0, -1, 0), (1, 0, 0), (0, 0, 1), (-w / 2, -d / 2, 0), w, h),
        back=((0, 1, 0), (-1, 0, 0), (0, 0, 1), (w / 2, d / 2, 0), w, h),
        right=((1, 0, 0), (0, 1, 0), (0, 0, 1), (w / 2, -d / 2, 0), d, h),
        left=((-1, 0, 0), (0, -1, 0), (0, 0, 1), (-w / 2, d / 2, 0), d, h),
        top=((0, 0, 1), (1, 0, 0), (0, 1, 0), (-w / 2, -d / 2, h), w, d),
        bottom=((0, 0, -1), (1, 0, 0), (0, -1, 0), (-w / 2, d / 2, 0), w, d))
    out = []
    for name, (N, U, V, O, a, b) in F.items():
        key = patch(k[name], a, b, ppm)
        P = lambda u, v: add(add(O, U, u), V, v)
        Q = lambda u, v: add(P(u, v), N, -c)          # samme punkt, c inn fra flaten (naboflatens innerkant)
        if lod or c <= 0:
            out.append(((P(0, 0), P(a, 0), P(a, b), P(0, b)), key, ((0, 0), (a, 0), (a, b), (0, b))))
            continue
        out.append(((P(c, c), P(a - c, c), P(a - c, b - c), P(c, b - c)), key, ((c, c), (a - c, c), (a - c, b - c), (c, b - c))))
        strips = []
        if name in ('front', 'back'):
            strips += ['b', 't', 'l', 'r']
        elif name in ('top', 'bottom'):
            strips += ['l', 'r']
        for s in strips:
            if s == 'b':
                out.append(((Q(c, 0), Q(a - c, 0), P(a - c, c), P(c, c)), key, ((c, 0), (a - c, 0), (a - c, c), (c, c))))
            if s == 't':
                out.append(((P(c, b - c), P(a - c, b - c), Q(a - c, b), Q(c, b)), key, ((c, b - c), (a - c, b - c), (a - c, b), (c, b))))
            if s == 'l':
                out.append(((Q(0, c), P(c, c), P(c, b - c), Q(0, b - c)), key, ((0, c), (c, c), (c, b - c), (0, b - c))))
            if s == 'r':
                out.append(((P(a - c, c), Q(a, c), Q(a, b - c), P(a - c, b - c)), key, ((a - c, c), (a, c), (a, b - c), (a - c, b - c))))
        if name in ('front', 'back'):
            out.append(((Q(c, 0), P(c, c), Q(0, c)), key, ((c, 0), (c, c), (0, c))))
            out.append(((Q(a - c, 0), Q(a, c), P(a - c, c)), key, ((a - c, 0), (a, c), (a - c, c))))
            out.append(((P(a - c, b - c), Q(a, b - c), Q(a - c, b)), key, ((a - c, b - c), (a, b - c), (a - c, b))))
            out.append(((P(c, b - c), Q(c, b), Q(0, b - c)), key, ((c, b - c), (c, b), (0, b - c))))
    return out


def lathe(pre, rings, bands, n=12, lod=0, rnom=None, hwrap=None, rtop=None, cap_bottom=True, cap_top=True, keys=None, rbot=None):
    """Dreid form. rings: (r, z) fra bunnsenter og opp langs utsiden. bands[i] mellom ring i og i+1:
    ('wrap',) v = z;  ('top', ra, rb) / ('bot', ra, rb) / ('in',) skive- eller innerveggslapp med uv-radius.
    Søm i bakkant (+Y), forsidens midte er u = W/2. LOD1: halvt antall sider og annenhvert bånd merket 'x' slås sammen."""
    k = dict(wrap=pre + '.wrap', top=pre + '.top', bot=pre + '.bot', inn=pre + '.in')
    k.update(keys or {})
    if lod:
        n = n // 2
        keep = [i for i, r in enumerate(rings) if len(r) < 3]
        nb = []
        for a, b in zip(keep, keep[1:]):
            first, last = bands[a], bands[b - 1]
            assert first[0] == last[0], (pre, a, b)
            nb.append((first[0], first[1], last[2]) if first[0] in ('top', 'bot') else first)
        rings, bands = [rings[i] for i in keep], nb
    assert len(bands) == len(rings) - 1, pre
    rings = [r[:2] for r in rings]
    rnom = rnom or max(r for r, z in rings)
    hwrap = hwrap or max(z for r, z in rings)
    rtop = rtop or rnom
    rbot = rbot or rtop
    W = 2 * math.pi * rnom
    kw = patch(k['wrap'], W, hwrap)
    out = []

    def pos(r, z, i):
        f = 2 * math.pi * i / n
        return (-r * math.sin(f), r * math.cos(f), z)

    def disc(key, rho, i, mirror):
        f = 2 * math.pi * i / n
        c = rbot if mirror else rtop
        return (c + (rho * math.sin(f) if mirror else -rho * math.sin(f)), c + rho * math.cos(f))

    for j, bd in enumerate(bands):
        (r0, z0), (r1, z1) = rings[j], rings[j + 1]
        for i in range(n):
            pts = (pos(r0, z0, i), pos(r0, z0, i + 1), pos(r1, z1, i + 1), pos(r1, z1, i))
            if bd[0] == 'wrap':
                uv = ((i / n * W, z0), ((i + 1) / n * W, z0), ((i + 1) / n * W, z1), (i / n * W, z1))
                key = kw
            elif bd[0] == 'in':
                # innervegg (tape-rullens kjerne): egen lapp; sett innenfra går u motsatt vei
                Wi = 2 * math.pi * r0
                key = patch(k['inn'], Wi, abs(z1 - z0))
                uv = (((n - i) / n * Wi, z0), ((n - i - 1) / n * Wi, z0), ((n - i - 1) / n * Wi, z1), ((n - i) / n * Wi, z1))
            else:
                mir = bd[0] == 'bot'
                key = patch(k['bot'], 2 * rbot, 2 * rbot) if mir else patch(k['top'], 2 * rtop, 2 * rtop)
                uv = (disc(key, bd[1], i, mir), disc(key, bd[1], i + 1, mir), disc(key, bd[2], i + 1, mir), disc(key, bd[2], i, mir))
            out.append((pts, key, uv))
    if cap_bottom:
        r, z = rings[0]
        key = patch(k['bot'], 2 * rbot, 2 * rbot)
        rho = bands[0][1] if bands[0][0] == 'bot' else r
        out.append((tuple(pos(r, z, i) for i in range(n - 1, -1, -1)), key, tuple(disc(key, rho, i, True) for i in range(n - 1, -1, -1))))
    if cap_top:
        r, z = rings[-1]
        key = patch(k['top'], 2 * rtop, 2 * rtop)
        rho = bands[-1][2] if bands[-1][0] == 'top' else r
        out.append((tuple(pos(r, z, i) for i in range(n)), key, tuple(disc(key, rho, i, False) for i in range(n))))
    return out


FILM = 0.00015                # halve tykkelsen i sveisene: forside og bakside deler aldri punkter


def bag(pre, w, h, t, fin=0.009, nx=4, ny=4, lod=0):
    """Putepose med flate sveiser oppe og nede. Front- og baklapp, begge w x h."""
    if lod:
        nx, ny = 2, 2
    kf, kb = patch(pre + '.front', w, h), patch(pre + '.back', w, h)
    out = []

    def th(i, j):
        u, v = i / nx, j / ny
        return t / 2 * (math.sin(math.pi * u) ** 0.55) * (math.sin(math.pi * v) ** 0.5) if 0 < i < nx and 0 < j < ny else FILM

    def xz(i, j):
        u, v = i / nx, j / ny
        pinch = 1 - 0.035 * math.sin(math.pi * v)       # posen trekker seg litt inn på midten når den er fylt
        return (-w / 2 + u * w) * pinch, fin + v * (h - 2 * fin)

    for j in range(ny):
        for i in range(nx):
            c = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            pf = tuple((xz(a, b)[0], -th(a, b), xz(a, b)[1]) for a, b in c)
            out.append((pf, kf, tuple((a / nx * w, fin + b / ny * (h - 2 * fin)) for a, b in c)))
            cb = c[::-1]
            pb = tuple((xz(a, b)[0], th(a, b), xz(a, b)[1]) for a, b in cb)
            out.append((pb, kb, tuple((w - a / nx * w, fin + b / ny * (h - 2 * fin)) for a, b in cb)))
    for (z0, z1) in ((0.0, fin), (h - fin, h)):
        out.append((((-w / 2, -FILM, z0), (w / 2, -FILM, z0), (w / 2, -FILM, z1), (-w / 2, -FILM, z1)), kf, ((0, z0), (w, z0), (w, z1), (0, z1))))
        out.append((((w / 2, FILM, z0), (-w / 2, FILM, z0), (-w / 2, FILM, z1), (w / 2, FILM, z1)), kb, ((0, z0), (w, z0), (w, z1), (0, z1))))
    return out


def card(pre, w, h, bw, bh, bd, bz, tk=0.0012, lod=0):
    """Blisterkort: papp w x h (tykkelse tk) med plastboble bw x bh x bd, boblas underkant bz over kortets underkant.
    Kortet står på høykant, forsiden mot -Y, kortets bakside i Y = 0 + (bd + tk)/2 slik at fotavtrykket er sentrert."""
    kf, kb = patch(pre + '.front', w, h), patch(pre + '.back', w, h)
    D = bd + tk
    yf, yb = -D / 2 + bd, D / 2                    # kortets forside og bakside
    x0, x1, z0, z1 = -bw / 2, bw / 2, bz, bz + bh
    out = []
    P = lambda x, z, y=yf: (x, y, z)
    U = lambda x, z: (x + w / 2, z)
    # ramma rundt bobla (fire felt)
    for (a, b, c, d) in (((-w / 2, 0), (w / 2, 0), (w / 2, z0), (-w / 2, z0)), ((-w / 2, z1), (w / 2, z1), (w / 2, h), (-w / 2, h)),
                         ((-w / 2, z0), (x0, z0), (x0, z1), (-w / 2, z1)), ((x1, z0), (w / 2, z0), (w / 2, z1), (x1, z1))):
        out.append(((P(*a), P(*b), P(*c), P(*d)), kf, (U(*a), U(*b), U(*c), U(*d))))
    # bakside og kanter (kantene tar en stripe i baksidelappens ytterkant)
    out.append((((w / 2, yb, 0), (-w / 2, yb, 0), (-w / 2, yb, h), (w / 2, yb, h)), kb, ((0, 0), (w, 0), (w, h), (0, h))))
    e = 0.0008
    for (p, q) in (((-w / 2, 0), (w / 2, 0)), ((w / 2, 0), (w / 2, h)), ((w / 2, h), (-w / 2, h)), ((-w / 2, h), (-w / 2, 0))):
        ua, ub = (w / 2 - p[0], p[1]), (w / 2 - q[0], q[1])
        ia = (min(max(ua[0], e), w - e), min(max(ua[1], e), h - e))
        ib = (min(max(ub[0], e), w - e), min(max(ub[1], e), h - e))
        out.append((((p[0], yb, p[1]), (q[0], yb, q[1]), (q[0], yf, q[1]), (p[0], yf, p[1])), kb, (ub, ua, ia, ib)))
    # bobla: to trinn (avrundet kant) og flat front, plan projeksjon inn i frontlappen
    s1, s2 = 0.0022, 0.0055
    ringz = [(0.0, 0.0), (s1, bd * 0.72), (s2, bd)] if not lod else [(0.0, 0.0), (s2 * 0.7, bd)]
    for (i0, d0), (i1, d1) in zip(ringz, ringz[1:]):
        a = [(x0 + i0, z0 + i0), (x1 - i0, z0 + i0), (x1 - i0, z1 - i0), (x0 + i0, z1 - i0)]
        b = [(x0 + i1, z0 + i1), (x1 - i1, z0 + i1), (x1 - i1, z1 - i1), (x0 + i1, z1 - i1)]
        for e_ in range(4):
            f = (e_ + 1) % 4
            out.append(((P(*a[e_], yf - d0), P(*a[f], yf - d0), P(*b[f], yf - d1), P(*b[e_], yf - d1)), kf, (U(*a[e_]), U(*a[f]), U(*b[f]), U(*b[e_]))))
    i1, d1 = ringz[-1]
    b = [(x0 + i1, z0 + i1), (x1 - i1, z0 + i1), (x1 - i1, z1 - i1), (x0 + i1, z1 - i1)]
    out.append((tuple(P(*q, yf - d1) for q in b), kf, tuple(U(*q) for q in b)))
    return out


def prism(pre, outline, z0, z1, bevel, inset, lod=0):
    """Omriss (mot klokka sett ovenfra) trukket opp fra z0 til z1 med avrundet overkant. Lapper: top, bottom, side."""
    xs, ys = [p[0] for p in outline], [p[1] for p in outline]
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    w, d = x1 - x0, y1 - y0
    kt, kb = patch(pre + '.top', w, d), patch(pre + '.bottom', w, d)
    n = len(outline)
    per = [0.0]
    for i in range(n):
        a, b = outline[i], outline[(i + 1) % n]
        per.append(per[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    ks = patch(pre + '.side', per[-1], z1 - z0)
    cx, cy = sum(xs) / n, sum(ys) / n
    ins = [(cx + (p[0] - cx) * (1 - inset / (0.5 * w)), cy + (p[1] - cy) * (1 - inset / (0.5 * d))) for p in outline]
    zb = z1 - bevel if not lod else z1
    out = []
    UT = lambda p: (p[0] - x0, p[1] - y0)
    UB = lambda p: (x1 - p[0], p[1] - y0)
    for i in range(n):
        a, b = outline[i], outline[(i + 1) % n]
        out.append((((a[0], a[1], z0), (b[0], b[1], z0), (b[0], b[1], zb), (a[0], a[1], zb)), ks,
                    ((per[i], 0), (per[i + 1], 0), (per[i + 1], zb - z0), (per[i], zb - z0))))
        if not lod:
            ia, ib = ins[i], ins[(i + 1) % n]
            out.append((((a[0], a[1], zb), (b[0], b[1], zb), (ib[0], ib[1], z1), (ia[0], ia[1], z1)), kt, (UT(a), UT(b), UT(ib), UT(ia))))
    top = ins if not lod else outline
    c = (cx, cy)                                  # vifte rundt tyngdepunktet: omrisset er stjerneformet derfra, også i tommelgropa
    for i in range(n):
        a, b = top[i], top[(i + 1) % n]
        out.append((((c[0], c[1], z1), (a[0], a[1], z1), (b[0], b[1], z1)), kt, (UT(c), UT(a), UT(b))))
        a, b = outline[i], outline[(i + 1) % n]
        out.append((((c[0], c[1], z0), (b[0], b[1], z0), (a[0], a[1], z0)), kb, (UB(c), UB(b), UB(a))))
    return out


def move(faces, dx=0.0, dy=0.0, dz=0.0, yaw_deg=0.0):
    c, s = math.cos(math.radians(yaw_deg)), math.sin(math.radians(yaw_deg))
    return [(tuple((p[0] * c - p[1] * s + dx, p[0] * s + p[1] * c + dy, p[2] + dz) for p in pts), key, uv) for pts, key, uv in faces]


# ------------------------------------------------------------------ enhetene
def can12(pre, lod, ends='can'):
    """12 oz aluminiumsboks 1986: rett vegg, innsnevret topp, forsenket lokk. Ø 66 mm, 122 mm. 140 trekanter."""
    r = 0.033
    rings = [(0.0245, 0.0), (r, 0.008), (r, 0.109), (0.0288, 0.122), (0.0268, 0.122), (0.0262, 0.1185)]
    bands = [('wrap',), ('wrap',), ('wrap',), ('top', 0.0288, 0.0268), ('top', 0.0268, 0.0235)]
    return lathe(pre, rings, bands, 12, lod, rnom=r, hwrap=0.122, rtop=0.033, keys=dict(top=ends + '.top', bot=ends + '.bot'))


def food_can(pre, r, h, lod, lid=None):
    """Hermetikk- eller komposittboks med falset topp (bunnfalsen ligger i normalkartet). lid = høyde på plastlokk."""
    b = 0.0035
    if lid:
        rings = [(r, 0.0), (r, h - lid), (r + 0.0012, h - lid + 0.0008, 'x'), (r + 0.0012, h - 0.0012), (r - 0.0006, h), (r - 0.008, h)]
        bands = [('wrap',), ('wrap',), ('wrap',), ('top', r + 0.0012, r - 0.0006), ('top', r - 0.0006, r - 0.008)]
    else:
        rings = [(r, 0.0), (r, h - b - 0.0008), (r + 0.0008, h - b, 'x'), (r + 0.0008, h), (r - 0.0025, h), (r - 0.0035, h - 0.003)]
        bands = [('wrap',), ('wrap',), ('wrap',), ('top', r + 0.0008, r - 0.0025), ('top', r - 0.0025, r - 0.0055)]
    return lathe(pre, rings, bands, 12, lod, rnom=r, hwrap=h, rtop=r + 0.0012)


def bottle(pre, lod):
    """10 oz returflaske i glass med kronekork. Ø 62 mm, 235 mm. 10 sider, 156 trekanter."""
    rings = [(0.031, 0.0), (0.031, 0.118), (0.0235, 0.152, 'x'), (0.0145, 0.186), (0.0128, 0.2215), (0.0146, 0.2225, 'x'), (0.0146, 0.2305), (0.012, 0.235)]
    bands = [('wrap',)] * 7
    return lathe(pre, rings, bands, 10, lod, rnom=0.031, hwrap=0.235, rtop=0.0146, rbot=0.031)


def tape_roll(pre, lod):
    """Tape-rull liggende: Ø 100 mm, kjerne Ø 38 mm, 38 mm bred."""
    ro, ri, h = 0.050, 0.019, 0.038
    rings = [(ri, 0.0), (ro, 0.0), (ro, h - 0.0015, 'x'), (ro - 0.0015, h), (ri, h), (ri, 0.0)]
    bands = [('bot', ri, ro), ('wrap',), ('wrap',), ('top', ro - 0.0015, ri), ('in',)]
    return lathe(pre, rings, bands, 12, lod, rnom=ro, hwrap=h, rtop=ro, cap_bottom=False, cap_top=False)


GLOVE = [(-0.040, 0.000), (0.040, 0.000), (0.043, 0.062), (0.050, 0.078), (0.0525, 0.118), (0.0505, 0.150), (0.043, 0.212), (0.030, 0.230),
         (0.006, 0.235), (-0.016, 0.228), (-0.030, 0.205), (-0.0355, 0.162), (-0.0525, 0.138), (-0.0525, 0.106), (-0.044, 0.078), (-0.042, 0.060)]


def gloves(pre, lod):
    """Et par arbeidshansker lagt håndflate mot håndflate med papirbanderole; mansjetten mot -Y (forkanten)."""
    o = [(x, y - 0.1175) for x, y in GLOVE]
    return prism(pre, o, 0.0, 0.032, 0.007, 0.006, lod)


def postcards(pre, lod):
    """Bunke på ca. 40 kort, 100 x 148 mm, med det øverste kortet vridd to grader."""
    f = box(pre, 0.100, 0.148, 0.0125, 0.0008, lod)
    if not lod:
        top = box(pre + '.loose', 0.100, 0.148, 0.0006, 0, 1, keys=dict(front=pre + '.loose.e1', back=pre + '.loose.e2', left=pre + '.loose.e3', right=pre + '.loose.e4', top=pre + '.loose.top'))
        f += move([t for t in top if not t[1].endswith('.bottom')], dz=0.0125, yaw_deg=2.0)
    return f


CARTON = (0.36, 0.26, 0.22)      # ytre mål på seksjonskartongen
SECTIONS = ['GROCERY', 'SNACKS', 'MOTOR', 'COOLER', 'TRAVEL']


def carton_closed(sec, lod):
    w, d, h = CARTON
    pre = 'carton.' + sec
    return box(pre, w, d, h, 0.004, lod, CARTON_PPM, keys=dict(bottom='carton.bottom'))


def carton_open(sec, lod, content=True):
    """Åpen kartong: klaffene henger ut og ned langs sidene. content: malt flate med enhetenes topper 35 mm under kanten."""
    w, d, h = CARTON
    tw, fl, ang = 0.004, d / 2, math.radians(13)
    pre, P = 'carton.' + sec, CARTON_PPM
    out = [f for f in box(pre, w, d, h, 0, 1, P, keys=dict(bottom='carton.bottom')) if not f[1].endswith('.top')]
    zc = h - 0.035 if content else tw
    iw, idp = w - 2 * tw, d - 2 * tw
    # innervegger (lang, lang, kort, kort) fra kanten ned til innholdet
    kl, ks2 = patch('carton.in_long', iw, h, P), patch('carton.in_long2', iw, h, P)
    kk, kk2 = patch('carton.in_short', idp, h, P), patch('carton.in_short2', idp, h, P)
    out.append((((iw / 2, -idp / 2, zc), (-iw / 2, -idp / 2, zc), (-iw / 2, -idp / 2, h), (iw / 2, -idp / 2, h)), kl, ((0, zc), (iw, zc), (iw, h), (0, h))))
    out.append((((-iw / 2, idp / 2, zc), (iw / 2, idp / 2, zc), (iw / 2, idp / 2, h), (-iw / 2, idp / 2, h)), ks2, ((0, zc), (iw, zc), (iw, h), (0, h))))
    out.append((((iw / 2, idp / 2, zc), (iw / 2, -idp / 2, zc), (iw / 2, -idp / 2, h), (iw / 2, idp / 2, h)), kk, ((0, zc), (idp, zc), (idp, h), (0, h))))
    out.append((((-iw / 2, -idp / 2, zc), (-iw / 2, idp / 2, zc), (-iw / 2, idp / 2, h), (-iw / 2, -idp / 2, h)), kk2, ((0, zc), (idp, zc), (idp, h), (0, h))))
    # kanten (bølgepappens snitt)
    kr = patch('carton.rim', w, 16 * tw, P)
    for i, (a, b, c, e) in enumerate((((-w / 2, -d / 2), (w / 2, -d / 2), (iw / 2, -idp / 2), (-iw / 2, -idp / 2)), ((w / 2, d / 2), (-w / 2, d / 2), (-iw / 2, idp / 2), (iw / 2, idp / 2)),
                                      ((w / 2, -d / 2), (w / 2, d / 2), (iw / 2, idp / 2), (iw / 2, -idp / 2)), ((-w / 2, d / 2), (-w / 2, -d / 2), (-iw / 2, -idp / 2), (-iw / 2, idp / 2)))):
        L = w if i < 2 else d
        v0 = i * tw
        out.append((tuple((p[0], p[1], h) for p in (a, b, c, e)), kr, ((0, v0), (L, v0), (L - tw, v0 + tw), (tw, v0 + tw))))
    # innhold eller bunn
    kc = patch(pre + '.tops' if content else 'carton.in_bottom', iw, idp, P)
    out.append((((-iw / 2, -idp / 2, zc), (iw / 2, -idp / 2, zc), (iw / 2, idp / 2, zc), (-iw / 2, idp / 2, zc)), kc, ((0, 0), (iw, 0), (iw, idp), (0, idp))))
    # fire klaffer, tosidige
    s, c_ = math.sin(ang), math.cos(ang)
    for name, (ax, ay, L) in dict(f=(0, -1, w), b=(0, 1, w), r=(1, 0, d), l=(-1, 0, d)).items():
        ka, kb_ = patch('carton.flap_%s_out' % name, L, fl, P), patch('carton.flap_%s_in' % name, L, fl, P)
        tx, ty = -ay, ax                                            # langs hengselet, mot klokka sett ovenfra
        hx, hy = ax * (w / 2 if ax else 0), ay * (d / 2 if ay else 0)
        hx, hy = hx + ax * 0.0003, hy + ay * 0.0003                 # klaffen deler ikke kant med veggen (egen flate, egen skyggelegging)
        e0 = (hx - tx * L / 2, hy - ty * L / 2, h)
        e1 = (hx + tx * L / 2, hy + ty * L / 2, h)
        dv = (ax * s * fl, ay * s * fl, -c_ * fl)
        f0, f1 = add(e0, dv), add(e1, dv)
        g = 0.006                                                    # klaffen smalner litt mot enden (skåret hjørne)
        f0, f1 = add(f0, (tx, ty, 0), g), add(f1, (tx, ty, 0), -g)
        out.append(((f0, f1, e1, e0), ka, ((g, 0), (L - g, 0), (L, fl), (0, fl))))
        nn = (ax * c_, ay * c_, s)                                    # klaffens utside peker ut og opp
        b0, b1, c0, c1 = add(f0, nn, -tw), add(f1, nn, -tw), add(e0, nn, -tw), add(e1, nn, -tw)
        out.append(((b1, b0, c0, c1), kb_, ((g, 0), (L - g, 0), (L, fl), (0, fl))))
        row = (4 + 3 * 'fbrl'.index(name)) * tw                      # pappens snitt rundt klaffen: tre striper i kantlappen
        out.append(((b0, b1, f1, f0), kr, ((g, row), (L - g, row), (L - g, row + tw), (g, row + tw))))
        out.append(((b1, c1, e1, f1), kr, ((0, row + tw), (fl, row + tw), (fl, row + 2 * tw), (0, row + 2 * tw))))
        out.append(((c0, b0, f0, e0), kr, ((0, row + 2 * tw), (fl, row + 2 * tw), (fl, row + 3 * tw), (0, row + 3 * tw))))
    return out


# navn, spillets vare (ES47Product), spillets navn, cent, seksjon, merke, bygger, (bredde, dybde, høyde), stabel, ekstra
def _units():
    U = []

    def unit(name, product, game_name, cents, section, brand, what, build, size, stack=1, extra=False, span=1, note='', lean=0.0, cooler=False):
        U.append(dict(name=name, mesh=PREFIX + name, product=product, game_name=game_name, cents=cents, section=section, brand=brand, what=what,
                      build=build, size=size, stack=stack, extra=extra, span=span, note=note, lean_deg=lean, cooler=cooler))

    unit('PeanutsTin', 'Peanuts', 'Peanuts', 49, 'SNACKS', 'MESA CLUB', 'komposittboks med plastlokk, 12 oz', lambda l: food_can('PeanutsTin', 0.042, 0.092, l, lid=0.010), (0.0864, 0.0864, 0.092))
    unit('SunflowerBag', 'SunflowerSeeds', 'Sunflower seeds', 59, 'SNACKS', 'HIGH NOON', 'putepose, 3 3/4 oz', lambda l: bag('SunflowerBag', 0.100, 0.145, 0.034, lod=l), (0.100, 0.034, 0.145),
         note='posen står på undersveisen og trenger naboer eller bakvegg for å stå')
    unit('MintGum', 'MintGum', 'Mint gum', 35, 'SNACKS', 'FROSTLINE', 'tyggegummipakke, 5 plater, liggende', lambda l: box('MintGum', 0.074, 0.021, 0.012, 0.0012, l), (0.074, 0.021, 0.012), stack=3)
    unit('MotorOilCan', 'MotorOil', 'Motor oil', 149, 'MOTOR', 'RIMROCK', 'komposittboks, én quart, stålender', lambda l: food_can('MotorOilCan', 0.051, 0.140, l), (0.1036, 0.1036, 0.140))
    unit('SparkPlugBox', 'SparkPlug', 'Spark plug', 129, 'MOTOR', 'ARCFIRE', 'tennpluggeske, stående', lambda l: box('SparkPlugBox', 0.032, 0.032, 0.094, 0.0012, l), (0.032, 0.032, 0.094))
    unit('LampFuseCard', 'LampFuse', 'Lamp fuse', 125, 'MOTOR', 'TRU-BLO', 'blisterkort med fem glassikringer', lambda l: card('LampFuseCard', 0.070, 0.100, 0.050, 0.034, 0.009, 0.014, lod=l), (0.070, 0.0102, 0.100),
         note='kort på høykant; står i rekke eller henges i hullet (peg_hole)', lean=6.0)
    unit('HoseTape', 'HoseTape', 'Cooling hose tape', 175, 'MOTOR', 'PATCHRITE', 'tape-rull, liggende', lambda l: tape_roll('HoseTape', l), (0.100, 0.100, 0.038), stack=2)
    unit('BulbBox', 'FlashlightBulb', 'Flashlight bulb', 110, 'MOTOR', 'NITEBEAM', 'eske med to lommelyktpærer', lambda l: box('BulbBox', 0.050, 0.026, 0.070, 0.0012, l), (0.050, 0.026, 0.070))
    unit('OrangeSodaBottle', 'OrangeSoda', 'Orange soda', 65, 'COOLER', 'DUNE', 'returflaske i glass, 10 fl oz', lambda l: bottle('OrangeSodaBottle', l), (0.062, 0.062, 0.235), cooler=True)
    unit('OrangeSodaCan', 'OrangeSoda', 'Orange soda', 65, 'COOLER', 'DUNE', 'aluminiumsboks, 12 fl oz', lambda l: can12('OrangeSodaCan', l), (0.066, 0.066, 0.122), cooler=True)
    unit('RoadAtlas', 'RoadAtlas', 'Road atlas', 325, 'TRAVEL', 'TRAILHEAD MAP CO.', 'veiatlas, stående med forsiden ut', lambda l: box('RoadAtlas', 0.170, 0.012, 0.230, 0.001, l), (0.170, 0.012, 0.230), span=2,
         note='to facinger bred; lenes bakover mot bakveggen eller neste atlas', lean=8.0)
    unit('PostcardStack', 'Postcards', 'Postcards', 80, 'TRAVEL', 'SUNBELT VIEWS', 'bunke postkort, liggende, øverste kort løst', lambda l: postcards('PostcardStack', l), (0.105, 0.1514, 0.0131))
    unit('WorkGloves', 'WorkGloves', 'Work gloves', 495, 'TRAVEL', 'TOUGHPALM', 'par arbeidshansker med banderole, liggende', lambda l: gloves('WorkGloves', l), (0.105, 0.235, 0.032), stack=2)
    unit('ColaCan', 'Cola', 'Cola', 65, 'GROCERY', 'ARROYO', 'aluminiumsboks, 12 fl oz', lambda l: can12('ColaCan', l), (0.066, 0.066, 0.122), cooler=True)
    unit('ChileCrackers', 'Crackers', 'Chile crackers', 79, 'GROCERY', 'LOBO', 'kjekseske, 7 oz', lambda l: box('ChileCrackers', 0.106, 0.060, 0.150, 0.002, l), (0.106, 0.060, 0.150))
    unit('AABatteries', 'Batteries', 'AA batteries', 235, 'GROCERY', 'POWERHAUL', 'blisterkort med fire AA-batterier', lambda l: card('AABatteries', 0.085, 0.120, 0.062, 0.054, 0.0155, 0.012, lod=l), (0.085, 0.0167, 0.120),
         note='kort på høykant; spillet legger varen flatt i dag (bLayFlat), se README', lean=6.0)
    # ekstra: fyllvarer som spillet ikke selger (bare til kulisse i hyller uten seksjon)
    unit('X_ChiliCan', None, None, None, 'EXTRA', 'RANGE BOSS', 'hermetikkboks, chili med bønner, 15 oz', lambda l: food_can('X_ChiliCan', 0.0375, 0.110, l), (0.0766, 0.0766, 0.110), extra=True)
    unit('X_SoupBox', None, None, None, 'EXTRA', 'HEARTHSIDE', 'eske med suppeblanding', lambda l: box('X_SoupBox', 0.100, 0.040, 0.160, 0.002, l), (0.100, 0.040, 0.160), extra=True)
    unit('X_LemonLimeCan', None, None, None, 'EXTRA', 'LIMELITE', 'aluminiumsboks, 12 fl oz', lambda l: can12('X_LemonLimeCan', l), (0.066, 0.066, 0.122), extra=True, cooler=True)
    return U


UNITS = _units()
PEG_HOLE = dict(LampFuseCard=(0.0, 0.091), AABatteries=(0.0, 0.110))    # (x, z) for opphengshullet i kortene

# hva som ligger i hver seksjonskartong (designet: «6 av hver» osv.) og hvordan toppene males i den åpne
CARTON_CONTENT = dict(
    GROCERY=dict(units=['ColaCan', 'ChileCrackers', 'AABatteries'], each=15, label='MIXED LOT 3 x 15'),
    SNACKS=dict(units=['PeanutsTin', 'SunflowerBag', 'MintGum'], each=6, label='6 EACH'),
    MOTOR=dict(units=['MotorOilCan', 'SparkPlugBox', 'LampFuseCard', 'HoseTape', 'BulbBox'], each=4, label='4 EACH'),
    COOLER=dict(units=['OrangeSodaBottle'], each=12, label='12 BOTTLES'),
    TRAVEL=dict(units=['RoadAtlas', 'PostcardStack', 'WorkGloves'], each=4, label='4 EACH'))


def cartons():
    C = []
    for s in SECTIONS:
        C.append(dict(name='Carton_' + s.title(), mesh=PREFIX + 'Carton_' + s.title(), section=s, kind='closed', build=(lambda l, s=s: carton_closed(s, l)), size=CARTON))
        C.append(dict(name='CartonOpen_' + s.title(), mesh=PREFIX + 'CartonOpen_' + s.title(), section=s, kind='open', build=(lambda l, s=s: carton_open(s, l, True)), size=CARTON))
    C.append(dict(name='CartonOpen_Empty', mesh=PREFIX + 'CartonOpen_Empty', section='PLAIN', kind='open_empty', build=(lambda l: carton_open('PLAIN', l, False)), size=CARTON))
    return C


CARTONS = cartons()


def tri_count(faces):
    return sum(len(f[0]) - 2 for f in faces)


def bounds(faces):
    pts = [p for f in faces for p in f[0]]
    return [min(p[i] for p in pts) for i in range(3)], [max(p[i] for p in pts) for i in range(3)]


def build_all():
    """navn -> dict(lod0=flater, lod1=flater eller None). Registrerer alle lapper."""
    M = {}
    for u in UNITS + CARTONS:
        f0 = u['build'](0)
        f1 = u['build'](1)
        t0, t1 = tri_count(f0), tri_count(f1)
        M[u['mesh']] = dict(lod0=f0, lod1=f1 if t1 <= 0.75 * t0 and t0 >= 60 else None, unit=u)
    used = {f[1] for m in M.values() for f in m['lod0'] + (m['lod1'] or [])}
    for k in [k for k in PATCH if k not in used]:
        del PATCH[k]
    return M


def pack(tex=TEX, pad=PAD):
    """Hyllepakking etter høyde. Gir nøkkel -> (x, y, w, h) i piksler, y nedover fra toppen, uten luftkanten."""
    items = sorted(((k, int(math.ceil(p['w'] * p['ppm'])), int(math.ceil(p['h'] * p['ppm']))) for k, p in PATCH.items()), key=lambda t: (-t[2], -t[1], t[0]))
    x = y = rowh = 0
    L = {}
    for k, w, h in items:
        W, H = w + 2 * pad, h + 2 * pad
        if x + W > tex:
            x, y, rowh = 0, y + rowh, 0
        if y + H > tex:
            return None, y + H
        L[k] = (x + pad, y + pad, w, h)
        x += W
        rowh = max(rowh, H)
    return L, y + rowh


def uv01(L, key, u, v, tex=TEX):
    x, y, w, h = L[key]
    p = PATCH[key]
    return ((x + u * p['ppm']) / tex, 1.0 - (y + h - v * p['ppm']) / tex)


def fits(u):
    """Hvor mange som får plass: per facing i bredden, i dybden på hvert dekkslag, i kjølerens rutenett."""
    w, d, h = u['size']
    across = int((FACING_W * u['span'] + GAP_X) // (w + GAP_X))
    out = dict(facings_wide=u['span'], across_per_span=across, stack=u['stack'])
    for k, D in DEPTHS.items():
        rows = int((D + GAP_Y) // (d + GAP_Y))
        out[k] = dict(rows_deep=rows, pitch_depth=round(d + GAP_Y, 4), units=rows * across * u['stack'])
    cols, rws = max(1, math.ceil((w - 0.001) / COOLER_CELL)), max(1, math.ceil((d - 0.001) / COOLER_CELL))
    ok = h * u['stack'] <= COOLER_CLEAR
    out['cooler_shelf'] = dict(cells_wide=cols, cells_deep=rws, rows_deep=COOLER_ROWS // rws, across=COOLER_COLS // cols,
                               units=(COOLER_COLS // cols) * (COOLER_ROWS // rws) * u['stack'] if ok else 0, intended=u['cooler'])
    out['min_clear_height'] = round(h + 0.012, 4)
    return out


if __name__ == '__main__':
    M = build_all()
    L, used = pack()
    area = sum(math.ceil(p['w'] * p['ppm']) * math.ceil(p['h'] * p['ppm']) for p in PATCH.values())
    print('lapper %d, flate %.2f Mpx av %.2f, pakket høyde %s av %d' % (len(PATCH), area / 1e6, TEX * TEX / 1e6, used, TEX))
    for name, m in M.items():
        lo, hi = bounds(m['lod0'])
        u = m['unit']
        sz = [round(hi[i] - lo[i], 4) for i in range(3)]
        print('%-40s tris %3d / %-4s mål %s oppgitt %s  z0 %.4f' % (name, tri_count(m['lod0']), tri_count(m['lod1']) if m['lod1'] else '-', sz, list(u['size']), lo[2]))
        if 'build' in u and name.startswith(PREFIX) and 'Carton' not in name:
            assert all(abs(sz[i] - u['size'][i]) < 0.0035 for i in range(3)), (name, sz, u['size'])
            assert abs(lo[2]) < 1e-9 and abs(lo[0] + hi[0]) < 0.002 and abs(lo[1] + hi[1]) < 0.002, (name, lo, hi)
    for u in UNITS:
        f = fits(u)
        print('%-18s span %d across %d stack %d | side %d cap %d | cooler %s' % (u['name'], u['span'], f['across_per_span'], u['stack'], f['gondola_side_shelf']['rows_deep'],
                                                                         f['gondola_cap_shelf']['rows_deep'], f['cooler_shelf']))
