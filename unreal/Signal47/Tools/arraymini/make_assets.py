#!/usr/bin/env python3
"""ARRAY-MINI round 2 (20 Nov 2026): the art of the junction box minigames, cut from three project-made 1986 photo references.

Sources (unreal/ArtSource/ArrayMini/src, generated with ChatGPT for this project, prompts beside them):
  box_gpt1986.png    the open junction cabinet
  meter_gpt1986.png  a field-strength meter case with a blank dial card (the scale is printed on here)
  tools_gpt1986.png  the tool roll: continuity tester, glove, carton of fuses
Writes unreal/ArtSource/ArrayMini/T_ArrayMini_{Box,Meter,Roll,Parts}.png and
Source/Signal47/Private/S47ArrayMiniAtlas.inl (where each part sits in T_ArrayMini_Parts, and where it belongs on the photo).
Plain Python + Pillow, no engine. Then Tools/arraymini/import_assets.sh imports the four PNGs to /Game/Signal47/ArrayMini.
All coordinates are pixels of box_gpt1986.png (1672 x 941) unless said otherwise.
"""
import math, random, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageFont, ImageMath, ImageEnhance

HERE = Path(__file__).resolve().parent
UNREAL = HERE.parents[2]
ART = UNREAL / 'ArtSource' / 'ArrayMini'
SRC = ART / 'src'
INL = UNREAL / 'Signal47' / 'Source' / 'Signal47' / 'Private' / 'S47ArrayMiniAtlas.inl'
PREVIEW = Path(sys.argv[1]) if len(sys.argv) > 1 else None
random.seed(47)

box = Image.open(SRC / 'box_gpt1986.png').convert('RGB')
meter = Image.open(SRC / 'meter_gpt1986.png').convert('RGB')
tools = Image.open(SRC / 'tools_gpt1986.png').convert('RGB')
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
FONTN = '/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf'


def feather_mask(size, shape, blur=2.0, ss=3):
    """An L mask: shape(draw, scale) draws white at ss times the size; blurred a little."""
    m = Image.new('L', (size[0] * ss, size[1] * ss), 0)
    shape(ImageDraw.Draw(m), ss)
    m = m.resize(size, Image.LANCZOS)
    return m.filter(ImageFilter.GaussianBlur(blur)) if blur > 0 else m


def mean(img, rect, gain=1.0):
    return tuple(int(min(255, v * gain)) for v in img.crop(rect).resize((1, 1), Image.BOX).getpixel((0, 0)))


def wall_fill(img, hole, bbox, corners, detail_from):
    """Paint the hole of img (inside bbox) as bare cabinet wall: its light a smooth blend of four wall colours measured beside it
    (corners: top left, top right, bottom left, bottom right), its grain and specks from another piece of wall (detail_from)."""
    g = Image.new('RGB', (2, 2))
    g.putdata(list(corners))
    w, h = bbox[2] - bbox[0], bbox[3] - bbox[1]
    est = Image.new('RGB', img.size)
    est.paste(g.resize((w + w, h + h), Image.BICUBIC).crop((w // 2, h // 2, w // 2 + w, h // 2 + h)), (bbox[0], bbox[1]))
    patch = img.crop(detail_from)
    hp = ImageChops.subtract(patch, patch.filter(ImageFilter.GaussianBlur(7)), 1.0, 128)
    tile = Image.new('RGB', img.size)
    pw, ph = patch.size
    flips = [hp, hp.transpose(Image.FLIP_LEFT_RIGHT), hp.transpose(Image.FLIP_TOP_BOTTOM), hp.transpose(Image.ROTATE_180)]
    for ty in range(0, img.size[1], ph):
        for tx in range(0, img.size[0], pw):
            tile.paste(flips[((tx // pw) + 2 * (ty // ph)) % 4], (tx, ty))
    filled = ImageChops.add(est, tile, 1.0, -128)
    return Image.composite(filled, img, hole)


def warm(im, by=(1.0, 0.86, 0.62), grain=7):
    """A drawn part into the photo's light: the flashlight's warmth, and film grain."""
    r, g, b = im.convert('RGB').split()
    out = Image.merge('RGB', [c.point(lambda v, k=k: int(min(255, v * k))) for c, k in zip((r, g, b), by)])
    n = Image.effect_noise(im.size, grain).convert('L')
    out = ImageChops.add(out, Image.merge('RGB', [n, n, n]), 1.0, -128)
    if im.mode == 'RGBA':
        out.putalpha(im.getchannel('A'))
    return out


def ss_draw(size, paint, ss=4, blur=0.6):
    im = Image.new('RGBA', (size[0] * ss, size[1] * ss), (0, 0, 0, 0))
    paint(ImageDraw.Draw(im), ss)
    im = im.resize(size, Image.LANCZOS)
    return im.filter(ImageFilter.GaussianBlur(blur)) if blur else im


parts = {}   # name -> (RGBA image, (photo x, photo y) of its top left or None)


def add(name, im, at=None):
    parts[name] = (im.convert('RGBA'), at)


def cut(src, rect, mask_shape, blur=1.5):
    c = src.crop(rect).convert('RGBA')
    c.putalpha(feather_mask(c.size, mask_shape, blur))
    return c


# ---------------------------------------------------------------- the box itself
base = box.copy()

# the breaker's handle comes off the photo (it is a part that turns): its tips painted out to the dial's own dark
KNOB_C = (1283, 265)
KNOB_R = 63
HANDLE_C, HANDLE_A, HANDLE_B, HANDLE_TURN = (1291, 268), 82, 33, math.degrees(math.atan2(119, 78))  # the long axis, from +x


def handle_poly(cx, cy, a, b, turn_deg, s=1, n=40):
    t = math.radians(turn_deg)
    return [((cx + a * math.cos(u) * math.cos(t) - b * math.sin(u) * math.sin(t)) * s,
             (cy + a * math.cos(u) * math.sin(t) + b * math.sin(u) * math.cos(t)) * s) for u in [2 * math.pi * i / n for i in range(n)]]


KB = (KNOB_C[0] - 96, KNOB_C[1] - 96, KNOB_C[0] + 96, KNOB_C[1] + 96)


def knob_shape(d, s):
    d.ellipse([(96 - KNOB_R) * s, (96 - KNOB_R) * s, (96 + KNOB_R) * s, (96 + KNOB_R) * s], fill=255)
    d.polygon(handle_poly(HANDLE_C[0] - KB[0], HANDLE_C[1] - KB[1], HANDLE_A, HANDLE_B, HANDLE_TURN, s), fill=255)


add('knob', cut(box, KB, knob_shape, 1.2), (KB[0], KB[1]))
erase = Image.new('L', base.size, 0)
ImageDraw.Draw(erase).polygon(handle_poly(HANDLE_C[0], HANDLE_C[1], HANDLE_A + 5, HANDLE_B + 5, HANDLE_TURN), fill=255)
ring = Image.new('L', base.size, 0)
ImageDraw.Draw(ring).ellipse([KNOB_C[0] - KNOB_R + 3, KNOB_C[1] - KNOB_R + 3, KNOB_C[0] + KNOB_R - 3, KNOB_C[1] + KNOB_R - 3], fill=255)
erase = ImageChops.subtract(erase, ring).filter(ImageFilter.GaussianBlur(2))
dark = Image.new('RGB', base.size, (30, 26, 34))
dark = ImageChops.add(dark, Image.effect_noise(base.size, 5).convert('RGB'), 1.0, -128)
base = Image.composite(dark, base, erase)

# ---------------------------------------------------------------- fuses
FUSE_X = [316 + 90.6 * i for i in range(6)]
FY0, FY1 = 178, 340


def fuse_shape(d, s):
    d.rounded_rectangle([4 * s, 8 * s, 46 * s, 156 * s], radius=9 * s, fill=255)


new = cut(box, (int(FUSE_X[4]) - 25, FY0, int(FUSE_X[4]) + 25, FY1), fuse_shape, 1.2)
rgb = ImageEnhance.Brightness(new.convert('RGB')).enhance(1.16)
rgb = ImageEnhance.Contrast(rgb).enhance(1.08)
rgb.putalpha(new.getchannel('A'))
add('fuse_new', rgb)   # drawn centred on a holder: 50 x 162
# an empty holder: the bakelite where the glass was, in the clips' shadow
bak = box.crop((352, FY0 + 26, 372, FY1 - 24))
emp = Image.new('RGB', (40, bak.size[1]))
emp.paste(bak, (0, 0)); emp.paste(bak.transpose(Image.FLIP_LEFT_RIGHT), (20, 0))
emp = ImageEnhance.Brightness(emp).enhance(0.62).convert('RGBA')
emp.putalpha(feather_mask(emp.size, lambda d, s: d.rounded_rectangle([3 * s, 3 * s, 37 * s, (emp.size[1] - 3) * s], radius=5 * s, fill=255), 2.0))
add('fuse_empty', emp)   # 40 x 112, centred on the holder
# soot: on a blown fuse's glass, and in a burnt relay
soot = Image.effect_noise((96, 160), 90).filter(ImageFilter.GaussianBlur(5)).point(lambda v: max(0, min(255, int((v - 96) * 3.2))))
fall = feather_mask((96, 160), lambda d, s: d.ellipse([10 * s, 8 * s, 86 * s, 152 * s], fill=255), 9)
sootc = Image.new('RGBA', (96, 160), (16, 11, 8, 0))
sootc.putalpha(ImageChops.multiply(ImageChops.lighter(soot, fall.point(lambda v: int(v * .8))), fall).point(lambda v: int(v * .96)))
add('soot', sootc)

# ---------------------------------------------------------------- relays
RELAY_X = [921, 1067]
WALL_DETAIL = (604, 640, 764, 790)
for i, cx in enumerate(RELAY_X):
    hole = Image.new('L', base.size, 0)
    d = ImageDraw.Draw(hole)
    d.rounded_rectangle([cx - 66, 112, cx + 66, 296], radius=44, fill=255)   # the glass
    d.rectangle([cx - 66, 200, cx + 66, 296], fill=255)
    d.rectangle([cx - 84, 150, cx - 60, 296], fill=255)                       # and the shadow it threw to the left
    hole = hole.filter(ImageFilter.GaussianBlur(2.5))
    above = (cx - 60, 96, cx + 60, 108)
    side = (990, 130, 998, 200) if i == 0 else (1142, 120, 1160, 200)
    ca, cs = mean(box, above), mean(box, side)
    left = ca if i == 0 else mean(box, (990, 130, 998, 200))
    filled = wall_fill(box, hole, (cx - 90, 104, cx + 72, 300), (left, cs, tuple(int(v * .9) for v in left), tuple(int(v * .92) for v in cs)), WALL_DETAIL)
    # the socket's own shadow on the wall, a little
    sh = Image.new('L', base.size, 0)
    ImageDraw.Draw(sh).ellipse([cx - 80, 262, cx + 70, 310], fill=90)
    filled = Image.composite(Image.new('RGB', base.size, (20, 18, 14)), filled, sh.filter(ImageFilter.GaussianBlur(10)))
    r = (cx - 90, 104, cx + 72, 300)
    p = filled.crop(r).convert('RGBA')
    p.putalpha(hole.crop(r))
    add('relay_gone%d' % i, p, (r[0], r[1]))


def relay_shape(d, s):
    d.rounded_rectangle([8 * s, 6 * s, 126 * s, 190 * s], radius=42 * s, fill=255)
    d.rectangle([8 * s, 100 * s, 126 * s, 180 * s], fill=255)
    d.rounded_rectangle([2 * s, 176 * s, 132 * s, 236 * s], radius=6 * s, fill=255)


rel = cut(box, (1001, 110, 1135, 350), relay_shape, 1.4)
relb = ImageEnhance.Brightness(rel.convert('RGB')).enhance(1.12)
relb.putalpha(rel.getchannel('A'))
add('relay', relb)   # 134 x 240: a new relay, seated (its top left 66 left of and 155 above the socket's middle at y 265)


def octal(top_view):
    """An octal base 128 across. top_view: the socket (holes and the keyway); else the relay's own base (pins and the key)."""
    def paint(d, s):
        c = 64 * s
        if not top_view:
            d.ellipse([2 * s, 2 * s, 126 * s, 126 * s], fill=(150, 160, 150, 70), outline=(215, 220, 205, 150), width=2 * s)   # the glass behind
        d.ellipse([10 * s, 10 * s, 118 * s, 118 * s], fill=(16, 15, 15, 255), outline=(52, 50, 48, 255), width=2 * s)
        d.ellipse([15 * s, 15 * s, 113 * s, 113 * s], fill=(24, 22, 21, 255) if top_view else (58, 36, 22, 255))
        d.arc([13 * s, 13 * s, 115 * s, 115 * s], 200, 290, fill=(105, 100, 92, 255), width=2 * s)
        for k in range(8):
            a = math.radians(22.5 + 45 * k)
            x, y = c + math.cos(a) * 33 * s, c + math.sin(a) * 33 * s
            if top_view:
                d.ellipse([x - 7 * s, y - 7 * s, x + 7 * s, y + 7 * s], fill=(120, 88, 34, 255))
                d.ellipse([x - 4.5 * s, y - 4.5 * s, x + 4.5 * s, y + 4.5 * s], fill=(6, 5, 4, 255))
            else:
                d.ellipse([x - 6 * s, y - 6 * s, x + 6 * s, y + 6 * s], fill=(92, 88, 78, 255))
                d.ellipse([x - 5 * s, y - 6 * s, x + 3 * s, y + 2 * s], fill=(205, 198, 176, 255))
                d.ellipse([x - 3 * s, y - 4.5 * s, x, y - 1.5 * s], fill=(255, 250, 230, 255))
        if top_view:
            d.ellipse([c - 14 * s, c - 14 * s, c + 14 * s, c + 14 * s], fill=(5, 5, 4, 255), outline=(70, 66, 60, 255), width=s)
            d.rectangle([c - 5 * s, c - 21 * s, c + 5 * s, c - 10 * s], fill=(5, 5, 4, 255))                 # the keyway, up
            d.rounded_rectangle([c - 7 * s, 4 * s, c + 7 * s, 13 * s], radius=3 * s, fill=(214, 168, 30, 255))   # a dab of yellow paint at it
        else:
            d.ellipse([c - 13 * s, c - 13 * s, c + 13 * s, c + 13 * s], fill=(20, 19, 18, 255), outline=(96, 92, 84, 255), width=s)
            d.rectangle([c - 4.5 * s, c - 20 * s, c + 4.5 * s, c - 10 * s], fill=(96, 92, 84, 255))           # the key, up
            d.ellipse([c - 6 * s, c - 8 * s, c + 1 * s, c - 1 * s], fill=(70, 68, 62, 255))
            d.rounded_rectangle([c - 6 * s, 3 * s, c + 6 * s, 12 * s], radius=3 * s, fill=(196, 44, 26, 255))   # red paint at the key
    return warm(ss_draw((128, 128), paint), grain=9)


add('socket', octal(True))
add('base', octal(False))

# ---------------------------------------------------------------- the splice: the feed's wires off, the gland 58 lower
GLAND_DOWN = 58
sp = box.copy()
hole = Image.new('L', sp.size, 0)
d = ImageDraw.Draw(hole)
d.rectangle([694, 604, 1040, 792], fill=255)
d.rectangle([796, 792, 906, 812], fill=255)
hole = hole.filter(ImageFilter.GaussianBlur(2.0))
sp = wall_fill(sp, hole, (690, 600, 1044, 816), (mean(box, (640, 630, 690, 660)), mean(box, (1046, 640, 1070, 662)), mean(box, (640, 760, 690, 790)), mean(box, (1010, 772, 1040, 796))), WALL_DETAIL)
# the strip's lower edge and its shadow, where the wires crossed it: from the clean cell under terminal 11
cell = box.crop((1032, 598, 1072, 640))
fade = Image.new('L', cell.size, 255)
ImageDraw.Draw(fade).rectangle([0, 30, 40, 42], fill=0)
fade = fade.filter(ImageFilter.GaussianBlur(4))
for n in range(1, 10):
    sp.paste(cell, (1032 - 40 * n, 598), fade)


def gland_shape(d, s):
    for x0, y0, x1, y1 in ((26, 0, 90, 26), (14, 22, 104, 50), (5, 48, 116, 96), (17, 94, 107, 260)):
        d.rounded_rectangle([x0 * s, y0 * s, x1 * s, y1 * s], radius=4 * s, fill=255)


gl = cut(box, (786, 684, 908, 941), gland_shape, 1.5)
# its shadow on the wall to the left, then the gland
shd = Image.new('L', sp.size, 0)
ImageDraw.Draw(shd).rectangle([770, 700 + GLAND_DOWN, 800, 800], fill=120)
sp = Image.composite(Image.new('RGB', sp.size, (30, 24, 16)), sp, shd.filter(ImageFilter.GaussianBlur(9)))
sp.paste(gl, (786, 684 + GLAND_DOWN), gl)
SPLICE_RECT = (684, 596, 1050, 941)
add('splice', sp.crop(SPLICE_RECT).convert('RGBA'), (SPLICE_RECT[0], SPLICE_RECT[1]))

# ---------------------------------------------------------------- the drive motor (the gearbox in its cutout)
HOUSE = (336, 566, 540, 780)


def house_shape(d, s):
    d.rounded_rectangle([8 * s, 8 * s, 196 * s, 206 * s], radius=10 * s, fill=255)


old = cut(box, HOUSE, house_shape, 2.0)
add('motor_old', old, (HOUSE[0], HOUSE[1]))
r, g, b = old.convert('RGB').split()
fresh = Image.merge('RGB', (r.point(lambda v: int(v * .80)), g.point(lambda v: int(min(255, v * 1.0))), b.point(lambda v: int(min(255, v * 1.06)))))
fresh = ImageEnhance.Color(fresh.filter(ImageFilter.GaussianBlur(0.8))).enhance(0.55)
fresh = ImageEnhance.Brightness(fresh).enhance(1.12)
fresh.putalpha(old.getchannel('A'))
add('motor_new', fresh, (HOUSE[0], HOUSE[1]))


def cavity_paint(d, s):
    d.rounded_rectangle([6 * s, 6 * s, 198 * s, 208 * s], radius=10 * s, fill=(7, 6, 5, 255))
    d.rounded_rectangle([14 * s, 16 * s, 190 * s, 198 * s], radius=8 * s, fill=(15, 13, 10, 255))
    d.line([14 * s, 198 * s, 190 * s, 198 * s], fill=(62, 52, 36, 255), width=2 * s)   # the lip the lamp reaches
    d.line([190 * s, 30 * s, 190 * s, 198 * s], fill=(48, 40, 28, 255), width=2 * s)


add('motor_gone', warm(ss_draw((204, 214), cavity_paint, blur=1.6), grain=6), (HOUSE[0], HOUSE[1]))
bolt = cut(box, (438 - 20, 607 - 20, 438 + 20, 607 + 20), lambda d, s: d.ellipse([3 * s, 3 * s, 37 * s, 37 * s], fill=255), 1.2)
add('bolt', bolt)


def hole_paint(d, s):
    d.ellipse([5 * s, 5 * s, 35 * s, 35 * s], fill=(40, 34, 26, 255))
    d.ellipse([9 * s, 9 * s, 31 * s, 31 * s], fill=(4, 3, 3, 255))
    d.arc([8 * s, 8 * s, 32 * s, 32 * s], 20, 110, fill=(120, 104, 72, 255), width=2 * s)
    d.ellipse([15 * s, 15 * s, 25 * s, 25 * s], fill=(58, 52, 44, 255))   # the stud's end


add('bolt_hole', warm(ss_draw((40, 40), hole_paint, blur=0.8), grain=8))


def crank_paint(d, s):
    # hub at (30,30), the arm to the right, the grip at its end
    d.rounded_rectangle([24 * s, 22 * s, 118 * s, 38 * s], radius=7 * s, fill=(74, 72, 66, 255))
    d.line([30 * s, 25 * s, 114 * s, 25 * s], fill=(150, 146, 132, 255), width=2 * s)
    d.ellipse([10 * s, 10 * s, 50 * s, 50 * s], fill=(58, 56, 52, 255), outline=(24, 22, 20, 255), width=2 * s)
    d.regular_polygon((30 * s, 30 * s, 10 * s), 6, fill=(120, 116, 104, 255))
    d.ellipse([100 * s, 12 * s, 136 * s, 48 * s], fill=(34, 20, 12, 255), outline=(12, 8, 6, 255), width=2 * s)
    d.ellipse([106 * s, 16 * s, 122 * s, 30 * s], fill=(96, 60, 34, 255))


add('crank', warm(ss_draw((140, 60), crank_paint, blur=0.9), grain=8))


def shaft_paint(d, s):
    c = 60 * s
    d.ellipse([4 * s, 4 * s, 116 * s, 116 * s], fill=(26, 24, 21, 255), outline=(70, 64, 52, 255), width=2 * s)
    for k in range(4):
        a = math.radians(45 + 90 * k)
        d.ellipse([c + math.cos(a) * 44 * s - 5 * s, c + math.sin(a) * 44 * s - 5 * s, c + math.cos(a) * 44 * s + 5 * s, c + math.sin(a) * 44 * s + 5 * s], fill=(8, 7, 6, 255))
    d.ellipse([38 * s, 38 * s, 82 * s, 82 * s], fill=(120, 116, 104, 255), outline=(40, 38, 34, 255), width=2 * s)
    d.ellipse([42 * s, 41 * s, 70 * s, 66 * s], fill=(170, 164, 146, 255))
    d.ellipse([54 * s, 54 * s, 66 * s, 66 * s], fill=(30, 28, 26, 255))
    d.rounded_rectangle([54 * s, 12 * s, 66 * s, 40 * s], radius=2 * s, fill=(206, 198, 170, 255), outline=(40, 38, 34, 255), width=s)   # the key, up


add('shaft', warm(ss_draw((120, 120), shaft_paint, blur=0.9), grain=8))

# ---------------------------------------------------------------- glow, and the trim's knob
glow = Image.new('RGBA', (64, 64), (255, 255, 255, 0))
ga = Image.new('L', (64, 64), 0)
for rr in range(32, 0, -1):
    ImageDraw.Draw(ga).ellipse([32 - rr, 32 - rr, 32 + rr, 32 + rr], fill=int(255 * (1 - rr / 32) ** 2))
glow.putalpha(ga)
add('glow', glow)


def knob_paint(d, s):
    d.rounded_rectangle([10 * s, 14 * s, 62 * s, 122 * s], radius=8 * s, fill=(0, 0, 0, 120))            # its shadow
    d.rounded_rectangle([4 * s, 4 * s, 56 * s, 112 * s], radius=8 * s, fill=(20, 19, 18, 255), outline=(60, 57, 52, 255), width=2 * s)
    for k in range(9):
        d.line([10 * s, (16 + k * 10) * s, 50 * s, (16 + k * 10) * s], fill=(52, 50, 46, 255), width=2 * s)
    d.rectangle([28 * s, 6 * s, 32 * s, 110 * s], fill=(226, 220, 196, 255))


add('trim', warm(ss_draw((66, 126), knob_paint, blur=0.8), grain=7))

# ---------------------------------------------------------------- the relay tray: a new relay lying on a piece of the roll
tray = tools.crop((1010, 650, 1560, 925)).resize((330, 165), Image.LANCZOS).convert('RGBA')
lying = relb.rotate(90, expand=True, resample=Image.BICUBIC).resize((200, 112), Image.LANCZOS)
shadow = Image.new('RGBA', tray.size, (0, 0, 0, 0))
shadow.paste((0, 0, 0, 150), (72, 36), lying.getchannel('A'))
tray = Image.alpha_composite(tray, shadow.filter(ImageFilter.GaussianBlur(5)))
tray.alpha_composite(lying, (64, 26))
tray.putalpha(feather_mask(tray.size, lambda d, s: d.rounded_rectangle([3 * s, 3 * s, 327 * s, 162 * s], radius=6 * s, fill=255), 1.5))
add('tray', tray)

# ---------------------------------------------------------------- the atlas
PAD = 4
AW = 1024
x = y = PAD
row = 0
rects = {}
order = sorted(parts, key=lambda n: -parts[n][0].size[1])
for n in order:
    w, h = parts[n][0].size
    if x + w + PAD > AW:
        x = PAD; y += row + PAD; row = 0
    rects[n] = (x, y, w, h)
    x += w + PAD; row = max(row, h)
AH = 1 << (y + row + PAD - 1).bit_length()
atlas = Image.new('RGBA', (AW, AH), (0, 0, 0, 0))
for n in order:
    im = parts[n][0]
    # colour bled out under the transparent edge, so the filtering does not pull black in
    rx, ry, w, h = rects[n]
    solid = im.convert('RGB').filter(ImageFilter.GaussianBlur(2))
    under = Image.composite(im.convert('RGB'), solid, im.getchannel('A').point(lambda v: 255 if v > 200 else 0))
    under.putalpha(im.getchannel('A'))
    atlas.paste(under, (rx, ry))
ART.mkdir(parents=True, exist_ok=True)
atlas.save(ART / 'T_ArrayMini_Parts.png')
base.save(ART / 'T_ArrayMini_Box.png')

# ---------------------------------------------------------------- the meter: the scale printed on the blank card, the trim's slot cut in the case
MCROP = (100, 10, 1572, 930)
PIVOT, RAD, SWEEP = (832, 706), 478, 50.0          # in meter_gpt1986.png pixels; the needle swings SWEEP degrees either side of up
BAND = math.exp(-(0.022 / 0.11) ** 2)               # S47ArrayMini: the signal at the green band's edge (PeakBand over the curve's width)
SLOT = (330, 1290, 762)                             # the trim's slot: x0, x1, y
LAMP = (1412, 762)
SS = 3
ink = Image.new('L', (meter.size[0] * SS, meter.size[1] * SS), 0)
grn = Image.new('L', ink.size, 0)
d = ImageDraw.Draw(ink); dg = ImageDraw.Draw(grn)


def pol(frac, rad):
    a = math.radians(-90 - SWEEP + 2 * SWEEP * frac)
    return ((PIVOT[0] + math.cos(a) * rad) * SS, (PIVOT[1] + math.sin(a) * rad) * SS)


bb = [(PIVOT[0] - RAD) * SS, (PIVOT[1] - RAD) * SS, (PIVOT[0] + RAD) * SS, (PIVOT[1] + RAD) * SS]
d.arc(bb, -90 - SWEEP, -90 + SWEEP, fill=255, width=3 * SS)
for i in range(51):
    f = i / 50
    ln = 34 if i % 10 == 0 else 22 if i % 5 == 0 else 13
    d.line([pol(f, RAD), pol(f, RAD + ln)], fill=255, width=(4 if i % 10 == 0 else 2) * SS)
fnt = ImageFont.truetype(FONTN, 40 * SS)
for i in range(6):
    px, py = pol(i / 5, RAD + 66)
    d.text((px, py), str(i * 2), font=fnt, fill=255, anchor='mm')
d.text((PIVOT[0] * SS, (PIVOT[1] - 250) * SS), 'SIGNAL', font=ImageFont.truetype(FONTN, 46 * SS), fill=255, anchor='mm')
d.text((PIVOT[0] * SS, (PIVOT[1] - 200) * SS), 'RELATIVE  FIELD  STRENGTH', font=ImageFont.truetype(FONTN, 20 * SS), fill=255, anchor='mm')
d.text((1330 * SS, 545 * SS), 'PEAK', font=ImageFont.truetype(FONTN, 26 * SS), fill=255, anchor='mm')
gb = [(PIVOT[0] - RAD + 20) * SS, (PIVOT[1] - RAD + 20) * SS, (PIVOT[0] + RAD - 20) * SS, (PIVOT[1] + RAD - 20) * SS]
dg.arc(gb, -90 - SWEEP + 2 * SWEEP * BAND, -90 + SWEEP, fill=255, width=46 * SS)
# the movement's cover the needle comes out from under
cover = Image.new('L', ink.size, 0)
ImageDraw.Draw(cover).ellipse([(PIVOT[0] - 190) * SS, (PIVOT[1] - 178) * SS, (PIVOT[0] + 190) * SS, (PIVOT[1] + 178) * SS], fill=255)
ink, grn, cover = [m.resize(meter.size, Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.7)) for m in (ink, grn, cover)]
card = Image.new('L', meter.size, 0)
ImageDraw.Draw(card).rounded_rectangle([246, 152, 1420, 590], radius=14, fill=255)
card = card.filter(ImageFilter.GaussianBlur(1.5))
m2 = meter.copy()
m2 = Image.composite(Image.new('RGB', meter.size, (30, 74, 30)), m2, ImageChops.multiply(grn, card).point(lambda v: int(v * .8)))
m2 = Image.composite(Image.new('RGB', meter.size, (28, 20, 14)), m2, ImageChops.multiply(ink, card).point(lambda v: int(v * .86)))
cov = ImageChops.multiply(cover, card)
m2 = Image.composite(Image.new('RGB', meter.size, (14, 12, 11)), m2, cov)
edge = ImageChops.subtract(cov, ImageChops.offset(cov, 2, 3))
m2 = Image.composite(Image.new('RGB', meter.size, (90, 78, 58)), m2, edge.point(lambda v: int(v * .7)))
# the case's lower part: the slot, its ticks, the engraved words, the lock lamp
dd = ImageDraw.Draw(m2)
dd.rounded_rectangle([SLOT[0] - 22, SLOT[2] - 13, SLOT[1] + 22, SLOT[2] + 13], radius=12, fill=(4, 4, 4))
dd.line([SLOT[0] - 12, SLOT[2] + 13, SLOT[1] + 12, SLOT[2] + 13], fill=(96, 82, 60), width=2)
dd.line([SLOT[0] - 12, SLOT[2] - 13, SLOT[1] + 12, SLOT[2] - 13], fill=(0, 0, 0), width=2)
eng = (176, 160, 124)
for i in range(41):
    xx = SLOT[0] + (SLOT[1] - SLOT[0]) * i / 40
    dd.line([xx, SLOT[2] - 30 - (20 if i % 10 == 0 else 12 if i % 5 == 0 else 6), xx, SLOT[2] - 26], fill=eng, width=3 if i % 10 == 0 else 2)
f2 = ImageFont.truetype(FONTN, 30)
dd.text(((SLOT[0] + SLOT[1]) / 2, SLOT[2] + 58), 'AZIMUTH  TRIM', font=f2, fill=eng, anchor='mm')
dd.text((SLOT[0], SLOT[2] + 58), '-', font=f2, fill=eng, anchor='mm'); dd.text((SLOT[1], SLOT[2] + 58), '+', font=f2, fill=eng, anchor='mm')
dd.ellipse([LAMP[0] - 34, LAMP[1] - 34, LAMP[0] + 34, LAMP[1] + 34], fill=(70, 64, 52), outline=(14, 12, 10), width=3)
dd.ellipse([LAMP[0] - 24, LAMP[1] - 24, LAMP[0] + 24, LAMP[1] + 24], fill=(16, 34, 14))
dd.ellipse([LAMP[0] - 14, LAMP[1] - 16, LAMP[0] - 2, LAMP[1] - 6], fill=(70, 96, 60))
dd.text((LAMP[0], LAMP[1] + 58), 'LOCK', font=f2, fill=eng, anchor='mm')
low = (140, 640, 1530, 900)
m2.paste(m2.crop(low).filter(ImageFilter.GaussianBlur(0.7)), (low[0], low[1]))
m2 = ImageChops.add(m2, Image.effect_noise(m2.size, 5).convert('RGB'), 1.0, -128)
mc = m2.crop(MCROP).convert('RGBA')
mc.putalpha(feather_mask(mc.size, lambda d, s: d.rounded_rectangle([30 * s, 20 * s, (mc.size[0] - 36) * s, (mc.size[1] - 22) * s], radius=34 * s, fill=255), 2.0, ss=2))
mc.save(ART / 'T_ArrayMini_Meter.png')
roll = tools.resize((1254, 706), Image.LANCZOS)
roll.save(ART / 'T_ArrayMini_Roll.png')

# ---------------------------------------------------------------- where it all is, for the drawing
L = ['// Written by Tools/arraymini/make_assets.py: do not edit. Where each part sits in T_ArrayMini_Parts, and on the photo.',
     'struct FArmPart{int32 X,Y,W,H;double Px,Py;}; // Px,Py: the top left on the photo (0 when the drawing places it)',
     'constexpr double ArmAtlasW=%d,ArmAtlasH=%d,ArmBoxW=%d,ArmBoxH=%d;' % (AW, AH, base.size[0], base.size[1])]
for n in sorted(rects):
    rx, ry, w, h = rects[n]
    at = parts[n][1] or (0, 0)
    L.append('constexpr FArmPart ArmPart_%s{%d,%d,%d,%d,%g,%g};' % (n, rx, ry, w, h, at[0], at[1]))
L.append('constexpr double ArmFuseX[6]={%s};' % ','.join('%g' % v for v in FUSE_X))
L.append('constexpr double ArmRelayX[2]={%d,%d};' % tuple(RELAY_X))
L.append('constexpr double ArmKnobX=%d,ArmKnobY=%d,ArmKnobTurn=%.4f; // the handle on the photo points this many radians short of straight down' % (KNOB_C[0], KNOB_C[1], math.radians(90 - HANDLE_TURN)))
L.append('constexpr double ArmGlandDown=%d;' % GLAND_DOWN)
L.append('// the meter: T_ArrayMini_Meter is %d x %d; pivot, needle radius and half sweep (radians), the trim slot and the lock lamp, in its pixels' % mc.size)
L.append('constexpr double ArmMeterW=%d,ArmMeterH=%d,ArmPivotX=%d,ArmPivotY=%d,ArmNeedleR=%d,ArmSweep=%.5f,ArmSlotX0=%d,ArmSlotX1=%d,ArmSlotY=%d,ArmLampX=%d,ArmLampY=%d,ArmCardY1=%d;'
         % (mc.size[0], mc.size[1], PIVOT[0] - MCROP[0], PIVOT[1] - MCROP[1], RAD, math.radians(SWEEP), SLOT[0] - MCROP[0], SLOT[1] - MCROP[0], SLOT[2] - MCROP[1], LAMP[0] - MCROP[0], LAMP[1] - MCROP[1], 590 - MCROP[1]))
L.append('constexpr double ArmRollW=%d,ArmRollH=%d;' % roll.size)
INL.write_text('\n'.join(L) + '\n')
print('atlas', AW, AH, 'parts', len(rects))

if PREVIEW:
    PREVIEW.mkdir(parents=True, exist_ok=True)
    atlas.save(PREVIEW / 'atlas.png')
    pv = base.copy()
    for i, fx in enumerate(FUSE_X):
        if i in (1, 2):
            e = parts['fuse_empty'][0]; pv.paste(e, (int(fx) - 20, 204), e)
        if i == 2:
            e = parts['fuse_new'][0]; pv.paste(e, (int(fx) - 25, FY0), e)
        if i == 4:
            e = parts['soot'][0].resize((40, 110)); pv.paste(e, (int(fx) - 20, 205), e)
    e, at = parts['relay_gone0']; pv.paste(e, at, e)
    e = parts['socket'][0].resize((96, 96)); pv.paste(e, (RELAY_X[0] - 48, 262), e)
    e = parts['soot'][0].resize((110, 150)); pv.paste(e, (RELAY_X[1] - 55, 135), e)
    e, at = parts['splice']; pv.paste(e, at, e)
    e, at = parts['motor_gone']; pv.paste(e, at, e)
    e = parts['shaft'][0]; pv.paste(e, (440 - 60, 672 - 60), e)
    k = parts['knob'][0].rotate(90, resample=Image.BICUBIC); pv.paste(k, (KB[0], KB[1]), k)
    pv.save(PREVIEW / 'box_states.jpg', quality=90)
    mc.convert('RGB').save(PREVIEW / 'meter.jpg', quality=90)
