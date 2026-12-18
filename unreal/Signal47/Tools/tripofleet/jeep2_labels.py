"""Jeep 2: label atlas and preview of the live dash atlas (system python3 + PIL, no Blender).

Writes into the private output folder (never Git):
  textures/T_Jeep2_Labels.png      2048x2048 RGBA, printed text and static faces
  textures/T_Jeep2_LivePreview.png 512x256, the same layout S47Truck.cpp draws at runtime
  labels.json                      pixel rects per label, read by jeep2_cab.py
Invented design; no real brands.
"""
from pathlib import Path
import json
import math
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path.home() / 'scratch-bm/jeep-model-20261117'
BOLD = '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'
NARROW = '/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf'
INK = (226, 222, 204, 255)
SIZE = 2048
RECTS = {
    'radio': (0, 0, 1520, 432), 'cb': (0, 440, 1520, 872),
    'oil': (0, 880, 360, 1240), 'batt': (368, 880, 728, 1240),
    'shift': (736, 880, 936, 1080), 'lights': (944, 880, 1072, 1008),
    'led19': (1080, 880, 1280, 1040), 'tag': (0, 1248, 480, 1408),
    'icons': (944, 1088, 1200, 1152), 'pull': (1288, 880, 1416, 1008),
    'vin': (0, 1416, 560, 1768), 'tyre': (568, 1416, 1048, 1688),      # r12: data plate and tyre-pressure sticker on the glovebox door
}


def font(size, narrow=False):
    return ImageFont.truetype(NARROW if narrow else BOLD, size)


def text(d, xy, words, size, fill=INK, narrow=False, anchor='mm', spacing=0):
    if spacing:
        f = font(size, narrow); widths = [d.textlength(c, font=f) + spacing for c in words]
        x = xy[0] - (sum(widths) - spacing) / 2
        for c, w in zip(words, widths):
            d.text((x, xy[1]), c, font=f, fill=fill, anchor='lm'); x += w
    else:
        d.text(xy, words, font=font(size, narrow), fill=fill, anchor=anchor)


def polar(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + math.sin(a) * r, cy - math.cos(a) * r


def small_gauge(kind):
    s = 360; im = Image.new('RGBA', (s * 2, s * 2), (9, 10, 10, 255)); d = ImageDraw.Draw(im); c = s
    R = s * .86
    for i in range(9):
        a = -60 + 120 * i / 8; major = i % 4 == 0
        d.line([polar(c, c * .98, R, a), polar(c, c * .98, R - (70 if major else 40), a)], fill=INK, width=14 if major else 8)
    if kind == 'oil':
        text(d, polar(c, c, R - 130, -52), '0', 80); text(d, polar(c, c, R - 130, 52), '80', 80)
        # oil can pictogram
        x, y = c - 110, c + 250
        d.polygon([(x, y), (x + 150, y), (x + 170, y + 60), (x - 10, y + 60)], fill=INK)
        d.line([(x + 150, y + 10), (x + 250, y - 40)], fill=INK, width=18)
        d.line([(x, y + 10), (x - 60, y - 20), (x - 60, y + 30)], fill=INK, width=14)
        d.ellipse([x + 262, y - 28, x + 290, y + 12], fill=INK)
    else:
        d.arc([c - R + 20, c * .98 - R + 20, c + R - 20, c * .98 + R - 20], -150, -128, fill=(196, 44, 30, 255), width=40)
        d.arc([c - R + 20, c * .98 - R + 20, c + R - 20, c * .98 + R - 20], -52, -30, fill=(196, 44, 30, 255), width=40)
        text(d, polar(c, c, R - 150, -48), '10', 70); text(d, polar(c, c, R - 150, 48), '16', 70)
        x, y = c - 100, c + 230
        d.rectangle([x, y, x + 200, y + 110], outline=INK, width=14)
        d.rectangle([x + 30, y - 26, x + 70, y], fill=INK); d.rectangle([x + 130, y - 26, x + 170, y], fill=INK)
        text(d, (x + 52, y + 52), '-', 80); text(d, (x + 148, y + 56), '+', 70)
    return im.resize((s, s), Image.LANCZOS)


def radio_plate():
    w, h = 1520, 432; im = Image.new('RGBA', (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    text(d, (w * .513, h * .125), 'AM/FM RADIO', 56, spacing=3)
    text(d, (w * .114, h * .285), 'VOLUME', 34, narrow=True, spacing=2)
    text(d, (w * .909, h * .285), 'TUNE', 34, narrow=True, spacing=2)
    d.rectangle([w * .208, h * .225, w * .822, h * .735], outline=(150, 148, 138, 255), width=4)
    return im


def cb_plate():
    w, h = 1520, 432; im = Image.new('RGBA', (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    text(d, (w * .536, h * .13), 'CB RADIO', 56, spacing=3)
    text(d, (w * .704, h * .30), 'SQUELCH', 34, narrow=True, spacing=2)
    # S/RF meter: cream face with arc scale, black strip below
    x0, y0, x1, y1 = int(w * .104), int(h * .265), int(w * .363), int(h * .84)
    d.rectangle([x0, y0, x1, y1], fill=(214, 204, 172, 255))
    cx, cy = (x0 + x1) / 2, y1 + 60; R = 250
    d.arc([cx - R, cy - R, cx + R, cy + R], -90 - 42, -90 + 10, fill=(20, 20, 20, 255), width=7)
    d.arc([cx - R, cy - R, cx + R, cy + R], -90 + 10, -90 + 42, fill=(186, 40, 28, 255), width=12)
    for i, label in enumerate(['1', '3', '5', '7', '9', '+20', '+40']):
        a = -34 + 68 * i / 6
        d.line([polar(cx, cy, R, a), polar(cx, cy, R + 16, a)], fill=(20, 20, 20, 255), width=5)
        text(d, polar(cx, cy, R + 38, a), label, 24, fill=(186, 40, 28, 255) if i > 4 else (20, 20, 20, 255), narrow=True)
    text(d, (cx, y0 + 138), 'S / RF', 24, fill=(20, 20, 20, 255), narrow=True)
    d.rectangle([x0, y1 - 62, x1, y1], fill=(12, 12, 12, 255))
    text(d, (cx, y1 - 31), 'S / RF', 36, narrow=True, spacing=2)
    d.rectangle([x0, y0, x1, y1], outline=(60, 60, 58, 255), width=5)
    d.ellipse([w * .618 - 9, h * .62 - 9, w * .618 + 9, h * .62 + 9], fill=INK)
    return im


def led19():
    w, h = 400, 320; im = Image.new('RGBA', (w, h), (22, 2, 2, 255)); d = ImageDraw.Draw(im)
    red = (255, 46, 30, 255)
    def digit(x, segments):
        t, L = 26, 104; y = 46
        seg = {'a': [(x, y), (x + L, y)], 'b': [(x + L, y), (x + L, y + L)], 'c': [(x + L, y + L), (x + L, y + 2 * L)],
               'd': [(x, y + 2 * L), (x + L, y + 2 * L)], 'e': [(x, y + L), (x, y + 2 * L)], 'f': [(x, y), (x, y + L)],
               'g': [(x, y + L), (x + L, y + L)]}
        for key, line in seg.items():
            d.line(line, fill=red if key in segments else (58, 8, 6, 255), width=t)
    digit(56, 'bc'); digit(232, 'abcdfg')
    glow = im.filter(ImageFilter.GaussianBlur(9)); im = Image.blend(glow, im, .62)
    return im.resize((200, 160), Image.LANCZOS)


def shift():
    s = 400; im = Image.new('RGBA', (s, s), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    xs = (110, 200, 290)
    for x, top, bottom in zip(xs, '135', '24R'):
        d.line([(x, 150), (x, 250)], fill=INK, width=12)
        text(d, (x, 100), top, 84); text(d, (x, 304), bottom, 84)
    d.line([(110, 200), (290, 200)], fill=INK, width=12)
    return im.resize((200, 200), Image.LANCZOS)


def lights_icon():
    s = 256; im = Image.new('RGBA', (s, s), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.pieslice([70, 64, 198, 192], 90, 270, outline=INK, width=14)
    d.line([(134, 64), (134, 192)], fill=INK, width=14)
    for y in (84, 128, 172):
        d.line([(152, y), (214, y + 12)], fill=INK, width=12)
    return im.resize((128, 128), Image.LANCZOS)


def pull_icon():
    s = 256; im = Image.new('RGBA', (s, s), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    text(d, (128, 128), 'CHOKE', 64, narrow=True, spacing=3)
    return im.resize((128, 128), Image.LANCZOS)


def icons():
    w, h = 512, 128; im = Image.new('RGBA', (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for i, words in enumerate(('WIPER', 'FAN', 'BEACON', 'AUX')):
        text(d, (64 + 128 * i, 64), words, 44, narrow=True, spacing=2)
    return im.resize((256, 64), Image.LANCZOS)


def tag():
    w, h = 960, 320; im = Image.new('RGBA', (w, h), (148, 146, 136, 255)); d = ImageDraw.Draw(im)
    dark = (24, 26, 24, 255)
    d.rectangle([14, 14, w - 14, h - 14], outline=dark, width=6)
    text(d, (w / 2, 82), 'SARO  FIELD SERVICE', 62, fill=dark, spacing=4)
    text(d, (w / 2, 170), 'VEHICLE 07', 84, fill=dark, spacing=6)
    text(d, (w / 2, 262), 'TIRES 28 PSI   4WD: STOP TO SHIFT', 40, fill=dark, narrow=True, spacing=2)
    return im.resize((480, 160), Image.LANCZOS)


def vin_plate():
    """Stamped aluminium data plate (invented maker and numbers)."""
    w, h = 1120, 704; im = Image.new('RGBA', (w, h), (150, 149, 142, 255)); d = ImageDraw.Draw(im); dark = (22, 23, 22, 255)
    d.rectangle([16, 16, w - 16, h - 16], outline=dark, width=8)
    text(d, (w / 2, 84), 'SARO MOTOR POOL', 68, fill=dark, spacing=5)
    d.line([(40, 136), (w - 40, 136)], fill=dark, width=6)
    for i, (label, value) in enumerate((('VEHICLE', 'UTILITY 1/4 T 4X4'), ('SERIAL NO.', 'S47-0007-86'), ('DATE OF DELIVERY', '03-86'), ('GROSS WEIGHT', '3750 LB'), ('MAX PAYLOAD', '800 LB'))):
        y = 196 + i * 98
        text(d, (48, y), label, 40, fill=dark, narrow=True, anchor='lm')
        d.rectangle([470, y - 36, w - 48, y + 36], fill=(128, 127, 121, 255), outline=dark, width=4)
        text(d, (490, y), value, 50, fill=(40, 41, 40, 255), anchor='lm')
    return im.resize((560, 352), Image.LANCZOS)


def tyre_sticker():
    """Yellowed paper sticker: tyre pressures and the transfer-case caution."""
    w, h = 960, 544; im = Image.new('RGBA', (w, h), (206, 192, 138, 255)); d = ImageDraw.Draw(im); dark = (28, 26, 22, 255); red = (150, 34, 24, 255)
    d.rectangle([10, 10, w - 10, h - 10], outline=dark, width=6)
    d.rectangle([10, 10, w - 10, 110], fill=red); text(d, (w / 2, 60), 'TIRE PRESSURE - COLD', 62, fill=(232, 222, 190, 255), spacing=3)
    text(d, (w * .27, 190), 'FRONT', 50, fill=dark, narrow=True, spacing=3); text(d, (w * .73, 190), 'REAR', 50, fill=dark, narrow=True, spacing=3)
    text(d, (w * .27, 290), '28 PSI', 96, fill=dark); text(d, (w * .73, 290), '28 PSI', 96, fill=dark)
    d.line([(w / 2, 150), (w / 2, 350)], fill=dark, width=5); d.line([(30, 370), (w - 30, 370)], fill=dark, width=5)
    text(d, (w / 2, 424), 'SAND: 16 PSI  -  SPARE: 32 PSI', 46, fill=dark, narrow=True, spacing=2)
    text(d, (w / 2, 490), '4WD LOW: STOP BEFORE SHIFTING', 46, fill=red, narrow=True, spacing=2)
    return im.resize((480, 272), Image.LANCZOS)


def live_preview():
    """The runtime canvas in S47Truck.cpp (SS47Dash), with the 0-100 face proposed for the Jeep."""
    k = 4; w, h = 512 * k, 256 * k; im = Image.new('RGB', (w, h), (6, 7, 7)); d = ImageDraw.Draw(im)
    mark = (214, 234, 220)
    def dial(cx, cy, r, start, end, ticks, name, labels, size):
        for i in range(ticks + 1):
            a = start + (end - start) * i / ticks; major = i % 2 == 0
            d.line([polar(cx * k, cy * k, r * k, a), polar(cx * k, cy * k, (r - (9 if major else 5)) * k, a)], fill=mark, width=int((2.4 if major else 1.3) * k))
        for f, label in labels:
            d.text(polar(cx * k, cy * k, (r - (21 if r > 50 else 16)) * k, start + (end - start) * f), label, font=font(size * k), fill=mark, anchor='mm')
        d.text((cx * k, (cy + (26 if r > 50 else 16)) * k), name, font=font(11 * k), fill=mark, anchor='mm')
    dial(256, 88, 70, -120, 120, 40, 'MPH', [(i / 100, str(i)) for i in range(0, 101, 10)], 11)
    dial(88, 98, 40, -60, 60, 4, 'FUEL', [(0, 'E'), (.5, '1/2'), (1, 'F')], 13)
    dial(424, 98, 40, -60, 60, 4, 'TEMP', [(0, 'C'), (1, 'H')], 13)
    x0, y0 = (256 - 27) * k, (88 - 32) * k
    d.rectangle([x0, y0, x0 + 54 * k, y0 + 16 * k], fill=(0, 0, 0), outline=(110, 120, 114), width=k)
    for i, c in enumerate('07386'):
        d.text((x0 + (5.5 + i * 8.2) * k, y0 + 8.5 * k), c, font=font(13 * k), fill=mark, anchor='mm')
    d.rectangle([x0 + 42 * k, y0 + 2 * k, x0 + 52 * k, y0 + 14 * k], fill=(232, 228, 216))
    d.text((x0 + 47 * k, y0 + 8.5 * k), '4', font=font(13 * k), fill=(20, 20, 20), anchor='mm')
    d.rectangle([0, 160 * k, w, h], fill=(22, 24, 27))
    d.rectangle([70 * k, 176 * k, 330 * k, 240 * k], fill=(14, 18, 16))
    ink = (170, 186, 176)
    for i, label in enumerate(['88', '92', '96', '100', '104', '108']):
        d.text(((92 + i * 44) * k, 192 * k), label, font=font(11 * k), fill=ink, anchor='mm')
    for i, label in enumerate(['54', '60', '70', '80', '100', '120', '160']):
        d.text(((88 + i * 37) * k, 226 * k), label, font=font(11 * k), fill=ink, anchor='mm')
    d.text((80 * k, 208 * k), 'FM', font=font(11 * k), fill=ink, anchor='mm')
    d.text((318 * k, 208 * k), 'AM', font=font(11 * k), fill=ink, anchor='mm')
    d.rectangle([213 * k, 180 * k, 216 * k, 236 * k], fill=(196, 54, 30))
    d.rectangle([384 * k, 178 * k, 500 * k, 238 * k], fill=(2, 4, 3))
    d.text((442 * k, 208 * k), '18:30', font=font(40 * k), fill=(134, 242, 207), anchor='mm')
    return im.resize((512, 256), Image.LANCZOS)


def main():
    (OUT / 'textures').mkdir(parents=True, exist_ok=True)
    atlas = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
    parts = {'radio': radio_plate(), 'cb': cb_plate(), 'oil': small_gauge('oil'), 'batt': small_gauge('batt'),
             'shift': shift(), 'lights': lights_icon(), 'led19': led19(), 'tag': tag(), 'icons': icons(), 'pull': pull_icon(), 'vin': vin_plate(), 'tyre': tyre_sticker()}
    for name, image in parts.items():
        x0, y0, x1, y1 = RECTS[name]
        assert image.size == (x1 - x0, y1 - y0), (name, image.size)
        atlas.paste(image, (x0, y0))
    atlas.save(OUT / 'textures/T_Jeep2_Labels.png')
    live_preview().save(OUT / 'textures/T_Jeep2_LivePreview.png')
    decal = Image.new('RGBA', (2048, 512), (0, 0, 0, 0)); d = ImageDraw.Draw(decal)   # body lettering, its own texture
    text(d, (1024, 256), 'SARO 07', 400, fill=(24, 92, 52, 255), spacing=14)
    decal.resize((1024, 256), Image.LANCZOS).save(OUT / 'textures/T_Jeep2_Decal.png')
    (OUT / 'labels.json').write_text(json.dumps({'size': SIZE, 'rects': RECTS}, indent=1))
    print('S47_JEEP2_LABELS', OUT / 'textures/T_Jeep2_Labels.png')


if __name__ == '__main__':
    main()
