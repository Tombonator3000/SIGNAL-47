"""Maler kartene til dørfamilien inn i feltene fra doors_spec.py (numpy og Pillow, vanlig Python, ikke Blender).

  <venv>/bin/python paint_doors.py UTMAPPE [Front Wood Steel WireGlass]

Skriver T_CalicheLift_Door<Sett>_BC/_N/_N_DX/_R/_M.png og T_CalicheLift_DoorWireGlass_BC.png (RGBA) og paint_report.json.
Hvert felt vet hvor det sitter på døra (høyde over gulvet, avstand fra låskanten), så slitasjen legges der årsaken er:
håndfett rundt knotten, avskallet maling på låskanten, støvelmerker nederst, kjerrestriper i karmen, sol og støv ute.
Fast frø per felt (crc32 av feltnavnet), så to kjøringer gir samme kart.
"""
import json
import math
import sys
import zlib
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import doors_spec as S

PAD = 4
FONT_B = '/usr/share/fonts/opentype/urw-base35/NimbusSans-Bold.otf'
FONT_N = '/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf'
FONT_M = '/usr/share/fonts/opentype/urw-base35/NimbusMonoPS-Bold.otf'

BROWN = np.array([0.315, 0.215, 0.150], np.float32)
BROWN_FRAME = np.array([0.255, 0.172, 0.122], np.float32)
PRIMER_CREAM = np.array([0.76, 0.72, 0.63], np.float32)
PRIMER_RED = np.array([0.43, 0.20, 0.14], np.float32)
WOOD = np.array([0.60, 0.47, 0.32], np.float32)
STEEL = np.array([0.34, 0.34, 0.35], np.float32)
GREY = np.array([0.245, 0.265, 0.27], np.float32)
GREY_SUN = np.array([0.37, 0.39, 0.385], np.float32)
ALU = np.array([0.69, 0.705, 0.71], np.float32)
CHROME = np.array([0.82, 0.82, 0.83], np.float32)
BRASS = np.array([0.69, 0.54, 0.31], np.float32)
SS = np.array([0.62, 0.62, 0.60], np.float32)
GALV = np.array([0.58, 0.60, 0.61], np.float32)
DIRT = np.array([0.16, 0.13, 0.10], np.float32)
DUST = np.array([0.60, 0.53, 0.43], np.float32)      # caliche
RUST = np.array([0.36, 0.17, 0.08], np.float32)
RUBBER = np.array([0.05, 0.05, 0.05], np.float32)


def rng_for(key):
    return np.random.default_rng(zlib.crc32(key.encode()))


def noise(h, w, cy, cx, r, octv=3):
    """Verdistøy 0..1 med cellestørrelse (cy, cx) i piksler; ulike tall gir striper."""
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    for o in range(octv):
        ay, ax = max(1.5, cy / 2 ** o), max(1.5, cx / 2 ** o)
        gh, gw = int(h / ay) + 3, int(w / ax) + 3
        g = r.random((gh, gw), dtype=np.float32)
        im = Image.fromarray(g).resize((int(math.ceil(gw * ax)), int(math.ceil(gh * ay))), Image.BICUBIC)
        out += np.asarray(im)[:h, :w] * amp
        tot += amp
        amp *= 0.5
    return np.clip(out / tot, 0, 1)


def sstep(a, b, x):
    t = np.clip((x - a) / (b - a + 1e-12), 0, 1)
    return t * t * (3 - 2 * t)


def lerp(a, b, t):
    return a + (b - a) * t[..., None]


class Ctx:
    def __init__(self, rect):
        self.r = rect
        self.w, self.h = rect.w + 2 * PAD, rect.h + 2 * PAD
        self.ppm = float(rect.ppm)
        self.rng = rng_for(rect.key)
        y, x = np.mgrid[0:self.h, 0:self.w].astype(np.float32)
        self.X, self.Y = x - PAD + 0.5, y - PAD + 0.5
        self.xm, self.ym = self.X / self.ppm, self.Y / self.ppm
        self.bc = np.zeros((self.h, self.w, 3), np.float32)
        self.H = np.zeros((self.h, self.w), np.float32)      # høyde i meter
        self.R = np.full((self.h, self.w), 0.5, np.float32)
        self.M = np.zeros((self.h, self.w), np.float32)
        self.p = rect.params
        # avstand til feltets kanter i meter
        self.dl, self.dr = np.maximum(self.xm, 0), np.maximum(rect.w / self.ppm - self.xm, 0)
        self.dt, self.db = np.maximum(self.ym, 0), np.maximum(rect.h / self.ppm - self.ym, 0)
        self.de = np.minimum(np.minimum(self.dl, self.dr), np.minimum(self.dt, self.db))

    def chan(self, i, default=1.0):
        f = self.r.frame
        if f is None:
            return np.full((self.h, self.w), default, np.float32)
        return (f[0][i] + self.X * f[1][i] + self.Y * f[2][i]).astype(np.float32)

    def n(self, cell_m, aspect=1.0, octv=3):
        c = max(1.5, cell_m * self.ppm)
        return noise(self.h, self.w, c * aspect, c, self.rng, octv)

    def mm(self, v):
        return v * 0.001


def strokes(c, n, y0, y1, length, width, dark=0.6, blur=1.2, ang=0.5, x0=0.0, x1=None):
    """n korte streker (støvler, kjerrer) mellom høydene y0..y1 (meter fra feltets topp); gir en maske 0..1."""
    im = Image.new('L', (c.w, c.h), 0)
    d = ImageDraw.Draw(im)
    x1 = c.r.w / c.ppm if x1 is None else x1
    for _ in range(n):
        x, y = c.rng.uniform(x0, x1) * c.ppm + PAD, c.rng.uniform(y0, y1) * c.ppm + PAD
        l, a = c.rng.uniform(0.3, 1.0) * length * c.ppm, c.rng.uniform(-ang, ang)
        d.line([(x, y), (x + l * math.cos(a), y + l * math.sin(a))], fill=int(255 * c.rng.uniform(0.4, 1.0) * dark), width=max(1, int(c.rng.uniform(0.5, 1.0) * width * c.ppm)))
    return np.asarray(im.filter(ImageFilter.GaussianBlur(blur)), np.float32) / 255.0


def smears(c, long_m, short_m, thr=0.62, horiz=True, soft=0.14):
    """Avlange flekker (gummihæl, kjerrehjørne, slepestriper) som terskel på strukket støy; rolig mellom flekkene."""
    a, b = max(1.5, long_m * c.ppm), max(1.5, short_m * c.ppm)
    f = noise(c.h, c.w, b, a, c.rng, 2) if horiz else noise(c.h, c.w, a, b, c.rng, 2)
    g = noise(c.h, c.w, 4 * a, 4 * a, c.rng, 1)
    return sstep(thr, thr + soft, f * 0.8 + g * 0.2)


def disc(c, x_m, y_m, r_m):
    return np.hypot(c.xm - x_m, c.ym - y_m) / r_m


def screw(c, x_m, y_m, r_m=0.0035, col=None, slot_ang=None):
    d = disc(c, x_m, y_m, r_m)
    m = d < 1
    a = c.rng.uniform(0, math.pi) if slot_ang is None else slot_ang
    s = np.abs((c.xm - x_m) * math.sin(a) - (c.ym - y_m) * math.cos(a)) < r_m * 0.16
    col = STEEL * 1.5 if col is None else col
    c.bc[m] = col * (0.75 + 0.25 * (1 - d[m, None]))
    c.M[m], c.R[m] = 1.0, 0.35
    c.H[m] += 0.0004 * (1 - d[m] ** 2)
    c.bc[m & s] *= 0.35
    c.H[m & s] -= 0.0003
    ring = (d >= 1) & (d < 1.35)
    c.bc[ring] *= 0.72


def enamel(c, base, primer, under, under_metal, rough=0.48, chip=1.0, extra=None, thr=0.80, strokes_dir='v'):
    """Penselstrøket emalje med avskalling: grunning i randen, bart underlag i kjernen. Returnerer avskallingsmasken."""
    big = c.n(0.30)
    col = base[None, None, :] * (0.90 + 0.20 * big[..., None])
    cy, cx = (0.08, 0.0018) if strokes_dir == 'v' else (0.0018, 0.08)
    st = noise(c.h, c.w, max(1.5, cy * c.ppm), max(1.5, cx * c.ppm), c.rng, 2)
    col *= (0.965 + 0.07 * st[..., None])
    c.H += 0.00006 * (st - 0.5) + 0.00003 * (noise(c.h, c.w, 2.0, 2.0, c.rng, 1) - 0.5)
    f = (c.n(0.007, octv=3) * 0.75 + c.n(0.045, octv=2) * 0.25) * 0.86      # alene når den aldri terskelen: store flater er rolige
    w = np.zeros_like(f) if extra is None else extra
    field = f + chip * w
    ring = sstep(thr - 0.015, thr + 0.005, field)
    core = sstep(thr + 0.045, thr + 0.065, field)
    col = lerp(col, primer[None, None, :] * (0.85 + 0.3 * c.n(0.01)[..., None]), ring)
    un = under[None, None, :] * (0.8 + 0.4 * c.n(0.004)[..., None])
    col = lerp(col, un, core)
    c.bc[:] = col
    c.R[:] = rough + 0.10 * (big - 0.5) + 0.25 * ring - (0.15 if under_metal else -0.1) * core
    c.M[:] = under_metal * core
    c.H -= 0.00016 * ring + 0.00008 * core
    return ring


def metal(c, base, rough, aniso='v', amount=1.0, scratch=20):
    cy, cx = (0.12, 0.0008) if aniso == 'v' else (0.0008, 0.12)
    st = noise(c.h, c.w, max(1.5, cy * c.ppm), max(1.5, cx * c.ppm), c.rng, 2)
    big = c.n(0.12)
    c.bc[:] = base[None, None, :] * (0.88 + 0.16 * st[..., None] * amount + 0.08 * (big[..., None] - 0.5))
    c.R[:] = rough + 0.16 * (st - 0.5) * amount + 0.10 * (big - 0.5)
    c.M[:] = 1.0
    c.H += 0.00002 * (st - 0.5)
    if scratch:
        s = smears(c, 0.03, 0.0007, 0.74, horiz=aniso != 'v', soft=0.06) * min(1.0, scratch / 20.0)
        c.bc *= (1 + 0.10 * s[..., None])
        c.R -= 0.10 * s
        c.H -= 0.00004 * s


def grime(c, amount, col=DIRT, rough=0.85):
    a = np.clip(amount, 0, 1)
    colf = col if getattr(col, 'ndim', 1) == 3 else np.asarray(col, np.float32)[None, None, :]
    c.bc[:] = c.bc + (colf - c.bc) * a[..., None]
    c.R[:] = c.R + (rough - c.R) * a
    c.M[:] = c.M * (1 - a)


# ---------- treblad og stålblad ----------
def leaf_face(c, fam, ext=False):
    L, U = c.chan(0), c.chan(2)
    face = c.p.get('face')
    pull = face == '+1'
    base, primer, under, um = (BROWN, PRIMER_CREAM, WOOD, 0.0) if fam == 'wood' else (GREY, PRIMER_RED, STEEL, 1.0)
    if face in ('+1', '-1'):
        latch = np.exp(-L / 0.010) * (0.25 + 0.75 * np.exp(-((U - 1.08) / 0.22) ** 2)) + 0.5 * np.exp(-U / 0.03) * np.exp(-L / 0.25) + 0.22 * np.exp(-U / 0.012)
        cart = 0.0
        if fam == 'steel':      # traller og kasser skraper i 0,2 til 0,95 m
            cart = 0.20 * smears(c, 0.22, 0.004, 0.66) * sstep(0.15, 0.3, U) * sstep(1.0, 0.8, U)
        enamel(c, GREY_SUN if ext else base, primer, under, um, rough=0.72 if ext else 0.46, extra=0.42 * latch + (cart * 0.5 if ext else cart))
        if ext:     # sol, regnstriper, støv nederst, rust fra bunnfalsen
            chalk = c.n(0.5)
            c.bc *= (0.92 + 0.16 * chalk[..., None])
            run = noise(c.h, c.w, 0.5 * c.ppm, 0.012 * c.ppm, c.rng, 2)
            c.bc *= (1 - 0.07 * sstep(0.6, 0.95, run) * sstep(2.05, 1.2, U))[..., None]
            grime(c, 0.75 * np.exp(-U / 0.16) * (0.5 + 0.8 * c.n(0.06)) + 0.10 * c.n(0.2), DUST, 0.9)
            drip = noise(c.h, c.w, 0.10 * c.ppm, 0.006 * c.ppm, c.rng, 2)
            rust = sstep(0.62, 0.9, c.n(0.012) * 0.6 + 0.75 * np.exp(-U / 0.018) + 0.25 * drip * np.exp(-U / 0.05))
            grime(c, 0.7 * rust * np.exp(-U / 0.06), RUST * 0.8, 0.9)
            stencil(c, 'KEEP CLEAR', 0.737, 2.09 - 1.58, 0.085, alpha=0.5)
        else:
            # håndfett rundt grepet og der håndflaten skyver
            g = np.exp(-(((L - 0.087) / 0.11) ** 2 + ((U - 1.12) / 0.17) ** 2))
            if not pull:
                g = np.maximum(g, 0.8 * np.exp(-(((L - 0.16) / 0.16) ** 2 + ((U - 1.33) / 0.20) ** 2)))
            g *= 0.35 + 1.1 * c.n(0.02) * c.n(0.006)
            c.bc *= (1 - 0.16 * np.clip(g, 0, 1))[..., None]
            c.R -= 0.24 * np.clip(g, 0, 1)
            # støvler og mopp nederst
            sc = smears(c, 0.07, 0.010, 0.60 if not pull else 0.68) * np.exp(-np.maximum(U - 0.03, 0) / (0.13 if not pull else 0.08))
            c.bc *= (1 - 0.45 * sc)[..., None]
            c.R += 0.15 * sc
            grime(c, 0.45 * np.exp(-U / 0.07) * (0.4 + c.n(0.05)), DIRT)
            if fam == 'steel':      # rust i bunnfalsen og små bulker
                grime(c, 0.7 * sstep(0.6, 0.85, c.n(0.02) + np.exp(-U / 0.02)) * np.exp(-U / 0.05), RUST, 0.9)
                c.H -= 0.0009 * sstep(0.74, 0.9, c.n(0.09, octv=2)) * sstep(1.3, 0.3, U)
        c.bc *= (0.30 + 0.70 * sstep(0.0, 0.007, U))[..., None]       # skyggefuge mot gulvet
        c.R += 0.3 * (1 - sstep(0.0, 0.007, U))
    elif face == '-0':      # låskanten: stolpen med fallen, mye avskalling der hånda og karmen tar
        Sx = c.xm - S.T_SLAB / 2
        w = 0.10 + 0.75 * np.exp(-((U - 1.08) / 0.16) ** 2) + 0.6 * np.exp(-U / 0.05)
        enamel(c, base, primer, under, um, extra=0.26 * w + 0.16 * np.exp(-c.de / 0.003), thr=0.83)
        plate = (np.abs(Sx) < 0.0125) & (np.abs(U - 1.07) < 0.0285)
        pc = BRASS[None, None, :] * (0.8 + 0.3 * c.n(0.004)[..., None])
        c.bc[plate], c.M[plate], c.R[plate] = pc[plate], 1.0, 0.35
        bolt = (np.abs(Sx + 0.001) < 0.007) & (np.abs(U - 1.07) < 0.011)
        c.bc[bolt] *= 0.55
        c.H[bolt] += 0.0008
        c.H[plate] += 0.0002
        for du in (-0.022, 0.022):
            screw(c, S.T_SLAB / 2, 2.09 - (1.07 + du), 0.003, BRASS)
    elif face == '+0':      # hengselkanten: tre hengselblad på trekksiden
        Sx = c.xm - S.T_SLAB / 2
        enamel(c, base, primer, under, um, extra=0.25 * np.exp(-c.de / 0.004))
        for u in (0.25, 1.045, 1.84):
            leafm = (np.abs(U - u) < 0.057) & (np.abs(Sx) < 0.0225)
            hc = STEEL[None, None, :] * (1.1 + 0.4 * c.n(0.006)[..., None])
            c.bc[leafm] = lerp(hc, c.bc, 0.35 * (c.n(0.01) > 0.6).astype(np.float32))[leafm]
            c.M[leafm], c.R[leafm] = 0.9, 0.45
            for du in (-0.04, 0.0, 0.04):
                screw(c, S.T_SLAB / 2 + 0.004, 2.09 - (u + du), 0.0032)
    else:                   # toppen og lysåpningens false: maling med støv
        enamel(c, base, primer, under, um, strokes_dir='h', extra=0.2 * np.exp(-c.de / 0.004))
        if face == '+2':
            grime(c, 0.55 * (0.5 + 0.5 * c.n(0.03)), np.array([0.45, 0.43, 0.40], np.float32), 0.95)


def stencil(c, text, x_m, y_m, h_m, alpha=0.6):
    f = ImageFont.truetype(FONT_N, max(8, int(h_m * c.ppm)))
    im = Image.new('L', (c.w, c.h), 0)
    d = ImageDraw.Draw(im)
    bb = d.textbbox((0, 0), text, font=f)
    d.text((x_m * c.ppm + PAD - (bb[2] - bb[0]) / 2 - bb[0], y_m * c.ppm + PAD - (bb[3] - bb[1]) / 2 - bb[1]), text, fill=255, font=f)
    m = np.asarray(im, np.float32) / 255.0 * alpha * (0.45 + 0.7 * c.n(0.02))
    c.bc[:] = lerp(c.bc, np.array([0.80, 0.79, 0.74], np.float32)[None, None, :] * np.ones_like(c.bc), np.clip(m, 0, 1))


def frame_paint(c, fam):
    """Karmprofilen brettet ut: x er omkretsen, y er høyden (stolper) eller lengden (overligger)."""
    base, primer, under = (BROWN_FRAME, PRIMER_RED, STEEL) if fam == 'wood' else (GREY * 0.92, PRIMER_RED, STEEL)
    corners = c.p['corners']
    s = c.xm
    dc = np.min(np.stack([np.abs(s - k) for k in corners[1:-1]]), 0)
    member = c.p.get('member')
    top = c.p.get('top', True)
    U = (c.p['kref'] - c.ym) if (member != 'head') else np.full_like(s, 2.1)
    low = np.exp(-np.maximum(U, 0) / 0.5)
    cart = 0.22 * smears(c, 0.05, 0.012, 0.66, horiz=False) * sstep(1.1, 0.8, U) * sstep(0.05, 0.2, U) if member != 'head' else 0.0
    enamel(c, base, primer, under, 1.0, rough=0.5, extra=0.38 * np.exp(-dc / 0.0035) * (0.35 + low) + cart, thr=0.82)
    if member != 'head':
        grime(c, 0.5 * np.exp(-np.maximum(U, 0) / 0.06) * (0.4 + c.n(0.04)), DIRT)
        stop_end = corners[4]
        yU = lambda u: c.p['kref'] - u
        if member == 'latch':       # sluttstykket i falsen, 24,5 mm fra stopplista, og tre gummidempere på stopplista
            pl = (np.abs(s - (stop_end - 0.0245)) < 0.016) & (np.abs(U - 1.07) < 0.032)
            pc = BRASS[None, None, :] * (0.75 + 0.35 * c.n(0.004)[..., None])
            c.bc[pl], c.M[pl], c.R[pl] = pc[pl], 1.0, 0.38
            c.H[pl] += 0.0002
            hole = (np.abs(s - (stop_end - 0.0245)) < 0.008) & (np.abs(U - 1.07) < 0.014)
            c.bc[hole], c.M[hole], c.R[hole] = 0.02, 0.0, 0.9
            c.H[hole] -= 0.002
            for du in (-0.025, 0.025):
                screw(c, stop_end - 0.0245, yU(1.07 + du), 0.003, BRASS)
            for u in (0.35, 1.045, 1.75):
                d = disc(c, stop_end + 0.0095, yU(u), 0.005)
                c.bc[d < 1], c.M[d < 1], c.R[d < 1] = 0.04, 0.0, 0.9
                c.H[d < 1] += 0.0006
        else:                       # hengselbladene i falsen
            for u in (0.25, 1.045, 1.84):
                hm = (s > stop_end - 0.047) & (s < stop_end - 0.004) & (np.abs(U - u) < 0.057)
                hc = STEEL[None, None, :] * (1.1 + 0.4 * c.n(0.006)[..., None])
                c.bc[hm] = lerp(hc, c.bc, 0.4 * (c.n(0.012) > 0.55).astype(np.float32))[hm]
                c.M[hm], c.R[hm] = 0.9, 0.45
                for du in (-0.04, 0.0, 0.04):
                    screw(c, stop_end - 0.022, yU(u + du), 0.0032)
    else:
        grime(c, 0.12 * c.n(0.1), DIRT)


# ---------- beslag ----------
def chrome_part(c, polish=None, base=CHROME, under=BRASS, rough=0.14, ext=False, around=True):
    metal(c, base, rough, 'v' if c.r.h > c.r.w else 'h', 0.3, scratch=12)
    if polish is not None:      # hendene har slitt kromen ned til messing på ett sted
        length = c.r.h / c.ppm
        along = np.exp(-((c.ym / length - polish) / 0.24) ** 2)
        rnd = np.exp(-(((c.xm / (c.r.w / c.ppm)) - 0.5) / 0.36) ** 2) if around else 1.0
        wear = sstep(0.42, 0.75, along * rnd * (0.55 + 0.9 * c.n(0.012)))
        c.bc[:] = lerp(c.bc, (under * 0.55 + base * 0.45)[None, None, :] * (0.9 + 0.2 * c.n(0.006)[..., None]), wear * 0.85)
        c.R[:] = c.R - 0.05 * wear + 0.10 * sstep(0.2, 0.42, along * rnd) * (1 - wear)
    pit = sstep(0.80 if ext else 0.87, 0.93, c.n(0.0025, octv=2))
    grime(c, pit * 0.8, RUST * 0.9 if ext else DIRT, 0.7)
    ends = np.exp(-np.minimum(c.dt, c.db) / 0.012)
    grime(c, 0.45 * ends * (0.4 + c.n(0.01)), DIRT)


def knob(c):
    """Dreid knott, y langs profilen: rosett (0-10 mm), hals, kule. Krom slitt til messing på kula."""
    metal(c, CHROME, 0.14, 'h', 0.25, scratch=10)
    s = c.ym
    ball = sstep(0.030, 0.040, s) * sstep(0.075, 0.062, s)
    wear = sstep(0.62, 0.9, ball * (0.5 + 0.9 * c.n(0.008)))
    c.bc[:] = lerp(c.bc, (BRASS * 0.6 + CHROME * 0.4)[None, None, :] * (0.9 + 0.2 * c.n(0.004)[..., None]), wear * 0.8)
    grime(c, 0.6 * sstep(0.022, 0.012, s) * sstep(0.008, 0.012, s) * (0.5 + c.n(0.006)), DIRT)        # skitt i halsen
    slop = sstep(0.0035, 0.0, s) * (c.n(0.006) > 0.42)      # malingssøl på rosettkanten
    c.bc[:] = lerp(c.bc, BROWN[None, None, :] * np.ones_like(c.bc), slop.astype(np.float32))
    c.M[:] *= 1 - slop
    c.R[:] += 0.3 * slop
    tip = s > 0.0915
    c.bc[tip] *= 0.45
    c.R[tip] += 0.2


def plate(c, base=SS, kick=False, galv=False, ext=False):
    metal(c, base, 0.36 if not galv else 0.5, 'h' if kick else 'v', 0.45 if galv else 1.0, scratch=40 if kick else 14)
    if galv:
        sp = noise(c.h, c.w, 0.018 * c.ppm, 0.018 * c.ppm, c.rng, 1)
        c.bc *= (0.93 + 0.14 * np.round(sp * 4)[..., None] / 4)
        c.M[:] = 0.85
    if kick:
        hgt = c.r.h / c.ppm
        sc = smears(c, 0.09, 0.012, 0.62, soft=0.2) * (0.12 + 0.88 * np.exp(-c.db / 0.075))
        c.bc *= (1 - 0.42 * sc)[..., None]
        c.R += 0.25 * sc
        c.M *= 1 - 0.7 * sc
        dent = sstep(0.70, 0.9, c.n(0.06, octv=2))
        c.H -= 0.0012 * dent
        if galv:
            sl = strokes(c, 50, 0.02, hgt * 0.8, 0.5, 0.003, 1.0, 0.7, ang=0.06)
            c.bc *= (1 + 0.35 * sl)[..., None]
            c.R -= 0.18 * sl
        grime(c, 0.55 * np.exp(-c.db / 0.05) * (0.4 + c.n(0.05)), DUST if ext else DIRT)
        x = 0.012
        while x < c.r.w / c.ppm - 0.006:
            for y in (0.012, hgt - 0.012):
                screw(c, x, y, 0.0035)
            x += 0.148
        for x in (0.012,):
            screw(c, x, hgt / 2, 0.0035)
    else:
        grime(c, 0.4 * np.exp(-c.de / 0.003) * (0.3 + c.n(0.01)), DIRT)
        if c.p.get('face') in ('+1', '-1') or c.r.n is not None and abs(c.r.n[1]) > 0.9:
            w, h = c.r.w / c.ppm, c.r.h / c.ppm
            if h > 0.08:
                for y in (0.010, h - 0.010):
                    screw(c, w / 2, y, 0.0032)
            if 0.15 < h < 0.25 and w < 0.06:     # nøkkelsylinder i langskiltet under vrideren
                d = disc(c, w / 2, 0.150, 0.011)
                m = d < 1
                c.bc[m] = (BRASS * (0.7 + 0.3 * (1 - d[m, None])))
                c.R[m] = 0.3
                key = m & (np.abs(c.xm - w / 2) < 0.0012) & (np.abs(c.ym - 0.150) < 0.006)
                c.bc[key] = 0.03
                c.H[m] += 0.0006 * (1 - d[m] ** 2)
    if ext:
        grime(c, 0.22 * sstep(0.80, 0.95, c.n(0.006)) * (0.3 + 0.7 * np.exp(-c.db / 0.06)), RUST, 0.8)


def louvre(c, blade):
    enamel(c, BROWN, PRIMER_CREAM, STEEL, 1.0, strokes_dir='h', extra=0.12 * np.exp(-c.de / 0.003), thr=0.84)
    if blade:       # lo og støv på bladenes overside, mest innerst
        lip = c.p.get('lip', 0.02)
        d = sstep(0.78, 0.92, c.n(0.004, octv=2) * 0.6 + 0.4 * sstep(lip, 0.0, c.ym)) + 0.18 * sstep(lip * 0.7, 0.0, c.ym)
        grime(c, 0.55 * d, np.array([0.50, 0.47, 0.42], np.float32), 0.95)
        c.bc *= (0.50 + 0.50 * sstep(0.0, lip * 0.55, c.ym))[..., None]       # skyggen fra bladet over
        edge = np.exp(-np.abs(c.ym - lip) / 0.0012)
        c.bc *= (1 + 0.18 * edge)[..., None]
    else:
        grime(c, 0.3 * c.n(0.02), np.array([0.45, 0.42, 0.38], np.float32), 0.9)


def kit(c, fam):
    base, primer = (BROWN, PRIMER_CREAM) if fam == 'wood' else (GREY, PRIMER_RED)
    enamel(c, base, primer, STEEL, 1.0, extra=0.25 * np.exp(-c.de / 0.003), thr=0.83)
    cs = c.p['corners']
    mid = (cs[2] + cs[3]) / 2
    y = 0.06
    while y < c.r.h / c.ppm - 0.03:
        screw(c, mid, y, 0.003)
        y += 0.16


def closer(c):
    big = c.n(0.05)
    c.bc[:] = np.array([0.52, 0.52, 0.50], np.float32)[None, None, :] * (0.9 + 0.2 * big[..., None])
    c.R[:] = 0.5 + 0.2 * (c.n(0.004) - 0.5)
    c.M[:] = 0.55
    c.H += 0.00005 * (c.n(0.002, octv=1) - 0.5)
    chips = sstep(0.78, 0.84, c.n(0.006) + 0.5 * np.exp(-c.de / 0.004))
    c.bc[:] = lerp(c.bc, ALU[None, None, :] * 0.8 * np.ones_like(c.bc), chips)
    U = c.chan(2)
    if c.p.get('face') == '-1':     # forsiden: merkeplate uten tekst, oljesøl som har rent fra enden
        w, h = c.r.w / c.ppm, c.r.h / c.ppm
        pl = (np.abs(c.xm - w * 0.5) < 0.035) & (np.abs(c.ym - h * 0.45) < 0.012)
        c.bc[pl] = np.array([0.10, 0.10, 0.11], np.float32)
        c.H[pl] += 0.0003
        c.R[pl] = 0.35
        oil = np.exp(-((c.xm - w * 0.86) / 0.02) ** 2) * sstep(0.2 * h, h, c.ym) * (0.5 + c.n(0.01, aspect=4))
        grime(c, 0.8 * oil, np.array([0.07, 0.06, 0.05], np.float32), 0.25)
        for x in (0.012, w - 0.012):
            screw(c, x, h / 2, 0.004)
    if c.p.get('face') == '+2':
        grime(c, 0.6 * (0.5 + 0.5 * c.n(0.02)), DUST, 0.95)


def alu(c, kind):
    vert = c.r.h > c.r.w
    metal(c, ALU, 0.40, 'v' if vert else 'h', 0.7, scratch=18)
    U = c.chan(2)
    n = c.r.n
    ext = n is not None and n[1] < -0.5
    ox = sstep(0.84 if ext else 0.90, 0.97, c.n(0.003, octv=2)) * (0.3 + 0.7 * c.n(0.15))       # hvit oksid i prikker, i flekker
    c.bc[:] = lerp(c.bc, np.array([0.78, 0.78, 0.76], np.float32)[None, None, :] * np.ones_like(c.bc), ox * 0.5)
    c.R += 0.3 * ox
    c.M *= 1 - 0.6 * ox
    if kind == 'alu':
        if ext and c.r.h / c.ppm > 0.3:
            run = noise(c.h, c.w, 0.4 * c.ppm, 0.006 * c.ppm, c.rng, 2)
            c.bc *= (1 - 0.14 * sstep(0.5, 0.9, run))[..., None]
        if c.p.get('latch') and n is not None and abs(n[1]) > 0.5:      # hender på låsstolpen, begge sider
            g = np.exp(-((U - 1.12) / 0.22) ** 2) * (0.5 + c.n(0.02))
            c.bc *= (1 - 0.22 * np.clip(g, 0, 1))[..., None]
            c.R -= 0.14 * np.clip(g, 0, 1)
        if c.p.get('bottom'):
            hgt = c.r.h / c.ppm
            sc = smears(c, 0.07, 0.010, 0.58 if ext else 0.66) * (0.3 + 0.7 * np.exp(-c.db / 0.10))
            c.bc *= (1 - 0.5 * sc)[..., None]
            c.M *= 1 - 0.6 * sc
            c.R += 0.2 * sc
        grime(c, 0.6 * np.exp(-np.maximum(U - 0.01, 0) / 0.05) * (0.4 + c.n(0.04)), DUST if ext else DIRT)
        grime(c, 0.35 * np.exp(-c.de / 0.0025) * (0.3 + c.n(0.01)), DIRT)
    elif kind == 'bead':
        g0, g1 = c.p.get('gasket', (0, 0))
        gm = ((c.xm >= g0 - 0.0005) & (c.xm <= g1 + 0.0005)).astype(np.float32)
        grime(c, gm, RUBBER * (0.8 + 0.6 * c.n(0.003)[..., None]), 0.8)
        grime(c, 0.4 * np.exp(-np.abs(c.xm - (g0 if g0 > 0.01 else g1)) / 0.002) * (0.3 + c.n(0.02)), DIRT)
    elif kind == 'frame':
        cs = c.p['corners']
        member = c.p.get('member')
        Uu = (c.p['kref'] - c.ym) if member != 'head' else np.full_like(c.xm, 2.2)
        dc = np.min(np.stack([np.abs(c.xm - k) for k in cs[1:-1]]), 0)
        grime(c, 0.4 * np.exp(-dc / 0.002) * (0.3 + c.n(0.02)), DIRT)
        run = noise(c.h, c.w, 0.5 * c.ppm, 0.008 * c.ppm, c.rng, 2)
        c.bc *= (1 - 0.14 * sstep(0.5, 0.9, run))[..., None]
        grime(c, 0.7 * np.exp(-np.maximum(Uu, 0) / 0.09) * (0.4 + c.n(0.05)), DUST, 0.9)
        caulk = sstep(cs[-1] - 0.012, cs[-1] - 0.006, c.xm)      # fugemasse mot stukkaturen
        grime(c, 0.9 * caulk, np.array([0.55, 0.52, 0.46], np.float32) * (0.85 + 0.3 * c.n(0.01)[..., None]), 0.85)
        c.H += 0.0012 * caulk * (0.6 + 0.8 * c.n(0.008))
        if member == 'latch':       # sluttstykke i stopplistas fals
            pl = (np.abs(c.xm - 0.0525) < 0.014) & (np.abs(Uu - 0.80) < 0.04)
            c.bc[pl] *= 0.8
            hole = (np.abs(c.xm - 0.0525) < 0.007) & (np.abs(Uu - 0.80) < 0.016)
            c.bc[hole], c.M[hole], c.R[hole] = 0.02, 0.0, 0.9
    elif kind == 'saddle':
        cs = c.p['corners']
        rib = 0.5 + 0.5 * np.cos((c.xm - cs[1]) / 0.0055 * 2 * math.pi)
        top = ((c.xm > cs[1]) & (c.xm < cs[2])).astype(np.float32)
        c.H += 0.0008 * rib * top
        length = c.r.h / c.ppm
        walk = np.exp(-((c.ym / length - 0.5) / 0.28) ** 2)
        grime(c, top * (1 - rib) * (0.85 - 0.5 * walk) * (0.6 + 0.6 * c.n(0.01)), DIRT, 0.9)
        c.R -= 0.12 * walk * rib * top
        grime(c, 0.5 * (1 - top) * (0.4 + c.n(0.02)), DUST, 0.9)
        for f in (0.12, 0.5, 0.88):
            screw(c, (cs[1] + cs[2]) / 2, length * f, 0.004)
    elif kind == 'hinge':
        for f in (0.2, 0.4, 0.6, 0.8):
            ln = np.exp(-((c.ym / (c.r.h / c.ppm) - f) / 0.012) ** 2)
            c.bc *= (1 - 0.6 * ln)[..., None]
            c.H -= 0.0003 * ln
    elif kind == 'sweep':
        hgt = c.r.h / c.ppm
        rub = sstep(0.45, 0.5, c.ym / hgt)
        br = noise(c.h, c.w, 0.02 * c.ppm, 0.0012 * c.ppm, c.rng, 1)
        grime(c, rub, RUBBER * (0.6 + 1.2 * br[..., None]), 0.85)
        grime(c, 0.4 * rub * c.n(0.03), DUST, 0.9)


# ---------- lapper og merker ----------
def text_fit(d, box, text, font_path, fill, pad=0.08):
    x0, y0, x1, y1 = box
    size = int((y1 - y0) * (1 - pad))
    while size > 5:
        f = ImageFont.truetype(font_path, size)
        bb = d.textbbox((0, 0), text, font=f)
        if bb[2] - bb[0] <= (x1 - x0) * (1 - pad) and bb[3] - bb[1] <= (y1 - y0) * (1 - pad):
            break
        size -= 1
    d.text(((x0 + x1) / 2 - (bb[2] - bb[0]) / 2 - bb[0], (y0 + y1) / 2 - (bb[3] - bb[1]) / 2 - bb[1]), text, fill=fill, font=f)


def sticker_art(name, w, h, r):
    paper = (233, 227, 208)
    if name == 'flyer':
        im = Image.new('RGB', (w, h), paper)
        d = ImageDraw.Draw(im)
        d.rectangle([w * 0.06, h * 0.05, w * 0.94, h * 0.95], outline=(40, 40, 40), width=max(1, w // 110))
        rows = (('SEEN LIGHTS?', FONT_B, 0.10, 0.25), ('CALL THE', FONT_M, 0.28, 0.37), ('NIGHT LINE', FONT_B, 0.38, 0.51), ('1420 AM', FONT_B, 0.54, 0.74), ('MIDNIGHT TO FOUR', FONT_M, 0.78, 0.86))
        for t, f, a, b in rows:
            text_fit(d, (w * 0.09, h * a, w * 0.91, h * b), t, f, (28, 28, 30))
        return im
    if name in ('closed', 'open'):
        im = Image.new('RGB', (w, h), (150, 38, 30))
        d = ImageDraw.Draw(im)
        d.rectangle([w * 0.03, h * 0.07, w * 0.97, h * 0.93], outline=(238, 232, 215), width=max(1, h // 28))
        text_fit(d, (w * 0.06, h * 0.12, w * 0.94, h * 0.70), 'CLOSED' if name == 'closed' else 'OPEN', FONT_B, (240, 235, 220))
        text_fit(d, (w * 0.10, h * 0.70, w * 0.90, h * 0.90), 'PLEASE CALL AGAIN' if name == 'closed' else 'COME IN', FONT_N, (240, 235, 220))
        return im
    if name == 'hours':
        im = Image.new('RGB', (w, h), (22, 22, 24))
        text_fit(ImageDraw.Draw(im), (w * 0.03, h * 0.12, w * 0.97, h * 0.88), 'OPEN 6 AM - 10 PM', FONT_B, (236, 232, 220))
        return im
    if name == 'charge':
        im = Image.new('RGB', (w, h), (236, 232, 222))
        d = ImageDraw.Draw(im)
        d.rectangle([0, 0, w, h * 0.30], fill=(28, 58, 120))
        d.rectangle([0, h * 0.30, w, h * 0.40], fill=(214, 120, 30))
        text_fit(d, (w * 0.05, h * 0.02, w * 0.95, h * 0.29), 'MESA CHARGE', FONT_B, (240, 238, 230))
        text_fit(d, (w * 0.08, h * 0.46, w * 0.92, h * 0.92), 'WELCOME HERE', FONT_N, (28, 58, 120))
        return im
    if name == 'chex':
        im = Image.new('RGB', (w, h), (232, 234, 222))
        d = ImageDraw.Draw(im)
        d.rectangle([w * 0.04, h * 0.06, w * 0.96, h * 0.94], outline=(24, 96, 62), width=max(1, h // 16))
        text_fit(d, (w * 0.08, h * 0.12, w * 0.92, h * 0.56), 'TRAVEL CHEX', FONT_B, (24, 96, 62))
        text_fit(d, (w * 0.12, h * 0.58, w * 0.88, h * 0.88), 'ACCEPTED', FONT_N, (24, 96, 62))
        return im
    if name == 'noshirt':
        im = Image.new('RGB', (w, h), (238, 235, 226))
        d = ImageDraw.Draw(im)
        d.rectangle([w * 0.02, h * 0.04, w * 0.98, h * 0.96], outline=(168, 34, 28), width=max(2, h // 22))
        for i, t in enumerate(('NO SHIRT', 'NO SHOES', 'NO SERVICE')):
            text_fit(d, (w * 0.08, h * (0.10 + 0.27 * i), w * 0.92, h * (0.36 + 0.27 * i)), t, FONT_B, (168, 34, 28) if i == 2 else (30, 30, 32))
        return im
    if name == 'thanks':
        im = Image.new('RGB', (w, h), (232, 196, 70))
        d = ImageDraw.Draw(im)
        text_fit(d, (w * 0.04, h * 0.06, w * 0.96, h * 0.60), 'THANK YOU', FONT_B, (150, 34, 28))
        text_fit(d, (w * 0.14, h * 0.60, w * 0.86, h * 0.94), 'COME AGAIN', FONT_N, (60, 40, 30))
        return im
    if name in ('push', 'pull'):
        im = Image.new('RGB', (w, h), (186, 188, 186))
        d = ImageDraw.Draw(im)
        d.rectangle([1, 1, w - 2, h - 2], outline=(40, 40, 42), width=1)
        text_fit(d, (w * 0.08, h * 0.10, w * 0.92, h * 0.90), name.upper(), FONT_B, (26, 26, 28))
        return im
    col = {'back_paper': paper, 'back_black': (30, 30, 32), 'back_white': (222, 218, 205)}[name]
    return Image.new('RGB', (w, h), col)


def sticker(c):
    name = c.r.tag.split(':')[1]
    art = sticker_art(name, c.r.w, c.r.h, c.rng)
    a = np.asarray(art, np.float32) / 255.0
    full = np.pad(a, ((PAD, PAD), (PAD, PAD), (0, 0)), mode='edge')
    if name == 'back_paper':    # trykket skinner svakt gjennom, speilvendt
        ghost = np.asarray(sticker_art('flyer', c.r.w, c.r.h, c.rng), np.float32)[:, ::-1] / 255.0
        full = full * 0.93 + np.pad(ghost, ((PAD, PAD), (PAD, PAD), (0, 0)), mode='edge') * 0.07
    out_facing = c.r.n is not None and c.r.n[1] < 0
    paperlike = name in ('flyer', 'back_paper')
    fade = c.n(0.05)
    if out_facing:      # sola har bleket det som vender ut
        grey = full.mean(2, keepdims=True)
        full = full * 0.72 + grey * 0.18 + 0.10
    if paperlike:
        full *= np.array([1.0, 0.975, 0.90], np.float32)[None, None, :] * (0.93 + 0.1 * fade[..., None])
        crease = np.exp(-(np.abs(c.ym - c.r.h / c.ppm / 2) / 0.0012) ** 2) + np.exp(-(np.abs(c.xm - c.r.w / c.ppm / 2) / 0.0012) ** 2)
        full *= (1 - 0.10 * np.clip(crease, 0, 1))[..., None]
        c.H += -0.00012 * np.clip(crease, 0, 1)
        # limbånd i hjørnene
        w, h = c.r.w / c.ppm, c.r.h / c.ppm
        for tx, ty in ((0.02, 0.012), (w - 0.02, 0.012), (0.02, h - 0.012), (w - 0.02, h - 0.012)):
            tape = (np.abs(c.xm - tx) < 0.026) & (np.abs(c.ym - ty) < 0.010)
            full[tape] = full[tape] * 0.78 + np.array([0.80, 0.72, 0.50], np.float32) * 0.22
            c.R[tape] = 0.25
            c.H[tape] += 0.00008
    c.bc[:] = full * (0.94 + 0.08 * c.n(0.02)[..., None])
    c.R[:] = np.where(c.R == 0.5, 0.80 if paperlike else 0.42, c.R)
    grime(c, 0.25 * np.exp(-c.de / 0.004) * (0.3 + c.n(0.01)), DIRT)
    c.H += 0.00008


def wire_glass(c):
    """Trådglass: grønnlig glass med kvadratisk trådnett på 12,7 mm, støv og fingermerker. Alfa i fjerde kanal."""
    a = 0.30 + 0.25 * sstep(0.45, 0.9, c.n(0.05)) + 0.2 * np.exp(-c.db / 0.05)
    col = np.array([0.36, 0.44, 0.40], np.float32)[None, None, :] * (0.8 + 0.4 * c.n(0.08)[..., None])
    px = 0.0127 * c.ppm
    wx = np.abs(((c.X / px) % 1.0) - 0.5) * px
    wy = np.abs(((c.Y / px) % 1.0) - 0.5) * px
    wire = np.clip(1.3 - np.minimum(wx, wy), 0, 1)
    col = lerp(col, np.array([0.10, 0.10, 0.10], np.float32)[None, None, :] * np.ones_like(col), wire)
    c.bc[:] = col
    c.alpha = np.clip(np.maximum(a, wire), 0, 1)


def paint_rect(c):
    tag, p = c.r.tag, c.p
    fam = p.get('fam', 'wood')
    if tag in ('wpaint', 'spaint'):
        leaf_face(c, fam)
    elif tag == 'spaint_ext':
        leaf_face(c, 'steel', ext=True)
    elif tag in ('wframe', 'sframe'):
        frame_paint(c, fam)
    elif tag in ('wfill', 'sfill'):
        enamel(c, BROWN_FRAME if fam == 'wood' else GREY * 0.92, PRIMER_RED, STEEL, 1.0, extra=0.04, thr=0.86)
        grime(c, 0.25 * c.n(0.05), DIRT)
    elif tag == 'knob':
        knob(c)
    elif tag in ('chrome_bar', 'chrome_pull', 'exit_bar', 'lever'):
        chrome_part(c, p.get('polish'), ext=tag == 'chrome_bar' or bool(p.get('ext')), base=CHROME if tag != 'lever' else CHROME * 0.9,
                    under=BRASS if tag in ('chrome_bar', 'chrome_pull') else STEEL * 1.3, rough=0.14 if tag != 'lever' else 0.28, around=not p.get('cap'))
    elif tag == 'chrome':
        chrome_part(c, None, ext=False)
    elif tag == 'brass_cyl':
        metal(c, BRASS, 0.3, 'h', 0.4, scratch=8)
        grime(c, 0.5 * sstep(0.004, 0.0, c.ym) * (0.4 + c.n(0.004)), DIRT)
        tip = c.ym > 0.0082
        c.bc[tip & (np.abs((c.xm / (c.r.w / c.ppm)) % 0.5 - 0.25) < 0.02)] *= 0.2
    elif tag == 'padlock':
        metal(c, BRASS, 0.32, 'h', 0.6, scratch=30)
        grime(c, 0.4 * np.exp(-c.de / 0.003), DIRT)
    elif tag == 'lever_plate':
        plate(c, SS, ext=bool(p.get('ext')))
    elif tag == 'kick_ss':
        plate(c, SS, kick=bool(p.get('plate')) and p.get('face') == '-1', ext=p.get('part') == 'front')
    elif tag == 'kick_galv':
        plate(c, GALV, kick=p.get('face') == '-1', galv=True)
    elif tag == 'exit_case':
        enamel(c, np.array([0.085, 0.085, 0.09], np.float32), STEEL * 0.9, STEEL * 1.2, 1.0, rough=0.42, extra=0.22 * np.exp(-c.de / 0.004), thr=0.80)
    elif tag in ('louvre', 'louvre_frame'):
        louvre(c, tag == 'louvre')
    elif tag == 'kit':
        kit(c, fam)
    elif tag == 'hinge':
        base = BROWN_FRAME if fam == 'wood' else GREY * 0.92
        enamel(c, base, PRIMER_RED, STEEL * 1.3, 1.0, strokes_dir='h', extra=0.10 + 0.25 * np.exp(-c.de / 0.004), thr=0.82)
        for f in (0.2, 0.4, 0.6, 0.8):
            ln = np.exp(-((c.ym / (c.r.h / c.ppm) - f) / 0.01) ** 2)
            c.bc *= (1 - 0.65 * ln)[..., None]
            c.H -= 0.0003 * ln
    elif tag == 'void':
        c.bc[:] = 0.018
        c.R[:] = 0.95
    elif tag == 'closer':
        closer(c)
    elif tag == 'closer_arm':
        metal(c, STEEL * 0.8, 0.5, 'h', 0.5, scratch=10)
        grime(c, 0.5 * sstep(0.7, 0.9, c.n(0.004)), RUST, 0.8)
    elif tag == 'drip':
        alu(c, 'plain')
    elif tag == 'alu':
        alu(c, 'alu')
    elif tag == 'alu_bead':
        alu(c, 'bead')
    elif tag == 'alu_frame':
        alu(c, 'frame')
    elif tag == 'saddle':
        alu(c, 'saddle')
    elif tag == 'alu_hinge':
        alu(c, 'hinge')
    elif tag == 'sweep':
        alu(c, 'sweep')
    elif tag.startswith('stk:'):
        sticker(c)
    elif tag == 'wire':
        wire_glass(c)
    elif tag == 'none':
        c.bc[:] = 0.05
    else:
        raise KeyError(tag)


def normal_from(H, ppm, strength=1.0):
    gy, gx = np.gradient(H)
    nx, ny = -gx * ppm * strength, gy * ppm * strength       # +v er opp i bildet: OpenGL-grønn
    nz = np.ones_like(nx)
    l = np.sqrt(nx * nx + ny * ny + nz * nz)
    return np.stack([nx / l, ny / l, nz / l], -1)


def paint_atlas(atlas, out):
    W, Hh = atlas.size
    bc = np.zeros((Hh, W, 3), np.float32)
    N = np.zeros((Hh, W, 3), np.float32)
    N[..., 2] = 1.0
    R = np.full((Hh, W), 0.6, np.float32)
    M = np.zeros((Hh, W), np.float32)
    A = np.zeros((Hh, W), np.float32)
    mask = np.zeros((Hh, W), bool)
    acc, cnt = np.zeros(3), 0
    for key in sorted(atlas.rects):
        r = atlas.rects[key]
        c = Ctx(r)
        paint_rect(c)
        arrs = [np.clip(c.bc, 0, 1), c.H, np.clip(c.R, 0.04, 1), np.clip(c.M, 0, 1), getattr(c, 'alpha', np.ones_like(c.H))]
        if r.rot:
            arrs = [np.rot90(a, 1) for a in arrs]
        n = normal_from(arrs[1], r.ppm, 1.6)
        h, w = arrs[1].shape
        x0, y0 = r.x - PAD, r.y - PAD
        sy, sx = slice(max(0, y0), min(Hh, y0 + h)), slice(max(0, x0), min(W, x0 + w))
        ly, lx = slice(sy.start - y0, sy.stop - y0), slice(sx.start - x0, sx.stop - x0)
        bc[sy, sx], N[sy, sx], R[sy, sx], M[sy, sx], A[sy, sx] = arrs[0][ly, lx], n[ly, lx], arrs[2][ly, lx], arrs[3][ly, lx], arrs[4][ly, lx]
        mask[sy, sx] = True
        acc += arrs[0].reshape(-1, 3).sum(0)
        cnt += h * w
    bc[~mask] = acc / max(cnt, 1)      # umalte piksler får settets snittfarge, så mip-nivåene ikke blør svart
    A[~mask] = 0.4
    name = 'T_CalicheLift_Door' + atlas.name
    u8 = lambda a: (np.clip(a, 0, 1) * 255.0 + 0.5).astype(np.uint8)
    files = {}
    if atlas.name == 'WireGlass':
        Image.fromarray(np.dstack([u8(bc), u8(A)])).save(out / (name + '_BC.png'))
        files['base_color'] = name + '_BC.png'
    else:
        Image.fromarray(u8(bc)).save(out / (name + '_BC.png'))
        Image.fromarray(u8(N * 0.5 + 0.5)).save(out / (name + '_N.png'))
        dx = N.copy()
        dx[..., 1] *= -1
        Image.fromarray(u8(dx * 0.5 + 0.5)).save(out / (name + '_N_DX.png'))
        Image.fromarray(u8(R)).save(out / (name + '_R.png'))
        Image.fromarray(u8(M)).save(out / (name + '_M.png'))
        files = {'base_color': name + '_BC.png', 'normal_opengl': name + '_N.png', 'normal_directx': name + '_N_DX.png', 'roughness': name + '_R.png', 'metallic': name + '_M.png'}
    return {'size': [W, Hh], 'rects': len(atlas.rects), 'fill': round(atlas.used, 3), 'files': files}


if __name__ == '__main__':
    out = Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    only = sys.argv[2:]
    atlases, _ = S.build_all()
    report = {}
    rp = out / 'paint_report.json'
    if rp.is_file() and only:
        report = json.loads(rp.read_text())
    for name, atlas in atlases.items():
        if only and name not in only:
            continue
        report[name] = paint_atlas(atlas, out)
        print('malt', name, report[name]['size'], report[name]['rects'], 'felt', flush=True)
    rp.write_text(json.dumps(report, indent=1) + '\n')
