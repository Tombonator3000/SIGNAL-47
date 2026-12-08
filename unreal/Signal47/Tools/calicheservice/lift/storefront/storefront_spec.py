"""storefront: butikkfronten paa Caliche Motor Service (8. des 2026). Geometrien som tall. Eget arbeid.

Et aluminiums butikkfrontsystem (1970/80-tallet, klart eloksert, 50 x 115 mm profiler med glasslist og pakning) som
staar INNE i den eksisterende vindusaapningen: fem fag, losholt med malte overlys, lav terskel og betalingsluke i
midtfaget (heveramme + skaalbrett), sprosser, beslag i blikk over betongbenken, saksegitter foldet ved karmene med
toppskinne, porttelefon, blindt overlys over inngangsdoera, sparkeplate og stoetboeyler paa doerbladet.

Maal fra Toms kilde (gas_station.py): aapningen er z 2070.7..2075.3 (4,600 m) og hoeyde 6.0925..7.8425 (1,750 m),
ytterveggen x -16.975 (tre X 7983.025), innerveggen x -17.2.
"""
import math
import numpy as np
import sfkit as K
from sfkit import v3, tw

NAME = 'storefront'
MAT, GLASS = 'M_CalicheLift_StoreFront', 'M_StoreGlass'
TSET, GSET = 'T_CalicheLift_StoreFront', 'T_CalicheLift_StoreGlass'

F1 = 5.4175
FX = -16.975
IX1 = -17.2
FLO = F1 + 0.028
WZ0, WZ1, WY0, WY1 = 2070.7, 2075.3, F1 + 0.675, F1 + 2.425
WZC = 2073.0
OW, OH = WZ1 - WZ0, WY1 - WY0          # 4.6 x 1.75
HW = OW / 2
O = tw(FX, WY0, WZC)                    # pivot: midt nederst i aapningen, paa ytterveggens flate
S, Tz, D = v3(0, 1, 0), v3(0, 0, 1), v3(1, 0, 0)   # S = betrakterens hoeyre sett utenfra (mot soer, doera), D = ut

FACE = 0.05                              # profilens ansiktsbredde
DB, DF = -0.085, 0.030                   # profilens dybde: 85 mm inn i aapningen, 30 mm foran veggflaten
GL = 0.007                               # glassplanet
MULL = (-1.375, -0.45, 0.45, 1.375)      # sprossenes senter
T_TRANSOM = (1.39, 1.44)                 # losholten
T_HEAD = OH - FACE
HATCH_RAIL = (0.56, 0.59)
SASH_TRAVEL = 0.44
DOOR_PIVOT = tw(FX + 0.0525, FLO, 2066.65)    # samme punkt som doors-settets blad og karm


def pt(s, t, d):
    return O + S * s + Tz * t + D * d


def prof_v(hw, lod):
    """Staaende profil i (d, s), mot klokka. Ansiktslist foran, pakningsspor, kropp bak."""
    if lod:      # LOD1: samme profil med pakningsspor, uten avfasing
        p = [(DB, -hw), (0.004, -hw), (0.004, -hw + 0.004), (0.010, -hw + 0.004), (0.010, -hw), (DF, -hw), (DF, hw), (0.010, hw), (0.010, hw - 0.004), (0.004, hw - 0.004), (0.004, hw), (DB, hw)]
        return p, ['side', 'gasket', 'gasket', 'gasket', 'capside', 'face', 'capside', 'gasket', 'gasket', 'gasket', 'side', 'back']
    c = 0.002
    p = [(DB, -hw), (0.004, -hw), (0.004, -hw + 0.004), (0.010, -hw + 0.004), (0.010, -hw), (DF - c, -hw), (DF, -hw + c), (DF, hw - c), (DF - c, hw),
         (0.010, hw), (0.010, hw - 0.004), (0.004, hw - 0.004), (0.004, hw), (DB, hw)]
    t = ['side', 'gasket', 'gasket', 'gasket', 'capside', 'cham', 'face', 'cham', 'capside', 'gasket', 'gasket', 'gasket', 'side', 'back']
    return p, t


def prof_h(ta, tb, lod, db=DB):
    """Liggende profil i (t, d), mot klokka."""
    if lod:
        p = [(ta, db), (tb, db), (tb, 0.004), (tb - 0.004, 0.004), (tb - 0.004, 0.010), (tb, 0.010), (tb, DF), (ta, DF), (ta, 0.010), (ta + 0.004, 0.010), (ta + 0.004, 0.004), (ta, 0.004)]
        return p, ['back', 'top', 'gasket', 'gasket', 'gasket', 'capside', 'face', 'capside', 'gasket', 'gasket', 'gasket', 'bottom']
    c = 0.002
    p = [(ta, db), (tb, db), (tb, 0.004), (tb - 0.004, 0.004), (tb - 0.004, 0.010), (tb, 0.010), (tb, DF - c), (tb - c, DF), (ta + c, DF), (ta, DF - c),
         (ta, 0.010), (ta + 0.004, 0.010), (ta + 0.004, 0.004), (ta, 0.004)]
    t = ['back', 'top', 'gasket', 'gasket', 'gasket', 'capside', 'cham', 'face', 'cham', 'capside', 'gasket', 'gasket', 'gasket', 'bottom']
    return p, t


def perim(p):
    return sum(math.hypot(p[(i + 1) % len(p)][0] - p[i][0], p[(i + 1) % len(p)][1] - p[i][1]) for i in range(len(p)))


def build(lod, A, G):
    """Bygger alle delene for LOD 0 eller 1. A = karmatlas, G = glassatlas."""
    at = {MAT: A, GLASS: G}
    main = K.Part('SM_CalicheLift_StoreFront', O, [MAT, GLASS], at)
    # ---------------- staaende: to karmer, fire sprosser
    vs = [(-HW + FACE / 2, 'jamb_n'), (MULL[0], 'mull_a'), (MULL[1], 'mull_b'), (MULL[2], 'mull_c'), (MULL[3], 'mull_a'), (HW - FACE / 2, 'jamb_s')]
    p, tg = prof_v(FACE / 2, lod)
    pv = perim(prof_v(FACE / 2, 0)[0])
    for (sc, nm) in vs:
        isl = A.get(nm, OH, pv, 'alu')
        K.extrude(main, p, pt(sc, 0, 0), Tz, D, S, OH, isl, MAT, caps=(False, False), tags=tg)
    # ---------------- liggende mellom de staaende: bunn (ikke midtfaget), losholt, topp
    edges = [-HW + FACE] + [m + sgn * FACE / 2 for m in MULL for sgn in (-1, 1)] + [HW - FACE]
    bays = [(edges[2 * i], edges[2 * i + 1]) for i in range(5)]          # fra nord (betrakterens venstre) til soer
    ph = perim(prof_h(0, FACE, 0)[0])
    for bi, (s0, s1) in enumerate(bays):
        for (ta, tb, row) in ((0.0, FACE, 'sill'), (T_TRANSOM[0], T_TRANSOM[1], 'tran'), (T_HEAD, OH, 'head')):
            if row == 'sill' and bi == 2:
                continue
            p, tg = prof_h(ta, tb, lod)
            isl = A.get('%s_%s' % (row, 'ab'[bi % 2]), 0.875, ph, 'alu', row=row)
            K.extrude(main, p, pt(s0, 0, 0), S, Tz, D, s1 - s0, isl, MAT, caps=(False, False), tags=tg, u1=(s1 - s0) / 0.875)
    # ---------------- glass: hovedruter og overlys, ett plan per rute
    win = G.isl['window']
    def pane(s0, s1, t0, t1, isl=win):
        b = 0.004
        s0, s1, t0, t1 = s0 - b, s1 + b, t0 - b, t1 + b
        uv = [(isl, (s + HW) / OW, t / OH) for (s, t) in ((s0, t0), (s1, t0), (s1, t1), (s0, t1))]
        main.poly([pt(s0, t0, GL), pt(s1, t0, GL), pt(s1, t1, GL), pt(s0, t1, GL)], uv, GLASS)
    for bi, (s0, s1) in enumerate(bays):
        pane(s0, s1, T_TRANSOM[1], T_HEAD)
        pane(s0, s1, (HATCH_RAIL[1] if bi == 2 else FACE), T_TRANSOM[0])
    # ---------------- midtfaget: lukeskinne, terskelplate, skaalbrett
    s0, s1 = bays[2]
    p = K.rect(HATCH_RAIL[0], HATCH_RAIL[1], -0.012, DF, 0 if lod else 0.002)
    K.extrude(main, p, pt(s0, 0, 0), S, Tz, D, s1 - s0, A.get('hatch_rail', 0.85, perim(p), 'alu', row='tran'), MAT, caps=(False, False))
    K.box(main, pt(s0, 0.0, DB), pt(s1, 0.006, DF), A.get('thresh', 0.85, 0.25, 'stainless'), MAT, axis='y')
    tray = A.get('tray', 0.60, 0.56, 'tray')
    tp = [(-0.035, 0.0), (0.0, 0.0), (0.0, 0.172), (0.03, 0.176), (0.03, 0.20), (-0.035, 0.20)]
    K.extrude(main, tp, pt(-0.30, 0, 0), S, Tz, D, 0.60, tray, MAT, tags=['back', 'pan', 'lip_in', 'lip_top', 'front', 'under'])
    for sg in (-1, 1):
        K.box(main, pt(sg * 0.30, 0.0, 0.03), pt(sg * 0.288, 0.018, 0.172), A.get('tray_side', 0.15, 0.07, 'stainless'), MAT, axis='x')
    # ---------------- porttelefon paa sprossen til hoeyre for luka
    ic = A.get('intercom', 0.044, 0.11, 'intercom')
    K.box(main, pt(0.428, 0.70, DF), pt(0.472, 0.81, DF + 0.016), A.get('intercom_side', 0.3, 0.02, 'blackmetal'), MAT, axis='z', c=0 if lod else 0.002)
    K.quad(main, pt(0.45, 0.755, DF + 0.0165), S, Tz, 0.044, 0.11, ic, MAT)
    # ---------------- beslag (blikk) over betongbenken, delt ved skaalbrettet
    fp = [(0.004, 0.0), (-0.090, 0.168), (-0.118, 0.168), (-0.118, 0.165), (-0.092, 0.165), (0.0005, 0.0)]
    for (a, b, nm) in ((-HW, -0.30, 'flash_a'), (0.30, HW, 'flash_b')):
        K.extrude(main, fp, pt(a, 0, 0), S, Tz, D, b - a, A.get(nm, 2.0, perim(fp), 'flashing', dens=400), MAT, tags=['top', 'nose', 'under', 'under', 'under', 'under'])
    # fugemasse rundt karmen mot pussen (sees utenfra)
    if not lod:
        ck = A.get('caulk', 1.0, 0.02, 'caulk')
        for (a, b, U, L) in ((pt(-HW, 0, 0), None, Tz, OH), (pt(HW, 0, 0), None, Tz, OH), (pt(-HW, OH, 0), None, S, OW)):
            if U is Tz:
                sg = -1 if a[1] < O[1] else 1
                pr = [(0.0, 0.0), (0.008, 0.0), (0.0, sg * 0.008)] if sg > 0 else [(0.0, 0.0), (0.0, sg * 0.008), (0.008, 0.0)]
                K.extrude(main, pr, a, Tz, D, S, L, ck, MAT, caps=(False, False))
            else:
                K.extrude(main, [(0.0, 0.0), (0.008, 0.0), (0.0, 0.008)], a, S, Tz, D, L, ck, MAT, caps=(False, False))
    # ---------------- saksegitter: toppskinne og to foldede stabler paa veggen ved siden av aapningen
    tr = A.get('track', 5.0, 0.26, 'blackmetal', dens=380)
    tpf = [(OH + 0.004, 0.0), (OH + 0.056, 0.0), (OH + 0.056, 0.072), (OH + 0.004, 0.072), (OH + 0.004, 0.060), (OH + 0.046, 0.060), (OH + 0.046, 0.012), (OH + 0.004, 0.012)]      # kanal aapen ned
    if lod:
        tpf = K.rect(OH + 0.004, OH + 0.056, 0.0, 0.072)
    K.extrude(main, tpf, pt(-2.50, 0, 0), S, Tz, D, 5.0, tr, MAT)
    bar = A.get('gate_bar', 1.79, 0.11, 'gate')
    link = A.get('gate_link', 0.30, 0.03, 'gatelink')
    riv = A.get('rivet', 0.03, 0.03, 'rivet')
    for sg in (-1, 1):
        for i in range(7):
            sc = sg * (2.313 + i * 0.026)
            w = 0.022 if i == 0 else 0.016
            K.box(main, pt(sc - w / 2, -0.03, 0.020), pt(sc + w / 2, OH + 0.022, 0.052), bar, MAT, axis='z', c=0 if lod else 0.002, caps=(True, False))
            if not lod:
                K.lathe(main, [(0.004, 0.0), (0.011, 0.001), (0.011, 0.011), (0.004, 0.012)], pt(sc, OH + 0.031, 0.030), D, 8, riv, MAT, cap1=True)      # loepehjul i kanalen
                for k in range(5):
                    K.lathe(main, [(0.0055, 0.0), (0.0055, 0.004), (0.003, 0.006)], pt(sc, 0.10 + k * 0.32 + (0.16 if i % 2 else 0), 0.052), D, 6, riv, MAT, cap1=True)
        if True:
            for i in range(6):
                sa, sb = sg * (2.313 + i * 0.026), sg * (2.313 + (i + 1) * 0.026)
                for k in range(5):
                    for dirn in (0, 1):
                        ta = 0.10 + k * 0.32 + (0.16 if i % 2 else 0)
                        tb = ta + 0.16
                        if tb > OH - 0.05:
                            continue
                        a, b = (pt(sa, ta, 0.0545), pt(sb, tb, 0.0545)) if dirn == 0 else (pt(sb, ta, 0.0575), pt(sa, tb, 0.0575))
                        n = np.cross(D, K.unit(b - a)) * 0.006
                        q = [a - n, b - n, b + n, a + n]
                        uq = [(link, 0, 0), (link, 1, 0), (link, 1, 1), (link, 0, 1)]
                        if np.cross(q[1] - q[0], q[3] - q[0]) @ D < 0:
                            q, uq = [q[1], q[0], q[3], q[2]], [uq[1], uq[0], uq[3], uq[2]]
                        main.poly(q, uq, MAT)
    # haspe og hengelaas paa soerstabelens ledestolpe (ved doera)
    pad = A.get('padlock', 0.10, 0.06, 'brass')
    K.box(main, pt(2.285, 0.86, 0.052), pt(2.325, 0.90, 0.058), A.get('hasp', 0.06, 0.05, 'blackmetal'), MAT, axis='y')
    K.box(main, pt(2.288, 0.795, 0.056), pt(2.322, 0.845, 0.074), pad, MAT, axis='z', c=0 if lod else 0.003)
    if not lod:
        K.tube(main, K.fillet([pt(2.296, 0.845, 0.065), pt(2.296, 0.875, 0.065), pt(2.314, 0.875, 0.065), pt(2.314, 0.845, 0.065)], 0.008), 0.0032, 6, MAT, A.get('chrome', 0.1, 0.03, 'chrome'))
    main.ucx = [[(pt(-HW, 0, DB) - O).tolist(), (pt(HW, OH, DF) - O).tolist()], [(pt(-0.30, -0.035, 0) - O).tolist(), (pt(0.30, 0.03, 0.20) - O).tolist()],
                [(pt(-2.50, -0.03, 0.0) - O).tolist(), (pt(-HW, OH + 0.056, 0.075) - O).tolist()], [(pt(HW, -0.03, 0.0) - O).tolist(), (pt(2.50, OH + 0.056, 0.075) - O).tolist()]]

    # ================= heverammen i betalingsluka (egen del, skyves rett opp)
    so = pt(0, 0.006, -0.028)
    sash = K.Part('SM_CalicheLift_StorePaySash', so, [MAT, GLASS], at)
    sw, sh, fr = 0.84, 0.55, 0.030
    sal = A.get('sash_alu', 0.84, 0.10, 'alu', row='sash')
    def sp(s, t, d):
        return so + S * s + Tz * t + D * d
    c = 0 if lod else 0.002
    for (ta, tb) in ((0.0, fr), (sh - fr, sh)):
        K.extrude(sash, K.rect(ta, tb, -0.009, 0.009, c), sp(-sw / 2, 0, 0), S, Tz, D, sw, sal, MAT)
    for sc in (-sw / 2, sw / 2 - fr):
        K.extrude(sash, [(a, b) for (a, b) in K.rect(-0.009, 0.009, 0, fr, c)], sp(sc, fr, 0), Tz, D, S, sh - 2 * fr, sal, MAT, caps=(False, False), u1=(sh - 2 * fr) / 0.84)
    sg_ = G.isl['sash']
    sash.poly([sp(-sw / 2 + fr - 0.004, fr - 0.004, 0), sp(sw / 2 - fr + 0.004, fr - 0.004, 0), sp(sw / 2 - fr + 0.004, sh - fr + 0.004, 0), sp(-sw / 2 + fr - 0.004, sh - fr + 0.004, 0)],
              [(sg_, 0, 0), (sg_, 1, 0), (sg_, 1, 1), (sg_, 0, 1)], GLASS)
    # fingergrep paa innsiden nederst og vrider paa toppen
    K.box(sash, sp(-0.10, 0.004, -0.024), sp(0.10, 0.020, -0.009), A.get('pull', 0.20, 0.07, 'stainless'), MAT, axis='y', c=c)
    K.box(sash, sp(-0.02, sh - 0.022, -0.020), sp(0.02, sh - 0.008, -0.009), A.get('latch', 0.05, 0.05, 'stainless'), MAT, axis='y', c=c)
    sash.ucx = [[[-0.009, -sw / 2, 0.0], [0.009, sw / 2, sh]]]
    sash.notes = dict(moves=True, travel_m=SASH_TRAVEL, travel_axis_w=[0, 0, 1])

    # ================= blindt overlys over inngangsdoera (paa veggen over doors-settets karm)
    dt = K.Part('SM_CalicheLift_StoreDoorTransom', DOOR_PIVOT, [MAT], at)
    z_a, z_b = 2066.555, 2067.845
    y_a, y_b = FLO + 2.287, FLO + 2.287 + 0.38
    da = tw(FX, y_a, z_b)          # nedre hjoerne mot nord; S peker mot soer (z_a)
    wd = z_b - z_a
    def dp(s, t, d):
        return da + S * s + Tz * t + D * d
    f2 = 0.045
    tal = A.get('dtran_h', 1.29, 0.24, 'alu', row='head')
    tav = A.get('dtran_v', 0.30, 0.24, 'alu')
    for (ta, tb) in ((0.0, f2), (0.38 - f2, 0.38)):
        pr = K.rect(ta, tb, 0.0, 0.075, c)
        K.extrude(dt, pr, dp(0, 0, 0), S, Tz, D, wd, tal, MAT)
    for sc in (0.0, wd - f2):
        K.extrude(dt, K.rect(0.0, 0.075, 0, f2, c), dp(sc, f2, 0), Tz, D, S, 0.38 - 2 * f2, tav, MAT, caps=(False, False))
    K.quad(dt, dp(wd / 2, 0.19, 0.050), S, Tz, wd - 2 * f2, 0.38 - 2 * f2, A.get('transom_sign', wd - 2 * f2, 0.38 - 2 * f2, 'transom_sign', dens=900), MAT)
    dc = [(0.384, 0.0), (0.350, 0.115), (0.335, 0.115), (0.335, 0.112), (0.348, 0.112), (0.381, 0.0)]
    K.extrude(dt, dc, dp(-0.03, 0, 0), S, Tz, D, wd + 0.06, A.get('dripcap', 1.35, perim(dc), 'flashing'), MAT, tags=['top', 'nose', 'under', 'under', 'under', 'under'])

    # ================= sparkeplate (inne) og stoetboeyler (ute) som foelger doerbladet
    dg = K.Part('SM_CalicheLift_StoreDoorGuard', DOOR_PIVOT, [MAT], at)
    def lp(xl, yl, zl):
        return DOOR_PIVOT + D * xl + S * yl + Tz * zl
    K.quad(dg, lp(-0.0245, -0.55, 0.135), -S, Tz, 1.06, 0.22, A.get('kick', 1.06, 0.22, 'kick'), MAT)
    chrome = A.get('chrome', 0.1, 0.03, 'chrome')
    for zl in (0.44, 0.70):
        path = K.fillet([lp(0.022, -0.042, zl), lp(0.060, -0.042, zl), lp(0.060, -1.058, zl), lp(0.022, -1.058, zl)], 0.022, 30 if not lod else 90)
        K.tube(dg, path, 0.011, 4 if lod else 8, MAT, chrome, caps=(False, False))
        if not lod:
            for yl in (-0.042, -1.058):
                K.lathe(dg, [(0.019, 0.0), (0.019, 0.004), (0.013, 0.007)], lp(0.0225, yl, zl), D, 10, chrome, MAT)
    dg.notes = dict(moves=True, follows='SM_CalicheLift_DoorFrontLeaf')
    return [main, sash, dt, dg]


def atlases():
    A = K.Atlas(TSET, 2048, 2048, 520.0)
    G = K.Atlas(GSET, 4096, 2048, 890.0, pad=6)
    ww = 4096 - 12
    wh = int(round(ww * OH / OW))
    G.place('window', 6, 6, ww, wh, OW, OH, 'window')
    G.place('sash', 6, wh + 18, 700, 442, 0.788, 0.498, 'sash')
    return A, G


def make():
    A, G = atlases()
    p0 = build(0, A, G)
    p1 = build(1, A, G)
    A.pack()
    G.pack()
    return A, G, p0, p1


# Forhaandsvisninger: (navn, oeye (by x, hoeyde, z), ser mot, synsfelt, natt)
VIEWS = []
