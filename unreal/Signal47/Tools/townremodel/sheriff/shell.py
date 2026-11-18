"""Lensmannskontoret: skall, bærende deler, glass, dørblad og armaturer i rammen B. Ren Python (kit.py), tall fra plan.py."""
import math
import random

import plan as P
from kit import Mesh, wall, panels, spans, seg, add, mul, unit, YAW

WALLS = {w['name']: w for w in P.walls()}
OUT = [w for w in P.walls() if w['outer']]
INN = [w for w in P.walls() if not w['outer']]
EXT_SIDE = {'south': -1, 'north': +1, 'west': -1, 'east': +1}     # siden av veggen som vender ut
FLOOR_MAT = {'reception': 'FloorVCTTan', 'corridor': 'FloorVCTTan', 'dispatch': 'FloorVCT', 'office': 'FloorVCT', 'records': 'FloorConcrete', 'wc': 'FloorTile'}
ALL_ROOMS = list(P.ROOMS) + ['wc']
DIFFUSERS = (('reception', (-3.9, 4.4)), ('corridor', (-3.7, -.6)), ('corridor', (-11.5, -.6)), ('dispatch', (-4.6, -6.2)), ('office', (-11.0, -6.6)), ('records', (-11.4, 4.3)))
WCI = P.room_inner('wc')
WC_N, WC_E = WCI[3] + P.INNER, WCI[1] + P.INNER      # kontorsiden av WC-veggene


def glow_slot(l):
    k = l['kind']
    if l['id'] in ('troffer_corridor_3',):
        return 'GlowCorridorBad'      # nattlyset er også røret som blafrer (utseendeløftet)
    if k == 'troffer':
        return 'Glow' + l['room'].capitalize()
    if k == 'globe':
        return 'GlowWC'
    if k == 'desk':
        return {'office': 'DeskLampOffice', 'dispatch': 'DeskLampNight', 'records': 'DeskLampRecords'}[l['room']]
    return 'SignLampGlow' if k == 'gooseneck' else 'DoorLampGlow'


def room_boxes(room):
    """Romflaten som rektangler (kontoret er L-formet rundt WC)."""
    r = P.room_inner(room)
    if room == 'office':
        return [(r[0], r[1], WC_N, r[3]), (WC_E, r[1], r[2], WC_N)]
    return [r]


def room_faces(room):
    """Veggflatene som vender inn i rommet: (vegg, side, fra, til)."""
    r = P.room_inner(room)
    out = []
    for w in P.walls():
        for s in (-1, 1):
            f = w['at'] + s * w['thick'] / 2
            if w['along'] == 'y' and (abs(f - r[0]) < 1e-6 and s > 0 or abs(f - r[1]) < 1e-6 and s < 0):
                lo, hi = r[2], r[3]
                if room == 'office' and abs(f - r[0]) < 1e-6:
                    lo = WC_N
                out.append((w, s, lo, hi))
            if w['along'] == 'x' and (abs(f - r[2]) < 1e-6 and s > 0 or abs(f - r[3]) < 1e-6 and s < 0):
                lo, hi = r[0], r[1]
                if room == 'office' and abs(f - r[2]) < 1e-6:
                    lo = WC_E
                out.append((w, s, lo, hi))
    if room == 'office':
        out += [(WALLS['wc_e'], 1, r[2], WC_N), (WALLS['wc_n'], 1, r[0], WC_E)]
    return out


def cell_of(room, x, y):
    """Himlingsruta (0,6 x 1,2 m) som inneholder punktet: (x0, x1, y0, y1). Rutenettet starter i rommets hjørne."""
    r = P.room_inner(room)
    i, j = math.floor((x - r[0]) / .6), math.floor((y - r[2]) / 1.2)
    return (r[0] + i * .6, r[0] + (i + 1) * .6, r[2] + j * 1.2, r[2] + (j + 1) * 1.2)


def troffer_rect(l):
    return cell_of(l['room'], l['at'][0], l['at'][1])


def light_at(l):
    """Lyspunktet slik kontrakten og forhåndsvisningen bruker det (armaturer er lagt i himlingsrutenettet)."""
    if l['kind'] == 'troffer':
        c = troffer_rect(l)
        return ((c[0] + c[1]) / 2, (c[2] + c[3]) / 2, l['at'][2])
    return l['at']


def wbx(m, tag, w, u0, u1, n0, n1, z0, z1, mat, **kw):
    """Boks i veggkoordinater: u langs veggen, n på tvers (absolutt koordinat)."""
    if w['along'] == 'x':
        m.bx(tag, u0, u1, min(n0, n1), max(n0, n1), z0, z1, mat, **kw)
    else:
        m.bx(tag, min(n0, n1), max(n0, n1), u0, u1, z0, z1, mat, **kw)


def wpt(w, u, n, z):
    return (u, n, z) if w['along'] == 'x' else (n, u, z)


def door_wall(d):
    for w in P.walls():
        if w['along'] == d['along'] and abs(w['at'] - d['at']) < 1e-6 and w['lo'] - 1e-6 <= d['lo'] and d['hi'] <= w['hi'] + 1e-6:
            return w


def door_frame(m, d, mat, casing, stop='DarkWood'):
    w = door_wall(d)
    t, J, H = d['thick'] / 2 + .006, P.JAMB, P.DOOR_H
    lo, hi, at = d['lo'], d['hi'], d['at']
    wbx(m, 'Door_jamb', w, lo - J, lo, at - t, at + t, 0, H, mat)
    wbx(m, 'Door_jamb', w, hi, hi + J, at - t, at + t, 0, H, mat)
    wbx(m, 'Door_head', w, lo - J, hi + J, at - t, at + t, H, H + J, mat)
    wbx(m, 'Door_threshold', w, lo, hi, at - t + .01, at + t - .01, 0, P.THRESH, 'Threshold', zn=False)
    with m.only(1):
        for side in (-1, 1):
            n0 = at + side * t
            n1 = n0 + side * .022
            wbx(m, 'Door_casing', w, lo - J - .085, lo - J + .005, n0, n1, 0, H + J + .085, casing)
            wbx(m, 'Door_casing', w, hi + J - .005, hi + J + .085, n0, n1, 0, H + J + .085, casing)
            wbx(m, 'Door_casing', w, lo - J + .005, hi + J - .005, n0, n1, H + J - .005, H + J + .085, casing)
            with m.only(0):   # plintklosser nederst på listverket
                for u0, u1 in ((lo - J - .09, lo - J + .008), (hi + J - .008, hi + J + .09)):
                    wbx(m, 'Door_plinth_block', w, u0, u1, n0, n1 + side * .006, 0, .14, casing)


def wall_quad(m, tag, w, e, u0, u1, off, z0, z1, mat, uv=None):
    """Flat flate (dekal) på en veggflate, off meter utenfor den. e = +1/-1 siden flaten vender mot."""
    n = w['at'] + e * (w['thick'] / 2 + off)
    if w['along'] == 'x':
        ps = [(u0, n, z0), (u1, n, z0), (u1, n, z1), (u0, n, z1)]
        if e > 0:
            ps = [(u1, n, z0), (u0, n, z0), (u0, n, z1), (u1, n, z1)]
    else:
        ps = [(n, u0, z0), (n, u1, z0), (n, u1, z1), (n, u0, z1)]
        if e < 0:
            ps = [(n, u1, z0), (n, u0, z0), (n, u0, z1), (n, u1, z1)]
    m.quad(tag, ps, mat, uv or [(0, 0), (1, 0), (1, 1), (0, 1)])


def window(m, gl, name, side, a, b, sill, head, barred=True):
    """Vindu i yttervegg: stålramme 10-17 cm inne i veggen, glass 13,5 cm inne, skrå sålbenk, vindusbrett og foring inne, gitter i smyget."""
    w = WALLS[side]
    e = EXT_SIDE[side]
    face = w['at'] + e * w['thick'] / 2          # ytterflaten

    def n(v):                                    # v = dybde fra ytterflaten og innover
        return face - e * v
    F, G = .045, .135
    wbx(m, 'Window_jamb', w, a, a + F, n(.10), n(.17), sill, head, 'SteelSash')
    wbx(m, 'Window_jamb', w, b - F, b, n(.10), n(.17), sill, head, 'SteelSash')
    wbx(m, 'Window_head', w, a + F, b - F, n(.10), n(.17), head - F, head, 'SteelSash')
    wbx(m, 'Window_sill_rail', w, a + F, b - F, n(.10), n(.17), sill, sill + F, 'SteelSash')
    count = max(1, round((b - a) / .62))
    pane = (b - a - 2 * F) / count
    with m.only(1):
        for k in range(1, count):
            u = a + F + k * pane
            wbx(m, 'Window_mullion', w, u - .016, u + .016, n(.105), n(.165), sill + F, head - F, 'SteelSash')
        if head - sill > .9:
            for frac in (.36, .70):
                zt = sill + (head - sill) * frac
                wbx(m, 'Window_transom', w, a + F, b - F, n(.11), n(.16), zt - .013, zt + .013, 'SteelSash')
    pts = [(n(-.06), sill - .115), (n(.10), sill - .06), (n(.10), sill), (n(-.06), sill - .055)]
    m.prism('Window_sloped_sill', pts, a - .07, b + .07, 'Concrete', w['along'])
    with m.only(1):   # pusset omramming 2,5 cm utenfor veggflaten rundt smyget
        for u0, u1 in ((a - .11, a), (b, b + .11)):
            wbx(m, 'Window_surround', w, u0, u1, n(-.025), n(0), sill - .055, head + .11, 'StuccoTrim')
        wbx(m, 'Window_surround', w, a, b, n(-.025), n(0), head, head + .11, 'StuccoTrim')
        rs = random.Random(name)
        u = a - .05
        while u < b - .1:   # rennemerker under sålbenken: ulik bredde, lengde og utsnitt per vindu
            u1 = min(b + .05, u + rs.uniform(.22, .6))
            ua = rs.uniform(0, .55)
            wall_quad(m, 'Sill_stain', w, e, u, u1, .004, max(.24, sill - .118 - rs.uniform(.3, 1.0)), sill - .118, 'StainDecal',
                      uv=[(ua, 0), (ua + rs.uniform(.25, .45), 0), (ua + .4, 1), (ua, 1)])
            u = u1 + rs.uniform(0, .25)
    wbx(m, 'Window_stool', w, a - .04, b + .04, n(.17), n(.345), sill - .035, sill, 'DarkWood')
    for u0, u1 in ((a, a + .016), (b - .016, b)):
        wbx(m, 'Window_lining', w, u0, u1, n(.17), n(.30), sill, head, 'DarkWood')
    wbx(m, 'Window_lining', w, a + .016, b - .016, n(.17), n(.30), head - .016, head, 'DarkWood')
    with m.only(1):
        for u0, u1 in ((a - .07, a), (b, b + .07)):
            wbx(m, 'Window_casing', w, u0, u1, n(.30), n(.318), sill - .035, head + .07, 'DarkWood')
        wbx(m, 'Window_casing', w, a, b, n(.30), n(.318), head, head + .07, 'DarkWood')
        wbx(m, 'Window_apron', w, a - .04, b + .04, n(.30), n(.314), sill - .12, sill - .035, 'DarkWood')
    if barred:   # sveiset gitter som egen del: 16 mm rundstål c/c 12 cm i ramme av 40 x 6 mm flatstål, boltet 5 cm ut fra veggflaten
        b0, b1 = n(-.050), n(-.056)
        fa, fb, f0, f1 = a - .08, b + .08, sill + .005, head + .08
        with m.only(1):
            for z0, z1 in ((f0, f0 + .04), (f1 - .04, f1)):
                wbx(m, 'Grille_frame', w, fa, fb, b0, b1, z0, z1, 'Bars')
            for u0, u1 in ((fa, fa + .04), (fb - .04, fb)):
                wbx(m, 'Grille_frame', w, u0, u1, b0, b1, f0 + .04, f1 - .04, 'Bars')
            for fr in (.34, .67):
                zz = f0 + (f1 - f0) * fr
                wbx(m, 'Grille_flat', w, fa + .04, fb - .04, n(-.046), n(-.052), zz - .015, zz + .015, 'Bars')
            k = max(2, round((fb - fa - .08) / .12))
            for i in range(1, k):
                u = fa + .04 + i * (fb - fa - .08) / k
                m.tube('Grille_bar', wpt(w, u, n(-.058), f0 + .03), wpt(w, u, n(-.058), f1 - .03), .008, 'Bars', 4 if m.lod else 6, caps=False)
            us = [fa + .02, fb - .02] + ([(fa + fb) / 2] if fb - fa > 1.8 else [])
            for u in us:   # avstandsbraketter med boltehode, rust i sveisen og en rusttunge nedover pussen
                for zz in (f0 + .02, f1 - .02):
                    wbx(m, 'Grille_standoff', w, u - .016, u + .016, n(0), n(-.050), zz - .016, zz + .016, 'BarRust')
                    wbx(m, 'Grille_bolt', w, u - .011, u + .011, n(-.056), n(-.066), zz - .011, zz + .011, 'Bars')
                wall_quad(m, 'Grille_rust_run', w, e, u - .05, u + .05, .0045, f0 - .5 - .2 * ((u * 7) % 1), f0 + .0, 'StainDecal', uv=[(.3, 0), (.55, 0), (.55, 1), (.3, 1)])
    gv = n(G)
    ps = [wpt(w, a + F, gv, sill + F), wpt(w, b - F, gv, sill + F), wpt(w, b - F, gv, head - F), wpt(w, a + F, gv, head - F)]
    gl.quad('Pane_' + name, ps, 'Glass', [(0, 0), (1, 0), (1, 1), (0, 1)], two=True)


def star6(m, c, r, t):
    """Sekstakket lensmannsstjerne (to trekanter) med kuler på spissene, på en rund skive, flat mot fasaden (planet x = c[0])."""
    x0 = c[0]
    ns = seg(m.lod, 28)
    m.lathe('Star_disc', (x0, c[1], c[2]), [(0, r * 1.16), (.018, r * 1.16), (.024, r * 1.10)], 'SignBand', ns, axis=(1, 0, 0))
    m.lathe('Star_disc_rim', (x0 + .018, c[1], c[2]), [(0, r * 1.16), (.012, r * 1.16), (.012, r * 1.08), (0, r * 1.08)], 'StarGold', ns, axis=(1, 0, 0), caps=False)
    for k, off in enumerate((90, 270)):
        pts = [(c[1] + r * math.cos(math.radians(off + j * 120)), c[2] + r * math.sin(math.radians(off + j * 120))) for j in range(3)]
        m.prism('Star_triangle', pts, x0 + .024, x0 + .024 + t, 'StarGold', 'x')
    m.lathe('Star_boss', (x0 + .024 + t, c[1], c[2]), [(0, r * .36), (.012, r * .36), (.016, r * .30)], 'SignBand', seg(m.lod, 16), axis=(1, 0, 0))
    with m.only(1):
        for j in range(6):
            a = math.radians(90 + j * 60)
            m.lathe('Star_ball', (x0 + .024, c[1] + r * math.cos(a), c[2] + r * math.sin(a)), [(0, .034), (t + .012, .034), (t + .02, .02)], 'StarGold', 8, axis=(1, 0, 0))


def star(m, c, r, t, mat, n_axis=0):
    """Femtakket stjerne i en ring, flat mot fasaden (planet x = c[0]), 4 cm tykk."""
    x0, x1 = c[0], c[0] + t
    pts = []
    for k in range(10):
        a = math.radians(90 + k * 36)
        rr = r if k % 2 == 0 else r * .42
        pts.append((c[1] + rr * math.cos(a), c[2] + rr * math.sin(a)))
    inner = [pts[k] for k in range(1, 10, 2)]
    m.prism('Star_core', inner, x0, x1, mat, 'x')
    for k in range(0, 10, 2):
        m.prism('Star_point', [pts[(k - 1) % 10], pts[k], pts[(k + 1) % 10]], x0, x1, mat, 'x')
    ns = seg(m.lod, 30)
    for k in range(ns):   # ring rundt stjerna
        a0, a1 = 2 * math.pi * k / ns, 2 * math.pi * (k + 1) / ns
        ro, ri = r * 1.22, r * 1.08
        q = [(c[1] + ri * math.cos(a0), c[2] + ri * math.sin(a0)), (c[1] + ro * math.cos(a0), c[2] + ro * math.sin(a0)),
             (c[1] + ro * math.cos(a1), c[2] + ro * math.sin(a1)), (c[1] + ri * math.cos(a1), c[2] + ri * math.sin(a1))]
        m.prism('Star_ring', q, x0, x0 + t * .7, mat, 'x')


def build_shell(lod=0):
    m = Mesh('SM_TR_Sheriff_Shell', lod)
    gl = Mesh('glass_dummy', lod)
    X0, X1, Y0, Y1, O = P.X0, P.X1, P.Y0, P.Y1, P.OUTER
    # yttervegger: puss ute, innvendig puss inne; parapetbåndet er pusset på begge sider
    for w in OUT:
        e = EXT_SIDE[w['name']]
        ends = w['name'] in ('south', 'north')
        mn, mp = ('Stucco', 'Plaster') if e < 0 else ('Plaster', 'Stucco')
        cap = 'Stucco' if ends else False
        wall(m, w, 0.0, P.CEIL, mn, mp, 'Stucco', cap_lo=cap, cap_hi=cap, ucx=(lod == 0), tag='Outer_wall')
        wall(m, dict(w, openings=[]), P.CEIL, P.PARAPET - .07, 'Stucco', 'Stucco', 'Stucco', cap_lo=cap, cap_hi=cap, ucx=(lod == 0), tag='Parapet')
    # avdekning på parapeten: betonghelle med 5 cm utstikk og dryppkant
    c0, c1, o = P.PARAPET - .07, P.PARAPET, .05
    for x0, x1, y0, y1 in ((X0 - o, X1 + o, Y0 - o, Y0 + O + o), (X0 - o, X1 + o, Y1 - O - o, Y1 + o),
                           (X0 - o, X0 + O + o, Y0 + O + o, Y1 - O - o), (X1 - O - o, X1 + o, Y0 + O + o, Y1 - O - o)):
        m.bx('Parapet_coping', x0, x1, y0, y1, c0, c1, 'Coping')
    with m.only(1):
        t = .012
        for x0, x1, y0, y1 in ((X0 - o, X1 + o, Y0 - o, Y0 - o + t), (X0 - o, X1 + o, Y1 + o - t, Y1 + o), (X0 - o, X0 - o + t, Y0 - o, Y1 + o), (X1 + o - t, X1 + o, Y0 - o, Y1 + o)):
            m.bx('Coping_drip', x0, x1, y0, y1, c0 - .02, c0, 'Coping', zp=False)
    # relieff i pussen: gesimsbånd under avdekningen (rundt hele), midtbånd i baldakinhøyde og pilastre på gatefasaden
    t = .035
    for x0, x1, y0, y1 in ((X0 - t, X1 + t, Y0 - t, Y0), (X0 - t, X1 + t, Y1, Y1 + t), (X0 - t, X0, Y0, Y1), (X1, X1 + t, Y0, Y1)):
        m.bx('Cornice_band', x0, x1, y0, y1, 3.60, 3.70, 'StuccoTrim')
    pc = P.PORTAL
    for y0, y1 in ((Y0 - .05, pc['y0'] - .15), (pc['y1'] + .15, Y1 + .05)):
        m.bx('String_course', X1, X1 + .05, y0, y1, 2.42, 2.50, 'StuccoTrim', xn=False)
    for y0, y1 in ((Y0, Y0 + .55), (-3.42, -2.92), (.82, 1.32), (Y1 - .40, Y1)):
        m.bx('Pilaster', X1, X1 + .04, y0, y1, .22, 2.42, 'Stucco', xn=False, zn=False, zp=False)
        m.bx('Pilaster_upper', X1, X1 + .04, y0, y1, 2.50, 3.60, 'Stucco', xn=False, zn=False, zp=False)
    # sideveggene: samme midtbånd (brutt ved klimaanlegget) og hjørnepilastre
    with m.only(1):
        m.bx('String_course', X0 - .05, X1, Y1, Y1 + .05, 2.42, 2.50, 'StuccoTrim', yn=False)
        m.bx('String_course', X0 - .05, -7.35, Y0 - .05, Y0, 2.42, 2.50, 'StuccoTrim', yp=False)
        m.bx('String_course', -6.45, X1, Y0 - .05, Y0, 2.42, 2.50, 'StuccoTrim', yp=False)
    with m.only(1):
        for x0, x1 in ((X0, X0 + .55), (X1 - .55, X1)):
            for y0, y1, kw in ((Y1, Y1 + .04, {'yn': False}), (Y0 - .04, Y0, {'yp': False})):
                m.bx('Pilaster', x0, x1, y0, y1, .22, 2.42, 'Stucco', zn=False, zp=False, **kw)
                m.bx('Pilaster_upper', x0, x1, y0, y1, 2.50, 3.60, 'Stucco', zn=False, zp=False, **kw)
        for y0, y1 in ((Y0, Y0 + .55), (Y1 - .55, Y1)):
            m.bx('Pilaster', X0 - .04, X0, y0, y1, .22, 3.60, 'Stucco', xp=False, zn=False, zp=False)
    with m.only(1):
        for side, us in (('north', (-12.9, -8.0, -4.2)), ('south', (-12.2, -8.0, -3.6)), ('west', (-3.4, 1.4, 5.6))):
            w = WALLS[side]
            e = EXT_SIDE[side]
            f = w['at'] + e * w['thick'] / 2
            for u in us:
                wbx(m, 'Stucco_control_joint', w, u - .006, u + .006, f, f + e * .003, .22, 3.60, 'StuccoJoint')
    # takdekke: underside 3,20, papp oppå
    m.bx('Roof_slab', X0 + O, X1 - O, Y0 + O, Y1 - O, P.CEIL, P.ROOF_TOP, 'RoofTar', ucx=(lod == 0), zn='Concrete', xn=False, xp=False, yn=False, yp=False)
    with m.only(1):   # kilelist i papp langs parapeten
        for x0, x1, y0, y1 in ((X0 + O, X1 - O, Y0 + O, Y0 + O + .12), (X0 + O, X1 - O, Y1 - O - .12, Y1 - O), (X0 + O, X0 + O + .12, Y0 + O + .12, Y1 - O - .12),
                               (X1 - O - .12, X1 - O, Y0 + O + .12, Y1 - O - .12)):
            m.bx('Roof_cant', x0, x1, y0, y1, P.ROOF_TOP, P.ROOF_TOP + .10, 'RoofTar', zn=False)
    # grunnmur: lukket skjørt ned til -2,0, synlig sokkel 5 cm utenfor pussen opp til 0,22 (brutt ved ytterdørene)
    S = .05
    for x0, x1, y0, y1 in ((X0 - S, X1 + S, Y0 - S, Y0), (X0 - S, X1 + S, Y1, Y1 + S), (X0 - S, X0, Y0, Y1), (X1, X1 + S, Y0, Y1)):
        m.bx('Foundation_skirt', x0, x1, y0, y1, -2.0, 0.0, 'Concrete', zn=False, zp=False)
    m.bx('Foundation_core', X0, X1, Y0, Y1, -2.0, -.12, 'Concrete', ucx=(lod == 0), zp=False, zn=False, xn=False, xp=False, yn=False, yp=False)
    for w in OUT:
        e = EXT_SIDE[w['name']]
        face = w['at'] + e * w['thick'] / 2
        lo, hi = (X0 - S, X1 + S) if w['along'] == 'x' else (Y0, Y1)
        gaps = [(o_[0] - .09, o_[1] + .09, 0, 1, o_[4]) for o_ in w['openings'] if o_[2] == 0]
        if w['name'] == 'east':
            gaps = [(pc['y0'], pc['y1'], 0, 1, 'portal')]
        for a, b, bands, holed in spans(lo, hi, gaps, 0, .22):
            if not holed:
                wbx(m, 'Foundation_plinth', w, a, b, face, face + e * S, 0.0, .22, 'Concrete', zn=False)
                with m.only(1):
                    m.prism('Plinth_wash', [(face + e * S, .22), (face, .255), (face, .22)] if e > 0 else [(face, .22), (face, .255), (face + e * S, .22)], a, b, 'Concrete', w['along'], caps=False)
    # repos i gulvhøyde ved ytterdørene (trinn og ramper bygges av spillet fra terrenget)
    for k, (x0, x1, y0, y1) in P.STOOPS.items():
        m.bx('Stoop_' + k, x0, x1, y0, y1, -2.0, 0.0, 'Concrete', ucx=(lod == 0), zn=False)
    # inntrukket inngang: to pussede pilastre og flat baldakin; døra står 0,55 m innenfor pilasterfronten
    for y0, y1 in ((pc['y0'], pc['y0'] + pc['pier']), (pc['y1'] - pc['pier'], pc['y1'])):
        m.bx('Portal_pier', X1, X1 + pc['depth'], y0, y1, .16, pc['canopy_z0'], 'Stucco', ucx=(lod == 0), xn=False, zn=False, zp=False)
        m.bx('Portal_pier_base', X1, X1 + pc['depth'] + .03, y0 - .03, y1 + .03, 0.0, .16, 'Concrete', xn=False, zn=False)
        with m.only(1):
            m.bx('Portal_pier_cap', X1, X1 + pc['depth'] + .025, y0 - .025, y1 + .025, pc['canopy_z0'] - .09, pc['canopy_z0'], 'StuccoTrim', xn=False)
    cy0, cy1 = pc['y0'] - .15, pc['y1'] + .15
    m.bx('Portal_canopy', X1, X1 + pc['out'], cy0, cy1, pc['canopy_z0'], pc['canopy_z1'], 'Stucco', ucx=(lod == 0), xn=False, zn='Plaster', zp='RoofTar')
    m.bx('Portal_canopy_edge', X1, X1 + pc['out'] + .03, cy0 - .03, cy1 + .03, pc['canopy_z1'], pc['canopy_z1'] + .05, 'Coping', xn=False)
    with m.only(1):
        m.bx('Portal_canopy_flashing', X1, X1 + .02, cy0, cy1, pc['canopy_z1'] + .05, pc['canopy_z1'] + .17, 'Galvanized', xn=False)
        m.tube('Canopy_drip_pipe', (X1 + pc['out'] - .1, cy0 - .03, pc['canopy_z1'] + .02), (X1 + pc['out'] - .1, cy0 - .12, pc['canopy_z1'] - .02), .014, 'Galvanized', 5)
    # ytterdørenes karmer
    door_frame(m, P.DOOR['E1'], 'DarkWood', 'DarkWood')
    door_frame(m, P.DOOR['E2'], 'ExitPaint', 'ExitPaint')
    door_frame(m, P.DOOR['E3'], 'ExitPaint', 'ExitPaint')
    for n, side, a, b, s, h, room, barred, blind in P.WINDOWS:
        window(m, gl, n, side, a, b, s, h, barred)
    # skilt: stjerne i ring; bokstavene (SHERIFF) legges til i build.py
    sg = P.SIGN
    bd = sg['band']
    m.bx('Sign_band', X1, X1 + .055, bd[0], bd[1], bd[2], bd[3], 'SignBand', xn=False)
    with m.only(1):
        for z0, z1 in ((bd[2] + .04, bd[2] + .065), (bd[3] - .065, bd[3] - .04)):
            m.bx('Sign_band_stripe', X1 + .055, X1 + .058, bd[0] + .04, bd[1] - .04, z0, z1, 'SignLetter', xn=False)
        for yy in (bd[0] + .06, bd[1] - .06, (bd[0] + bd[1]) / 2):
            for zz in (bd[2] + .02, bd[3] - .02):
                m.cyl('Sign_band_bolt', (X1 + .055, yy, zz), .008, .006, 'Bars', 6, axis=(1, 0, 0))
        wall_quad(m, 'Sign_band_run', WALLS['east'], 1, bd[0] + .1, bd[0] + .45, .0045, 1.7, 2.42, 'StainDecal', uv=[(.1, 0), (.5, 0), (.5, 1), (.1, 1)])
        wall_quad(m, 'Sign_band_run', WALLS['east'], 1, bd[1] - .7, bd[1] - .2, .0045, 2.0, 2.42, 'StainDecal', uv=[(.5, 0), (.95, 0), (.95, 1), (.5, 1)])
    star6(m, (X1 + .055, sg['star'][0], sg['star'][1]), sg['star'][2], .03)
    with m.only(1):   # flaggfeste på fasaden nord for inngangen: brakett, stang og flagg som henger stille
        by, bz = 7.02, 2.72
        m.bx('Flag_bracket_plate', X1, X1 + .012, by - .06, by + .06, bz - .09, bz + .09, 'DarkMetal', xn=False)
        ax = unit((.78, 0, .62))
        m.tube('Flag_bracket_socket', (X1 + .01, by, bz), add((X1 + .01, by, bz), mul(ax, .16)), .024, 'DarkMetal', seg(lod, 8))
        tip = add((X1 + .01, by, bz), mul(ax, 1.75))
        m.tube('Flag_pole', (X1 + .01, by, bz), tip, .014, 'Aluminium', seg(lod, 8))
        m.lathe('Flag_finial', tip, [(0, .014), (.02, .03), (.05, .03), (.07, .0)], 'StarGold', seg(lod, 8), axis=ax, caps=False)
        a0, a1 = add((X1 + .01, by, bz), mul(ax, .55)), add((X1 + .01, by, bz), mul(ax, 1.68))
        nseg = 6
        for k in range(nseg):   # duken henger i myke folder under stanga
            ta, tb_ = k / nseg, (k + 1) / nseg
            pa = add(a0, mul((a1[0] - a0[0], 0, a1[2] - a0[2]), ta))
            pb = add(a0, mul((a1[0] - a0[0], 0, a1[2] - a0[2]), tb_))
            wa, wb = .05 * math.sin(k * 1.9), .05 * math.sin((k + 1) * 1.9)
            da, db = .72 - .25 * ta, .72 - .25 * tb_
            m.quad('Flag_cloth', [(pa[0] - .04, by + wa, pa[2] - da), (pb[0] - .04, by + wb, pb[2] - db), pb, pa], 'FlagCloth',
                   [(ta, 0), (tb_, 0), (tb_, 1), (ta, 1)], two=True)
    # takavløp gjennom parapeten mot bakgården: samlekasse, nedløp til bakken, sprutstein, rennemerker
    with m.only(1):
        ww = WALLS['west']
        for y in (-7.2, 4.4):
            x = X0
            m.bx('Scupper', x - .1, x + .02, y - .1, y + .1, P.ROOF_TOP, P.ROOF_TOP + .12, 'Galvanized')
            top = [(x - .2, y - .16, 3.40), (x - .005, y - .16, 3.40), (x - .005, y + .16, 3.40), (x - .2, y + .16, 3.40)]
            bot = [(x - .12, y - .06, 3.10), (x - .02, y - .06, 3.10), (x - .02, y + .06, 3.10), (x - .12, y + .06, 3.10)]
            m.hull('Conductor_head', top, bot, 'Galvanized')
            m.bx('Downspout', x - .10, x - .02, y - .04, y + .04, .30, 3.10, 'Galvanized', zn=False, zp=False)
            m.bx('Downspout_shoe', x - .30, x - .02, y - .04, y + .04, .21, .30, 'Galvanized')
            for z in (.8, 1.7, 2.6):
                m.bx('Downspout_strap', x - .105, x, y - .06, y + .06, z, z + .03, 'DarkMetal', xp=False)
            m.bx('Splash_block', x - .75, x - .14, y - .16, y + .16, P.GROUND - .03, .05, 'Concrete', zn=False)
            wall_quad(m, 'Scupper_stain', ww, -1, y - .3, y + .3, .004, 1.9, 3.1, 'StainDecal')
        # strøminntak og måler på sørveggen, rør til utelampa ved bakdøra, jordledning, telefonboks
        sy = Y0
        m.tube('Service_mast', (-13.0, sy - .09, 1.5), (-13.0, sy - .09, 4.7), .03, 'Galvanized', seg(lod, 8))
        m.lathe('Service_weatherhead', (-13.0, sy - .09, 4.7), [(0, .035), (.06, .06), (.12, .035)], 'Galvanized', seg(lod, 8))
        for z in (2.0, 3.0, 3.8):
            m.bx('Service_strap', -13.05, -12.95, sy - .125, sy, z, z + .03, 'DarkMetal', yp=False)
        m.bx('Meter_box', -13.18, -12.82, sy - .14, sy, 1.15, 1.65, 'Galvanized', yp=False)
        m.lathe('Meter_glass', (-13.0, sy - .14, 1.42), [(0, .09), (.07, .09), (.09, .06)], 'Glass', seg(lod, 10), axis=(0, -1, 0))
        m.bx('Breaker_box', -12.72, -12.38, sy - .10, sy, 1.20, 1.70, 'CoolerPaint', yp=False)
        m.tube('Ground_wire', (-13.25, sy - .03, 1.2), (-13.25, sy - .03, -.3), .006, 'Copper', 5, caps=False)
        m.tube('EMT', (-12.55, sy - .02, 1.70), (-12.55, sy - .02, 2.95), .011, 'Galvanized', 5, caps=False)
        m.tube('EMT', (-12.55, sy - .02, 2.95), (-12.55, sy + .01, 3.0), .011, 'Galvanized', 5, caps=False)
        for zz in (2.0, 2.7):
            m.bx('EMT_strap', -12.57, -12.53, sy - .035, sy, zz, zz + .03, 'Galvanized', yp=False)
        m.bx('Phone_box', -9.3, -9.08, sy - .07, sy, 1.9, 2.2, 'CoolerPaint', yp=False)
        m.tube('Phone_drop', (-9.19, sy - .06, 2.2), (-9.19, sy - .06, 3.9), .006, 'Bakelite', 4, caps=False)
        wall_quad(m, 'Meter_stain', WALLS['south'], -1, -13.2, -12.4, .004, .3, 1.15, 'StainDecal')
        # veggmontert klimaanlegg for dispatch (radioutstyret) på sørveggen med konsoller og dryppspor
        m.bx('Wall_AC', -7.25, -6.55, sy - .38, sy, 2.25, 2.65, 'CoolerPaint', yp=False)
        m.bx('Wall_AC_grille', -7.20, -6.60, sy - .39, sy - .38, 2.30, 2.60, 'DarkMetal', yp=False)
        for xx in (-7.19, -6.63):
            m.prism('Wall_AC_bracket', [(sy - .36, 2.25), (sy, 2.25), (sy, 1.95)], xx, xx + .02, 'DarkMetal', 'x')
        wall_quad(m, 'AC_stain', WALLS['south'], -1, -7.1, -6.7, .004, 1.05, 2.25, 'StainDecal')
        m.bx('Wall_AC_inside', -7.25, -6.55, sy + O, sy + O + .10, 2.25, 2.65, 'CreamEnamel', yn=False)
        m.bx('Wall_AC_inside_grille', -7.21, -6.80, sy + O + .10, sy + O + .106, 2.29, 2.61, 'DarkMetal', yn=False)
        with m.only(0):
            for k in range(9):
                zz = 2.305 + k * .034
                m.bx('Wall_AC_inside_slat', -7.20, -6.81, sy + O + .106, sy + O + .112, zz, zz + .014, 'CreamEnamel', yn=False)
            for k in range(2):
                m.lathe('Wall_AC_knob', (-6.70, sy + O + .10, 2.38 + k * .12), [(0, .018), (.016, .016), (.02, .008)], 'Bakelite', 8, axis=(0, 1, 0))
        # hageslange-kran på nordveggen, ringeklokke, postsprekk og åpningstider ved inngangen
        m.tube('Hose_bib', (-5.2, Y1, .45), (-5.2, Y1 + .09, .45), .012, 'Brass', 6)
        m.lathe('Hose_bib_wheel', (-5.2, Y1 + .06, .47), [(0, .03), (.01, .03)], 'LabelRed', 8)
        wall_quad(m, 'Bib_stain', WALLS['north'], 1, -5.35, -5.05, .004, .0, .42, 'StainDecal')
        # gassmåler på nordveggen: stigerør fra bakken, regulator, måler og rør inn i veggen
        gx, gy = -7.2, Y1
        m.tube('Gas_riser', (gx - .2, gy + .09, -.3), (gx - .2, gy + .09, .62), .017, 'Galvanized', 6, caps=False)
        m.tube('Gas_pipe', (gx - .2, gy + .09, .62), (gx - .04, gy + .09, .62), .017, 'Galvanized', 6, caps=False)
        m.lathe('Gas_regulator', (gx - .2, gy + .09, .46), [(0, .02), (.02, .06), (.05, .06), (.07, .02)], 'Galvanized', 8)
        m.bx('Gas_meter', gx - .06, gx + .22, gy + .03, gy + .21, .40, .72, 'CoolerPaint')
        m.bx('Gas_meter_dial', gx, gx + .16, gy + .21, gy + .214, .56, .68, 'Ivory', yn=False)
        m.tube('Gas_pipe', (gx + .16, gy + .09, .72), (gx + .16, gy + .09, 1.0), .017, 'Galvanized', 6, caps=False)
        m.tube('Gas_pipe', (gx + .16, gy + .09, 1.0), (gx + .16, gy, 1.0), .017, 'Galvanized', 6, caps=False)
        wall_quad(m, 'Gas_stain', WALLS['north'], 1, gx - .1, gx + .3, .004, .22, .42, 'StainDecal', uv=[(.6, 0), (.9, 0), (.9, 1), (.6, 1)])
        # baldakinens malte forkant og dørmatte på repos
        m.bx('Canopy_fascia', X1 + pc['out'], X1 + pc['out'] + .02, cy0, cy1, pc['canopy_z0'] - .03, pc['canopy_z1'], 'SignBand', xn=False)
        m.bx('Canopy_fascia_stripe', X1 + pc['out'] + .02, X1 + pc['out'] + .023, cy0 + .05, cy1 - .05, pc['canopy_z0'] + .02, pc['canopy_z0'] + .04, 'SignLetter', xn=False)
        m.bx('Stoop_mat', .22, 1.02, 3.78, 5.02, 0, .014, 'Rubber', zn=False)
        px = X1 + pc['depth']
        m.bx('Bell_plate', px, px + .012, pc['y0'] + .14, pc['y0'] + .24, 1.28, 1.42, 'Brass', xn=False)
        m.cyl('Bell_button', (px + .012, pc['y0'] + .19, 1.35), .014, .012, 'Bakelite', 8, axis=(1, 0, 0))
        m.bx('Hours_card', X1, X1 + .006, 3.62 - .24, 3.62 - .02, 1.42, 1.72, 'Paper', xn=False)
        m.bx('Night_box', X1, X1 + .10, 5.24, 5.52, 1.05, 1.32, 'ExitPaint', xn=False)
        m.bx('Night_box_slot', X1 + .10, X1 + .104, 5.28, 5.48, 1.22, 1.25, 'Bakelite', xn=False)
        for name_, wn, e_, u_ in (('E2', 'west', -1, -.6), ('E3', 'north', 1, -12.0)):
            wall_quad(m, 'Lamp_stain', WALLS[wn], e_, u_ - .2, u_ + .2, .004, 2.28, 2.5, 'StainDecal')
    # tak: fordampningskjøler på karm med kanal ned i taket, lufterør, takluke, antenne for sambandet
    z = P.ROOF_TOP
    m.bx('Cooler_curb', -6.05, -4.75, -1.25, .05, z, z + .22, 'Galvanized', zn=False)
    m.bx('Evaporative_cooler', -5.95, -4.85, -1.15, -.05, z + .22, z + 1.12, 'CoolerPaint', zn=False)
    with m.only(1):
        for (x0, x1, y0, y1) in ((-5.96, -5.95, -1.05, -.15), (-4.85, -4.84, -1.05, -.15), (-5.85, -4.95, -1.16, -1.15), (-5.85, -4.95, -.05, -.04)):
            m.bx('Cooler_pad_frame', x0 - .01, x1 + .01, y0, y1, z + .30, z + 1.04, 'DarkMetal')
            with m.only(0):   # lameller foran fordampningsputene
                for k in range(9):
                    zz = z + .33 + k * .078
                    if x1 - x0 < .05:
                        s = -1 if x0 < -5.4 else 1
                        m.bx('Cooler_louvre', min(x0, x0 + s * .03) - .012, max(x1, x1 + s * .03) + .012, y0 + .02, y1 - .02, zz, zz + .03, 'CoolerPaint')
                    else:
                        s = -1 if y0 < -.6 else 1
                        m.bx('Cooler_louvre', x0 + .02, x1 - .02, min(y0, y0 + s * .03) - .012, max(y1, y1 + s * .03) + .012, zz, zz + .03, 'CoolerPaint')
        # blikkanal fra kjøleren ned gjennom taket (mot korridoren), med mansjett
        m.bx('Cooler_duct', -5.75, -5.05, -.05, .55, z + .45, z + .95, 'Galvanized', yn=False)
        m.bx('Cooler_duct_drop', -5.75, -5.05, .15, .55, z + .10, z + .45, 'Galvanized', zp=False)
        m.bx('Cooler_duct_flashing', -5.85, -4.95, .05, .65, z, z + .10, 'Galvanized', zn=False)
        m.bx('Cooler_float_box', -4.84, -4.72, -.9, -.7, z + .32, z + .46, 'Galvanized')
        rp = random.Random(1986)
        for k in range(16):   # bekede skjøter og lapper i takpappen
            if k % 2:
                x0 = rp.uniform(X0 + .6, X1 - 4.5)
                y0 = Y0 + .9 + (k // 2) * 1.9 + rp.uniform(-.2, .2)
                m.quad('Roof_tar_seam', [(x0, y0, z + .002), (x0 + rp.uniform(2.5, 4.0), y0, z + .002), (x0 + rp.uniform(2.5, 4.0), y0 + rp.uniform(.10, .2), z + .002), (x0, y0 + .12, z + .002)], 'RoofPatch')
            else:
                x0, y0 = rp.uniform(X0 + .8, X1 - 1.8), rp.uniform(Y0 + .8, Y1 - 1.8)
                wd, dp = rp.uniform(.4, 1.1), rp.uniform(.3, .9)
                m.quad('Roof_tar_patch', [(x0, y0, z + .0025), (x0 + wd, y0 + rp.uniform(-.05, .05), z + .0025), (x0 + wd + rp.uniform(-.1, .1), y0 + dp, z + .0025), (x0 + rp.uniform(-.05, .05), y0 + dp, z + .0025)], 'RoofPatch')
        for (vx, vy) in ((-14.9, -7.4), (-1.9, 1.0), (-12.0, 4.5), (-9.6, -5.0)):
            m.quad('Roof_vent_mastic', [(vx - .22, vy - .2, z + .003), (vx + .2, vy - .22, z + .003), (vx + .23, vy + .2, z + .003), (vx - .2, vy + .23, z + .003)], 'RoofPatch')
        m.tube('Cooler_water_line', (-6.0, -.1, z + .3), (-6.0, 3.2, z + .05), .012, 'Copper', 6, caps=False)
        for x, y, h, r in ((-14.9, -7.4, .55, .06), (-1.9, 1.0, .7, .05), (-12.0, 4.5, .5, .09), (-9.6, -5.0, .45, .09)):
            m.lathe('Roof_vent', (x, y, z), [(0, r + .05), (.03, r), (h, r), (h + .02, r + .07), (h + .09, r + .07)], 'Galvanized', seg(lod, 10))
        m.bx('Roof_hatch', -14.6, -13.8, -.9, -.1, z, z + .28, 'Galvanized', zn=False)
        m.bx('Roof_hatch_lid', -14.64, -13.76, -.94, -.06, z + .28, z + .32, 'DarkMetal')
        # sambandsantenne over dispatch: rørmast med jordplan (fire radialer), pisk, barduner og koaks ned gjennom taket
        ax_, ay_ = -7.0, -6.6
        m.bx('Antenna_base', ax_ - .12, ax_ + .12, ay_ - .12, ay_ + .12, z, z + .05, 'Galvanized', zn=False)
        m.tube('Antenna_mast', (ax_, ay_, z), (ax_, ay_, z + 4.2), .03, 'Galvanized', seg(lod, 8))
        m.tube('Antenna_whip', (ax_, ay_, z + 4.2), (ax_, ay_, z + 6.4), .008, 'Aluminium', 5)
        for k in range(4):
            a = math.pi / 4 + k * math.pi / 2
            m.tube('Antenna_radial', (ax_, ay_, z + 4.15), (ax_ + 1.1 * math.cos(a), ay_ + 1.1 * math.sin(a), z + 3.55), .006, 'Aluminium', 5, caps=False)
        for k in range(3):
            a = .5 + k * 2.094
            gx, gy = ax_ + 1.5 * math.cos(a), ay_ + 1.5 * math.sin(a)
            m.tube('Antenna_stay', (ax_, ay_, z + 2.9), (gx, gy, z + .06), .004, 'DarkMetal', 4, caps=False)
            m.bx('Guy_anchor_plate', gx - .08, gx + .08, gy - .08, gy + .08, z, z + .012, 'Galvanized', zn=False)
            m.torus('Guy_anchor_eye', (gx, gy, z + .04), .025, .006, 'Galvanized', 8, 4, axis=(math.cos(a + 1.57), math.sin(a + 1.57), 0))
            m.quad('Guy_anchor_mastic', [(gx - .16, gy - .15, z + .003), (gx + .15, gy - .16, z + .003), (gx + .16, gy + .15, z + .003), (gx - .15, gy + .16, z + .003)], 'RoofPatch')
        m.tube('Antenna_coax', (ax_ + .04, ay_, z + 4.1), (ax_ + .04, ay_, z + .25), .008, 'Bakelite', 4, caps=False)
        m.lathe('Coax_boot', (ax_ + .3, ay_, z), [(0, .07), (.12, .03), (.2, .03)], 'Galvanized', seg(lod, 8))
        m.tube('Antenna_coax', (ax_ + .04, ay_, z + .25), (ax_ + .3, ay_, z + .2), .008, 'Bakelite', 4, caps=False)
        # mindre VHF-antenne (yagi mot Mesa) på samme mast
        m.tube('Yagi_boom', (ax_ - .5, ay_, z + 3.2), (ax_ + .9, ay_, z + 3.2), .012, 'Aluminium', 5)
        for k in range(5):
            xx = ax_ - .45 + k * .32
            hl = .5 - k * .045
            m.tube('Yagi_element', (xx, ay_ - hl, z + 3.2), (xx, ay_ + hl, z + 3.2), .006, 'Aluminium', 4, caps=False)
    return m


def build_structure(lod=0):
    m = Mesh('SM_TR_Sheriff_Structure', lod)
    for w in INN:
        wall(m, w, 0.0, P.CEIL, 'Plaster', 'Plaster', 'Plaster', cap_lo=False, cap_hi='Plaster' if w['name'] in ('wc_n',) else False, ucx=(lod == 0), tag='Inner_wall')
    side = dict(xn=False, xp=False, yn=False, yp=False)
    rng = random.Random(47)
    for room in ALL_ROOMS:
        r = P.room_inner(room)
        for bx_ in room_boxes(room):
            m.bx('Floor_' + room, *bx_, -.12, 0, FLOOR_MAT[room], zn=False, **side)
            m.bx('Ceiling_' + room, *bx_, P.HUNG, P.HUNG + .03, 'CeilingTile', **side)
            with m.only(0):   # synlige T-profiler: hovedbærere hver 0,6 m, tverrprofiler hver 1,2 m
                x = r[0] + .6
                while x < bx_[1] - .05:
                    if x > bx_[0] + .05:
                        m.bx('Ceiling_tee', x - .012, x + .012, bx_[2], bx_[3], P.HUNG - .007, P.HUNG, 'FixtureWhite', zp=False, yn=False, yp=False)
                    x += .6
                y = r[2] + 1.2
                while y < bx_[3] - .05:
                    if y > bx_[2] + .05:
                        m.bx('Ceiling_tee', bx_[0], bx_[1], y - .012, y + .012, P.HUNG - .0065, P.HUNG, 'FixtureWhite', zp=False, xn=False, xp=False)
                    y += 1.2
            with m.only(1):   # kantlist rundt himlingen
                for x0, x1, y0, y1 in ((bx_[0], bx_[1], bx_[2], bx_[2] + .02), (bx_[0], bx_[1], bx_[3] - .02, bx_[3]), (bx_[0], bx_[0] + .02, bx_[2], bx_[3]), (bx_[1] - .02, bx_[1], bx_[2], bx_[3])):
                    m.bx('Ceiling_wall_angle', x0, x1, y0, y1, P.HUNG - .02, P.HUNG, 'FixtureWhite', zp=False)
        # flekkete plater (vannskader) og én manglende plate i arkivet
        if room != 'wc':
            used = {troffer_rect(l) for l in P.LIGHTS if l['kind'] == 'troffer' and l['room'] == room} | {cell_of(room, *q) for r_, q in DIFFUSERS if r_ == room}
            with m.only(1):
                for k in range({'records': 5, 'corridor': 6, 'office': 3}.get(room, 4)):
                    c = cell_of(room, rng.uniform(r[0] + .7, r[1] - .7), rng.uniform(r[2] + .7, r[3] - .7))
                    if c in used or (room == 'office' and c[0] < WC_E + .1 and c[2] < WC_N + .1):
                        continue
                    used.add(c)
                    zz = P.HUNG - .0012
                    if room == 'records' and k == 0:
                        m.quad('Ceiling_missing_tile', [(c[0] + .012, c[2] + .012, zz), (c[0] + .012, c[3] - .012, zz), (c[1] - .012, c[3] - .012, zz), (c[1] - .012, c[2] + .012, zz)], 'Bakelite')
                    elif k % 2:   # gulnet plate som henger litt ned på midten
                        cx_, cy_ = (c[0] + c[1]) / 2 + rng.uniform(-.1, .1), (c[2] + c[3]) / 2 + rng.uniform(-.2, .2)
                        q = [(c[0] + .012, c[2] + .012, zz), (c[1] - .012, c[2] + .012, zz), (c[1] - .012, c[3] - .012, zz), (c[0] + .012, c[3] - .012, zz)]
                        for i in range(4):
                            m.quad('Ceiling_sagging_tile', [q[(i + 1) % 4], q[i], (cx_, cy_, zz - rng.uniform(.008, .018))], 'TileYellowed')
                    else:     # vannskjold: ulik størrelse og plass i plata
                        sx, sy = rng.uniform(.3, .56), rng.uniform(.35, 1.1)
                        ox, oy = c[0] + .015 + rng.uniform(0, .57 - sx), c[2] + .015 + rng.uniform(0, 1.17 - sy)
                        m.quad('Ceiling_stain', [(ox, oy, zz), (ox, oy + sy, zz), (ox + sx, oy + sy, zz), (ox + sx, oy, zz)], 'CeilingStain', [(0, 0), (0, 1), (1, 1), (1, 0)])
    # tilluftsrister fra fordampningskjøleren: én lamellrist i himlingen per rom (to i korridoren)
    with m.only(1):
        for room, (px, py) in DIFFUSERS:
            if True:
                c = cell_of(room, px, py)
                x0, x1, y0, y1 = c[0] + .012, c[1] - .012, c[2] + .012, c[2] + .588
                zz = P.HUNG
                for a0, a1, b0, b1 in ((x0, x1, y0, y0 + .04), (x0, x1, y1 - .04, y1), (x0, x0 + .04, y0 + .04, y1 - .04), (x1 - .04, x1, y0 + .04, y1 - .04)):
                    m.bx('Diffuser_frame', a0, a1, b0, b1, zz - .014, zz, 'FixtureWhite', zp=False)
                m.quad('Diffuser_core', [(x0 + .04, y0 + .04, zz - .002), (x0 + .04, y1 - .04, zz - .002), (x1 - .04, y1 - .04, zz - .002), (x1 - .04, y0 + .04, zz - .002)], 'DarkMetal')
                with m.only(0):
                    for k in range(7):
                        yy = y0 + .06 + k * .068
                        m.bx('Diffuser_slat', x0 + .04, x1 - .04, yy, yy + .03, zz - .012, zz - .006, 'FixtureWhite', xn=False, xp=False)
    for d in P.DOORS:
        t = d['thick'] / 2
        if d['along'] == 'x':
            m.bx('Floor_door', d['lo'] - P.JAMB, d['hi'] + P.JAMB, d['at'] - t, d['at'] + t, -.12, 0, 'FloorConcrete', zn=False, **side)
        else:
            m.bx('Floor_door', d['at'] - t, d['at'] + t, d['lo'] - P.JAMB, d['hi'] + P.JAMB, -.12, 0, 'FloorConcrete', zn=False, **side)
        if d['id'] not in P.EXITS:
            door_frame(m, d, 'DarkWood', 'DarkWood')
    # slitemerker på gulvet innenfor dørene og foran skranken
    with m.only(1):
        for d in P.DOORS:
            for s in (-1, 1):
                n0 = d['at'] + s * (d['thick'] / 2 + .05)
                n1 = n0 + s * 1.0
                a, b = d['lo'] + .05, d['hi'] - .05
                lo_n, hi_n = min(n0, n1), max(n0, n1)
                if (d['id'] == 'E1' and s > 0) or (d['id'] == 'E2' and s < 0) or (d['id'] == 'E3' and s > 0):
                    continue
                a, b = a + rng.uniform(-.15, .1), b + rng.uniform(-.1, .15)
                if s > 0:
                    hi_n = lo_n + rng.uniform(.55, 1.3)
                else:
                    lo_n = hi_n - rng.uniform(.55, 1.3)
                ua = rng.uniform(0, .25)
                ps = [(a, lo_n, .0015), (b, lo_n, .0015), (b, hi_n, .0015), (a, hi_n, .0015)] if d['along'] == 'x' else [(lo_n, a, .0015), (hi_n, a, .0015), (hi_n, b, .0015), (lo_n, b, .0015)]
                m.quad('Floor_scuff', ps, 'Scuff', [(ua, ua), (ua + .75, ua), (ua + .75, ua + .75), (ua, ua + .75)])
        # gangspor i gulvbelegget langs rutene (langt, mykt bånd)
        for x0, x1, y0, y1, along in ((-15.3, -10.2, -1.25, .05, 'x'), (-10.6, -5.2, -1.15, -.05, 'x'), (-5.6, -3.3, -1.3, .1, 'x'), (-4.55, -3.45, -2.4, 1.3, 'y'), (-12.55, -11.45, -2.4, 1.3, 'y'),
                                      (-2.75, -.45, 3.75, 5.05, 'x'), (-3.6, -2.4, 1.9, 3.9, 'y'), (-7.7, -3.7, 3.6, 4.9, 'x'), (-4.6, -3.5, -5.6, -2.8, 'y'), (-7.7, -4.4, -6.6, -5.9, 'x'),
                                      (-12.5, -11.5, -4.4, -2.8, 'y'), (-12.6, -11.4, 1.6, 6.9, 'y'), (-11.4, -8.2, 3.8, 5.0, 'x')):
            zt = .0011
            if along == 'x':
                m.quad('Floor_traffic', [(x0, y1, zt), (x0, y0, zt), (x1, y0, zt), (x1, y1, zt)], 'Traffic', [(0, 0), (1, 0), (1, 1), (0, 1)])
            else:
                m.quad('Floor_traffic', [(x0, y0, zt), (x1, y0, zt), (x1, y1, zt), (x0, y1, zt)], 'Traffic', [(0, 0), (1, 0), (1, 1), (0, 1)])
        m.quad('Floor_scuff', [(-2.65, 4.4, .0015), (-1.5, 4.4, .0015), (-1.5, 6.0, .0015), (-2.65, 6.0, .0015)], 'Scuff', [(0, 0), (1, 0), (1, 1), (0, 1)])
        m.quad('Floor_scuff', [(-3.6, -7.4, .0015), (-1.9, -7.4, .0015), (-1.9, -6.4, .0015), (-3.6, -6.4, .0015)], 'Scuff', [(0, 0), (1, 0), (1, 1), (0, 1)])

    # kledning og listverk per rom
    def lining(room, z0, z1, t, mat, tag, grooves=None, top=None):
        for w0, s, lo, hi in room_faces(room):
            w = dict(w0, openings=[(o[0] - .085, o[1] + .085, 0 if o[2] == 0 else o[2] - .12, o[3] + .085, o[4]) for o in w0['openings']])
            panels(m, w, s, lo, hi, z0, z1, t, mat, tag, top=top)
            if grooves:   # 4 x 8-plater: skjøt hver 1,22 m og V-spor hver 20,3 cm
                with m.only(0):
                    u = max(lo, w['lo']) + grooves
                    k = 1
                    while u < min(hi, w['hi']) - .05:
                        wd = .008 if k % 6 == 0 else .004
                        panels(m, w, s, u - wd / 2, u + wd / 2, z0 + .002, z1 - .002, t + .0012, 'PanelGroove', 'Panel_groove')
                        u += grooves
                        k += 1

    def skirting(room, h=.10, t=.016, mat='DarkWood'):
        with m.only(1):
            for w0, s, lo, hi in room_faces(room):
                w = dict(w0, openings=[(o[0] - .09, o[1] + .09, o[2], o[3], o[4]) for o in w0['openings'] if o[2] == 0])
                panels(m, w, s, lo, hi, 0.0, h, t, mat, 'Skirting')
                with m.only(0):
                    panels(m, w, s, lo, hi, 0.0, .018, t + .010, mat, 'Skirting_shoe')

    for room in ALL_ROOMS:
        if room != 'wc':
            skirting(room, .14 if room == 'office' else .10)
    lining('reception', .10, 1.00, .018, 'WoodPanel', 'Wainscot', grooves=.203)
    lining('reception', 1.00, 1.06, .034, 'DarkWood', 'Chair_rail')
    lining('office', .14, 2.30, .018, 'WoodPanel', 'Wood_panelling', grooves=.203)
    lining('office', 2.30, 2.36, .034, 'DarkWood', 'Picture_rail')
    for room in ('corridor', 'dispatch'):
        lining(room, .10, 1.12, .004, 'PlasterDado', 'Dado_paint')
        lining(room, 1.12, 1.17, .022, 'DarkWood', 'Chair_rail')
    lining('records', .10, P.HUNG, .003, 'BlockPaint', 'Painted_block')
    lining('wc', .0, 1.50, .012, 'WallTile', 'Wall_tile')
    lining('wc', 1.50, 1.53, .02, 'Ivory', 'Tile_cap')
    # luka mellom dispatch og korridoren: trekarm, hylle på begge sider, skyveglass
    g = P.HATCH
    w = WALLS[g['wall']]
    tt = P.INNER / 2 + .012
    wbx(m, 'Hatch_frame', w, g['lo'], g['lo'] + .04, w['at'] - tt, w['at'] + tt, g['sill'], g['head'], 'DarkWood')
    wbx(m, 'Hatch_frame', w, g['hi'] - .04, g['hi'], w['at'] - tt, w['at'] + tt, g['sill'], g['head'], 'DarkWood')
    wbx(m, 'Hatch_frame', w, g['lo'] + .04, g['hi'] - .04, w['at'] - tt, w['at'] + tt, g['head'] - .04, g['head'], 'DarkWood')
    wbx(m, 'Hatch_sill', w, g['lo'] - .05, g['hi'] + .05, w['at'] - tt - .16, w['at'] + tt + .10, g['sill'] - .035, g['sill'], 'DeskWood')
    with m.only(1):
        for s in (-1, 1):
            f = w['at'] + s * tt
            wbx(m, 'Hatch_casing', w, g['lo'] - .07, g['hi'] + .07, f, f + s * .014, g['head'], g['head'] + .075, 'DarkWood')
            for u0, u1 in ((g['lo'] - .07, g['lo']), (g['hi'], g['hi'] + .07)):
                wbx(m, 'Hatch_casing', w, u0, u1, f, f + s * .014, g['sill'], g['head'], 'DarkWood')
        mid = (g['lo'] + g['hi']) / 2
        for u, n_ in ((mid - .02, -.012), (mid + .02, .012)):
            wbx(m, 'Hatch_sash_stile', w, u - .015, u + .015, w['at'] + n_ - .008, w['at'] + n_ + .008, g['sill'], g['head'] - .04, 'DarkWood')
        wbx(m, 'Hatch_track', w, g['lo'] + .04, g['hi'] - .04, w['at'] - .025, w['at'] + .025, g['sill'], g['sill'] + .012, 'Metal')
    return m


def build_glass(lod=0):
    gl = Mesh('SM_TR_Sheriff_Glass', lod)
    dummy = Mesh('dummy', 2)
    dummy.keep = -1
    for n, side, a, b, s, h, room, barred, blind in P.WINDOWS:
        window(dummy, gl, n, side, a, b, s, h, barred)
    g = P.HATCH
    w = WALLS[g['wall']]
    mid = (g['lo'] + g['hi']) / 2
    for a, b, n_ in ((g['lo'] + .04, mid, -.012), (mid - .30, g['hi'] - .34, .012)):   # ytre rute skjøvet 30 cm opp: luka står på gløtt
        y = w['at'] + n_
        gl.quad('Hatch_pane', [(a, y, g['sill'] + .012), (b, y, g['sill'] + .012), (b, y, g['head'] - .04), (a, y, g['head'] - .04)], 'Glass', [(0, 0), (1, 0), (1, 1), (0, 1)], two=True)
    return gl


def leaf_mesh(kind, width, sside, lod=0, lite=False, closer=False, seed=0, latch=False):
    """Dørblad i lokal ramme: hengselaksen i origo, bladet langs +X, lukket. sside = +1 når bladet slår mot lokal +Y."""
    m = Mesh('leaf', lod)
    rs = random.Random(seed * 7 + 3)

    def scuffs(yf, s, z_lo, x0_, x1_):
        # slitasje: ett merke lavt (spark/vogner) og ett ved skyveplata, ulik størrelse og plass per dør
        for (xa, xb, za, zb) in ((x0_ + rs.uniform(.05, .3), x1_ - rs.uniform(.05, .35), z_lo, z_lo + rs.uniform(.25, .6)),
                                 (x1_ - rs.uniform(.30, .42), x1_ - .02, rs.uniform(.92, 1.0), rs.uniform(1.25, 1.42))):
            ua = rs.uniform(0, .3)
            m.quad('Door_scuff', [(xa, yf + s * .0036, za), (xb, yf + s * .0036, za), (xb, yf + s * .0036, zb), (xa, yf + s * .0036, zb)][::-s],
                   'Scuff', [(ua, ua), (ua + .7, ua), (ua + .7, ua + .7), (ua, ua + .7)])
    t = {'entry': .048, 'flush': .045, 'exit': .045, 'wc': .04}[kind]
    x0, x1, z0, z1 = .003, width - .003, P.THRESH + .004, P.DOOR_H - .004
    y0, y1 = -t / 2, t / 2
    if kind == 'entry':   # tredør med ramtre, tre fyllinger nede og ni ruter oppe
        st = .105
        m.bx('Entry_stile', x0, x0 + st, y0, y1, z0, z1, 'EntryWood')
        m.bx('Entry_stile', x1 - st, x1, y0, y1, z0, z1, 'EntryWood')
        for a, b in ((z0, z0 + .24), (.98, 1.10), (z1 - .13, z1)):
            m.bx('Entry_rail', x0 + st, x1 - st, y0, y1, a, b, 'EntryWood', xn=False, xp=False)
        m.bx('Entry_panel', x0 + st, x1 - st, -.010, .010, z0 + .24, .98, 'EntryWood', xn=False, xp=False, zn=False, zp=False)
        with m.only(1):
            for s in (-1, 1):   # opphøyd fylling med profil
                yf = s * .010
                m.bx('Entry_panel_field', x0 + st + .05, x1 - st - .05, min(yf, yf + s * .009), max(yf, yf + s * .009), z0 + .30, .92, 'EntryWood')
            for z in (1.10 + (z1 - .13 - 1.10) / 3, 1.10 + 2 * (z1 - .13 - 1.10) / 3):
                m.bx('Entry_muntin', x0 + st, x1 - st, -.013, .013, z - .012, z + .012, 'EntryWood', xn=False, xp=False)
        m.quad('Entry_glass', [(x0 + st, 0, 1.10), (x1 - st, 0, 1.10), (x1 - st, 0, z1 - .13), (x0 + st, 0, z1 - .13)], 'Glass', [(0, 0), (1, 0), (1, 1), (0, 1)], two=True)
        with m.only(1):
            for s in (-1, 1):
                yf = s * t / 2
                m.bx('Kick_plate', x0 + .02, x1 - .02, min(yf, yf + s * .003), max(yf, yf + s * .003), z0 + .015, z0 + .22, 'Brass')
                m.bx('Push_plate', x1 - .095, x1 - .02, min(yf, yf + s * .003), max(yf, yf + s * .003), 1.12, 1.42, 'Brass')
                scuffs(yf, s, z0 + .24, x0 + .1, x1 - .1)
                m.tube('Pull_handle', (x1 - .058, yf + s * .05, 1.0), (x1 - .058, yf + s * .05, 1.32), .011, 'Brass', seg(lod, 8))
                for z in (1.02, 1.30):
                    m.tube('Pull_standoff', (x1 - .058, yf, z), (x1 - .058, yf + s * .05, z), .008, 'Brass', 6, caps=False)
            m.cyl('Lock_cylinder', (x1 - .058, -sside * t / 2, .92), .016, .012, 'Brass', 8, axis=(0, -sside, 0))
    else:
        mat = {'flush': 'DoorWood', 'exit': 'ExitPaint', 'wc': 'DoorWood'}[kind]
        if lite or kind == 'exit':
            xa, xb, za, zb = (x0 + .16, x1 - .16, 1.18, 1.92) if kind == 'flush' else (x1 - .42, x1 - .16, 1.40, 1.86)
            m.bx('Door_slab', x0, xa, y0, y1, z0, z1, mat)
            m.bx('Door_slab', xb, x1, y0, y1, z0, z1, mat)
            m.bx('Door_slab', xa, xb, y0, y1, z0, za, mat, xn=False, xp=False)
            m.bx('Door_slab', xa, xb, y0, y1, zb, z1, mat, xn=False, xp=False)
            m.quad('Door_lite', [(xa, 0, za), (xb, 0, za), (xb, 0, zb), (xa, 0, zb)], 'WireGlass', [(0, 0), (1, 0), (1, 1), (0, 1)], two=True)
            with m.only(1):
                for s in (-1, 1):
                    yf = s * t / 2
                    ya, yb = min(yf, yf + s * .008), max(yf, yf + s * .008)
                    for a, b, c, d in ((xa - .025, xb + .025, za - .025, za), (xa - .025, xb + .025, zb, zb + .025), (xa - .025, xa, za, zb), (xb, xb + .025, za, zb)):
                        m.bx('Door_lite_bead', a, b, ya, yb, c, d, 'DarkWood' if kind == 'flush' else 'DarkMetal')
        else:
            m.bx('Door_slab', x0, x1, y0, y1, z0, z1, mat)
        with m.only(1):
            for s in (-1, 1):
                yf = s * t / 2
                ya, yb = min(yf, yf + s * .003), max(yf, yf + s * .003)
                if kind != 'wc':
                    m.bx('Kick_plate', x0 + .03, x1 - .03, ya, yb, z0 + .02, z0 + .26, 'Metal' if kind == 'exit' else 'Brass')
                    if not (lite and kind == 'flush'):
                        scuffs(yf, s, z0 + .28, x0, x1)
                    else:
                        scuffs(yf, s, z0 + .28, x0, x1 - .0)
                if kind == 'exit':
                    if s == -sside:   # innsiden: panikkbeslag, virker uten nøkkel
                        m.tube('Panic_bar', (x0 + .12, yf + s * .07, 1.02), (x1 - .1, yf + s * .07, 1.02), .016, 'Metal', seg(lod, 8))
                        for x in (x0 + .12, x1 - .1):
                            m.bx('Panic_bracket', x - .03, x + .03, min(yf, yf + s * .075), max(yf, yf + s * .075), .97, 1.07, 'DarkMetal')
                    elif latch:   # arkivdøra (E3): slitt tommellås utenpå, blankslitt plate og riper rundt nøkkelhullet
                        m.bx('Latch_plate', x1 - .105, x1 - .035, min(yf, yf + s * .004), max(yf, yf + s * .004), .92, 1.20, 'Aluminium')
                        m.tube('Latch_grip', (x1 - .07, yf + s * .055, .97), (x1 - .07, yf + s * .055, 1.12), .012, 'Aluminium', seg(lod, 8))
                        for z in (.98, 1.11):
                            m.tube('Latch_standoff', (x1 - .07, yf, z), (x1 - .07, yf + s * .055, z), .008, 'Aluminium', 6, caps=False)
                        m.bx('Latch_thumb', x1 - .085, x1 - .055, min(yf, yf + s * .03), max(yf, yf + s * .03), 1.14, 1.155, 'Aluminium')
                        m.cyl('Lock_cylinder', (x1 - .07, yf, 1.26), .016, .012, 'Brass', 8, axis=(0, s, 0))
                        m.bx('Latch_strike_gouge', x1 - .012, x1, min(yf, yf + s * .005), max(yf, yf + s * .005), .98, 1.16, 'BarRust')
                        m.quad('Latch_wear', [(x1 - .30, yf + s * .0042, .82), (x1 - .0, yf + s * .0042, .82), (x1 - .0, yf + s * .0042, 1.36), (x1 - .30, yf + s * .0042, 1.36)][::-s],
                               'Scuff', [(.2, .2), (.8, .2), (.8, .8), (.2, .8)])
                    else:
                        m.tube('Pull_handle', (x1 - .07, yf + s * .05, .95), (x1 - .07, yf + s * .05, 1.2), .011, 'Metal', seg(lod, 8))
                        for z in (.97, 1.18):
                            m.tube('Pull_standoff', (x1 - .07, yf, z), (x1 - .07, yf + s * .05, z), .008, 'Metal', 6, caps=False)
                        m.cyl('Lock_cylinder', (x1 - .07, yf, 1.3), .016, .012, 'Brass', 8, axis=(0, s, 0))
                else:
                    m.bx('Knob_rose', x1 - .10, x1 - .04, min(yf, yf + s * .005), max(yf, yf + s * .005), .93, 1.10, 'Brass')
                    m.lathe('Door_knob', (x1 - .07, yf, 1.0), [(0, .012), (.03, .012), (.045, .03), (.07, .026)], 'Brass', seg(lod, 10), axis=(0, s, 0))
                    if kind == 'wc':
                        m.bx('WC_plate', x0 + width / 2 - .08, x0 + width / 2 + .08, ya, yb, 1.55, 1.63, 'Ivory')
    with m.only(1):
        ys = sside * (t / 2 + .004)
        for z in (.22, 1.08, 1.94):
            m.cyl('Hinge_knuckle', (0.0, ys, z), .009, .10, 'Metal', 6)
        if closer or kind in ('entry', 'exit'):   # dørlukker øverst på slagsiden
            ys = sside * (t / 2)
            m.bx('Door_closer', x0 + .06, x0 + .30, min(ys, ys + sside * .055), max(ys, ys + sside * .055), z1 - .13, z1 - .05, 'Metal')
            m.tube('Door_closer_arm', (x0 + .2, ys + sside * .06, z1 - .09), (x0 + .5, ys + sside * .03, z1 - .03), .007, 'Metal', 5)
    return m


LITE = ('D1', 'D2', 'D3', 'D4')      # korridordørene har trådglass i øvre halvdel
CLOSER = ('D1', 'D3')


def build_doors(lod=0):
    """Returnerer [(delnavn, Mesh i B med hengsel i origo, hengseldata)]."""
    out = []
    for d in P.DOORS:
        for leaf in d['leaves']:
            h = P.hinge(d, leaf)
            sign = 1 if h['open_yaw'] > h['closed_yaw'] else -1
            local = leaf_mesh(d['kind'], leaf[1], sign, lod, lite=d['id'] in LITE, closer=d['id'] in CLOSER, seed=len(out) + 1, latch=d['id'] == P.CLOSED_ENTRY)
            m = Mesh('SM_TR_Sheriff_Door_' + leaf[0], lod)
            m.merge(local, (0, 0, 0), math.radians(h['closed_yaw']))
            out.append((m.name, m, h))
    return out


def build_fixtures(lod=0):
    """Armaturer og lysende flater. Hvert rom har sin egen glødeplass; nattlyset og utelampene har egne."""
    g = Mesh('SM_TR_Sheriff_Fixtures', lod)
    for l in P.LIGHTS:
        x, y, z = light_at(l)
        k = l['kind']
        glow = glow_slot(l)
        if k == 'troffer':   # innfelt 0,6 x 1,2 m armatur med ramme, prismatisk linse og midtsprosse
            c = troffer_rect(l)
            for x0, x1, y0, y1 in ((c[0], c[1], c[2], c[2] + .035), (c[0], c[1], c[3] - .035, c[3]), (c[0], c[0] + .035, c[2] + .035, c[3] - .035), (c[1] - .035, c[1], c[2] + .035, c[3] - .035)):
                g.bx('Troffer_frame', x0, x1, y0, y1, z - .024, z + .001, 'FixtureWhite', zp=False)
            for x0, x1, y0, y1 in ((c[0] + .035, c[1] - .035, c[2] + .035, c[2] + .05), (c[0] + .035, c[1] - .035, c[3] - .05, c[3] - .035), (c[0] + .035, c[0] + .05, c[2] + .05, c[3] - .05), (c[1] - .05, c[1] - .035, c[2] + .05, c[3] - .05)):
                g.bx('Troffer_lip', x0, x1, y0, y1, z - .018, z - .008, 'FixtureWhite', zp=False)
            g.quad('Troffer_lens', [(c[0] + .05, c[2] + .05, z - .012), (c[0] + .05, c[3] - .05, z - .012), (c[1] - .05, c[3] - .05, z - .012), (c[1] - .05, c[2] + .05, z - .012)], glow)
            with g.only(0):
                g.bx('Troffer_bar', (c[0] + c[1]) / 2 - .008, (c[0] + c[1]) / 2 + .008, c[2] + .035, c[3] - .035, z - .02, z - .013, 'FixtureWhite', zp=False)
        elif k == 'globe':
            g.lathe('Globe_lamp', (x, y, z - .19), [(0, .05), (.03, .09), (.09, .11), (.15, .09), (.19, .045)], glow, seg(lod, 12))
        elif k == 'desk':   # banklampe: messingfot, grønn skjerm
            n = seg(lod, 10)
            zb = z - .39
            g.lathe('Desk_lamp_base', (x, y, zb), [(0, .085), (.02, .085), (.03, .02)], 'Brass', n)
            g.lathe('Desk_lamp_collar', (x, y, zb + .03), [(0, .016), (.05, .012)], 'Brass', 8, caps=False)
            g.tube('Desk_lamp_stem', (x, y, zb + .03), (x, y, z + .03), .011, 'Brass', 8, caps=False)
            for sx in (-1, 1):   # to armer bærer den grønne skjermen
                g.tube('Desk_lamp_arm', (x, y, z + .03), (x + sx * .13, y, z + .035), .007, 'Brass', 6, caps=False)
                g.tube('Desk_lamp_arm', (x + sx * .13, y, z + .035), (x + sx * .13, y, z + .01), .007, 'Brass', 6, caps=False)
            g.prism('Desk_lamp_shade', [(y - .075, z - .045), (y + .075, z - .045), (y + .075, z - .01), (y + .04, z + .025), (y - .04, z + .025), (y - .075, z - .01)], x - .17, x + .17, 'LockerGreen', 'x')
            g.quad('Desk_lamp_glow', [(x - .16, y - .065, z - .0455), (x - .16, y + .065, z - .0455), (x + .16, y + .065, z - .0455), (x + .16, y - .065, z - .0455)], glow)
            with g.only(0):
                g.tube('Desk_lamp_chain', (x + .1, y - .05, z - .045), (x + .1, y - .05, z - .16), .002, 'Brass', 3, caps=False)
        elif k == 'canopy':   # skålarmatur under baldakinen
            n = seg(lod, 12)
            g.lathe('Canopy_lamp_base', (x, y, z + .02), [(0, .08), (.01, .11), (.04, .11)], 'DarkMetal', n)
            g.lathe('Canopy_lamp_glass', (x, y, z - .08), [(0, .025), (.02, .06), (.06, .085), (.10, .085)], glow, n)
        elif k == 'uplight':   # liten kaste-lampe på veggen som lyser opp flagget om natta
            ax = unit((.55, 0, .83))
            g.bx('Uplight_plate', 0, .012, y - .05, y + .05, z - .07, z + .03, 'DarkMetal', xn=False)
            g.tube('Uplight_arm', (.012, y, z - .02), (.12, y, z - .02), .009, 'DarkMetal', 6)
            g.lathe('Uplight_can', (.12, y, z - .03), [(0, .03), (.02, .045), (.12, .055)], 'DarkMetal', seg(lod, 10), axis=ax, caps=False)
            g.lathe('Uplight_lens', add((.12, y, z - .03), mul(ax, .10)), [(0, .05), (.004, .05)], glow, seg(lod, 10), axis=ax)
        elif k == 'bulkhead':
            ax = {'lamp_e2': (-1, 0, 0), 'lamp_e3': (0, 1, 0)}[l['id']]
            c = add((x, y, z), mul(ax, -.14))
            n = seg(lod, 10)
            g.lathe('Door_lamp_base', c, [(0, .095), (.035, .095), (.05, .06)], 'DarkMetal', n, axis=ax)
            g.lathe('Door_lamp_glass', add(c, mul(ax, .05)), [(0, .06), (.05, .065), (.1, .045), (.12, .02)], glow, n, axis=ax)
            with g.only(0):
                for a in range(4):
                    ang = a * math.pi / 2 + .4
                    u = (0, 0, 1)
                    r = (ax[1], -ax[0], 0)
                    o = add(mul(u, .07 * math.sin(ang)), mul(r, .07 * math.cos(ang)))
                    g.tube('Door_lamp_guard', add(add(c, mul(ax, .05)), o), add(add(c, mul(ax, .18)), mul(o, .25)), .004, 'DarkMetal', 4, caps=False)
        elif k == 'gooseneck':   # svanehals over skiltet, festet i gesimsbåndet
            pts = [(0.0, y, z - .22), (.2, y, z + .04), (.42, y, z + .10), (.56, y, z + .02), (.58, y, z - .08)]
            for a, b in zip(pts, pts[1:]):
                g.tube('Sign_lamp_arm', a, b, .013, 'DarkMetal', seg(lod, 8), caps=False)
            g.bx('Sign_lamp_plate', 0, .012, y - .05, y + .05, z - .28, z - .16, 'DarkMetal', xn=False)
            ax = unit((-.45, 0, -1))
            n = seg(lod, 12)
            g.lathe('Sign_lamp_shade', (.58, y, z - .06), [(0, .04), (.05, .06), (.16, .17), (.165, .17)], 'LockerGreen', n, axis=ax, caps=False)
            g.lathe('Sign_lamp_bulb', add((.58, y, z - .06), mul(ax, .06)), [(0, .028), (.05, .045), (.09, .028)], glow, n, axis=ax)
    return g


def build_ground():
    """Ting som står på terrenget (kontraktens ground_props): egne deler med pivot midt i foten ved z 0 og 15 cm fot under.
    Returnerer [(delnavn, bygger(lod), id, (x, y) i B, yaw i grader, sperrerektangel i B, tekster)]."""
    def drum(lod):
        m = Mesh('SM_TR_Sheriff_Ground_Drum', lod)
        n = seg(lod, 14)
        m.lathe('Trash_drum', (0, 0, -.15), [(0, .285), (.17, .285), (.19, .295), (.21, .285), (.45, .285), (.47, .295), (.49, .285), (.74, .285), (.76, .295), (.78, .285), (1.01, .285), (1.03, .295)], 'ExitPaint', n, caps=False)
        m.lathe('Trash_drum_inside', (0, 0, .30), [(.58, .275), (0, .27), (0, .01)], 'DarkMetal', n, caps=False)
        with m.only(1):
            m.lathe('Trash_drum_rust', (0, 0, -.15), [(0, .287), (.2, .287)], 'BarRust', n, caps=False)
            m.quad('Trash_bag', [(-.2, -.15, .86), (.18, -.2, .88), (.22, .16, .84), (-.16, .2, .9)], 'Rubber', two=True)
        return m

    def sign(lod):
        m = Mesh('SM_TR_Sheriff_Ground_Sign', lod)
        m.bx('Sign_post', -.012, .012, -.03, .03, -.15, 2.15, 'Galvanized')
        m.bx('Sign_plate', .012, .016, -.23, .23, 1.50, 2.11, 'Ivory')
        with m.only(1):
            for z in (1.58, 2.03):
                m.cyl('Sign_bolt', (.016, 0, z), .008, .006, 'Bars', 6, axis=(1, 0, 0))
            m.bx('Sign_plate_rim', .016, .0165, -.215, .215, 1.515, 2.095, 'SignBand', xn=False)
            m.bx('Sign_plate_face', .0165, .017, -.20, .20, 1.53, 2.08, 'Ivory', xn=False)
        return m
    texts = [dict(body=b, height=.062, depth=.002, slot='SignPaint', pos=(.018, 0.0, z), normal=(1, 0), max_lod=1) for b, z in (('SHERIFF', 1.93), ('VEHICLES', 1.80), ('ONLY', 1.67))]
    return [('SM_TR_Sheriff_Ground_Drum', drum, 'trash_drum', (-17.05, -3.70), 0.0, (-17.35, -16.75, -4.00, -3.40), None),
            ('SM_TR_Sheriff_Ground_Sign', sign, 'vehicles_sign', (.40, -2.20), 0.0, (.36, .46, -2.45, -1.95), texts)]
