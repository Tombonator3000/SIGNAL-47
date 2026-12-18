"""Maler kartene til storefront (venv-python, ikke Blender) og skriver meshes.json.

  VENV/bin/python paint_storefront.py UTMAPPE

T_CalicheLift_StoreFront_{BC,N,N_DX,R,M}.png (2048): karm, beslag, gitter, brett, overlys, sparkeplate.
T_CalicheLift_StoreGlass_BC.png (4096 x 2048, RGBA): glasset sett utenfra, alfa = hvor mye som ligger paa ruta.
"""
import json
import math
import os
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sfkit as K
import sfpaint as P
import storefront_spec as SP

OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(HERE, 'out')
os.makedirs(OUT, exist_ok=True)
A, G, parts0, parts1 = SP.make()
ALU = P.hexc(0xa3a5a4)
STEEL = P.hexc(0x9a9d9f)
BLACK = np.array([0.045, 0.047, 0.052])


def band(isl, tag):
    """Baandets pikselrader (y0, y1) i oeya."""
    for (va, vb, n, t) in isl.bands or []:
        if t == tag:
            return int(round((1 - vb) * isl.h)), int(round((1 - va) * isl.h))
    return 0, isl.h


def row_mask(isl, y0, y1):
    m = np.zeros((isl.h, isl.w))
    m[max(0, y0):min(isl.h, y1)] = 1
    return m


def paint_frame():
    C = P.Canvas(A, base=ALU, rough=0.4, metal=1.0, seed=1986)
    for nm, isl in A.isl.items():
        k = isl.kind
        if k == 'alu':
            P.metal_island(C, isl, ALU, rough=0.36, streak=0.055, grime=0.2, chalk=0.22)
            vertical = isl.axis is not None and abs(isl.axis[2]) > 0.7
            y0, y1 = band(isl, 'face')
            fm = row_mask(isl, y0, y1)
            if vertical:
                # oppsprut og skitt nederst (u = 0 er bunnen), haandslitasje ved luka paa sprossene ved midtfaget
                P.grime_gradient(C, isl, 'left', isl.w * 0.10, 0.75, metal=0.3)
                if nm in ('mull_b', 'mull_c'):
                    xx = np.linspace(0, 1, isl.w)[None, :]
                    wear = np.exp(-((xx - 0.52) / 0.13) ** 2) * fm * (0.55 + 0.45 * P.noise(isl.h, isl.w, 8, C.rng, 2))
                    C.mix(isl, wear * 0.7, np.clip(ALU * 1.22, 0, 1), rough=0.2, metal=1.0)
                for fx in (0.06, 0.5, 0.94):
                    if fm.any():
                        P.screw(C, isl, fx, 1 - (y0 + y1) / 2 / isl.h, 3.2, rust=0.0)
            else:
                row = isl.meta.get('row')
                if row == 'sill':
                    ty0, ty1 = band(isl, 'top')
                    tm = row_mask(isl, ty0, ty1) * (0.5 + 0.5 * P.noise(isl.h, isl.w, 12, C.rng, 2))
                    C.mix(isl, tm * 0.6, np.array([0.50, 0.43, 0.33]), rough=0.92, metal=0.2)
                    # renner nedover ansiktet fra glasskanten
                    st = P.noise(1, isl.w, 3, C.rng, 2)
                    st = np.clip((np.repeat(st, isl.h, 0) - 0.55) * 5, 0, 1) * fm
                    C.mix(isl, st * 0.45, np.array([0.28, 0.25, 0.21]), rough=0.8, metal=0.4)
                    for fx in (0.08, 0.5, 0.9):       # dreneringshull
                        m = C.shape(isl, lambda d, w, h, fx=fx: d.rounded_rectangle([fx * w - 7, (y0 + y1) / 2 - 2, fx * w + 7, (y0 + y1) / 2 + 2], 2, fill=255))
                        C.mix(isl, m, np.array([0.02, 0.02, 0.02]), rough=0.9, metal=0.0, height=-2.0)
                elif row in ('tran', 'head'):
                    st = P.noise(1, isl.w, 7, C.rng, 2)
                    st = np.clip((np.repeat(st, isl.h, 0) - 0.70) * 5, 0, 1) * fm
                    C.mix(isl, st * 0.16, np.array([0.30, 0.27, 0.23]), rough=0.8, metal=0.5)
                # skjoetene mot de staaende: moerk fuge i hver ende
                e = np.zeros((isl.h, isl.w))
                e[:, :2] = 1
                e[:, -2:] = 1
                C.mix(isl, e, np.array([0.05, 0.05, 0.05]), rough=0.9, metal=0.0, height=-1.5)
        elif k in ('stainless', 'tray', 'kick', 'chrome'):
            base = P.hexc(0xc9cbcc) if k == 'chrome' else STEEL
            C.fill(isl, base, 0.12 if k == 'chrome' else 0.3, 1.0)
            C.tone(isl, 0.06, cell=30)
            br = P.noise(isl.h, 1, 1.2, C.rng, 1)       # boerstet langs u
            sl = C.sl(isl)
            C.bc[sl] *= (1 + (np.repeat(br, isl.w, 1) - 0.5)[..., None] * 0.10)
            C.r[sl] += (np.repeat(br, isl.w, 1) - 0.5) * 0.12
            if k == 'tray':
                y0, y1 = band(isl, 'pan')
                P.scratches(C, isl, 260, 26, np.clip(STEEL * 1.3, 0, 1), 0.6, 0.18, True, region=(0.05, y0 / isl.h, 0.95, y1 / isl.h))
                pm = row_mask(isl, y0, y1)
                yy = np.linspace(0, 1, isl.h)[:, None]
                xx = np.linspace(0, 1, isl.w)[None, :]
                corner = np.clip(1 - np.minimum(np.minimum(xx, 1 - xx) * isl.w, np.minimum(np.abs(yy * isl.h - y0), np.abs(y1 - yy * isl.h))) / 14.0, 0, 1) * pm
                C.mix(isl, corner * 0.7 * (0.4 + 0.6 * P.noise(isl.h, isl.w, 6, C.rng, 2)), np.array([0.16, 0.14, 0.11]), rough=0.9, metal=0.1)
                wear = np.exp(-((xx - 0.5) / 0.22) ** 2) * pm
                C.mix(isl, wear * 0.35, np.clip(STEEL * 1.25, 0, 1), rough=0.16)
            if k == 'kick':
                # stoevelmerker: moerke gummistriper og blankslitt felt nederst mot laaskanten
                P.scratches(C, isl, 45, 60, np.array([0.06, 0.06, 0.06]), 0.4, 0.6, True, region=(0.0, 0.45, 1.0, 1.0), height=0.0)
                P.scratches(C, isl, 300, 30, np.clip(STEEL * 1.3, 0, 1), 0.5, 0.15, True)
                P.grime_gradient(C, isl, 'bottom', isl.h * 0.25, 0.55, metal=0.4)
                for fx in (0.03, 0.27, 0.5, 0.73, 0.97):
                    for fy in (0.1, 0.9):
                        P.screw(C, isl, fx, fy, 3.5)
        elif k in ('blackmetal', 'gate', 'gatelink', 'rivet'):
            C.fill(isl, BLACK, 0.5, 0.0)
            C.tone(isl, 0.25, cell=20)
            dust = P.noise(isl.h, isl.w, 30, C.rng, 3)
            C.mix(isl, np.clip(dust - 0.45, 0, 1) * 0.5, np.array([0.33, 0.29, 0.23]), rough=0.9)
            chip = np.clip((P.noise(isl.h, isl.w, 5, C.rng, 2) - 0.70) * 9, 0, 1) * C.edge_mask(isl, 7)
            C.mix(isl, chip, np.array([0.40, 0.38, 0.36]), rough=0.4, metal=1.0, height=-0.5)
            if k == 'gate':
                # rust nederst (u = 0) og blankslitt der gitteret tas i (midt paa)
                P.grime_gradient(C, isl, 'left', isl.w * 0.07, 0.8, col=(0.36, 0.19, 0.09), rough=0.85)
                rs = np.clip((P.noise(isl.h, isl.w, 4, C.rng, 2) - 0.72) * 8, 0, 1)
                C.mix(isl, rs * 0.7, np.array([0.38, 0.20, 0.10]), rough=0.85)
            if k == 'gatelink':
                C.fill(isl, BLACK * 1.25, 0.5, 0.0)
                for fx in (0.035, 0.965):
                    P.screw(C, isl, fx, 0.5, isl.h * 0.28, col=(0.30, 0.30, 0.31), slot=False, rust=0.0)
            if k == 'rivet':
                C.fill(isl, np.array([0.20, 0.20, 0.21]), 0.45, 1.0)
            if nm == 'track':
                P.grime_gradient(C, isl, 'bottom', 8, 0.5, col=(0.36, 0.19, 0.09))
        elif k == 'flashing':
            C.fill(isl, P.hexc(0x8f9496), 0.5, 1.0)
            sp = P.noise(isl.h, isl.w, 9, C.rng, 2)
            C.bc[C.sl(isl)] *= (0.9 + 0.2 * sp[..., None])
            y0, y1 = band(isl, 'top')
            tm = row_mask(isl, y0, y1)
            C.mix(isl, tm * (0.08 + 0.3 * P.noise(isl.h, isl.w, 26, C.rng, 3)), np.array([0.55, 0.50, 0.42]), rough=0.9, metal=0.5)
            st = P.noise(1, isl.w, 5, C.rng, 2)
            st = np.clip((np.repeat(st, isl.h, 0) - 0.5) * 4, 0, 1) * tm * np.linspace(1, 0.2, isl.h)[:, None]
            C.mix(isl, st * 0.25, np.array([0.80, 0.80, 0.78]), rough=0.8, metal=0.6)
            ny0, ny1 = band(isl, 'nose')
            C.mix(isl, row_mask(isl, ny0, ny1) * 0.4 * P.noise(isl.h, isl.w, 6, C.rng, 2), np.array([0.36, 0.20, 0.10]), rough=0.85, metal=0.3)
            for fx in np.linspace(0.04, 0.96, 6):
                P.screw(C, isl, fx, 1 - (y0 + (y1 - y0) * 0.12) / isl.h, 3.5, rust=0.6)
        elif k == 'caulk':
            C.fill(isl, P.hexc(0xb9b4a6), 0.92, 0.0)
            C.tone(isl, 0.2, cell=8)
            P.scratches(C, isl, 40, 5, np.array([0.2, 0.19, 0.17]), 0.7, 0.9, False)
        elif k == 'brass':
            C.fill(isl, P.hexc(0x9a7b3c), 0.35, 1.0)
            C.tone(isl, 0.2, cell=10)
            m = C.shape(isl, lambda d, w, h: d.ellipse([w * 0.5 - 5, h * 0.62 - 5, w * 0.5 + 5, h * 0.62 + 5], fill=255))
            C.mix(isl, m, np.array([0.7, 0.7, 0.68]), rough=0.3, metal=1.0)
            C.text(isl, 'HARDENED', 'narrow', isl.h * 0.16, np.array([0.3, 0.22, 0.08]), pos=(0.5, 0.3), height=-0.5)
        elif k == 'intercom':
            C.fill(isl, STEEL, 0.32, 1.0)
            C.tone(isl, 0.08)
            def holes(d, w, h):
                for iy in range(-4, 5):
                    for ix in range(-4, 5):
                        if ix * ix + iy * iy <= 17:
                            cx, cy = w * 0.5 + ix * w * 0.085, h * 0.30 + iy * w * 0.085
                            d.ellipse([cx - 1.1, cy - 1.1, cx + 1.1, cy + 1.1], fill=255)
            C.mix(isl, C.shape(isl, holes), np.array([0.02, 0.02, 0.02]), rough=0.9, metal=0.0, height=-1.5)
            b = C.shape(isl, lambda d, w, h: d.ellipse([w * 0.5 - w * 0.2, h * 0.70 - w * 0.2, w * 0.5 + w * 0.2, h * 0.70 + w * 0.2], fill=255))
            C.mix(isl, b, np.array([0.55, 0.07, 0.05]), rough=0.4, metal=0.0, height=1.0)
            C.text(isl, 'PUSH TO TALK', 'narrow', isl.w * 0.15, np.array([0.05, 0.05, 0.05]), pos=(0.5, 0.86), metal=0.0)
            for (fx, fy) in ((0.12, 0.04), (0.88, 0.04), (0.12, 0.96), (0.88, 0.96)):
                P.screw(C, isl, fx, fy, 1.6)
        elif k == 'transom_sign':
            paint_transom(C, isl)
    C.save(OUT, SP.TSET, normal_scale=2.2)
    return C


def paint_transom(C, isl):
    """Bakmalt glass over doera: skiltmalerens AIR CONDITIONED med istapper."""
    green = P.hexc(0x0f3a34)
    C.fill(isl, green, 0.07, 0.0)
    C.tone(isl, 0.12, cell=60)
    cream = P.hexc(0xf0e6c4)
    ice = P.hexc(0xbfe6f2)
    w, h = isl.w, isl.h
    bd = C.shape(isl, lambda d, w, h: (d.rounded_rectangle([10, 10, w - 10, h - 10], 16, outline=255, width=4), d.rounded_rectangle([20, 20, w - 20, h - 20], 10, outline=255, width=1)))
    C.mix(isl, bd, P.hexc(0xc9a548), rough=0.25, metal=0.6)
    m = C.text(isl, 'AIR CONDITIONED', 'bookd', h * 0.36, ice, pos=(0.5, 0.60), shadow=(P.hexc(0x05201c), 4, 5), spacing=2)
    # istapper under bokstavene
    yy, xx = np.mgrid[0:h, 0:w]
    cols = m.sum(0) > 2
    base_y = np.where(m.any(1))[0].max() if m.any() else int(h * 0.5)
    rng = np.random.default_rng(86)
    ic = np.zeros((h, w))
    x = 0
    while x < w:
        if cols[x] and rng.random() < 0.5:
            L = rng.uniform(0.05, 0.16) * h
            wd = rng.uniform(3, 6)
            t = np.clip((yy - base_y + 3) / L, 0, 1)
            ic = np.maximum(ic, ((np.abs(xx - x) < wd * (1 - t)) & (yy >= base_y - 3) & (yy < base_y + L)).astype(float))
            x += int(wd * 2 + rng.integers(3, 14))
        else:
            x += 1
    C.mix(isl, ic, np.array([0.93, 0.98, 1.0]), rough=0.1)
    C.text(isl, "COME IN  •  IT'S COOL INSIDE", 'bookman', h * 0.15, cream, pos=(0.5, 0.20))
    # malingen flasser i kantene (moerkt bak)
    fl = np.clip((P.noise(h, w, 7, C.rng, 3) - 0.60) * 8, 0, 1) * C.edge_mask(isl, 26, 14)
    C.mix(isl, fl, np.array([0.03, 0.03, 0.03]), rough=0.2)
    # stoev utenpaa glasset
    C.mix(isl, 0.18 * P.noise(h, w, 40, C.rng, 3), np.array([0.6, 0.55, 0.46]), rough=0.5)


def paint_glass():
    C = P.Canvas(G, base=(0.80, 0.84, 0.83), rough=0.06, metal=0.0, alpha=True, seed=86)
    win, sash = G.isl['window'], G.isl['sash']
    w, h = win.w, win.h
    ppm = w / SP.OW
    rng = C.rng
    dustc = np.array([0.46, 0.42, 0.35])
    C.fill(win, np.array([0.80, 0.84, 0.83]))
    C.fill(sash, np.array([0.80, 0.84, 0.83]))
    alpha = 0.035 + 0.02 * P.noise(h, w, 120, rng, 4)
    C.a[C.sl(win)] = alpha
    # tynn stoevhinne med toerkespor (store buer der fila har gaatt)
    yy, xx = np.mgrid[0:h, 0:w]
    arcs = np.zeros((h, w))
    for _ in range(26):
        cx, cy, r = rng.uniform(0, w), rng.uniform(h * 0.2, h * 1.6), rng.uniform(0.3, 1.1) * ppm
        d = np.abs(np.hypot(xx - cx, yy - cy) - r)
        arcs += np.exp(-(d / (0.035 * ppm)) ** 2) * rng.uniform(-1, 1)
    C.mix(win, np.clip(0.10 + 0.05 * arcs, 0, 0.3), dustc, rough=0.45, alpha=0.09)
    edges = [-SP.HW + SP.FACE] + [m + sg * SP.FACE / 2 for m in SP.MULL for sg in (-1, 1)] + [SP.HW - SP.FACE]
    bays = [(edges[2 * i], edges[2 * i + 1]) for i in range(5)]

    def px(s, t):
        return (s + SP.HW) / SP.OW * w, (1 - t / SP.OH) * h

    # stoev som samler seg nederst og i hjoernene av hver rute
    for bi, (s0, s1) in enumerate(bays):
        for (t0, t1) in ((SP.T_TRANSOM[1], SP.T_HEAD), ((SP.HATCH_RAIL[1] if bi == 2 else SP.FACE), SP.T_TRANSOM[0])):
            x0, y1 = px(s0, t0)
            x1, y0 = px(s1, t1)
            x0, x1, y0, y1 = int(x0), int(x1), int(y0), int(y1)
            ph, pw = y1 - y0, x1 - x0
            gy, gx = np.mgrid[0:ph, 0:pw]
            n = P.noise(ph, pw, 40, rng, 3)
            bottom = np.clip(1 - (ph - 1 - gy) / (0.11 * ppm * (0.4 + 1.2 * n)), 0, 1) ** 1.6
            side = np.clip(1 - np.minimum(gx, pw - 1 - gx) / (0.035 * ppm * (0.4 + n)), 0, 1) ** 2
            top = np.clip(1 - gy / (0.02 * ppm), 0, 1) ** 2
            m = np.zeros((h, w))
            m[y0:y1, x0:x1] = np.clip(bottom * 0.75 + side * 0.4 + top * 0.3, 0, 0.85)
            C.mix(win, m, dustc, rough=0.8, alpha=0.5)
    # falmet tilbudsskrift (vannfarge som er vasket halvveis bort)
    def ghost(text, s, t, cap_m, ang, col, op):
        f = (0.5 + (s / SP.OW), t / SP.OH)
        m = C.mask_text(win, text, 'sans', cap_m * ppm / 0.72, pos=f, angle=ang)
        m = m * np.clip(P.noise(h, w, 16, rng, 3) * 1.9 - 0.45, 0, 1)
        C.mix(win, m * op, col, rough=0.7, alpha=0.75)
    ghost('SALE', (bays[1][0] + bays[1][1]) / 2, 0.36, 0.15, 7, np.array([0.80, 0.78, 0.74]), 0.22)
    ghost('CASE SODA 5.99', (bays[1][0] + bays[1][1]) / 2, 0.18, 0.05, 7, np.array([0.80, 0.68, 0.26]), 0.2)
    ghost('COLD POP', (bays[3][0] + bays[3][1]) / 2, 0.33, 0.09, -4, np.array([0.80, 0.78, 0.74]), 0.18)
    ghost('2 FOR 89¢', (bays[3][0] + bays[3][1]) / 2, 0.19, 0.07, -4, np.array([0.78, 0.38, 0.30]), 0.18)
    # teipmerker og skygge etter en plakat (renere glass der den hang) i nordfaget
    s0, s1 = bays[0]
    pc = ((s0 + s1) / 2 - 0.05, 0.44)
    pw_, ph_ = 0.43, 0.56
    x0, y0 = px(pc[0] - pw_ / 2, pc[1] + ph_ / 2)
    x1, y1 = px(pc[0] + pw_ / 2, pc[1] - ph_ / 2)
    m = C.shape(win, lambda d, w_, h_: d.rectangle([x0, y0, x1, y1], fill=255), blur=1.5)
    C.a[C.sl(win)] = C.a[C.sl(win)] * (1 - 0.45 * m)
    ed = C.shape(win, lambda d, w_, h_: d.rectangle([x0, y0, x1, y1], outline=255, width=3), blur=2.5)
    C.mix(win, ed * 0.5, dustc, rough=0.8, alpha=0.5)
    tape = np.array([0.80, 0.72, 0.46])
    def tapes(d, w_, h_):
        for (tx, ty, a) in ((x0, y0, 40), (x1, y0, -42), (x0, y1, -38), (x1, y1, 44), ((x0 + x1) / 2, y0, 3)):
            c, s_ = math.cos(math.radians(a)), math.sin(math.radians(a))
            L, B = 0.035 * ppm, 0.009 * ppm
            d.polygon([(tx + c * L * i + s_ * B * j, ty - s_ * L * i + c * B * j) for (i, j) in ((-1, -1), (1, -1), (1, 1), (-1, 1))], fill=255)
    C.mix(win, C.shape(win, tapes, blur=0.6), tape, rough=0.35, alpha=0.78)
    # loese teiprester ved luka og i soerfaget
    def bits(d, w_, h_):
        r2 = np.random.default_rng(5)
        for (s, t) in ((0.30, 0.78), (-0.33, 1.02), (1.62, 0.95), (2.05, 0.62), (-1.9, 1.15), (0.18, 1.2)):
            tx, ty = px(s, t)
            a = r2.uniform(-0.5, 0.5)
            L, B = r2.uniform(0.012, 0.03) * ppm, 0.009 * ppm
            c, s_ = math.cos(a), math.sin(a)
            d.polygon([(tx + c * L * i + s_ * B * j, ty - s_ * L * i + c * B * j) for (i, j) in ((-1, -1), (1, -1), (1, 1), (-1, 1))], fill=255)
    C.mix(win, C.shape(win, bits, blur=0.6), tape, rough=0.35, alpha=0.7)
    # haandavtrykk: over luka (folk lener seg mot glasset) og i faget naermest doera (kikker inn)
    def hand(cx, cy, sc, rot, mirror):
        im = Image.new('L', (w, h), 0)
        d = ImageDraw.Draw(im)
        c, s_ = math.cos(rot), math.sin(rot)
        def el(ox, oy, rx, ry):
            ox *= mirror
            X, Y = cx + (ox * c - oy * s_) * sc, cy + (ox * s_ + oy * c) * sc
            d.ellipse([X - rx * sc, Y - ry * sc, X + rx * sc, Y + ry * sc], fill=255)
        # haandflate (to puter), fire lange fingre i tre ledd og tommel: som et avtrykk av en flat haand mot glass
        el(-0.016, 0.030, 0.024, 0.034)
        el(0.018, 0.034, 0.020, 0.030)
        el(0.0, 0.004, 0.036, 0.016)
        for (fx, top, w_) in ((-0.034, -0.092, 0.0080), (-0.012, -0.108, 0.0085), (0.011, -0.104, 0.0085), (0.032, -0.086, 0.0075)):
            L = (-0.018 - top)
            for j in range(3):
                cy_ = -0.018 - L * (j + 0.5) / 3
                el(fx * (1 + 0.04 * j), cy_, w_, L / 6 * 0.86)
        el(0.056, 0.012, 0.010, 0.020)
        el(0.066, -0.016, 0.009, 0.016)
        im = im.filter(ImageFilter.GaussianBlur(2.2))
        m = np.asarray(im, float) / 255.0
        return m * np.clip(P.noise(h, w, 9, rng, 2) * 1.5 - 0.15, 0, 1)
    for (s, t, rot, mir, op) in ((0.16, 0.86, 0.15, 1, 0.36), (-0.17, 0.84, -0.2, -1, 0.3), (0.02, 1.02, 0.05, 1, 0.2), (1.72, 0.92, 0.3, 1, 0.3), (1.98, 0.90, -0.25, -1, 0.3),
                              (1.86, 1.02, 0.0, 1, 0.2), (-0.95, 0.75, 0.4, 1, 0.25), (0.33, 0.70, -0.5, -1, 0.3)):
        cx, cy = px(s, t)
        C.mix(win, hand(cx, cy, ppm, rot, mir) * op, np.array([0.62, 0.62, 0.60]), rough=0.3, alpha=0.3)
    # pannemerke i soerfaget (noen har lent seg inntil)
    cx, cy = px(1.85, 0.99)
    sm = np.exp(-(((xx - cx) / (0.06 * ppm)) ** 2 + ((yy - cy) / (0.03 * ppm)) ** 2)) * np.clip(P.noise(h, w, 6, rng, 2) * 1.5 - 0.2, 0, 1)
    C.mix(win, sm * 0.3, np.array([0.86, 0.86, 0.84]), rough=0.3, alpha=0.45)
    # skiltmalerens tekst i overlysene (malt paa innsiden, leses utenfra)
    cream, shadow, gold = P.hexc(0xf2e4b8), P.hexc(0x6e1a14), P.hexc(0xc79a3a)
    words = ['GROCERIES', 'COLD DRINKS', 'NIGHT WINDOW', 'ICE & SNACKS', 'MOTOR OIL']
    for (s0, s1), word in zip(bays, words):
        sc_, tc = (s0 + s1) / 2, (SP.T_TRANSOM[1] + SP.T_HEAD) / 2
        # overlysene er malt moerkegroenne paa innsiden (som overlyset over doera); malingen er tynnslitt og flasser i kantene
        bx0, by1 = px(s0, SP.T_TRANSOM[1])
        bx1, by0 = px(s1, SP.T_HEAD)
        bm = C.shape(win, lambda d, w_, h_: d.rectangle([bx0, by0, bx1, by1], fill=255))
        thin = 0.80 + 0.14 * P.noise(h, w, 30, rng, 3) - 0.6 * np.clip((P.noise(h, w, 8, rng, 3) - 0.70) * 6, 0, 1)
        C.mix(win, bm, P.hexc(0x0f3a34), rough=0.2, alpha=0.0)
        C.a[C.sl(win)] = np.where(bm > 0.5, np.clip(thin, 0.15, 0.95), C.a[C.sl(win)])
        size = 0.125 * ppm / 0.70
        from PIL import ImageFont
        f = ImageFont.truetype(P.FONTS['bookman'], int(size))
        tl = ImageDraw.Draw(Image.new('L', (8, 8))).textlength(word, font=f)
        size *= min(1.0, (s1 - s0 - 0.09) * ppm / tl)
        pos = (0.5 + sc_ / SP.OW, (tc + 0.012) / SP.OH)
        flake = 1 - 0.85 * np.clip((P.noise(h, w, 9, rng, 3) - 0.66) * 7, 0, 1)
        sh = C.mask_text(win, word, 'bookman', size, pos=(pos[0] + 5.0 / w, pos[1] - 5.0 / h))
        C.mix(win, sh * flake, shadow, rough=0.35, alpha=0.95)
        m = C.mask_text(win, word, 'bookman', size, pos=pos)
        C.mix(win, m * flake, cream, rough=0.3, alpha=0.97)
        xa, ya = px(s0 + 0.06, tc - 0.085)
        xb, _ = px(s1 - 0.06, tc - 0.085)
        ln = C.shape(win, lambda d, w_, h_: (d.line([xa, ya, xb, ya], fill=255, width=5), d.ellipse([(xa + xb) / 2 - 9, ya - 9, (xa + xb) / 2 + 9, ya + 9], fill=255)))
        C.mix(win, ln * flake, gold, rough=0.3, alpha=0.95)
    # heveramma: fingermerker nederst, riper
    C.a[C.sl(sash)] = 0.035 + 0.02 * P.noise(sash.h, sash.w, 60, rng, 3)
    gy, gx = np.mgrid[0:sash.h, 0:sash.w]
    sm = np.exp(-(((gx - sash.w * 0.5) / (sash.w * 0.3)) ** 2 + ((gy - sash.h * 0.85) / (sash.h * 0.16)) ** 2)) * np.clip(P.noise(sash.h, sash.w, 7, rng, 3) * 1.8 - 0.4, 0, 1)
    C.mix(sash, sm * 0.4, np.array([0.62, 0.62, 0.60]), rough=0.3, alpha=0.25)
    P.scratches(C, sash, 60, 90, np.array([0.7, 0.7, 0.7]), 0.3, 0.4, True)
    sc = C.shape(sash, lambda d, w_, h_: [d.line([np.random.default_rng(i).uniform(0, w_), np.random.default_rng(i + 50).uniform(0, h_), np.random.default_rng(i).uniform(0, w_) + 80, np.random.default_rng(i + 50).uniform(0, h_) + 6], fill=255, width=1) for i in range(40)])
    C.mix(sash, sc * 0.3, np.array([0.7, 0.7, 0.7]), alpha=0.25)
    C.save(OUT, SP.GSET, alpha_into_bc=True)
    for suf in ('_N', '_N_DX', '_R', '_M'):          # glasset trenger bare BC med alfa (og ruhet til forhaandsvisningen)
        if suf != '_R':
            os.remove(os.path.join(OUT, SP.GSET + suf + '.png'))
    return C


paint_frame()
paint_glass()
rep = K.write(os.path.join(OUT, 'meshes.json'), SP.NAME, parts0, parts1, [A, G], {SP.MAT: A, SP.GLASS: G})
tot0 = sum(p['tris'] for p in rep['lod0'])
tot1 = sum(p['tris'] for p in rep['lod1'])
summary = dict(parts={p['name']: [p['tris'], q['tris']] for p, q in zip(rep['lod0'], rep['lod1'])}, total=[tot0, tot1], atlas_fill={a.name: round(a.fill, 3) for a in (A, G)}, texts=K.SAID)
json.dump(summary, open(os.path.join(OUT, 'paint_report.json'), 'w'), indent=1)
print(json.dumps(summary, indent=1))
