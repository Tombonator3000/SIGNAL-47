"""Trykkark for bay_kit (Pillow, uten Blender). Kjoeres med venv-en i night-20261207/lift/cooler_wall/venv.

    python bay_labels.py UTMAPPE

Skriver L_BayOil.png, L_BayTyre.png, L_BayWall.png (RGBA, 2048) og label_regions.json (uv-ruter, v opp).
Alle merker er oppdiktet. Tekstene kontrolleres mot prosjektets forbudte ord og sifre.
"""
import json
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont

OUT = sys.argv[1]
S = 2048
BOLD = '/usr/share/fonts/opentype/urw-base35/NimbusSans-Bold.otf'
NARROW = '/usr/share/fonts/opentype/urw-base35/NimbusSansNarrow-Bold.otf'
BANNED = ('47', 'dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable',
          'thermos')
TEXTS = []
REG = {}


def font(px, narrow=False):
    return ImageFont.truetype(NARROW if narrow else BOLD, max(5, int(px)))


def T(d, xy, s, px, fill, anchor='mm', narrow=False):
    low = s.lower()
    for b in BANNED:
        assert b not in low, (b, s)
    TEXTS.append(s)
    d.text(xy, s, font=font(px, narrow), fill=fill, anchor=anchor)


def region(sheet, name, box):
    x0, y0, x1, y1 = box
    REG[name] = dict(sheet=sheet, uv=[x0 / S, 1 - y1 / S, x1 / S, 1 - y0 / S], px=list(box))
    return box


def sub(img, box):
    return Image.new('RGBA', (box[2] - box[0], box[3] - box[1]), (0, 0, 0, 0))


def star(d, cx, cy, r, fill, n=5, inner=.42):
    pts = []
    for i in range(n * 2):
        a = -math.pi / 2 + i * math.pi / n
        rr = r if i % 2 == 0 else r * inner
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=fill)


# ------------------------------------------------------------------ olje
oil = Image.new('RGBA', (S, S), (0, 0, 0, 0))

# Fat A: ARROYO motorolje. Dypblaa kropp, kremhvitt belte, roed logo. Arket gaar rundt hele fatet (1,80 m x 0,88 m).
b = region('oil', 'drumA', (0, 0, 2048, 900))
im = Image.new('RGBA', (2048, 900), (22, 52, 110, 255)); d = ImageDraw.Draw(im)
d.rectangle((0, 300, 2048, 610), fill=(226, 216, 190, 255))
d.rectangle((0, 286, 2048, 300), fill=(176, 30, 24, 255)); d.rectangle((0, 610, 2048, 624), fill=(176, 30, 24, 255))
for cx in (512, 1536):       # to like sider
    d.ellipse((cx - 330, 320, cx + 330, 590), fill=(176, 30, 24, 255))
    d.ellipse((cx - 318, 330, cx + 318, 580), outline=(226, 216, 190, 255), width=6)
    T(d, (cx, 440), 'ARROYO', 150, (240, 232, 208, 255))
    T(d, (cx, 536), 'MOTOR OIL', 46, (240, 232, 208, 255))
    T(d, (cx, 206), 'HEAVY DUTY  SAE 30', 58, (226, 216, 190, 255), narrow=True)
    T(d, (cx, 700), '55 U.S. GALLONS', 50, (226, 216, 190, 255), narrow=True)
    T(d, (cx, 770), 'ARROYO REFINING CO.   ARTESIA, N. MEX.', 30, (226, 216, 190, 255), narrow=True)
    star(d, cx - 420, 455, 46, (176, 30, 24, 255)); star(d, cx + 420, 455, 46, (176, 30, 24, 255))
for cx in (0, 1024, 2048):   # sjablong mellom logoene
    T(d, (cx, 455), 'LOT 86-112', 34, (40, 40, 44, 255), narrow=True)
oil.paste(im, b[:2])

# Fat B: TRES PIEDRAS girolje. Okergul kropp, svart belte, tre steiner som merke.
b = region('oil', 'drumB', (0, 900, 2048, 1800))
im = Image.new('RGBA', (2048, 900), (206, 150, 28, 255)); d = ImageDraw.Draw(im)
d.rectangle((0, 0, 2048, 150), fill=(24, 24, 26, 255)); d.rectangle((0, 750, 2048, 900), fill=(24, 24, 26, 255))
for cx in (512, 1536):
    d.rectangle((cx - 400, 250, cx + 400, 640), fill=(24, 24, 26, 255))
    for k, (dx, r) in enumerate(((-250, 62), (-140, 78), (-28, 56))):
        d.ellipse((cx + dx - r, 370 - r * .8, cx + dx + r, 370 + r * .8), fill=(206, 150, 28, 255))
    T(d, (cx + 180, 330), 'TRES', 100, (206, 150, 28, 255))
    T(d, (cx + 180, 420), 'PIEDRAS', 76, (206, 150, 28, 255), narrow=True)
    T(d, (cx, 520), 'GEAR OIL 90', 84, (236, 228, 204, 255))
    T(d, (cx, 596), 'MULTI-PURPOSE  E.P.', 40, (236, 228, 204, 255), narrow=True)
    T(d, (cx, 696), 'KEEP BUNG TIGHT  -  STORE INDOORS', 32, (24, 24, 26, 255), narrow=True)
    T(d, (cx, 78), 'TRES PIEDRAS LUBRICANTS  -  SOCORRO, N. MEX.', 34, (206, 150, 28, 255), narrow=True)
    T(d, (cx, 826), '55 U.S. GAL.   400 LBS NET', 40, (206, 150, 28, 255), narrow=True)
oil.paste(im, b[:2])

# Filleboksen: gult belte rundt (1,13 m x 0,26 m), teksten foran.
b = region('oil', 'binband', (0, 1800, 1024, 2048))
im = sub(oil, b); d = ImageDraw.Draw(im)
d.rectangle((262, 30, 762, 218), fill=(222, 178, 34, 255)); d.rectangle((262, 30, 762, 218), outline=(20, 20, 20, 255), width=5)
T(d, (512, 78), 'OILY WASTE', 62, (20, 20, 20, 255))
T(d, (512, 136), 'KEEP LID CLOSED', 34, (20, 20, 20, 255), narrow=True)
T(d, (512, 182), 'EMPTY EVERY NIGHT', 34, (150, 24, 20, 255), narrow=True)
oil.paste(im, b[:2])

# Spilloljevogna: typeskilt (0,26 x 0,13 m)
b = region('oil', 'caddyplate', (1024, 1800, 1536, 2048))
im = Image.new('RGBA', (512, 248), (228, 220, 196, 255)); d = ImageDraw.Draw(im)
d.rectangle((6, 6, 505, 241), outline=(150, 24, 20, 255), width=8)
T(d, (256, 62), 'USED OIL', 76, (150, 24, 20, 255))
T(d, (256, 124), 'DRAIN CADDY  18 GAL.', 36, (30, 30, 30, 255), narrow=True)
T(d, (256, 168), 'LOWER FUNNEL BEFORE MOVING', 28, (30, 30, 30, 255), narrow=True)
T(d, (256, 212), 'BASIN & RANGE EQUIPMENT  MODEL D-18', 24, (30, 30, 30, 255), narrow=True)
oil.paste(im, b[:2])

# Fatpumpa: stoept skilt
b = region('oil', 'pumpplate', (1536, 1800, 1792, 1928))
im = Image.new('RGBA', (256, 128), (30, 30, 32, 255)); d = ImageDraw.Draw(im)
d.ellipse((6, 6, 249, 121), outline=(190, 170, 110, 255), width=5)
T(d, (128, 50), 'ROTO-FLO', 40, (190, 170, 110, 255), narrow=True)
T(d, (128, 88), 'NO. 2  1 PT PER TURN', 20, (190, 170, 110, 255), narrow=True)
oil.paste(im, b[:2])
oil.save(os.path.join(OUT, 'L_BayOil.png'))

# ------------------------------------------------------------------ dekk
ty = Image.new('RGBA', (S, S), (0, 0, 0, 0))
b = region('tyre', 'sidewall', (0, 0, 1024, 1024))      # plan projeksjon, 0,70 m bredt: 1024 px = 0,70 m
im = sub(ty, b)


def ring_text(img, s, radius_px, px, start_deg, fill, spacing=1.0):
    low = s.lower()
    for bb in BANNED:
        assert bb not in low, (bb, s)
    TEXTS.append(s)
    f = font(px, narrow=True)
    ang = math.radians(start_deg)
    for ch in s:
        w = f.getlength(ch) * spacing
        a = ang + (w / 2) / radius_px
        g = Image.new('RGBA', (int(px * 2), int(px * 2)), (0, 0, 0, 0))
        ImageDraw.Draw(g).text((px, px), ch, font=f, fill=fill, anchor='mm')
        g = g.rotate(-math.degrees(a), resample=Image.BICUBIC)
        x = 512 + radius_px * math.sin(a); y = 512 - radius_px * math.cos(a)
        img.alpha_composite(g, (int(x - px), int(y - px)))
        ang += w / radius_px


ppm = 1024 / .70
col = (255, 255, 255, 255)
ring_text(im, 'CIMARRON', .262 * ppm, 62, -40, col, 1.25)
ring_text(im, 'HIGHWAY KING', .262 * ppm, 40, 150, col, 1.2)
ring_text(im, 'P205/75R15   STEEL BELTED RADIAL   TUBELESS   M+S', .222 * ppm, 17, 20, col, 1.15)
ring_text(im, 'MAX LOAD 1532 LBS AT 35 PSI COLD   MADE IN U.S.A.', .222 * ppm, 15, 200, col, 1.15)
d = ImageDraw.Draw(im)
for rr in (.288, .245, .205):       # tynne ribber paa sideveggen
    r = rr * ppm
    d.ellipse((512 - r, 512 - r, 512 + r, 512 + r), outline=(255, 255, 255, 150), width=2)
ty.paste(im, b[:2])

b = region('tyre', 'racksign', (1024, 0, 2048, 128))    # skilt 1,44 x 0,18 m
im = Image.new('RGBA', (1024, 128), (232, 226, 206, 255)); d = ImageDraw.Draw(im)
d.rectangle((4, 4, 1019, 123), outline=(160, 28, 22, 255), width=6)
T(d, (300, 64), 'USED TIRES', 84, (160, 28, 22, 255))
T(d, (780, 42), 'MOUNTED & BALANCED WHILE YOU WAIT', 30, (26, 26, 28, 255), narrow=True)
T(d, (780, 88), '$8 AND UP  -  ASK AT THE REGISTER', 30, (26, 26, 28, 255), narrow=True)
ty.paste(im, b[:2])

b = region('tyre', 'balplate', (1024, 200, 1536, 456))  # merkeplate 0,16 x 0,08 m
im = Image.new('RGBA', (512, 256), (20, 20, 22, 255)); d = ImageDraw.Draw(im)
d.rectangle((8, 8, 503, 247), outline=(210, 200, 170, 255), width=6)
T(d, (256, 74), 'TRU-SPIN', 96, (210, 200, 170, 255))
T(d, (256, 150), 'BUBBLE WHEEL BALANCER', 38, (210, 200, 170, 255), narrow=True)
T(d, (256, 204), 'MODEL B-12   LLANO TOOL WORKS', 30, (210, 200, 170, 255), narrow=True)
ty.paste(im, b[:2])

b = region('tyre', 'bubble', (1536, 200, 1792, 456))    # libelle, 7 cm
im = sub(ty, b); d = ImageDraw.Draw(im)
d.ellipse((4, 4, 251, 251), fill=(196, 206, 150, 255))
for r in (104, 70, 36):
    d.ellipse((128 - r, 128 - r, 128 + r, 128 + r), outline=(30, 30, 30, 255), width=4)
d.line((128, 10, 128, 246), fill=(30, 30, 30, 255), width=2); d.line((10, 128, 246, 128), fill=(30, 30, 30, 255), width=2)
d.ellipse((128 + 14, 128 - 40, 128 + 62, 128 + 8), fill=(236, 240, 214, 255), outline=(120, 130, 90, 255), width=3)
ty.paste(im, b[:2])

b = region('tyre', 'standlabel', (1792, 200, 2048, 328))  # 6 x 3 cm
im = Image.new('RGBA', (256, 128), (222, 178, 34, 255)); d = ImageDraw.Draw(im)
T(d, (128, 44), '3 TON', 64, (20, 20, 20, 255))
T(d, (128, 98), 'USE IN PAIRS', 30, (20, 20, 20, 255), narrow=True)
ty.paste(im, b[:2])
ty.save(os.path.join(OUT, 'L_BayTyre.png'))

# ------------------------------------------------------------------ vegg
wl = Image.new('RGBA', (S, S), (0, 0, 0, 0))
SLEEVES = (('NO. 15-385', 'V-BELT  3/8 x 38-1/2'), ('NO. 15-420', 'V-BELT  3/8 x 42'), ('NO. 17-510', 'V-BELT  1/2 x 51'),
           ('NO. 15-355', 'V-BELT  3/8 x 35-1/2'), ('NO. 17-560', 'V-BELT  1/2 x 56'))
for i, (no, size) in enumerate(SLEEVES):                 # pappermer 16 x 5 cm
    b = region('wall', 'sleeve%d' % i, (0, i * 136, 420, i * 136 + 130))
    base = ((214, 190, 120, 255), (200, 60, 40, 255), (214, 190, 120, 255), (60, 90, 150, 255), (214, 190, 120, 255))[i]
    ink = (30, 30, 30, 255) if i % 2 == 0 else (240, 232, 210, 255)
    im = Image.new('RGBA', (420, 130), base); d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 419, 26), fill=(30, 30, 30, 255))
    T(d, (210, 14), 'ZIA BELT & HOSE', 22, (232, 220, 180, 255), narrow=True)
    T(d, (210, 64), no, 46, ink)
    T(d, (210, 108), size, 26, ink, narrow=True)
    wl.paste(im, b[:2])

b = region('wall', 'gasketcard', (512, 0, 1024, 640))    # kort 20 x 25 cm
im = Image.new('RGBA', (512, 640), (226, 218, 192, 255)); d = ImageDraw.Draw(im)
d.rectangle((0, 0, 511, 150), fill=(28, 70, 60, 255))
T(d, (256, 54), 'SANGRE', 78, (226, 218, 192, 255))
T(d, (256, 116), 'GASKET SET', 44, (226, 218, 192, 255), narrow=True)
T(d, (256, 196), 'VALVE COVER  -  V8 305/350', 34, (30, 30, 30, 255), narrow=True)
T(d, (256, 596), 'NO. VS-3052    $6.95', 34, (30, 30, 30, 255), narrow=True)
wl.paste(im, b[:2])

b = region('wall', 'toolsign', (1024, 0, 2048, 256))     # blikkskilt 48 x 12 cm
im = Image.new('RGBA', (1024, 256), (228, 222, 200, 255)); d = ImageDraw.Draw(im)
d.rectangle((6, 6, 1017, 249), outline=(160, 28, 22, 255), width=10)
T(d, (512, 92), 'RETURN TOOLS TO THE BOARD', 68, (160, 28, 22, 255), narrow=True)
T(d, (512, 186), 'IF THE SHAPE IS EMPTY, SOMEBODY OWES ME A WRENCH.  - R.', 34, (26, 26, 28, 255), narrow=True)
wl.paste(im, b[:2])

b = region('wall', 'belttag', (1024, 300, 1536, 428))    # prislapp 24 x 6 cm
im = Image.new('RGBA', (512, 128), (228, 222, 200, 255)); d = ImageDraw.Draw(im)
T(d, (256, 44), 'BELTS  $3.50 - $7.25', 50, (26, 26, 28, 255), narrow=True)
T(d, (256, 98), 'GASKETS: ASK FOR THE BOOK', 34, (160, 28, 22, 255), narrow=True)
wl.paste(im, b[:2])
wl.save(os.path.join(OUT, 'L_BayWall.png'))

json.dump(dict(regions=REG, texts=TEXTS), open(os.path.join(OUT, 'label_regions.json'), 'w'), indent=1)
print('labels ok', len(TEXTS), 'texts')
