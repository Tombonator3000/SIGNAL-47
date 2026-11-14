"""LAND-PLACES-CAIRN-20261114: the cairn's printed pieces as a picture of their own (the important-objects rule: labels are their own
texture). Invented names only, and no number with 4 and 7 in it (the tag: 1961).
  python3 make_labels.py <out dir>         (Pillow; the project's own fonts)
T_LP_CairnLabel.png  1024 x 1024 RGBA
  top band (UV v 0.70..1)        the coffee can's paper label, all the way round: WINDROW / COFFEE, an invented roaster; sun-faded,
                                 water-stained, torn at the foot (alpha: the paper left)
  small rect (UV v 0.36..0.60)   the tin tag on the post (round 2): SURVEY STA. / DO NOT DISTURB / 1961, punched, still read (opaque)
The rectangles are build_cairn.py's CANLABEL_RECT and TAG_RECT (UV, v up; the picture's rows run down). The can's label starts at
the can's front (-y) at u 0.5.
"""
import random, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else '.').resolve()
OUT.mkdir(parents=True, exist_ok=True)
FONTS = Path(__file__).resolve().parents[3] / 'Content' / 'Fonts'


def font(name):
    p = FONTS / name
    if not p.is_file() or p.stat().st_size < 1000:            # a worktree without its LFS files: the main checkout's
        p = Path.home() / 'SIGNAL-47/unreal/Signal47/Content/Fonts' / name
    return p


PRINT = font('Oswald-Medium.ttf')
S = 1024
CANLABEL_RECT, TAG_RECT = (0.0, 0.70, 1.0, 1.0), (0.0, 0.36, 0.36, 0.60)


def px(rect):
    u0, v0, u1, v1 = rect
    return int(u0 * S), int((1 - v1) * S), int(u1 * S), int((1 - v0) * S)


def cloud(size, seed, cells, blur):
    rng = random.Random(seed)
    small = Image.new('L', (cells, max(1, cells * size[1] // size[0])))
    small.putdata([rng.randrange(256) for _ in range(small.size[0] * small.size[1])])
    return small.resize(size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(blur))


def can_label(out):
    x0, y0, x1, y1 = px(CANLABEL_RECT)
    W, H = x1 - x0, y1 - y0
    rng = random.Random(1951)
    paper = Image.new('RGB', (W, H), (214, 196, 160))
    d = ImageDraw.Draw(paper)
    red, brown = (128, 46, 34), (62, 40, 28)
    for yy, hh in ((10, 16), (34, 5), (H - 26, 16), (H - 39, 5)):
        d.rectangle((0, yy, W, yy + hh), fill=red)
    big = ImageFont.truetype(str(PRINT), 92)
    small = ImageFont.truetype(str(PRINT), 26)
    cx = W // 2                                                # the front, toward -y
    d.text((cx, H * 0.40), 'WINDROW', font=big, fill=brown, anchor='mm')
    d.text((cx, H * 0.70), 'COFFEE  ·  REGULAR GRIND', font=small, fill=brown, anchor='mm')
    for side in (cx - W // 3, cx + W // 3):                    # round the back: the small print
        d.text((side, H * 0.40), 'VACUUM PACKED', font=small, fill=brown, anchor='mm')
        d.text((side, H * 0.56), 'ONE POUND NET', font=small, fill=brown, anchor='mm')
    # thirty years in a can under a stone: faded, stained where water got in once, the colours gone toward the paper
    fade = cloud((W, H), 3, 10, 18)
    paper = Image.composite(paper, Image.new('RGB', (W, H), (190, 176, 146)), fade.point(lambda v: min(255, v + 90)))
    stain = cloud((W, H), 8, 24, 6).point(lambda v: 150 if v > 170 else 0).filter(ImageFilter.GaussianBlur(3))
    paper = Image.composite(Image.new('RGB', (W, H), (150, 118, 82)), paper, stain)
    rust = cloud((W, H), 12, 150, 1).point(lambda v: 200 if v > 222 else 0)
    paper = Image.composite(Image.new('RGB', (W, H), (112, 66, 40)), paper, rust)
    # torn: the foot ragged, a strip gone at the seam (u 0 / 1, the back)
    a = Image.new('L', (W, H), 255)
    ad = ImageDraw.Draw(a)
    y = H - 4
    for x in range(0, W, 6):
        y = max(H - 46, min(H - 2, y + rng.randint(-6, 6)))
        ad.rectangle((x, y, x + 6, H), fill=0)
    ad.rectangle((0, 0, 30, H), fill=0)
    ad.rectangle((W - 22, 0, W, H), fill=0)
    a = a.filter(ImageFilter.GaussianBlur(0.8))
    out.paste(Image.merge('RGBA', (*paper.split(), a)), (x0, y0))


def tag(out, rect, seed):
    """Round 2 (the critique: a rusted blank): a tin tag 0.12 x 0.08 m, its letters punched up from the back so they stand proud and
    still read: SURVEY STA. / DO NOT DISTURB / 1961 (no 47). Dull grey zinc, rust come through at the edges, round the nail holes
    (TAG_NAIL in build_cairn.py: 0.034 and 0.028 m off its middle) and in the low ground between the letters."""
    x0, y0, x1, y1 = px(rect)
    W, H = x1 - x0, y1 - y0
    zinc = Image.new('RGB', (W, H), (150, 150, 144))
    zinc = Image.composite(Image.new('RGB', (W, H), (118, 118, 112)), zinc, cloud((W, H), seed, 16, 5))
    edge = Image.new('L', (W, H), 0)
    ImageDraw.Draw(edge).rectangle((10, 10, W - 11, H - 11), fill=255)
    edge = edge.filter(ImageFilter.GaussianBlur(9))
    rustm = ImageChops.multiply(ImageChops.invert(edge), cloud((W, H), seed + 5, 40, 2).point(lambda v: 255 if v > 95 else 0))
    rustm = ImageChops.lighter(rustm, cloud((W, H), seed + 9, 60, 1).point(lambda v: 210 if v > 205 else 0))
    holes = [(W // 2 + sx * round(0.034 / 0.12 * W), H // 2 + sy * round(0.028 / 0.08 * H)) for sx in (-1, 1) for sy in (-1, 1)]
    hd = ImageDraw.Draw(rustm)
    for cx, cy in holes:
        hd.ellipse((cx - 16, cy - 16, cx + 16, cy + 16), fill=200)
    rustm = rustm.filter(ImageFilter.GaussianBlur(1.5))
    t = Image.composite(Image.new('RGB', (W, H), (122, 66, 34)), zinc, rustm)
    lines = (('SURVEY STA.', 40, 0.30), ('DO NOT DISTURB', 31, 0.52), ('1961', 40, 0.74))
    hi, lo = Image.new('L', (W, H), 0), Image.new('L', (W, H), 0)
    for txt, size, fy in lines:
        f = ImageFont.truetype(str(PRINT), size)
        ImageDraw.Draw(hi).text((W // 2 - 2, int(H * fy) - 2), txt, font=f, fill=255, anchor='mm')
        ImageDraw.Draw(lo).text((W // 2 + 2, int(H * fy) + 2), txt, font=f, fill=255, anchor='mm')
        face = Image.new('L', (W, H), 0)
        ImageDraw.Draw(face).text((W // 2, int(H * fy)), txt, font=f, fill=255, anchor='mm')
        t = Image.composite(Image.new('RGB', (W, H), (176, 176, 168)), t, face.point(lambda v: v * 150 // 255))   # the raised faces rubbed bright
    t = Image.composite(Image.new('RGB', (W, H), (48, 44, 40)), t, ImageChops.subtract(lo, hi).point(lambda v: v * 200 // 255))   # their shadow side
    t = Image.composite(Image.new('RGB', (W, H), (205, 205, 196)), t, ImageChops.subtract(hi, lo).point(lambda v: v * 160 // 255))  # their lit side
    d = ImageDraw.Draw(t)
    d.rectangle((3, 3, W - 4, H - 4), outline=(92, 88, 82), width=4)                       # the rolled edge
    for cx, cy in holes:
        d.ellipse((cx - 6, cy - 6, cx + 6, cy + 6), fill=(40, 28, 20))                     # the nail holes (the nails are the model's)
    out.paste(t.filter(ImageFilter.GaussianBlur(0.5)).convert('RGBA'), (x0, y0))


img = Image.new('RGBA', (S, S), (90, 70, 50, 0))
can_label(img)
tag(img, TAG_RECT, 41)
img.save(OUT / 'T_LP_CairnLabel.png')
print('labels in', OUT)
