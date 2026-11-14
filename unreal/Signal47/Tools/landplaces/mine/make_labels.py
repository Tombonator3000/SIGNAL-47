"""LAND-PLACES-MINE-20261114: the mine's printed pieces as a picture of their own (the important-objects rule: labels are their own
texture). Invented names only, no numbers at all.
  python3 make_labels.py <out dir>         (Pillow; the project's own fonts)
T_LP_MineSign.png  1024 x 1024 RGBA
  top third (UV v 0.66..1)            ESPERANZA / KEEP OUT, hand-painted in oxide red on the sign's board, weathered (alpha: the paint)
  two small squares (UV v 0.40..0.55) the old survey tags on the portal posts: rusted tin, stamped once, the stamping gone (opaque)
The rectangles are build_mine.py's SIGN_RECT, TAGW_RECT and TAGE_RECT (UV, v up; the picture's rows run down).
"""
import random, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else '.').resolve()
OUT.mkdir(parents=True, exist_ok=True)
FONTS = Path(__file__).resolve().parents[3] / 'Content' / 'Fonts'
PRINT = FONTS / 'Oswald-Medium.ttf'
if PRINT.stat().st_size < 1000:                                # a worktree without its LFS files: the main checkout's
    PRINT = Path.home() / 'SIGNAL-47/unreal/Signal47/Content/Fonts/Oswald-Medium.ttf'
S = 1024
SIGN_RECT, TAGW_RECT, TAGE_RECT = (0.0, 0.66, 1.0, 1.0), (0.0, 0.40, 0.18, 0.55), (0.20, 0.40, 0.38, 0.55)


def px(rect):
    u0, v0, u1, v1 = rect
    return int(u0 * S), int((1 - v1) * S), int(u1 * S), int((1 - v0) * S)


def cloud(size, seed, cells, blur):
    rng = random.Random(seed)
    small = Image.new('L', (cells, max(1, cells * size[1] // size[0])))
    small.putdata([rng.randrange(256) for _ in range(small.size[0] * small.size[1])])
    return small.resize(size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(blur))


def sign(out):
    x0, y0, x1, y1 = px(SIGN_RECT)
    W, H = x1 - x0, y1 - y0
    rng = random.Random(1907)
    mask = Image.new('L', (W, H), 0)
    font = ImageFont.truetype(str(PRINT), 132)
    # painted by hand with a flat brush: each letter a little off the line, a little turned
    for text, cy, track in (('ESPERANZA', H * 0.30, 8), ('KEEP OUT', H * 0.74, 14)):
        widths = [font.getbbox(c)[2] - font.getbbox(c)[0] if c != ' ' else 46 for c in text]
        x = (W - sum(widths) - track * (len(text) - 1)) / 2
        for c, w in zip(text, widths):
            if c != ' ':
                g = Image.new('L', (w + 60, 200), 0)
                ImageDraw.Draw(g).text((30 + w / 2, 100), c, font=font, fill=255, anchor='mm')
                g = g.rotate(rng.uniform(-4, 4), resample=Image.BICUBIC)
                mask.paste(255, (int(x - 30), int(cy - 100 + rng.uniform(-6, 6))), g)
            x += w + track
    # runs under a few strokes, where the paint was thick
    d = ImageDraw.Draw(mask)
    for _ in range(9):
        rx, ry = rng.randrange(80, W - 80), rng.choice((H * 0.30 + 50, H * 0.74 + 50))
        d.line((rx, ry, rx + rng.uniform(-2, 2), ry + rng.uniform(10, 34)), fill=200, width=rng.randrange(3, 7))
    mask = mask.filter(ImageFilter.GaussianBlur(1.0))
    # forty summers: blotches gone to bare wood, grain showing through, the lower edge worst
    keep = ImageChops.multiply(cloud((W, H), 4, 16, 9), cloud((W, H), 9, 70, 2))
    keep = keep.point(lambda v: 0 if v < 18 else min(255, int((v - 18) * 6.0)))
    grain = Image.new('L', (W, H), 255)
    gd = ImageDraw.Draw(grain)
    for _ in range(140):
        yy = rng.randrange(H)
        gd.line((0, yy + rng.uniform(-3, 3), W, yy + rng.uniform(-3, 3)), fill=rng.randrange(170, 235), width=1)
    fade = Image.linear_gradient('L').resize((W, H)).point(lambda v: 255 - v * 60 // 255)
    a = ImageChops.multiply(ImageChops.multiply(ImageChops.multiply(mask, keep), grain), fade).point(lambda v: v * 225 // 255)
    paint = Image.merge('RGBA', (Image.new('L', (W, H), 104), Image.new('L', (W, H), 36), Image.new('L', (W, H), 30), a))
    out.paste(paint, (x0, y0))


def tag(out, rect, seed):
    x0, y0, x1, y1 = px(rect)
    W, H = x1 - x0, y1 - y0
    rng = random.Random(seed)
    t = Image.new('RGB', (W, H), (118, 72, 44))
    rust = cloud((W, H), seed, 12, 4)
    t = Image.composite(Image.new('RGB', (W, H), (150, 92, 52)), t, rust)
    pits = cloud((W, H), seed + 3, 60, 1).point(lambda v: 255 if v > 170 else 0)
    t = Image.composite(Image.new('RGB', (W, H), (64, 38, 26)), t, pits)
    d = ImageDraw.Draw(t)
    d.rectangle((2, 2, W - 3, H - 3), outline=(84, 52, 34), width=3)
    d.ellipse((W // 2 - 7, 8, W // 2 + 7, 22), fill=(40, 26, 20))           # the nail hole
    for row in range(3):                                                   # the stamping, rusted past reading
        y = 40 + row * 30
        x = 18
        while x < W - 24:
            if rng.random() < 0.55:
                d.rectangle((x, y, x + rng.randrange(6, 12), y + 14), fill=(96, 60, 40))
            x += rng.randrange(14, 22)
    out.paste(t.filter(ImageFilter.GaussianBlur(0.6)).convert('RGBA'), (x0, y0))


img = Image.new('RGBA', (S, S), (60, 40, 30, 0))
sign(img)
tag(img, TAGW_RECT, 31)
tag(img, TAGE_RECT, 32)
img.save(OUT / 'T_LP_MineSign.png')
print('labels in', OUT)
