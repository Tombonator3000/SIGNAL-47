"""Maler kartene til neon_signs (venv-python, ikke Blender) og skriver meshes.json.

  VENV/bin/python paint_neon.py UTMAPPE

T_CalicheLift_NeonSigns_{BC,N,N_DX,R,M}.png (2048): rammer, trafo, kjetting, lysskiltets motiv, urskive, prisliste,
klistremerker, oppslag. Glassroerene har egne ensfargede materialer (M_Neon*) uten kart.
"""
import json
import math
import os
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sfkit as K
import sfpaint as P
import neon_spec as N

OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(HERE, 'out')
os.makedirs(OUT, exist_ok=True)
A, parts0, parts1 = N.make()
C = P.Canvas(A, base=(0.05, 0.05, 0.055), rough=0.5, metal=0.0, seed=1986)
H = P.hexc
BLACK = np.array([0.04, 0.042, 0.047])


def fade(isl, amount=0.25, dust=0.12):
    """Solbleking og et tynt stoevlag paa trykk."""
    sl = C.sl(isl)
    g = C.bc[sl].mean(2, keepdims=True)
    n = P.noise(isl.h, isl.w, 50, C.rng, 3)[..., None]
    C.bc[sl] = C.bc[sl] * (1 - amount * n) + (g * 0.5 + 0.45) * amount * n
    C.mix(isl, dust * P.noise(isl.h, isl.w, 30, C.rng, 3), np.array([0.6, 0.55, 0.46]), rough=0.7)


def rect(isl, x0, y0, x1, y1, col, rad=0, outline=None, width=0, **kw):
    """Rektangel i broekdeler av oeya (y opp)."""
    def dr(d, w, h):
        box = [x0 * w, (1 - y1) * h, x1 * w, (1 - y0) * h]
        if outline:
            d.rounded_rectangle(box, rad * h, outline=255, width=width)
        else:
            d.rounded_rectangle(box, rad * h, fill=255)
    m = C.shape(isl, dr)
    C.mix(isl, m, np.asarray(col), **kw)
    return m


def black_metal(isl, chips=True):
    C.fill(isl, BLACK, 0.45, 0.0)
    C.tone(isl, 0.25, cell=16)
    C.mix(isl, np.clip(P.noise(isl.h, isl.w, 24, C.rng, 3) - 0.5, 0, 1) * 0.5, np.array([0.30, 0.27, 0.22]), rough=0.85)
    if chips:
        chip = np.clip((P.noise(isl.h, isl.w, 4, C.rng, 2) - 0.72) * 9, 0, 1) * C.edge_mask(isl, 6)
        C.mix(isl, chip, np.array([0.42, 0.40, 0.38]), rough=0.4, metal=1.0, height=-0.5)


def sticker(isl, bg, rough=0.35):
    C.fill(isl, bg, rough, 0.0)


for nm, isl in A.isl.items():
    k = isl.kind
    w, h = isl.w, isl.h
    if k == 'blackmetal':
        black_metal(isl)
    elif k == 'blackout':
        C.fill(isl, np.array([0.02, 0.02, 0.022]), 0.38, 0.0)
        chip = np.clip((P.noise(h, w, 3, C.rng, 2) - 0.78) * 9, 0, 1)
        C.mix(isl, chip * 0.6, np.array([0.55, 0.57, 0.55]), rough=0.1)
    elif k == 'post':
        C.fill(isl, np.array([0.86, 0.86, 0.82]), 0.22, 0.0)
        C.tone(isl, 0.1, cell=6)
    elif k == 'crinkle':
        C.fill(isl, np.array([0.035, 0.035, 0.04]), 0.62, 0.0)
        n = P.noise(h, w, 2.5, C.rng, 2)
        C.ht[C.sl(isl)] += (n - 0.5) * 2.5
        C.bc[C.sl(isl)] *= (0.75 + 0.5 * n[..., None])
        C.mix(isl, np.clip(P.noise(h, w, 30, C.rng, 3) - 0.45, 0, 1) * 0.6, np.array([0.33, 0.30, 0.25]), rough=0.9)
        C.mix(isl, C.edge_mask(isl, 5) * np.clip((P.noise(h, w, 4, C.rng, 2) - 0.6) * 6, 0, 1), np.array([0.4, 0.38, 0.36]), rough=0.4, metal=1.0)
    elif k == 'xfmr_label':
        C.fill(isl, H(0xb9b7ad), 0.3, 0.8)
        rect(isl, 0.02, 0.06, 0.98, 0.94, np.array([0.05, 0.05, 0.05]), 0.1, outline=True, width=2, metal=0.0)
        C.text(isl, 'HI-MESA SIGN WORKS', 'narrow', h * 0.30, np.array([0.05, 0.05, 0.05]), pos=(0.5, 0.72), metal=0.0)
        C.text(isl, 'NEON TRANSFORMER  120V 60HZ  SEC 6000V 30MA', 'narrow', h * 0.17, np.array([0.05, 0.05, 0.05]), pos=(0.5, 0.42), metal=0.0)
        C.text(isl, 'INDOOR USE ONLY  •  PULL CHAIN ON/OFF', 'narrow', h * 0.15, np.array([0.45, 0.05, 0.04]), pos=(0.5, 0.2), metal=0.0)
        fade(isl, 0.2, 0.2)
    elif k == 'chain':
        C.fill(isl, H(0x8d9092), 0.4, 1.0)
        xx = np.arange(w)[None, :].repeat(h, 0)
        lk = (np.sin(xx * 2 * math.pi / 7.0) > 0.2).astype(float)
        C.mix(isl, lk * 0.7, np.array([0.18, 0.18, 0.18]), rough=0.7, metal=0.6, height=-1.0)
    elif k == 'cord':
        C.fill(isl, np.array([0.03, 0.028, 0.026]), 0.55, 0.0)
        C.tone(isl, 0.3, cell=5)
    elif k == 'gto':
        C.fill(isl, np.array([0.80, 0.78, 0.70]), 0.5, 0.0)
        C.mix(isl, 0.35 * P.noise(h, w, 8, C.rng, 2), np.array([0.5, 0.45, 0.36]), rough=0.7)
    elif k == 'cup':
        C.fill(isl, np.array([0.80, 0.78, 0.62]), 0.2, 0.0)
        C.tone(isl, 0.1, cell=8)
    elif k == 'hand':
        C.fill(isl, np.array([0.03, 0.03, 0.03]), 0.4, 0.0)
    elif k == 'plq_smokes':
        C.fill(isl, H(0xefe6cb), 0.45, 0.0)
        rect(isl, 0.012, 0.08, 0.988, 0.92, H(0xa0241c), 0.2, outline=True, width=3)
        C.text(isl, 'FILTER KINGS', 'bookd', h * 0.50, H(0xa0241c), pos=(0.27, 0.5))
        C.text(isl, 'RICH TOBACCO TASTE', 'narrow', h * 0.30, np.array([0.1, 0.1, 0.1]), pos=(0.77, 0.5))
        fade(isl, 0.3, 0.2)
        C.mix(isl, C.edge_mask(isl, 4) * 0.7, np.array([0.38, 0.22, 0.12]), rough=0.8)
    elif k == 'clock_body':
        C.fill(isl, np.array([0.03, 0.03, 0.033]), 0.3, 0.0)
        C.tone(isl, 0.2, cell=20)
        m = np.zeros((h, w))
        m[int(h * 0.30):int(h * 0.40)] = 1
        C.mix(isl, m, H(0xc8c9c7), rough=0.15, metal=1.0)
        C.mix(isl, np.clip(P.noise(h, w, 30, C.rng, 3) - 0.5, 0, 1) * 0.5, np.array([0.33, 0.30, 0.25]), rough=0.85)
    elif k == 'clock_face':
        C.fill(isl, H(0xf3ecd6), 0.4, 0.0)
        cx, cy, R = w / 2, h / 2, w / 2
        def ticks(d, w_, h_):
            for i in range(60):
                a = math.radians(i * 6)
                r0 = R * (0.86 if i % 5 else 0.80)
                d.line([cx + math.sin(a) * r0, cy - math.cos(a) * r0, cx + math.sin(a) * R * 0.93, cy - math.cos(a) * R * 0.93], fill=255, width=6 if i % 5 == 0 else 2)
        C.mix(isl, C.shape(isl, ticks), np.array([0.08, 0.07, 0.07]))
        for (i, t) in ((0, '12'), (3, '3'), (6, '6'), (9, '9')):
            a = math.radians(i * 30)
            C.text(isl, t, 'bookd', h * 0.13, np.array([0.08, 0.07, 0.07]), pos=(0.5 + 0.335 * math.sin(a), 0.5 + 0.335 * math.cos(a)))
        C.text(isl, 'Arroyo', 'script', h * 0.21, H(0xb0241a), pos=(0.5, 0.70))
        C.text(isl, 'GOLD LAGER', 'gothic', h * 0.055, H(0x1e3a6a), pos=(0.5, 0.605), spacing=3)
        C.text(isl, "IT'S ARROYO TIME", 'bookman', h * 0.062, H(0xb0241a), pos=(0.5, 0.30))
        ring = C.shape(isl, lambda d, w_, h_: d.ellipse([cx - R * 0.965, cy - R * 0.965, cx + R * 0.965, cy + R * 0.965], outline=255, width=5))
        C.mix(isl, ring, H(0xc79a3a))
        hub = C.shape(isl, lambda d, w_, h_: d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=255))
        C.mix(isl, hub, np.array([0.05, 0.05, 0.05]))
        yy, xx = np.mgrid[0:h, 0:w]
        rr_ = np.hypot(xx - cx, yy - cy) / R
        C.mix(isl, np.clip((rr_ - 0.55) * 0.8, 0, 0.35), H(0xc9a468), rough=0.5)       # gulnet mot kanten
        fade(isl, 0.15, 0.1)
    elif k == 'woodplastic':
        C.fill(isl, H(0x4a2c18), 0.35, 0.0)
        g = P.noise(max(2, h // 3), w, 3, C.rng, 2)
        g = np.asarray(Image.fromarray((g * 255).astype(np.uint8)).resize((w, h), Image.BILINEAR), float) / 255.0
        line = P.noise(h, 1, 1.3, C.rng, 1).repeat(w, 1)
        C.bc[C.sl(isl)] *= (0.65 + 0.7 * (line * 0.7 + g * 0.3))[..., None]
        C.ht[C.sl(isl)] += (line - 0.5) * 0.8
        C.mix(isl, C.edge_mask(isl, 5) * 0.5, H(0x8a6a48), rough=0.5)
        C.mix(isl, np.clip(P.noise(h, w, 30, C.rng, 3) - 0.5, 0, 1) * 0.5, np.array([0.45, 0.40, 0.33]), rough=0.85)
    elif k == 'alurim':
        C.fill(isl, H(0xa58a4e), 0.35, 1.0)
        line = P.noise(h, 1, 1.3, C.rng, 1).repeat(w, 1)
        C.bc[C.sl(isl)] *= (0.9 + 0.2 * line)[..., None]
        C.mix(isl, np.clip(P.noise(h, w, 20, C.rng, 3) - 0.55, 0, 1) * 0.8, np.array([0.35, 0.30, 0.22]), rough=0.8, metal=0.4)
    elif k == 'lit_front':
        # venstre: merkefelt. hoeyre: motivpanel (mesa i solnedgang over en arroyo)
        C.fill(isl, H(0xf2e7c6), 0.3, 0.0)
        split = 0.40
        x0 = int(w * split)
        pw = w - x0
        yy, xx = np.mgrid[0:h, 0:pw]
        v = yy / (h - 1.0)
        hor = 0.62
        sky_t = np.clip(v / hor, 0, 1)[..., None]
        sky = (1 - sky_t) ** 1.3 * H(0x2a1a4e) + (1 - (1 - sky_t) ** 1.3) * (sky_t * H(0xffb040) + (1 - sky_t) * H(0xd8436a))
        img = sky.copy()
        scx, scy, sr = pw * 0.62, h * hor, h * 0.17
        sd = np.hypot(xx - scx, yy - scy)
        img = np.where((sd < sr)[..., None], H(0xfff0a8), img)
        img = img + np.exp(-(sd / (sr * 2.4)) ** 2)[..., None] * np.array([0.35, 0.22, 0.05])
        rng = np.random.default_rng(1986)
        for (base, amp, col, seed) in ((hor - 0.02, 0.16, H(0x7a3a6a), 3), (hor + 0.03, 0.20, H(0x4a2450), 7), (hor + 0.10, 0.12, H(0x2a1430), 11)):
            r2 = np.random.default_rng(seed)
            prof = np.zeros(pw)
            x = 0
            while x < pw:
                L = int(r2.uniform(0.06, 0.2) * pw)
                prof[x:x + L] = r2.choice([0.0, 0.25, 0.6, 1.0], p=[0.35, 0.25, 0.25, 0.15])
                x += L
            prof = np.asarray(Image.fromarray((prof * 255).astype(np.uint8)[None, :]).filter(ImageFilter.GaussianBlur(2.2)), float)[0] / 255.0
            top = (base - amp * prof) * h
            img = np.where((yy > top[None, :])[..., None], col, img)
        # arroyoen: et lyst vannspeil som slynger seg mot betrakteren
        gv = np.clip((v - (hor + 0.10)) / (1 - hor - 0.10), 0, 1)
        cxr = pw * (0.55 + 0.18 * np.sin(gv * 5.0) * (1 - gv))
        wr = pw * (0.015 + 0.16 * gv ** 1.5)
        river = (np.abs(xx - cxr) < wr) & (v > hor + 0.10)
        shimmer = 0.75 + 0.25 * np.sin(yy * 1.9 + xx * 0.05)
        img = np.where(river[..., None], (H(0xffc060) * (1 - gv[..., None]) + H(0xd0507a) * gv[..., None]) * shimmer[..., None], img)
        # saguaroer i forgrunnen
        im = Image.new('L', (pw, h), 0)
        d = ImageDraw.Draw(im)
        for (fx, fh) in ((0.10, 0.40), (0.90, 0.30), (0.25, 0.20)):
            bx, by, th = fx * pw, h * 0.99, fh * h
            tw_ = th * 0.11
            d.rounded_rectangle([bx - tw_, by - th, bx + tw_, by], tw_, fill=255)
            d.rounded_rectangle([bx - tw_ * 4, by - th * 0.62, bx - tw_ * 2.6, by - th * 0.36], tw_ * 0.7, fill=255)
            d.rectangle([bx - tw_ * 4, by - th * 0.44, bx, by - th * 0.36], fill=255)
            d.rounded_rectangle([bx + tw_ * 2.4, by - th * 0.80, bx + tw_ * 3.8, by - th * 0.50], tw_ * 0.7, fill=255)
            d.rectangle([bx, by - th * 0.58, bx + tw_ * 3.8, by - th * 0.50], fill=255)
        cm = np.asarray(im, float)[..., None] / 255.0
        img = img * (1 - cm) + H(0x140a1c) * cm
        C.bc[isl.y:isl.y + h, isl.x + x0:isl.x + w] = np.clip(img, 0, 1)
        # merkefeltet
        left = (0, 0, split, 1)
        rect(isl, 0.012, 0.04, split - 0.012, 0.96, H(0xb0241a), 0.06, outline=True, width=4)
        rect(isl, 0.022, 0.065, split - 0.022, 0.935, H(0xc79a3a), 0.05, outline=True, width=2)
        C.text(isl, 'Arroyo', 'script', h * 0.40, H(0xb0241a), pos=(split / 2 - 0.008, 0.64), shadow=(H(0xc79a3a), 3, 3))
        C.text(isl, 'GOLD LAGER', 'gothic', h * 0.105, H(0x1e3a6a), pos=(split / 2, 0.36), spacing=4)
        C.text(isl, 'BREWED SLOW IN THE HIGH DESERT', 'narrow', h * 0.062, np.array([0.12, 0.1, 0.1]), pos=(split / 2, 0.20))
        C.text(isl, 'COLD HERE', 'bookd', h * 0.085, np.array([1.0, 0.96, 0.8]), pos=(split + (1 - split) * 0.5, 0.90), shadow=(H(0x2a1430), 2, 2))
        # skillelist
        rect(isl, split - 0.006, 0.0, split + 0.006, 1.0, H(0x3a2212))
        # gulnet plast, insektskygger nederst (doede fluer inne i kassa)
        yyf = np.linspace(0, 1, h)[:, None].repeat(w, 1)
        C.mix(isl, np.clip((yyf - 0.9) * 6, 0, 0.5) * P.noise(h, w, 12, C.rng, 2), np.array([0.25, 0.2, 0.12]))
        fade(isl, 0.12, 0.08)
        C.r[C.sl(isl)] = 0.25
    elif k == 'board_front':
        C.fill(isl, np.array([0.035, 0.035, 0.04]), 0.85, 0.0)
        # riflet filt: vannrette spor
        yy = np.arange(h)[:, None].repeat(w, 1)
        groove = (np.sin(yy * 2 * math.pi / 9.0) > 0.6).astype(float)
        C.mix(isl, groove * 0.6, np.array([0.0, 0.0, 0.0]), height=-1.2)
        rect(isl, 0.0, 0.875, 1.0, 1.0, H(0xa0241c), rough=0.4)
        C.text(isl, 'CIGARETTES', 'bookd', h * 0.085, np.array([0.97, 0.94, 0.85]), pos=(0.5, 0.94), spacing=4)
        white = np.array([0.93, 0.92, 0.88])
        C.text(isl, 'PACK', 'narrow', h * 0.036, H(0xe0b040), pos=(0.66, 0.845), height=1.0)
        C.text(isl, 'CARTON', 'narrow', h * 0.036, H(0xe0b040), pos=(0.87, 0.845), height=1.0)
        rows = (('PALOMINO', 'FILTER KINGS', '.95', '8.95', 0xb02a22), ('MESA', 'LIGHTS 100s', '.99', '9.25', 0x2a5aa0), ('COYOTE', 'NON-FILTER', '.90', '8.65', 0xd8b048),
                ('SILVER SAGE', 'MENTHOL', '.99', '9.25', 0x8a9a8a), ('RANCHO', 'KINGS', '.95', '8.95', 0x2a6a3a), ('TUMBLEWEED', 'FILTERS', '.89', '8.45', 0x555555))
        for i, (b, sub, p1, p2, col) in enumerate(rows):
            y = 0.775 - i * 0.105
            rect(isl, 0.03, y - 0.035, 0.085, y + 0.035, H(col), rough=0.4)
            rect(isl, 0.03, y + 0.012, 0.085, y + 0.035, np.array([0.95, 0.93, 0.88]), rough=0.4)
            C.text(isl, b, 'narrow', h * 0.050, white, pos=(0.115, y + 0.012), anchor='lm', height=1.5, rough=0.35)
            C.text(isl, sub, 'narrow', h * 0.026, np.array([0.7, 0.7, 0.66]), pos=(0.115, y - 0.028), anchor='lm', height=1.0)
            ang = 2.5 if i == 3 else 0.0
            C.text(isl, p1, 'sans', h * 0.056, white, pos=(0.66, y), angle=ang, height=1.5, rough=0.35)
            if i != 4:
                C.text(isl, p2, 'sans', h * 0.056, white, pos=(0.87, y), height=1.5, rough=0.35)
            else:
                C.text(isl, '8.9', 'sans', h * 0.056, white, pos=(0.855, y), height=1.5, rough=0.35)     # et siffer har falt ut
        rect(isl, 0.03, 0.118, 0.97, 0.122, H(0xe0b040))
        C.text(isl, 'ALL PRICES INCLUDE STATE TAX', 'narrow', h * 0.032, H(0xe0b040), pos=(0.5, 0.085), height=1.0)
        C.text(isl, 'MUST BE 18  •  WE CHECK I.D.', 'narrow', h * 0.040, white, pos=(0.5, 0.038), height=1.0)
        C.mix(isl, 0.22 * P.noise(h, w, 40, C.rng, 3), np.array([0.5, 0.46, 0.38]), rough=0.9)
        P.grime_gradient(C, isl, 'bottom', h * 0.03, 0.4, col=(0.4, 0.36, 0.3))
    elif k == 'dec_lotto':
        sticker(isl, H(0xf0c020))
        rect(isl, 0.03, 0.05, 0.97, 0.95, H(0x1a3a8a), 0.1, outline=True, width=5)
        C.text(isl, 'LUCKY MESA', 'bookd', h * 0.27, H(0x1a3a8a), pos=(0.5, 0.70))
        C.text(isl, 'SCRATCH & WIN', 'sans', h * 0.17, H(0xd02a1a), pos=(0.5, 0.42))
        C.text(isl, 'TICKETS SOLD HERE', 'narrow', h * 0.14, H(0x1a3a8a), pos=(0.5, 0.20))
        fade(isl, 0.18, 0.08)
    elif k == 'dec_id':
        sticker(isl, np.array([0.93, 0.92, 0.88]))
        m = C.shape(isl, lambda d, w_, h_: d.ellipse([w_ * 0.04, h_ * 0.04, w_ * 0.96, h_ * 0.96], fill=255))
        C.mix(isl, m, H(0xc02a1e))
        m = C.shape(isl, lambda d, w_, h_: d.ellipse([w_ * 0.10, h_ * 0.10, w_ * 0.90, h_ * 0.90], outline=255, width=3))
        C.mix(isl, m, np.array([0.95, 0.94, 0.9]))
        C.text(isl, 'WE CHECK', 'sans', h * 0.15, np.array([0.97, 0.96, 0.92]), pos=(0.5, 0.70))
        C.text(isl, 'I.D.', 'bookd', h * 0.30, np.array([0.97, 0.96, 0.92]), pos=(0.5, 0.47))
        C.text(isl, 'EVERY TIME', 'sans', h * 0.11, np.array([0.97, 0.96, 0.92]), pos=(0.5, 0.25))
        fade(isl, 0.15, 0.08)
    elif k == 'dec_safe':
        sticker(isl, H(0xf0c020))
        rect(isl, 0.0, 0.0, 1.0, 0.30, np.array([0.05, 0.05, 0.05]))
        C.text(isl, 'CLERK CANNOT OPEN SAFE', 'narrow', h * 0.34, np.array([0.05, 0.05, 0.05]), pos=(0.5, 0.65))
        C.text(isl, 'TIME LOCK  •  10 MINUTE DELAY', 'narrow', h * 0.20, H(0xf0c020), pos=(0.5, 0.15))
        fade(isl, 0.15, 0.08)
    elif k == 'dec_ice':
        sticker(isl, H(0x1f62b0))
        C.text(isl, 'ICE', 'bookd', h * 0.46, np.array([0.97, 0.98, 1.0]), pos=(0.5, 0.60), shadow=(H(0x0c2a5a), 3, 3))
        C.text(isl, 'BLUE NORTHER', 'narrow', h * 0.15, np.array([0.97, 0.98, 1.0]), pos=(0.5, 0.26))
        C.text(isl, 'BAG ICE SOLD HERE', 'narrow', h * 0.10, H(0xbfe6f2), pos=(0.5, 0.12))
        rect(isl, 0.04, 0.04, 0.96, 0.96, np.array([0.97, 0.98, 1.0]), 0.08, outline=True, width=3)
        fade(isl, 0.18, 0.08)
    elif k == 'dec_loiter':
        sticker(isl, np.array([0.93, 0.92, 0.88]))
        rect(isl, 0.015, 0.06, 0.985, 0.94, H(0xc02a1e), 0.1, outline=True, width=3)
        C.text(isl, 'NO LOITERING', 'sans', h * 0.42, H(0xc02a1e), pos=(0.5, 0.62))
        C.text(isl, 'BUY SOMETHING OR MOVE ALONG', 'narrow', h * 0.19, np.array([0.1, 0.1, 0.1]), pos=(0.5, 0.24))
        fade(isl, 0.15, 0.08)
    elif k == 'dec_cash':
        sticker(isl, H(0x1d6a3a))
        C.text(isl, 'NO BILLS OVER $20', 'sans', h * 0.36, np.array([0.97, 0.96, 0.9]), pos=(0.5, 0.64))
        C.text(isl, 'AFTER DARK', 'narrow', h * 0.26, H(0xf0c020), pos=(0.5, 0.24))
        fade(isl, 0.15, 0.08)
    elif k == 'dec_back':
        C.fill(isl, np.array([0.86, 0.85, 0.80]), 0.6, 0.0)
        C.tone(isl, 0.1, cell=10)
    elif k == 'notice':
        C.fill(isl, H(0xf1ead2), 0.6, 0.0)
        C.tone(isl, 0.05, cell=60)
        red, ink = H(0xb5231b), np.array([0.09, 0.09, 0.1])
        rect(isl, 0.03, 0.02, 0.97, 0.98, red, 0.02, outline=True, width=6)
        rect(isl, 0.03, 0.80, 0.97, 0.98, red)
        C.text(isl, 'NO I.D.  NO SALE.', 'bookd', h * 0.085, np.array([0.98, 0.96, 0.9]), pos=(0.5, 0.89))
        C.text(isl, 'BEER', 'sans', h * 0.065, ink, pos=(0.5, 0.735))
        C.text(isl, 'YOU MUST HAVE BEEN BORN ON OR BEFORE', 'narrow', h * 0.036, ink, pos=(0.5, 0.675))
        C.text(isl, "TODAY'S DATE IN", 'narrow', h * 0.036, ink, pos=(0.5, 0.635))
        C.text(isl, '1965', 'bookd', h * 0.11, red, pos=(0.5, 0.555))
        rect(isl, 0.12, 0.488, 0.88, 0.492, ink)
        C.text(isl, 'SMOKES & CHEW', 'sans', h * 0.055, ink, pos=(0.5, 0.445))
        C.text(isl, "TODAY'S DATE IN", 'narrow', h * 0.036, ink, pos=(0.5, 0.395))
        C.text(isl, '1968', 'bookd', h * 0.11, red, pos=(0.5, 0.315))
        C.text(isl, 'We ask everybody. Every time.', 'bookman', h * 0.040, ink, pos=(0.5, 0.215))
        C.text(isl, "Don't take it personal.", 'bookman', h * 0.040, ink, pos=(0.5, 0.170))
        C.text(isl, 'THE MANAGEMENT  •  CALICHE MOTOR SERVICE', 'narrow', h * 0.028, ink, pos=(0.5, 0.085))
        # kafferingen og gulnet teip i hjoernene
        m = C.shape(isl, lambda d, w_, h_: d.ellipse([w_ * 0.62, h_ * 0.70, w_ * 0.62 + h_ * 0.16, h_ * 0.86], outline=255, width=4), blur=1.5)
        C.mix(isl, m * 0.45, H(0x7a5a30))
        fade(isl, 0.2, 0.12)
    elif k == 'height_strip':
        cols = (0xc02a1e, 0xf0c020, 0x1d6a3a, 0x1a3a8a)
        C.fill(isl, np.array([0.93, 0.92, 0.88]), 0.4, 0.0)
        # stripa dekker 1,30 .. 2,05 m: merker for hver 6. tomme fra 4 ft 6 in (1,3716 m) til 6 ft 6 in (1,9812 m)
        marks = [("4'6\"", 1.3716), ("5'0\"", 1.524), ("5'6\"", 1.6764), ("6'0\"", 1.8288), ("6'6\"", 1.9812)]
        for i, (t, hm) in enumerate(marks):
            f0 = (hm - 1.30) / 0.75
            f1 = ((marks[i + 1][1] if i + 1 < len(marks) else 2.05) - 1.30) / 0.75
            rect(isl, 0.0, f0, 1.0, f1, H(cols[i % 4]))
            rect(isl, 0.0, f0 - 0.003, 1.0, f0 + 0.003, np.array([0.05, 0.05, 0.05]))
            C.text(isl, t, 'narrow', w * 0.42, np.array([0.98, 0.97, 0.93]), pos=(0.5, f0 + 0.035))
        fade(isl, 0.3, 0.12)
        C.mix(isl, C.edge_mask(isl, 3) * 0.4, np.array([0.5, 0.45, 0.36]))
C.save(OUT, N.TSET, normal_scale=2.0)
slots = {N.MAT: A, N.LIT: A}
place = {}
for nm, pl in N.PLACE.items():
    x, y, z = pl['town']
    place[nm] = dict(pivot_three_m=[round(8000 + x, 4), round(y, 4), round(z, 4)], yaw_blender_deg=pl['yaw'], yaw_unreal_deg=-pl['yaw'], where=pl['where'], roll_deg=pl.get('roll', 0))
rep = K.write(os.path.join(OUT, 'meshes.json'), N.NAME, parts0, parts1, [A], slots, extra=dict(place=place))
tot0, tot1 = sum(p['tris'] for p in rep['lod0']), sum(p['tris'] for p in rep['lod1'])
summary = dict(parts={p['name']: [p['tris'], q['tris']] for p, q in zip(rep['lod0'], rep['lod1'])}, total=[tot0, tot1], atlas_fill=round(A.fill, 3), texts=sorted(set(K.SAID)))
json.dump(summary, open(os.path.join(OUT, 'paint_report.json'), 'w'), indent=1)
print(json.dumps(summary))
