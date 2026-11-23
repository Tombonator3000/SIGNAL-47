"""Cigarette set (ref_cigarette.png): an unbranded filter cigarette with a burning tip, a plain crumpled soft pack with its
top torn open, and a cheap disposable lighter. No marks, no text.
  SM_Cigarette          8.4 cm x 0.8 cm, along +X, pivot at the centre of the filter end. Slots: Body (filter and paper),
                        Ember (the last 1.5 cm of scorched paper, the burn line and the 5 mm ash stub: the glow fades into
                        the paper).
  SM_Cigarette_Pack     5.5 x 2.2 x 8.6 cm (the folded flap rises to about 9 cm), pivot at the centre of the base, the wide
                        faces toward -Y (front, torn low) and +Y (back, the flap hinged on it). A 0.3 mm paper shell, crumpled
                        3-5 mm in the geometry with the same folds sharp in the normal map, foil inside, filter tips showing.
                        Slot: Body.
  SM_Cigarette_Lighter  2.5 x 1.1 x 7.7 cm, pivot at the centre of the base, the wheel on +X. Slot: Body.
Each has its own texture set, sized for what it is (QA 22 Nov: one 2048 set for an 8 mm cigarette was far too much):
T_Cigarette_* 512 (with the Emissive map), T_Cigarette_Pack_* 1024, T_Cigarette_Lighter_* 512."""
import math
import random

import bmesh
from mathutils import Matrix, Vector

NAME = 'Cigarette'
PW, PD, PH = 0.0275, 0.0110, 0.0860        # pack half width (x), half depth (y), height
SHELL = 0.0003                              # paper thickness
Z_FILL = 0.0550                             # the cigarettes' level inside (the tips stand on it; an outer ring height)
CIG_R = 0.0040
BURN_X, ASH_END = 0.0790, 0.0843


def _creases(seed, n, amp, rad, zlo=0.004, zhi=0.090):
    rnd = random.Random(seed)
    out = []
    for _ in range(n):
        v = Vector((rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-1, 1)))
        while v.length < 0.2:
            v = Vector((rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-1, 1)))
        c = Vector((rnd.uniform(-PW, PW), rnd.uniform(-PD, PD), rnd.uniform(zlo, zhi)))
        out.append((v.normalized(), c, rnd.uniform(*amp) * rnd.choice((-1, 1)), rnd.uniform(*rad)))
    return out


# folds in the geometry (and drawn sharp in the normal map), finer crumple only in the normal map
FOLDS = _creases(4711, 12, (0.10, 0.20), (0.035, 0.060)) + _creases(815, 16, (0.07, 0.14), (0.016, 0.030))
FINE = _creases(2207, 36, (0.15, 0.30), (0.008, 0.018))


def fold_field(p):
    d = 0.0
    for n, c, a, R in FOLDS:
        rel = p - c
        q = rel.length / R
        if q >= 1.0:
            continue
        w = (1 - q * q) ** 2
        d += a * (abs(n.dot(rel)) - R * 0.3) * w
    return d


def materials(L):
    lin = L.lin

    def paper_base(g, P):
        x, y, z = g.xyz(P)
        ang = g.m('ARCTAN2', z, y)
        col = g.mix(lin((0.935, 0.930, 0.905)), lin((0.900, 0.890, 0.855)), g.noise(P, 200, 3))
        col = g.mix(col, lin((0.89, 0.85, 0.72)), g.mul(g.mr(x, 0.040, 0.066), 0.35))
        laid = g.mr(g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(x, 1 / 0.0009)), 0.5)), 0.40, 0.50)
        col = g.mix(col, lin((0.84, 0.83, 0.80)), g.mul(laid, 0.18))
        seam = g.mr(g.m('ABSOLUTE', g.m('WRAP', g.sub(ang, 1.2), math.pi, -math.pi)), 0.06, 0.015)
        col = g.mix(col, lin((0.80, 0.79, 0.75)), g.mul(seam, 0.55))
        wr = g.mul(g.mr(g.m('ABSOLUTE', g.sub(x, 0.0278)), 0.0005, 0.0), g.mr(g.noise(P, 900, 2), 0.40, 0.65))
        col = g.mix(col, lin((0.78, 0.76, 0.71)), g.mul(wr, 0.6))
        h = g.add(g.mul(laid, -0.000006), g.sub(g.mul(seam, 0.00002), g.mul(wr, 0.00002)))
        return x, col, h

    def paper(g):
        P = g.P
        x, col, h = paper_base(g, P)
        return {'color': col, 'rough': g.add(0.44, g.mul(g.noise(P, 120, 2), 0.08)), 'metal': 0.0, 'height': h}

    def scorch(g):
        """The paper's last 1.5 cm: yellowed, browned, charred to the burn line; the glow fades back into it."""
        P = g.P
        x, col, h = paper_base(g, P)
        xb = g.add(x, g.mul(g.sub(g.noise(P, 500, 3), 0.5), 0.0018))
        col = g.mix(col, lin((0.84, 0.72, 0.46)), g.mul(g.mr(xb, 0.0640, 0.0740), 0.9))
        col = g.mix(col, lin((0.55, 0.36, 0.17)), g.mr(xb, 0.0735, 0.0778, smooth=True))
        col = g.mix(col, lin((0.08, 0.06, 0.05)), g.mr(xb, 0.0774, 0.0788, smooth=True))
        spark = g.mr(g.noise(P, 1100, 3, 0.6), 0.40, 0.62)
        glow = g.m('POWER', g.mr(xb, 0.0762, 0.0790), 2.2)
        glow = g.mul(glow, g.add(0.15, g.mul(spark, 0.85)))
        col = g.mix(col, lin((0.50, 0.14, 0.04)), g.mul(g.mr(xb, 0.0780, 0.0790), g.mul(spark, 0.6)))
        emis = g.mix((0, 0, 0, 1), g.mix(lin((1.0, 0.30, 0.05)), lin((1.0, 0.52, 0.14)), spark), glow)
        crinkle = g.mul(g.mr(xb, 0.0760, 0.0785), g.noise(P, 1600, 3))
        return {'color': col, 'rough': g.mixf(0.44, 0.85, g.mr(xb, 0.072, 0.078)), 'metal': 0.0,
                'height': g.add(h, g.mul(crinkle, 0.00006)), 'emis': emis}

    def ash(g):
        P = g.P
        x, y, z = g.xyz(P)
        n = g.noise(P, 1400, 4, 0.7)
        col = g.mix(lin((0.36, 0.355, 0.34)), lin((0.74, 0.73, 0.70)), g.mr(n, 0.42, 0.66))
        bands = g.mr(g.m('SINE', g.mul(x, 2 * math.pi / 0.0011)), 0.5, 1.0)
        col = g.mix(col, lin((0.30, 0.29, 0.28)), g.mul(bands, 0.25))
        col = g.mix(col, lin((0.06, 0.055, 0.05)), g.mul(g.mr(x, 0.0812, 0.0792), 0.75))
        ring = g.mul(g.band(x, BURN_X - 0.0003, BURN_X + 0.0016, 0.0004), g.mr(g.noise(P, 900, 3, 0.6), 0.38, 0.56))
        tip = g.mul(g.mr(x, 0.0834, 0.0840), g.mr(g.noise(P, 1300, 3, 0.6), 0.55, 0.68))
        glow = g.clamp(g.add(ring, g.mul(tip, 0.6)))
        col = g.mix(col, lin((0.55, 0.16, 0.05)), g.mul(glow, 0.7))
        emis = g.mix((0, 0, 0, 1), g.mix(lin((1.0, 0.30, 0.05)), lin((1.0, 0.55, 0.15)), n), glow)
        return {'color': col, 'rough': 0.95, 'metal': 0.0, 'height': g.mul(n, 0.00022), 'emis': emis}

    def filt(g):
        """Cork tipping paper: fine light and dark specks, a crease ring and a thin line at the join with the paper."""
        P = g.P
        x, y, z = g.xyz(P)
        col = g.mix(lin((0.83, 0.55, 0.30)), lin((0.75, 0.46, 0.22)), g.noise(P, 160, 3))
        sp1 = g.mr(g.noise(P, 2400, 2, 0.6), 0.60, 0.66)
        sp2 = g.mr(g.noise(P, 1300, 3, 0.6), 0.64, 0.70)
        dk = g.mr(g.noise(P, 2000, 2, 0.6), 0.38, 0.32)
        col = g.mix(col, lin((0.95, 0.82, 0.60)), g.clamp(g.add(sp1, g.mul(sp2, 0.8))))
        col = g.mix(col, lin((0.60, 0.34, 0.15)), g.mul(dk, 0.6))
        cr = g.mul(g.mr(g.m('ABSOLUTE', g.sub(x, 0.0250)), 0.0005, 0.0), g.add(0.4, g.mul(g.noise(P, 700, 2), 0.6)))
        col = g.mix(col, lin((0.55, 0.32, 0.14)), g.mul(cr, 0.5))
        edge = g.mr(g.m('ABSOLUTE', g.sub(x, 0.0267)), 0.0003, 0.0)
        col = g.mix(col, lin((0.62, 0.40, 0.20)), g.mul(edge, 0.6))
        h = g.sub(g.mul(g.add(sp1, sp2), 0.000008), g.mul(cr, 0.00004))
        return {'color': col, 'rough': g.add(0.52, g.mul(dk, 0.1)), 'metal': 0.0, 'height': h}

    def filterend(g):
        P = g.P
        n = g.noise(P, 1800, 4, 0.7)
        col = g.mix(lin((0.93, 0.91, 0.86)), lin((0.80, 0.77, 0.70)), n)
        return {'color': col, 'rough': 0.92, 'metal': 0.0, 'height': g.mul(n, 0.00012)}

    def crease_terms(g, LP, creases, width, vamp):
        h, line = 0.0, 0.0
        for n, c, a, R in creases:
            rel = g.vec('SUBTRACT', LP, tuple(c))
            ad = g.m('ABSOLUTE', g.vec('DOT_PRODUCT', rel, tuple(n)))
            w = g.mr(g.vec('LENGTH', rel), R, R * 0.3, smooth=True)
            h = g.add(h, g.mul(g.mul(g.mn(ad, width), w), math.copysign(vamp, a)))
            line = g.mx(line, g.mul(g.mr(ad, width * 0.7, 0.0, smooth=True), w))
        return h, line

    def pack(g):
        P, LP = g.P, g.LP
        x, y, z = g.xyz(LP)
        h1, fold = crease_terms(g, LP, FOLDS, 0.0012, 0.25)
        h2, fine = crease_terms(g, LP, FINE, 0.0008, 0.22)
        fibre = g.noise(P, 4000, 2)
        h = g.add(g.add(h1, h2), g.mul(fibre, 0.000008))
        col = g.mix(lin((0.885, 0.870, 0.815)), lin((0.835, 0.815, 0.755)), g.mr(g.noise(P, 22, 3), 0.35, 0.70))
        col = g.mix(col, lin((0.90, 0.89, 0.85)), g.mul(fibre, 0.15))
        col = g.mix(col, lin((0.66, 0.62, 0.53)), g.clamp(g.add(g.mul(fold, 0.22), g.mul(fine, 0.08))))
        # two water/coffee stains with darker rims
        for c, R in (((0.012, -PD, 0.030), 0.0075), ((-PW, 0.002, 0.052), 0.0060)):
            d = g.add(g.vec('LENGTH', g.vec('SUBTRACT', LP, c)), g.mul(g.sub(g.noise(P, 160, 3), 0.5), 0.0035))
            col = g.mix(col, lin((0.80, 0.72, 0.56)), g.mul(g.mr(d, R, R - 0.0015), 0.35))
            col = g.mix(col, lin((0.58, 0.45, 0.28)), g.mul(g.mr(g.m('ABSOLUTE', g.sub(d, R - 0.0004)), 0.0007, 0.0), 0.5))
        # grime on the box edges and the bottom, dirt in patches
        ax, ay = g.m('ABSOLUTE', x), g.m('ABSOLUTE', y)
        edge = g.clamp(g.add(g.mul(g.mr(ax, PW - 0.0030, PW - 0.0004), g.mr(ay, PD - 0.0030, PD - 0.0004)), g.mr(z, 0.0035, 0.0003)))
        dirt = g.clamp(g.add(g.mul(edge, g.add(0.45, g.mul(g.noise(P, 120, 3), 0.55))), g.mul(g.mr(g.noise(P, 30, 3), 0.58, 0.75), 0.4)))
        col = g.mix(col, lin((0.56, 0.53, 0.46)), g.mul(dirt, 0.6))
        rough = g.add(g.add(0.80, g.mul(fold, 0.06)), g.mul(g.noise(P, 90, 2), 0.08))
        return {'color': col, 'rough': rough, 'metal': 0.0, 'height': h}

    def packin(g):
        """The foil liner inside: crinkled, dull silver, darker in the folds."""
        P = g.P
        cells = g.vor(g.mapping(P, scale=(1.0, 1.0, 0.45)), 420, 'F1', rand=0.9)
        edges_ = g.vor(g.mapping(P, scale=(1.0, 1.0, 0.45)), 420, 'DISTANCE_TO_EDGE', rand=0.9)
        crease = g.mul(g.mr(edges_, 0.05, 0.0), g.mr(g.noise(P, 150, 2), 0.35, 0.60))
        col = g.mix(lin((0.74, 0.74, 0.72)), lin((0.60, 0.60, 0.58)), g.noise(P, 300, 3))
        col = g.mix(col, lin((0.48, 0.48, 0.46)), g.mul(crease, 0.35))
        rough = g.add(0.30, g.mul(g.noise(P, 200, 2), 0.25))
        return {'color': col, 'rough': rough, 'metal': 0.85, 'height': g.add(g.mul(cells, 0.00012), g.mul(crease, -0.00004))}

    def packedge(g):
        P = g.P
        n = g.noise(P, 3000, 3, 0.7)
        return {'color': g.mix(lin((0.95, 0.94, 0.90)), lin((0.80, 0.78, 0.72)), n), 'rough': 0.92, 'metal': 0.0,
                'height': g.mul(n, 0.00005)}

    def filler(g):
        P = g.P
        n = g.noise(P, 600, 3)
        return {'color': g.mix(lin((0.10, 0.075, 0.05)), lin((0.22, 0.16, 0.10)), n), 'rough': 0.92, 'metal': 0.0}

    def lbody(g):
        P = g.P
        x, y, z = g.xyz(P)
        ax, ay = g.m('ABSOLUTE', x), g.m('ABSOLUTE', y)
        col = g.mix(lin((0.215, 0.330, 0.600)), lin((0.245, 0.365, 0.640)), g.mr(z, 0.0, 0.060, smooth=True))
        col = g.mix(col, lin((0.200, 0.305, 0.560)), g.mul(g.noise(P, 35, 3), 0.35))
        side = g.mr(ax, 0.0098, 0.0122)
        s1 = g.scratch(P, 160, 8, 0.025, 0.50, 11, (0.0, 0.2, 1.3))
        s2 = g.scratch(P, 260, 10, 0.020, 0.45, 12, (0.4, 0.0, 0.2))
        scr = g.clamp(g.add(s1, s2))
        scuff = g.mul(g.clamp(g.add(side, g.mr(z, 0.0045, 0.0010))), g.mr(g.noise(P, 220, 4, 0.6), 0.48, 0.62))
        wear = g.clamp(g.add(g.mul(scr, 0.8), scuff))
        col = g.mix(col, lin((0.48, 0.55, 0.70)), g.mul(wear, 0.7))
        seam = g.mul(g.mr(ay, 0.00032, 0.00010), g.mr(ax, 0.0085, 0.0105))
        col = g.mix(col, lin((0.30, 0.42, 0.68)), g.mul(seam, 0.6))
        groove = g.band(z, 0.0597, 0.0613, 0.0003)
        dirt = g.clamp(g.add(g.add(g.mr(z, 0.0040, 0.0), groove), g.mul(g.mul(side, g.mr(g.noise(P, 80, 3), 0.55, 0.75)), 0.6)))
        col = g.mix(col, lin((0.10, 0.12, 0.17)), g.mul(dirt, 0.55))
        rough = g.add(g.add(0.32, g.mul(wear, 0.22)), g.add(g.mul(dirt, 0.25), g.mul(g.noise(P, 60, 2), 0.06)))
        h = g.add(g.mul(seam, 0.00004), g.sub(g.mul(scr, -0.00002), g.mul(groove, 0.00008)))
        return {'color': col, 'rough': rough, 'metal': 0.0, 'height': h}

    def chrome(g):
        P = g.P
        x, y, z = g.xyz(P)
        sideN = g.mr(g.m('ABSOLUTE', g.vec('DOT_PRODUCT', g.N, (0, 1, 0))), 0.6, 0.8)
        topN = g.mr(g.up(), 0.6, 0.8)
        hole = g.mr(g.vec('LENGTH', g.comb(g.sub(x, -0.0058), g.sub(z, 0.0727), 0.0)), 0.0016, 0.0013)
        def slot(x0, x1):   # a rounded slot (stadium) 2 mm long, 1 mm high
            cx, hl = (x0 + x1) / 2, (x1 - x0) / 2 - 0.0005
            dx = g.mx(g.sub(g.m('ABSOLUTE', g.sub(x, cx)), hl), 0.0)
            return g.mr(g.vec('LENGTH', g.comb(dx, g.sub(z, 0.0671), 0.0)), 0.00058, 0.00042)
        jet_d = g.vec('LENGTH', g.comb(g.sub(x, -0.0012), y, 0.0))
        jet = g.mr(jet_d, 0.0013, 0.0010)
        jet_ring = g.sub(g.mr(jet_d, 0.0020, 0.0017), jet)
        dark = g.clamp(g.add(g.mul(sideN, g.add(hole, g.add(slot(-0.0098, -0.0078), slot(-0.0060, -0.0040)))), g.mul(topN, jet)))
        brushed = g.noise(g.mapping(P, scale=(1.0, 1.0, 0.03)), 600, 2)
        edge = g.edges(0.0007)
        col = g.mix(lin((0.66, 0.66, 0.65)), lin((0.56, 0.56, 0.55)), brushed)
        col = g.mix(col, lin((0.86, 0.86, 0.84)), g.mul(edge, 0.7))
        col = g.mix(col, lin((0.62, 0.52, 0.32)), g.mul(jet_ring, topN))
        grime = g.mul(g.mr(g.noise(P, 150, 3), 0.55, 0.75), g.inv(edge))
        col = g.mix(col, lin((0.30, 0.29, 0.27)), g.mul(grime, 0.5))
        col = g.mix(col, lin((0.025, 0.025, 0.025)), dark)
        rough = g.add(0.30, g.mul(brushed, 0.10))
        rough = g.mixf(rough, 0.16, edge)
        rough = g.mixf(rough, 0.55, grime)
        rough = g.mixf(rough, 0.85, dark)
        return {'color': col, 'rough': rough, 'metal': g.inv(dark), 'height': g.mul(g.clamp(g.add(dark, g.mul(jet_ring, 0.3))), -0.0004)}

    def wheel(g):
        LP = g.LP
        a = g.azimuth(LP)
        _, _, w = g.xyz(LP)
        mid = g.mr(g.m('ABSOLUTE', w), 0.0017, 0.0014)
        knurl = g.m('ABSOLUTE', g.sub(g.fract_turns(a, 40), 0.5))
        k = g.mul(g.mr(knurl, 0.22, 0.05), mid)
        col = g.mix(lin((0.60, 0.60, 0.58)), lin((0.70, 0.70, 0.68)), g.inv(mid))
        col = g.mix(col, lin((0.16, 0.16, 0.16)), g.mul(k, 0.85))
        return {'color': col, 'rough': g.add(0.30, g.mul(k, 0.35)), 'metal': 1.0, 'height': g.mul(k, -0.00035)}

    def black(g):
        P = g.P
        n = g.noise(P, 300, 3)
        sc = g.mul(g.edges(0.0008), g.mr(g.noise(P, 400, 3), 0.45, 0.6))
        col = g.mix(g.mix(lin((0.035, 0.035, 0.04)), lin((0.07, 0.07, 0.075)), n), lin((0.20, 0.20, 0.21)), sc)
        return {'color': col, 'rough': g.add(0.42, g.mul(n, 0.15)), 'metal': 0.0}

    return {'paper': paper, 'scorch': scorch, 'filter': filt, 'filterend': filterend, 'ash': ash, 'pack': pack,
            'packin': packin, 'packedge': packedge, 'filler': filler, 'lbody': lbody, 'chrome': chrome, 'wheel': wheel,
            'black': black}


# ------------------------------------------------------------------------------------------------------------- geometry

def cigarette(L):
    cig = L.MB('Cig')
    prof = [(0.00340, 0.0000), (0.00390, 0.0003), (0.00400, 0.0008), (0.00400, 0.0140), (0.00400, 0.0262), (0.00408, 0.0267),
            (0.00400, 0.0274), (0.00400, 0.0500), (0.00400, 0.0640), (0.00400, 0.0760), (0.00396, BURN_X), (0.00376, 0.0800),
            (0.00372, 0.0822), (0.00340, 0.0836), (0.00220, ASH_END - 0.0001)]
    rows = ['filter'] * 5 + ['paper'] * 3 + ['scorch'] * 2 + ['ash'] * 4
    def ragged(co, i, a):
        if i < 11:
            return co
        k = 1 + 0.10 * L.vnoise((math.cos(a), math.sin(a), i * 0.7), 2.3, 5) + 0.05 * L.vnoise((math.cos(a), math.sin(a), i), 6.0, 9)
        dz = 0.00025 * L.vnoise((math.cos(a), math.sin(a), i), 3.0, 3) if i >= 13 else 0.0
        return Vector((co.x * k, co.y * k, co.z + dz))
    cig.lathe(prof, 12, 'paper', xf=Matrix.Rotation(math.pi / 2, 4, 'Y'), mats=rows, split=(5, 8, 10), cap0='filterend', cap1='ash',
              deform=ragged, prio=1.15, cap_prio=1.0)
    return cig


def ring_normals(pts):
    n = len(pts)
    out = []
    for j in range(n):
        a, b = Vector(pts[(j - 1) % n]), Vector(pts[(j + 1) % n])
        t = b - a
        out.append(Vector((t.y, -t.x, 0.0)).normalized())
    return out


def z_top(px, py, j):
    """The torn top: the back (+Y) at 8.6 cm, the front torn down to 6.8 cm, the sides on a slant, a ragged tear."""
    f = (py + PD) / (2 * PD)
    f = f * f * (3 - 2 * f)
    z = 0.0680 + 0.0180 * f
    tear = 1.0 - f * f
    return z + tear * (0.0012 * math.sin(j * 2.3 + 0.7) * (0.5 + 0.5 * math.cos(j * 0.9)) + 0.0008 * L_noise(px, py))


def L_noise(px, py):
    return math.sin(px * 610.0 + 1.3) * math.cos(py * 830.0 + 0.4)


def pack(L):
    mb = L.MB('Pack')
    base = L.rrect(PW, PD, 0.0012, 11, 4, 2)
    nrm = ring_normals(base)
    nv = len(base)
    zt = [z_top(px, py, j) for j, (px, py) in enumerate(base)]
    zs = [0.0, 0.0015, 0.0070, 0.0130, 0.0190, 0.0250, 0.0310, 0.0370, 0.0430, 0.0490, 0.0550, 0.0610]
    outer = [[Vector((px, py, z)) for px, py in base] for z in zs]
    for t in (1 / 3, 2 / 3, 1.0):
        outer.append([Vector((px, py, 0.0610 + t * (zt[j] - 0.0610))) for j, (px, py) in enumerate(base)])
    inner = []
    for t in (1.0, 2 / 3, 1 / 3, 0.0):
        inner.append([Vector((px, py, 0.0610 + t * (zt[j] - 0.0610))) - nrm[j] * SHELL for j, (px, py) in enumerate(base)])
    inner.append([Vector((px, py, Z_FILL)) - nrm[j] * SHELL for j, (px, py) in enumerate(base)])
    # crumple: the fold field at the outer (undeformed) point, along the box normal, the same for the inner skin;
    # nothing at the bottom edge, the walls slumping in a little at mid height, the torn front flaring out
    raw = {}
    for ring in outer:
        for j, p in enumerate(ring):
            raw[(round(p.x, 6), round(p.y, 6), round(p.z, 4))] = fold_field(p)
    vals = sorted(abs(v) for v in raw.values())
    k = 0.0040 / max(vals[int(len(vals) * 0.98)], 1e-6)
    def disp(p, j):
        z = p.z
        fade = min(1.0, z / 0.010) ** 2 * (3 - 2 * min(1.0, z / 0.010))
        wide = abs(nrm[j].y) > 0.7
        d = (fold_field(Vector((p.x, p.y, z))) * k - 0.0008) * fade
        d -= 0.0010 * math.sin(math.pi * min(z, PH) / PH) * (1.0 if wide else 0.4)
        if z > 0.044:        # the cigarettes hold the top out: little caving in there
            lim, t = (-0.0004 if wide else -0.0008), min(1.0, (z - 0.044) / 0.008)
            if d < lim:
                d += (lim - d) * t
        if nrm[j].y < -0.7:  # the torn front flares out a little
            d += 0.0014 * max(0.0, min(1.0, (z - 0.055) / 0.012))
        return nrm[j] * d
    lrings = [list(r) for r in outer] + [list(r) for r in inner]
    rings = []
    for ri, ring in enumerate(outer):
        rings.append([p + disp(p, j) for j, p in enumerate(ring)])
    for ri, ring in enumerate(inner):
        src = outer[len(outer) - 1 - ri] if ri < 4 else outer[zs.index(Z_FILL)]
        rings.append([p + disp(src[j], j) for j, p in enumerate(ring)])
    n_out = len(outer)
    mats = ['pack'] * (n_out - 1) + ['packedge'] + ['packin'] * (len(inner) - 1)
    mb.loft(rings, 'pack', mats=mats, split=(n_out - 1, n_out), cap0='pack', cap1='filler', cap_prio=0.5, lrings=lrings)
    # the filter tips of the cigarettes left inside (rows of 7-6-7, some gone, some sunk)
    rnd = random.Random(20)
    gone = {(0, 2), (1, 0), (1, 4), (2, 5), (2, 1)}
    # (QA 22 Nov: the front and back rows at 6.6 mm stood 0.4 mm inside the walls' outer skin, a z-fight: now 6.0 mm, the tips 7.0 mm
    # across, still clear of each other in the 7-6-7 stagger)
    for row, (yy, n) in enumerate(((-0.0060, 7), (0.0, 6), (0.0060, 7))):
        for i in range(n):
            if (row, i) in gone:
                continue
            xx = (i - (n - 1) / 2) * 0.0074
            ztip = 0.0700 + rnd.uniform(-0.0012, 0.0030)
            mb.lathe([(0.0035, Z_FILL - 0.0005), (0.0035, ztip - 0.0005), (0.0031, ztip)], 10, 'filter', xf=Matrix.Translation((xx, yy, 0)),
                     cap1='filterend', prio=0.6)
    flap(mb)
    return mb


def flap(mb):
    """The torn flap: the back panel's top, folded forward over the back of the opening; paper on top, foil under, a torn
    free edge, a little crumpled past the fold. Two skins 0.3 mm apart joined round the free edges; the fold begins at the back
    wall's top edge (8.6 cm), where the flap's open hinge sits on the wall's paper.
    (QA 22 Nov, round 2: the hinge ran 1.5 mm down inside the wall, its skins all but on the wall's (z-fights), and the crumple bent
    the 1.8 mm fold itself, on a first row 0.54 mm long, until both skins faced one way (8 edges of inconsistent winding). Now the
    fold is clean, 1.5 mm, from the wall's edge; the crumple and the curl grow only along the straight part, in three rows.)"""
    nu, half = 17, 0.0235
    y0, z_edge, R = PD - 0.0006, 0.0860, 0.0015
    ang = math.radians(35.0)
    L2 = 0.0125
    import gearlib as GL
    # the corner over the edge so that the fold starts on it: its tangent length R / tan(half the corner's angle) above the edge
    th = math.acos(math.sin(ang))
    zc = z_edge + R / math.tan(th / 2)
    prof = GL.fillet([(y0, z_edge, 0.0), (y0, zc, 0.0), (y0 - L2 * math.cos(ang), zc - L2 * math.sin(ang), 0.0)], [R], 4)[1:]
    e_, p2 = prof[-2], prof[-1]
    prof = prof[:-1] + [e_.lerp(p2, k / 3) for k in (1, 2)] + [p2]
    nvv = len(prof)
    plen = [0.0]
    for j in range(1, nvv):
        plen.append(plen[-1] + (prof[j] - prof[j - 1]).length)
    j_e = nvv - 4                   # the fold's end: from here to the torn end the paper may crumple and curl
    wgt = [max(0.0, (plen[j] - plen[j_e]) / (plen[-1] - plen[j_e])) for j in range(nvv)]
    rnd = random.Random(31)
    tears, t = [], 0.0
    for _ in range(nu):   # a random walk: a torn edge wanders, with the odd deeper rip
        t = max(-0.0010, min(0.0020, t + rnd.uniform(-0.0009, 0.0009)))
        tears.append(t + (0.0022 if rnd.random() < 0.12 else 0.0))
    S = []
    for i in range(nu):
        u = i / (nu - 1)
        x = -half + 2 * half * u
        col = []
        for j, q in enumerate(prof):
            yy, zz = q.x, q.y
            v = wgt[j]
            # past the fold the paper curls down toward its torn end, one corner more than the other
            zz -= (0.0030 + 0.0012 * (u - 0.5)) * v * v
            if j == nvv - 1:     # the torn end: ragged, uneven, one or two deeper rips
                yy += tears[i] * math.cos(ang)
                zz += tears[i] * math.sin(ang)
            col.append(Vector((x, yy, zz)))
        S.append(col)
    # crumple along the skin normal, growing past the fold toward the free end
    N = [[None] * nvv for _ in range(nu)]
    for i in range(nu):
        for j in range(nvv):
            du = S[min(i + 1, nu - 1)][j] - S[max(i - 1, 0)][j]
            dv = S[i][min(j + 1, nvv - 1)] - S[i][max(j - 1, 0)]
            N[i][j] = dv.cross(du).normalized()
    for i in range(nu):
        for j in range(nvv):
            v = wgt[j]
            S[i][j] = S[i][j] + N[i][j] * (0.0014 * v * math.sin(i * 1.1 + j * 1.3) + 0.0008 * v * math.cos(i * 0.6 - j)
                                           + 0.0006 * v * L_noise(i * 0.004, j * 0.003))
    top = [[mb.vert(S[i][j] + N[i][j] * (SHELL / 2), Matrix.Identity(4)) for j in range(nvv)] for i in range(nu)]
    bot = [[mb.vert(S[i][j] - N[i][j] * (SHELL / 2), Matrix.Identity(4)) for j in range(nvv)] for i in range(nu)]
    acc = [0.0]
    for j in range(1, nvv):
        acc.append(acc[-1] + (S[nu // 2][j] - S[nu // 2][j - 1]).length)
    # The facing comes from the corners' order, the same for every quad: the paper's skin faces +N (N = dv x du), the foil's -N, and the
    # edges between them turn so that each shared edge runs both ways (QA 22 Nov: facing each quad by its own normal turned 8 of them
    # over near the hinge, an inconsistent winding).
    o = mb.island()
    for i in range(nu - 1):
        for j in range(nvv - 1):
            ids = [top[i][j], top[i][j + 1], top[i + 1][j + 1], top[i + 1][j]]
            uvs = [(o.x + S[i][j].x, o.y + acc[j]), (o.x + S[i][j + 1].x, o.y + acc[j + 1]), (o.x + S[i + 1][j + 1].x, o.y + acc[j + 1]),
                   (o.x + S[i + 1][j].x, o.y + acc[j])]
            mb.face(ids, uvs, 'pack', 1.0)
    o = mb.island()
    for i in range(nu - 1):
        for j in range(nvv - 1):
            ids = [bot[i][j], bot[i + 1][j], bot[i + 1][j + 1], bot[i][j + 1]]
            uvs = [(o.x + S[i][j].x, o.y + acc[j]), (o.x + S[i + 1][j].x, o.y + acc[j]), (o.x + S[i + 1][j + 1].x, o.y + acc[j + 1]),
                   (o.x + S[i][j + 1].x, o.y + acc[j + 1])]
            mb.face(ids, uvs, 'packin', 1.0)
    o = mb.island()
    for i in (0, nu - 1):            # the two side edges (-X at i 0, +X at the last)
        for j in range(nvv - 1):
            if i == 0:
                ids = [top[i][j + 1], top[i][j], bot[i][j], bot[i][j + 1]]
                uvs = [(o.x + acc[j + 1], o.y), (o.x + acc[j], o.y), (o.x + acc[j], o.y + SHELL), (o.x + acc[j + 1], o.y + SHELL)]
            else:
                ids = [top[i][j], top[i][j + 1], bot[i][j + 1], bot[i][j]]
                uvs = [(o.x + acc[j], o.y), (o.x + acc[j + 1], o.y), (o.x + acc[j + 1], o.y + SHELL), (o.x + acc[j], o.y + SHELL)]
            mb.face(ids, uvs, 'packedge', 1.0)
        o = mb.island()
    j = nvv - 1                      # the torn free edge
    for i in range(nu - 1):
        ids = [top[i + 1][j], top[i][j], bot[i][j], bot[i + 1][j]]
        uvs = [(o.x + S[i + 1][j].x, o.y), (o.x + S[i][j].x, o.y), (o.x + S[i][j].x, o.y + SHELL), (o.x + S[i + 1][j].x, o.y + SHELL)]
        mb.face(ids, uvs, 'packedge', 1.0)


def lighter(L):
    lit = L.MB('Lighter')
    def oval(sx, sy, n=20):
        out = []
        for k in range(n):
            t = 2 * math.pi * k / n
            c, si = math.cos(t), math.sin(t)
            out.append((0.0125 * sx * math.copysign(abs(c) ** (2 / 2.6), c), 0.0056 * sy * math.copysign(abs(si) ** (2 / 2.6), si)))
        return out
    # a rounded base, then slimmer toward the top; a step in at the top where the hood sits (the join groove)
    lz = [(0.0000, 0.900, 0.84), (0.0006, 0.950, 0.93), (0.0018, 0.980, 0.975), (0.0040, 0.995, 0.995), (0.0080, 1.0, 1.0),
          (0.0340, 0.985, 0.965), (0.0570, 0.965, 0.920), (0.0598, 0.960, 0.910), (0.0603, 0.935, 0.870), (0.0614, 0.930, 0.860)]
    lit.loft([[Vector((px, py, z)) for px, py in oval(sx, sy)] for z, sx, sy in lz], 'lbody', cap0='lbody', cap1='lbody', cap_prio=0.5,
             split=(4,))
    # the steel hood: a rounded-rectangle loft, slimmer toward the top, the outer top corner chamfered (away from the wheel)
    hz = [(0.0608, -0.0116, 0.0049), (0.0622, -0.0118, 0.0049), (0.0700, -0.0117, 0.0046), (0.0733, -0.0115, 0.0044),
          (0.0758, -0.0084, 0.0042), (0.0768, -0.0068, 0.0040)]
    rings = []
    for z, xmin, hy in hz:
        hw, cx = (0.0040 - xmin) / 2, (0.0040 + xmin) / 2
        rings.append([Vector((cx + px, py, z)) for px, py in L.rrect(hw, hy, 0.0008, 4, 2, 2)])
    lit.loft(rings, 'chrome', cap0='chrome', cap1='chrome', cap_prio=0.8)
    # the spark wheel: two flanges and a knurled striker between, axis along Y
    wp = [(0.0020, -0.0040), (0.0040, -0.0040), (0.0044, -0.0035), (0.0044, -0.0024), (0.0039, -0.0020), (0.0041, -0.0016),
          (0.0041, 0.0016), (0.0039, 0.0020), (0.0044, 0.0024), (0.0044, 0.0035), (0.0040, 0.0040), (0.0020, 0.0040)]
    lit.lathe(wp, 16, 'wheel', xf=Matrix.Translation((0.0072, 0, 0.0716)) @ Matrix.Rotation(-math.pi / 2, 4, 'X'), cap0='wheel',
              cap1='wheel', prio=1.2)
    # the black fork button behind the wheel, rounded
    lit.add_bm(L.bm_box(0.0042, 0.0118, -0.0040, 0.0040, 0.0606, 0.0668, bevel=0.0012, segs=2), 'black')
    return lit


def geometry(L, mats):
    objs = [cigarette(L).build(mats, sharp_deg=50.0), pack(L).build(mats, sharp_deg=60.0), lighter(L).build(mats, sharp_deg=50.0)]
    objs[0].location = (0, -0.06, 0)
    objs[1].location = (0.12, 0, 0)
    objs[2].location = (0.24, 0, 0)
    return objs


def spec(L, mats):
    cig, pk, lighter_ = geometry(L, mats)
    return {
        'name': NAME, 'objects': [cig, pk, lighter_], 'ao_dist': 0.02, 'ao_in_color': 0.35, 'emissive': True,
        'sets': [{'name': 'Cigarette', 'objects': [cig], 'size': 512, 'emissive': True},
                 {'name': 'Cigarette_Pack', 'objects': [pk], 'size': 1024, 'emissive': False},
                 {'name': 'Cigarette_Lighter', 'objects': [lighter_], 'size': 512, 'emissive': False}],
        'exports': [
            {'mesh': 'SM_Cigarette', 'set': 'Cigarette', 'parts': [cig], 'slots': {'filter': 'Body', 'filterend': 'Body', 'paper': 'Body', 'scorch': 'Ember',
                                                               'ash': 'Ember'},
             'slot_order': ['Body', 'Ember'], 'ucx': [L.box_pts(0.0, ASH_END, -0.0040, 0.0040, -0.0040, 0.0040)], 'budget': 400},
            {'mesh': 'SM_Cigarette_Pack', 'set': 'Cigarette_Pack', 'parts': [pk], 'slots': {'pack': 'Body', 'packin': 'Body', 'packedge': 'Body', 'filler': 'Body',
                                                                   'filter': 'Body', 'filterend': 'Body'},
             'slot_order': ['Body'], 'ucx': [L.box_pts(-0.0280, 0.0280, -0.0115, 0.0115, 0.0, 0.0860)], 'budget': 3000},
            {'mesh': 'SM_Cigarette_Lighter', 'set': 'Cigarette_Lighter', 'parts': [lighter_],
             'slots': {'lbody': 'Body', 'chrome': 'Body', 'wheel': 'Body', 'black': 'Body'}, 'slot_order': ['Body'],
             'ucx': [L.box_pts(-0.0125, 0.0125, -0.0056, 0.0056, 0.0, 0.0770)], 'budget': 3000},
        ],
        'pivot': 'cigarette: filter end centre, along +X; pack and lighter: centre of the base',
        'target_size_m': {'cigarette_length': 0.084, 'cigarette_diameter': 0.008},
    }
