#!/usr/bin/env python3
"""Typeset the 1984 SKY WATCH flyer (ART-01 / ROOM-DECOR-03), no image generation.

Fonts are the project's own (unreal/Signal47/Content/Fonts: Oswald, Liberation Serif, JetBrains Mono).
The text is PROP_CONTACT_FLYER_1984 from unreal/ArtSource/Documents/supplemental.json (fictional; no real lecturer, group or seal).
Output: ../docs/poster_skywatch_1984.jpg, 1024 x 1536 (2:3, like the other prints). Seeded, so it comes out the same every time.
Usage: typeset_skywatch.py [fonts_dir]   (default: the repo's Content/Fonts, or S47_FONTS)
"""
import os, random, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
FONTS = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('S47_FONTS', os.path.join(ROOT, 'unreal', 'Signal47', 'Content', 'Fonts'))
OUT = os.path.join(HERE, '..', 'docs', 'poster_skywatch_1984.jpg')
W, H = 1024, 1536
rnd = random.Random(1984)

def font(name, size): return ImageFont.truetype(os.path.join(FONTS, name), size)

def wrap(draw, text, f, width):
    lines = []
    for para in text.split('\n'):
        if not para.strip(): lines.append(''); continue
        cur = ''
        for w in para.split():
            t = (cur + ' ' + w).strip()
            if draw.textlength(t, font=f) <= width: cur = t
            else: lines.append(cur); cur = w
        lines.append(cur)
    return lines

# the ink layer: black where a stencil copy would print, as 'L'
ink = Image.new('L', (W, H), 0)
d = ImageDraw.Draw(ink)
M = 92
y = 96
d.rectangle([M - 30, 60, W - M + 30, H - 60], outline=255, width=6)
d.rectangle([M - 18, 72, W - M + 18, H - 72], outline=255, width=2)
f1 = font('Oswald-Medium.ttf', 128)
for line in ('KEEP WATCH.', 'KEEP NOTES.'):
    d.text((W // 2, y), line, font=f1, fill=255, anchor='ma'); y += 150
y += 20
d.line([M, y, W - M, y], fill=255, width=5); y += 34
f2 = font('Oswald-Medium.ttf', 58)
d.text((W // 2, y), 'SKY WATCH / AN OPEN EVENING', font=f2, fill=255, anchor='ma'); y += 84
f3 = font('LiberationSerif-Bold.ttf', 50)
for line in ('MAY 18, 1984', 'COMMUNITY MEETING ROOM', 'ADMISSION FREE'):
    d.text((W // 2, y), line, font=f3, fill=255, anchor='ma'); y += 62
y += 18
d.line([M, y, W - M, y], fill=255, width=2); y += 30
f4 = font('LiberationSerif-Regular.ttf', 38)
body = ('A public talk on distant lights, visitors in local stories, and the words people use when they describe the sky. Bring a pencil, a watch and questions.\n\n'
        'No confirmed contact will be presented. A strange account can be discussed without accepting its explanation.')
for line in wrap(d, body, f4, W - 2 * M):
    d.text((M, y), line, font=f4, fill=255); y += 47
y += 26
f5 = font('JetBrainsMono-Regular.ttf', 28)
yy = y + 20
d.text((M + 22, yy), 'FIELD NOTE', font=font('JetBrainsMono-Regular.ttf', 30), fill=255); yy += 48
note = ('Observe from a public place with permission. Do not climb towers, enter fenced sites, touch electrical equipment or shine lights at aircraft. '
        'Log time and direction. Compare observations with stars and aircraft before naming a cause.')
for line in wrap(d, note, f5, W - 2 * M - 44):
    d.text((M + 22, yy), line, font=f5, fill=255); yy += 38
d.rectangle([M, y, W - M, yy + 14], outline=255, width=3)
if yy > H - 130: print('WARNING: text runs into the frame', yy, file=sys.stderr)

# a stencil copy: slightly off register, uneven ink, fibres and specks dropping out, a crease or two
ink = ink.rotate(-.5, resample=Image.BICUBIC, fillcolor=0)
ink = ImageChops.offset(ink, 2, -1)
ink = ink.filter(ImageFilter.GaussianBlur(1.1))
noise = Image.effect_noise((W, H), 70).filter(ImageFilter.GaussianBlur(1.6))
fade = Image.linear_gradient('L').resize((W, H)).rotate(8)
ink = ImageChops.multiply(ink, Image.eval(ImageChops.add(noise, Image.new('L', (W, H), 40)), lambda v: min(255, v + 60)))
ink = ImageChops.multiply(ink, Image.eval(fade, lambda v: 200 + v // 5))
speck = Image.new('L', (W, H), 255)
sd = ImageDraw.Draw(speck)
for _ in range(2600):
    x, yv = rnd.randrange(W), rnd.randrange(H); r = rnd.choice((1, 1, 1, 2, 2, 3))
    sd.ellipse([x - r, yv - r, x + r, yv + r], fill=rnd.randrange(0, 120))
ink = ImageChops.multiply(ink, speck.filter(ImageFilter.GaussianBlur(.7)))
for _ in range(7):
    x0 = rnd.randrange(W); sd2 = ImageDraw.Draw(ink); sd2.line([x0, 0, x0 + rnd.randrange(-30, 30), rnd.randrange(80, 600)], fill=0, width=1)

# the paper: cheap, warm, a little mottled, edges darker, one fold
paper = Image.new('RGB', (W, H), (226, 220, 200))
pn = Image.effect_noise((W, H), 26).filter(ImageFilter.GaussianBlur(2.2)).convert('RGB')
paper = ImageChops.blend(paper, ImageChops.multiply(paper, pn), .18)
vig = Image.radial_gradient('L').resize((W, H))
paper = Image.composite(paper, Image.new('RGB', (W, H), (150, 138, 112)), Image.eval(vig, lambda v: 255 - max(0, (v - 150)) * 2).point(lambda v: min(255, v)))
dr = ImageDraw.Draw(paper)
dr.line([0, H // 2, W, H // 2 + 3], fill=(190, 182, 160), width=3)
dr.line([0, H // 2 + 4, W, H // 2 + 7], fill=(238, 233, 216), width=2)
dr.line([W // 3, 0, W // 3 + 4, H], fill=(205, 198, 176), width=2)
# mimeograph ink: purple-blue, not black
tint = Image.new('RGB', (W, H), (52, 40, 112))
out = Image.composite(tint, paper, ink.point(lambda v: int(v * .92)))
out.save(OUT, quality=88, optimize=True, progressive=True, subsampling=0)
print('wrote', os.path.normpath(OUT), out.size)
