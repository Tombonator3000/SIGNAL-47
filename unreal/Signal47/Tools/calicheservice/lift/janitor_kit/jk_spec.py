"""Gjenstandene i janitor_kit, bygd fra tall (meter). Lokal ramme: x mot høyre sett forfra, -y er forsiden, +y mot veggen, z opp.
build_all() bygger LOD0 og LOD1 og gir {navn: Mesh} for hver. Se README.md for pivot, plassering og bevegelige deler."""
import math
import random
import numpy as np
import jk_core as C
from jk_core import S, mesh, patch, decal, ring, rrect, spline, loft, lathe, tube, cap, quad, box, prism_x

PRE = 'SM_CalicheLift_JK_'
A, B = 'A', 'B'
MARKS = {}        # mål og merker som make_config skriver ut


def D():
    return C.LOD == 0


# =====================================================================================================================
# Sett A: butikken ved trappa
# =====================================================================================================================
EXT_R, EXT_AY = 0.0635, -0.090


def extinguisher():
    m = mesh(PRE + 'Extinguisher', A)
    R = EXT_R
    with m.at(t=(0, EXT_AY, 0)):
        prof = [(0.050, 0.0), (0.0605, 0.002), (R, 0.010), (R, 0.335)]
        for i in range(1, 7):
            a = math.radians(i * 15)
            prof.append((0.024 + (R - 0.024) * math.cos(a), 0.335 + 0.058 * math.sin(a)))
        prof.append((0.024, 0.405))
        vs = lathe(m, 'ext.body', prof, 32, 'red_enamel', su=1.5, sv=1.5, wear=0.3, low=(0.05, 0.6), scuff=0.5, rub=[(0.108, 0.136, 0.55), (0.068, 0.090, 0.4)],
                   bands=[(0.0192, 0.004, -0.0004)])
        W = C.PATCH['ext.body']['w']
        vz = lambda z: float(vs[2]) + (z - 0.010)
        decal('ext.body', 'ext_label', (W / 2 - 0.076, vz(0.140), W / 2 + 0.076, vz(0.330)))
        decal('ext.body', 'ext_sticker', (W / 2 + 0.086, vz(0.235), W / 2 + 0.130, vz(0.288)))
        cap(m, 'ext.bot', ring(0.050, 0.0, S(32))[::-1], 'red_enamel', su=0.5, sv=0.5, wear=0.9)
        lathe(m, 'ext.collar', [(0.027, 0.405), (0.027, 0.413), (0.021, 0.417), (0.021, 0.433)], 14, 'brass', wear=0.4)
        with m.at(t=(0, 0, 0.448)):
            box(m, 'ext.valve', (0.036, 0.050, 0.030), 'brass', bevel=0.003, wear=0.5, sb=1.0)
        # trykkmåler på forsiden av ventilen
        with m.at(t=(0, -0.025, 0.448), r=(90, 0, 0)):
            lathe(m, 'ext.gbody', [(0.019, 0.0), (0.019, 0.012), (0.017, 0.014)], 14, 'chrome', wear=0.3)
            p = cap(m, 'ext.gauge', ring(0.017, 0.014, S(14)), 'paper', su=3.0, sv=3.0)
            decal('ext.gauge', 'gauge')
        # bærehåndtak (fast) og klemhåndtak, begge mot -x; utløpet og slangen går mot +x
        with m.at(t=(-0.014, 0, 0.440), r=(0, -5, 0)):
            box(m, 'ext.carry', (0.070, 0.024, 0.004), 'steel', c=(-0.035, 0, 0), bevel=0.0012, wear=0.3, sb=1.0)
            with m.at(t=(-0.0695, 0, 0), r=(0, -16, 0)):
                box(m, 'ext.carry2', (0.050, 0.024, 0.004), 'steel', c=(-0.025, 0, 0), bevel=0.0012, wear=0.3, sb=1.0)
        with m.at(t=(-0.004, 0, 0.466), r=(0, 16, 0)):
            box(m, 'ext.lever', (0.074, 0.024, 0.004), 'steel', c=(-0.033, 0, 0.003), bevel=0.0012, wear=0.3, sb=1.0)
            with m.at(t=(-0.0695, 0, 0.003), r=(0, -12, 0)):
                box(m, 'ext.lever2', (0.062, 0.024, 0.004), 'steel', c=(-0.031, 0, 0), bevel=0.0012, wear=0.3, sb=1.0)
        box(m, 'ext.hinge', (0.022, 0.028, 0.012), 'brass', c=(0.0, 0, 0.468), bevel=0.002, wear=0.4)
        if D():
            # sikringssplint med ring
            tube(m, 'ext.pin', [(-0.026, -0.021, 0.456), (-0.026, 0.019, 0.456)], 0.0022, 6, 'steel', caps=(True, True), share=True)
            cr, cc = 0.0125, (-0.026, -0.0225, 0.4445)
            circ = [(cc[0] + cr * math.cos(math.radians(a)), cc[1], cc[2] + cr * math.sin(math.radians(a))) for a in range(90, 451, 20)]
            tube(m, 'ext.ring', circ, 0.0015, 5, 'steel', loop=True, su=1.0)
        # utløp, slange og horn
        tube(m, 'ext.nip', [(0.016, 0, 0.448), (0.036, 0, 0.448)], 0.0105, 8, 'brass', wear=0.3)
        hose = spline([(0.034, 0, 0.448), (0.058, -0.002, 0.446), (0.079, -0.005, 0.420), (0.0825, -0.006, 0.33), (0.0825, -0.006, 0.19), (0.0825, -0.006, 0.122)], 3)
        tube(m, 'ext.hose', hose, 0.0085, 10, 'black_rubber', bands=[(0.03 + i * 0.012, 0.004, 0.0003) for i in range(22)])
        tube(m, 'ext.horn', [(0.0825, -0.006, 0.126), (0.0825, -0.006, 0.109), (0.0825, -0.006, 0.058), (0.0825, -0.006, 0.035), (0.0825, -0.006, 0.0342)],
             [0.0105, 0.0125, 0.0195, 0.0205, 0.016], 10, 'black_plastic', caps=(False, True), wear=0.4)
        # klemme som holder hornet
        lathe(m, 'ext.band', [(R + 0.0006, 0.062), (R + 0.0018, 0.064), (R + 0.0018, 0.078), (R + 0.0006, 0.080)], 32, 'steel', wear=0.4, sv=1.5)
        box(m, 'ext.clip', (0.014, 0.030, 0.016), 'steel', c=(R + 0.0075, -0.006, 0.071), bevel=0.002, wear=0.4)
        # kontrollkort i hyssing
        if D():
            tube(m, 'ext.string', spline([(-0.018, -0.018, 0.424), (-0.034, -0.044, 0.405), (-0.040, -0.066, 0.372)], 2), 0.0009, 4, 'string')
        with m.at(t=(-0.040, -0.0665, 0.374), r=(5, 3, -16)):
            box(m, 'ext.tag', (0.058, 0.0007, 0.108), 'paper_tag', c=(0, 0, -0.054), top=False, bottom=False, su=2.0, sv=2.0)
            decal('ext.tag.s', 'tag_front', 'front')
            decal('ext.tag.s', 'tag_back', 'back')
    MARKS['extinguisher'] = dict(axis_from_wall_m=-EXT_AY, radius_m=R, body_top_z=0.393, top_z=0.49)
    return m


def ext_bracket():
    m = mesh(PRE + 'ExtBracket', A)
    R = EXT_R
    box(m, 'brk.strap', (0.040, 0.003, 0.37), 'steel_red', c=(0, -0.0015, 0.255), bevel=0.0008, wear=0.7, top=False, bottom=False, back=False)
    decal('brk.strap.s', 'screw', (0.012, 0.335, 0.028, 0.351))
    decal('brk.strap.s', 'screw', (0.012, 0.150, 0.028, 0.166))
    decal('brk.strap.s', 'screw', (0.012, 0.020, 0.028, 0.036))
    # gaffel under ventilblokka
    box(m, 'brk.yoke', (0.076, 0.004, 0.030), 'steel_red', c=(0, -0.005, 0.426), wear=0.7, back=False)
    for sx in (-1, 1):
        box(m, 'brk.prong' + 'lr'[sx > 0], (0.011, 0.094, 0.004), 'steel_red', c=(sx * 0.0325, -0.050, 0.4285), bevel=0.001, wear=0.8)
    # nedre sal med spennbånd
    box(m, 'brk.saddle', (0.040, 0.024, 0.026), 'steel_red', c=(0, -0.0135, 0.113), wear=0.6)
    with m.at(t=(0, EXT_AY, 0)):
        lathe(m, 'brk.band', [(R + 0.0008, 0.100), (R + 0.0022, 0.102), (R + 0.0022, 0.124), (R + 0.0008, 0.126)], 32, 'steel', wear=0.5, sv=1.5)
        a = math.radians(-58)
        with m.at(t=((R + 0.007) * math.cos(a), (R + 0.007) * math.sin(a), 0.113), r=(0, 0, -58)):
            box(m, 'brk.latch', (0.012, 0.022, 0.032), 'steel', bevel=0.002, wear=0.5)
    return m


def fire_sign():
    m = mesh(PRE + 'FireSign', A)
    box(m, 'sign', (0.20, 0.0016, 0.28), 'sign_enamel', c=(0, -0.0008, 0), top=False, bottom=False, back=False, su=1.6, sv=1.6, wear=0.35)
    decal('sign.s', 'fire_sign', 'front')
    return m


# ---------- vaskebøtta ----------
BZ0, BZ1 = 0.078, 0.385
WATER_Z = 0.270


def _bdim(z):
    f = (z - BZ0) / (BZ1 - BZ0)
    return 0.400 + 0.060 * f, 0.262 + 0.048 * f, 0.045 + 0.010 * f


def _bl(z, inset):
    sx, sy, rad = _bdim(z)
    return rrect(sx - 2 * inset, sy - 2 * inset, max(0.006, rad - inset), z, S(6, 3))


def castor(m, x, y, yaw):
    box(m, 'cst.plate', (0.050, 0.042, 0.004), 'steel', c=(x, y, BZ0 - 0.002), share=True, wear=0.6)
    with m.at(t=(x, y, 0), r=(0, 0, yaw)):
        lathe(m, 'cst.stem', [(0.013, 0.052), (0.013, 0.076)], 8, 'steel', share=True, wear=0.5)
        for s in (-1, 1):
            box(m, 'cst.fork', (0.040, 0.003, 0.040), 'steel', c=(-0.012, s * 0.0125, 0.036), share=True, wear=0.6, top=False, bottom=False)
        box(m, 'cst.yoke', (0.030, 0.028, 0.003), 'steel', c=(-0.004, 0, 0.0545), share=True, wear=0.6)
        with m.at(t=(-0.016, 0, 0.025), r=(90, 0, 0)):
            lathe(m, 'cst.wheel', [(0.009, -0.0095), (0.022, -0.0095), (0.025, -0.006), (0.025, 0.006), (0.022, 0.0095), (0.009, 0.0095)], 12, 'black_rubber', share=True, wear=0.7, sv=1.5)
            cap(m, 'cst.hub', ring(0.009, 0.0095, S(12)), 'steel', share=True)
            cap(m, 'cst.hub', ring(0.009, -0.0095, S(12))[::-1], 'steel', share=True)


def bucket():
    m = mesh(PRE + 'MopBucket', A)
    rows = [(BZ0, 0.012), (BZ0 + 0.012, 0.0), (0.215, 0.0), (0.221, -0.005), (0.243, -0.005), (0.249, 0.0), (BZ1 - 0.016, 0.0), (BZ1 - 0.016, -0.010), (BZ1, -0.010)]
    vs = loft(m, 'bkt.out', [_bl(z, i) for z, i in rows], 'yellow_plastic', wear=0.6, low=(0.07, 0.8), scuff=0.9, drips=7)
    W = C.PATCH['bkt.out']['w']
    decal('bkt.out', 'bucket_label', (W / 2 - 0.172, float(vs[5]) + 0.030, W / 2 - 0.022, float(vs[5]) + 0.090))
    decal('bkt.out', 'bucket_stencil', (W / 2 - 0.15, float(vs[1]) + 0.035, W / 2 + 0.15, float(vs[1]) + 0.075))
    loft(m, 'bkt.rim', [_bl(BZ1, -0.010), _bl(BZ1, 0.005)], 'yellow_plastic', wear=0.9, scuff=1.0)
    loft(m, 'bkt.in', [_bl(BZ1, 0.005), _bl(BZ0 + 0.022, 0.005), _bl(BZ0 + 0.008, 0.016)], 'yellow_plastic', vdown=True, wear=0.3,
         tide=(BZ1 - WATER_Z, 1.0), scuff=0.5)
    cap(m, 'bkt.floor', _bl(BZ0 + 0.008, 0.016), 'yellow_plastic', su=0.6, sv=0.6, fn='bucket_floor')
    cap(m, 'bkt.under', _bl(BZ0, 0.012)[::-1], 'yellow_plastic', su=0.35, sv=0.35, wear=0.8)
    for i, (x, y, yaw) in enumerate(((0.150, 0.088, 25), (-0.150, 0.088, 160), (0.150, -0.088, -40), (-0.150, -0.088, 200))):
        castor(m, x, y, yaw)
    # bærebøyle, lagt ned rundt +x-enden, med rullegrep
    sy = _bdim(0.352)[1] / 2
    for s in (-1, 1):
        box(m, 'bkt.ear', (0.022, 0.008, 0.024), 'steel', c=(0, s * (sy + 0.004), 0.352), share=True, wear=0.5)
    half = [(0.0, -(sy + 0.010), 0.352), (0.12, -0.166, 0.326), (0.208, -0.162, 0.306), (0.238, -0.118, 0.301), (0.243, -0.05, 0.300)]
    path = half + [(0.243, 0.05, 0.300)] + [(x, -y, z) for x, y, z in half[::-1][1:]]
    tube(m, 'bkt.bail', spline(path, 3), 0.004, 6, 'steel', wear=0.5)
    tube(m, 'bkt.grip', [(0.243, -0.048, 0.300), (0.243, 0.048, 0.300)], 0.0115, 8, 'wood', caps=(True, True), hand=(0.0, 0.096))
    m.ucx.append(((-0.24, -0.165, 0.0), (0.24, 0.165, 0.39)))
    MARKS['bucket'] = dict(water_z=WATER_Z, rim_z=BZ1, inner_floor_z=BZ0 + 0.008, footprint_m=[0.48, 0.33],
                           mop_in_bucket=dict(pivot_local=[0.030, 0.0, BZ0 + 0.010], handle_dir_local=[0.10, 0.29, 0.95]))
    return m


WX = -0.135          # wringerens senter langs bøtta
LEVER_PIVOT = (WX + 0.030, -0.146, 0.478)


def _wl(z, inset=0.0):
    f = (z - 0.315) / (0.50 - 0.315)
    return rrect(0.13 + 0.06 * f - 2 * inset, 0.22 + 0.05 * f - 2 * inset, 0.02, z, S(3, 1), c=(WX, 0))


def wringer():
    m = mesh(PRE + 'MopWringer', A)
    loft(m, 'wr.out', [_wl(0.315), _wl(0.492), _wl(0.50, -0.004)], 'steel', wear=0.6, scuff=0.7, drips=5, low=(0.04, 0.5))
    loft(m, 'wr.rim', [_wl(0.50, -0.004), _wl(0.50, 0.004)], 'steel', wear=0.8)
    loft(m, 'wr.in', [_wl(0.50, 0.004), _wl(0.322, 0.004)], 'steel', vdown=True, wear=0.5, drips=6, su=0.8, sv=0.8)
    cap(m, 'wr.plate', _wl(0.322, 0.004), 'steel', fn='perf', su=0.8, sv=0.8)
    cap(m, 'wr.under', _wl(0.315)[::-1], 'steel', fn='perf', su=0.5, sv=0.5)
    # kroker over bøttekanten på -x-enden
    for s in (-1, 1):
        box(m, 'wr.hook', (0.006, 0.040, 0.085), 'steel', c=(-0.253, s * 0.070, 0.392), share=True, wear=0.6)
        box(m, 'wr.hookt', (0.040, 0.040, 0.006), 'steel', c=(-0.236, s * 0.070, 0.4345), share=True, wear=0.6)
    # presseplate inne i trakta, aksel og sideplate for armen
    with m.at(t=(WX - 0.022, 0, 0.405), r=(0, -8, 0)):
        box(m, 'wr.press', (0.004, 0.205, 0.150), 'steel', fn='perf', wear=0.5, top=False, bottom=False)
    tube(m, 'wr.axle', [(LEVER_PIVOT[0], -0.150, LEVER_PIVOT[2]), (LEVER_PIVOT[0], 0.150, LEVER_PIVOT[2])], 0.007, 8, 'steel', caps=(True, True), wear=0.4)
    box(m, 'wr.side', (0.075, 0.004, 0.085), 'steel', c=(WX + 0.022, -0.1335, 0.448), bevel=0.001, wear=0.6)
    decal('wr.side.s', 'screw', (0.008, 0.008, 0.020, 0.020))
    decal('wr.side.s', 'screw', (0.055, 0.008, 0.067, 0.020))
    return m


def lever():
    """Wringerarmen i egen ramme: origo i akslingen. Hviler 12 grader fra lodd, mot wringer-enden (-x)."""
    m = mesh(PRE + 'WringerLever', A)
    with m.at(r=(90, 0, 0)):
        lathe(m, 'lv.hub', [(0.010, -0.011), (0.018, -0.011), (0.018, 0.011), (0.010, 0.011)], 12, 'steel', wear=0.5)
        cap(m, 'lv.hubc', ring(0.010, 0.011, S(12)), 'steel', share=True)
    with m.at(r=(0, -12, 0)):
        tube(m, 'lv.arm', [(0, -0.002, 0.012), (0, -0.004, 0.10), (0, -0.004, 0.385)], 0.0095, 10, 'chrome', wear=0.6, scuff=0.8)
        tube(m, 'lv.grip', [(0, -0.004, 0.375), (0, -0.004, 0.385), (0, -0.004, 0.482), (0, -0.004, 0.492), (0, -0.004, 0.497)],
             [0.0125, 0.0138, 0.0138, 0.0115, 0.006], 10, 'black_rubber', caps=(False, True), bands=[(0.02 + i * 0.011, 0.005, -0.0005) for i in range(9)])
    MARKS['lever'] = dict(pivot_in_bucket_frame=list(LEVER_PIVOT), rest_lean_deg=12, travel_deg=70, length_m=0.497)
    return m


def water():
    m = mesh(PRE + 'MopWater', 'W', slot='M_MopWater')
    cap(m, 'water', _bl(WATER_Z, 0.002), 'water')
    return m


# ---------- mopp og kost ----------
def mop():
    m = mesh(PRE + 'Mop', A)
    lathe(m, 'mop.handle', [(0.0125, 0.265), (0.0125, 1.485), (0.0115, 1.496), (0.007, 1.503), (0.0, 1.505)], 10, 'wood', hand=(0.55, 1.05), low=(0.1, 0.6), scuff=0.6)
    lathe(m, 'mop.socket', [(0.0125, 0.196), (0.0175, 0.202), (0.0175, 0.268), (0.0135, 0.274)], 10, 'steel', wear=0.6, low=(0.03, 0.7))
    box(m, 'mop.yoke', (0.172, 0.026, 0.012), 'steel', c=(0, 0, 0.190), bevel=0.002, wear=0.6)
    box(m, 'mop.clamp', (0.160, 0.006, 0.022), 'steel', c=(0, -0.0165, 0.186), bevel=0.001, wear=0.6)
    with m.at(t=(0, -0.0195, 0.186), r=(90, 0, 0)):
        lathe(m, 'mop.nut', [(0.0085, 0.0), (0.0085, 0.010), (0.004, 0.012)], 8, 'steel', wear=0.5)
        box(m, 'mop.wing', (0.032, 0.012, 0.003), 'steel', c=(0, 0, 0.008), wear=0.5)
    # garnet lagt over åket
    xs = np.linspace(-0.082, 0.082, S(9, 5))
    loft(m, 'mop.top', [[(x, -0.0145, 0.186) for x in xs], [(x, -0.010, 0.2005) for x in xs], [(x, 0.010, 0.2005) for x in xs], [(x, 0.0145, 0.186) for x in xs]],
         'cotton', closed=False, grime=0.5)
    rng = random.Random(1986)
    for ri, y0 in enumerate((-0.012, 0.0, 0.012)):
        n = 12 if ri == 1 else 13
        for i in range(n):
            x = -0.074 + (i + (0.5 if ri == 1 else 0.0)) * 0.148 / 12
            side = (-1 if y0 < 0 else 1) if y0 else rng.choice((-1, 1))
            j = lambda a: rng.uniform(-a, a)
            out = 0.012 + rng.uniform(0, 0.026)
            fx = x * 1.55 + j(0.015)
            p = [(x, y0, 0.193), (x * 1.06 + j(0.004), y0 + side * 0.014, 0.150), (x * 1.22 + j(0.008), side * (0.030 + abs(j(0.008))), 0.085),
                 (x * 1.38 + j(0.010), side * (0.045 + abs(j(0.010))), 0.032), (fx, side * (0.060 + abs(j(0.008))), 0.0095),
                 (fx + x * 0.22 + j(0.012), side * (0.064 + out), 0.0088)]
            tube(m, 'mop.s%d' % rng.randrange(4), spline(p, 2), [0.0088] * 10 + [0.0065], 6, 'cotton', caps=(False, True), share=True, yarn=True, low=(0.10, 1.0), su=0.8, sv=0.8)
    MARKS['mop'] = dict(length_m=1.505, grip_z=0.95, head_footprint_m=[0.26, 0.21])
    return m


BROOM_TILT = 38.0
BROOM_B0 = (0.0, 0.0, 0.110)
BROOM_LEN = 1.458


def _broom_geo(m):
    with m.at(t=(0, 0, 0.0935)):
        box(m, 'brm.block', (0.61, 0.066, 0.035), 'wood_block', bevel=0.004, wear=0.6, scuff=0.6)
        decal('brm.block.t', 'broom_stamp', (0.17, 0.012, 0.44, 0.054))
    loft(m, 'brm.bristle', [rrect(0.626, 0.084, 0.006, 0.0, S(1, 1)), rrect(0.612, 0.068, 0.005, 0.040, S(1, 1)), rrect(0.600, 0.056, 0.004, 0.077, S(1, 1))],
         'bristle', low=(0.03, 0.9))
    cap(m, 'brm.tips', rrect(0.626, 0.084, 0.006, 0.0, S(1, 1))[::-1], 'bristle', su=0.5, sv=0.5, fn='tips')
    box(m, 'brm.sock', (0.052, 0.050, 0.030), 'steel', c=(0, 0.006, 0.122), bevel=0.003, wear=0.6)
    with m.at(t=BROOM_B0, r=(-BROOM_TILT, 0, 0)):
        lathe(m, 'brm.ferr', [(0.0155, 0.0), (0.0155, 0.062), (0.0135, 0.066)], 10, 'steel', wear=0.6)
        lathe(m, 'brm.handle', [(0.0125, 0.060), (0.0125, BROOM_LEN - 0.018), (0.011, BROOM_LEN - 0.006), (0.0, BROOM_LEN)], 10, 'wood_red', hand=(0.7, 1.2), scuff=0.7, wear=0.5)
    d = np.array([0, math.sin(math.radians(BROOM_TILT)), math.cos(math.radians(BROOM_TILT))])
    hp = np.array(BROOM_B0) + 0.34 * d
    for s in (-1, 1):
        tube(m, 'brm.brace', [(s * 0.225, 0.0, 0.112), tuple(hp + np.array([s * 0.013, 0, 0]))], 0.003, 5, 'steel', share=True, wear=0.5)


def broom():
    m = mesh(PRE + 'PushBroom', A)
    _broom_geo(m)
    MARKS['broom'] = dict(handle_tilt_from_vertical_deg=BROOM_TILT, handle_len_m=BROOM_LEN, head_m=[0.626, 0.084, 0.111])
    return m


def broom_stored():
    """Samme kost satt bort: skaftet loddrett med enden i gulvet, hodet opp, busta mot veggen. Pivot: veggplanet på gulvet."""
    m = mesh(PRE + 'PushBroomStored', A)
    C.REUSE = True
    M = C.mat4(t=(0, -0.078, BROOM_LEN)) @ C.mat4(r=(0, 0, 180)) @ C.mat4(r=(BROOM_TILT - 180.0, 0, 0)) @ C.mat4(t=tuple(-np.array(BROOM_B0)))
    with m.at(M=M):
        _broom_geo(m)
    C.REUSE = False
    return m


def wet_sign():
    m = mesh(PRE + 'WetFloorSign', A)
    tilt, Lp = 13.0, 0.63
    top = Lp * math.cos(math.radians(tilt))
    for s, k in ((-1, 'wet.f'), (1, 'wet.b')):
        with m.at(t=(0, s * 0.004, top), r=(s * tilt, 0, 0)):
            box(m, k, (0.30, 0.005, Lp), 'yellow_plastic', c=(0, 0, -Lp / 2), bevel=0.0015, wear=0.5, low=(0.08, 0.8), scuff=0.8)
        decal(k + '.s', 'wet_front' if s < 0 else 'wet_back', 'front' if s < 0 else 'back')
    tube(m, 'wet.hinge', [(-0.150, 0, top + 0.002), (0.150, 0, top + 0.002)], 0.0095, 8, 'yellow_plastic', caps=(True, True), wear=0.5)
    zy = (top - 0.30) * math.tan(math.radians(tilt)) + 0.004
    tube(m, 'wet.strap', [(0.135, -zy, 0.30), (0.135, zy, 0.30)], 0.0022, 4, 'black_plastic')
    MARKS['wet_sign'] = dict(height_m=top + 0.0115, foot_spread_m=2 * (Lp * math.sin(math.radians(tilt)) + 0.004), width_m=0.30)
    return m


RACK_CLIPS = (-0.18, 0.0, 0.18)


def tool_rack():
    m = mesh(PRE + 'ToolRack', A)
    box(m, 'rack.board', (0.56, 0.019, 0.090), 'wood_block', c=(0, -0.0095, 0), bevel=0.003, wear=0.4, scuff=0.5, back=False)
    decal('rack.board.s', 'screw', (0.030, 0.037, 0.046, 0.053))
    decal('rack.board.s', 'screw', (0.514, 0.037, 0.530, 0.053))
    for x in RACK_CLIPS:
        box(m, 'rack.cb', (0.050, 0.003, 0.030), 'steel', c=(x, -0.0205, 0), share=True, wear=0.5)
        for s in (-1, 1):
            with m.at(t=(x + s * 0.016, -0.022, 0), r=(0, 0, s * 14)):
                box(m, 'rack.jaw', (0.003, 0.036, 0.024), 'steel', c=(0, -0.018, 0), share=True, wear=0.5)
    MARKS['tool_rack'] = dict(clips_x_m=list(RACK_CLIPS), clip_reach_m=0.058)
    return m


# =====================================================================================================================
# Sett B: vaskerommet
# =====================================================================================================================
SINK_W, SINK_D, SINK_H = 0.76, 0.62, 0.30
FAUCET_Z = 0.95


def _sl(inset, z, rad):
    return rrect(SINK_W - 2 * inset, SINK_D - 2 * inset, rad, z, S(3, 1), c=(0, -SINK_D / 2))


def sink():
    m = mesh(PRE + 'MopSink', B)
    loft(m, 'sink.out', [_sl(0, 0, 0.02), _sl(0, SINK_H - 0.010, 0.02), _sl(0.008, SINK_H, 0.014)], 'terrazzo', low=(0.10, 0.9), drips=8, wear=0.5, su=0.8)
    loft(m, 'sink.rim', [_sl(0.008, SINK_H, 0.014), _sl(0.055, SINK_H, 0.03)], 'terrazzo', wear=0.7, grime=0.5)
    loft(m, 'sink.in', [_sl(0.055, SINK_H, 0.03), _sl(0.075, 0.095, 0.04), _sl(0.105, 0.066, 0.05)], 'terrazzo', vdown=True, tide=(0.15, 1.0), drips=12, grime=0.6)
    cap(m, 'sink.floor', _sl(0.105, 0.066, 0.05), 'terrazzo', fn='sink_floor')
    # rustfri beskyttelse på forkanten
    box(m, 'sink.guard', (0.70, 0.085, 0.004), 'stainless', c=(0, -SINK_D + 0.0385, SINK_H + 0.002), bevel=0.001, wear=0.6, scuff=1.0, sb=0.2)
    box(m, 'sink.lip', (0.70, 0.004, 0.055), 'stainless', c=(0, -SINK_D - 0.002, SINK_H - 0.0235), bevel=0.001, wear=0.6, scuff=1.0, top=False)
    with m.at(t=(0, -SINK_D / 2, 0.066)):
        lathe(m, 'sink.drain', [(0.046, 0.0), (0.046, 0.003), (0.032, 0.008), (0.0, 0.010)], 14, 'chrome', fn='strainer', wear=0.6, su=1.5, sv=1.5)
    # sprutplate på veggen
    box(m, 'sink.panel', (0.86, 0.005, 0.80), 'frp_white', c=(0, -0.0025, 0.72), bevel=0.001, fn='splash', top=True, bottom=False, back=False)
    decal('sink.panel.s', 'sink_notice', (0.045, 0.60, 0.265, 0.72))
    # servicekran med to ventiler, vakuumbryter, bøttekrok og veggstag
    zf = FAUCET_Z
    for sx in (-1, 1):
        with m.at(t=(sx * 0.10, 0, zf), r=(90, 0, 0)):
            lathe(m, 'fc.flange', [(0.031, 0.005), (0.031, 0.011), (0.021, 0.017), (0.018, 0.056)], 12, 'chrome', share=True, wear=0.5)
        with m.at(t=(sx * 0.10, -0.056, zf), r=(28, 0, 0)):
            lathe(m, 'fc.stem', [(0.013, 0.012), (0.013, 0.046), (0.017, 0.049), (0.017, 0.058), (0.008, 0.062)], 10, 'chrome', share=True, wear=0.5)
            for a in (0, 90):
                with m.at(t=(0, 0, 0.066), r=(0, 0, a + 20 * sx)):
                    tube(m, 'fc.cross', [(-0.036, 0, 0), (0.036, 0, 0)], [0.0062, 0.0050], 6, 'chrome', caps=(True, True), share=True, wear=0.6)
            lathe(m, 'fc.hcap' + 'hc'[sx > 0], [(0.010, 0.060), (0.010, 0.072), (0.0, 0.074)], 8, 'hot_red' if sx < 0 else 'cold_blue', wear=0.5)
    tube(m, 'fc.body', [(-0.128, -0.056, zf), (0.128, -0.056, zf)], 0.019, 12, 'chrome', caps=(True, True), wear=0.6, scuff=0.6)
    sp = spline([(0, -0.056, zf + 0.012), (0, -0.060, zf + 0.060), (0, -0.095, zf + 0.102), (0, -0.20, zf + 0.104), (0, -0.248, zf + 0.075), (0, -0.262, zf + 0.012), (0, -0.262, zf - 0.030)], 3)
    tube(m, 'fc.spout', sp, 0.013, 10, 'chrome', wear=0.6, scuff=0.5)
    with m.at(t=(0, -0.066, zf + 0.086)):
        lathe(m, 'fc.vb', [(0.016, 0.0), (0.0195, 0.004), (0.0195, 0.030), (0.012, 0.036), (0.0, 0.038)], 10, 'chrome', wear=0.5)
    tube(m, 'fc.nozzle', [(0, -0.262, zf - 0.026), (0, -0.262, zf - 0.060)], 0.0165, 10, 'brass', wear=0.5, bands=[(0.006 + i * 0.004, 0.002, -0.0004) for i in range(7)])
    if D():
        tube(m, 'fc.hook', spline([(0, -0.275, zf - 0.020), (0, -0.292, zf - 0.030), (0, -0.297, zf - 0.060), (0, -0.283, zf - 0.078)], 2), 0.003, 5, 'chrome', caps=(False, True))
    tube(m, 'fc.brace', [(0, -0.212, zf + 0.108), (0, -0.006, zf + 0.215)], 0.004, 6, 'chrome', wear=0.4)
    with m.at(t=(0, 0, zf + 0.218), r=(90, 0, 0)):
        lathe(m, 'fc.bfl', [(0.016, 0.005), (0.016, 0.009), (0.007, 0.013)], 8, 'chrome', wear=0.4)
    # hageslange fra krana ned i karet
    hs = spline([(0, -0.262, zf - 0.050), (0, -0.262, 0.74), (0.012, -0.272, 0.54), (0.055, -0.300, 0.33), (0.125, -0.340, 0.165), (0.19, -0.372, 0.086), (0.245, -0.40, 0.079)], 3)
    tube(m, 'sink.hose', hs, 0.0105, 8, 'hose_green', caps=(False, True), low=(0.25, 0.8), scuff=0.6)
    tube(m, 'sink.hcoup', [(0, -0.262, zf - 0.050), (0, -0.262, zf - 0.085)], 0.0135, 8, 'brass', wear=0.5, bands=[(0.004 + i * 0.006, 0.003, 0.0004) for i in range(5)])
    # tappekran lavt på plata, med ratt, og kobberrør opp langs veggen
    bx, bz = 0.30, 0.52
    with m.at(t=(bx, -0.005, bz), r=(90, 0, 0)):
        lathe(m, 'bib.fl', [(0.024, 0.0), (0.024, 0.004), (0.014, 0.008), (0.0125, 0.050)], 10, 'brass', wear=0.6)
    tube(m, 'bib.spout', spline([(bx, -0.052, bz), (bx, -0.070, bz - 0.006), (bx, -0.084, bz - 0.028), (bx, -0.086, bz - 0.055)], 2), 0.0105, 8, 'brass', caps=(False, True), wear=0.6)
    with m.at(t=(bx, -0.040, bz)):
        lathe(m, 'bib.stem', [(0.009, 0.010), (0.009, 0.026), (0.005, 0.028), (0.005, 0.044)], 8, 'brass', wear=0.5)
        lathe(m, 'bib.wheel', [(0.004, 0.042), (0.024, 0.043), (0.027, 0.047), (0.024, 0.051), (0.004, 0.052)], 12, 'red_enamel', wear=0.9, fn='wheel')
    pipe = [(0.37, 0.002, 1.335), (0.37, -0.016, 1.318), (0.37, -0.016, 0.545), (0.362, -0.016, bz + 0.004), (0.345, -0.016, bz), (bx + 0.012, -0.016, bz)]
    tube(m, 'bib.pipe', pipe, 0.008, 8, 'copper', wear=0.5, drips=3)
    for z in (0.74, 1.20):
        box(m, 'bib.strap', (0.040, 0.004, 0.014), 'steel', c=(0.37, -0.0245, z), share=True, wear=0.5)
    m.ucx.append(((-SINK_W / 2, -SINK_D, 0.0), (SINK_W / 2, 0.0, SINK_H)))
    MARKS['sink'] = dict(basin_m=[SINK_W, SINK_D, SINK_H], faucet_z=zf, spout_tip_local=[0, -0.262, zf - 0.060], hose_bib_local=[bx, -0.086, bz - 0.055],
                         panel_m=[0.86, 0.80], panel_z=[0.32, 1.12], pipe_top_z=1.335)
    return m


SHELF_Z = (0.0, 0.37)
SHELF_LEN, SHELF_DEP = 0.98, 0.28


def shelf():
    m = mesh(PRE + 'SupplyShelf', B)
    for i, zt in enumerate(SHELF_Z):
        box(m, 'shf.p%d' % i, (SHELF_LEN, SHELF_DEP, 0.019), 'wood_paint', c=(0, -0.012 - SHELF_DEP / 2, zt - 0.0095), bevel=0.002, wear=0.7, scuff=0.7, fn='shelf_top', sb=0.5)
    for x in (-0.33, 0.33):
        box(m, 'shf.std', (0.026, 0.012, 0.66), 'steel', c=(x, -0.006, 0.115), share=True, fn='slots', wear=0.4, top=False, bottom=False, back=False)
        for zt in SHELF_Z:
            t = zt - 0.019
            prism_x(m, 'shf.br', [(-0.012, t), (-0.265, t), (-0.265, t - 0.014), (-0.012, t - 0.075)], x, 0.004, 'steel', wear=0.5)
    MARKS['shelf'] = dict(shelf_top_z=list(SHELF_Z), length_m=SHELF_LEN, depth_m=SHELF_DEP, front_y=-0.012 - SHELF_DEP)
    return m


def jug(name, key, sx, sy, hb, hn, mat, capmat, label, handle=True, neck=0.019):
    m = mesh(PRE + name, B)
    k = S(3, 1)
    rad = min(sx, sy) * 0.30
    rows = [rrect(sx - 0.024, sy - 0.024, rad * 0.6, 0.0, k), rrect(sx, sy, rad, 0.008, k), rrect(sx, sy, rad, hb, k),
            rrect(sx * 0.80, sy * 0.82, rad * 0.9, hb + (hn - hb) * 0.45, k), rrect(2 * neck + 0.012, 2 * neck + 0.012, neck + 0.006, hb + (hn - hb) * 0.85, k),
            rrect(2 * neck, 2 * neck, neck, hn, k), rrect(2 * neck, 2 * neck, neck, hn + 0.010, k)]
    vs = loft(m, key + '.body', rows, mat, wear=0.2, scuff=0.5, low=(0.03, 0.5), drips=2)
    W = C.PATCH[key + '.body']['w']
    lw = min(sx * 0.92, 0.2)
    decal(key + '.body', label, (W / 2 - lw / 2, float(vs[1]) + 0.018, W / 2 + lw / 2, float(vs[2]) - 0.008))
    cap(m, key + '.bot', rrect(sx - 0.024, sy - 0.024, rad * 0.6, 0.0, k)[::-1], mat, su=0.4, sv=0.4)
    lathe(m, key + '.cap', [(neck + 0.003, hn + 0.004), (neck + 0.003, hn + 0.028), (neck, hn + 0.031), (0.0, hn + 0.032)], 12, capmat, bands=[(0.012, 0.02, 0.0003)])
    if handle:
        hx = sx / 2
        hp = spline([(hx * 0.30, 0, hb + (hn - hb) * 0.72), (hx * 0.86, 0, hb + (hn - hb) * 0.50), (hx * 0.97, 0, hb - 0.03), (hx * 0.80, 0, hb - 0.085), (hx * 0.55, 0, hb - 0.10)], 2)
        tube(m, key + '.hnd', hp, 0.0105, 6, mat, wear=0.2)
    return m


def spray():
    m = mesh(PRE + 'SprayBottle', B)
    vs = lathe(m, 'spr.body', [(0.028, 0.0), (0.034, 0.005), (0.034, 0.120), (0.030, 0.140), (0.0145, 0.166), (0.0145, 0.178)], 12, 'blue_plastic', wear=0.2, scuff=0.5, low=(0.02, 0.4))
    W = C.PATCH['spr.body']['w']
    decal('spr.body', 'lab_glass', (W / 2 - 0.05, float(vs[1]) + 0.012, W / 2 + 0.05, float(vs[2]) - 0.006))
    cap(m, 'spr.bot', ring(0.028, 0.0, S(12))[::-1], 'blue_plastic', su=0.4, sv=0.4)
    lathe(m, 'spr.collar', [(0.018, 0.174), (0.018, 0.192), (0.012, 0.194)], 10, 'white_plastic', bands=[(0.009, 0.014, 0.0003)])
    box(m, 'spr.head', (0.030, 0.078, 0.034), 'white_plastic', c=(0, -0.012, 0.210), bevel=0.005, wear=0.3)
    with m.at(t=(0, -0.030, 0.193), r=(-22, 0, 0)):
        box(m, 'spr.trig', (0.014, 0.008, 0.058), 'white_plastic', c=(0, 0, -0.026), bevel=0.002, wear=0.3)
    with m.at(t=(0, -0.051, 0.212), r=(90, 0, 0)):
        lathe(m, 'spr.noz', [(0.009, 0.0), (0.009, 0.010), (0.0, 0.011)], 8, 'hot_red')
    return m


def cleanser():
    m = mesh(PRE + 'CleanserCan', B)
    vs = lathe(m, 'cln.body', [(0.0375, 0.0), (0.0375, 0.126)], 20, 'card_print', wear=0.3, low=(0.012, 0.6), bands=[(0.003, 0.004, 0.0004), (0.123, 0.004, 0.0004)])
    decal('cln.body', 'lab_cleanser')
    cap(m, 'cln.top', ring(0.0375, 0.126, S(20)), 'tin', fn='cleanser_top', su=1.4, sv=1.4)
    cap(m, 'cln.bot', ring(0.0375, 0.0, S(20))[::-1], 'tin', su=0.4, sv=0.4)
    return m


def wax_can():
    m = mesh(PRE + 'WaxCan', B)
    box(m, 'wax', (0.165, 0.105, 0.240), 'tin_print', c=(0, 0, 0.120), bevel=0.004, wear=0.5, scuff=0.6, mat_tb='tin', drips=3, low=(0.02, 0.5))
    decal('wax.s', 'lab_wax', 'front')
    decal('wax.s', 'lab_wax_side', 'right')
    decal('wax.s', 'lab_wax', 'back')
    decal('wax.s', 'lab_wax_side', 'left')
    with m.at(t=(-0.050, 0, 0)):
        lathe(m, 'wax.cap', [(0.021, 0.240), (0.021, 0.258), (0.017, 0.261), (0.0, 0.262)], 10, 'black_plastic', bands=[(0.009, 0.014, 0.0003)])
    tube(m, 'wax.hnd', spline([(-0.012, 0, 0.240), (0.006, 0, 0.262), (0.040, 0, 0.268), (0.066, 0, 0.240)], 3), 0.0032, 5, 'tin', wear=0.4)
    return m


def carton(name, key, size, mat, decals, bevel=0.0015, **kw):
    m = mesh(PRE + name, B)
    box(m, key, size, mat, c=(0, 0, size[2] / 2), bevel=bevel, sb=0.4, **kw)
    for patchkey, dname, rect in decals:
        decal(key + patchkey, dname, rect)
    return m


SUPPLIES = [  # (mesh, hylle 0/1, x langs hylla, y fra veggen (senter), dreining om z i grader)
    ('BleachJug', 0, -0.385, -0.130, 8), ('AmmoniaJug', 0, -0.215, -0.120, -6), ('PineCleaner', 0, -0.085, -0.105, 4), ('SprayBottle', 0, 0.020, -0.135, 24),
    ('CleanserCan', 0, 0.125, -0.150, -30), ('CleanserCan', 0, 0.190, -0.085, 65), ('WaxCan', 0, 0.355, -0.130, -4),
    ('TowelCarton', 1, -0.290, -0.150, 3), ('PowderBox', 1, -0.030, -0.085, -5), ('PowderBox', 1, 0.005, -0.170, 12), ('PadBox', 1, 0.180, -0.110, 6),
    ('PadBox', 1, 0.330, -0.120, -14),
]


def build_set():
    extinguisher(); ext_bracket(); fire_sign()
    bucket(); wringer(); lever(); water()
    mop(); broom(); broom_stored(); wet_sign(); tool_rack()
    sink(); shelf()
    jug('BleachJug', 'jgb', 0.150, 0.112, 0.185, 0.262, 'white_plastic', 'cold_blue', 'lab_bleach')
    jug('AmmoniaJug', 'jga', 0.118, 0.090, 0.150, 0.222, 'cream_plastic', 'hot_red', 'lab_ammonia')
    jug('PineCleaner', 'jgp', 0.090, 0.056, 0.150, 0.198, 'green_plastic', 'black_plastic', 'lab_pine', handle=False, neck=0.014)
    spray(); cleanser(); wax_can()
    carton('PowderBox', 'pow', (0.150, 0.060, 0.210), 'card_print', [('.s', 'lab_powder', 'front'), ('.s', 'lab_powder', 'back'), ('.s', 'lab_powder_side', 'left'), ('.s', 'lab_powder_side', 'right'), ('.t', 'lab_powder_top', 'top')], wear=0.5, scuff=0.4)
    carton('PadBox', 'pad', (0.115, 0.075, 0.050), 'card_print', [('.s', 'lab_pad', 'front'), ('.s', 'lab_pad', 'back'), ('.t', 'lab_pad_top', 'top'), ('.s', 'lab_pad_side', 'left'), ('.s', 'lab_pad_side', 'right')], wear=0.5, scuff=0.4)
    carton('TowelCarton', 'ctn', (0.300, 0.220, 0.200), 'cardboard', [('.s', 'lab_carton', 'front'), ('.s', 'lab_carton', 'back'), ('.s', 'lab_carton_side', 'left'), ('.s', 'lab_carton_side', 'right'), ('.t', 'carton_tape', 'top')], bevel=0.003, wear=0.6, scuff=0.5, su=0.8, sv=0.8)


def build_all():
    """Bygger LOD0 (registrerer lappene) og LOD1. Gir (meshes_lod0, meshes_lod1)."""
    C.PATCH.clear(); C.MESHES.clear(); MARKS.clear()
    for lod in (0, 1):
        C.LOD = lod
        build_set()
    C.LOD = 0
    return C.MESHES[0], C.MESHES[1]


# hvilke mesh som ikke får LOD1 (for små til at det lønner seg)
NO_LOD1 = {PRE + n for n in ('FireSign', 'MopWater', 'PowderBox', 'PadBox', 'TowelCarton', 'ToolRack', 'ExtBracket')}
