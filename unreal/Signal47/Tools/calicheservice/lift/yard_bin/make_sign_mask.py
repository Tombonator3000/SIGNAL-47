#!/usr/bin/env python3
"""Lager sjablongmasken til skiltplata paa bingen (kjoeres med vanlig python3 + Pillow, ikke Blender).
R = sjablongtekst, G = naglehoder, B = ubrukt. Plata er 0,80 x 0,24 m; 1280 x 384 px = 1600 px/m.
Skrift: DejaVu Sans Bold (fri lisens, se LICENSE.txt). Broene i bokstavene skjaeres her."""
import sys
from PIL import Image, ImageDraw, ImageFont
W, H = 1280, 384
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
out = sys.argv[1] if len(sys.argv) > 1 else 'sign_mask.png'
text = Image.new('L', (W, H), 0)
d = ImageDraw.Draw(text)
def line(s, size, y, track):
    f = ImageFont.truetype(FONT, size)
    widths = [d.textlength(c, font=f) for c in s]
    total = sum(widths) + track * (len(s) - 1)
    x = (W - total) / 2
    for c, w in zip(s, widths):
        d.text((x, y), c, font=f, fill=255)
        if c in 'ABDOPQR04689':            # sjablongbro: loddrett spalte gjennom lukkede former
            cx = x + w * (0.56 if c in 'BDPR' else 0.5)
            d.rectangle([cx - size * 0.035, y, cx + size * 0.035, y + size * 1.3], fill=0)
        x += w + track
line('CALICHE MOTOR SERVICE', 66, 78, 5)
line('YARD REFUSE', 100, 206, 12)
riv = Image.new('L', (W, H), 0)
r = ImageDraw.Draw(riv)
for cx in (40, W // 2, W - 40):
    for cy in (36, H - 36):
        r.ellipse([cx - 13, cy - 13, cx + 13, cy + 13], fill=255)
Image.merge('RGB', (text, riv, Image.new('L', (W, H), 0))).save(out)
print('wrote', out)
