"""LAND-PLACES-LINESHACK-20261114: the line shack's printed and written pieces, as pictures of their own (the important-objects rule:
labels are their own texture). Invented names only; no number with the digits 47 in it.
  python3 make_labels.py <out dir>         (Pillow; the project's own fonts)
T_LP_ShackCalendar.png  640 x 1024 RGB    CALICHE FEED & SEED, 1971: a windmill print, the April leaf (the month the last line rider left
                                          it on; the town's own invented store, S47LocationCards), sun-faded, fly-specked, curled
T_LP_ShackTally.png     256 x 1024 RGBA   pencil on the door frame's inner edge: groups of four and a stroke, the last group three
T_LP_ShackPage.png      256 x 192 RGB     Reyes's notebook page, folded small (book_shack): only its outside shows
"""
import calendar, random, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else '.').resolve()
OUT.mkdir(parents=True, exist_ok=True)
import os
FONTS = Path(__file__).resolve().parents[3] / 'Content' / 'Fonts'
if os.environ.get('S47_FONTS'):
    FONTS = Path(os.environ['S47_FONTS'])
elif (FONTS / 'Oswald-Medium.ttf').stat().st_size < 4096:      # a Git LFS pointer (a worktree without the files): the main checkout's
    FONTS = Path.home() / 'SIGNAL-47' / 'unreal' / 'Signal47' / 'Content' / 'Fonts'
PRINT, SERIF, SERIFB, HAND = FONTS / 'Oswald-Medium.ttf', FONTS / 'LiberationSerif-Regular.ttf', FONTS / 'LiberationSerif-Bold.ttf', FONTS / 'ReenieBeanie-Regular.ttf'
GROUPS = 8          # full groups of five on the door frame; then the last, of three (the finding: "The last group stops at three")


def cloud(size, seed, cells, blur):
    """Soft blotches, 0..255."""
    rng = random.Random(seed)
    small = Image.new('L', (cells, max(1, cells * size[1] // size[0])))
    small.putdata([rng.randrange(256) for _ in range(small.size[0] * small.size[1])])
    return small.resize(size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(blur))


def no47(text):
    assert '47' not in text, text
    return text


def calendar_leaf():
    W, H = 640, 1024
    rng = random.Random(1971)
    paper = (222, 208, 176)
    im = Image.new('RGB', (W, H), paper)
    d = ImageDraw.Draw(im)
    ink = (58, 44, 34)
    red = (150, 52, 40)
    big, mid, small = ImageFont.truetype(str(SERIFB), 64), ImageFont.truetype(str(SERIFB), 44), ImageFont.truetype(str(SERIF), 26)
    d.text((W // 2, 70), no47('CALICHE'), font=big, fill=ink, anchor='mm')
    d.text((W // 2, 140), no47('FEED & SEED'), font=mid, fill=ink, anchor='mm')
    d.text((W // 2, 190), no47('Grain · Salt · Wire · Windmill Parts'), font=small, fill=ink, anchor='mm')
    d.text((W // 2, 245), no47('1971'), font=ImageFont.truetype(str(SERIFB), 48), fill=red, anchor='mm')
    # the print: a windmill over a mesa, drawn in line
    x0, y0, x1, y1 = 60, 280, W - 60, 560
    d.rectangle((x0, y0, x1, y1), outline=ink, width=3)
    sky = Image.new('RGB', (x1 - x0 - 6, y1 - y0 - 6), (206, 196, 168))
    im.paste(sky, (x0 + 3, y0 + 3))
    hy = y0 + 200
    d.line([(x0 + 3, hy), (x0 + 120, hy - 4), (x0 + 200, hy - 46), (x0 + 330, hy - 50), (x0 + 360, hy - 10), (x1 - 3, hy - 6)], fill=ink, width=3)
    for k in range(14):                                                  # the plain, in strokes
        yy = hy + 12 + k * 5
        d.line([(x0 + 10 + rng.randrange(40), yy), (x0 + 120 + rng.randrange(300), yy)], fill=(120, 104, 80), width=1)
    tx, tb, tt = x0 + 150, hy + 30, y0 + 70                              # the tower
    d.line([(tx - 30, tb), (tx - 4, tt), (tx + 4, tt), (tx + 30, tb)], fill=ink, width=3)
    for f in (0.3, 0.55, 0.8):
        yy = tb - (tb - tt) * f
        w = 30 - 26 * f
        d.line([(tx - w, yy), (tx + w, yy)], fill=ink, width=2)
    for k in range(12):
        import math
        a = 2 * math.pi * k / 12
        d.line([(tx, tt - 6), (tx + 34 * math.cos(a), tt - 6 + 34 * math.sin(a))], fill=ink, width=2)
    d.polygon([(tx + 6, tt - 8), (tx + 70, tt - 20), (tx + 70, tt + 8)], outline=ink)
    # the month: April 1971
    d.text((W // 2, 600), 'APRIL', font=ImageFont.truetype(str(SERIFB), 42), fill=ink, anchor='mm')
    gx0, gy0, cw, ch = 50, 640, (W - 100) / 7, 62
    heads = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT']
    hf, df = ImageFont.truetype(str(PRINT), 22), ImageFont.truetype(str(SERIF), 34)
    for i, h in enumerate(heads):
        d.text((gx0 + cw * (i + 0.5), gy0), h, font=hf, fill=red if i == 0 else ink, anchor='mm')
    cal = calendar.Calendar(firstweekday=6)
    row = 0
    for week in cal.monthdayscalendar(1971, 4):
        for i, day in enumerate(week):
            cx, cy = gx0 + cw * i, gy0 + 20 + row * ch
            d.rectangle((cx, cy, cx + cw, cy + ch), outline=(150, 132, 104), width=1)
            if day:
                d.text((cx + cw - 10, cy + 8), no47(str(day)), font=df, fill=red if i == 0 else ink, anchor='ra')
        row += 1
    # somebody's pencil ring round a day long ago, and a nail hole at the top
    d.ellipse((gx0 + cw * 4 + 6, gy0 + 20 + ch + 4, gx0 + cw * 5 - 4, gy0 + 20 + 2 * ch - 4), outline=(96, 92, 96), width=2)
    d.ellipse((W // 2 - 7, 12, W // 2 + 7, 26), fill=(40, 30, 22))
    # thirty years in a dry shack: faded to the light, yellowed at the edges, fly specks, a water stain, curled corners shadowed
    fade = cloud((W, H), 4, 6, 40).point(lambda v: 40 + v // 4)
    im = Image.composite(Image.new('RGB', (W, H), (236, 226, 196)), im, fade)
    edge = Image.new('L', (W, H), 0)
    ImageDraw.Draw(edge).rectangle((0, 0, W - 1, H - 1), outline=255, width=26)
    edge = edge.filter(ImageFilter.GaussianBlur(22))
    im = Image.composite(Image.new('RGB', (W, H), (176, 140, 90)), im, edge.point(lambda v: v * 160 // 255))
    stain = cloud((W, H), 9, 10, 18).point(lambda v: 0 if v < 170 else (v - 170) * 2)
    im = Image.composite(Image.new('RGB', (W, H), (182, 150, 104)), im, stain.point(lambda v: v * 120 // 255))
    d = ImageDraw.Draw(im)
    for _ in range(90):
        x, y = rng.randrange(W), rng.randrange(H)
        r = 1
        d.ellipse((x - r, y - r, x + r, y + r), fill=(70, 56, 40))
    im.save(OUT / 'T_LP_ShackCalendar.png')


def tally():
    """Pencil on bleached wood: only the marks, in alpha (the jamb's own wood shows round them)."""
    W, H = 256, 1024
    rng = random.Random(1986)
    a = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(a)
    y = 30
    groups = [5] * GROUPS + [3]
    # not a ruler's work: each group leans its own way, the strokes of uneven length, pressure and slant, some gone over twice, the
    # crossing stroke at its own angle and not always all the way across; the gaps between groups uneven
    for g, n in enumerate(groups):
        x0 = 50 + rng.randrange(-14, 15)
        h = rng.randrange(52, 82)
        lean = rng.uniform(-14, 12)
        dx = rng.randrange(19, 31)
        for k in range(min(n, 4)):
            x = x0 + k * dx + rng.randrange(-5, 6)
            top, bot = y + rng.randrange(-6, 9), y + h + rng.randrange(-10, 7)
            sl = lean + rng.uniform(-6, 6)
            ink = rng.randrange(110, 245)
            wd = rng.choice((3, 4, 4, 5, 6))
            d.line([(x + sl / 2, top), (x - sl / 2, bot)], fill=ink, width=wd)
            if rng.random() < 0.3:
                d.line([(x + sl / 2 + 2, top + 3), (x - sl / 2 + 1, bot - 4)], fill=min(255, ink + 10), width=max(2, wd - 2))
        if n == 5:
            xa, xb = x0 - rng.randrange(6, 20), x0 + 3 * dx + rng.randrange(8, 26)
            d.line([(xa, y + h - rng.randrange(2, 22)), (xb, y + rng.randrange(0, 26))], fill=rng.randrange(130, 230), width=rng.choice((3, 4, 5)))
        y += h + rng.randrange(14, 40)
    # graphite: grainy, a little smudged, lighter where a thumb has gone over the oldest
    grain = cloud((W, H), 3, 300, 0.5).point(lambda v: 255 if v > 90 else 120)
    a = ImageChops.multiply(a.filter(ImageFilter.GaussianBlur(0.9)), grain)
    old = Image.linear_gradient('L').resize((W, H)).point(lambda v: 150 + v * 105 // 255)     # the top groups the oldest, fainter
    a = ImageChops.multiply(a, old)
    out = Image.merge('RGBA', (Image.new('L', (W, H), 52), Image.new('L', (W, H), 52), Image.new('L', (W, H), 58), a))
    out.save(OUT / 'T_LP_ShackTally.png')


def page():
    W, H = 256, 192
    rng = random.Random(402)
    im = Image.new('RGB', (W, H), (214, 205, 176))
    d = ImageDraw.Draw(im)
    for y in range(18, H, 19):
        d.line((0, y, W, y), fill=(160, 176, 194), width=1)
    d.line((30, 0, 30, H), fill=(196, 132, 126), width=1)
    hand = ImageFont.truetype(str(HAND), 26)
    for i, t in enumerate(['Apr 2', 'the count on the', 'door frame']):
        d.text((38 + rng.randrange(-2, 3), 4 + 19 * i), no47(t), font=hand, fill=(66, 64, 74))
    d.line((W // 2, 0, W // 2 + 3, H), fill=(170, 160, 132), width=3)          # a fold
    d.line((0, H // 2, W, H // 2 - 2), fill=(176, 166, 140), width=2)
    dust = cloud((W, H), 6, 12, 8).point(lambda v: 0 if v < 140 else (v - 140) * 2)
    im = Image.composite(Image.new('RGB', (W, H), (150, 128, 96)), im, dust.point(lambda v: v * 100 // 255))
    im.save(OUT / 'T_LP_ShackPage.png')


calendar_leaf()
tally()
page()
print('labels in', OUT)
