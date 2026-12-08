"""Trykkarket for noedlys og EXIT-skilt. Kjoeres i venv (Pillow), ikke i Blender:
  <venv>/bin/python paint_exit.py UTMAPPE/work
"""
import sys, math, random
import sheet as S
import exit_spec as X

work = sys.argv[1]
sh = S.Sheet()
INK = (38, 36, 33, 255)
RUST = (112, 62, 30, 255)
GRIME = (58, 48, 36, 255)
mm = 1000.


def face(name, w, h, word_z, strip):
    """Frontplata: gjennomsiktig over emaljen; bare fuge, skruer, piler, typeskilt og slitasje."""
    p = sh.panel(name, w * mm, h * mm)
    W, H = w * mm, h * mm
    s = X.SEAM * mm
    p.rect(s, s, W - s, H - s, outline=(60, 54, 44, 190), width=.35, h=100, r=3)          # fugen rundt plata
    p.rect(s + .5, s + .5, W - s - .5, H - s - .5, outline=None, h=None)
    cz = H / 2 + word_z * mm
    for sx in (-1, 1):                                                                      # utslagbare retningspiler
        cx = W / 2 + sx * 142
        pts = [(cx - sx * 7, cz - 13), (cx + sx * 6, cz), (cx - sx * 7, cz + 13), (cx - sx * 7 + sx * 5.5, cz + 13),
               (cx + sx * 11.5, cz), (cx - sx * 7 + sx * 5.5, cz - 13)]
        pts = [(x - sx * 2.5, y) for x, y in pts]
        p.line(pts + [pts[0]], fill=(70, 64, 52, 150), width=.3, h=104)
    for cx, cy, a in ((W / 2, H - 3.6 - s * .0, 20), (W / 2, 3.6, 75)):
        pass
    for cx, cy, a in ((14, H - 14, 25), (W - 14, H - 14, 70), (14, 14, 110), (W - 14, 14, 5)):
        p.screw(cx, cy, 2.3, rust=RUST if cy < H / 2 else None, slot_ang=a)
    p.text(X.BRAND + '  SERIES X-6  120V 60HZ  2-20W T6½', W - 22, 11.2 if not strip else 6.5, 1.5, 'narrowb',
           fill=(52, 48, 42, 215), anchor='rm')
    # skitt: stoev som har rent fra bokstavhullene og fingre i nedre hjoerne (paerebytte)
    rng = random.Random(6)
    for i in range(16):
        x = W / 2 + rng.uniform(-118, 118)
        p.blob(x, cz - 76 - rng.uniform(3, 9), rng.uniform(1.2, 3), rng.uniform(4, 10), GRIME, blur=1.8, opacity=.16)
    p.blob(W - 30, 26, 16, 12, GRIME, blur=6, opacity=.22)
    p.blob(30, 26, 14, 11, GRIME, blur=6, opacity=.16)
    p.scratches(26, 12, 10, W - 12, 26, (90, 84, 74, 120), seed=3, lmin=2, lmax=8, ang=0, spread=18, h=120)
    return p


face('exit_face', X.SIGN['w'], X.SIGN['h'], 0., False)
pc = face('combo_face', X.COMBO['w'], X.COMBO['h'], X.COMBO['word_z'], True)
W, H = X.COMBO['w'] * mm, X.COMBO['h'] * mm
bx, by = W / 2 + X.COMBO['btn'][0] * mm, H / 2 + X.COMBO['btn'][1] * mm
px = W / 2 + X.COMBO['pilot'][0] * mm
pc.line([(X.SEAM * mm + 3, 43.5), (W - X.SEAM * mm - 3, 43.5)], fill=(60, 54, 44, 150), width=.3, h=106)
pc.text('EMERGENCY LIGHTING UNIT', 26, by + 2.6, 2.6, 'sansb', fill=INK, anchor='lm', track=.5)
pc.text('TEST MONTHLY · 6 VOLT SEALED BATTERY · REPLACE LAMPS WITH SAME TYPE', 26, by - 3.4, 1.35, 'narrowb', fill=INK,
        anchor='lm')
pc.text('TEST', bx, by - 12.2, 1.5, 'sansb', fill=INK)
pc.text('CHARGE', px, by - 12.2, 1.5, 'sansb', fill=INK)
pc.blob(bx, by - 3, 11, 9, GRIME, blur=4, opacity=.3)

# -- noedlysenhetens deksel -------------------------------------------------------------
U = X.UNIT
W, H = (U['w'] - .008) * mm, (U['h'] - .008) * mm
p = sh.panel('unit_front', W, H)
for gx in (-1, 1):                                              # to felt med pressede ventilasjonsspalter
    for i in range(7):
        y = H / 2 + 22 + i * 6.2
        x0, x1 = W / 2 + gx * 76 - 46, W / 2 + gx * 76 + 46
        p.rect(x0, y, x1, y + 2.6, fill=(14, 13, 12, 235), h=60, r=1.2)
        p.line([(x0 + 1, y + 3.2), (x1 - 1, y + 3.2)], fill=(250, 246, 230, 70), width=.35, h=176)
        p.blob((x0 + x1) / 2, y - 1.5, 44, 1.6, GRIME, blur=1.2, opacity=.18)
for cx, cy, a in ((9, H - 9, 15), (W - 9, H - 9, 80), (9, 9, 50), (W - 9, 9, 130)):
    p.screw(cx, cy, 2.6, rust=RUST if cy < H / 2 else None, slot_ang=a)
# typeskilt i aluminiumsfolie, nederst til venstre
x0, y0, x1, y1 = 16, 16, 118, 62
p.rect(x0, y0, x1, y1, fill=(176, 176, 170, 255), outline=(60, 60, 58, 255), width=.3, h=142, r=1.5)
p.rect(x0 + 2, y1 - 15, x1 - 2, y1 - 2, fill=(26, 26, 26, 255), r=.8)
p.text(X.BRAND, (x0 + x1) / 2, y1 - 8.5, 5.2, 'gothic', fill=(214, 214, 206, 255), track=.6)
p.text('EMERGENCY LIGHTING UNIT', (x0 + x1) / 2, y1 - 19.5, 2.3, 'sansb', fill=INK, track=.3)
for i, (k, v) in enumerate((('MODEL', 'TB-26'), ('INPUT', '120V 60HZ .08A'), ('BATTERY', '6V 8AH LEAD-CALCIUM'),
                            ('LAMPS', '2 - 6V 8W SEALED BEAM'))):
    y = y1 - 25.5 - i * 4.4
    p.text(k, x0 + 4, y, 1.7, 'narrowb', fill=INK, anchor='lm')
    p.rect(x0 + 24, y - 1.9, x1 - 4, y + 1.9, fill=(206, 206, 198, 255), outline=(70, 70, 66, 255), width=.15)
    p.text(v, x0 + 26, y, 1.7, 'mono', fill=(30, 30, 40, 255), anchor='lm')
p.text('MOUNT 7 FT OR MORE ABOVE FLOOR · LISTED 381K', (x0 + x1) / 2, y0 + 2.6, 1.15, 'narrowb', fill=INK)
# gul advarsel
x0, y0, x1, y1 = 128, 16, 222, 40
p.rect(x0, y0, x1, y1, fill=(214, 172, 40, 255), outline=INK, width=.3, r=1)
p.text('CAUTION', (x0 + x1) / 2, y1 - 5, 3.0, 'sansb', fill=INK, track=.6)
p.text('BATTERY INSIDE. DISCONNECT A.C.', (x0 + x1) / 2, y1 - 11.5, 1.55, 'narrowb', fill=INK)
p.text('AND BATTERY LEAD BEFORE SERVICE.', (x0 + x1) / 2, y1 - 15.3, 1.55, 'narrowb', fill=INK)
p.text('TEST 30 SECONDS EVERY MONTH.', (x0 + x1) / 2, y1 - 19.6, 1.55, 'narrowb', fill=INK)
# haandskrevet-aktig servicelapp: stemplet dato
x0, y0, x1, y1 = 128, 44, 176, 62
p.rect(x0, y0, x1, y1, fill=(226, 220, 196, 255), outline=(120, 112, 96, 255), width=.2)
p.text('BATTERY INSTALLED', (x0 + x1) / 2, y1 - 3.5, 1.4, 'narrowb', fill=INK)
p.text('MAR 12 1982', (x0 + x1) / 2, y1 - 9.5, 2.3, 'mono', fill=(72, 40, 120, 235), rot=3)
p.text('NEXT DUE  1985', (x0 + x1) / 2, y0 + 3, 1.4, 'narrowb', fill=(150, 30, 24, 255))
bx, by = W / 2 + U['btn'][0] * mm, H / 2 + U['btn'][1] * mm
px = W / 2 + U['pilot'][0] * mm
p.text('PUSH TO TEST', bx, by - 13, 1.35, 'sansb', fill=INK)
p.text('CHARGE', px, by + 11, 1.35, 'sansb', fill=INK)
p.blob(bx, by - 2, 13, 11, GRIME, blur=4.5, opacity=.34)       # fingre rundt testknappen
p.blob(W / 2, 3, W / 2 - 14, 3.5, GRIME, blur=2.5, opacity=.22)  # nederste kant
p.scratches(30, 6, 4, W - 6, 20, (96, 90, 80, 130), seed=5, lmin=2, lmax=10, ang=0, spread=20, h=118)

# -- linse (PAR36-aktig forseglet lampe), sett forfra -------------------------------------
L = X.HEAD['lens_r'] * 2 * mm
p = sh.panel('lens', L, L)
p.fill((22, 22, 22, 255))
c = L / 2
for i in range(26):                                             # reflektor: lysere mot kanten, moerk rundt paera
    r = c * (1 - i / 26)
    t = i / 25
    v = int(196 - 96 * t ** 1.6)
    p.circle(c, c, r, fill=(v, v, int(v * .97), 255))
for i in range(8):                                              # prismeriller i glasset (loddrette)
    x = c - 42 + i * 12
    p.line([(x, 6), (x, L - 6)], fill=(245, 245, 240, 44), width=1.2, h=150)
    p.line([(x + 6, 6), (x + 6, L - 6)], fill=(40, 40, 40, 40), width=.8, h=112)
p.circle(c, c, 9.5, fill=(60, 60, 60, 255), h=150)              # skjermkopp foran gloedetraaden
p.circle(c, c, 6.8, fill=(240, 228, 190, 255))
p.line([(c - 4, c), (c + 4, c)], fill=(255, 250, 225, 255), width=.9)
p.circle(c, c, c - .6, outline=(30, 30, 30, 255), width=1.6, h=96)
lay, d = p.layer()                                              # stoev paa glasset, mest oppe
d.ellipse(p.box(4, c + 6, L - 4, L - 2), fill=(96, 88, 72, 255))
p.comp(lay, 6, .22)

# -- roed spreder bak bokstavene ----------------------------------------------------------
RW, RH = 264, 172
p = sh.panel('red', RW, RH)
p.fill((150, 16, 12, 255))
for cx in (RW * .30, RW * .70):                                 # to gloedelamper: lysere flekker
    for i in range(14):
        t = i / 13
        p.blob(cx, RH / 2, 62 * (1 - t) + 8, 54 * (1 - t) + 8, (236, 36 + int(26 * t), 22, 255), blur=7, opacity=.10)
lay, d = p.layer()
d.rectangle([0, 0, p.W, p.H], fill=(120, 96, 30, 255))          # gulnet plast
p.comp(lay, 0, .10)
rng = random.Random(9)
for i in range(60):                                             # doede insekter og stoev nederst i kassen
    p.blob(rng.uniform(4, RW - 4), rng.uniform(2, 22) ** 1.0, rng.uniform(.4, 1.3), rng.uniform(.3, .9), (40, 14, 10, 255), blur=.3,
           opacity=.5)

# -- frostet lysspalte i bunnen ------------------------------------------------------------
p = sh.panel('down', 240, 44)
p.fill((214, 204, 168, 255))
for i in range(40):
    x = 3 + i * 6
    p.line([(x, 1), (x, 43)], fill=(250, 244, 220, 90), width=1.4, h=162)
    p.line([(x + 3, 1), (x + 3, 43)], fill=(120, 108, 80, 60), width=.9, h=104)
for cx in (72, 168):
    p.blob(cx, 22, 34, 16, (255, 248, 220, 255), blur=8, opacity=.5)
rng = random.Random(4)
for i in range(40):
    p.blob(rng.uniform(4, 236), rng.uniform(4, 40), rng.uniform(.5, 1.6), rng.uniform(.4, 1.2), (60, 48, 30, 255), blur=.4, opacity=.45)

rects = sh.save(work)
print('PAINT OK', len(rects), 'panels;', len(S.TEXTS), 'tekster')
