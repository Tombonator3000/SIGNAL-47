"""Cigarette set (ref_cigarette.png): an unbranded filter cigarette with a burning tip, a plain crumpled soft pack with its
top torn open, and a cheap disposable lighter. No marks, no text.
  SM_Cigarette          8.4 cm x 0.8 cm, along +X, pivot at the centre of the filter end. Slots: Body, Ember (the ash tip).
  SM_Cigarette_Pack     5.5 x 2.2 x 8.6 cm, pivot at the centre of the base, the wide faces toward -Y/+Y. Slot: Body.
  SM_Cigarette_Lighter  2.5 x 1.1 x 7.7 cm, pivot at the centre of the base, the wheel on +X. Slot: Body.
The three share one texture set (T_Cigarette_*)."""
import math
import random

import bmesh
from mathutils import Matrix, Vector

NAME = 'Cigarette'


def materials(L):
    lin = L.lin

    def paper(g):
        P = g.P
        x, y, z = g.xyz(P)
        a = g.m('ARCTAN2', z, y)
        col = g.mix(lin((0.92, 0.915, 0.89)), lin((0.88, 0.87, 0.84)), g.noise(P, 300, 3))
        laid = g.mr(g.m('ABSOLUTE', g.sub(g.m('FRACT', g.mul(x, 1 / 0.00085)), 0.5)), 0.42, 0.50)
        col = g.mix(col, lin((0.80, 0.79, 0.76)), g.mul(laid, 0.25))
        seam = g.mr(g.m('ABSOLUTE', g.sub(a, 1.2)), 0.05, 0.02)
        col = g.mix(col, lin((0.82, 0.81, 0.78)), g.mul(seam, 0.5))
        # the burn: paper browns, then chars, toward the ash
        wob = g.mul(g.sub(g.noise(P, 400, 2), 0.5), 0.0016)
        xb = g.add(x, wob)
        col = g.mix(col, lin((0.62, 0.45, 0.24)), g.mr(xb, 0.0715, 0.0760, smooth=True))
        col = g.mix(col, lin((0.10, 0.08, 0.06)), g.mr(xb, 0.0758, 0.0778, smooth=True))
        return {'color': col, 'rough': 0.72, 'metal': 0.0, 'height': g.mul(laid, -0.000008)}

    def filt(g):
        P = g.P
        col = g.mix(lin((0.80, 0.50, 0.25)), lin((0.74, 0.44, 0.20)), g.noise(P, 200, 3))
        sp = g.mr(g.noise(P, 1100, 3, 0.6), 0.58, 0.64)
        sp2 = g.mr(g.noise(P, 650, 2, 0.6), 0.62, 0.66)
        col = g.mix(col, lin((0.94, 0.78, 0.55)), g.clamp(g.add(sp, sp2)))
        return {'color': col, 'rough': 0.62, 'metal': 0.0, 'height': g.mul(sp, 0.00001)}

    def filterend(g):
        P = g.P
        n = g.noise(P, 1800, 4, 0.7)
        col = g.mix(lin((0.92, 0.90, 0.84)), lin((0.78, 0.75, 0.68)), n)
        return {'color': col, 'rough': 0.92, 'metal': 0.0, 'height': g.mul(n, 0.00012)}

    def ash(g):
        P = g.P
        x, y, z = g.xyz(P)
        n = g.noise(P, 1400, 4, 0.7)
        col = g.mix(lin((0.40, 0.395, 0.38)), lin((0.70, 0.69, 0.66)), g.mr(n, 0.45, 0.65))
        col = g.mix(col, lin((0.06, 0.055, 0.05)), g.mul(g.mr(x, 0.0798, 0.0780), 0.85))
        ring = g.mul(g.band(x, 0.0780, 0.0815, 0.0007), g.mr(g.noise(P, 900, 3, 0.6), 0.42, 0.58))
        tip = g.mul(g.mr(x, 0.0830, 0.0838), g.mr(g.noise(P, 1300, 3, 0.6), 0.55, 0.68))
        glow = g.clamp(g.add(ring, g.mul(tip, 0.9)))
        col = g.mix(col, lin((0.55, 0.16, 0.05)), g.mul(glow, 0.7))
        emis = g.mix((0, 0, 0, 1), g.mix(lin((1.0, 0.30, 0.05)), lin((1.0, 0.55, 0.15)), n), glow)
        return {'color': col, 'rough': 0.95, 'metal': 0.0, 'height': g.mul(n, 0.00025), 'emis': emis}

    def pack(g):
        P = g.P
        x, y, z = g.xyz(P)
        # crumpled paper: straight folds (V-shaped ridges and valleys along fixed random planes, each fading out away from
        # its centre) over a fine wrinkle; the fold lines darken a little
        rnd = random.Random(47)
        h = g.mul(g.noise(P, 240, 3, 0.6), 0.00010)
        crease = 0.0
        for i in range(14):
            n = Vector((rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-1, 1))).normalized()
            c = (rnd.uniform(-0.026, 0.026), rnd.uniform(-0.011, 0.011), rnd.uniform(0.004, 0.084))
            rel = g.vec('SUBTRACT', P, c)
            ad = g.m('ABSOLUTE', g.vec('DOT_PRODUCT', rel, tuple(n)))
            w = g.mr(g.vec('LENGTH', rel), rnd.uniform(0.035, 0.055), 0.012, smooth=True)
            h = g.add(h, g.mul(g.mul(ad, w), rnd.uniform(0.03, 0.09) * rnd.choice((-1, 1))))
            crease = g.mx(crease, g.mul(g.mr(ad, 0.0010, 0.0, smooth=True), w))
        col = g.mix(lin((0.90, 0.885, 0.85)), lin((0.84, 0.82, 0.77)), g.noise(P, 90, 3))
        col = g.mix(col, lin((0.72, 0.69, 0.62)), g.mul(crease, 0.22))
        grime = g.clamp(g.add(g.mul(g.edges(0.0015), 0.6), g.mr(z, 0.006, 0.0)))
        col = g.mix(col, lin((0.62, 0.58, 0.50)), g.mul(g.mul(grime, g.noise(P, 200, 3)), 0.6))
        return {'color': col, 'rough': g.add(0.74, g.mul(crease, 0.06)), 'metal': 0.0, 'height': h}

    def packin(g):
        P = g.P
        col = g.mix(lin((0.80, 0.78, 0.72)), lin((0.70, 0.67, 0.60)), g.noise(P, 120, 3))
        return {'color': col, 'rough': 0.85, 'metal': 0.0, 'height': g.mul(g.vor(P, 200, 'F1'), 0.0002)}

    def lbody(g):
        P = g.P
        x, y, z = g.xyz(P)
        col = g.mix(lin((0.235, 0.365, 0.665)), lin((0.205, 0.320, 0.600)), g.noise(P, 120, 3))
        scr = g.clamp(g.add(g.scratch(P, 160, 8, 0.03, 0.5, 11, (0.0, 0.2, 1.3)), g.scratch(P, 260, 10, 0.025, 0.45, 12, (0.4, 0.0, 0.2))))
        edge = g.mul(g.edges(0.0012), g.mr(g.noise(P, 300, 3), 0.40, 0.55))
        col = g.mix(col, lin((0.50, 0.58, 0.76)), g.mul(g.clamp(g.add(scr, edge)), 0.7))
        col = g.mix(col, lin((0.10, 0.13, 0.20)), g.mul(g.mr(z, 0.006, 0.0), 0.5))
        return {'color': col, 'rough': g.add(0.34, g.mul(scr, 0.25)), 'metal': 0.0, 'height': g.mul(scr, -0.00002)}

    def chrome(g):
        P = g.P
        x, y, z = g.xyz(P)
        sideN = g.mr(g.m('ABSOLUTE', g.vec('DOT_PRODUCT', g.N, (0, 1, 0))), 0.6, 0.8)
        topN = g.mr(g.up(), 0.6, 0.8)
        hole = g.mr(g.vec('LENGTH', g.comb(g.sub(x, -0.0079), g.sub(z, 0.0738), 0.0)), 0.0017, 0.0014)
        slot1 = g.mul(g.band(x, -0.0105, -0.0073, 0.0002), g.band(z, 0.0662, 0.0677, 0.0002))
        slot2 = g.mul(g.band(x, -0.0060, -0.0028, 0.0002), g.band(z, 0.0662, 0.0677, 0.0002))
        top = g.mul(g.band(x, -0.0092, -0.0020, 0.0002), g.band(y, -0.0024, 0.0024, 0.0002))
        dark = g.clamp(g.add(g.mul(sideN, g.add(hole, g.add(slot1, slot2))), g.mul(topN, top)))
        brushed = g.noise(g.mapping(P, scale=(1.0, 1.0, 0.03)), 600, 2)
        col = g.mix(g.mix(lin((0.74, 0.74, 0.73)), lin((0.62, 0.62, 0.61)), brushed), lin((0.03, 0.03, 0.03)), dark)
        rough = g.mixf(g.add(0.24, g.mul(brushed, 0.12)), 0.8, dark)
        return {'color': col, 'rough': rough, 'metal': g.inv(dark), 'height': g.mul(dark, -0.0004)}

    def wheel(g):
        LP = g.LP
        a = g.azimuth(LP)
        knurl = g.m('ABSOLUTE', g.sub(g.fract_turns(a, 36), 0.5))
        _, _, w = g.xyz(LP)
        col = g.mix(lin((0.58, 0.58, 0.57)), lin((0.30, 0.30, 0.30)), g.mr(knurl, 0.15, 0.0))
        return {'color': col, 'rough': 0.42, 'metal': 1.0, 'height': g.mul(knurl, 0.0003)}

    def black(g):
        P = g.P
        n = g.noise(P, 300, 3)
        return {'color': g.mix(lin((0.035, 0.035, 0.04)), lin((0.07, 0.07, 0.075)), n), 'rough': g.add(0.45, g.mul(n, 0.15)),
                'metal': 0.0}

    return {'paper': paper, 'filter': filt, 'filterend': filterend, 'ash': ash, 'pack': pack, 'packin': packin,
            'lbody': lbody, 'chrome': chrome, 'wheel': wheel, 'black': black}


def geometry(L, mats):
    # the cigarette: built along local z, turned onto +X
    cig = L.MB('Cig')
    prof = [(0.00385, 0.0000), (0.00400, 0.0004), (0.00400, 0.0120), (0.00400, 0.0240), (0.00400, 0.0500), (0.00400, 0.0740),
            (0.00396, 0.0768), (0.00385, 0.0780), (0.00372, 0.0800), (0.00350, 0.0818), (0.00290, 0.0832), (0.00170, 0.0839)]
    rows = ['filter', 'filter', 'filter', 'paper', 'paper', 'paper', 'paper', 'ash', 'ash', 'ash', 'ash']
    def ragged(co, i, a):
        if i < 7:
            return co
        k = 1 + 0.10 * L.vnoise((math.cos(a), math.sin(a), i * 0.7), 2.3, 5) + 0.04 * L.vnoise((math.cos(a), math.sin(a), i), 6.0, 9)
        return Vector((co.x * k, co.y * k, co.z + 0.0002 * L.vnoise((math.cos(a), math.sin(a), i), 3.0, 3)))
    cig.lathe(prof, 12, 'paper', xf=Matrix.Rotation(math.pi / 2, 4, 'Y'), mats=rows, split=(3, 7), cap0='filterend', cap1='ash',
              deform=ragged, prio=1.9, cap_prio=1.2)
    # the soft pack: rounded-rectangle rings up the walls, a torn opening in the top, a short inner wall and floor
    pack = L.MB('Pack')
    zs = [(0.0000, 0.973), (0.0022, 1.0), (0.0110, 1.0), (0.0220, 1.0), (0.0330, 1.0), (0.0440, 1.0), (0.0550, 1.0), (0.0660, 1.0),
          (0.0760, 1.0), (0.0835, 1.0), (0.0860, 0.985)]
    rings = []
    for i, (z, s) in enumerate(zs):
        pts = L.rrect(0.0275 * s, 0.0110 * s, 0.0030, 6, 2, 2)
        ring = []
        for (px, py) in pts:
            amp = 0.0 if i in (0, len(zs) - 1) else 0.00085
            n2 = Vector((px / 0.0275, py / 0.0110, 0))
            n2 = Vector((n2.x / 0.0275, n2.y / 0.0110, 0)).normalized()
            d = amp * L.vnoise((px, py, z), 110, 1) + amp * 0.5 * L.vnoise((px, py, z), 260, 2)
            ring.append(Vector((px, py, z)) + n2 * d)
        rings.append(ring)
    open_top = L.rrect(0.0238, 0.0072, 0.0025, 6, 2, 2)
    rings.append([Vector((px, py, 0.0852 + 0.0006 * L.vnoise((px, py, 0), 400, 4))) for px, py in open_top])
    rings.append([Vector((px * 0.985, py * 0.95, 0.0700)) for px, py in open_top])
    pack.loft(rings, 'pack', mats=['pack'] * 11 + ['packin'], split=(10, 11), cap0='pack', cap1='packin', cap_prio=0.5)
    # the torn-open back of the top, standing up and bent back, with a ragged edge
    flap = L.bm_box(-0.0190, 0.0190, 0.0, 0.0005, 0.0, 0.0085)
    bmesh.ops.subdivide_edges(flap, edges=[e for e in flap.edges if abs(e.verts[0].co.x - e.verts[1].co.x) > 0.01], cuts=4)
    for v in flap.verts:
        top = v.co.z / 0.0085
        v.co.y += 0.0009 * L.vnoise(v.co, 250, 7) + 0.0025 * top * top
        v.co.z += 0.0022 * L.vnoise((v.co.x, 0, 0), 180, 8) * top
    pack.add_bm(flap, 'pack', xf=Matrix.Translation((0, 0.0098, 0.0848)) @ Matrix.Rotation(math.radians(-28), 4, 'X'), prio=0.7)
    # the lighter: an oval body, a steel hood, the spark wheel on +X, the black button behind it
    lit = L.MB('Lighter')
    def oval(s):
        out = []
        for k in range(16):
            t = 2 * math.pi * k / 16
            c, si = math.cos(t), math.sin(t)
            out.append((0.0125 * s * math.copysign(abs(c) ** (2 / 2.6), c), 0.0056 * s * math.copysign(abs(si) ** (2 / 2.6), si)))
        return out
    lz = [(0.0000, 0.90), (0.0012, 0.965), (0.0040, 1.0), (0.0600, 1.0), (0.0628, 0.985), (0.0640, 0.95)]
    lit.loft([[Vector((px, py, z)) for px, py in oval(s)] for z, s in lz], 'lbody', cap0='lbody', cap1='lbody', cap_prio=0.5)
    lit.add_bm(L.bm_box(-0.0118, 0.0040, -0.0048, 0.0048, 0.0636, 0.0770, bevel=0.0009), 'chrome')
    lit.lathe([(0.0042, -0.0038), (0.0042, 0.0038)], 12, 'wheel',
              xf=Matrix.Translation((0.0071, 0, 0.0712)) @ Matrix.Rotation(-math.pi / 2, 4, 'X'), cap0='wheel', cap1='wheel', prio=1.2)
    lit.add_bm(L.bm_box(0.0042, 0.0122, -0.0042, 0.0042, 0.0632, 0.0668, bevel=0.0006), 'black')
    objs = [cig.build(mats, sharp_deg=50.0), pack.build(mats, sharp_deg=55.0), lit.build(mats)]
    objs[0].location = (0, -0.06, 0)
    objs[1].location = (0.12, 0, 0)
    objs[2].location = (0.24, 0, 0)
    return objs


def spec(L, mats):
    cig, pack, lighter = geometry(L, mats)
    return {
        'name': NAME, 'objects': [cig, pack, lighter], 'ao_dist': 0.02, 'ao_in_color': 0.35, 'emissive': True,
        'exports': [
            {'mesh': 'SM_Cigarette', 'parts': [cig], 'slots': {'filter': 'Body', 'filterend': 'Body', 'paper': 'Body', 'ash': 'Ember'},
             'slot_order': ['Body', 'Ember'], 'ucx': [L.box_pts(0.0, 0.0840, -0.0040, 0.0040, -0.0040, 0.0040)], 'budget': 400},
            {'mesh': 'SM_Cigarette_Pack', 'parts': [pack], 'slots': {'pack': 'Body', 'packin': 'Body'}, 'slot_order': ['Body'],
             'ucx': [L.box_pts(-0.0275, 0.0275, -0.0110, 0.0110, 0.0, 0.0860)], 'budget': 3000},
            {'mesh': 'SM_Cigarette_Lighter', 'parts': [lighter],
             'slots': {'lbody': 'Body', 'chrome': 'Body', 'wheel': 'Body', 'black': 'Body'}, 'slot_order': ['Body'],
             'ucx': [L.box_pts(-0.0125, 0.0125, -0.0056, 0.0056, 0.0, 0.0770)], 'budget': 3000},
        ],
        'pivot': 'cigarette: filter end centre, along +X; pack and lighter: centre of the base',
        'target_size_m': {'cigarette_length': 0.084, 'cigarette_diameter': 0.008},
    }
