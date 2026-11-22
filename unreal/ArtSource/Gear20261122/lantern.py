"""Lantern (ref_lantern.png): a 1980s battery camping lantern. Olive-green plastic base and cap, a clear globe on three
aluminium posts, a clear bulb on a white socket, a steel wire bail on two side hubs. 26 cm to the top of the bail, 12 cm
across the base. Pivot at the centre of the base; the bail hubs on +-X, so the bail faces -Y (the front).
Export slots: Body (everything opaque), Globe (the clear globe, its own translucent/emissive slot), Bulb (emissive)."""
import math

from mathutils import Matrix, Vector

NAME = 'Lantern'
SEG = 28


def materials(L):
    lin = L.lin

    def olive(g):
        P = g.P
        x, y, z = g.xyz(P)
        a = g.azimuth(P)
        col = g.mix(lin((0.255, 0.290, 0.150)), lin((0.330, 0.370, 0.205)), g.noise(P, 22, 3, 0.55))
        col = g.mix(col, lin((0.22, 0.25, 0.13)), g.mul(g.noise(P, 160, 2), 0.35))
        # eight raised panels on the base, 32 ribs on the cap skirt, a ring of notches on the cap top
        f8 = g.fract_turns(a, 8)
        panel = g.mul(g.band(f8, 0.10, 0.90, 0.025), g.band(z, 0.027, 0.095, 0.002))
        f32 = g.fract_turns(a, 32)
        rib = g.mul(g.band(f32, 0.0, 0.34, 0.04), g.band(z, 0.1852, 0.1975, 0.0006))
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        notch = g.mul(g.band(f32, 0.0, 0.30, 0.04), g.mul(g.band(r, 0.0405, 0.0478, 0.0008), g.mr(z, 0.2082, 0.2092)))
        # use: scratches all over (denser low on the base), scuffed edges, stress-whitened plastic
        s1 = g.scratch(P, 55, 9, 0.030, 0.55, 1, (0.2, 0.0, 0.4))
        s2 = g.scratch(P, 85, 12, 0.022, 0.50, 2, (1.1, 0.3, 1.9))
        s3 = g.scratch(P, 130, 7, 0.028, 0.45, 3, (0.4, 1.2, 2.7))
        s4 = g.scratch(P, 40, 16, 0.018, 0.35, 4, (0.0, 0.5, 0.9))
        scr = g.clamp(g.add(g.add(s1, s2), g.add(s3, s4)))
        low = g.mr(z, 0.11, 0.0)
        scr = g.clamp(g.mul(scr, g.add(0.55, g.mul(low, 0.8))))
        edge = g.mul(g.edges(0.0018), g.mr(g.noise(P, 140, 3), 0.42, 0.55))
        wear = g.clamp(g.add(g.mul(scr, 0.95), g.mul(edge, 0.8)))
        col = g.mix(col, lin((0.74, 0.66, 0.52)), g.mul(wear, 0.9))
        # grime at the foot, dust on what faces up
        col = g.mix(col, lin((0.15, 0.15, 0.11)), g.mul(g.mr(z, 0.010, 0.0), 0.55))
        dust = g.mul(g.mr(g.up(), 0.6, 0.95), g.mr(g.noise(P, 35, 3), 0.40, 0.65))
        col = g.mix(col, lin((0.52, 0.50, 0.43)), g.mul(dust, 0.30))
        rough = g.add(g.add(0.52, g.mul(wear, 0.18)), g.add(g.mul(dust, 0.2), g.mul(g.noise(P, 90, 2), 0.06)))
        h = g.add(g.add(g.mul(panel, 0.0005), g.mul(rib, 0.0006)), g.sub(g.mul(notch, -0.0004), g.mul(scr, 0.00006)))
        return {'color': col, 'rough': rough, 'metal': 0.0, 'height': h}

    def steel(g):
        P = g.P
        rust = g.mr(g.noise(P, 180, 4, 0.6), 0.60, 0.70, smooth=True)
        pit = g.noise(P, 900, 2)
        col = g.mix(lin((0.60, 0.60, 0.585)), lin((0.50, 0.50, 0.49)), g.noise(P, 60, 2))
        col = g.mix(col, lin((0.34, 0.20, 0.10)), rust)
        rough = g.add(g.add(0.30, g.mul(rust, 0.50)), g.mul(pit, 0.12))
        return {'color': col, 'rough': rough, 'metal': g.inv(rust), 'height': g.mul(g.mul(rust, pit), 0.00008)}

    def alu(g):
        P = g.P
        n = g.noise(P, 120, 3)
        return {'color': g.mix(lin((0.70, 0.70, 0.69)), lin((0.58, 0.58, 0.57)), n), 'rough': g.add(0.28, g.mul(n, 0.15)),
                'metal': 1.0}

    def ceramic(g):
        P = g.P
        x, y, z = g.xyz(P)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        col = g.mix(lin((0.86, 0.83, 0.74)), lin((0.80, 0.77, 0.68)), g.noise(P, 80, 3))
        soot = g.mul(g.mr(z, 0.1270, 0.1312), g.mr(r, 0.0110, 0.0080))
        col = g.mix(col, lin((0.42, 0.37, 0.30)), g.mul(soot, 0.6))
        dust = g.mr(g.noise(P, 50, 3), 0.45, 0.70)
        col = g.mix(col, lin((0.60, 0.57, 0.50)), g.mul(dust, 0.25))
        return {'color': col, 'rough': g.add(0.42, g.mul(dust, 0.2)), 'metal': 0.0}

    def globe(g):
        P = g.P
        x, y, z = g.xyz(P)
        s1 = g.scratch(P, 70, 10, 0.020, 0.55, 7, (0.3, 0.2, 0.1))
        s2 = g.scratch(P, 120, 14, 0.016, 0.50, 8, (1.4, 0.1, 2.2))
        scr = g.clamp(g.add(s1, s2))
        rim = g.add(g.mr(z, 0.1200, 0.1145), g.mr(z, 0.1760, 0.1815))
        grime = g.clamp(g.add(g.mul(rim, 0.8), g.mul(g.mr(g.noise(P, 30, 3), 0.55, 0.75), 0.4)))
        col = g.mix(lin((0.90, 0.91, 0.90)), lin((0.62, 0.60, 0.52)), g.mul(grime, 0.45))
        col = g.mix(col, lin((0.97, 0.97, 0.96)), g.mul(scr, 0.6))
        rough = g.add(g.add(0.05, g.mul(scr, 0.35)), g.mul(grime, 0.35))
        # a soft glow, brightest at the height of the bulb's middle
        glow = g.mr(g.m('ABSOLUTE', g.sub(z, 0.153)), 0.034, 0.0, 0.12, 0.45, smooth=True)
        emis = g.mix((0, 0, 0, 1), lin((1.0, 0.84, 0.62)), glow)
        return {'color': col, 'rough': rough, 'metal': 0.0, 'height': g.mul(scr, -0.00004), 'emis': emis}

    def bulb(g):
        P = g.P
        x, y, z = g.xyz(P)
        # the filament: a short coil across the bulb's middle and its two support wires, seen through the glass
        coil_z = g.add(0.1590, g.mul(g.m('SINE', g.mul(x, 2 * math.pi / 0.0021)), 0.0011))
        coil = g.mul(g.mr(g.m('ABSOLUTE', g.sub(z, coil_z)), 0.0007, 0.0002, smooth=True),
                     g.mr(g.m('ABSOLUTE', x), 0.0068, 0.0058))
        ax = g.m('ABSOLUTE', x)
        wire = g.mul(g.mr(g.m('ABSOLUTE', g.sub(ax, 0.0064)), 0.00055, 0.0002, smooth=True), g.band(z, 0.1335, 0.1590, 0.0004))
        fil = g.clamp(g.add(coil, g.mul(wire, 0.7)))
        col = g.mix(lin((0.93, 0.93, 0.91)), lin((0.30, 0.28, 0.25)), g.mul(fil, 0.8))
        neck = g.mr(z, 0.1380, 0.1325)
        col = g.mix(col, lin((0.80, 0.78, 0.72)), g.mul(neck, 0.6))
        emis = g.mix(lin((0.95, 0.70, 0.42)), lin((1.0, 0.93, 0.80)), fil)
        emis = g.mix(g.mix((0, 0, 0, 1), emis, 0.35), emis, fil)
        return {'color': col, 'rough': g.add(0.06, g.mul(neck, 0.3)), 'metal': 0.0, 'emis': emis}

    return {'olive': olive, 'steel': steel, 'alu': alu, 'ceramic': ceramic, 'globe': globe, 'bulb': bulb}


SLOTS = {'olive': 'Body', 'steel': 'Body', 'alu': 'Body', 'ceramic': 'Body', 'globe': 'Globe', 'bulb': 'Bulb'}
SLOT_ORDER = ['Body', 'Globe', 'Bulb']


def geometry(L, mats):
    body = L.MB('Lantern_body')
    base = [(0.0560, 0.0000), (0.0583, 0.0030), (0.0590, 0.0120), (0.0590, 0.0145), (0.0574, 0.0160), (0.0574, 0.0185),
            (0.0600, 0.0205), (0.0597, 0.0600), (0.0588, 0.0900), (0.0566, 0.1040), (0.0535, 0.1110), (0.0508, 0.1135),
            (0.0472, 0.1145)]
    body.lathe(base, SEG, 'olive', cap0='olive', cap1='ceramic', split=(6,), cap_prio=0.55)
    cap = [(0.0472, 0.1810), (0.0560, 0.1810), (0.0578, 0.1835), (0.0584, 0.1985), (0.0574, 0.2025), (0.0548, 0.2060),
           (0.0482, 0.2092), (0.0398, 0.2106), (0.0364, 0.2116), (0.0358, 0.2126)]
    body.lathe(cap, SEG, 'olive', cap0='olive', cap1='olive', split=(5,), cap_prio=0.8)
    for deg in (90, 210, 330):
        a = math.radians(deg)
        x, y = 0.0440 * math.cos(a), 0.0440 * math.sin(a)
        body.sweep([(x, y, 0.1142), (x, y, 0.1811)], 6, 0.0022, 'alu', prio=0.7)
    body.lathe([(0.0105, 0.1144), (0.0105, 0.1290), (0.0098, 0.1305), (0.0075, 0.1312)], 14, 'ceramic', cap1='ceramic', prio=0.8)
    for side in (1, -1):
        xf = Matrix.Translation((side * 0.0576, 0, 0.1930)) @ Matrix.Rotation(side * math.pi / 2, 4, 'Y')
        body.lathe([(0.0068, 0.0), (0.0068, 0.0045), (0.0058, 0.0056)], 10, 'olive', xf=xf, cap1='olive', prio=0.8)
    # the bail: out of the hubs, up with a slight lean in, rounded corners, a straight top 26 cm up (wire 4.2 mm)
    pts = [(0.0602, 0, 0.1930), (0.0670, 0, 0.1930), (0.0570, 0, 0.2579), (-0.0570, 0, 0.2579), (-0.0670, 0, 0.1930),
           (-0.0602, 0, 0.1930)]
    path = L.fillet(pts, [0.0045, 0.0120, 0.0120, 0.0045], 5)
    body.sweep(path, 6, 0.0021, 'steel', up=(0, 1, 0), prio=0.9)
    globe = L.MB('Lantern_globe')
    globe.lathe([(0.0490, 0.1140), (0.0490, 0.1475), (0.0490, 0.1815)], SEG, 'globe', prio=0.9)
    bulb = L.MB('Lantern_bulb')
    prof = [(0.0068, 0.1310), (0.0072, 0.1345), (0.0100, 0.1400), (0.0140, 0.1460), (0.0168, 0.1530), (0.0175, 0.1585),
            (0.0163, 0.1640), (0.0128, 0.1688), (0.0075, 0.1717), (0.0030, 0.1728)]
    bulb.lathe(prof, 14, 'bulb', cap1='bulb', prio=1.3)
    objs = [body.build(mats), globe.build(mats), bulb.build(mats)]
    # apart while baking: the globe must not shade the bulb and the posts in the AO
    objs[1].location = (0.3, 0, 0)
    objs[2].location = (0.6, 0, 0)
    return objs


def spec(L, mats):
    objs = geometry(L, mats)
    return {
        'name': NAME, 'objects': objs, 'ao_dist': 0.035, 'ao_in_color': 0.45, 'emissive': True,
        'exports': [{'mesh': 'SM_Lantern', 'parts': objs, 'slots': SLOTS, 'slot_order': SLOT_ORDER,
                     'ucx': [L.cyl_pts(0.0598, 0.0, 0.2126, 12)], 'budget': 3000}],
        'pivot': 'centre of the base (z 0), bail hubs on +-X, front -Y',
        'target_size_m': {'height_to_bail': 0.26, 'base_diameter': 0.12},
    }
