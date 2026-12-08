"""Trykkarket for stempelur, kort og kortstativ. Kjoeres i venv (Pillow), ikke i Blender:
  <venv>/bin/python paint_clock.py UTMAPPE/work
"""
import sys, math, random
import sheet as S
import clock_spec as C

work = sys.argv[1]
sh = S.Sheet()
CREAM = (222, 214, 184, 255)
INK = (30, 28, 26, 255)
GRIME = (40, 34, 26, 255)
BARE = (150, 150, 146, 255)
RUST = (104, 58, 28, 255)
mm = 1000.

# -- urskive ----------------------------------------------------------------------------
D = C.DIAL_R * 2 * mm
p = sh.panel('dial', D, D)
c = D / 2
p.fill((24, 24, 22, 255))
for i in range(18):                                      # gulnet mot kanten
    t = i / 17
    r = c - t * c
    p.circle(c, c, r, fill=(int(196 + 30 * t), int(184 + 34 * t), int(140 + 54 * t), 255))
p.circle(c, c, 82, outline=INK, width=.5); p.circle(c, c, 75.5, outline=INK, width=.3)
for m in range(60):
    a = math.radians(90 - m * 6)
    r0 = 75.5 if m % 5 else 73.5
    p.line([(c + r0 * math.cos(a), c + r0 * math.sin(a)), (c + 82 * math.cos(a), c + 82 * math.sin(a))], fill=INK,
           width=1.7 if m % 5 == 0 else .45)
for h in range(1, 13):
    a = math.radians(90 - h * 30)
    p.text(str(h), c + 61 * math.cos(a), c + 61 * math.sin(a), 10.5, 'gothic', fill=INK)
p.text(C.BRAND, c, c + 30, 4.4, 'gothic', fill=INK, track=1.0)
p.text('ELECTRIC TIME RECORDER', c, c + 22.5, 1.7, 'sansb', fill=INK, track=.4)
p.text('SERIES 60', c, c - 26, 2.0, 'sansb', fill=(150, 30, 24, 255), track=.5)
p.text('MADE IN U.S.A.', c, c - 33, 1.3, 'sansb', fill=INK, track=.3)
rng = random.Random(11)
for i in range(46):                                      # fluemerker og fukt under glasset
    a, r = rng.uniform(0, 6.28), rng.uniform(20, 84)
    p.blob(c + r * math.cos(a), c + r * math.sin(a), rng.uniform(.3, 1.1), rng.uniform(.3, .9), (90, 66, 30, 255), blur=.4, opacity=.45)
p.blob(c - 30, c - 58, 30, 14, (120, 90, 40, 255), blur=9, opacity=.22)
p.circle(c, c, 3.2, fill=(20, 20, 20, 255))

# -- front ------------------------------------------------------------------------------
W, H = C.CASE['w'] * mm, (C.CASE['z1'] - C.CASE['z0']) * mm
p = sh.panel('front', W, H)
cx, cy = W / 2, -C.CASE['z0'] * mm                       # urskivas sentrum (130, 230)
# merkeskilt
x0, y0, x1, y1 = 72, 97, 188, 123
p.rect(x0, y0, x1, y1, fill=(18, 18, 18, 255), outline=(170, 160, 120, 255), width=.5, h=150, r=1.5)
p.text(C.BRAND, cx, y1 - 9.5, 7.0, 'gothic', fill=(206, 190, 130, 255), track=1.6, h=176)
p.text('TIME RECORDER CO.  ·  DAYTON, OHIO', cx, y0 + 5, 1.9, 'sansb', fill=(206, 190, 130, 255), track=.4)
for sx in (x0 + 4, x1 - 4):
    p.screw(sx, (y0 + y1) / 2, 1.3, c=(170, 160, 120, 255))
# inn/ut-velger
sy = cy + C.SELECT['z'] * mm
xs = [cx + (C.SELECT['x0'] + i * C.SELECT['step']) * mm for i in range(C.SELECT['n'])]
p.rect(xs[0] - 9, sy - 3.2, xs[-1] + 9, sy + 3.2, fill=(10, 10, 10, 255), outline=(150, 150, 146, 255), width=.5, h=70, r=3.2)
for i, x in enumerate(xs):
    p.text('IN' if i % 2 == 0 else 'OUT', x, sy - 9, 2.6, 'sansb', fill=CREAM)
    p.line([(x, sy - 5.6), (x, sy - 3.8)], fill=CREAM, width=.5)
for j, lab in enumerate(('MORNING', 'AFTERNOON', 'EXTRA')):
    xm = (xs[2 * j] + xs[2 * j + 1]) / 2
    p.text(lab, xm, sy + 9.5, 1.9, 'sansb', fill=CREAM, track=.3)
    p.line([(xs[2 * j] - 6, sy + 6), (xs[2 * j] - 6, sy + 7.2), (xs[2 * j + 1] + 6, sy + 7.2), (xs[2 * j + 1] + 6, sy + 6)], fill=CREAM,
           width=.35)
p.blob(xs[0], sy, 15, 11, GRIME, blur=4, opacity=.42)    # fingre ved knotten
p.scratches(22, xs[0] - 8, sy - 2.5, xs[-1] + 8, sy + 2.5, BARE, seed=2, lmin=3, lmax=14, ang=0, spread=3, width=.15)
lx, ly = cx + C.LOCK[0] * mm, cy + C.LOCK[1] * mm
p.scratches(26, lx - 9, ly - 13, lx + 9, ly + 4, BARE, seed=8, lmin=2, lmax=8, ang=70, spread=40, width=.12, h=118)  # noekkelknippet
p.blob(lx, ly - 4, 10, 12, GRIME, blur=4, opacity=.25)
# bruksanvisning: svart plate med hvit skrift
x0, y0, x1, y1 = 28, 24, 232, 52
p.rect(x0, y0, x1, y1, fill=(16, 16, 16, 255), outline=(200, 200, 196, 255), width=.4, h=146, r=1)
for i, line in enumerate(('1   SET POINTER TO  IN  OR  OUT', '2   DROP CARD IN SLOT - PRINTED SIDE OUT', '3   PULL LEVER DOWN ONCE')):
    p.text(line, x0 + 8, y1 - 6.2 - i * 8.2, 2.5, 'sansb', fill=(226, 226, 220, 255), anchor='lm', track=.25)
for sx, sy2 in ((x0 + 3, y0 + 3), (x1 - 3, y0 + 3), (x0 + 3, y1 - 3), (x1 - 3, y1 - 3)):
    p.circle(sx, sy2, .9, fill=(190, 190, 186, 255), h=165)
# typeskilt nederst
x0, y0, x1, y1 = 150, 7, 250, 18
p.rect(x0, y0, x1, y1, fill=(170, 170, 164, 255), outline=(60, 60, 58, 255), width=.25, h=140, r=.6)
p.text('MODEL 60-C    SER. 60-1183', (x0 + x1) / 2, y1 - 3.4, 1.7, 'mono', fill=INK)
p.text('115 V   60 CY   12 W', (x0 + x1) / 2, y0 + 3.0, 1.7, 'mono', fill=INK)
# Dymo-stripe over skiva, litt skjev
lay, d = p.layer()
p.text('NO PUNCH  -  NO PAY', 0, 0, 1, fill=None)
x0, y0, x1, y1 = 66, 338, 194, 347.5
p.poly([(x0, y0 + 1.2), (x1, y0 - .6), (x1, y1 - .6), (x0, y1 + 1.2)], fill=(132, 22, 20, 255), h=140)
p.text('NO PUNCH  -  NO PAY', cx, (y0 + y1) / 2 + .3, 4.2, 'mono', fill=(236, 226, 214, 255), rot=-.8, track=.5, h=172)
for cxs, cys, a in ((10, 350, 20), (250, 350, 100), (10, 10, 60), (250, 10, 150)):
    p.screw(cxs, cys, 2.4, rust=RUST if cys < 100 else None, slot_ang=a)
p.blob(cx, 4, W / 2 - 16, 4, GRIME, blur=3, opacity=.3)
p.blob(W - 14, 150, 9, 44, GRIME, blur=6, opacity=.30)   # haanda som tar spaken stryker kanten
p.scratches(40, 6, 4, W - 6, 22, (120, 122, 118, 110), seed=5, lmin=2, lmax=10, ang=0, spread=25, h=118)

# -- hoeyre side: spaken ------------------------------------------------------------------
SW = C.CASE['d'] * mm
p = sh.panel('side_r', SW, H)
px, py = (C.LEVER['y'] + C.CASE['d']) * mm, (C.LEVER['z'] - C.CASE['z0']) * mm
p.rect(px - 24, py - 24, px + 24, py + 24, fill=(160, 160, 154, 255), outline=(50, 50, 48, 255), width=.4, h=146, r=3)
for sx in (-19, 19):
    for sy2 in (-19, 19):
        p.screw(px + sx, py + sy2, 1.6, slot_ang=30 + sx + sy2)
pts = [(px - 64 * math.cos(math.radians(a)), py + 64 * math.sin(math.radians(a))) for a in range(18, -34, -4)]
p.line(pts, fill=CREAM, width=1.1)
ex, ey = pts[-1]
p.poly([(ex - 4.5, ey + 2.0), (ex + 3.2, ey + 3.4), (ex + .6, ey - 5.0)], fill=CREAM)
p.text('PULL', px - 46, py + 34, 3.6, 'sansb', fill=CREAM, track=.8)
p.blob(px - 40, py + 6, 30, 34, GRIME, blur=9, opacity=.36)
lay, d = p.layer()                                       # blankslitt bue der fingrene foelger spaken
d.arc(p.box(px - 58, py - 58, px + 58, py + 58), 150, 215, fill=(150, 152, 148, 150), width=int(5 * p.ppm))
p.comp(lay, 2.2, .55)
for i in range(6):                                       # ventilasjon bak
    y = 250 + i * 7
    p.rect(104, y, 150, y + 2.8, fill=(10, 10, 10, 240), h=58, r=1.2)
    p.line([(105, y + 3.4), (149, y + 3.4)], fill=(240, 240, 230, 60), width=.35, h=176)
p.blob(SW / 2, 4, SW / 2 - 10, 4, GRIME, blur=3, opacity=.3)
p.line([(13, 2), (13, H - 2)], fill=(18, 22, 18, 230), width=.5, h=84)       # doerfugen

# -- venstre side: inventarmerke ---------------------------------------------------------
p = sh.panel('side_l', SW, H)
for i in range(6):
    y = 250 + i * 7
    p.rect(15, y, 61, y + 2.8, fill=(10, 10, 10, 240), h=58, r=1.2)
    p.line([(16, y + 3.4), (60, y + 3.4)], fill=(240, 240, 230, 60), width=.35, h=176)
x0, y0, x1, y1 = 62, 92, 132, 124
p.rect(x0, y0, x1, y1, fill=(216, 208, 180, 255), outline=(90, 84, 70, 255), width=.3, r=1)
p.text('PROPERTY OF', (x0 + x1) / 2, y1 - 5, 2.0, 'sansb', fill=INK, track=.4)
p.text('CALICHE SERVICE', (x0 + x1) / 2, y1 - 12.5, 3.2, 'narrowb', fill=(140, 28, 22, 255), track=.3)
p.text('ASSET  No.  0112', (x0 + x1) / 2, y0 + 10, 2.4, 'mono', fill=INK)
p.text('DO NOT REMOVE', (x0 + x1) / 2, y0 + 3.6, 1.5, 'sansb', fill=INK, track=.3)
p.blob(x0 + 8, y0 + 4, 9, 6, GRIME, blur=3, opacity=.3)
p.blob(SW / 2, 4, SW / 2 - 10, 4, GRIME, blur=3, opacity=.3)
p.line([(SW - 13, 2), (SW - 13, H - 2)], fill=(18, 22, 18, 230), width=.5, h=84)

# -- topp: slitasje rundt kortspalten ----------------------------------------------------
TD = C.CASE['d'] * mm
p = sh.panel('top', W, TD)
p.line([(2, 13), (W - 2, 13)], fill=(18, 22, 18, 230), width=.5, h=84)
ty = (C.THROAT['y'] + C.CASE['d']) * mm
p.blob(cx, ty - 22, 62, 12, GRIME, blur=6, opacity=.34)
p.scratches(70, cx - 56, ty - 30, cx + 56, ty - 14, BARE, seed=4, lmin=3, lmax=16, ang=90, spread=14, width=.13, h=116)
p.scratches(30, cx - 56, ty + 14, cx + 56, ty + 28, BARE, seed=7, lmin=2, lmax=9, ang=90, spread=22, width=.12, h=118)
lay, d = p.layer()                                       # ring etter en kaffekopp
d.ellipse(p.box(196 - 34, 118 - 34, 196 + 34, 118 + 34), outline=(52, 34, 16, 255), width=int(2.2 * p.ppm))
p.comp(lay, .9, .34)


# -- kort ---------------------------------------------------------------------------------
def card(name, hgt, who=None, num=None, used=False, stamp=None, strike=False):
    """Stemplingskort 86 x 229. hgt < 229 gir bare den oeverste delen (det som synes i stativet)."""
    Wc = C.CARD['w'] * mm
    p = sh.panel(name, Wc, hgt)
    T = hgt                                              # kortets overkant i panelets mm
    G = (36, 96, 70, 255)
    p.fill((214, 196, 148, 255))
    p.rect(3, T - 9.5, 19, T - 3, outline=G, width=.3)
    p.text('No.', 4.2, T - 4.6, 1.2, 'sansb', fill=G, anchor='lm')
    p.text('NAME', 22, T - 4.6, 1.2, 'sansb', fill=G, anchor='lm')
    p.line([(22, T - 9.5), (80, T - 9.5)], fill=G, width=.3)
    p.text('PAY PERIOD ENDING', 4, T - 14.5, 1.3, 'sansb', fill=G, anchor='lm')
    p.line([(31, T - 16), (80, T - 16)], fill=G, width=.25)
    p.text('TIME CARD', 4, T - 22, 3.0, 'gothic', fill=G, anchor='lm', track=.8)
    p.text('FORM 60-C', 82, T - 22, 1.3, 'sansb', fill=G, anchor='rm')
    top, rowh = T - 36, 22.0
    cols = [3, 13, 25, 37, 49, 61, 72, 83]
    p.rect(3, T - 26.5, 83, T - 36, fill=(190, 206, 170, 255), outline=G, width=.3)
    for j, lab in enumerate(('MORNING', 'AFTERNOON', 'EXTRA')):
        p.text(lab, (cols[1 + 2 * j] + cols[3 + 2 * j]) / 2 if j < 3 else 0, T - 28.8, 1.15, 'sansb', fill=G)
    for j, lab in enumerate(('DAY', 'IN', 'OUT', 'IN', 'OUT', 'IN', 'OUT')):
        p.text(lab, (cols[j] + cols[j + 1]) / 2, T - 33.4, 1.15, 'sansb', fill=G)
    for r, dname in enumerate(('M', 'TU', 'W', 'TH', 'F', 'SA', 'SU')):
        y1 = top - r * rowh; y0 = y1 - rowh
        if r % 2:
            p.rect(3, y0, 83, y1, fill=(206, 190, 142, 255))
        p.line([(3, y0), (83, y0)], fill=G, width=.25)
        p.text(dname, 8, (y0 + y1) / 2, 2.2, 'sansb', fill=G)
    for x in cols:
        p.line([(x, top), (x, top - 7 * rowh)], fill=G, width=.25)
    p.rect(3, top - 7 * rowh, 83, T - 26.5, outline=G, width=.4)
    yb = top - 7 * rowh
    for j, lab in enumerate(('REGULAR HRS', 'OVERTIME HRS', 'RATE', 'TOTAL')):
        x = 3 + j * 20
        p.rect(x, yb - 12, x + 20, yb - 2, outline=G, width=.25)
        p.text(lab, x + 1.2, yb - 4, 1.0, 'sansb', fill=G, anchor='lm')
    p.text(C.BRAND + ' TIME RECORDER CO.  DAYTON, OHIO', 43, yb - 16.5, 1.0, 'sansb', fill=G)
    PURPLE = (74, 44, 128, 230)
    if who:
        p.text(who, 24, T - 7.2, 2.4, 'mono', fill=(34, 32, 48, 255), anchor='lm')
        p.text(num, 11, T - 7.2, 2.4, 'mono', fill=(34, 32, 48, 255))
    if strike:
        p.line([(22, T - 7.6), (70, T - 6.6)], fill=(60, 60, 70, 230), width=.6)
    if stamp:
        p.text(stamp, 50, T - 17.5, 4.2, 'sansb', fill=(168, 26, 20, 215), rot=7, track=.6)
    if used:
        rng = random.Random(hash(name) % 1000)
        ins = ('10 58P', '10 55P', '11 02P', '10 59P', '10 51P')
        outs = (' 7 03A', ' 7 01A', ' 7 12A', ' 7 00A', ' 7 06A')
        for r in range(3):
            y = top - r * rowh - rowh / 2
            p.text(ins[r], (cols[1] + cols[2]) / 2 + rng.uniform(-.6, .6), y + 4 + rng.uniform(-2, 2), 2.1, 'mono', fill=PURPLE,
                   rot=rng.uniform(-2, 2), squeeze=.8)
            p.text(outs[r], (cols[2] + cols[3]) / 2 + rng.uniform(-.6, .6), y - 4 + rng.uniform(-2, 2), 2.1, 'mono', fill=PURPLE,
                   rot=rng.uniform(-2, 2), squeeze=.8)
    # brukt papp: fingre i overkanten, mykt hjoerne
    p.blob(43, T - 2, 30, 5, (120, 96, 60, 255), blur=3, opacity=.30)
    p.blob(4, T - 30, 4, 60, (120, 96, 60, 255), blur=3, opacity=.14)
    return p


card('card_front', 229)
card('card_used', 229, 'R. ORTEGA', '03', used=True)
pb = sh.panel('card_back', 86, 229)
pb.fill((210, 192, 144, 255))
pb.text('DO NOT FOLD OR BEND', 43, 222, 1.4, 'sansb', fill=(36, 96, 70, 255), track=.3)
pb.text('KEEP CARD IN RACK WHEN NOT IN USE', 43, 217.5, 1.1, 'sansb', fill=(36, 96, 70, 255))
pb.blob(43, 150, 26, 60, (120, 96, 60, 255), blur=12, opacity=.16)
for i, (slot, (who, num)) in enumerate(sorted(C.DRESS.items())):
    card('ct%d' % slot, 50, who, num, stamp='NO SHOW' if slot == 8 else None, strike=slot == 8)

# -- stativ ---------------------------------------------------------------------------------
R = C.RACK
p = sh.panel('rack_head', R['w'] * mm, (R['h'] - R['header_z']) * mm)
HH = (R['h'] - R['header_z']) * mm
p.rect(8, 6, 104, HH - 8, fill=(226, 220, 198, 255), outline=(60, 60, 58, 255), width=.4, h=118, r=.6)
p.text('NIGHT CREW', 56, HH / 2 + 3.5, 5.4, 'sansb', fill=INK, track=.8)
p.text('CARD IN RACK = YOU ARE NOT HERE', 56, HH / 2 - 6, 1.7, 'sansb', fill=(150, 30, 24, 255), track=.2)
p.screw(4, HH - 4, 1.4); p.screw(108, HH - 4, 1.4)
p = sh.panel('rail', R['h'] * mm, 12)             # liggende: arkets x = stativets z, arkets y = -x
for i in range(R['slots']):
    z = (R['lip_top0'] - i * R['pitch'] + .013) * mm
    p.text(str(i + 1), z, 6, 3.0, 'sansb', fill=CREAM, rot=-90)
p.scratches(60, 180, 1, 760, 11, BARE, seed=3, lmin=1, lmax=5, ang=0, spread=30, width=.12)
sh.alias['rail_r'] = 'rail'

rects = sh.save(work)
print('PAINT OK', len(rects), 'panels;', len(S.TEXTS), 'tekster')
