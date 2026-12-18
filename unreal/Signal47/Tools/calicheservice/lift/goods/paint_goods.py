"""Maler det felles atlaset for varene rett i UV-rommet (numpy + Pillow, ingen Blender).

  <venv>/bin/python paint_goods.py UTMAPPE [--only Navn]     (venv: ~/scratch-bm/night-20261207/lift/cooler_wall/venv)
Skriver T_CalicheLift_Goods_BC/_N/_N_DX/_R/_M.png (4096), atlas_oversikt.jpg, texts.json og per-lapp-rutene i goods_atlas.json.
Alle merkenavn er oppdiktet. Trykket er to eller tre farger per etikett, lagt på med litt feilregistrering.
"""
import json
import math
import os
import sys
import time

import numpy as np
from PIL import Image

import goods_spec as G
from goods_art import Art, TEXTS, code, ok, vnoise

OUT = sys.argv[1]
ONLY = sys.argv[sys.argv.index('--only') + 1] if '--only' in sys.argv else None
os.makedirs(OUT, exist_ok=True)
M = G.build_all()
PRICE = {u['name']: u['cents'] for u in G.UNITS}
PAINT = {}
DONE = {}

WHITE, CREAM, KRAFT = (0.95, 0.94, 0.90), (0.93, 0.89, 0.78), (0.66, 0.52, 0.36)
BLACK, NAVY, BLUE = (0.10, 0.09, 0.09), (0.09, 0.13, 0.33), (0.12, 0.25, 0.58)
RED, BRICK, ORANGE = (0.80, 0.13, 0.10), (0.62, 0.17, 0.10), (0.93, 0.47, 0.08)
YELLOW, GOLD, GREEN = (0.97, 0.80, 0.14), (0.83, 0.63, 0.20), (0.10, 0.42, 0.24)
BROWN, TEAL, MAROON = (0.36, 0.20, 0.10), (0.08, 0.45, 0.47), (0.45, 0.08, 0.10)
STEEL, ALU = (0.74, 0.74, 0.71), (0.86, 0.86, 0.85)


def paints(*keys):
    def deco(fn):
        for k in keys:
            PAINT[k] = fn
        return fn
    return deco


def disc(A):
    X, Y = A.grid()
    c = A.wmm / 2
    return X, Y, np.hypot(X - c, Y - c), c


def ridge(rho, r0, wd, amp):
    return amp * np.exp(-((rho - r0) / wd) ** 2)


def metal_end(key, col=STEEL, rings=(), rough=0.34, edge=None):
    A = Art(key, paper=col, rough=rough, metal=1.0)
    X, Y, rho, c = disc(A)
    for r0, wd, amp in rings:
        A.hgt += ridge(rho, r0, wd, amp)
    turn = vnoise(A.H, A.W, 0.5 * A.k, A.nrng, 1)
    ang = np.arctan2(Y - c, X - c)
    A.r += (np.sin(rho * 9.0 + turn * 2) * 0.03 + (turn - 0.5) * 0.08)
    A.rgb *= 1.0 + 0.05 * np.cos(ang * 2 + 0.6)[..., None]
    return A, X, Y, rho, c


def seam_shadow(A, x0, wd=0.8, amt=0.25):
    """Lodd- eller limskjøten bak på en boks."""
    X, _ = A.grid()
    d = np.minimum(np.abs(X - x0), np.abs(X - x0 - A.wmm))
    d = np.minimum(d, np.abs(X - x0 + A.wmm))
    A.rgb *= 1.0 - amt * np.exp(-(d / wd) ** 2)[..., None]
    A.hgt -= 0.12 * np.exp(-(d / (wd * 0.7)) ** 2)


# ------------------------------------------------------------------ SNACKS
@paints('PeanutsTin.wrap')
def peanuts_wrap(key):
    A = Art(key, paper=WHITE, rough=0.36)
    W, H, cx, top = A.wmm, A.hmm, A.wmm / 2, 10.0
    b = A.mask()
    b.rect(0, top, W, H - top)
    b.ellipse(cx, 50, 41, 31, fill=0)
    b.rect(0, top + 3, W, 0.9, fill=0).rect(0, H - 7.4, W, 0.9, fill=0)
    b.rect(12, 23, 58, 55, fill=0, r=3).rect(198, 31, 50, 38, fill=0, r=2)
    b.ellipse(cx, 50, 38.2, 28.2, outline=255, width=0.6)
    b.text(cx, 29.5, 'FANCY SALTED', 'gothic', 4.0, track=0.9)
    b.text(cx, 73.5, 'NET WT 12 OZ (340g)', 'sans', 3.0)
    b.text(41, 28.5, 'INGREDIENTS', 'sans', 2.6).greek(17, 32, 48, 6, 2.3)
    b.text(41, 51.5, 'MESA CLUB FOODS', 'sans', 2.5).text(41, 55.5, 'TUCUMCARI, N.M.', 'sansr', 2.2).greek(17, 60, 48, 6, 2.3)
    b.barcode(206, 36, 34, 21)
    A.ink(b, BLUE)
    r = A.mask()
    r.text(cx, 44.5, 'Mesa Club', 'script', 25, maxw=64)
    r.poly([(cx - 36, 57.5), (cx + 36, 57.5), (cx + 32.5, 61.6), (cx + 36, 65.7), (cx - 36, 65.7), (cx - 32.5, 61.6)])
    r.text(cx, 61.7, 'COCKTAIL PEANUTS', 'narrow', 5.4, fill=0, track=0.35)
    A.ink(r, RED)
    g = A.mask()
    for sx in (-1, 1):
        for (dx, dy, a) in ((47, 27, 25), (52, 50, -15), (47, 74, 40)):
            for t in (-1, 1):
                g.ellipse(cx + sx * dx + t * 2.2 * math.cos(math.radians(a)), dy + t * 2.2 * math.sin(math.radians(a)), 2.6, 2.1)
    A.ink(g, GOLD, mul=False)
    X, Y = A.grid()
    A.set((Y < top).astype(np.float32), (0.90, 0.88, 0.80), rough=0.45, h=0.5)
    A.hgt += 0.12 * (Y < top) * (np.sin(Y * 5.2) > 0.3)
    A.set((Y > H - 3.3).astype(np.float32), STEEL, rough=0.36, metal=1.0, h=0.5)
    seam_shadow(A, 0.0)
    A.edge_scuff(0.35, 1.2, sides='b')
    return A


@paints('PeanutsTin.top')
def peanuts_top(key):
    A = Art(key, paper=(0.90, 0.88, 0.80), rough=0.46)
    X, Y, rho, c = disc(A)
    A.hgt += ridge(rho, 41.0, 0.8, 0.5) + ridge(rho, 33.0, 0.5, -0.25) + ridge(rho, 12.0, 0.4, 0.15)
    m = A.mask()
    m.arc_text(c, c, 22, 'MESA CLUB', 'gothic', 5.0, 90, track=1.2).arc_text(c, c, 27, 'RESEAL TO KEEP FRESH', 'sansr', 3.0, 270, track=0.6, inside=True)
    A.hgt += m.np() * 0.18
    A.rgb *= 1.0 - 0.06 * m.np()[..., None]
    A.dust(0.12)
    A.sticker(c + 6, c + 2, PRICE['PeanutsTin'])
    return A


@paints('PeanutsTin.bot', 'X_ChiliCan.bot', 'MotorOilCan.bot')
def tin_bottom(key):
    R = G.PATCH[key]['w'] * 500
    A, X, Y, rho, c = metal_end(key, STEEL, ((R - 3.0, 1.0, 0.7), (R * 0.72, 0.9, 0.3), (R * 0.45, 0.9, -0.3)))
    m = A.mask()
    m.text(c, c, code(A.rng, 'L%d B%d', (10, 39), (1, 9)), 'mono', 3.2)
    A.set(m.np() * 0.7, (0.12, 0.12, 0.16), metal=0.0)
    return A


@paints('SunflowerBag.front', 'SunflowerBag.back')
def sunflower(key):
    front = key.endswith('front')
    A = Art(key, paper=(0.98, 0.95, 0.84), rough=0.26)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    y = A.mask()
    if front:
        y.fill()
        y.ellipse(cx, 96, 28, 20, fill=0)                     # vinduet der frøene synes
        A.ink(y, YELLOW)
        o = A.mask()
        o.rays(cx, 46, 120, 18, duty=0.5, rot=0.1)
        o.ellipse(cx, 46, 34, 34, fill=0)
        o.rect(0, 0, W, 9).rect(0, H - 9, W, 9)
        o.ellipse(cx, 96, 30.5, 22.5, outline=255, width=1.2)
        A.ink(o, ORANGE)
        k = A.mask()
        k.text(cx, 36, 'HIGH', 'gothic', 21, maxw=58, track=1.0).text(cx, 54, 'NOON', 'gothic', 21, maxw=58, track=1.0)
        k.rect(cx - 30, 66.5, 60, 7.4, r=1.0).text(cx, 70.3, 'SUNFLOWER SEEDS', 'narrow', 5.6, fill=0, track=0.3)
        k.text(cx, 123, 'ROASTED & SALTED IN THE SHELL', 'sans', 3.1, maxw=84)
        k.text(cx, 129.5, 'NET WT 3 3/4 OZ (106g)', 'sansr', 2.8)
        A.ink(k, BLACK)
        # frøene bak vinduet: stripete frø i gråbrunt
        X, Y = A.grid()
        win = (((X - cx) / 27.6) ** 2 + ((Y - 96) / 19.6) ** 2 < 1).astype(np.float32)
        n1, n2 = vnoise(A.H, A.W, 2.2 * A.k, A.nrng, 2), vnoise(A.H, A.W, 0.7 * A.k, A.nrng, 1)
        seeds = np.stack([0.30 + 0.45 * n2, 0.27 + 0.42 * n2, 0.24 + 0.38 * n2], -1) * (0.55 + 0.6 * n1[..., None])
        A.rgb += win[..., None] * (seeds - A.rgb)
        A.hgt += win * (n1 - 0.5) * 1.2
        A.r += win * (-0.08)
    else:
        y.rect(0, 0, W, H)
        y.rect(10, 22, W - 20, H - 44, fill=0, r=3)
        A.ink(y, YELLOW)
        o = A.mask()
        o.rect(0, 0, W, 9).rect(0, H - 9, W, 9)
        A.ink(o, ORANGE)
        k = A.mask()
        k.text(cx, 31, 'HIGH NOON', 'gothic', 8, track=0.6).text(cx, 39, 'SUNFLOWER SEEDS', 'narrow', 4.4)
        k.greek(16, 46, W - 32, 9, 2.6)
        k.text(cx, 76, 'HIGH NOON SNACK CO.', 'sans', 2.9).text(cx, 80.5, 'LUBBOCK, TEXAS', 'sansr', 2.5)
        k.barcode(cx - 19, 90, 38, 20)
        A.ink(k, BLACK)
        Xb, _ = A.grid()
        A.hgt += 0.25 * np.exp(-((Xb - cx) / 1.2) ** 2)
    X, Y = A.grid()
    seal = ((Y < 9) | (Y > H - 9)).astype(np.float32)
    A.hgt += seal * 0.10 * np.sin(X * 2 * math.pi / 1.4)
    wr = vnoise(A.H, A.W, 14 * A.k, A.nrng, 4)
    A.hgt += (1 - seal) * (wr - 0.5) * 1.6
    A.r += (wr - 0.5) * 0.12
    if front:
        A.sticker(W - 17, 15, PRICE['SunflowerBag'])
    return A


def gum_face(key, main):
    A = Art(key, paper=(0.95, 0.96, 0.93), rough=0.42)
    W, H = A.wmm, A.hmm
    g = A.mask()
    g.rect(0, 0, W, H)
    if main:
        g.rect(11, H * 0.24, W - 22, H * 0.52, fill=0)
        g.text(W / 2, H * 0.60, 'MINT GUM', 'narrow', H * 0.20, track=0.5)
    else:
        g.rect(11, H * 0.2, W - 22, H * 0.6, fill=0)
    A.ink(g, GREEN)
    d = A.mask()
    if main:
        d.text(W / 2, H * 0.38, 'FROSTLINE', 'sansi', H * 0.34, maxw=W - 28, track=0.6)
        d.text(W - 13.5, H * 0.60, '5 STICKS', 'sansr', H * 0.13, 'rm')
    else:
        d.text(W / 2, H * 0.5, 'FROSTLINE MINT GUM', 'sansi', H * 0.42, maxw=W - 26)
    A.ink(d, (0.05, 0.25, 0.30))
    X, Y = A.grid()
    foil = ((X < 7.5) | (X > W - 7.5)).astype(np.float32)
    A.set(foil, (0.80, 0.80, 0.78), rough=0.30, metal=1.0)
    A.hgt += foil * 0.05 * np.sin((X + Y) * 3.0)
    return A


@paints('MintGum.top', 'MintGum.bottom', 'MintGum.front', 'MintGum.back', 'MintGum.left', 'MintGum.right')
def gum(key):
    part = key.split('.')[1]
    if part in ('left', 'right'):
        A = Art(key, paper=(0.80, 0.80, 0.78), rough=0.30, metal=1.0)
        X, Y = A.grid()
        A.hgt += 0.06 * np.sin((X - Y) * 3.0) + 0.15 * np.exp(-((X - A.wmm / 2) / 1.0) ** 2)
        return A
    A = gum_face(key, part == 'top')
    if part == 'top':
        A.sticker(A.wmm - 19, A.hmm * 0.5, None)
    return A


# ------------------------------------------------------------------ MOTOR
@paints('MotorOilCan.wrap')
def oil_wrap(key):
    A = Art(key, paper=(0.94, 0.92, 0.84), rough=0.44)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    r = A.mask()
    r.rect(0, 5, W, 13).rect(0, H - 24, W, 19)
    for sx in (-1, 1):                                   # chevronen bak merkenavnet
        r.poly([(cx + sx * 62, 31), (cx + sx * 52, 31), (cx + sx * 42, 46.5), (cx + sx * 52, 62), (cx + sx * 62, 62), (cx + sx * 52, 46.5)])
    r.ellipse(cx, 88, 20, 20, outline=255, width=2.2)
    r.text(cx, H - 14.5, 'HEAVY DUTY · HIGH DETERGENT', 'narrow', 5.2, fill=0, track=0.4, maxw=118)
    r.text(cx - 80, 11.5, 'ONE U.S. QUART', 'sans', 4.2, fill=0).text(cx + 80, 11.5, '946 ml', 'sans', 4.2, fill=0)
    A.ink(r, RED)
    k = A.mask()
    k.text(cx, 40, 'RIMROCK', 'gothic', 20, maxw=84, track=0.8)
    k.text(cx, 56.5, 'MOTOR OIL', 'narrow', 9.5, track=1.6)
    k.text(cx, 85.5, '10W-40', 'sans', 9.6, maxw=33).text(cx, 95, 'SAE', 'sans', 4.4)
    k.rect(0, 20.2, W, 0.9).rect(0, H - 26.6, W, 0.9)
    bx = 38
    k.text(bx + 30, 36, 'FOR GASOLINE ENGINES', 'sans', 3.3, maxw=62).greek(bx, 41, 60, 7, 2.6)
    k.text(bx + 30, 66, 'API SERVICE SF-CC', 'sans', 3.6, maxw=62).greek(bx, 71, 60, 6, 2.6)
    k.text(bx + 30, 95, 'RIMROCK REFINING CO. · ODESSA, TEXAS', 'sansr', 2.5, maxw=62)
    k.ellipse(W - 62, 52, 15, 15, outline=255, width=1.0).ellipse(W - 62, 52, 7, 7, outline=255, width=0.7)
    k.arc_text(W - 62, 52, 9.6, 'SERVICE SF', 'sans', 2.9, 90, track=0.3).arc_text(W - 62, 52, 12.7, 'ENERGY SAVING', 'sansr', 2.4, 270, track=0.3, inside=True)
    k.text(W - 62, 52, 'SAE', 'sans', 2.4).barcode(W - 80, 76, 36, 20)
    A.ink(k, BLACK)
    X, Y = A.grid()
    A.set(((Y < 4.3) | (Y > H - 3.6)).astype(np.float32), STEEL, rough=0.36, metal=1.0, h=0.6)
    A.hgt += 0.3 * ridge(Y, 2.2, 1.2, 1.0) + 0.3 * ridge(Y, H - 1.8, 1.2, 1.0)
    seam_shadow(A, 0.0, 1.0, 0.3)
    spiral = np.sin((X + Y * 0.9) * 2 * math.pi / 34.0)                    # komposittboksens spiralvikling
    A.hgt += 0.05 * (spiral > 0.97)
    # oljesøl: mørk renning fra toppfalsen der åpneren har stått på naboboksen, og fingermerker
    n = vnoise(A.H, A.W, 5 * A.k, A.nrng, 3)
    run = np.clip(1 - np.abs(X - (cx + 71)) / (2.2 + 2 * n), 0, 1) * np.clip(1 - (Y - 4) / (34 + 30 * n), 0, 1) * (Y > 4)
    A.set(run * 0.5, (0.33, 0.24, 0.10), rough=0.22)
    A.edge_scuff(0.3, 1.0, sides='b')
    return A


@paints('MotorOilCan.top', 'X_ChiliCan.top')
def tin_top(key):
    R = G.PATCH[key]['w'] * 500
    A, X, Y, rho, c = metal_end(key, STEEL, ((R - 2.6, 1.1, 0.9), (R * 0.80, 1.0, -0.35), (R * 0.55, 1.0, 0.3), (R * 0.30, 1.0, -0.25)))
    if key.startswith('MotorOil'):
        m = A.mask()
        m.arc_text(c, c, R * 0.64, 'OPEN WITH SPOUT', 'sans', 3.2, 90, track=0.7)
        A.hgt += m.np() * 0.2
        n = vnoise(A.H, A.W, 7 * A.k, A.nrng, 3)
        ring = np.clip(1 - np.abs(rho - R * 0.80) / 2.5, 0, 1)                           # olje samler seg i lokkets renne
        A.set(ring * np.clip((n - 0.35) * 2.5, 0, 1) * 0.5, (0.30, 0.22, 0.10), rough=0.18)
        A.dust(0.16)
    else:
        A.dust(0.15)
    A.sticker(c + 4, c - 3, PRICE.get(key.split('.')[0]) or 89)
    return A


@paints('SparkPlugBox.front', 'SparkPlugBox.back', 'SparkPlugBox.left', 'SparkPlugBox.right', 'SparkPlugBox.top', 'SparkPlugBox.bottom')
def plug(key):
    part = key.split('.')[1]
    A = Art(key, paper=(0.95, 0.93, 0.86), rough=0.6)
    W, H = A.wmm, A.hmm
    y, k, r = A.mask(), A.mask(), A.mask()
    if part in ('top', 'bottom'):
        y.fill()
        k.rect(0, 0, W, 8).text(W / 2, 4, 'AF-8C', 'sans', 4.6, fill=0)
        k.text(W / 2, 17, 'ARCFIRE', 'sansi', 5.4, maxw=W - 5).text(W / 2, 25, 'GAP .035', 'sansr', 3.2)
    else:
        y.fill()
        k.rect(0, 0, W, 17)
        k.text(W / 2, 6.2, 'AF-8C', 'sans', 6.4, fill=0, maxw=W - 5).text(W / 2, 13, 'RESISTOR', 'sansr', 3.0, fill=0)
        if part in ('front', 'back'):
            k.text(W / 2 + 1.5, 55, 'ARCFIRE', 'sansi', 15.5, angle=90, track=0.5)
            r.poly([(8.5, 21), (15, 21), (10.5, 46), (15.5, 46), (6.5, 86), (9.2, 55), (4.6, 55)])
            k.text(W / 2 + 12, 55, 'SPARK PLUG', 'narrow', 4.6, angle=90, track=0.6)
        else:
            k.greek(4, 23, W - 8, 9, 2.5).text(W / 2, 52, 'FITS MOST', 'sans', 3.0).text(W / 2, 56, 'U.S. V-8 AND', 'sans', 3.0).text(W / 2, 60, 'SIX CYL.', 'sans', 3.0)
            k.barcode(5, 68, W - 10, 13) if part == 'left' else k.greek(4, 68, W - 8, 7, 2.5)
    A.ink(y, YELLOW)
    A.ink(r, RED)
    A.ink(k, BLACK)
    A.fibre(0.02)
    A.edge_scuff(0.22, 0.6)
    if part == 'top':
        A.sticker(W / 2, 17, None)
    if part == 'front':
        A.sticker(W / 2 + 1, 80, PRICE['SparkPlugBox'], w=12.5, h=8)
    return A


def blister(A, x0, y0, bw, bh, depth_mm, paint_inside):
    """Plastbobla over varen: innholdet males først, så rand, glans og høyde."""
    X, Y = A.grid()
    inb = ((X > x0) & (X < x0 + bw) & (Y > y0) & (Y < y0 + bh)).astype(np.float32)
    paint_inside(A, X, Y, inb)
    e = np.minimum(np.minimum(X - x0, x0 + bw - X), np.minimum(Y - y0, y0 + bh - Y))
    rim = inb * np.clip(1 - e / 2.6, 0, 1)
    A.rgb += (rim * 0.35)[..., None] * (np.asarray((0.88, 0.90, 0.90), np.float32) - A.rgb)
    A.r = A.r * (1 - inb) + inb * 0.12
    A.m *= 1 - inb * 0.4
    hl = inb * np.clip(1 - np.abs((X - x0) - (Y - y0) * 0.5 - bw * 0.22) / 1.6, 0, 1) * 0.22            # skrå glansstripe i plasten
    A.rgb += hl[..., None] * (1 - A.rgb)
    fl = np.clip(1 - np.abs(e + 1.6) / 1.6, 0, 1) * (1 - inb)                                           # sveiseflensen rundt bobla
    A.r -= fl * 0.3
    A.hgt += fl * 0.15


@paints('LampFuseCard.front', 'LampFuseCard.back')
def fuse(key):
    front = key.endswith('front')
    A = Art(key, paper=(0.94, 0.92, 0.85) if front else (0.70, 0.66, 0.58), rough=0.55 if front else 0.8)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    o, k = A.mask(), A.mask()
    if front:
        o.rect(0, 0, W, 31).rect(0, H - 9, W, 9)
        o.text(cx, H - 4.5, 'FOR DASH, DOME AND TAIL LAMPS', 'narrow', 3.3, fill=0, maxw=W - 6)
        k.text(cx, 16.5, 'TRU-BLO', 'gothic', 11.5, maxw=W - 10, track=0.5)
        k.text(cx, 26, 'GLASS LAMP FUSES', 'narrow', 4.6, track=0.5)
        k.text(cx, 38, '20 AMP  ·  5 PACK', 'sans', 4.2)
        k.text(cx, 44, 'TYPE AGC · 1 1/4 IN', 'sansr', 3.0)
        k.ellipse(cx, 9, 2.6, 2.6)
        A.ink(o, ORANGE)
        A.ink(k, NAVY)
        Xh, Yh = A.grid()
        A.set((np.hypot(Xh - cx, Yh - 9) < 2.6).astype(np.float32), (0.05, 0.05, 0.05), rough=0.9)       # opphengshullet

        def inside(A, X, Y, inb):
            A.set(inb, (0.90, 0.89, 0.84))
            for i in range(5):
                yc = 54 + i * 6.2
                d = np.abs(Y - yc)
                body = inb * (d < 2.5) * (np.abs(X - cx) < 15.5)
                sh = np.sqrt(np.clip(1 - (d / 2.5) ** 2, 0, 1))
                cap = body * (np.abs(X - cx) > 10.5)
                A.set(body * (1 - cap), (0.80, 0.86, 0.86) , rough=0.1)
                A.rgb -= (body * (1 - cap) * (1 - sh) * 0.3)[..., None]
                wire = body * (1 - cap) * (np.abs(Y - yc - 0.5 * np.sin(X * 0.9)) < 0.28)
                A.set(wire, (0.35, 0.33, 0.30), metal=1.0)
                A.set(cap, (0.78, 0.76, 0.70), metal=1.0, rough=0.3)
                A.rgb -= (cap * (1 - sh) * 0.35)[..., None]
                A.hgt += body * sh * 1.2
        blister(A, cx - 25, 100 - 14 - 34, 50, 34, 9, inside)
    else:
        k.text(cx, 20, 'TRU-BLO', 'gothic', 7).text(cx, 27, 'REPLACEMENT GUIDE', 'sans', 3.0)
        for i in range(8):
            k.rect(8, 33 + i * 5.2, W - 16, 0.25)
            k.greek(9, 34.6 + i * 5.2, W - 30, 1, 2.0)
        k.rect(W - 22, 33, 0.25, 41.6).barcode(cx - 15, 80, 30, 11)
        k.ellipse(cx, 9, 2.6, 2.6)
        A.ink(k, (0.16, 0.16, 0.2))
        A.fibre(0.06, 0.8)
    A.edge_scuff(0.22, 0.6)
    if front:
        A.sticker(W - 10, 36.5, None)
    return A


@paints('HoseTape.wrap', 'HoseTape.in', 'HoseTape.top', 'HoseTape.bot')
def tape(key):
    part = key.split('.')[1]
    if part in ('wrap', 'in'):
        A = Art(key, paper=(0.075, 0.075, 0.08) if part == 'wrap' else (0.60, 0.48, 0.33), rough=0.5 if part == 'wrap' else 0.85)
        X, Y = A.grid()
        if part == 'wrap':
            n = vnoise(A.H, A.W, 3 * A.k, A.nrng, 2)
            A.hgt += 0.06 * np.sin(Y * 2 * math.pi / 0.9) * 0.3 + 0.1 * (n - 0.5)                 # stoffarmeringens vev
            A.rgb *= 1.0 + 0.5 * (np.sin(X * 2 * math.pi / 0.8) * np.sin(Y * 2 * math.pi / 0.8) > 0.55)[..., None]
            lap = np.clip(1 - np.abs(X - A.wmm * 0.62) / 0.5, 0, 1)                                   # tapens løse ende
            A.hgt += lap * 0.25
            A.rgb *= 1 - 0.3 * lap[..., None]
            A.r += (n - 0.5) * 0.2
            m = A.mask()
            for x0 in (40, 145, 250):
                m.text(x0, A.hmm / 2, 'PATCHRITE', 'sans', 5.5, track=1.0)
            A.set(m.np() * 0.5, (0.55, 0.50, 0.38))
        else:
            A.fibre(0.08, 0.9)
            m = A.mask()
            m.text(A.wmm / 2, A.hmm / 2, '1 IN x 12 FT', 'mono', 4.5)
            A.ink(m, (0.2, 0.2, 0.3))
        return A
    A = Art(key, paper=(0.07, 0.07, 0.075), rough=0.55)
    X, Y, rho, c = disc(A)
    A.hgt += 0.12 * np.sin(rho * 2 * math.pi / 0.42) * (rho > 19)                                   # viklingene
    A.rgb *= 1.0 + 0.5 * (np.sin(rho * 2 * math.pi / 0.42) > 0.5)[..., None]
    if part == 'top':
        lab = ((rho > 22) & (rho < 45.5)).astype(np.float32)
        A.set(lab, (0.97, 0.80, 0.14), rough=0.6, h=0.1)
        k = A.mask()
        k.ellipse(c, c, 45.5, outline=255, width=0.8).ellipse(c, c, 22.2, outline=255, width=0.8)
        k.arc_text(c, c, 36.5, 'PATCHRITE', 'gothic', 9.5, 90, track=1.6)
        k.arc_text(c, c, 30.2, 'COOLING HOSE TAPE', 'narrow', 5.0, 90, track=0.7)
        k.arc_text(c, c, 39.5, 'EMERGENCY REPAIR  ·  1 IN x 12 FT', 'sans', 3.6, 270, track=0.5, inside=True)
        k.arc_text(c, c, 30.5, 'HOLDS TO 250 F', 'sansr', 3.2, 270, track=0.5, inside=True)
        A.ink(k, BLACK, off=(0, 0))
        rr = A.mask()
        rr.ellipse(c, c, 26.6, outline=255, width=0.9).ellipse(c, c, 43.2, outline=255, width=0.6)
        A.ink(rr, RED)
        A.edge_scuff(0.0)
        A.sticker(c + 31, c + 8, None)
        n = vnoise(A.H, A.W, 6 * A.k, A.nrng, 3)
        A.set(lab * np.clip((n - 0.6) * 3, 0, 1) * 0.5, (0.55, 0.45, 0.2), rough=0.8)             # fingermerker fra verkstedhender
        A.sticker(c - 28, c + 14, PRICE['HoseTape'], angle=-14)
    A.set((rho < 19).astype(np.float32), (0.10, 0.09, 0.08), rough=0.9)
    return A


@paints('BulbBox.front', 'BulbBox.back', 'BulbBox.left', 'BulbBox.right', 'BulbBox.top', 'BulbBox.bottom')
def bulb(key):
    part = key.split('.')[1]
    A = Art(key, paper=(0.95, 0.94, 0.88), rough=0.55)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    n, y = A.mask(), A.mask()
    n.fill()
    if part == 'front':
        y.poly([(cx - 3, 33), (cx + 3, 33), (W + 4, 72), (-4, 72)])                      # lyskjeglen
        n.poly([(cx - 3, 33), (cx + 3, 33), (W + 4, 72), (-4, 72)], fill=0)
        n.text(cx, 9.5, 'NITEBEAM', 'gothic', 8.2, fill=0, maxw=W - 6)
        n.text(cx, 17.5, 'FLASHLIGHT BULBS', 'narrow', 4.0, fill=0, maxw=W - 6)
        n.rect(5, 21.5, W - 10, 0.5, fill=0)
        n.ellipse(cx, 29, 3.6, 4.4, fill=0).rect(cx - 2.2, 31.5, 4.4, 4.2)
        n.text(cx, 52, '2 BULBS', 'sans', 6.2).text(cx, 59, 'PR2 · 2.4 V', 'sans', 4.0).text(cx, 64.5, 'FOR 2-CELL LIGHTS', 'sansr', 2.9)
    elif part == 'back':
        n.rect(4, 5, W - 8, H - 10, fill=0, r=1.5)
        n.text(cx, 11, 'NITEBEAM', 'gothic', 5.4).greek(8, 17, W - 16, 8, 2.4).barcode(cx - 15, 42, 30, 13)
        n.text(cx, 64, 'NITEBEAM LAMP WORKS', 'sansr', 2.3, maxw=W - 12)
    elif part in ('left', 'right'):
        n.text(cx, H / 2, 'NITEBEAM  PR2', 'gothic', 6.5, fill=0, angle=90, track=0.4)
    else:
        n.text(cx, H / 2, 'PR2 · 2 BULBS', 'sans', 5.4, fill=0, maxw=W - 8)
    A.ink(y, YELLOW)
    A.ink(n, NAVY)
    A.fibre(0.02)
    A.edge_scuff(0.22, 0.6)
    if part == 'top':
        A.sticker(cx + 10, H / 2 + 2, None)
    if part == 'front':
        A.sticker(W - 10, 41.5, PRICE['BulbBox'], w=12, h=7.6)
    return A


# ------------------------------------------------------------------ COOLER
def can_wrap(key, field, ink2, ink3, art_fn):
    A = Art(key, paper=(0.93, 0.93, 0.91), rough=0.3, metal=0.0)
    W, H = A.wmm, A.hmm
    art_fn(A, W, H, W / 2)
    X, Y = A.grid()
    bare = ((Y < 13.2) | (Y > H - 8.2)).astype(np.float32)
    A.set(bare, ALU, rough=0.28, metal=1.0)
    A.rgb *= (1.0 - 0.10 * ((Y < 13.2) * np.clip((13.2 - Y) / 13.2, 0, 1)))[..., None]
    A.m = np.maximum(A.m, 0.35 * (1 - bare))                           # trykt aluminium beholder litt metallglans
    seam_shadow(A, 0.0, 0.5, 0.1)
    A.edge_scuff(0.25, 0.8, color=ALU, sides='')
    # ringmerker: boksene gnis mot hverandre i brettet, lyse ringer øverst og nederst på veggen
    for yy in (15.5, H - 10.5):
        n = vnoise(A.H, A.W, 4 * A.k, A.nrng, 2)
        A.set(np.clip(1 - np.abs(Y - yy) / 0.7, 0, 1) * np.clip((n - 0.35) * 2.2, 0, 1) * 0.55, ALU, rough=0.45, metal=1.0)
    return A


@paints('OrangeSodaCan.wrap')
def orange_can(key):
    def art(A, W, H, cx):
        o = A.mask()
        o.rect(0, 0, W, H)
        for i in range(-2, 9):                                           # sanddynene: hvite bølger
            pts = [(x, 78 + 9 * math.sin((x + i * 31) / 17.0) + i * 0 + (i % 3) * 7.5) for x in range(-2, int(W) + 6, 3)]
            if i in (0, 1, 2):
                o.line(pts, 2.4 - 0.5 * i, fill=0)
        o.ellipse(cx, 50, 30, 30, fill=0)
        A.ink(o, ORANGE)
        n = A.mask()
        n.ellipse(cx, 50, 27.5, 27.5)
        n.text(cx, 46, 'DUNE', 'gothic', 21, fill=0, maxw=47, track=1.0)
        n.text(cx, 61, 'ORANGE SODA', 'narrow', 5.4, fill=0, track=0.6)
        n.text(cx, 104, '12 FL OZ (355 ml)', 'sans', 3.2)
        n.text(cx - 76, 30, 'INGREDIENTS', 'sans', 2.6).greek(cx - 98, 34, 44, 8, 2.3)
        n.text(cx - 76, 60, 'DUNE BOTTLING CO.', 'sans', 2.5).text(cx - 76, 64, 'LAS CRUCES, N.M.', 'sansr', 2.3)
        n.barcode(cx + 58, 34, 34, 20)
        n.text(cx + 75, 70, 'PLEASE RECYCLE', 'sans', 2.5).text(cx + 75, 74, 'ALUMINUM', 'sansr', 2.3)
        A.ink(n, NAVY)
        y = A.mask()
        y.ellipse(cx, 50, 30.5, 30.5, outline=255, width=1.2)
        A.ink(y, (0.99, 0.86, 0.25), mul=False)
    return can_wrap(key, None, None, None, art)


@paints('ColaCan.wrap')
def cola_can(key):
    def art(A, W, H, cx):
        m = A.mask()
        m.rect(0, 0, W, H)
        for i in range(24):
            m.rect(i * W / 24 + 2.0, 13, 0.7, H - 21, fill=0)             # nålestriper
        m.rect(cx - 44, 26, 88, 62, fill=255, r=4)
        m.rect(cx - 104, 26, 50, 62, r=3).rect(cx + 54, 26, 50, 62, r=3)
        m.rect(0, 19.5, W, 1.2, fill=0).rect(0, 96, W, 1.2, fill=0)
        m.text(cx, 49, 'Arroyo', 'script', 36, fill=0, maxw=78)
        m.text(cx, 72, 'COLA', 'book', 17, fill=0, track=3.0)
        m.text(cx, 104.5, '12 FL OZ (355 ml)', 'sans', 3.2, fill=0)
        m.text(cx - 79, 32, 'INGREDIENTS', 'sans', 2.6, fill=0).greek(cx - 99, 36, 40, 9, 2.3, fill=0)
        m.text(cx - 79, 62, 'ARROYO BEVERAGE CO.', 'sans', 2.3, fill=0, maxw=42).text(cx - 79, 66, 'EL PASO, TEXAS', 'sansr', 2.2, fill=0)
        m.rect(cx + 59, 31, 40, 30, fill=0, r=1)
        A.ink(m, MAROON)
        k = A.mask()
        k.barcode(cx + 62, 34, 34, 19)
        k.text(cx + 79, 70, 'PLEASE RECYCLE', 'sans', 2.5, fill=255)
        A.ink(k, (0.2, 0.05, 0.06))
        g = A.mask()
        g.rect(cx - 40, 58.8, 80, 0.8).rect(cx - 26, 84, 52, 0.8)
        A.ink(g, GOLD, mul=False)
    return can_wrap(key, None, None, None, art)


@paints('X_LemonLimeCan.wrap')
def lime_can(key):
    def art(A, W, H, cx):
        g = A.mask()
        g.rect(0, 0, W, H)
        g.burst(cx, 52, 26, 37, 16, fill=0)
        for i in range(9):
            g.poly([(i * 26 - 20, 96), (i * 26 - 7, 96), (i * 26 + 5, 110), (i * 26 - 8, 110)], fill=0)
        A.ink(g, GREEN)
        y = A.mask()
        y.burst(cx, 52, 24.5, 35, 16).ellipse(cx, 52, 21, 21, fill=0)
        y.text(cx - 76, 78, 'CRISP · CLEAN', 'sans', 3.0, fill=255)
        A.ink(y, (0.98, 0.90, 0.25), mul=False)
        d = A.mask()
        d.text(cx, 47, 'LIMELITE', 'sansi', 13, maxw=40).text(cx, 58.5, 'LEMON-LIME SODA', 'narrow', 4.0, maxw=38)
        d.text(cx, 104, '12 FL OZ (355 ml)', 'sans', 3.2, fill=255)
        d.text(cx - 76, 30, 'INGREDIENTS', 'sans', 2.6).greek(cx - 98, 34, 44, 8, 2.3)
        d.barcode(cx + 58, 36, 34, 20)
        A.ink(d, (0.03, 0.20, 0.12))
    A = can_wrap(key, None, None, None, art)
    return A


@paints('can.top', 'can.bot')
def can_end(key):
    top = key.endswith('top')
    A, X, Y, rho, c = metal_end(key, ALU, ((28.0, 0.9, 0.8), (24.5, 0.9, -0.6)) if top else ((24.0, 1.2, 0.9), (15.0, 6.0, -1.2)), rough=0.26)
    if top:
        # ståfliken fra 1975 og åpningens pregelinje
        tab = (np.abs(X - c) < 5.2) * (np.abs(Y - (c - 3.5)) < 9.5) * 1.0
        tab = np.maximum(tab, (np.hypot(X - c, Y - (c - 12)) < 5.2) * 1.0)
        hole = (np.hypot(X - c, Y - (c - 10.5)) < 2.6) * 1.0
        A.hgt += tab * 0.6 - hole * 0.6
        A.rgb *= (1 - 0.12 * tab + 0.14 * hole * 0 - 0.25 * hole)[..., None]
        sc = np.abs(np.hypot((X - c) / 8.2, (Y - (c + 9.5)) / 10.5) - 1) < 0.06
        A.hgt -= sc * 0.25
        A.rgb *= (1 - 0.18 * sc)[..., None]
        A.hgt += (np.hypot(X - c, Y - (c + 3.6)) < 2.0) * 0.5                             # naglen
        A.dust(0.08)
    return A


@paints('OrangeSodaBottle.wrap')
def bottle_wrap(key):
    liquid, glass = (0.90, 0.40, 0.035), (0.60, 0.50, 0.33)
    A = Art(key, paper=liquid, rough=0.07)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    X, Y = A.grid()
    Z = H - Y                                                # høyde over bunnen i mm
    A.set((Z > 206).astype(np.float32), glass)               # over væskenivået: tomt glass
    A.set(np.clip(1 - np.abs(Z - 206) / 0.8, 0, 1) * 0.6, (0.98, 0.72, 0.40))        # menisken
    A.rgb *= (1 - 0.35 * np.clip(1 - Z / 9.0, 0, 1))[..., None]                       # tykk glassbunn
    A.rgb *= (0.90 + 0.10 * np.clip((Z - 118) / 60, 0, 1) * (Z < 206))[..., None]
    w = A.mask()                                             # brent keramisk trykk (ACL), hvitt
    pts_top = [(x, H - 96 - 5 * math.sin((x - cx) / 15.5)) for x in range(int(cx) - 46, int(cx) + 47, 2)]
    pts_bot = [(x, H - 52 - 5 * math.sin((x - cx) / 15.5 + 0.9)) for x in range(int(cx) + 46, int(cx) - 47, -2)]
    w.poly(pts_top + pts_bot)
    w.text(cx, H - 76, 'DUNE', 'gothic', 26, fill=0, maxw=62, track=1.2)
    w.text(cx, H - 42, 'ORANGE SODA', 'narrow', 6.4, track=0.9)
    w.rect(cx - 24, H - 37.6, 48, 0.6)
    w.text(cx, H - 33.5, '10 FL OZ', 'sans', 3.6)
    bx = cx + W / 2 - 8
    for x_ in (bx - W, bx):
        w.text(x_, H - 96, 'RETURN FOR DEPOSIT', 'sans', 3.2, maxw=52)
        w.greek(x_ - 24, H - 90, 48, 7, 2.6)
        w.text(x_, H - 66, 'DUNE BOTTLING CO.', 'sans', 2.8).text(x_, H - 61.5, 'LAS CRUCES, N.M.', 'sansr', 2.5)
        w.text(x_, H - 50, 'NO REFILL WITHOUT WASH', 'sansr', 2.3, maxw=50)
    m = A.ink(w, (0.95, 0.95, 0.92), mul=False, rough=0.45, h=0.03)
    A.hgt += 0.5 * np.clip(np.sin(X * 2 * math.pi / (W / 20)), -1, 1) * ((Z > 124) & (Z < 176))         # riller i skulderen
    A.hgt += 0.25 * (np.sin(X * 2 * math.pi / 2.3) * np.sin(Z * 2 * math.pi / 2.3) > 0.4) * (Z < 5.5)   # knottene nederst
    # returflaskens slitering: der flaskene gnis mot hverandre i kassa (skulderens bredeste punkt og foten)
    for z0, wd, amt in ((113.0, 3.6, 0.55), (5.0, 2.6, 0.45)):
        n = vnoise(A.H, A.W, 3 * A.k, A.nrng, 3)
        ring = np.clip(1 - np.abs(Z - z0) / wd, 0, 1) * np.clip((n - 0.25) * 1.8, 0, 1) * amt
        A.set(ring, (0.86, 0.82, 0.76), rough=0.55)
    cap = (Z > 221.2).astype(np.float32)
    A.set(cap, ORANGE, rough=0.4, metal=0.0)
    A.hgt += cap * 0.6 * np.sin(X * 2 * math.pi / (W / 21)) * (Z < 230.5)                    # kronekorkens 21 tagger
    A.set(cap * (Z < 222.6), (0.55, 0.52, 0.46), metal=1.0, rough=0.4)
    nk = A.mask()
    nk.rect(0, H - 216, W, 6.0)
    A.set(nk.np() * 0.0, glass)
    return A


@paints('OrangeSodaBottle.top', 'OrangeSodaBottle.bot')
def bottle_end(key):
    if key.endswith('bot'):
        A = Art(key, paper=(0.55, 0.30, 0.06), rough=0.2)
        X, Y, rho, c = disc(A)
        A.hgt += ridge(rho, 22, 3, 0.8)
        return A
    A = Art(key, paper=ORANGE, rough=0.4)
    X, Y, rho, c = disc(A)
    w = A.mask()
    w.ellipse(c, c, 10.2, outline=255, width=0.5).text(c, c - 0.4, 'DUNE', 'gothic', 6.2, track=0.3)
    A.ink(w, (0.96, 0.95, 0.9), mul=False)
    A.hgt += ridge(rho, 12.4, 1.0, 0.5)
    n = vnoise(A.H, A.W, 2.5 * A.k, A.nrng, 2)
    A.set(np.clip((n - 0.66) * 5, 0, 1) * (rho > 9) * 0.8, (0.50, 0.30, 0.16), rough=0.7)      # rustprikker i korkens kant
    return A


# ------------------------------------------------------------------ TRAVEL
@paints('RoadAtlas.front', 'RoadAtlas.back', 'RoadAtlas.left', 'RoadAtlas.right', 'RoadAtlas.top', 'RoadAtlas.bottom')
def atlas(key):
    part = key.split('.')[1]
    W0, H0 = G.PATCH[key]['w'] * 1000, G.PATCH[key]['h'] * 1000
    if part in ('right', 'top', 'bottom'):                                # bokblokken: papirkanter
        A = Art(key, paper=(0.90, 0.87, 0.78), rough=0.85)
        X, Y = A.grid()
        t = X if part == 'right' else Y
        A.rgb *= (0.93 + 0.07 * np.sin(t * 2 * math.pi / 0.33))[..., None]
        cov = ((t < 0.5) | (t > (W0 if part == 'right' else H0) - 0.5)).astype(np.float32)
        A.set(cov, (0.15, 0.35, 0.60))
        return A
    A = Art(key, paper=(0.95, 0.93, 0.86), rough=0.4)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    b, y, r = A.mask(), A.mask(), A.mask()
    if part == 'left':                                                    # ryggen
        b.fill()
        b.text(W / 2, H / 2 - 20, 'ROAD ATLAS · U.S. · CANADA · MEXICO', 'gothic', 6.0, fill=0, angle=-90, track=0.5, maxw=140)
        b.text(W / 2, H - 20, '1986', 'sans', 5.0, fill=0, angle=-90)
        A.ink(b, BLUE)
        A.edge_scuff(0.5, 0.8, sides='tb')
        return A
    if part == 'front':
        b.rect(0, 0, W, 128)
        b.text(cx, 30, 'ROAD', 'narrow', 44, fill=0, maxw=150, track=3.0)
        b.text(cx, 66, 'ATLAS', 'narrow', 44, fill=0, maxw=150, track=3.0)
        b.rect(10, 88, W - 20, 0.8, fill=0)
        b.text(cx, 95, 'UNITED STATES · CANADA · MEXICO', 'gothic', 5.4, fill=0, maxw=148)
        b.rect(10, 101.5, W - 20, 0.8, fill=0)
        b.text(cx, 113, 'WITH MILEAGE CHART AND 110 CITY MAPS', 'sans', 4.0, fill=0, maxw=146)
        A.ink(b, BLUE)
        y.rect(0, 128, W, H - 128)
        A.ink(y, YELLOW)
        k = A.mask()
        k.poly([(cx - 6, 128), (cx + 6, 128), (cx + 58, H), (cx - 58, H)])                    # veien mot horisonten
        for i in range(7):
            t0, t1 = i / 7.0 + 0.03, i / 7.0 + 0.10
            k.poly([(cx - 0.4 - 2.2 * t0, 128 + (H - 128) * t0), (cx + 0.4 + 2.2 * t0, 128 + (H - 128) * t0),
                    (cx + 0.4 + 2.2 * t1, 128 + (H - 128) * t1), (cx - 0.4 - 2.2 * t1, 128 + (H - 128) * t1)], fill=0)
        k.poly([(0, 128), (30, 119), (52, 119), (64, 128)]).poly([(98, 128), (118, 114), (150, 114), (170, 126), (170, 128)])     # mesaene
        k.text(31, 214, 'TRAILHEAD', 'gothic', 6.2, maxw=44).text(31, 220.5, 'MAP CO.', 'gothic', 4.6)
        A.ink(k, BLACK)
        r.burst(W - 30, 158, 15, 20, 14)
        r.text(W - 30, 155, '1986', 'sans', 9.5, fill=0).text(W - 30, 163, 'EDITION', 'sans', 3.6, fill=0)
        A.ink(r, RED)
        A.sticker(W - 22, 205, PRICE['RoadAtlas'], w=15, h=9)
    else:
        b.rect(0, 0, W, 16).rect(0, H - 34, W, 34)
        b.text(cx, 8, 'TRAILHEAD MAP CO. ROAD ATLAS', 'gothic', 5.4, fill=0, maxw=150)
        b.text(46, H - 20, 'INTERSTATE, U.S. AND STATE HIGHWAYS', 'sans', 3.4, fill=0, maxw=80).text(46, H - 14, 'PRINTED IN U.S.A.', 'sansr', 3.0, fill=0)
        b.rect(W - 62, H - 30, 50, 26, fill=0, r=1)
        A.ink(b, BLUE)
        k = A.mask()
        rng = A.rng
        for i in range(14):                                                # kartutsnittet: veier og rutenett
            x0, y0 = rng.uniform(8, W - 8), 22
            pts = [(x0, y0)]
            while pts[-1][1] < H - 40:
                pts.append((min(max(pts[-1][0] + rng.uniform(-16, 16), 6), W - 6), pts[-1][1] + rng.uniform(10, 26)))
            k.line(pts, 0.35 if i % 3 else 0.8)
        for i in range(1, 6):
            k.rect(6, 20 + i * 28, W - 12, 0.15)
            k.rect(6 + i * 26.5, 20, 0.15, H - 58)
        k.rect(6, 20, W - 12, H - 58, outline=255, width=0.5)
        k.barcode(W - 56, H - 27, 38, 14)
        A.ink(k, (0.25, 0.22, 0.2))
        r.line([(20, 30), (48, 70), (60, 120), (110, 150), (150, 186)], 1.1)
        for (px, py) in ((48, 70), (110, 150), (60, 120)):
            r.ellipse(px, py, 1.8, 1.8)
        A.ink(r, RED)
    A.edge_scuff(0.22, 0.6)
    # hjørnene er bøyd av kunder som blar: lysere, ruere hjørner
    X, Y = A.grid()
    cr = np.minimum(np.minimum(np.hypot(X, Y), np.hypot(W - X, Y)), np.minimum(np.hypot(X, H - Y), np.hypot(W - X, H - Y)))
    A.set(np.clip(1 - cr / 7.0, 0, 1) * 0.5, (0.9, 0.88, 0.82), rough=0.8)
    return A


def postcard(A, design):
    W, H = A.wmm, A.hmm
    X, Y = A.grid()
    if design == 0:                                                      # mesa i solnedgang
        t = np.clip(Y / 95.0, 0, 1)[..., None]
        sky = (1 - t) * np.asarray((0.16, 0.36, 0.55), np.float32) + t * np.asarray((0.98, 0.62, 0.25), np.float32)
        A.rgb[:] = sky
        s = A.mask()
        s.ellipse(W * 0.66, 78, 13, 13)
        A.ink(s, (1.0, 0.90, 0.55), mul=False, off=(0, 0))
        m = A.mask()
        m.poly([(0, 95), (0, 72), (16, 66), (34, 66), (42, 76), (50, 95)]).poly([(54, 95), (62, 80), (78, 78), (86, 86), (W, 84), (W, 95)])
        m.rect(0, 94, W, H - 94)
        A.ink(m, (0.42, 0.18, 0.12), mul=False)
        d = A.mask()
        d.rect(0, 104, W, H - 104)
        for cxx, cyy, hh in ((22, 122, 20), (72, 130, 15)):                # saguaro-liknende kaktus (yucca-stolper)
            d.rect(cxx - 1.4, cyy - hh, 2.8, hh, r=1.3).rect(cxx - 6, cyy - hh * 0.6, 4.6, 2.2).rect(cxx - 6, cyy - hh * 0.85, 2.2, hh * 0.3, r=1)
            d.rect(cxx + 1.4, cyy - hh * 0.45, 4.6, 2.2).rect(cxx + 3.8, cyy - hh * 0.72, 2.2, hh * 0.3, r=1)
        A.ink(d, (0.20, 0.10, 0.10), mul=False)
        w = A.mask()
        w.text(W / 2, 27, 'Greetings from', 'script', 15, maxw=80)
        w.text(W / 2, 44, 'NEW MEXICO', 'book', 12.5, maxw=88, track=0.8)
        A.ink(w, (0.99, 0.95, 0.80), mul=False)
        w2 = A.mask()
        w2.text(W / 2, H - 9, 'LAND OF ENCHANTMENT', 'gothic', 4.2, track=1.2)
        A.ink(w2, (0.98, 0.75, 0.35), mul=False)
    else:                                                                # motellskilt om natta
        A.rgb[:] = (0.07, 0.08, 0.20)
        t = np.clip((Y - 90) / 58.0, 0, 1)[..., None]
        A.rgb += t * (np.asarray((0.50, 0.20, 0.25), np.float32) - A.rgb)
        st = (vnoise(A.H, A.W, 0.5 * A.k, A.nrng, 1) > 0.80) * (Y < 100)
        A.rgb += st[..., None] * 0.7
        g = A.mask()
        g.rect(0, 128, W, 20)
        g.rect(31, 70, 2.5, 60)
        A.ink(g, (0.03, 0.03, 0.05), mul=False)
        n = A.mask()
        n.rect(14, 26, 60, 26, r=3, outline=255, width=1.0)
        n.text(44, 39, 'MOTEL', 'gothic', 13, maxw=52, track=1.4)
        n.poly([(70, 62), (84, 62), (84, 58), (94, 65), (84, 72), (84, 68), (70, 68)])
        A.ink(n, (1.0, 0.35, 0.45), mul=False)
        A.ink(n, (1.0, 0.45, 0.5), mul=False, alpha=0.35, blur=1.6, off=(0, 0))
        v = A.mask()
        v.rect(18, 56, 46, 9, r=2, outline=255, width=0.7).text(41, 60.5, 'VACANCY', 'narrow', 6.2, track=0.9)
        v.text(W / 2, 139, 'NIGHT ON THE OLD HIGHWAY', 'gothic', 3.9, track=0.8)
        A.ink(v, (0.55, 0.95, 0.90), mul=False)
    bd = (np.minimum(np.minimum(X, W - X), np.minimum(Y, H - Y)) < 3.4).astype(np.float32)             # hvit postkortkant
    A.set(bd, (0.95, 0.94, 0.88))
    A.r[:] = 0.3
    A.r += bd * 0.2


@paints('PostcardStack.top', 'PostcardStack.loose.top', 'PostcardStack.bottom', 'PostcardStack.front', 'PostcardStack.back', 'PostcardStack.left', 'PostcardStack.right',
        'PostcardStack.loose.e1', 'PostcardStack.loose.e2', 'PostcardStack.loose.e3', 'PostcardStack.loose.e4')
def postcards(key):
    part = key.split('.', 1)[1]
    if part == 'loose.top':
        A = Art(key, rough=0.3)
        postcard(A, 0)
        A.sticker(A.wmm - 16, A.hmm - 22, PRICE['PostcardStack'])
        return A
    if part == 'top':
        A = Art(key, rough=0.3)
        postcard(A, 1)
        return A
    if part == 'bottom':
        A = Art(key, paper=(0.93, 0.91, 0.84), rough=0.8)
        k = A.mask()
        k.rect(A.wmm / 2 - 0.15, 12, 0.3, A.hmm - 24).rect(A.wmm - 22, 10, 14, 17, outline=255, width=0.3)
        k.text(8, A.hmm - 8, 'SUNBELT VIEWS · POST CARD', 'sansr', 2.6, 'lm')
        A.ink(k, (0.3, 0.3, 0.35))
        return A
    A = Art(key, paper=(0.92, 0.90, 0.83), rough=0.85)
    X, Y = A.grid()
    if 'loose' not in part:
        A.rgb *= (0.86 + 0.14 * (np.sin(Y * 2 * math.pi / 0.31) > -0.2))[..., None]              # kortkantene i bunken
        n = vnoise(A.H, A.W, 6 * A.k, A.nrng, 2)
        A.rgb *= (0.93 + 0.1 * n)[..., None]
        A.hgt += 0.05 * np.sin(Y * 2 * math.pi / 0.31)
    return A


@paints('WorkGloves.top', 'WorkGloves.bottom', 'WorkGloves.side')
def gloves(key):
    part = key.split('.')[1]
    tan = (0.80, 0.62, 0.30)
    A = Art(key, paper=tan, rough=0.9)
    W, H = A.wmm, A.hmm
    X, Y = A.grid()
    n = vnoise(A.H, A.W, 7 * A.k, A.nrng, 4)
    nf = vnoise(A.H, A.W, 0.6 * A.k, A.nrng, 1)
    A.rgb *= (0.84 + 0.26 * n + 0.08 * (nf - 0.5))[..., None]                               # semsket spaltlær
    A.hgt += (n - 0.5) * 0.8 + (nf - 0.5) * 0.08

    def cuff(m):
        st = np.sin(X * 2 * math.pi / 9.0)
        col = np.where((st > 0.35)[..., None], np.asarray((0.16, 0.24, 0.50), np.float32), np.asarray((0.90, 0.88, 0.80), np.float32))
        col = np.where((np.abs(st + 0.6) < 0.12)[..., None], np.asarray((0.72, 0.15, 0.12), np.float32), col)
        A.rgb += m[..., None] * (col - A.rgb)
        A.hgt += m * (0.10 * np.sin(X * 2 * math.pi / 0.8) * np.sin(Y * 2 * math.pi / 0.8) + 0.25)                 # lerretsvev
        A.r += m * (0.85 - A.r)

    if part == 'side':
        per_cuff = ((X < 142) | (X > W - 62)).astype(np.float32)
        cuff(per_cuff)
        seam = np.clip(1 - np.abs(Y - H / 2) / 0.9, 0, 1)
        A.rgb *= (1 - 0.55 * seam)[..., None]
        A.hgt -= seam * 1.2
        st = (np.abs(Y - H * 0.27) < 0.25) * (np.sin(X * 2 * math.pi / 3.2) > 0) * (1 - per_cuff)
        A.set(st * 0.8, (0.92, 0.88, 0.75))
        return A
    cy = H - 62.0                                                # mansjetten er de nederste 62 mm
    cm = (Y > cy).astype(np.float32)
    cuff(cm)
    seam = np.clip(1 - np.abs(Y - cy) / 0.8, 0, 1)
    A.rgb *= (1 - 0.4 * seam)[..., None]
    A.hgt -= seam * 0.7
    # fingrene: tre furer fra tuppen og ned til knokene, og tommelsømmen
    for fx, y1 in ((W * 0.36, 96), (W * 0.55, 100), (W * 0.75, 92)):
        g = np.clip(1 - np.abs(X - fx - 3.0 * np.sin(Y / 40.0)) / 1.1, 0, 1) * (Y < y1) * np.clip((y1 - Y) / 12.0, 0, 1)
        A.rgb *= (1 - 0.6 * g)[..., None]
        A.hgt -= g * 2.2
    th = np.clip(1 - np.abs(np.hypot((X - W * 0.0) / 24.0, (Y - 120) / 44.0) - 1) / 0.04, 0, 1) * (X > 4) * (Y > 78) * (Y < cy)
    A.rgb *= (1 - 0.45 * th)[..., None]
    A.hgt -= th * 0.9
    for sx in (W * 0.36 + 4, W * 0.55 + 4):                      # stikninger langs fingrene
        st = (np.abs(X - sx) < 0.22) * (np.sin(Y * 2 * math.pi / 3.0) > 0) * (Y > 100) * (Y < cy - 6)
        A.set(st * 0.7, (0.93, 0.90, 0.78))
    if part == 'top':
        # banderolen: papirremse rundt begge hanskene, stiftet
        by, bh = 108.0, 46.0
        band = ((Y > by) & (Y < by + bh)).astype(np.float32)
        A.set(band, (0.94, 0.92, 0.84), rough=0.6)
        A.hgt = A.hgt * (1 - band) + band * 1.3
        r, k = A.mask(), A.mask()
        r.rect(0, by + 2, W, 15).text(W / 2, by + 9.6, 'TOUGHPALM', 'gothic', 10.5, fill=0, maxw=W - 22, track=0.6)
        r.rect(0, by + bh - 4, W, 2)
        A.ink(r, RED)
        k.text(W / 2, by + 23, 'LEATHER PALM', 'narrow', 6.4, track=0.8).text(W / 2, by + 30, 'WORK GLOVES', 'narrow', 6.4, track=0.8)
        k.text(W / 2 - 13, by + 38, 'SIZE LARGE · ONE PAIR', 'sans', 3.6, maxw=58)
        A.ink(k, BLACK)
        stp = ((np.abs(X - 9.0) < 3.2) & (np.abs(Y - (by + bh / 2)) < 0.4)).astype(np.float32)
        A.set(stp, (0.78, 0.78, 0.75), rough=0.3, metal=1.0, h=0.3)
        sh = np.clip(1 - np.minimum(np.abs(Y - by), np.abs(Y - by - bh)) / 2.0, 0, 1) * (1 - band)
        A.rgb *= (1 - 0.35 * sh)[..., None]
        A.sticker(W - 17, by + bh - 9.0, PRICE['WorkGloves'], w=14, h=8.6)
    return A


# ------------------------------------------------------------------ GROCERY
@paints('ChileCrackers.front', 'ChileCrackers.back', 'ChileCrackers.left', 'ChileCrackers.right', 'ChileCrackers.top', 'ChileCrackers.bottom')
def crackers(key):
    part = key.split('.')[1]
    A = Art(key, paper=(0.96, 0.93, 0.83), rough=0.55)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    r, y, k = A.mask(), A.mask(), A.mask()
    if part in ('front', 'back'):
        r.rect(0, 0, W, H)
        r.ellipse(cx, 98, 41, 37, fill=0)
        y.rays(cx, 98, 41, 20, duty=0.5).ellipse(cx, 98, 41, 37, outline=255, width=1.6)
        y.rect(0, 53, W, 1.2).rect(0, 6, W, 1.2)
        if part == 'front':
            k.text(cx, 24, 'LOBO', 'book', 27, maxw=88, track=2.2)
            r.text(cx, 44, 'CHILE CRACKERS', 'narrow', 8.8, fill=0, track=0.9, maxw=94)
            for (px, py, a) in ((cx - 15, 90, -12), (cx + 12, 86, 9), (cx - 2, 108, 4)):           # kjeksene
                c_, s_ = math.cos(math.radians(a)), math.sin(math.radians(a))
                sq = [(-11, -11), (11, -11), (11, 11), (-11, 11)]
                k.poly([(px + u * c_ - v * s_, py + u * s_ + v * c_) for u, v in sq])
                y.poly([(px + (u * c_ - v * s_) * 0.9, py + (u * s_ + v * c_) * 0.9) for u, v in sq])
                k.poly([(px + (u * c_ - v * s_) * 0.9, py + (u * s_ + v * c_) * 0.9) for u, v in sq], fill=0)
                for hx in (-5, 0, 5):
                    for hy in (-5, 0, 5):
                        k.ellipse(px + hx * c_ - hy * s_, py + hx * s_ + hy * c_, 0.7, 0.7)
            pep = [(cx + 20, 106), (cx + 31, 102), (cx + 36, 110), (cx + 30, 122), (cx + 17, 130), (cx + 21, 119), (cx + 18, 110)]          # chilien
            k.poly(pep)
            r.poly([(p[0] * 0.94 + (cx + 26) * 0.06, p[1] * 0.94 + 114 * 0.06) for p in pep])
            k.poly([(p[0] * 0.94 + (cx + 26) * 0.06, p[1] * 0.94 + 114 * 0.06) for p in pep], fill=0)
            k.rect(cx + 21, 99, 2.2, 6)
            r.text(cx, 141.5, 'NET WT 7 OZ (198g)', 'sans', 3.6, fill=0)
            k.text(18, 67, 'HOT!', 'sansi', 7.5, angle=18)
        else:
            k.text(cx, 20, 'LOBO', 'book', 15, track=1.5)
            r.text(cx, 34, 'CHILE CRACKERS', 'narrow', 6.5, fill=0, track=0.6)
            k.text(cx, 72, 'BAKED WITH', 'sans', 4.4).text(cx, 78, 'NEW MEXICO RED CHILE', 'sans', 4.4, maxw=64)
            k.greek(cx - 28, 86, 56, 7, 2.6).barcode(cx - 19, 108, 38, 15)
            r.text(cx, 141.5, 'LOBO BAKING CO. · ALBUQUERQUE, N.M.', 'sansr', 2.9, fill=0, maxw=96)
    elif part in ('left', 'right'):
        r.rect(0, 0, W, H).rect(5, 12, W - 10, H - 24, fill=0, r=2)
        k.text(W / 2, 22, 'LOBO', 'book', 11, track=1.0)
        if part == 'left':
            k.text(W / 2, 33, 'NUTRITION', 'sans', 3.6).text(W / 2, 37.5, 'INFORMATION', 'sans', 3.6)
            for i in range(11):
                k.rect(9, 44 + i * 6.4, W - 18, 0.25).greek(10, 45.8 + i * 6.4, W - 30, 1, 2)
            k.text(W / 2, 126, 'KEEP IN A COOL DRY PLACE', 'sansr', 2.5, maxw=W - 16)
        else:
            k.text(W / 2, 33, 'INGREDIENTS', 'sans', 3.6).greek(10, 39, W - 20, 12, 2.6)
            k.text(W / 2, 80, 'TRY THEM WITH', 'sans', 3.4).text(W / 2, 85, 'CHILI, SOUP', 'sans', 3.4).text(W / 2, 90, 'OR CHEESE', 'sans', 3.4)
            k.greek(10, 98, W - 20, 9, 2.6)
    else:
        r.rect(0, 0, W, H)
        y.rect(0, H / 2 - 0.5, W, 1.0)
        r.text(W * 0.30, H * 0.27, 'LOBO', 'book', 11, fill=0, track=1.0)
        r.text(W * 0.30, H * 0.74, 'CHILE CRACKERS', 'narrow', 5.4, fill=0, track=0.5)
        r.text(W - 12, H * 0.75, 'LIFT TAB', 'sansr', 2.8, 'rm', fill=0)
    A.ink(r, BRICK)
    A.ink(y, YELLOW, mul=False)
    A.ink(k, BLACK)
    A.fibre(0.02)
    A.edge_scuff(0.22, 0.6)
    if part == 'top':
        X, Y = A.grid()
        A.hgt -= 0.15 * np.exp(-((Y - H / 2) / 0.5) ** 2)
        A.sticker(W - 24, H * 0.30, PRICE['ChileCrackers'])
        A.dust(0.08)
    return A


@paints('AABatteries.front', 'AABatteries.back')
def batteries(key):
    front = key.endswith('front')
    A = Art(key, paper=(0.95, 0.93, 0.86) if front else (0.70, 0.66, 0.58), rough=0.55 if front else 0.8)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    k, y, r = A.mask(), A.mask(), A.mask()
    if front:
        y.rect(0, 0, W, H)
        k.rect(0, 0, W, 47)
        for i in range(-2, 14):
            k.poly([(i * 9.0, 47), (i * 9.0 + 4.5, 47), (i * 9.0 + 9.5, 52), (i * 9.0 + 5.0, 52)])           # varselstripene
        k.text(cx, 21.5, 'POWERHAUL', 'gothic', 11.5, fill=0, maxw=W - 10, track=0.4)
        r.rect(6, 28.5, W - 12, 8.4, r=1).text(cx, 32.8, 'HEAVY DUTY', 'narrow', 6.0, fill=0, track=1.4)
        k.text(cx, 42, 'SIZE AA · 4 PACK · 1.5 V', 'sans', 3.4, fill=0, maxw=W - 12)
        k.ellipse(cx, 9, 2.7, 2.7, fill=0)
        k.text(cx, H - 5.5, 'FOR RADIOS, TOYS AND FLASHLIGHTS', 'narrow', 3.2, maxw=W - 8)
        A.ink(y, YELLOW)
        A.ink(k, BLACK)
        A.ink(r, RED, mul=False)
        Xh, Yh = A.grid()
        A.set((np.hypot(Xh - cx, Yh - 9) < 2.7).astype(np.float32), (0.05, 0.05, 0.05), rough=0.9)

        def inside(A, X, Y, inb):
            A.set(inb, (0.95, 0.80, 0.16))
            for i in range(4):
                xc = cx - 21.9 + i * 14.6
                d = np.abs(X - xc)
                cell = inb * (d < 7.0) * (Y > 56.5) * (Y < 106.0)
                sh = np.sqrt(np.clip(1 - (d / 7.0) ** 2, 0, 1))
                A.set(cell, (0.09, 0.09, 0.10), rough=0.35)
                A.set(cell * (Y > 70) * (Y < 84), (0.80, 0.14, 0.10))
                A.set(cell * (Y > 84.8) * (Y < 86.4), (0.95, 0.80, 0.16))
                A.set(cell * ((Y < 60.2) | (Y > 103.5)), (0.80, 0.79, 0.74), metal=1.0, rough=0.3)
                nip = inb * (d < 2.3) * (Y > 54.8) * (Y <= 56.5)
                A.set(nip, (0.80, 0.79, 0.74), metal=1.0, rough=0.3)
                A.rgb *= (1 - (cell + nip) * (1 - sh) * 0.55)[..., None]
                A.rgb += ((cell * np.clip(1 - np.abs(d - 2.6) / 0.9, 0, 1)) * 0.18)[..., None]
                A.hgt += (cell + nip) * sh * 3.0
            t = A.mask()
            for i in range(4):
                t.text(cx - 21.9 + i * 14.6, 77, 'POWERHAUL', 'sans', 3.3, angle=90)
            A.ink(t, (0.98, 0.95, 0.85), mul=False, off=(0, 0), alpha=float(1.0))
        blister(A, cx - 31, 120 - 12 - 54, 62, 54, 15.5, inside)
        A.sticker(W - 11, 9.5, PRICE['AABatteries'], w=12.5, h=8)
    else:
        k.text(cx, 20, 'POWERHAUL', 'gothic', 8, maxw=W - 14).text(cx, 28, 'HEAVY DUTY ZINC CHLORIDE', 'sans', 3.0, maxw=W - 14)
        k.greek(9, 36, W - 18, 10, 2.6)
        k.text(cx, 68, 'CAUTION', 'sans', 4.0).greek(9, 73, W - 18, 6, 2.6)
        k.barcode(cx - 17, 93, 34, 13).ellipse(cx, 9, 2.7, 2.7)
        A.ink(k, (0.16, 0.16, 0.2))
        A.fibre(0.06, 0.8)
    A.edge_scuff(0.22, 0.6)
    return A


# ------------------------------------------------------------------ EKSTRA
@paints('X_ChiliCan.wrap')
def chili_wrap(key):
    A = Art(key, paper=(0.96, 0.93, 0.84), rough=0.5)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    r, y, k = A.mask(), A.mask(), A.mask()
    r.rect(0, 5, W, H - 10)
    r.rect(cx - 45, 16, 90, 78, fill=0, r=5).rect(20, 20, 52, 70, fill=0, r=2).rect(W - 72, 20, 52, 70, fill=0, r=2)
    y.rect(0, 9, W, 2.2).rect(0, H - 11.2, W, 2.2)
    y.rect(cx - 45, 16, 90, 78, r=5, outline=255, width=1.4)
    k.text(cx, 30, 'RANGE BOSS', 'book', 13.5, maxw=80, track=0.6)
    r.rect(cx - 39, 39.5, 78, 9.6, r=1).text(cx, 44.4, 'CHILI WITH BEANS', 'narrow', 7.0, fill=0, track=0.6, maxw=72)
    k.ellipse(cx, 68, 25, 11)                                               # bollen
    r.ellipse(cx, 66.2, 22, 8.2)
    k.ellipse(cx, 66.2, 22, 8.2, fill=0)
    k.poly([(cx - 25, 68), (cx + 25, 68), (cx + 15, 84), (cx - 15, 84)])
    for i in range(9):
        y.ellipse(cx - 16 + i * 4.1, 66.5 + 2.4 * math.sin(i * 2.1), 1.5, 1.0)
    k.text(cx, 89.5, 'NET WT 15 OZ (425g)', 'sans', 3.2)
    k.text(46, 27, 'HEAT AND SERVE', 'sans', 3.2).greek(24, 32, 44, 9, 2.5).text(46, 60, 'INGREDIENTS', 'sans', 2.8).greek(24, 64, 44, 9, 2.5)
    k.barcode(W - 64, 30, 36, 20).text(W - 46, 68, 'RANGE BOSS CANNING CO.', 'sans', 2.4, maxw=46).text(W - 46, 72.5, 'AMARILLO, TEXAS', 'sansr', 2.3)
    A.ink(r, BRICK)
    A.ink(y, YELLOW, mul=False)
    A.ink(k, BROWN)
    X, Y = A.grid()
    A.set(((Y < 4.4) | (Y > H - 4.4)).astype(np.float32), STEEL, rough=0.34, metal=1.0, h=0.25)
    A.hgt += 0.3 * ridge(Y, 2.0, 1.2, 1.0) + 0.3 * ridge(Y, H - 2.0, 1.2, 1.0)
    A.hgt += 0.10 * np.sin(Y * 2 * math.pi / 4.2) * ((Y > 30) & (Y < H - 30))             # boksens riller under etiketten
    lap = np.clip(1 - np.abs(X - 3.0) / 0.5, 0, 1)                                          # etikettens limte overlapp
    A.hgt += lap * 0.12
    A.rgb *= (1 - 0.25 * lap)[..., None]
    A.fibre(0.02)
    A.edge_scuff(0.3, 0.8, sides='')
    return A


@paints('X_SoupBox.front', 'X_SoupBox.back', 'X_SoupBox.left', 'X_SoupBox.right', 'X_SoupBox.top', 'X_SoupBox.bottom')
def soup(key):
    part = key.split('.')[1]
    A = Art(key, paper=(0.96, 0.95, 0.90), rough=0.55)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    g, o, k = A.mask(), A.mask(), A.mask()
    if part in ('front', 'back'):
        g.rect(0, 0, W, 44).rect(0, H - 20, W, 20)
        g.text(cx, 16, 'Hearthside', 'centi', 15, fill=0, maxw=88)
        g.rect(8, 27, W - 16, 0.7, fill=0)
        g.text(cx, 35.5, 'CHICKEN NOODLE', 'narrow', 7.4, fill=0, track=0.7, maxw=88)
        if part == 'front':
            g.text(cx, H - 10, 'SOUP MIX · MAKES 4 SERVINGS', 'sans', 3.8, fill=0, maxw=90)
            o.ellipse(cx, 90, 34, 15)                                    # suppebollen
            g.ellipse(cx, 96, 36, 19)
            g.ellipse(cx, 89, 36, 16, fill=0)
            g.ellipse(cx, 89, 36, 16, outline=255, width=1.4)
            for i in range(16):
                a0 = A.rng.uniform(0, 6.28)
                px, py = cx + A.rng.uniform(-24, 24), 90 + A.rng.uniform(-8, 8)
                k.line([(px + 5 * math.cos(a0 + t * 0.5), py + 2.5 * math.sin(a0 + t * 0.9)) for t in range(5)], 0.9)
            g.poly([(cx + 24, 60), (cx + 40, 54), (cx + 42, 58), (cx + 27, 66)])             # skjea
            k.text(cx, 125, 'JUST ADD WATER', 'gothic', 5.4, track=0.6, maxw=84).text(cx, 132, 'NET WT 4 1/2 OZ (128g)', 'sansr', 3.0)
        else:
            g.text(cx, H - 10, 'HEARTHSIDE KITCHENS · WICHITA, KANSAS', 'sansr', 3.0, fill=0, maxw=90)
            k.text(cx, 56, 'DIRECTIONS', 'sans', 4.0).greek(10, 62, W - 20, 10, 2.8).text(cx, 96, 'INGREDIENTS', 'sans', 3.6).greek(10, 101, W - 20, 6, 2.6)
            k.barcode(cx - 19, 120, 38, 14)
    elif part in ('left', 'right'):
        g.rect(0, 0, W, 44).rect(0, H - 20, W, 20)
        g.text(W / 2, 80, 'Hearthside', 'centi', 13, angle=90)
        k.text(W / 2 + 10, 80, 'CHICKEN NOODLE SOUP MIX', 'narrow', 4.4, angle=90, track=0.4)
    else:
        g.fill()
        g.text(W * 0.36, H / 2, 'Hearthside', 'centi', 10, fill=0, maxw=W * 0.6)
    A.ink(g, GREEN)
    A.ink(o, (0.96, 0.80, 0.30), mul=False)
    A.ink(k, (0.30, 0.20, 0.08))
    A.fibre(0.02)
    A.edge_scuff(0.22, 0.6)
    if part == 'top':
        A.sticker(W - 20, H / 2, 69)
        A.dust(0.1)
    return A


# ------------------------------------------------------------------ KARTONGENE
def kraft(key, liner=False):
    A = Art(key, paper=(0.60, 0.46, 0.30) if not liner else (0.66, 0.53, 0.37), rough=0.9, ss=3)
    X, Y = A.grid()
    n = vnoise(A.H, A.W, 30 * A.k, A.nrng, 4)
    f = vnoise(A.H, A.W, 0.9 * A.k, A.nrng, 1)
    A.rgb *= (0.94 + 0.10 * n + 0.06 * (f - 0.5))[..., None]
    A.hgt += 0.10 * np.sin(X * 2 * math.pi / 7.2)                           # bølgene i pappen viser så vidt
    A.rgb *= (1 + 0.025 * np.sin(X * 2 * math.pi / 7.2))[..., None]
    return A, X, Y


def marker(A, x, y, txt, size, angle=0.0, col=(0.07, 0.07, 0.10)):
    """Seksjonsmerket: skrevet med bred tusj av den som pakket, litt skjevt."""
    m = A.mask()
    m.text(x, y, txt, 'sansi', size, angle=angle, track=size * 0.06)
    n = vnoise(A.H, A.W, 2.5 * A.k, A.nrng, 2)
    A.set(m.np(blur=0.25) * (0.72 + 0.28 * n), col, rough=0.7)


CARTON_INK = dict(PLAIN=(0.13, 0.20, 0.42), GROCERY=(0.13, 0.20, 0.42), SNACKS=(0.62, 0.12, 0.09), MOTOR=(0.10, 0.10, 0.10), COOLER=(0.80, 0.36, 0.05), TRAVEL=(0.08, 0.34, 0.26))
CARTON_BRAND = dict(PLAIN=('TRI-COUNTY', 'WHOLESALE GROCERS'), GROCERY=('TRI-COUNTY', 'WHOLESALE GROCERS'), SNACKS=('MESA CLUB', 'SNACK ASSORTMENT'), MOTOR=('RIMROCK', 'AUTO SUNDRIES'),
                    COOLER=('DUNE', 'ORANGE SODA'), TRAVEL=('SUNBELT', 'TRAVEL SUNDRIES'))


def carton_wear(A, X, Y, sides='tblr'):
    A.edge_scuff(0.6, 5.0, color=(0.74, 0.62, 0.46), sides=sides, seedcell=8.0)
    n = vnoise(A.H, A.W, 40 * A.k, A.nrng, 3)
    A.rgb *= (1 - 0.10 * np.clip((n - 0.70) * 4, 0, 1))[..., None]                 # mørkere felt der kartongen har stått fuktig


CLABEL = lambda sec: G.CARTON_CONTENT[sec]['label'] if sec in G.CARTON_CONTENT else 'ASSORTED'


def carton_side(key, sec, part):
    A, X, Y = kraft(key)
    W, H, cx = A.wmm, A.hmm, A.wmm / 2
    p = A.mask()
    b1, b2 = CARTON_BRAND[sec]
    long_side = part in ('front', 'back')
    if long_side:
        p.rect(14, 16, W - 28, H - 32, outline=255, width=1.6)
        p.text(cx, 52, b1, 'gothic', 38, maxw=W - 150, track=1.5)
        p.text(cx, 84, b2, 'narrow', 17, maxw=W - 130, track=1.8)
        p.rect(60, 98, W - 120, 1.6)
        p.text(cx, 111, CLABEL(sec) + ' · KEEP DRY', 'sans', 9, maxw=W - 150)
        for sx in (36, W - 36):                                            # denne siden opp
            p.poly([(sx, 30), (sx + 12, 52), (sx + 4.5, 52), (sx + 4.5, 84), (sx - 4.5, 84), (sx - 4.5, 52), (sx - 12, 52)])
            p.text(sx, 94, 'UP', 'sans', 11)
        if sec == 'COOLER':
            p.text(cx, 136, 'GLASS · HANDLE WITH CARE', 'sans', 11, maxw=W - 110, track=0.6)
        else:
            p.text(cx, 136, 'STACK NO MORE THAN 6 HIGH', 'sans', 8.5, maxw=W - 130)
    else:
        p.rect(14, 16, W - 28, H - 32, outline=255, width=1.6)
        p.text(cx, 44, b1, 'gothic', 26, maxw=W - 60, track=1.0)
        p.text(cx, 66, b2, 'narrow', 12, maxw=W - 60, track=1.2)
        p.ellipse(cx, 112, 26, 26, outline=255, width=1.4)
        p.text(cx, 106, 'CASE', 'sans', 8.5).text(cx, 118, CLABEL(sec), 'sans', 6.2, maxw=44)
        p.text(cx, 152, 'LOT ' + code(A.rng, '%d-%d', (10, 39), (100, 399)), 'mono', 8)
    A.ink(p, CARTON_INK[sec], alpha=0.86)
    if sec == 'PLAIN':
        pass
    elif long_side:
        if part == 'back':
            marker(A, cx + A.rng.uniform(-10, 10), 176 + A.rng.uniform(-3, 3), sec, 34, angle=A.rng.uniform(-3, 3))
        if part == 'front':                                               # fraktlappen
            lab = A.mask()
            lab.rect(W - 132, 148, 92, 50, r=1)
            A.set(lab.np(), (0.93, 0.91, 0.84), rough=0.6, h=0.1)
            lt = A.mask()
            lt.text(W - 127, 156, 'SHIP TO', 'sans', 5, 'lm').rect(W - 128, 161, 84, 0.5)
            lt.text(W - 127, 169, 'HWY SERVICE STORE', 'mono', 6, 'lm').text(W - 127, 178, 'RURAL ROUTE 2', 'mono', 6, 'lm').text(W - 127, 187, 'VIA TRUCK · PREPAID', 'mono', 5.2, 'lm')
            A.ink(lt, (0.12, 0.12, 0.2), off=(0, 0))
            # lappen dekker tusjmerket der de møtes: riktig rekkefølge i virkeligheten er lapp først, tusj etterpå
            marker(A, 76, 176, sec, 30, angle=-2.5)
    else:
        marker(A, cx, 190, sec, 20, angle=A.rng.uniform(-2, 2))
    carton_wear(A, X, Y)
    # håndsmuss ved bæregrepet: de korte sidene tas i nederst
    if not long_side:
        n = vnoise(A.H, A.W, 12 * A.k, A.nrng, 3)
        A.rgb *= (1 - 0.22 * np.clip((Y - H + 46) / 46, 0, 1) * n)[..., None]
    return A


def carton_top(key, sec):
    A, X, Y = kraft(key)
    W, H = A.wmm, A.hmm
    gap = np.clip(1 - np.abs(Y - H / 2) / 0.8, 0, 1)                               # klaffene møtes på midten
    A.rgb *= (1 - 0.6 * gap)[..., None]
    A.hgt -= gap * 1.2
    tape = (np.abs(Y - H / 2) < 25).astype(np.float32)
    tn = vnoise(A.H, A.W, 20 * A.k, A.nrng, 2)
    A.rgb += (tape * 0.55)[..., None] * (np.asarray((0.52, 0.36, 0.20), np.float32) - A.rgb)            # brun pakketape
    A.r += tape * (0.35 - A.r) * (0.8 + 0.2 * tn)
    A.hgt += tape * 0.06
    edge = np.clip(1 - np.abs(np.abs(Y - H / 2) - 25) / 0.5, 0, 1)
    A.rgb *= (1 - 0.15 * edge)[..., None]
    p = A.mask()
    b1, b2 = CARTON_BRAND[sec]
    p.text(W * 0.27, 40, b1, 'gothic', 22, maxw=W * 0.44).text(W * 0.27, 60, b2, 'narrow', 10, maxw=W * 0.44)
    p.text(W * 0.74, H - 40, 'THIS SIDE UP', 'sans', 12, maxw=W * 0.40)
    A.ink(p, CARTON_INK[sec], alpha=0.86)
    marker(A, W * 0.73, 50, sec, 30, angle=A.rng.uniform(-5, 5))
    carton_wear(A, X, Y)
    A.dust(0.22)
    return A


def top_view(name, ppm):
    """Enheten sett rett ovenfra som bilde (rgb 0..1), til den åpne kartongen."""
    u = next(u for u in G.UNITS if u['name'] == name)
    w, d = u['size'][0], u['size'][1]
    px = lambda m: max(2, int(round(m * ppm)))
    def img(key, size):
        a = DONE[key]['rgb']
        return np.asarray(Image.fromarray((a * 255).astype(np.uint8)).resize(size, Image.LANCZOS), np.float32) / 255
    if name + '.top' in DONE or name in ('OrangeSodaCan', 'ColaCan', 'X_LemonLimeCan'):
        key = name + '.top' if name + '.top' in DONE else 'can.top'
        if name == 'PostcardStack':
            key = 'PostcardStack.loose.top'
        im = img(key, (px(w), px(d)))
        if name == 'WorkGloves' or name == 'PostcardStack':
            return im, None
        round_ = name in ('PeanutsTin', 'MotorOilCan', 'HoseTape', 'OrangeSodaBottle', 'OrangeSodaCan', 'ColaCan', 'X_ChiliCan', 'X_LemonLimeCan')
        if not round_:
            return im, None
        yy, xx = np.mgrid[0:im.shape[0], 0:im.shape[1]]
        r = np.hypot((xx + 0.5) / im.shape[1] - 0.5, (yy + 0.5) / im.shape[0] - 0.5)
        if name == 'OrangeSodaBottle':                                   # korken i midten, skulderen rundt
            big = np.empty((px(w), px(w), 3), np.float32)
            big[:] = (0.80, 0.36, 0.05)
            yy2, xx2 = np.mgrid[0:big.shape[0], 0:big.shape[1]]
            r2 = np.hypot((xx2 + 0.5) / big.shape[1] - 0.5, (yy2 + 0.5) / big.shape[0] - 0.5)
            big *= (0.55 + 0.9 * np.clip(r2 * 2, 0, 1) ** 0.5)[..., None] * (1 - 0.3 * (r2 > 0.44))[..., None]
            c = px(0.029)
            cap = img(key, (c, c))
            o = (big.shape[0] - c) // 2
            yy3, xx3 = np.mgrid[0:c, 0:c]
            cm = (np.hypot((xx3 + 0.5) / c - 0.5, (yy3 + 0.5) / c - 0.5) < 0.5)[..., None]
            big[o:o + c, o:o + c] = np.where(cm, cap, big[o:o + c, o:o + c])
            return big, (r2 < 0.5)
        return im, (r < 0.5)
    key = name + '.front'
    a = DONE[key]['rgb']
    strip = a[: max(2, a.shape[0] // 12)]
    im = np.asarray(Image.fromarray((strip * 255).astype(np.uint8)).resize((px(w), px(d)), Image.BILINEAR), np.float32) / 255
    return im * 0.9, None


TOPS_LAYOUT = dict(
    GROCERY=[(['ColaCan'], 69), (['ColaCan'], 69), (['ChileCrackers'], 108), (['AABatteries'], 87)],
    SNACKS=[(['PeanutsTin'], 88), (['SunflowerBag'], 102), (['MintGum'], 76)],
    MOTOR=[(['MotorOilCan'], 106), (['SparkPlugBox'], 33), (['LampFuseCard', 'BulbBox'], 72), (['HoseTape'], 102)],
    COOLER=[(['OrangeSodaBottle'], 84)] * 4,
    TRAVEL=[(['RoadAtlas'], 58), (['PostcardStack'], 107), (['WorkGloves'], 107)])


def carton_tops(key, sec):
    """Innholdet i den åpne kartongen sett ovenfra: enhetenes topper i rader, mørkt mellom dem."""
    A, X, Y = kraft(key, liner=True)
    p = G.PATCH[key]
    A.rgb *= 0.22                                                           # skyggen nede i kartongen
    A.r[:] = 0.9
    ppm = p['ppm'] * A.ss
    W, H = A.wmm, A.hmm
    rng = A.rng
    bands = TOPS_LAYOUT[sec]
    free = W - 8.0 - sum(b[1] for b in bands)
    x = 4.0 + free / (len(bands) + 1)
    for names, bw in bands:
        dh = (H - 8.0) / len(names)
        for ni, name in enumerate(names):
            im, msk = top_view(name, ppm)
            if name == 'RoadAtlas':
                im = np.rot90(im)
            ih, iw = im.shape[:2]
            w_mm, d_mm = iw / A.k, ih / A.k
            gx, gy = (1.5, 1.5) if sec != 'COOLER' else (bw - w_mm, (H - 8.0) / 3 - d_mm)
            cols = max(1, int((bw + gx) // (w_mm + gx)))
            rows = max(1, int((dh + gy) // (d_mm + gy)))
            x0 = x + (bw - cols * (w_mm + gx) + gx) / 2
            y0 = 4.0 + ni * dh + (dh - rows * (d_mm + gy) + gy) / 2
            for r_ in range(rows):
                for c_ in range(cols):
                    if sec != 'COOLER' and rng.random() < 0.05:
                        continue
                    px_, py_ = int((x0 + c_ * (w_mm + gx) + rng.uniform(-0.5, 0.5)) * A.k), int((y0 + r_ * (d_mm + gy) + rng.uniform(-0.5, 0.5)) * A.k)
                    if px_ < 0 or py_ < 0 or px_ + iw > A.W or py_ + ih > A.H:
                        continue
                    reg = A.rgb[py_:py_ + ih, px_:px_ + iw]
                    m = np.ones((ih, iw), bool) if msk is None else msk
                    reg[m] = im[m] * (0.80 + rng.uniform(-0.06, 0.06))
                    A.hgt[py_:py_ + ih, px_:px_ + iw] += m * 3.0
                    A.r[py_:py_ + ih, px_:px_ + iw][m] = 0.45
        x += bw + free / (len(bands) + 1)
    if sec == 'COOLER':                                                     # skilleveggene mellom flaskene
        dv = np.zeros_like(X)
        for i in range(1, 4):
            dv = np.maximum(dv, (np.abs(X - i * W / 4.0) < 1.2).astype(np.float32))
        for i in range(1, 3):
            dv = np.maximum(dv, (np.abs(Y - i * H / 3.0) < 1.2).astype(np.float32))
        A.set(dv, (0.50, 0.38, 0.25), rough=0.9, h=4.0)
    # kartongveggene skygger for kanten
    e = np.minimum(np.minimum(X, W - X), np.minimum(Y, H - Y))
    A.rgb *= (0.55 + 0.45 * np.clip(e / 28.0, 0, 1))[..., None]
    A.m[:] = 0
    return A


@paints('carton.bottom', 'carton.in_bottom', 'carton.in_long', 'carton.in_long2', 'carton.in_short', 'carton.in_short2', 'carton.rim',
        *['carton.flap_%s_%s' % (a, b) for a in 'fbrl' for b in ('out', 'in')])
def carton_plain(key):
    part = key.split('.')[1]
    A, X, Y = kraft(key, liner=part.startswith('in') or part.endswith('_out'))
    W, H = A.wmm, A.hmm
    if part == 'rim':                                                       # snittet: bølgene mellom to dekkpapir
        A.rgb *= (0.62 + 0.3 * (np.sin(X * 2 * math.pi / 3.4) > 0))[..., None]
        return A
    if part == 'bottom':
        gap = np.clip(1 - np.abs(Y - H / 2) / 0.8, 0, 1)
        A.rgb *= (1 - 0.6 * gap)[..., None]
        tape = (np.abs(Y - H / 2) < 25).astype(np.float32)
        A.rgb += (tape * 0.55)[..., None] * (np.asarray((0.52, 0.36, 0.20), np.float32) - A.rgb)
        A.r += tape * (0.35 - A.r)
        n = vnoise(A.H, A.W, 25 * A.k, A.nrng, 3)
        A.rgb *= (0.80 + 0.2 * n)[..., None]                                 # skitt fra gulv og reol
        A.edge_scuff(0.7, 7.0, color=(0.74, 0.62, 0.46), seedcell=9.0)
        return A
    if part.startswith('in_'):
        if part == 'in_bottom':
            gap = np.clip(1 - np.abs(X - W / 2) / 0.8, 0, 1)                   # innerklaffene møtes på tvers
            A.rgb *= (1 - 0.5 * gap)[..., None]
            e = np.minimum(np.minimum(X, W - X), np.minimum(Y, H - Y))
            A.rgb *= (0.45 + 0.4 * np.clip(e / 60.0, 0, 1))[..., None]
        else:
            A.rgb *= (1.0 - 0.6 * np.clip(Y / H, 0, 1))[..., None]             # mørkere nedover i kartongen
        return A
    # klaffene: brettekant øverst i lappen (v = høyest), tapestripe og avrevet tape på yttersiden
    if part.endswith('_in'):
        crease = np.clip(1 - np.abs(Y) / 3.0, 0, 1)
        A.rgb *= (1 - 0.25 * crease)[..., None]
        if part[5] in 'fb':
            tape = ((np.abs(X - W / 2) < 9999) & (Y > H - 25)).astype(np.float32)          # halve tapen sitter igjen etter kniven
            A.rgb += (tape * 0.5)[..., None] * (np.asarray((0.52, 0.36, 0.20), np.float32) - A.rgb)
            A.r += tape * (0.35 - A.r)
            p = A.mask()
            p.text(W / 2, H * 0.36, 'THIS SIDE UP', 'sans', 12)
            A.ink(p, (0.15, 0.15, 0.2), alpha=0.8)
    carton_wear(A, X, Y, sides='blr')
    return A


for _s in G.SECTIONS + ['PLAIN']:
    for _p in ('front', 'back', 'left', 'right'):
        PAINT['carton.%s.%s' % (_s, _p)] = (lambda key, s=_s, p=_p: carton_side(key, s, p))
    PAINT['carton.%s.top' % _s] = (lambda key, s=_s: carton_top(key, s))
    PAINT['carton.%s.tops' % _s] = (lambda key, s=_s: carton_tops(key, s))


# ------------------------------------------------------------------ atlaset
def main():
    t0 = time.time()
    L, used = G.pack()
    assert L, 'atlaset er fullt'
    T = G.TEX
    BC = np.zeros((T, T, 3), np.float32)
    BC[:] = (0.5, 0.45, 0.38)
    NX, NY = np.zeros((T, T), np.float32), np.zeros((T, T), np.float32)
    R, Mt = np.full((T, T), 0.7, np.float32), np.zeros((T, T), np.float32)
    keys = sorted(L, key=lambda k: (k.endswith('.tops'), k))                 # kartonginnholdet til slutt (bruker de andre lappene)
    missing = [k for k in keys if k not in PAINT]
    assert not missing, missing
    pad = G.PAD
    for key in keys:
        if ONLY and not key.startswith(ONLY) and not key.endswith('.tops'):
            continue
        A = PAINT[key](key)
        d = A.done()
        if G.PATCH[key]['ppm'] == G.UNIT_PPM:
            # trykket har stått et år eller to under lysrør: litt blekere og en anelse gulere enn da det var nytt
            lum = d['rgb'].mean(-1, keepdims=True)
            d['rgb'] = np.clip((lum + (d['rgb'] - lum) * 0.86) * np.asarray((1.0, 0.985, 0.945), np.float32) * 0.97 + 0.015, 0, 1)
        DONE[key] = d
        x, y, w, h = L[key]
        assert d['rgb'].shape[:2] == (h, w), (key, d['rgb'].shape, w, h)
        ppmm = G.PATCH[key]['ppm'] / 1000.0
        hp = np.pad(d['hgt'], 1, mode='edge')
        sx = (hp[1:-1, 2:] - hp[1:-1, :-2]) * 0.5 * ppmm                        # dh/dx (mm per mm), x mot høyre
        sy = (hp[2:, 1:-1] - hp[:-2, 1:-1]) * 0.5 * ppmm                        # dh/dy, y nedover i bildet
        ex = lambda a: np.pad(a, ((pad, pad), (pad, pad)) + (((0, 0),) if a.ndim == 3 else ()), mode='edge')
        sl = (slice(y - pad, y + h + pad), slice(x - pad, x + w + pad))
        BC[sl], R[sl], Mt[sl] = ex(d['rgb']), ex(d['r']), ex(d['m'])
        NX[sl], NY[sl] = ex(-sx * 1.4), ex(sy * 1.4)                           # OpenGL: +Y er v opp = bildet oppover
    nz = 1.0 / np.sqrt(NX * NX + NY * NY + 1.0)
    N = np.stack([NX * nz * 0.5 + 0.5, NY * nz * 0.5 + 0.5, nz * 0.5 + 0.5], -1)
    ND = N.copy()
    ND[..., 1] = 1.0 - ND[..., 1]
    u8 = lambda a: (np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(u8(BC)).save(os.path.join(OUT, G.TSET + '_BC.png'))
    Image.fromarray(u8(N)).save(os.path.join(OUT, G.TSET + '_N.png'))
    Image.fromarray(u8(ND)).save(os.path.join(OUT, G.TSET + '_N_DX.png'))
    Image.fromarray(u8(R)).save(os.path.join(OUT, G.TSET + '_R.png'))
    Image.fromarray(u8(Mt)).save(os.path.join(OUT, G.TSET + '_M.png'))
    Image.fromarray(u8(BC)).resize((2048, 2048), Image.LANCZOS).save(os.path.join(OUT, 'atlas_oversikt.jpg'), quality=88)
    json.dump(dict(texture=T, pad=pad, unit_ppm=G.UNIT_PPM, carton_ppm=G.CARTON_PPM, used_rows=used, patches={k: dict(px=L[k], **G.PATCH[k]) for k in L}),
              open(os.path.join(OUT, 'goods_atlas.json'), 'w'), indent=1)
    json.dump({k: sorted(set(v)) for k, v in sorted(TEXTS.items())}, open(os.path.join(OUT, 'texts.json'), 'w'), indent=1)
    print('malte %d lapper på %.1f s, atlas %d av %d rader' % (len(keys), time.time() - t0, used, T))


if __name__ == '__main__':
    main()
