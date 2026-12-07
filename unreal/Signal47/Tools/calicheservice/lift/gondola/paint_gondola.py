#!/usr/bin/env python3
"""Maler T_CalicheLift_Gondola_{BC,N,N_DX,R,M}.png rett i UV-rommet fra gondola_spec (ingen Blender).

Bruk:  uv run --with numpy --with pillow python paint_gondola.py UTMAPPE [--half]
Alt er eget arbeid, fast seed. Slitasje har årsak: forkant og skinne der varer og hender sliter,
støv bakerst og på toppen, sko og mopp på sokkelen, brakettkroker rundt hullradene.
"""
import math
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import gondola_spec as G

OUT = sys.argv[1]
T = G.TEX
M = G.MARGIN
SEED = 4747
m0, m1, atlas, PL, PXM = G.layout()

CREAM = np.array([0.85, 0.82, 0.74], np.float32)
YELLOW = np.array([0.80, 0.73, 0.57], np.float32)
PRIMER = np.array([0.33, 0.24, 0.19], np.float32)
RUST = np.array([0.40, 0.21, 0.10], np.float32)
STEEL = np.array([0.42, 0.41, 0.39], np.float32)
DUST = np.array([0.66, 0.61, 0.52], np.float32)
GRIME = np.array([0.30, 0.25, 0.19], np.float32)
PEG = np.array([0.54, 0.42, 0.28], np.float32)
PAPER = np.array([0.90, 0.87, 0.75], np.float32)


def field(cell, seed):
    r = np.random.default_rng(seed)
    n = T // cell + 3
    im = Image.fromarray(r.random((n, n)).astype(np.float32), 'F').resize((n * cell, n * cell), Image.BICUBIC)
    return np.clip(np.asarray(im, np.float32)[:T, :T], 0, 1)


N1, N2, N3, N4 = field(300, SEED + 1), field(70, SEED + 2), field(14, SEED + 3), field(3, SEED + 4)
N2b, N3b = field(90, SEED + 5), field(9, SEED + 6)
WH = np.random.default_rng(SEED + 7).random((T, T)).astype(np.float32)

BC = np.zeros((T, T, 3), np.float32) + CREAM * 0.9
RO = np.zeros((T, T), np.float32) + 0.5
ME = np.zeros((T, T), np.float32)
NX = np.zeros((T, T), np.float32)
NY = np.zeros((T, T), np.float32)


def sm(a, b, x):
    t = np.clip((x - a) / (b - a + 1e-12), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    if a.ndim == 3 and np.ndim(t) == 2:
        t = t[..., None]
    return a * (1 - t) + b * t


class P:
    """Én lapp: lokale felt i meter (u bortover, v oppover) med marg, og støyutsnitt."""
    def __init__(self, key):
        self.key = key
        p = PL[key]
        a = atlas.p[key]
        self.p, self.kind, self.meta = p, a['kind'], a['meta']
        self.w, self.h, self.s = a['w'], a['h'], p['s']
        pw, ph = (p['ph'], p['pw']) if p['rot'] else (p['pw'], p['ph'])
        self.pw, self.ph = pw, ph
        self.W, self.H = pw + 2 * M, ph + 2 * M
        uu = (np.arange(self.W, dtype=np.float32) - M + 0.5) / self.s
        vv = (np.arange(self.H, dtype=np.float32) - M + 0.5) / self.s
        self.u, self.v = np.meshgrid(np.clip(uu, 0, self.w), np.clip(vv, 0, self.h))
        x0, y0 = p['x'] - M, p['y'] - M
        self.x0, self.y0 = x0, y0
        hh, ww = (self.W, self.H) if p['rot'] else (self.H, self.W)
        self.sl = (slice(y0, y0 + hh), slice(x0, x0 + ww))
        self.rng = np.random.default_rng(abs(hash(key)) % (2 ** 31) if False else sum(ord(c) * (i + 7) for i, c in enumerate(key)) + SEED)

    def n(self, F):
        a = F[self.sl]
        return a.T if self.p['rot'] else a

    def lines(self, count, lmin, lmax, ang, spread, width=1, where=None, blur=0.6):
        """Tilfeldige streker (meter, vinkel fra u-aksen). where(u, v) -> sannsynlighet 0..1."""
        im = Image.new('L', (self.W, self.H), 0)
        d = ImageDraw.Draw(im)
        r = self.rng
        for _ in range(int(count)):
            u, v = r.random() * self.w, r.random() * self.h
            if where is not None and r.random() > where(u, v):
                continue
            L = lmin + r.random() * (lmax - lmin)
            a = ang + r.normal(0, spread)
            du, dv = math.cos(a) * L / 2, math.sin(a) * L / 2
            px = lambda uu, vv: (M + uu * self.s, self.H - 1 - (M + vv * self.s))
            d.line([px(u - du, v - dv), px(u + du, v + dv)], fill=int(120 + 135 * r.random()), width=width)
        if blur:
            im = im.filter(ImageFilter.GaussianBlur(blur))
        return np.flipud(np.asarray(im, np.float32) / 255)

    def put(self, col, rough, metal, height, bump=1.0):
        s = self.s
        gx = np.gradient(height, axis=1) * s * bump
        gy = np.gradient(height, axis=0) * s * bump
        if self.p['rot']:
            col, rough, metal, gx, gy = col.transpose(1, 0, 2), rough.T, metal.T, gy.T, gx.T
        BC[self.sl] = np.clip(col, 0, 1)
        RO[self.sl] = np.clip(rough, 0.04, 1)
        ME[self.sl] = np.clip(metal, 0, 1)
        NX[self.sl] = -gx
        NY[self.sl] = -gy


def enamel(q, tone=1.0, yellow=0.25):
    n1, n2, n3, n4 = q.n(N1), q.n(N2), q.n(N3), q.n(N4)
    col = CREAM[None, None, :] * tone * (1 + 0.05 * (n1 - 0.5) + 0.03 * (n3 - 0.5))[..., None]
    col = mix(col, YELLOW[None, None, :] * tone, yellow * sm(0.45, 0.8, q.n(N2b)))
    rough = 0.40 + 0.12 * (n2 - 0.5) + 0.06 * (n4 - 0.5)
    height = 0.000030 * (n3 - 0.5) + 0.000012 * (n4 - 0.5)
    return col, rough, np.zeros_like(rough), height


def chip(q, col, rough, metal, height, mask, bright=0.0):
    """Lakken slått av: grunning og rust, eller blankslitt stål (bright)."""
    n3 = q.n(N3b)
    under = mix(PRIMER[None, None, :] * np.ones_like(col), RUST[None, None, :] * np.ones_like(col), sm(0.4, 0.7, n3))
    if bright:
        under = mix(under, STEEL[None, None, :] * np.ones_like(col), bright)
    col = mix(col, under, mask)
    rough = mix(rough, 0.62 - 0.25 * bright, mask)
    metal = mix(metal, 0.85 * bright, mask)
    height = height - 0.00006 * mask
    return col, rough, metal, height


def grime(col, rough, mask, c=GRIME):
    return mix(col, c[None, None, :] * np.ones_like(col), mask), mix(rough, 0.8, mask * 0.8)


def edge_chips(q, d, reach=0.004, amount=0.5):
    """Maske for avskalling langs en utsatt kant (d = avstand i meter)."""
    return sm(1 - amount, 1 - amount + 0.12, q.n(N3) * 0.6 + q.n(N4) * 0.4 + 0.25 * q.n(N2)) * (1 - sm(0, reach, d)) + \
        sm(0.80, 0.9, q.n(N3b)) * (1 - sm(0, reach * 2.5, d)) * amount


def k_enamel(q, tone=1.0, chips=0.22, grm=0.12):
    col, rough, metal, height = enamel(q, tone)
    d = np.minimum(np.minimum(q.u, q.w - q.u), np.minimum(q.v, q.h - q.v))
    col, rough, metal, height = chip(q, col, rough, metal, height, edge_chips(q, d, 0.002, chips))
    col, rough = grime(col, rough, grm * sm(0.5, 0.9, q.n(N2)))
    return col, rough, metal, height


def k_deck(q):
    meta = q.meta
    col, rough, metal, height = enamel(q)
    if meta.get('front') == 'both':
        df = np.minimum(q.v, q.h - q.v)
        db = np.abs(q.v - q.h / 2) - 0.046
    else:
        df, db = q.v, q.h - q.v
    depth = df + np.maximum(db, 0)
    rel = df / np.maximum(depth, 1e-6)                    # 0 foran, 1 bak
    # varer dras ut og skyves inn: riper i dybderetningen, tettest foran
    scr = q.lines(q.w * 260, 0.03, 0.22, math.pi / 2, 0.12, 1, where=lambda u, v: 1.0)
    scr *= (1 - 0.75 * rel) * sm(0.2, 0.7, q.n(N2) * 0.6 + q.n(N3) * 0.4 + 0.15)
    col = mix(col, col * 1.07, np.clip(scr * 0.6, 0, 1))
    deep = q.lines(q.w * 40, 0.04, 0.16, math.pi / 2, 0.2, 1) * (1 - 0.6 * rel)
    col, rough, metal, height = chip(q, col, rough, metal, height, np.clip(deep * 0.8, 0, 1), bright=0.5)
    height = height - 0.00002 * scr
    rough = rough + 0.10 * scr
    # forkanten er slitt blank av esker og ermer
    rub = (1 - sm(0.0, 0.014, df)) * sm(0.45, 0.75, q.n(N3) * 0.5 + q.n(N2) * 0.5 + 0.1 * q.n(N4))
    col, rough, metal, height = chip(q, col, rough, metal, height, rub * 0.7, bright=0.65)
    # rustringer etter bokser (få)
    ring = np.zeros_like(rough)
    for _ in range(int(q.rng.integers(0, 3))):
        cu, cv = q.rng.random() * q.w, q.rng.random() * q.h
        rr = 0.033 + 0.004 * q.rng.random()
        dd = np.abs(np.hypot(q.u - cu, q.v - cv) - rr)
        ring = np.maximum(ring, (1 - sm(0.0006, 0.0022, dd)) * (0.35 + 0.5 * q.n(N3)))
    col = mix(col, RUST[None, None, :] * np.ones_like(col) * 1.1, ring * 0.28)
    rough = rough + 0.2 * ring
    # støv og fett bakerst, der ingen tørker
    dust = meta.get('dust', 0.4) * sm(0.15, 0.95, rel) * (0.55 + 0.9 * q.n(N2)) * (0.8 + 0.4 * q.n(N4))
    dust = np.clip(dust, 0, 0.85)
    col = mix(col, DUST[None, None, :] * np.ones_like(col), dust * 0.75)
    rough = mix(rough, 0.9, dust)
    crevice = (1 - sm(0.0, 0.03, np.maximum(db, 0))) * 0.55 + (1 - sm(0, 0.012, np.minimum(q.u, q.w - q.u))) * 0.4
    col, rough = grime(col, rough, np.clip(crevice * (0.5 + 0.7 * q.n(N3)), 0, 0.8))
    return col, rough, metal, height


def k_strip(q):
    col, rough, metal, height = enamel(q)
    tick0 = q.meta.get('tick0', 0.0)
    for (v0, v1, tag) in q.meta['bands']:
        b = (q.v >= v0 - 1e-6) & (q.v <= v1 + 1e-6)
        if tag == 'paper':
            n2, n3 = q.n(N2), q.n(N3)
            # skinnebunnen der innlegget mangler
            pc = CREAM[None, None, :] * 0.62 * np.ones_like(col)
            pr = np.zeros_like(rough) + 0.6
            cells = np.floor((q.u - tick0) / G.FACING_W)
            fu = (q.u - tick0) - cells * G.FACING_W
            r = np.random.default_rng(int(q.rng.integers(1, 1 << 30)))
            for kcell in range(-1, G.FACINGS + 1):
                inside = cells == kcell
                if not (0 <= kcell < G.FACINGS):
                    continue
                roll = r.random()
                if roll < 0.14:
                    continue                      # lappen er borte
                wdt = 0.078 + 0.018 * r.random()
                off = 0.008 + 0.006 * r.random()
                tint = [PAPER, PAPER, PAPER * np.array([1.0, 0.97, 0.86], np.float32), np.array([0.90, 0.60, 0.30], np.float32),
                        np.array([0.92, 0.84, 0.50], np.float32)][int(r.integers(0, 5))]
                tk = inside & (fu > off) & (fu < off + wdt)
                fade = 0.86 + 0.14 * r.random()
                pc[tk] = (tint * fade)[None, :] * (1 + 0.06 * (n3[tk] - 0.5))[:, None]
                pr[tk] = 0.34
                # trykk: en tynn farget strek og to grå felt (ingen bokstaver; prisen settes av spillet)
                vm = (v0 + v1) / 2
                bar = tk & (np.abs(q.v - (vm + 0.0065)) < 0.0012) & (fu < off + wdt * 0.8) & (fu > off + 0.006)
                pc[bar] = pc[bar] * np.array([0.80, 0.35, 0.30], np.float32)
                blk = tk & (np.abs(q.v - (vm - 0.003)) < 0.0035) & (fu > off + wdt * 0.50) & (fu < off + wdt * 0.88)
                pc[blk] = pc[blk] * 0.72
                blk2 = tk & (np.abs(q.v - (vm - 0.003)) < 0.0016) & (fu > off + 0.008) & (fu < off + wdt * 0.42)
                pc[blk2] = pc[blk2] * 0.80
                height[tk] += 0.00012
            pc = pc * (0.9 + 0.2 * n2)[..., None]
            pc, pr = grime(pc, pr, 0.35 * sm(0.55, 0.9, q.n(N2b)))
            col[b] = pc[b]; rough[b] = pr[b]; metal[b] = 0
        elif tag == 'lipb':
            col[b] *= 0.72
        else:
            # leppene og kanten øverst: slitt blank der hender og esker går
            amt = 0.40 if tag == 'fence' else 0.20
            rub = sm(1 - amt, 1 - amt + 0.15, q.n(N3) * 0.5 + q.n(N2) * 0.5) * sm(0.35, 0.6, q.n(N2b))
            long = q.lines(q.w * 25, 0.03, 0.25, 0.0, 0.03, 1)
            mk = np.clip(rub * 0.8 + long * (0.7 if tag == 'fence' else 0.4), 0, 1)
            c2, r2, m2, h2 = chip(q, col, rough, metal, height, mk, bright=0.7)
            col[b] = c2[b]; rough[b] = r2[b]; metal[b] = m2[b]; height[b] = h2[b]
    return col, rough, metal, height


def k_under(q):
    col, rough, metal, height = enamel(q, tone=0.80, yellow=0.15)
    d = np.minimum(q.v, q.h - q.v)
    col, rough = grime(col, rough, 0.3 * (1 - sm(0, 0.02, d)) + 0.12 * sm(0.5, 0.9, q.n(N2)))
    return col, rough, metal, height


def k_kick(q):
    col, rough, metal, height = enamel(q, tone=0.93)
    hf = q.v if q.meta.get('floor', 'v0') == 'v0' else q.h - q.v      # høyde over gulvet
    # skosåler og handlevogner
    sc = q.lines(q.w * 34, 0.008, 0.035, 0.0, 0.5, 2, where=lambda u, v: 1.0, blur=1.0)
    sc *= sm(0.0, 0.012, hf) * (1 - sm(0.055, 0.08, hf))
    col = mix(col, np.array([0.10, 0.09, 0.08], np.float32)[None, None, :] * np.ones_like(col), np.clip(sc * 0.75, 0, 0.8))
    rough = rough + 0.2 * sc
    # mopp og gulvskitt nederst
    g = (1 - sm(0.0, 0.03, hf)) * (0.45 + 0.5 * q.n(N2)) + 0.16 * sm(0.5, 0.85, q.n(N2b)) * (1 - sm(0.02, 0.07, hf))
    col, rough = grime(col, rough, np.clip(g, 0, 0.85))
    col, rough, metal, height = chip(q, col, rough, metal, height, edge_chips(q, hf, 0.008, 0.6))
    col *= (1 - 0.35 * sm(0.06, 0.086, hf))[..., None]              # skygge under dekknesa
    return col, rough, metal, height


def k_side(q):
    col, rough, metal, height = enamel(q, tone=0.96)
    g = (1 - sm(0.0, 0.04, q.v)) * (0.5 + 0.6 * q.n(N2))
    col, rough = grime(col, rough, np.clip(g, 0, 0.8))
    d = np.minimum(np.minimum(q.u, q.w - q.u), q.h - q.v)
    col, rough, metal, height = chip(q, col, rough, metal, height, edge_chips(q, d, 0.003, 0.3))
    return col, rough, metal, height


def k_peg(q):
    n1, n2, n3, n4 = q.n(N1), q.n(N2), q.n(N3), q.n(N4)
    col = PEG[None, None, :] * (1 + 0.10 * (n1 - 0.5) + 0.08 * (n3 - 0.5) + 0.07 * (n4 - 0.5))[..., None]
    col = mix(col, col * np.array([0.80, 0.75, 0.7], np.float32), 0.35 * sm(0.3, 0.9, q.n(N1)) + 0.12 * sm(0.4, 0.9, n2))     # fett og mørke felt
    rough = 0.74 + 0.1 * (n3 - 0.5)
    height = 0.00004 * (n4 - 0.5)
    p = G.PITCH
    du = (q.u % p) - p / 2
    dv = (q.v % p) - p / 2
    d = np.hypot(du, dv)
    hole = 1 - sm(0.0019, 0.0027, d)
    ringm = sm(0.0024, 0.003, d) * (1 - sm(0.003, 0.0048, d))
    col = mix(col, col * 1.18, ringm * 0.6)
    col = mix(col, np.zeros_like(col) + 0.035, hole)
    rough = mix(rough, 0.95, hole)
    height = height - 0.0009 * hole
    # lyse skrubb der kroker og esker har gått
    sc = q.lines(q.w * q.h * 90, 0.02, 0.2, 0.0, 1.2, 1)
    col = mix(col, col * 1.22, np.clip(sc * 0.5, 0, 1) * (1 - hole))
    # støv nederst (mot dekket) og litt på toppen
    g = (1 - sm(0.0, 0.10, q.v)) * (0.4 + 0.5 * n2)
    col = mix(col, DUST[None, None, :] * 0.8 * np.ones_like(col), np.clip(g, 0, 0.6) * (1 - hole))
    e = np.minimum(q.u, q.w - q.u)
    col *= (1 - 0.25 * (1 - sm(0, 0.012, e)))[..., None]
    return col, rough, np.zeros_like(rough), height


def k_slot(q):
    col, rough, metal, height = enamel(q, tone=0.97)
    z0 = q.meta.get('z0', G.UPR_Z0)
    w = q.w / 2
    zz = q.v - (G.SLOT_Z0 - z0)
    kk = np.floor(zz / G.PITCH)
    fz = zz - kk * G.PITCH
    hole = np.zeros_like(rough)
    near = np.zeros_like(rough)
    for c in G.SLOT_COLS:
        du = np.abs(q.u - (w + c))
        dz = np.maximum(G.SLOT_LO - fz, fz - G.SLOT_HI)
        inside = (kk >= 0)
        dd = np.maximum(du - G.SLOT_HW, dz)
        hole = np.maximum(hole, (1 - sm(-0.0003, 0.0004, dd)) * inside)
        near = np.maximum(near, (1 - sm(0.0, 0.0035, dd)) * inside)
    # krokene har gnagd lakken rundt hullene
    wear = near * (1 - hole) * sm(0.45, 0.8, q.n(N3) * 0.6 + q.n(N2) * 0.5)
    col, rough, metal, height = chip(q, col, rough, metal, height, wear * 0.9, bright=0.6)
    col = mix(col, np.zeros_like(col) + 0.03, hole)
    rough = mix(rough, 0.9, hole)
    metal = metal * (1 - hole)
    height = height - 0.0008 * hole
    col, rough = grime(col, rough, 0.18 * sm(0.5, 0.9, q.n(N2)))
    return col, rough, metal, height


def k_dark(q):
    col = np.zeros((q.H, q.W, 3), np.float32) + 0.03
    return col, np.zeros((q.H, q.W), np.float32) + 0.85, np.zeros((q.H, q.W), np.float32), np.zeros((q.H, q.W), np.float32)


def k_bracket(q):
    col, rough, metal, height = k_enamel(q, tone=0.95, chips=0.3, grm=0.2)
    col, rough = grime(col, rough, 0.4 * (1 - sm(0.0, 0.05, q.u)) * (0.5 + q.n(N2)))
    return col, rough, metal, height


def k_edge(q):
    col, rough, metal, height = enamel(q, tone=0.95)
    mk = sm(0.55, 0.75, q.n(N3) * 0.6 + q.n(N2) * 0.4)
    return chip(q, col, rough, metal, height, mk * 0.8, bright=0.7)


def k_top(q):
    col, rough, metal, height = enamel(q)
    dust = np.clip(0.62 + 0.30 * (q.n(N1) - 0.5) + 0.22 * (q.n(N2) - 0.5) + 0.1 * (q.n(N4) - 0.5), 0, 0.95)
    # der esker har stått er det mindre støv
    for _ in range(int(1 + q.w * q.h * 7)):
        cu, cv = q.rng.random() * q.w, q.rng.random() * q.h
        bw, bh = 0.12 + 0.2 * q.rng.random(), 0.1 + 0.12 * q.rng.random()
        a = q.rng.normal(0, 0.12)
        uu = (q.u - cu) * math.cos(a) + (q.v - cv) * math.sin(a)
        vv = -(q.u - cu) * math.sin(a) + (q.v - cv) * math.cos(a)
        box = (1 - sm(bw / 2 - 0.012, bw / 2 + 0.004, np.abs(uu))) * (1 - sm(bh / 2 - 0.012, bh / 2 + 0.004, np.abs(vv)))
        dust = dust * (1 - 0.32 * box)
    drag = q.lines(q.w * q.h * 160, 0.04, 0.3, 0.0, 1.5, 2, blur=1.2)
    dust = np.clip(dust * (1 - 0.45 * drag), 0, 1)
    for (v0, v1, tag) in q.meta.get('bands', []):
        if tag == 'edge':
            b = (q.v >= v0 - 1e-6) & (q.v <= v1 + 1e-6)
            dust[b] *= 0.15
            mk = sm(0.70, 0.8, q.n(N3) * 0.7 + q.n(N4) * 0.3) * sm(0.5, 0.7, q.n(N2))
            c2, r2, m2, h2 = chip(q, col, rough, metal, height, mk * 0.7, bright=0.5)
            col[b] = c2[b]; rough[b] = r2[b]; metal[b] = m2[b]; height[b] = h2[b]
    col = mix(col, DUST[None, None, :] * np.ones_like(col), dust * 0.8)
    rough = mix(rough, 0.92, dust)
    return col, rough, metal, height


def k_screw(q):
    S = q.w
    r = np.hypot(q.u - S / 2, q.v - S / 2) / (S / 2)
    col = np.zeros((q.H, q.W, 3), np.float32) + np.array([0.56, 0.55, 0.51], np.float32) * (0.85 + 0.3 * q.n(N3))[..., None]
    rough = 0.42 + 0.2 * q.n(N3)
    metal = np.ones_like(rough)
    cross = ((np.abs(q.u - S / 2) < S * 0.045) | (np.abs(q.v - S / 2) < S * 0.045)) & (r < 0.42)
    col[cross] = 0.06; metal[cross] = 0.2; rough[cross] = 0.8
    rim = sm(0.62, 0.9, r)
    col = mix(col, RUST[None, None, :] * np.ones_like(col), rim * 0.5)
    metal = metal * (1 - 0.6 * rim)
    return col, rough, metal, np.zeros_like(rough)


KIND = dict(deck=k_deck, strip=k_strip, under=k_under, kick=k_kick, side=k_side, peg=k_peg, slot=k_slot, dark=k_dark,
            enamel=k_enamel, bracket=k_bracket, edge=k_edge, top=k_top, screw=k_screw)

for key in sorted(PL):
    q = P(key)
    col, rough, metal, height = KIND[q.kind](q)
    q.put(col, rough, metal, height, bump=2.0)

nz = np.ones_like(NX)
ln = np.sqrt(NX * NX + NY * NY + 1)
nx, ny, nz = NX / ln, NY / ln, nz / ln


def save(arr, name, mode):
    a = np.flipud(np.clip(arr, 0, 1))
    im = Image.fromarray((a * 255 + 0.5).astype(np.uint8), mode)
    if '--half' in sys.argv:
        im = im.resize((T // 2, T // 2), Image.LANCZOS)
    im.save(OUT + '/' + name, optimize=False)


save(BC, 'T_CalicheLift_Gondola_BC.png', 'RGB')
save(np.dstack([nx * 0.5 + 0.5, ny * 0.5 + 0.5, nz * 0.5 + 0.5]), 'T_CalicheLift_Gondola_N.png', 'RGB')        # OpenGL, +Y
save(np.dstack([nx * 0.5 + 0.5, -ny * 0.5 + 0.5, nz * 0.5 + 0.5]), 'T_CalicheLift_Gondola_N_DX.png', 'RGB')    # DirectX, -Y (Unreal)
save(RO, 'T_CalicheLift_Gondola_R.png', 'L')
save(ME, 'T_CalicheLift_Gondola_M.png', 'L')
print('malt', len(PL), 'lapper,', '%.0f px/m' % PXM, 'gj.snitt BC', BC.reshape(-1, 3).mean(0).round(3), 'ruhet', RO.mean().round(3))
