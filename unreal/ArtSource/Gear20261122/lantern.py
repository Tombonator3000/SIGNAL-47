"""Lantern (ref_lantern.png): a 1980s battery camping lantern. Olive-green plastic: an eight-sided base that tapers from a
wide foot (a separate foot ring under a groove) to a rounded shoulder, a clear globe on four thin aluminium posts, a
slim ribbed cap with bumper beads and a dark gasket where it meets the globe, a thin round steel wire bail (a squared-off
U) on two side hubs. Inside: a dark plastic deck, a dirty ceramic socket and a clear bulb with a small filament.
26 cm to the top of the bail, 12 cm across the foot. Pivot at the centre of the base; the bail hubs on +-X, the front -Y.
Export slots: Body (everything opaque), Globe (the globe and the bulb's glass, translucent; their faint glow),
Bulb (the filament, its lead wires and the glass stem; the filament is the emissive point)."""
import math

from mathutils import Matrix, Vector

NAME = 'Lantern'
SEG_BODY = 32          # eight facets, four segments each (facet centres on the axes, corners at 22.5 deg + k 45 deg)
SEG_CAP = 28
GLOBE_R = 0.0465
Z_DECK = 0.0990        # the dark deck inside the globe
Z_CAP = 0.1830         # bottom of the cap's gasket
HUB_Z = 0.1940
WIRE_R = 0.0015        # the bail: 3 mm round wire
POSTS = (45, 135, 225, 315)
BULB_Z = 0.1370        # filament height

# the base: foot ring, groove, a lip, the eight-sided frustum, the shoulder, the collar the globe sits in
BODY = [(0.0552, 0.0000), (0.0577, 0.0018), (0.0581, 0.0118), (0.0570, 0.0137),
        (0.0555, 0.0141), (0.0555, 0.0157),
        (0.0598, 0.0165), (0.0604, 0.0188),
        (0.0580, 0.0480), (0.0548, 0.0800),
        (0.0532, 0.0862), (0.0505, 0.0912), (0.0484, 0.0948),
        (0.0487, 0.0984), (0.0476, 0.0994), (0.0460, Z_DECK)]
OCT_W = [0, 0, 0, 0, 0, 0, 0.45, 0.8, 1.0, 1.0, 0.7, 0.35, 0.1, 0, 0, 0]   # how eight-sided each ring is
# the cap: gasket, bottom bumper bead, ribbed skirt, top bumper rim, a channel, a shallow dome
CAP = [(0.0450, Z_CAP), (0.0480, Z_CAP), (0.0481, 0.1852),
       (0.0508, 0.1856), (0.0518, 0.1874), (0.0510, 0.1893),
       (0.0509, 0.1985),
       (0.0517, 0.1996), (0.0513, 0.2024), (0.0494, 0.2041),
       (0.0452, 0.2034), (0.0300, 0.2054), (0.0120, 0.2068)]
CAP_ROWS = ['gasket', 'gasket'] + ['olive'] * 10


def oct_factor(a):
    """Radius factor of a rounded octagon at azimuth a: 1.03 at the corners, 0.952 at the facet centres (on the axes)."""
    step = math.pi / 4
    phi = (a + step / 2) % step - step / 2
    return 1.03 * math.cos(step / 2) / math.cos(phi)


def body_deform(co, i, a):
    w = OCT_W[i]
    if not w:
        return co
    k = 1 + w * (oct_factor(a) - 1)
    return Vector((co.x * k, co.y * k, co.z))


def materials(L):
    lin = L.lin

    def facets(g, P):
        """phi (-0.5..0.5 across a facet, 0 at its centre) and the rib mask (1 on the facet corners)."""
        a = g.azimuth(P)
        f8 = g.m('FRACT', g.mul(g.add(a, math.pi / 8), 4 / math.pi))
        phi = g.sub(f8, 0.5)
        rib = g.mr(g.m('ABSOLUTE', phi), 0.40, 0.50, smooth=True)
        return phi, rib

    def olive(g):
        P = g.P
        x, y, z = g.xyz(P)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        a = g.azimuth(P)
        phi, rib = facets(g, P)
        frustum = g.band(z, 0.0170, 0.0860, 0.002)
        rib = g.mul(rib, frustum)
        cap = g.mr(z, 0.1800, 0.1830)
        skirt = g.mul(g.band(z, 0.1897, 0.1982, 0.0004), cap)
        # raised panels on the facets (molded), 24 rounded ribs on the cap skirt
        panel = g.mul(g.mr(g.m('ABSOLUTE', phi), 0.36, 0.31, smooth=True), g.band(z, 0.0230, 0.0770, 0.0016))
        f24 = g.fract_turns(a, 24)
        crib = g.mul(g.mr(g.m('ABSOLUTE', g.sub(f24, 0.5)), 0.30, 0.14, smooth=True), skirt)
        # colour: olive, muddier and darker low on the base, broad uneven tone
        hi_c = g.mix(lin((0.285, 0.315, 0.170)), lin((0.330, 0.355, 0.200)), g.noise(P, 9, 3, 0.5))
        lo_c = g.mix(lin((0.215, 0.210, 0.140)), lin((0.255, 0.250, 0.165)), g.noise(P, 14, 3, 0.5))
        lowmix = g.mul(g.mr(z, 0.075, 0.020, smooth=True), g.inv(cap))
        col = g.mix(hi_c, lo_c, lowmix)
        col = g.mix(col, lin((0.20, 0.22, 0.12)), g.mul(g.noise(P, 120, 2), 0.25))
        # grime: in the panel outlines, between the cap ribs, in the foot groove, under the cap bead, soot round the foot
        outline = g.mul(g.sub(g.mr(g.m('ABSOLUTE', phi), 0.30, 0.335), g.mr(g.m('ABSOLUTE', phi), 0.37, 0.41)),
                        g.band(z, 0.0230, 0.0770, 0.0016))
        outline = g.clamp(g.add(outline, g.mul(g.band(z, 0.0215, 0.0235, 0.0005), g.mr(g.m('ABSOLUTE', phi), 0.37, 0.33))))
        gaps = g.mul(g.inv(crib), skirt)
        groove = g.band(z, 0.0138, 0.0160, 0.0004)
        grime_n = g.mr(g.noise(P, 60, 3), 0.30, 0.65)
        grime = g.clamp(g.add(g.add(g.mul(outline, 0.75), g.mul(gaps, 0.35)), g.add(groove, g.mul(g.band(z, 0.1855, 0.1862, 0.0004), 0.6))))
        col = g.mix(col, lin((0.10, 0.10, 0.07)), g.mul(grime, g.add(0.5, g.mul(grime_n, 0.5))))
        soot = g.mul(g.mr(z, 0.0200, 0.0020, smooth=True), g.add(0.55, g.mul(g.noise(P, 40, 3), 0.45)))
        col = g.mix(col, lin((0.085, 0.082, 0.065)), g.mul(soot, 0.8))
        # rubbed-through, lighter patches where hands go: the shoulder, the cap's two bumper beads and its rim
        rub_zone = g.clamp(g.add(g.add(g.band(z, 0.0835, 0.0950, 0.003), g.mul(g.band(z, 0.1858, 0.1893, 0.0006), 0.9)),
                                 g.mul(g.mul(g.band(z, 0.1990, 0.2045, 0.0006), g.mr(r, 0.0470, 0.0500)), 0.9)))
        rub = g.mul(rub_zone, g.mr(g.noise(P, 26, 4, 0.6), 0.46, 0.66))
        col = g.mix(col, lin((0.47, 0.47, 0.33)), g.mul(rub, 0.75))
        # edge chips on the facet corners and the bumper beads: stress-whitened plastic, a little pitted
        chip_n = g.noise(g.mapping(P, scale=(1.0, 1.0, 0.35)), 210, 4, 0.65)
        chip_zone = g.clamp(g.add(g.mul(rib, 1.0), g.mul(g.add(g.band(z, 0.1866, 0.1882, 0.0005), g.band(z, 0.1996, 0.2026, 0.0005)), 0.8)))
        chips = g.mul(g.mr(chip_n, 0.62, 0.66), chip_zone)
        foot_chips = g.mul(g.mr(g.noise(P, 160, 4, 0.65), 0.60, 0.64), g.band(z, 0.0010, 0.0130, 0.001))
        chips = g.clamp(g.add(chips, foot_chips))
        col = g.mix(col, lin((0.53, 0.51, 0.39)), g.mul(chips, 0.85))
        # scratches: concentrated low on the facets and on the corners, sparse elsewhere
        s1 = g.scratch(P, 55, 9, 0.022, 0.45, 1, (0.2, 0.0, 0.4))
        s2 = g.scratch(P, 90, 12, 0.018, 0.40, 2, (1.1, 0.3, 1.9))
        scr = g.clamp(g.add(s1, s2))
        where = g.clamp(g.add(g.add(g.mul(g.mr(z, 0.070, 0.015), 0.75), g.mul(rib, 0.6)), 0.12))
        scr = g.mul(scr, where)
        col = g.mix(col, lin((0.56, 0.53, 0.41)), g.mul(scr, 0.65))
        # dust on what faces up (heavy on the cap top), lighter on the shoulder
        up = g.mr(g.up(), 0.55, 0.92)
        lid_top = g.mul(g.mr(z, 0.2025, 0.2040), up)
        dust = g.clamp(g.add(g.mul(lid_top, g.mr(g.noise(P, 45, 3), 0.25, 0.60)), g.mul(g.mul(up, g.mr(z, 0.080, 0.090)),
                                                                                    g.mr(g.noise(P, 30, 3), 0.50, 0.70))))
        col = g.mix(col, lin((0.40, 0.39, 0.33)), g.mul(dust, 0.45))
        rough = g.add(0.56, g.mul(g.noise(P, 80, 2), 0.08))
        rough = g.mixf(rough, 0.36, g.mul(rub, 0.9))
        rough = g.mixf(rough, 0.74, g.clamp(g.add(g.mul(grime, 0.8), soot)))
        rough = g.mixf(rough, 0.68, g.add(chips, g.mul(scr, 0.6)))
        rough = g.mixf(rough, 0.86, dust)
        h = g.add(g.mul(panel, 0.0008), g.mul(crib, 0.0007))
        h = g.sub(h, g.add(g.mul(chips, 0.00025), g.mul(scr, 0.00005)))
        h = g.sub(h, g.mul(groove, 0.0003))
        return {'color': col, 'rough': rough, 'metal': 0.0, 'height': h}

    def deck(g):
        P = g.P
        x, y, z = g.xyz(P)
        r = g.vec('LENGTH', g.comb(x, y, 0.0))
        col = g.mix(lin((0.105, 0.115, 0.075)), lin((0.14, 0.15, 0.10)), g.noise(P, 50, 3))
        dust = g.mr(g.noise(P, 120, 4, 0.6), 0.48, 0.70)
        col = g.mix(col, lin((0.36, 0.34, 0.29)), g.mul(dust, 0.45))
        ring = g.mr(g.m('ABSOLUTE', g.sub(r, 0.0300)), 0.0006, 0.0002, smooth=True)
        return {'color': col, 'rough': g.add(0.66, g.mul(dust, 0.2)), 'metal': 0.0, 'height': g.mul(ring, -0.0003)}

    def gasket(g):
        P = g.P
        n = g.noise(P, 200, 3)
        col = g.mix(lin((0.045, 0.045, 0.040)), lin((0.09, 0.09, 0.08)), n)
        return {'color': col, 'rough': g.add(0.72, g.mul(n, 0.15)), 'metal': 0.0, 'height': g.mul(n, 0.00004)}

    def steel(g):
        P = g.P
        x, y, z = g.xyz(P)
        rust = g.mr(g.noise(P, 260, 4, 0.62), 0.55, 0.64, smooth=True)
        near_hub = g.mr(z, 0.2040, 0.1960)
        rust = g.clamp(g.add(rust, g.mul(near_hub, g.mr(g.noise(P, 400, 3), 0.40, 0.55))))
        pit = g.noise(P, 1200, 2)
        col = g.mix(lin((0.36, 0.36, 0.35)), lin((0.27, 0.27, 0.26)), g.noise(P, 70, 2))
        col = g.mix(col, g.mix(lin((0.30, 0.15, 0.07)), lin((0.42, 0.22, 0.09)), pit), rust)
        col = g.mix(col, lin((0.15, 0.14, 0.13)), g.mul(g.mr(g.noise(P, 30, 2), 0.5, 0.8), 0.5))
        rough = g.add(g.add(0.42, g.mul(rust, 0.45)), g.mul(pit, 0.10))
        return {'color': col, 'rough': rough, 'metal': g.mul(g.inv(rust), 0.9), 'height': g.mul(g.mul(rust, pit), 0.00006)}

    def alu(g):
        P = g.P
        x, y, z = g.xyz(P)
        n = g.noise(P, 120, 3)
        col = g.mix(lin((0.50, 0.50, 0.49)), lin((0.40, 0.40, 0.39)), n)
        dirt = g.clamp(g.add(g.mr(z, 0.1080, 0.0990), g.mul(g.mr(g.noise(P, 300, 3), 0.50, 0.70), 0.7)))
        col = g.mix(col, lin((0.17, 0.16, 0.13)), g.mul(dirt, 0.7))
        return {'color': col, 'rough': g.add(0.40, g.mul(dirt, 0.35)), 'metal': g.sub(0.85, g.mul(dirt, 0.6))}

    def ceramic(g):
        P = g.P
        x, y, z = g.xyz(P)
        col = g.mix(lin((0.62, 0.58, 0.46)), lin((0.55, 0.51, 0.40)), g.noise(P, 90, 3))
        soot = g.mr(z, 0.1040, 0.1080)
        col = g.mix(col, lin((0.30, 0.27, 0.21)), g.mul(soot, 0.55))
        dust = g.mr(g.noise(P, 160, 3), 0.45, 0.70)
        col = g.mix(col, lin((0.40, 0.37, 0.30)), g.mul(dust, 0.35))
        return {'color': col, 'rough': g.add(0.70, g.mul(dust, 0.15)), 'metal': 0.0, 'height': g.mul(dust, 0.00003)}

    def brass(g):
        P = g.P
        x, y, z = g.xyz(P)
        thread = g.m('SINE', g.mul(z, 2 * math.pi / 0.0011))
        col = g.mix(lin((0.62, 0.60, 0.55)), lin((0.45, 0.43, 0.38)), g.noise(P, 300, 2))
        return {'color': col, 'rough': 0.40, 'metal': 1.0, 'height': g.mul(thread, 0.00008)}

    def globe(g):
        P = g.P
        x, y, z = g.xyz(P)
        s1 = g.scratch(P, 70, 10, 0.020, 0.60, 7, (0.3, 0.2, 0.1))
        s2 = g.scratch(P, 130, 14, 0.016, 0.55, 8, (1.4, 0.1, 2.2))
        scr = g.clamp(g.add(s1, s2))
        haze = g.mr(g.noise(P, 18, 4, 0.6), 0.42, 0.72)
        rim = g.add(g.mr(z, 0.1020, 0.0995), g.mr(z, 0.1790, 0.1825))
        grime = g.clamp(g.add(g.mul(rim, 0.9), g.mul(g.mr(g.noise(P, 30, 3), 0.55, 0.75), 0.4)))
        col = g.mix(lin((0.80, 0.81, 0.80)), lin((0.93, 0.93, 0.91)), g.mul(haze, 0.6))
        col = g.mix(col, lin((0.50, 0.47, 0.39)), g.mul(grime, 0.55))
        col = g.mix(col, lin((0.98, 0.98, 0.97)), g.mul(scr, 0.7))
        rough = g.add(g.add(0.05, g.mul(haze, 0.22)), g.add(g.mul(scr, 0.35), g.mul(grime, 0.35)))
        # a soft glow, brightest round the filament's height
        glow = g.mr(g.m('ABSOLUTE', g.sub(z, BULB_Z)), 0.040, 0.0, 0.10, 0.40, smooth=True)
        emis = g.mix((0, 0, 0, 1), lin((1.0, 0.84, 0.62)), glow)
        return {'color': col, 'rough': rough, 'metal': 0.0, 'height': g.mul(scr, -0.00004), 'emis': emis}

    def bulbglass(g):
        P = g.P
        x, y, z = g.xyz(P)
        col = g.mix(lin((0.86, 0.86, 0.84)), lin((0.74, 0.72, 0.66)), g.mr(z, 0.1150, 0.1110))
        smudge = g.mr(g.noise(P, 220, 3), 0.55, 0.75)
        col = g.mix(col, lin((0.60, 0.58, 0.52)), g.mul(smudge, 0.25))
        glow = g.mr(g.vec('LENGTH', g.comb(x, y, g.sub(z, BULB_Z))), 0.018, 0.004, 0.18, 0.40, smooth=True)
        emis = g.mix((0, 0, 0, 1), lin((1.0, 0.86, 0.66)), glow)
        return {'color': col, 'rough': g.add(0.04, g.mul(smudge, 0.12)), 'metal': 0.0, 'emis': emis}

    def stem(g):
        P = g.P
        col = g.mix(lin((0.66, 0.66, 0.63)), lin((0.52, 0.52, 0.49)), g.noise(P, 600, 2))
        return {'color': col, 'rough': 0.12, 'metal': 0.0, 'emis': g.mix((0, 0, 0, 1), lin((1.0, 0.8, 0.55)), 0.04)}

    def wire(g):
        return {'color': lin((0.30, 0.29, 0.27)), 'rough': 0.35, 'metal': 1.0, 'emis': g.mix((0, 0, 0, 1), lin((1.0, 0.75, 0.45)), 0.18)}

    def filament(g):
        P = g.P
        coil = g.m('SINE', g.mul(g.vec('LENGTH', P), 2 * math.pi / 0.0005))
        col = g.mix(lin((0.22, 0.20, 0.18)), lin((0.35, 0.32, 0.28)), g.mul(g.add(coil, 1.0), 0.5))
        return {'color': col, 'rough': 0.45, 'metal': 0.6, 'height': g.mul(coil, 0.00003),
                'emis': g.mix(lin((1.0, 0.80, 0.52)), lin((1.0, 0.95, 0.85)), g.mul(g.add(coil, 1.0), 0.5))}

    return {'olive': olive, 'deck': deck, 'gasket': gasket, 'steel': steel, 'alu': alu, 'ceramic': ceramic, 'brass': brass,
            'globe': globe, 'bulbglass': bulbglass, 'stem': stem, 'wire': wire, 'filament': filament}


SLOTS = {'olive': 'Body', 'deck': 'Body', 'gasket': 'Body', 'steel': 'Body', 'alu': 'Body', 'ceramic': 'Body', 'brass': 'Body',
         'globe': 'Globe', 'bulbglass': 'Globe', 'stem': 'Bulb', 'wire': 'Bulb', 'filament': 'Bulb'}
SLOT_ORDER = ['Body', 'Globe', 'Bulb']


def geometry(L, mats):
    body = L.MB('Lantern_body')
    body.lathe(BODY, SEG_BODY, 'olive', deform=body_deform, cap0='olive', cap1='deck', split=(4, 6, 13), cap_prio=0.55)
    body.lathe(CAP, SEG_CAP, 'olive', mats=CAP_ROWS, cap0='deck', cap1='olive', split=(2, 6, 7), cap_prio=0.8)
    for deg in POSTS:   # four thin round posts, 3.2 mm
        a = math.radians(deg)
        x, y = 0.0440 * math.cos(a), 0.0440 * math.sin(a)
        body.sweep([(x, y, Z_DECK - 0.0005), (x, y, Z_CAP + 0.0005)], 8, 0.0016, 'alu', prio=0.7)
    # the socket (ceramic collar) and the bulb's screw base
    body.lathe([(0.0098, Z_DECK - 0.0003), (0.0098, 0.1058), (0.0090, 0.1076), (0.0070, 0.1080), (0.0071, 0.1092), (0.0067, 0.1100),
                (0.0063, 0.1112)], 14, 'ceramic', mats=['ceramic'] * 3 + ['brass'] * 3, split=(3,), cap1='brass', prio=0.9)
    for side in (1, -1):   # the bail hubs on the cap skirt
        xf = Matrix.Translation((side * 0.0500, 0, HUB_Z)) @ Matrix.Rotation(side * math.pi / 2, 4, 'Y')
        body.lathe([(0.0058, 0.0), (0.0058, 0.0040), (0.0049, 0.0050), (0.0028, 0.0053)], 10, 'olive', xf=xf, cap1='olive', prio=0.8)
    # the bail: 3 mm wire into the hubs, up with a slight lean in, squared-off corners, a straight top 26 cm up
    pts = [(0.0538, 0, HUB_Z), (0.0592, 0, HUB_Z), (0.0560, 0, 0.2600 - WIRE_R), (-0.0560, 0, 0.2600 - WIRE_R), (-0.0592, 0, HUB_Z),
           (-0.0538, 0, HUB_Z)]
    path = L.fillet(pts, [0.0032, 0.0085, 0.0085, 0.0032], 3)
    body.sweep(path, 8, WIRE_R, 'steel', up=(0, 1, 0), prio=0.9)
    globe = L.MB('Lantern_globe')
    globe.lathe([(GLOBE_R, Z_DECK - 0.0025), (GLOBE_R, 0.1400), (GLOBE_R, Z_CAP + 0.0012)], SEG_BODY, 'globe', prio=0.9)
    # the bulb's glass (translucent, with the globe), a little smaller than before, on the socket
    globe.lathe([(0.0062, 0.1110), (0.0074, 0.1160), (0.0118, 0.1235), (0.0162, 0.1310), (0.0175, 0.1390), (0.0160, 0.1470),
                 (0.0110, 0.1530), (0.0040, 0.1560)], 16, 'bulbglass', cap1='bulbglass', prio=1.0)
    # inside the bulb: a glass stem, two lead wires and a short filament (the emissive point)
    bulb = L.MB('Lantern_bulb')
    bulb.lathe([(0.0034, 0.1106), (0.0018, 0.1170), (0.0011, 0.1290)], 6, 'stem', cap1='stem', prio=1.0)
    for sx in (1, -1):
        bulb.sweep([(sx * 0.0006, 0, 0.1280), (sx * 0.0016, 0, 0.1320), (sx * 0.0033, 0, BULB_Z + 0.0002)], 4, 0.00028, 'wire', prio=1.0)
    fil = [(0.0033 * (2 * k / 7 - 1), 0, BULB_Z + 0.0004 - 0.0009 * (1 - (2 * k / 7 - 1) ** 2)) for k in range(8)]
    bulb.sweep(fil, 6, 0.00042, 'filament', prio=1.4)
    objs = [body.build(mats, sharp_deg=50.0), globe.build(mats), bulb.build(mats)]
    # apart while baking: the globe must not shade the bulb and the posts in the AO
    objs[1].location = (0.3, 0, 0)
    objs[2].location = (0.6, 0, 0)
    return objs


def spec(L, mats):
    objs = geometry(L, mats)
    return {
        'name': NAME, 'objects': objs, 'ao_dist': 0.03, 'ao_in_color': 0.5, 'emissive': True,
        'exports': [{'mesh': 'SM_Lantern', 'parts': objs, 'slots': SLOTS, 'slot_order': SLOT_ORDER,
                     'ucx': [L.cyl_pts(0.0600, 0.0, 0.2068, 12)], 'budget': 3000}],
        'pivot': 'centre of the base (z 0), bail hubs on +-X, front -Y',
        'target_size_m': {'height_to_bail': 0.26, 'base_diameter': 0.12},
    }
