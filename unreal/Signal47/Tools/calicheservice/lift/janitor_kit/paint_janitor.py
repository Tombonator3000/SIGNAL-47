"""Maler de to 2K-settene til janitor_kit uten Blender (numpy + Pillow):
  T_CalicheLift_JanitorA_*  butikken ved trappa   T_CalicheLift_JanitorB_*  vaskerommet
Kart per sett: BC (sRGB), N (OpenGL), N_DX (grønn snudd, det importen bruker), R, M. Fast seed 1986.
Bruk: <venv>/bin/python paint_janitor.py UTMAPPE
Hver lapp (se jk_core) males i meter: grunnmateriale, trykk og etiketter, så slitasje der årsaken er (kanter, grep, renning,
vannlinje, fotspark), og til slutt særtrekk per lapp. All tekst går gjennom ok(), som stopper forbudte ord."""
import json
import math
import os
import sys
import zlib

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import jk_core as C
import jk_spec as G

OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
TEX = C.TEX
FDIR = '/usr/share/fonts/opentype/urw-base35/'
FONTS = dict(sans='NimbusSans-Bold', sansr='NimbusSans-Regular', narrow='NimbusSansNarrow-Bold', narrowr='NimbusSansNarrow-Regular', gothic='URWGothic-Demi',
             book='URWBookman-Demi', cent='C059-Bold', script='Z003-MediumItalic', mono='NimbusMonoPS-Bold', roman='NimbusRoman-Bold', sansi='NimbusSans-BoldItalic')
BANNED = ('47', 'dale', 'grey', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'cable', 'thermos')
TEXTS = {}
_fc = {}
SS = 3


def ok(s, where=''):
    low = s.lower()
    for b in BANNED:
        assert b not in low, 'forbudt ord %r i %r' % (b, s)
    TEXTS.setdefault(where, [])
    if s not in TEXTS[where]:
        TEXTS[where].append(s)
    return s


def font(name, px):
    k = (name, int(px))
    if k not in _fc:
        _fc[k] = ImageFont.truetype(FDIR + FONTS[name] + '.otf', max(4, int(px)))
    return _fc[k]


def vnoise(h, w, cy, cx, rng, octaves=3):
    """Glatt støy 0..1; cy, cx = største celle i piksler langs hver akse."""
    out = np.zeros((h, w), np.float32)
    amp = tot = 0.0
    a = 1.0
    for o in range(octaves):
        gy, gx = int(h / max(1.5, cy / 2 ** o)) + 3, int(w / max(1.5, cx / 2 ** o)) + 3
        g = rng.random((gy, gx)).astype(np.float32)
        out += np.asarray(Image.fromarray(g, 'F').resize((w, h), Image.BICUBIC), np.float32) * a
        tot += a
        a *= 0.5
    return np.clip(out / tot, 0, 1)


def lerp(a, b, t):
    return a + (b - a) * t


def sstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0 + 1e-9), 0, 1)
    return t * t * (3 - 2 * t)


DIRT = np.array((0.30, 0.25, 0.19), np.float32)
RUST = np.array((0.36, 0.20, 0.11), np.float32)
MATS = {
    'red_enamel': dict(c=(0.62, 0.065, 0.055), r=0.30, under=((0.30, 0.26, 0.24), 0.55, 0.35), mott=0.05, rust=True),
    'steel_red': dict(c=(0.56, 0.08, 0.065), r=0.40, under=((0.32, 0.28, 0.26), 0.55, 0.35), mott=0.07, rust=True),
    'sign_enamel': dict(c=(0.86, 0.85, 0.80), r=0.36, under=((0.30, 0.22, 0.16), 0.7, 0.4), rust=True),
    'steel': dict(c=(0.57, 0.58, 0.58), r=0.42, m=1.0, kind='zinc', under=((0.37, 0.23, 0.14), 0.8, 0.25)),
    'chrome': dict(c=(0.78, 0.78, 0.79), r=0.17, m=1.0, under=((0.62, 0.48, 0.25), 0.42, 1.0), mott=0.02),
    'stainless': dict(c=(0.66, 0.66, 0.65), r=0.42, m=1.0, kind='brushed'),
    'brass': dict(c=(0.66, 0.52, 0.25), r=0.36, m=1.0, kind='tarnish'),
    'copper': dict(c=(0.66, 0.38, 0.25), r=0.42, m=1.0, kind='tarnish'),
    'tin': dict(c=(0.66, 0.66, 0.64), r=0.30, m=1.0, under=((0.37, 0.23, 0.14), 0.8, 0.25)),
    'tin_print': dict(c=(0.84, 0.70, 0.20), r=0.36, under=((0.60, 0.60, 0.58), 0.35, 1.0), rust=True),
    'black_rubber': dict(c=(0.045, 0.045, 0.045), r=0.78, mott=0.2),
    'black_plastic': dict(c=(0.05, 0.05, 0.055), r=0.45, mott=0.15),
    'yellow_plastic': dict(c=(0.86, 0.61, 0.07), r=0.50, under=((0.93, 0.78, 0.38), 0.75, 0.0), mott=0.05),
    'white_plastic': dict(c=(0.85, 0.84, 0.79), r=0.45),
    'cream_plastic': dict(c=(0.84, 0.77, 0.52), r=0.42),
    'green_plastic': dict(c=(0.09, 0.27, 0.13), r=0.30),
    'blue_plastic': dict(c=(0.12, 0.30, 0.62), r=0.30),
    'hot_red': dict(c=(0.62, 0.08, 0.07), r=0.40),
    'cold_blue': dict(c=(0.10, 0.22, 0.55), r=0.40),
    'wood': dict(c=(0.66, 0.50, 0.30), r=0.62, kind='wood_v'),
    'wood_red': dict(c=(0.52, 0.11, 0.07), r=0.40, kind='wood_v', under=((0.62, 0.47, 0.29), 0.7, 0.0)),
    'wood_block': dict(c=(0.60, 0.45, 0.27), r=0.66, kind='wood_u'),
    'wood_paint': dict(c=(0.66, 0.68, 0.62), r=0.55, kind='wood_u_faint', under=((0.55, 0.40, 0.24), 0.75, 0.0)),
    'cotton': dict(c=(0.74, 0.71, 0.63), r=0.95, kind='yarn'),
    'string': dict(c=(0.70, 0.64, 0.50), r=0.9),
    'bristle': dict(c=(0.50, 0.35, 0.19), r=0.80, kind='fibre'),
    'terrazzo': dict(c=(0.63, 0.61, 0.56), r=0.52, kind='terrazzo'),
    'frp_white': dict(c=(0.84, 0.83, 0.78), r=0.42, kind='pebble'),
    'paper': dict(c=(0.90, 0.88, 0.82), r=0.70),
    'paper_tag': dict(c=(0.80, 0.68, 0.46), r=0.82, kind='paperfibre'),
    'card_print': dict(c=(0.84, 0.81, 0.73), r=0.62, under=((0.58, 0.47, 0.33), 0.9, 0.0)),
    'cardboard': dict(c=(0.58, 0.44, 0.28), r=0.86, kind='cardboard'),
    'hose_green': dict(c=(0.12, 0.29, 0.15), r=0.55, kind='hose'),
}
FN_ONLY = {'shelf_top': '.t', 'splash': '.s', 'slots': '.s'}


# =====================================================================================================================
# Etiketter og trykk (millimeter, origo oppe til venstre)
# =====================================================================================================================
class Lab:
    def __init__(s, w_mm, h_mm, pw, ph, bg=(0, 0, 0, 0), where=''):
        s.w, s.h, s.where = w_mm, h_mm, where
        s.k = max(pw / w_mm, ph / h_mm) * SS
        s.im = Image.new('RGBA', (max(2, int(round(w_mm * s.k))), max(2, int(round(h_mm * s.k)))), bg)
        s.d = ImageDraw.Draw(s.im)
        s.size = (pw, ph)
        s.props = dict(rough=0.62, metal=0.0, thick=0.00008)

    def P(s, *v):
        return [x * s.k for x in v]

    def rect(s, x0, y0, x1, y1, fill, outline=None, width=0, radius=0):
        if radius:
            s.d.rounded_rectangle(s.P(x0, y0, x1, y1), radius * s.k, fill=fill, outline=outline, width=int(width * s.k))
        else:
            s.d.rectangle(s.P(x0, y0, x1, y1), fill=fill, outline=outline, width=int(width * s.k))

    def ell(s, x0, y0, x1, y1, fill, outline=None, width=0):
        s.d.ellipse(s.P(x0, y0, x1, y1), fill=fill, outline=outline, width=int(width * s.k))

    def poly(s, pts, fill, outline=None):
        s.d.polygon([tuple(s.P(*p)) for p in pts], fill=fill, outline=outline)

    def line(s, pts, fill, width):
        s.d.line([tuple(s.P(*p)) for p in pts], fill=fill, width=max(1, int(width * s.k)), joint='curve')

    def text(s, cx, cy, txt, fnt, h_mm, fill, maxw=None, anchor='mm', angle=0, stroke=0, stroke_fill=None):
        txt = ok(txt, s.where)
        px = h_mm * s.k * 1.38
        f = font(fnt, px)
        if maxw:
            wd = f.getlength(txt)
            if wd > maxw * s.k:
                f = font(fnt, px * maxw * s.k / wd)
        kw = dict(stroke_width=int(stroke * s.k), stroke_fill=stroke_fill) if stroke else {}
        if angle:
            bb = f.getbbox(txt)
            t = Image.new('RGBA', (bb[2] + 8, bb[3] + 8), (0, 0, 0, 0))
            ImageDraw.Draw(t).text((4, 4), txt, font=f, fill=fill, **kw)
            t = t.rotate(angle, expand=True, resample=Image.BICUBIC)
            s.im.alpha_composite(t, (int(cx * s.k - t.width / 2), int(cy * s.k - t.height / 2)))
        else:
            s.d.text((cx * s.k, cy * s.k), txt, font=f, fill=fill, anchor=anchor, **kw)

    def screw(s, cx, cy, r, slot=30):
        s.ell(cx - r, cy - r, cx + r, cy + r, (120, 118, 112, 255), (40, 36, 30, 255), r * 0.12)
        a = math.radians(slot)
        s.line([(cx - r * 0.8 * math.cos(a), cy - r * 0.8 * math.sin(a)), (cx + r * 0.8 * math.cos(a), cy + r * 0.8 * math.sin(a))], (30, 28, 25, 255), r * 0.22)

    def out(s):
        return s.im.resize(s.size, Image.LANCZOS)


RED, WHITE, BLACK, CREAM = (176, 26, 22, 255), (240, 238, 228, 255), (22, 20, 18, 255), (238, 230, 208, 255)
BLUE, GREEN, YEL, GOLD = (28, 62, 150, 255), (28, 110, 52, 255), (232, 180, 28, 255), (196, 150, 50, 255)


def d_ext_label(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, CREAM, radius=3)
    L.rect(0, 0, w, 40, RED, radius=3)
    L.rect(0, 30, w, 40, RED)
    L.text(w / 2, 20, 'REDROCK', 'gothic', 19, WHITE, maxw=w * 0.62)
    L.text(w / 2, 53, 'DRY CHEMICAL', 'sans', 9.5, BLACK, maxw=w * 0.66)
    L.text(w / 2, 68, 'FIRE EXTINGUISHER', 'sans', 9.5, RED, maxw=w * 0.72)
    cx = [w / 2 - 38, w / 2, w / 2 + 38]
    y = 97
    L.poly([(cx[0], y - 15), (cx[0] + 15, y + 11), (cx[0] - 15, y + 11)], GREEN)
    L.text(cx[0], y + 2, 'A', 'sans', 9, WHITE)
    L.rect(cx[1] - 12, y - 13, cx[1] + 12, y + 11, RED)
    L.text(cx[1], y - 1, 'B', 'sans', 9, WHITE)
    L.ell(cx[2] - 13, y - 14, cx[2] + 13, y + 12, BLUE)
    L.text(cx[2], y - 1, 'C', 'sans', 9, WHITE)
    for x, a, b in zip(cx, ('TRASH · WOOD', 'LIQUIDS', 'ELECTRICAL'), ('PAPER', 'GREASE', 'EQUIPMENT')):
        L.text(x, y + 17, a, 'narrow', 2.8, BLACK)
        L.text(x, y + 22, b, 'narrow', 2.8, BLACK)
    L.rect(w / 2 - 62, 126, w / 2 + 62, 176, BLACK, radius=2)
    for i, t in enumerate(('1  PULL PIN', '2  AIM LOW AT BASE OF FIRE', '3  SQUEEZE LEVER', '4  SWEEP SIDE TO SIDE')):
        L.text(w / 2 - 56, 133.5 + i * 11.4, t, 'sans', 5.0, WHITE, anchor='lm', maxw=112)
    L.text(w / 2, 184, 'MODEL RX-10  ·  10 LB.  ·  RECHARGE AFTER ANY USE', 'narrow', 3.0, BLACK, maxw=w * 0.74)
    L.text(w / 2, 191, 'REDROCK FIRE EQUIPMENT CO.  ·  GALLUP, N.M.', 'narrow', 3.0, BLACK, maxw=w * 0.74)
    L.text(w / 2, 198, 'TEST HYDROSTATICALLY EVERY 12 YEARS', 'narrowr', 2.4, BLACK, maxw=w * 0.7)
    for sx in (-1, 1):
        L.text(w / 2 + sx * (w / 2 - 10), h / 2 + 20, 'KEEP UPRIGHT  ·  DO NOT DROP', 'narrow', 3.2, RED, angle=90 * sx)
    L.props.update(rough=0.5)


def d_ext_sticker(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (236, 196, 40, 255), radius=5)
    L.text(w / 2, 7, 'SERVICED', 'sans', 4.6, BLACK, maxw=w - 6)
    L.text(w / 2, 19, '1985', 'gothic', 9, BLACK)
    for i in range(12):
        x, y = 7 + (i % 6) * (w - 14) / 5, 31 + (i // 6) * 8
        L.text(x, y, str(i + 1), 'narrow', 3.2, BLACK)
    L.ell(7 + 3 * (w - 14) / 5 - 3.2, 39 - 3.2, 7 + 3 * (w - 14) / 5 + 3.2, 39 + 3.2, (30, 20, 16, 255))
    L.text(w / 2, 50, 'HIGH DESERT', 'narrow', 3.2, BLACK, maxw=w - 6)
    L.text(w / 2, 55.5, 'FIRE & SAFETY', 'narrow', 3.2, BLACK, maxw=w - 6)


def d_gauge(L, p):
    w = L.w
    c, r = w / 2, w / 2
    L.ell(0.2, 0.2, w - 0.2, w - 0.2, (26, 26, 28, 255))
    L.ell(2.2, 2.2, w - 2.2, w - 2.2, (238, 236, 226, 255))
    box = L.P(5, 5, w - 5, w - 5)
    L.d.arc(box, 200, 250, fill=RED, width=int(3.4 * L.k))
    L.d.arc(box, 250, 300, fill=GREEN, width=int(3.4 * L.k))
    L.d.arc(box, 300, 340, fill=RED, width=int(3.4 * L.k))
    L.text(c - 6.5, c + 3.0, 'RECHARGE', 'narrow', 1.25, BLACK)
    L.text(c + 6.8, c + 3.0, 'OVERCHARGED', 'narrow', 1.1, BLACK)
    L.text(c, c + 8.5, 'REDROCK', 'narrow', 1.5, BLACK)
    a = math.radians(-82)
    L.line([(c - 2.5 * math.cos(a), c - 2.5 * math.sin(a)), (c + 10.5 * math.cos(a), c + 10.5 * math.sin(a))], BLACK, 0.9)
    L.ell(c - 1.6, c - 1.6, c + 1.6, c + 1.6, (60, 58, 55, 255))
    L.props.update(rough=0.12, thick=0.0)


def _hole(L, y=8):
    L.ell(L.w / 2 - 4.6, y - 4.6, L.w / 2 + 4.6, y + 4.6, (150, 110, 70, 255))
    L.ell(L.w / 2 - 2.0, y - 2.0, L.w / 2 + 2.0, y + 2.0, (30, 24, 18, 255))


def d_tag_front(L, p):
    w = L.w
    _hole(L)
    L.text(w / 2, 19, 'FIRE EXTINGUISHER', 'narrow', 3.2, BLACK, maxw=w - 6)
    L.text(w / 2, 25, 'INSPECTION RECORD', 'narrow', 3.2, BLACK, maxw=w - 6)
    L.rect(4, 30, w - 4, 102, None, BLACK, 0.4)
    L.line([(w * 0.56, 30), (w * 0.56, 102)], BLACK, 0.3)
    L.text(w * 0.30, 34.5, 'DATE', 'narrow', 2.6, BLACK)
    L.text(w * 0.76, 34.5, 'BY', 'narrow', 2.6, BLACK)
    ink = (30, 40, 110, 255)
    for i, (dt, by) in enumerate((('3-84', 'R.L.'), ('9-84', 'R.L.'), ('4-85', 'R.L.'), ('10-85', 'T.M.'), ('5-86', 'T.M.'), ('', ''), ('', ''))):
        y = 38.5 + i * 9.0
        L.line([(4, y), (w - 4, y)], BLACK, 0.25)
        if dt:
            L.text(w * 0.30, y + 5.2, dt, 'script', 4.6, ink)
            L.text(w * 0.76, y + 5.2, by, 'script', 4.6, ink)


def d_tag_back(L, p):
    w = L.w
    _hole(L)
    L.text(w / 2, 26, 'DO NOT', 'sans', 6.5, RED, maxw=w - 8)
    L.text(w / 2, 37, 'REMOVE', 'sans', 6.5, RED, maxw=w - 8)
    L.text(w / 2, 56, 'HIGH DESERT', 'narrow', 3.6, BLACK, maxw=w - 8)
    L.text(w / 2, 62, 'FIRE & SAFETY', 'narrow', 3.6, BLACK, maxw=w - 8)
    L.text(w / 2, 72, 'GALLUP, N.M.', 'narrowr', 3.0, BLACK, maxw=w - 8)
    L.text(w / 2, 80, 'PHONE 555-0162', 'narrowr', 3.0, BLACK, maxw=w - 8)
    L.text(w / 2, 95, 'CHECK MONTHLY', 'narrow', 3.0, BLACK, maxw=w - 8)


def d_fire_sign(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (182, 24, 20, 255), radius=6)
    L.rect(6, 6, w - 6, h - 6, None, WHITE, 2.2, radius=4)
    L.text(w / 2, 52, 'FIRE', 'sans', 36, WHITE, maxw=w - 34)
    L.text(w / 2, 100, 'EXTINGUISHER', 'narrow', 15, WHITE, maxw=w - 30)
    cx, y = w / 2, 128
    L.poly([(cx - 17, y), (cx + 17, y), (cx + 17, y + 62), (cx + 40, y + 62), (cx, y + 118), (cx - 40, y + 62), (cx - 17, y + 62)], WHITE)
    L.text(w / 2, h - 16, 'KEEP THIS SPACE CLEAR', 'narrow', 5.2, WHITE, maxw=w - 40)
    L.screw(w / 2, 14, 3.4, 20)
    L.screw(16, h - 14, 3.4, 70)
    L.screw(w - 16, h - 14, 3.4, -30)
    L.props.update(rough=0.34, thick=0.0)


def d_bucket_label(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (236, 234, 224, 255), radius=4)
    L.rect(0, 0, w, 9, BLUE, radius=4)
    L.rect(0, 5, w, 9, BLUE)
    L.text(w / 2, 26, 'MESA-MAID', 'gothic', 15, BLUE, maxw=w - 12)
    L.text(w / 2, 46, '26 QT. MOP BUCKET', 'sans', 6.2, BLACK, maxw=w - 14)
    L.text(w / 2, 58, 'HEAVY DUTY  ·  MADE IN U.S.A.', 'narrow', 3.6, BLACK, maxw=w - 14)


def d_bucket_stencil(L, p):
    L.text(L.w / 2, L.h / 2, 'PROPERTY OF CALICHE SERVICE', 'mono', 13, (20, 18, 16, 215), maxw=L.w - 6)
    L.props.update(thick=0.0, rough=0.55)


def _figure(L, cx, cy, s, col):
    """Egen tegning: en som sklir, i varseltrekant."""
    L.poly([(cx, cy - 78 * s), (cx + 86 * s, cy + 66 * s), (cx - 86 * s, cy + 66 * s)], col)
    L.poly([(cx, cy - 56 * s), (cx + 66 * s, cy + 54 * s), (cx - 66 * s, cy + 54 * s)], YEL)
    L.ell(cx + 6 * s, cy - 26 * s, cx + 26 * s, cy - 6 * s, col)
    L.line([(cx + 8 * s, cy - 2 * s), (cx - 16 * s, cy + 22 * s)], col, 11 * s)
    L.line([(cx + 4 * s, cy + 2 * s), (cx + 30 * s, cy + 12 * s)], col, 6 * s)
    L.line([(cx + 0 * s, cy + 6 * s), (cx - 30 * s, cy - 8 * s)], col, 6 * s)
    L.line([(cx - 16 * s, cy + 22 * s), (cx - 44 * s, cy + 16 * s), (cx - 52 * s, cy + 30 * s)], col, 7 * s)
    L.line([(cx - 16 * s, cy + 22 * s), (cx + 6 * s, cy + 40 * s), (cx + 30 * s, cy + 34 * s)], col, 7 * s)
    for i in range(3):
        L.line([(cx - 40 * s + i * 26 * s, cy + 47 * s), (cx - 24 * s + i * 26 * s, cy + 47 * s)], col, 3 * s)


def d_wet_front(L, p):
    w, h = L.w, L.h
    L.rect(14, 40, w - 14, 122, BLACK, radius=5)
    L.text(w / 2, 81, 'CAUTION', 'sans', 44, YEL, maxw=w - 50)
    _figure(L, w / 2, 250, 1.12, BLACK)
    L.text(w / 2, 372, 'WET', 'sans', 60, BLACK, maxw=w - 60)
    L.text(w / 2, 452, 'FLOOR', 'sans', 60, BLACK, maxw=w - 44)
    L.rect(30, 505, w - 30, 509, BLACK)
    L.text(w / 2, 528, 'MOPPED TONIGHT  ·  WALK SOFT', 'narrow', 9.5, BLACK, maxw=w - 50)
    L.props.update(thick=0.0, rough=0.42)


def d_wet_back(L, p):
    w, h = L.w, L.h
    L.rect(14, 40, w - 14, 122, BLACK, radius=5)
    L.text(w / 2, 81, 'CAUTION', 'sans', 44, YEL, maxw=w - 50)
    # egen tegning: bøtte og mopp
    cx, cy = w / 2, 245
    L.poly([(cx - 62, cy - 10), (cx + 30, cy - 10), (cx + 20, cy + 62), (cx - 52, cy + 62)], BLACK)
    L.line([(cx - 20, cy - 12), (cx + 62, cy - 96)], BLACK, 8)
    L.ell(cx - 38, cy - 34, cx + 2, cy - 2, BLACK)
    L.line([(cx - 70, cy + 76), (cx + 76, cy + 76)], BLACK, 5)
    L.text(w / 2, 372, 'MOPPING', 'sans', 40, BLACK, maxw=w - 44)
    L.text(w / 2, 432, 'IN PROGRESS', 'sans', 26, BLACK, maxw=w - 44)
    L.rect(30, 505, w - 30, 509, BLACK)
    L.text(w / 2, 528, 'MESA-MAID JANITORIAL', 'narrow', 9.5, BLACK, maxw=w - 60)
    L.props.update(thick=0.0, rough=0.42)


def d_broom_stamp(L, p):
    ink = (52, 30, 16, 190)
    L.text(L.w / 2, L.h * 0.36, 'MESA BRUSH WORKS', 'cent', 11, ink, maxw=L.w - 10)
    L.text(L.w / 2, L.h * 0.80, '24 IN. SHOP  ·  NO. 2', 'narrow', 5.5, ink, maxw=L.w - 60)
    L.props.update(thick=-0.00005, rough=0.7)


def d_sink_notice(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (24, 24, 26, 255), radius=4)
    L.rect(4, 4, w - 4, h - 4, None, WHITE, 1.0, radius=3)
    L.text(w / 2, 34, 'MOP WATER ONLY', 'sans', 17, WHITE, maxw=w - 34)
    L.text(w / 2, 68, 'NO GREASE  ·  NO PAINT  ·  NO BAIT', 'narrow', 8, WHITE, maxw=w - 30)
    L.text(w / 2, 94, 'RINSE THE BASIN WHEN YOU ARE DONE.  MGMT.', 'narrowr', 5.6, WHITE, maxw=w - 30)
    L.screw(10, h / 2, 3.2, 40)
    L.screw(w - 10, h / 2, 3.2, -15)
    L.props.update(rough=0.38, thick=0.0012)


def d_screw(L, p):
    L.screw(L.w / 2, L.h / 2, L.w * 0.42, p.get('slot', 35))
    L.props.update(rough=0.4, metal=1.0, thick=0.0006)


def d_lab_bleach(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (26, 60, 150, 255), radius=4)
    L.ell(w * 0.08, h * 0.07, w * 0.92, h * 0.42, WHITE)
    L.text(w / 2, h * 0.20, 'WHITE', 'gothic', h * 0.085, RED, maxw=w * 0.6)
    L.text(w / 2, h * 0.31, 'MESA', 'gothic', h * 0.085, BLUE, maxw=w * 0.6)
    L.text(w / 2, h * 0.56, 'BLEACH', 'sans', h * 0.15, WHITE, maxw=w * 0.86)
    L.text(w / 2, h * 0.70, 'WHITENS  ·  DISINFECTS', 'narrow', h * 0.034, WHITE, maxw=w * 0.86)
    L.rect(0, h * 0.78, w, h * 0.90, YEL)
    L.text(w / 2, h * 0.84, 'ONE GALLON', 'sans', h * 0.052, BLACK, maxw=w * 0.8)
    L.text(w / 2, h * 0.945, 'CAUTION: KEEP OUT OF REACH OF CHILDREN', 'narrowr', h * 0.022, WHITE, maxw=w * 0.9)


def d_lab_ammonia(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (236, 200, 44, 255), radius=3)
    L.rect(0, h * 0.06, w, h * 0.30, RED)
    L.text(w / 2, h * 0.18, 'ARROYO', 'cent', h * 0.12, WHITE, maxw=w * 0.86)
    L.text(w / 2, h * 0.43, 'SUDSY', 'sans', h * 0.11, BLACK, maxw=w * 0.8)
    L.text(w / 2, h * 0.58, 'AMMONIA', 'sans', h * 0.11, BLACK, maxw=w * 0.88)
    L.text(w / 2, h * 0.72, 'CUTS GREASE FAST', 'narrow', h * 0.04, RED, maxw=w * 0.86)
    L.text(w / 2, h * 0.84, 'HALF GALLON', 'narrow', h * 0.045, BLACK, maxw=w * 0.8)
    L.text(w / 2, h * 0.94, 'NEVER MIX WITH BLEACH', 'narrowr', h * 0.03, BLACK, maxw=w * 0.9)


def d_lab_pine(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (214, 176, 76, 255), radius=3)
    L.rect(0, h * 0.30, w, h * 0.62, (20, 84, 40, 255))
    L.poly([(w / 2, h * 0.04), (w * 0.66, h * 0.26), (w * 0.34, h * 0.26)], (20, 84, 40, 255))
    L.poly([(w / 2, h * 0.10), (w * 0.72, h * 0.28), (w * 0.28, h * 0.28)], (20, 84, 40, 255))
    L.text(w / 2, h * 0.40, 'PINYON', 'book', h * 0.085, (240, 220, 150, 255), maxw=w * 0.86)
    L.text(w / 2, h * 0.53, 'PINE OIL CLEANER', 'narrow', h * 0.045, WHITE, maxw=w * 0.88)
    L.text(w / 2, h * 0.71, 'DISINFECTS', 'narrow', h * 0.04, BLACK, maxw=w * 0.86)
    L.text(w / 2, h * 0.79, 'DEODORIZES', 'narrow', h * 0.04, BLACK, maxw=w * 0.86)
    L.text(w / 2, h * 0.92, '28 FL. OZ.', 'narrowr', h * 0.035, BLACK, maxw=w * 0.8)


def d_lab_glass(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, WHITE, radius=3)
    L.rect(0, 0, w, h * 0.34, (40, 110, 200, 255), radius=3)
    for i in range(4):
        x = w * (0.2 + i * 0.2)
        L.line([(x, h * 0.05), (x + w * 0.1, h * 0.29)], (190, 225, 250, 255), 1.2)
    L.text(w / 2, h * 0.47, 'BLU-VIEW', 'sansi', h * 0.11, (30, 80, 170, 255), maxw=w * 0.9)
    L.text(w / 2, h * 0.63, 'GLASS CLEANER', 'narrow', h * 0.055, BLACK, maxw=w * 0.9)
    L.text(w / 2, h * 0.76, 'STREAK FREE', 'narrow', h * 0.045, RED, maxw=w * 0.8)
    L.text(w / 2, h * 0.91, '22 FL. OZ.', 'narrowr', h * 0.04, BLACK, maxw=w * 0.8)


def d_lab_cleanser(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (22, 120, 96, 255))
    L.poly([(0, h * 0.75), (w, h * 0.45), (w, h * 0.62), (0, h * 0.92)], GOLD)
    cx = w / 2
    L.ell(cx - 50, h * 0.10, cx + 50, h * 0.56, RED, WHITE, 1.4)
    L.text(cx, h * 0.33, 'GRIT-OFF', 'sansi', 15, WHITE, maxw=86)
    L.text(cx, h * 0.68, 'CLEANSER', 'sans', 9, WHITE, maxw=80, stroke=0.6, stroke_fill=(10, 60, 45, 255))
    L.text(cx, h * 0.80, 'WITH CHLORINE BLEACH', 'narrow', 3.6, WHITE, maxw=84)
    L.text(cx, h * 0.92, 'NET WT. 14 OZ.', 'narrowr', 3.2, WHITE, maxw=80)
    for sx in (-1, 1):
        x = cx + sx * 84
        L.text(x, h * 0.16, 'DIRECTIONS', 'narrow', 3.6, WHITE, maxw=56)
        for i, t in enumerate(('WET THE SURFACE.', 'SPRINKLE. RUB.', 'RINSE WELL.', 'SCOURS SINKS,', 'TILE AND PANS.')):
            L.text(x, h * 0.28 + i * 6.4, t, 'narrowr', 2.8, WHITE, maxw=58)
    L.props.update(rough=0.45)


def d_lab_wax(L, p):
    w, h = L.w, L.h
    L.rect(0, h * 0.06, w, h * 0.30, RED)
    L.text(w / 2, h * 0.18, 'HI-DESERT', 'gothic', 20, WHITE, maxw=w - 20)
    L.text(w / 2, h * 0.42, 'FLOOR WAX', 'sans', 21, BLACK, maxw=w - 16)
    L.text(w / 2, h * 0.53, 'SELF POLISHING', 'narrow', 8, RED, maxw=w - 30)
    y0, y1 = h * 0.60, h * 0.80
    n = 8
    for j in range(3):
        for i in range(n):
            if (i + j) % 2 == 0:
                ya, yb = y0 + (y1 - y0) * j / 3, y0 + (y1 - y0) * (j + 1) / 3
                sp = lambda y: 0.55 + 0.45 * (y - y0) / (y1 - y0)
                xa = lambda i_, y: w / 2 + (i_ - n / 2) * (w - 24) / n * sp(y)
                L.poly([(xa(i, ya), ya), (xa(i + 1, ya), ya), (xa(i + 1, yb), yb), (xa(i, yb), yb)], (120, 50, 30, 255))
    L.text(w / 2, h * 0.87, 'ONE U.S. GALLON', 'sans', 6, BLACK, maxw=w - 30)
    L.text(w / 2, h * 0.945, 'HI-DESERT CHEMICAL CO.  ·  ALBUQUERQUE, N.M.', 'narrowr', 3.3, BLACK, maxw=w - 14)
    L.props.update(rough=0.34, thick=0.0)


def d_lab_wax_side(L, p):
    w, h = L.w, L.h
    L.rect(0, h * 0.06, w, h * 0.30, RED)
    L.text(w / 2, h * 0.18, 'DIRECTIONS', 'narrow', 9, WHITE, maxw=w - 16)
    for i, t in enumerate(('SWEEP AND DAMP MOP.', 'LET THE FLOOR DRY.', 'SPREAD A THIN COAT', 'WITH A CLEAN MOP.', 'DRIES TO A SHINE', 'IN 20 MINUTES.', '', 'ONE GALLON COVERS', 'ABOUT 2000 SQ. FT.')):
        if t:
            L.text(w / 2, h * 0.37 + i * 9.0, t, 'narrowr', 4.2, BLACK, maxw=w - 14)
    L.text(w / 2, h * 0.80, 'CAUTION', 'sans', 6.5, RED, maxw=w - 20)
    L.text(w / 2, h * 0.86, 'FLOORS ARE SLICK', 'narrowr', 4.0, BLACK, maxw=w - 14)
    L.text(w / 2, h * 0.91, 'UNTIL DRY.', 'narrowr', 4.0, BLACK, maxw=w - 14)
    L.props.update(rough=0.34, thick=0.0)


ORANGE = (226, 110, 30, 255)


def d_lab_powder(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, ORANGE)
    cx, cy = w / 2, h * 0.36
    for i in range(18):
        a0, a1 = math.radians(i * 20), math.radians(i * 20 + 9)
        L.poly([(cx, cy), (cx + 200 * math.cos(a0), cy + 200 * math.sin(a0)), (cx + 200 * math.cos(a1), cy + 200 * math.sin(a1))], (244, 190, 60, 255))
    L.text(cx, h * 0.25, 'DUNE', 'gothic', 38, BLUE, maxw=w - 16, stroke=1.6, stroke_fill=WHITE)
    L.text(cx, h * 0.47, 'SUDS', 'gothic', 30, WHITE, maxw=w - 30, stroke=1.4, stroke_fill=BLUE)
    L.rect(0, h * 0.64, w, h * 0.80, BLUE)
    L.text(cx, h * 0.69, 'SHOP & LAUNDRY', 'narrow', 6.5, WHITE, maxw=w - 14)
    L.text(cx, h * 0.76, 'DETERGENT', 'narrow', 6.5, WHITE, maxw=w - 14)
    L.text(cx, h * 0.87, 'LIFTS OIL AND ROAD GRIME', 'narrowr', 4.0, BLACK, maxw=w - 14)
    L.text(cx, h * 0.94, 'NET WT. 3 LB. 1 OZ.', 'narrowr', 4.0, BLACK, maxw=w - 14)
    L.props.update(thick=0.0)


def d_lab_powder_side(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, BLUE)
    L.text(w / 2, h / 2, 'DUNE SUDS', 'gothic', 26, WHITE, angle=90)
    L.props.update(thick=0.0)


def d_lab_powder_top(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, ORANGE)
    L.text(w / 2, h * 0.36, 'DUNE SUDS', 'gothic', 13, BLUE, maxw=w - 20)
    L.text(w / 2, h * 0.74, 'PRESS HERE  ·  LIFT TO POUR', 'narrowr', 4.2, BLACK, maxw=w - 20)
    L.props.update(thick=0.0)


def d_lab_pad(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (24, 50, 120, 255))
    L.rect(3, 3, w - 3, h - 3, None, YEL, 0.8)
    L.text(w / 2, h * 0.30, 'RANGE BOSS', 'book', min(11, h * 0.24), YEL, maxw=w - 14)
    L.text(w / 2, h * 0.62, 'STEEL WOOL SOAP PADS', 'narrow', min(5.4, h * 0.13), WHITE, maxw=w - 14)
    L.text(w / 2, h * 0.84, '12 PADS', 'narrow', min(4.6, h * 0.11), WHITE, maxw=w - 14)
    L.props.update(thick=0.0)


def d_lab_pad_side(L, p):
    w, h = L.w, L.h
    L.rect(0, 0, w, h, (24, 50, 120, 255))
    L.text(w / 2, h * 0.38, 'RANGE BOSS', 'book', 7, YEL, maxw=w - 10)
    L.text(w / 2, h * 0.72, '12 PADS', 'narrow', 5, WHITE, maxw=w - 10)
    L.props.update(thick=0.0)


d_lab_pad_top = d_lab_pad
INK = (36, 40, 70, 235)


def d_lab_carton(L, p):
    w, h = L.w, L.h
    L.text(w / 2, h * 0.20, 'TRI-COUNTY PAPER', 'sans', 17, INK, maxw=w - 80)
    L.rect(40, h * 0.32, w - 40, h * 0.335, INK)
    L.text(w / 2, h * 0.50, 'ROLL TOWELS', 'sans', 28, INK, maxw=w - 80)
    L.text(w / 2, h * 0.72, '12 ROLLS  ·  2 PLY  ·  WHITE', 'narrow', 10, INK, maxw=w - 90)
    L.text(w / 2, h * 0.88, 'STOCK NO. TC-1220', 'narrowr', 7, INK, maxw=w - 90)
    for x in (22, w - 22):
        L.poly([(x, h * 0.30), (x + 12, h * 0.44), (x + 4, h * 0.44), (x + 4, h * 0.66), (x - 4, h * 0.66), (x - 4, h * 0.44), (x - 12, h * 0.44)], INK)
    L.props.update(thick=0.0, rough=0.85)


def d_lab_carton_side(L, p):
    w, h = L.w, L.h
    L.text(w / 2, h * 0.24, 'ROLL TOWELS', 'sans', 20, INK, maxw=w - 40)
    L.text(w / 2, h * 0.48, 'THIS SIDE UP', 'narrow', 13, INK, maxw=w - 60)
    L.text(w / 2, h * 0.68, 'KEEP DRY', 'narrow', 13, INK, maxw=w - 60)
    L.text(w / 2, h * 0.88, 'TRI-COUNTY PAPER  ·  LAS CRUCES, N.M.', 'narrowr', 6, INK, maxw=w - 30)
    L.props.update(thick=0.0, rough=0.85)


def d_carton_tape(L, p):
    w, h = L.w, L.h
    L.rect(0, h / 2 - 1.0, w, h / 2 + 1.0, (40, 30, 20, 255))
    L.rect(0, h / 2 - 26, w, h / 2 + 26, (176, 140, 84, 235))
    L.props.update(thick=0.0001, rough=0.35)


DECALS = {k[2:]: v for k, v in list(globals().items()) if k.startswith('d_')}
DECAL_MM = dict(wet_front=(300, 630), wet_back=(300, 630), ext_label=(152, 205), bucket_label=(170, 68))


# =====================================================================================================================
# Lappene
# =====================================================================================================================
def paint_patch(p, pw, ph):
    key, pa = p['key'], p['paint']
    rng = np.random.default_rng(zlib.crc32(key.encode()) + 1986)
    mt = MATS[p['mat']]
    ppu, ppv = pw / p['w'], ph / p['h']
    yy, xx = np.mgrid[0:ph, 0:pw].astype(np.float32)
    U = (xx + 0.5) / ppu
    V = (ph - yy - 0.5) / ppv
    vdown = pa.get('vdown', False)
    G_ = (p['h'] - V) if vdown else V                 # høyde over lappens nedre kant i verden
    bc = np.ones((ph, pw, 3), np.float32) * np.array(mt['c'], np.float32)
    R = np.full((ph, pw), mt['r'], np.float32)
    M = np.full((ph, pw), mt.get('m', 0.0), np.float32)
    H = np.zeros((ph, pw), np.float32)
    n1 = vnoise(ph, pw, 0.05 * ppv, 0.05 * ppu, rng)
    n2 = vnoise(ph, pw, 0.004 * ppv, 0.004 * ppu, rng, 2)
    mott = mt.get('mott', 0.06)
    bc *= (1 + (n1 - 0.5) * 2 * mott + (n2 - 0.5) * 0.05)[..., None]
    R += (n1 - 0.5) * 0.10 + (n2 - 0.5) * 0.07
    H += (n2 - 0.5) * 0.00004
    kind = mt.get('kind', '')
    if kind.startswith('wood'):
        along_u = '_u' in kind
        g = vnoise(ph, pw, (0.0011 if along_u else 0.09) * ppv, (0.09 if along_u else 0.0011) * ppu, rng, 2)
        g2 = vnoise(ph, pw, (0.006 if along_u else 0.3) * ppv, (0.3 if along_u else 0.006) * ppu, rng, 2)
        k = 0.12 if 'faint' in kind or p['mat'] == 'wood_red' else 0.34
        bc *= (1 + (g - 0.5) * k + (g2 - 0.5) * k * 0.8)[..., None]
        H += (g - 0.5) * 0.00018
        R += (g - 0.5) * 0.12
    elif kind == 'zinc':
        sp = np.floor(vnoise(ph, pw, 0.009 * ppv, 0.009 * ppu, rng, 1) * 7) / 7
        bc *= (1 + (sp - 0.5) * 0.13)[..., None]
        R += (sp - 0.5) * 0.16
    elif kind == 'brushed':
        g = vnoise(ph, pw, 0.0006 * ppv, 0.06 * ppu, rng, 2)
        bc *= (1 + (g - 0.5) * 0.10)[..., None]
        R += (g - 0.5) * 0.22
        H += (g - 0.5) * 0.00003
    elif kind == 'tarnish':
        t = np.clip((n1 - 0.42) * 3.0, 0, 1)
        dark = bc * 0.55 + np.array((0.03, 0.07, 0.05), np.float32)
        bc = lerp(bc, dark, (t * 0.55)[..., None])
        R += t * 0.25
        M *= 1 - t * 0.3
    elif kind == 'yarn':
        ph_ = U * (2 * math.pi / 0.0034) + V * (2 * math.pi / 0.0050)
        s = np.sin(ph_ + (n2 - 0.5) * 4.0)
        H += s * 0.0005 + (n2 - 0.5) * 0.0005
        bc *= (1 + s * 0.06 + (n2 - 0.5) * 0.16)[..., None]
        bc = lerp(bc, bc * np.array((0.80, 0.78, 0.74), np.float32), np.clip((n1 - 0.4) * 2.0, 0, 1)[..., None])
    elif kind == 'fibre':
        g = vnoise(ph, pw, 0.035 * ppv, 0.0011 * ppu, rng, 2)
        bc *= (1 + (g - 0.5) * 0.85)[..., None]
        H += (g - 0.5) * 0.0009
        tip = np.clip(1 - G_ / 0.02, 0, 1)
        bc = lerp(bc, bc * 0.45, tip[..., None])
    elif kind == 'terrazzo':
        pal = np.array([(0.86, 0.84, 0.78), (0.20, 0.20, 0.21), (0.60, 0.45, 0.32), (0.74, 0.72, 0.66), (0.42, 0.40, 0.38)], np.float32)
        for cell, thr in ((0.007, 0.60), (0.0035, 0.64)):
            a = vnoise(ph, pw, cell * ppv, cell * ppu, rng, 1)
            b = vnoise(ph, pw, cell * ppv, cell * ppu, rng, 1)
            mask = sstep(thr, thr + 0.03, a)
            idx = np.clip((b * 9).astype(int) % 5, 0, 4)
            bc = lerp(bc, pal[idx], mask[..., None])
            R -= mask * 0.08
        H += (n2 - 0.5) * 0.00008
    elif kind == 'pebble':
        g = vnoise(ph, pw, 0.0028 * ppv, 0.0028 * ppu, rng, 1)
        H += (g - 0.5) * 0.0006
        R += (g - 0.5) * 0.1
    elif kind == 'cardboard':
        H += np.sin(V * (2 * math.pi / 0.0042)) * 0.00007
        g = vnoise(ph, pw, 0.001 * ppv, 0.02 * ppu, rng, 2)
        bc *= (1 + (g - 0.5) * 0.16)[..., None]
    elif kind == 'hose':
        H += np.sin(U * (2 * math.pi / 0.0055)) * 0.00025
        bc *= (1 + np.sin(U * (2 * math.pi / 0.0055)) * 0.06)[..., None]
    elif kind == 'paperfibre':
        g = vnoise(ph, pw, 0.0008 * ppv, 0.004 * ppu, rng, 2)
        bc *= (1 + (g - 0.5) * 0.14)[..., None]

    # ---- trykk og etiketter ----
    for name, rect, params in p['decals']:
        u0, v0, u1, v1 = rect
        x0, x1 = int(round(u0 * ppu)), int(round(u1 * ppu))
        y0, y1 = int(round(ph - v1 * ppv)), int(round(ph - v0 * ppv))
        x0, y0, x1, y1 = max(0, x0), max(0, y0), min(pw, x1), min(ph, y1)
        if x1 - x0 < 3 or y1 - y0 < 3:
            continue
        mm = DECAL_MM.get(name, ((u1 - u0) * 1000, (v1 - v0) * 1000))
        L = Lab(mm[0], mm[1], x1 - x0, y1 - y0, where=name)
        DECALS[name](L, params)
        im = np.asarray(L.out(), np.float32) / 255.0
        a = im[..., 3]
        sl = (slice(y0, y1), slice(x0, x1))
        bc[sl] = lerp(bc[sl], im[..., :3] * (0.94 + 0.12 * n1[sl][..., None]), a[..., None])
        R[sl] = lerp(R[sl], L.props['rough'] + (n2[sl] - 0.5) * 0.08, a)
        M[sl] = lerp(M[sl], L.props['metal'], a)
        H[sl] += a * L.props['thick']

    # ---- slitasje ----
    wear = pa.get('wear', 0.0)
    if p['rects']:
        d = np.full((ph, pw), 9.0, np.float32)
        for u0, v0, u1, v1 in p['rects'].values():
            ins = (U >= u0) & (U <= u1) & (V >= v0) & (V <= v1)
            dd = np.minimum(np.minimum(U - u0, u1 - U), np.minimum(V - v0, v1 - V))
            d = np.where(ins, np.minimum(d, dd), d)
    else:
        d = np.minimum(V, p['h'] - V)
    if wear > 0:
        e = np.exp(-d / 0.003)
        cn = vnoise(ph, pw, 0.0035 * ppv, 0.0035 * ppu, rng, 3)
        small = float(np.clip(min(p['w'], p['h']) / 0.06, 0.3, 1.0))       # smådeler er «bare kant»: demp
        zone = sstep(0.55, 0.75, n1)                                         # avskalling samler seg i noen felt, ikke jevnt
        rub = np.zeros_like(U)
        for v0, v1, s in pa.get('rub', ()):                                  # der noe gnir: brakettbånd, klemme, skulder
            rub = np.maximum(rub, sstep(v0 - 0.004, v0, V) * (1 - sstep(v1, v1 + 0.004, V)) * s)
        chip = sstep(0.80, 0.84, cn + e * 0.40 * wear * small + zone * max(0.0, wear - 0.3) * 0.22 + rub * 0.26)
        if 'under' in mt:
            uc, ur, um = mt['under']
            if mt.get('rust'):
                halo = np.asarray(Image.fromarray((chip * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(max(1.0, 0.004 * ppu))), np.float32) / 255.0
                bc = lerp(bc, RUST, np.clip(halo * 1.4, 0, 0.5)[..., None])
                uc = lerp(np.array(uc, np.float32), RUST, 0.45 * vnoise(ph, pw, 4, 4, rng, 1)[..., None])
            bc = lerp(bc, uc, chip[..., None])
            R = lerp(R, ur, chip)
            M = lerp(M, um, chip)
            H -= chip * 0.00009
        else:
            bc = lerp(bc, bc * 1.25 + 0.03, (chip * 0.6)[..., None])
            R = lerp(R, 0.8, chip * 0.6)
    scuff = pa.get('scuff', 0.0)
    if scuff > 0:
        im = Image.new('L', (pw, ph), 0)
        dr = ImageDraw.Draw(im)
        for _ in range(int(min(500, scuff * p['w'] * p['h'] * 2500 + 3))):
            x, y = rng.random() * pw, rng.random() * ph
            ln = (0.004 + rng.random() ** 2 * 0.05) * ppu
            a = rng.normal(0, 0.5) + (math.pi / 2 if rng.random() < 0.25 else 0)
            dr.line([(x, y), (x + ln * math.cos(a), y + ln * math.sin(a))], fill=int(60 + rng.random() * 150), width=1)
        s = np.asarray(im.filter(ImageFilter.GaussianBlur(0.6)), np.float32) / 255.0
        light = 0.10 if mt.get('m', 0) < 0.5 else 0.05
        bc = np.clip(bc + (s * light)[..., None], 0, 1)
        R = R + s * (0.22 if mt['r'] < 0.5 else -0.05)
        H -= s * 0.00003
    for v0, wd, dep in pa.get('bands', ()):
        if wd <= 0:
            continue
        g = np.exp(-((V - v0) / (wd / 2)) ** 2)
        H += g * dep
        if dep < 0:
            bc *= (1 - g * 0.3)[..., None]
    if 'hand' in pa:
        v0, v1 = pa['hand']
        hm = sstep(v0 - 0.06, v0 + 0.06, V) * (1 - sstep(v1 - 0.06, v1 + 0.06, V)) * (0.6 + 0.8 * n1)
        bc *= (1 - 0.22 * hm)[..., None]
        R -= 0.16 * hm
    if 'tide' in pa:
        vt, s = pa['tide']
        dv = (V - vt) if vdown else (vt - V)          # > 0 under vannlinja
        line = np.exp(-(dv / 0.005) ** 2) * (0.5 + n1) * s
        bc = lerp(bc, np.array((0.86, 0.85, 0.78), np.float32), np.clip(line * 0.7, 0, 0.8)[..., None])
        R = lerp(R, 0.85, np.clip(line, 0, 1))
        H += line * 0.00012
        sub = sstep(0.0, 0.012, dv) * s
        bc = lerp(bc, np.array((0.30, 0.28, 0.20), np.float32), (sub * (0.30 + 0.25 * n1))[..., None])
        R = lerp(R, 0.7, sub * 0.5)
    nd = pa.get('drips', 0)
    if nd:
        top = p['h']
        for _ in range(nd):
            u0 = rng.random() * p['w']
            g0 = top - rng.random() * top * 0.25
            ln = 0.03 + rng.random() * min(0.22, top * 0.7)
            wd = 0.0015 + rng.random() * 0.004
            m_ = np.exp(-((U - u0 - 0.002 * np.sin(G_ * 60)) / wd) ** 2) * sstep(g0 - ln, g0 - ln * 0.4, G_) * (1 - sstep(g0 - 0.004, g0, G_))
            m_ *= 0.35 + 0.4 * rng.random()
            col = np.array((0.84, 0.83, 0.76), np.float32) if (p['mat'] in ('terrazzo', 'copper') and rng.random() < 0.5) else DIRT
            if p['mat'] == 'copper':
                col = np.array((0.30, 0.55, 0.45), np.float32)
            bc = lerp(bc, col, m_[..., None])
            R = lerp(R, 0.8, m_ * 0.7)
            M *= 1 - m_ * 0.6
    if 'low' in pa:
        hm, s = pa['low']
        g = np.clip(1 - G_ / hm, 0, 1) ** 1.5 * (0.45 + 1.1 * n1) * s
        g = np.clip(g, 0, 1)
        bc = lerp(bc, bc * 0.35 + DIRT * 0.5, (g * 0.8)[..., None])
        R = lerp(R, 0.88, g * 0.7)
        M *= 1 - g * 0.6
    gr = pa.get('grime', 0.0)
    if gr:
        g = np.clip((n1 - 0.35) * 2.2, 0, 1) * gr
        bc = lerp(bc, bc * 0.5 + DIRT * 0.3, (g * 0.6)[..., None])
        R = lerp(R, 0.85, g * 0.5)

    fn = pa.get('fn')
    if fn and (fn not in FN_ONLY or key.endswith(FN_ONLY[fn])):
        bc, R, M, H = SPECIAL[fn](p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv)
    return np.clip(bc, 0, 1), np.clip(R, 0.04, 1), np.clip(M, 0, 1), H


# ---------- særtrekk ----------
def _holes(bc, R, M, H, mask):
    bc = lerp(bc, np.array((0.03, 0.03, 0.03), np.float32), mask[..., None])
    return bc, lerp(R, 0.9, mask), M * (1 - mask), H - mask * 0.0012


def s_perf(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    pitch = 0.016
    du, dv = (U % pitch) - pitch / 2, ((V + (np.floor(U / pitch) % 2) * pitch / 2) % pitch) - pitch / 2
    mask = 1 - sstep(0.0036, 0.0046, np.sqrt(du * du + dv * dv))
    edge = np.minimum(np.minimum(U, p['w'] - U), np.minimum(V, p['h'] - V))
    mask *= sstep(0.008, 0.012, edge)
    bc = lerp(bc, bc * 0.6 + DIRT * 0.25, (np.clip((n1 - 0.3) * 2, 0, 1) * 0.6)[..., None])
    return _holes(bc, R, M, H, mask)


def s_strainer(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    # dreid lapp: u rundt, v utenfra og inn
    k = 12
    a = (U / p['w'] * k) % 1.0
    mask = (1 - sstep(0.16, 0.22, np.abs(a - 0.5))) * sstep(0.012, 0.016, V) * (1 - sstep(0.040, 0.046, V))
    bc = lerp(bc, np.array((0.40, 0.25, 0.14), np.float32), (np.clip((n1 - 0.4) * 2.5, 0, 1) * 0.5)[..., None])
    return _holes(bc, R, M, H, mask)


def s_splash(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    r = p['rects']['front']
    u, v = U - r[0], V - r[1]
    w, h = r[2] - r[0], r[3] - r[1]
    front = (U < r[2])
    # sprut nederst over karet, tettest under krana
    for _ in range(260):
        cu = w / 2 + rng.normal(0, 0.22)
        cv = abs(rng.normal(0, 0.14)) + 0.004
        rad = 0.0015 + rng.random() ** 3 * 0.009
        m_ = np.exp(-(((u - cu) / rad) ** 2 + ((v - cv) / (rad * (1.0 + rng.random() * 1.6))) ** 2)) * (0.25 + 0.5 * rng.random()) * front
        tail = np.exp(-((u - cu) / (rad * 0.5)) ** 2) * sstep(cv - 0.02 - rng.random() * 0.06, cv, v) * (v < cv) * 0.25 * front
        col = DIRT if rng.random() < 0.7 else np.array((0.42, 0.36, 0.24), np.float32)
        bc = lerp(bc, col, np.clip(m_ + tail, 0, 0.8)[..., None])
        R = lerp(R, 0.75, np.clip(m_ + tail, 0, 1))
    low = np.clip(1 - v / 0.10, 0, 1) ** 2 * (0.4 + n1) * front
    bc = lerp(bc, np.array((0.20, 0.22, 0.16), np.float32), np.clip(low * 0.75, 0, 0.8)[..., None])
    # kalkrenner under krana og under tappekrana
    for cu, vtop, s in ((w / 2 - 0.10, 0.62, 0.5), (w / 2 + 0.10, 0.62, 0.5), (w / 2 + 0.30, 0.19, 0.8), (w / 2, 0.84, 0.3)):
        m_ = np.exp(-((u - cu - 0.004 * np.sin(v * 45)) / 0.011) ** 2) * (v < vtop) * sstep(vtop - 0.45, vtop, v) * s * (0.5 + n1) * front
        bc = lerp(bc, np.array((0.60, 0.52, 0.36), np.float32), np.clip(m_ * 0.6, 0, 0.7)[..., None])
        R = lerp(R, 0.8, np.clip(m_, 0, 1))
    for cu, cv in ((0.025, 0.025), (w - 0.025, 0.025), (0.025, h - 0.025), (w - 0.025, h - 0.025), (w / 2, h - 0.025)):
        dd = np.sqrt((u - cu) ** 2 + (v - cv) ** 2)
        sc = (1 - sstep(0.0045, 0.0055, dd)) * front
        bc = lerp(bc, np.array((0.50, 0.50, 0.48), np.float32), sc[..., None])
        M = lerp(M, 1.0, sc)
        H += sc * 0.0008
        run = np.exp(-((u - cu) / 0.004) ** 2) * (v < cv) * sstep(cv - 0.07, cv, v) * 0.5 * front
        bc = lerp(bc, RUST, run[..., None])
    return bc, R, M, H


def s_sink_floor(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    dd = np.sqrt((U - p['w'] / 2) ** 2 + (V - p['h'] / 2) ** 2)
    ringm = np.exp(-((dd - 0.065) / 0.03) ** 2) * (0.4 + n1)
    bc = lerp(bc, RUST * 1.1, np.clip(ringm * 0.55, 0, 0.7)[..., None])
    sed = np.clip((n1 - 0.38) * 2.5, 0, 1) * 0.6
    bc = lerp(bc, np.array((0.24, 0.22, 0.17), np.float32), sed[..., None])
    return bc, lerp(R, 0.8, sed), M, H


def s_bucket_floor(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    sed = np.clip((n1 - 0.25) * 1.8, 0, 1) * 0.75
    bc = lerp(bc, np.array((0.22, 0.20, 0.14), np.float32), sed[..., None])
    return bc, lerp(R, 0.8, sed), M, H


def s_slots(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    r = p['rects']['front']
    u, v = U - r[0], V - r[1]
    w = r[2] - r[0]
    mask = np.zeros_like(U)
    for cu in (w / 2 - 0.0055, w / 2 + 0.0055):
        mask = np.maximum(mask, (np.abs(u - cu) < 0.0016) * ((v % 0.025) > 0.007) * ((v % 0.025) < 0.019))
    mask = mask.astype(np.float32) * (U < r[2])
    return _holes(bc, R, M, H, mask)


def s_cleanser_top(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    c = p['w'] / 2
    dd = np.sqrt((U - c) ** 2 + (V - c) ** 2)
    H += np.exp(-((dd - 0.034) / 0.0015) ** 2) * 0.0006
    mask = np.zeros_like(U)
    for i in range(6):
        a = i * math.pi / 3
        mask = np.maximum(mask, 1 - sstep(0.0022, 0.003, np.sqrt((U - c - 0.012 * math.cos(a)) ** 2 + (V - c - 0.012 * math.sin(a)) ** 2)))
    return _holes(bc, R, M, H, mask)


def s_shelf_top(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    # ringer etter flasker og bokser, mest slitt langs forkanten (v = 0 er forkanten)
    for _ in range(9):
        cu, cv, rad = rng.random() * p['w'], 0.05 + rng.random() * (p['h'] - 0.1), 0.03 + rng.random() * 0.045
        dd = np.sqrt((U - cu) ** 2 + (V - cv) ** 2)
        m_ = np.exp(-((dd - rad) / 0.003) ** 2) * (0.25 + 0.35 * rng.random()) * (0.4 + n1)
        bc = lerp(bc, RUST * 0.9, np.clip(m_, 0, 0.6)[..., None])
    dust = sstep(0.10, 0.26, V) * (0.3 + 0.5 * n1) * 0.35
    bc = lerp(bc, np.array((0.50, 0.47, 0.40), np.float32), dust[..., None])
    return bc, lerp(R, 0.9, dust), M, H


def s_tips(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    g = vnoise(bc.shape[0], bc.shape[1], 2.0, 2.0, rng, 1)
    bc = bc * (0.35 + 0.5 * g[..., None]) * np.array((0.8, 0.75, 0.7), np.float32)
    return bc, np.full_like(R, 0.92), M, H + (g - 0.5) * 0.0012


def s_wheel(p, bc, R, M, H, U, V, n1, n2, rng, ppu, ppv):
    k = 8
    a = (U / p['w'] * k) % 1.0
    H += (np.abs(a - 0.5) - 0.25) * 0.004 * sstep(0.012, 0.018, V) * (1 - sstep(0.03, 0.034, V))
    return bc, R, M, H


SPECIAL = {k[2:]: v for k, v in list(globals().items()) if k.startswith('s_')}


# =====================================================================================================================
def main():
    os.makedirs(OUT, exist_ok=True)
    G.build_all()
    report = {}
    for tset in ('A', 'B'):
        layout, ppm = C.pack(tset)
        BC = np.zeros((TEX, TEX, 3), np.float32)
        R = np.full((TEX, TEX), 0.6, np.float32)
        M = np.zeros((TEX, TEX), np.float32)
        N = np.zeros((TEX, TEX, 3), np.float32)
        N[..., 2] = 1.0
        used = np.zeros((TEX, TEX), bool)
        for key in sorted(layout):
            x, y, pw, ph = layout[key]
            p = C.PATCH[key]
            bc, r, m, h = paint_patch(p, pw, ph)
            ppu, ppv = pw / p['w'], ph / p['h']
            pad = C.PAD
            hp = np.pad(h, pad, mode='edge')
            for _ in range(2):          # liten binomial utjevning (Pillow kan ikke gjøre uskarphet på flyttall)
                q = np.pad(hp, 1, mode='edge')
                hp = (q[:-2, 1:-1] + q[2:, 1:-1] + q[1:-1, :-2] + q[1:-1, 2:] + 4 * q[1:-1, 1:-1]) / 8.0
            gy, gx = np.gradient(hp)
            k = 1.6
            nx, ny = -gx * ppu * k, gy * ppv * k
            nz = np.ones_like(nx)
            ln = np.sqrt(nx * nx + ny * ny + nz * nz)
            sl = (slice(y - pad, y + ph + pad), slice(x - pad, x + pw + pad))
            BC[sl] = np.pad(bc, ((pad, pad), (pad, pad), (0, 0)), mode='edge')
            R[sl] = np.pad(r, pad, mode='edge')
            M[sl] = np.pad(m, pad, mode='edge')
            N[sl] = np.stack([nx / ln, ny / ln, nz / ln], -1)
            used[sl] = True
        avg = BC[used].mean(0)
        BC[~used] = avg
        name = 'T_CalicheLift_Janitor' + tset
        save = lambda a, suf, mode=None: Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8), mode).save(os.path.join(OUT, '%s_%s.png' % (name, suf)), optimize=True)
        save(BC, 'BC')
        save(R, 'R')
        save(M, 'M')
        n8 = N * 0.5 + 0.5
        save(n8, 'N')
        ndx = n8.copy()
        ndx[..., 1] = 1 - ndx[..., 1]
        save(ndx, 'N_DX')
        Image.fromarray((np.clip(BC, 0, 1) * 255).astype(np.uint8)).resize((1024, 1024), Image.LANCZOS).save(os.path.join(OUT, 'atlas_%s.jpg' % tset), quality=88)
        dens = sorted(ppm * math.sqrt(C.PATCH[k]['su'] * C.PATCH[k]['sv']) for k in layout)
        report[tset] = dict(px_per_m=round(ppm, 1), patches=len(layout), fill=round(float(used.mean()), 3), density_min=round(dens[0]), density_median=round(dens[len(dens) // 2]), density_max=round(dens[-1]),
                            layout={k: list(v) for k, v in layout.items()})
        print('@@PAINT', name, 'ppm %.0f' % ppm, 'patches', len(layout), 'fill %.2f' % used.mean())
    json.dump(report, open(os.path.join(OUT, 'paint_report.json'), 'w'), indent=1)
    json.dump(TEXTS, open(os.path.join(OUT, 'texts.json'), 'w'), indent=1, ensure_ascii=False)
    print('@@PAINT done; texts', sum(len(v) for v in TEXTS.values()))


if __name__ == '__main__':
    main()
