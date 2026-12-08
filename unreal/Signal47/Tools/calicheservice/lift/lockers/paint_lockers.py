"""Maler kartene til garderobeskapene og benken rett i UV-arket (numpy og Pillow, ikke Blender).

  PY=~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python
  $PY paint_lockers.py UTMAPPE

Lager to sett på 2048 px: T_CalicheLift_LockersBlue_{BC,N,N_DX,R,M}.png (verkstedblå, fettete og bulket) og
T_CalicheLift_LockersGreen_* (pauseromsgrågrønn, renere, flere klistremerker). Slitasjen ligger der årsaken er:
riper i buer rundt hengelåsen, fett ved grepet, sparkemerker nederst på døra, rust der gulvvasken står mot sokkelen.
Høydekartet finnes bare her og blir til normalkartet (OpenGL +Y i _N, grønn snudd i _N_DX).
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
import lockers_spec as S

OUT = Path(sys.argv[1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
S.build_all()
A = S.ATLAS
N = S.SIZE
PAD = S.PAD
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
FONT_N = '/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf'

VARIANTS = {
    'Blue': dict(enamel=(0.150, 0.275, 0.470), primer=(0.52, 0.50, 0.47), grease=1.0, dents=1.0, dust=0.6, scratch=1.0, clean=0.0,
                 stickers={'A': [('lobo', -0.045, 1.255, -7)], 'B': [('tape', -0.05, 0.62, -2)], 'C': [('torn', -0.03, 1.22, 8)],
                           'D': [('rattler', -0.035, 1.27, -4)], 'E': [('dust', 0.0, 1.30, 3), ('torn', 0.03, 0.70, -20)], 'F': []}),
    'Green': dict(enamel=(0.435, 0.520, 0.440), primer=(0.60, 0.58, 0.52), grease=0.35, dents=0.5, dust=1.0, scratch=0.6, clean=1.0,
                  stickers={'A': [('heart', -0.03, 1.285, 2)], 'B': [('coyotes', 0.0, 1.335, -3), ('bowl', -0.055, 1.20, 5)], 'C': [('tape', 0.0, 1.665, 1)],
                            'D': [('torn', -0.04, 1.30, 12)], 'E': [], 'F': [('rattler', -0.03, 1.26, 4), ('lobo', -0.06, 0.74, 9)]}),
}


def rng_for(*key):
    return np.random.default_rng(zlib.crc32('|'.join(map(str, key)).encode()))


def vnoise(shape, cell, rng):
    """Jevn verdistøy 0..1 med celle i piksler (kan være (cy, cx))."""
    cy, cx = (cell, cell) if np.isscalar(cell) else cell
    h, w = shape
    gh, gw = max(2, int(math.ceil(h / cy)) + 2), max(2, int(math.ceil(w / cx)) + 2)
    g = rng.random((gh, gw)).astype(np.float32)
    im = Image.fromarray(g, 'F').resize((max(w, 2), max(h, 2)), Image.BICUBIC)
    return np.clip(np.asarray(im, np.float32)[:h, :w], 0, 1)


def fbm(shape, cell, rng, octaves=4):
    out, amp, tot = np.zeros(shape, np.float32), 1.0, 0.0
    cy, cx = (cell, cell) if np.isscalar(cell) else cell
    for _ in range(octaves):
        out += amp * vnoise(shape, (max(cy, 1.0), max(cx, 1.0)), rng)
        tot += amp
        amp *= 0.5
        cy, cx = cy / 2, cx / 2
    return out / tot


def sstep(a, b, x):
    t = np.clip((x - a) / (b - a + 1e-12), 0, 1)
    return t * t * (3 - 2 * t)


class Patch:
    """Ett utsnitt av arket for én øy, med PAD piksler kant. s, t er meter i øya (t opp)."""

    def __init__(self, isl, var, vname):
        self.isl, self.var, self.vname = isl, var, vname
        x, y, wp, hp = isl.px
        self.x0, self.y0, self.wp, self.hp = x - PAD, y - PAD, wp, hp
        self.shape = (hp + 2 * PAD, wp + 2 * PAD)
        cols = (np.arange(self.shape[1]) - PAD + 0.5) / wp * isl.w
        rows = (1 - (np.arange(self.shape[0]) - PAD + 0.5) / hp) * isl.h
        self.s, self.t = np.meshgrid(cols.astype(np.float32), rows.astype(np.float32))
        self.dx, self.dy = wp / isl.w, hp / isl.h          # px per meter
        self.rng = rng_for(isl.name, vname)
        self.bc = np.zeros(self.shape + (3,), np.float32)
        self.r = np.full(self.shape, 0.5, np.float32)
        self.m = np.zeros(self.shape, np.float32)
        self.h = np.zeros(self.shape, np.float32)

    def px(self, s, t):
        return (s * self.dx + PAD, (self.isl.h - t) * self.dy + PAD)

    def noise(self, cell_m, octaves=4, aniso=None):
        cy, cx = (cell_m, cell_m) if aniso is None else aniso
        return fbm(self.shape, (cy * self.dy, cx * self.dx), self.rng, octaves)

    def mix(self, mask, col=None, r=None, m=None, dh=None):
        mask = np.clip(mask, 0, 1).astype(np.float32)
        if col is not None:
            self.bc += (np.asarray(col, np.float32) - self.bc) * mask[..., None]
        if r is not None:
            self.r += (r - self.r) * mask
        if m is not None:
            self.m += (m - self.m) * mask
        if dh is not None:
            self.h += dh * mask

    def mul(self, mask, f):
        self.bc *= (1 - np.clip(mask, 0, 1) * (1 - f))[..., None]

    def lines(self, segs, width_m, blur=0.0):
        """Maske av linjestykker [(s0,t0,s1,t1)], tegnet i dobbel oppløsning."""
        k = 3
        im = Image.new('L', (self.shape[1] * k, self.shape[0] * k), 0)
        d = ImageDraw.Draw(im)
        wd = max(1, int(round(width_m * self.dx * k)))
        for s0, t0, s1, t1 in segs:
            a, b = self.px(s0, t0), self.px(s1, t1)
            d.line([a[0] * k, a[1] * k, b[0] * k, b[1] * k], fill=255, width=wd)
        im = im.resize((self.shape[1], self.shape[0]), Image.LANCZOS)
        if blur:
            im = im.filter(ImageFilter.GaussianBlur(blur))
        return np.asarray(im, np.float32) / 255.0

    def rect(self, s0, s1, t0, t1, soft_px=0.7):
        fx = np.clip((np.minimum(self.s - s0, s1 - self.s)) * self.dx / soft_px + 0.5, 0, 1)
        fy = np.clip((np.minimum(self.t - t0, t1 - self.t)) * self.dy / soft_px + 0.5, 0, 1)
        return fx * fy

    def disc(self, sc, tc, rad, soft_px=0.8):
        d = np.sqrt((self.s - sc) ** 2 + (self.t - tc) ** 2)
        return np.clip((rad - d) * self.dx / soft_px + 0.5, 0, 1)


# ---------- felles lag ----------
def enamel(p, tone=1.0, oilcan=0.0004):
    v = p.var
    base = np.asarray(v['enamel'], np.float32) * tone
    big = p.noise(0.22, 3) - 0.5
    streak = p.noise(0, 3, aniso=(0.5, 0.012)) - 0.5
    fine = p.rng.random(p.shape).astype(np.float32) - 0.5
    p.bc[:] = base * (1 + 0.10 * big + 0.05 * streak + 0.015 * fine)[..., None]
    # falmet mot gult der lakken er gammel
    fade = sstep(0.55, 0.8, p.noise(0.35, 2))
    p.bc += (np.asarray([0.02, 0.015, -0.02], np.float32) * fade[..., None]) * 0.6
    p.r[:] = 0.36 + 0.10 * (p.noise(0.08, 3) - 0.5) + 0.03 * fine
    p.m[:] = 0
    p.h[:] = oilcan * (p.noise(0.28, 2) - 0.5) + 0.000025 * vnoise(p.shape, 2.2, p.rng)


def chips(p, weight, amount=1.0, size=0.006):
    """Avskallet lakk bare der vekten sier det (kanter, grep, fotspark): grunning med mørk kant, stål og rust i de største."""
    n = p.noise(size, 3)
    lvl = 0.97 - 0.46 * np.clip(weight * amount, 0, 1)
    core = sstep(lvl, lvl + 0.03, n)
    rim = sstep(lvl - 0.025, lvl, n) * (1 - core)
    p.mul(rim, 0.6)
    p.mix(core, p.var['primer'], r=0.62, m=0.0, dh=-0.00012)
    steel = sstep(lvl + 0.10, lvl + 0.13, n)
    rust = p.noise(0.004, 2)
    p.mix(steel * (rust < 0.5), (0.40, 0.39, 0.38), r=0.38, m=0.85)
    p.mix(steel * (rust >= 0.5), (0.27, 0.14, 0.07), r=0.85, m=0.0)


def rust_feet(p, height, amount=1.0, corners=True, t0=0.0):
    """Rust som kryper opp fra underkanten (vaskevann og gulvsalt): i hjørnene og i noen flekker, ikke som et jevnt bånd."""
    tt = p.t - t0
    n1, n2, n3 = p.noise(0.035, 3), p.noise(0.009, 3), p.noise(0.003, 2)
    patch = sstep(0.50, 0.66, p.noise(0, 2, aniso=(4.0, 0.16)))
    hgt = height * (0.2 + 1.2 * n1) * (0.12 + 0.88 * patch)
    if corners:
        edge = np.minimum(p.s, p.isl.w - p.s)
        hgt = hgt + height * 1.5 * np.exp(-edge / 0.025) * (0.5 + n1)
    band = sstep(0.0, 1.0, (hgt - tt) / (0.006 + 0.3 * height)) * (tt > -0.01)
    blot = sstep(0.40, 0.58, n2 + 0.42 * band) * band * min(amount, 1.0)
    blister = sstep(0.28, 0.40, n2 + 0.42 * band) * band * (1 - blot)
    col = np.stack([0.15 + 0.20 * n3, 0.075 + 0.085 * n3, 0.035 + 0.03 * n3], -1)
    p.mul(blister, 0.72)
    p.h += blister * 0.00015
    p.bc += (col - p.bc) * blot[..., None]
    p.r += (0.90 - p.r) * blot
    p.m *= (1 - blot)
    p.h += blot * (0.0004 * (n3 - 0.3))
    run = sstep(0.66, 0.82, p.noise(0, 2, aniso=(0.08, 0.004))) * sstep(hgt * 2.5 + 0.004, hgt * 0.8, tt) * (tt > 0) * 0.3 * (0.2 + 0.8 * patch)
    p.mix(run * (1 - blot), (0.30, 0.17, 0.09))
    return blot


def scuffs(p, t_lo, t_hi, count, dark=True, length=(0.03, 0.12), width=(0.002, 0.006), slope=0.25, s_lo=None, s_hi=None, alpha=0.55):
    segs_by_w = {}
    s_lo = 0.0 if s_lo is None else s_lo
    s_hi = p.isl.w if s_hi is None else s_hi
    for _ in range(count):
        s0, t0 = p.rng.uniform(s_lo, s_hi), p.rng.uniform(t_lo, t_hi)
        ln, ang = p.rng.uniform(*length), p.rng.normal(0, slope)
        w = round(p.rng.uniform(*width), 3)
        segs_by_w.setdefault(w, []).append((s0, t0, s0 + ln * math.cos(ang), t0 + ln * math.sin(ang)))
    for w, segs in segs_by_w.items():
        mk = p.lines(segs, w, blur=0.6) * (0.4 + 0.6 * p.noise(0.006, 2)) * alpha
        if dark:
            p.mix(mk, (0.045, 0.043, 0.04), r=0.55)
        else:
            p.mix(mk, np.asarray(p.var['primer']) * 1.08, r=0.5, dh=-0.00008)


def dents(p, count, s_lo, s_hi, t_lo, t_hi, depth=(0.0012, 0.0035), rad=(0.018, 0.045)):
    for _ in range(count):
        sc, tc = p.rng.uniform(s_lo, s_hi), p.rng.uniform(t_lo, t_hi)
        rd, dp = p.rng.uniform(*rad), p.rng.uniform(*depth)
        e = p.rng.uniform(0.6, 1.5)
        g = np.exp(-(((p.s - sc) / rd) ** 2 + ((p.t - tc) / (rd * e)) ** 2))
        p.h -= dp * g
        # lakken er blank-slitt på ryggen av bulken, og sprukket i midten
        p.bc *= (1 + 0.06 * sstep(0.3, 0.8, g) * (1 - sstep(0.8, 1.0, g)))[..., None]
        p.r -= 0.05 * sstep(0.2, 0.6, g) * (1 - sstep(0.6, 0.9, g))


def dust(p, mask, amount=1.0):
    n = p.noise(0.05, 4)
    a = np.clip(mask * (0.35 + 0.65 * n) * amount * p.var['dust'], 0, 0.85)
    p.mix(a, (0.50, 0.44, 0.36), r=0.86)


def bolt(p, sc, tc, rad, col=None, dome=0.001):
    d = np.sqrt((p.s - sc) ** 2 + (p.t - tc) ** 2)
    mk = np.clip((rad - d) * p.dx / 0.9 + 0.5, 0, 1)
    p.h += dome * np.clip(1 - (d / rad) ** 2, 0, 1) * mk
    ring = np.clip((rad * 1.35 - d) * p.dx / 0.9 + 0.5, 0, 1) * (1 - mk)
    p.mul(ring, 0.6)
    if col is not None:
        p.mix(mk, col, r=0.42, m=1.0)
    else:
        p.mul(mk, 1.08)


# ---------- klistremerker ----------
def text_fit(d, box, txt, font_path, fill, maxsize=200):
    x0, y0, x1, y1 = box
    size = maxsize
    while size > 6:
        f = ImageFont.truetype(font_path, size)
        bb = d.textbbox((0, 0), txt, font=f)
        if bb[2] - bb[0] <= x1 - x0 and bb[3] - bb[1] <= y1 - y0:
            break
        size -= 2
    bb = d.textbbox((0, 0), txt, font=f)
    d.text(((x0 + x1) / 2 - (bb[0] + bb[2]) / 2, (y0 + y1) / 2 - (bb[1] + bb[3]) / 2), txt, font=f, fill=fill)


def sticker_art(kind, rng):
    """RGBA-bilde og bredde i meter. Alle navn er påfunn for Caliche; ingen ekte merker."""
    if kind == 'lobo':
        im = Image.new('RGBA', (360, 360), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        d.ellipse([4, 4, 356, 356], fill=(172, 34, 28, 255)); d.ellipse([22, 22, 338, 338], outline=(238, 228, 200, 255), width=10)
        text_fit(d, (50, 95, 310, 215), 'LOBO', FONT, (240, 232, 205, 255))
        text_fit(d, (75, 222, 285, 268), 'MOTOR OIL', FONT_N, (240, 232, 205, 255))
        return im, 0.088
    if kind == 'dust':
        im = Image.new('RGBA', (480, 220), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        d.rounded_rectangle([2, 2, 478, 218], 14, fill=(22, 22, 24, 255)); d.rectangle([14, 14, 466, 206], outline=(232, 128, 30, 255), width=6)
        text_fit(d, (30, 22, 450, 118), 'DUST DEVIL', FONT, (238, 138, 34, 255))
        text_fit(d, (30, 118, 450, 196), 'SPEEDWAY', FONT_N, (236, 226, 200, 255))
        return im, 0.118
    if kind == 'rattler':
        im = Image.new('RGBA', (460, 230), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        d.ellipse([2, 2, 458, 228], fill=(28, 112, 116, 255)); d.ellipse([14, 14, 446, 216], outline=(244, 214, 80, 255), width=6)
        text_fit(d, (70, 40, 390, 128), 'RATTLER', FONT, (246, 240, 220, 255))
        text_fit(d, (130, 128, 330, 190), '99 FM', FONT, (244, 214, 80, 255))
        return im, 0.112
    if kind == 'coyotes':
        im = Image.new('RGBA', (560, 150), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        d.rectangle([2, 2, 558, 148], fill=(238, 196, 40, 255)); d.rectangle([10, 10, 550, 140], outline=(20, 20, 24, 255), width=5)
        text_fit(d, (26, 20, 534, 130), 'GO COYOTES!', FONT, (20, 20, 24, 255))
        return im, 0.145
    if kind == 'bowl':
        im = Image.new('RGBA', (420, 210), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        d.rounded_rectangle([2, 2, 418, 208], 18, fill=(238, 232, 214, 255)); d.rounded_rectangle([12, 12, 408, 198], 12, outline=(180, 36, 40, 255), width=7)
        text_fit(d, (30, 26, 390, 112), 'MESA BOWL', FONT, (180, 36, 40, 255))
        text_fit(d, (60, 114, 360, 182), 'LEAGUE NIGHT', FONT_N, (30, 44, 110, 255))
        return im, 0.105
    if kind == 'heart':
        im = Image.new('RGBA', (500, 170), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        d.rectangle([2, 2, 498, 168], fill=(240, 238, 228, 255))
        text_fit(d, (14, 24, 80, 146), 'I', FONT, (20, 20, 24, 255))
        cx, cy, r = 128, 72, 26
        d.ellipse([cx - 2 * r, cy - r, cx, cy + r], fill=(200, 30, 36, 255)); d.ellipse([cx, cy - r, cx + 2 * r, cy + r], fill=(200, 30, 36, 255))
        d.polygon([(cx - 2 * r + 3, cy + 10), (cx + 2 * r - 3, cy + 10), (cx, cy + 62)], fill=(200, 30, 36, 255))
        text_fit(d, (190, 30, 486, 140), 'CALICHE', FONT, (20, 20, 24, 255))
        return im, 0.125
    if kind == 'tape':
        im = Image.new('RGBA', (400, 96), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        pts = [(0, 6)] + [(x, 90 + rng.integers(-4, 5)) for x in (0, 400)] + [(400, 4)]
        d.polygon([(0, 6), (400, 3), (400, 92), (0, 90)], fill=(214, 198, 152, 235))
        for x in range(0, 400, 9):
            d.line([x, 3, x + rng.integers(-2, 3), 92], fill=(204, 188, 142, 235), width=2)
        return im, 0.095
    # 'torn': rester av et avrevet merke og limet som sitter igjen
    im = Image.new('RGBA', (300, 240), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.rounded_rectangle([6, 6, 294, 234], 10, fill=(196, 190, 170, 70))
    for _ in range(7):
        cx, cy = rng.integers(40, 260), rng.integers(40, 200)
        pts = [(cx + rng.integers(-55, 56), cy + rng.integers(-40, 41)) for _ in range(6)]
        d.polygon(pts, fill=(226, 220, 200, 235))
    d.rectangle([20, 160, 150, 226], fill=(40, 70, 130, 235))
    return im, 0.085


def sticker(p, kind, x, z, ang, x_to_s, z_to_t, wear=0.35):
    im, w_m = sticker_art(kind, p.rng)
    wpx = max(8, int(round(w_m * p.dx)))
    hpx = max(4, int(round(im.size[1] / im.size[0] * w_m * p.dy)))
    im = im.resize((wpx * 4, hpx * 4), Image.LANCZOS).rotate(ang, expand=True, resample=Image.BICUBIC)
    im = im.resize((max(2, im.size[0] // 4), max(2, im.size[1] // 4)), Image.LANCZOS)
    a = np.asarray(im, np.float32) / 255.0
    cx, cy = p.px(x_to_s(x), z_to_t(z))
    x0, y0 = int(round(cx - a.shape[1] / 2)), int(round(cy - a.shape[0] / 2))
    x1, y1 = x0 + a.shape[1], y0 + a.shape[0]
    if x0 < 0 or y0 < 0 or x1 > p.shape[1] or y1 > p.shape[0]:
        return
    alpha = a[..., 3]
    n = fbm(alpha.shape, 5.0, p.rng, 3)
    alpha = alpha * (1 - wear * sstep(0.55, 0.7, n))          # slitt av i flekker
    rgb = a[..., :3] * (0.80 + 0.16 * n[..., None]) * np.asarray([1.0, 0.97, 0.90])  # falmet og gulnet
    sl = (slice(y0, y1), slice(x0, x1))
    p.bc[sl] += (rgb - p.bc[sl]) * alpha[..., None]
    p.r[sl] += (0.48 - p.r[sl]) * alpha
    p.m[sl] *= (1 - alpha)
    p.h[sl] += 0.00012 * alpha


# ---------- øyene ----------
def paint_front(p):
    v, letter = p.var, p.isl.par['letter']
    X, Z = p.s - S.W / 2, p.t + S.BASE
    xs, zt = (lambda x: x + S.W / 2), (lambda z: z - S.BASE)
    enamel(p)
    door = p.rect(xs(S.DX0), xs(S.DX1), zt(S.DZ0), zt(S.DZ1))
    nd = int(round(p.rng.integers(1, 4) * v['dents']))
    dents(p, nd, xs(-0.12), xs(0.07), zt(0.45), zt(1.35))
    # kantslitasje: dørkanten på låssiden, karmkantene og hele nedre del
    edge_d = np.minimum(np.minimum(X - S.DX0, S.DX1 - X), np.minimum(Z - S.DZ0, S.DZ1 - Z))
    wgt = 0.75 * np.exp(-np.abs(edge_d) / 0.004) * (0.3 + 0.7 * sstep(0.0, 0.16, X) * sstep(1.5, 0.7, Z))
    wgt += 0.55 * sstep(0.42, 0.12, Z) * (0.5 + 0.5 * p.noise(0.05, 2))
    hand = np.exp(-(((X - S.RXC) / 0.05) ** 2 + ((Z - 1.01) / 0.10) ** 2))
    wgt += 0.55 * hand * v['scratch']
    chips(p, wgt, 1.0)
    # sparkemerker og gummistriper nederst
    scuffs(p, zt(0.13), zt(0.50), int(16 * (0.5 + 0.5 * v['scratch'])), dark=True, s_lo=xs(-0.16), s_hi=xs(0.10))
    scuffs(p, zt(0.13), zt(0.60), 10, dark=False, width=(0.0008, 0.0018), length=(0.02, 0.09), s_lo=xs(-0.16), s_hi=xs(0.10))
    # riper i buer under og rundt grepet: hengelåsen som svinger, nøkler, ringer
    hx, hz = S.RXC, 0.998
    segs = []
    for _ in range(int(46 * v['scratch'])):
        rad = p.rng.uniform(0.028, 0.075)
        a0 = p.rng.uniform(math.radians(200), math.radians(330))
        da = p.rng.uniform(0.15, 0.7) * p.rng.choice([-1, 1])
        k = 5
        pts = [(hx + rad * math.cos(a0 + da * i / k), hz + rad * math.sin(a0 + da * i / k) * 1.15) for i in range(k + 1)]
        segs += [(xs(a[0]), zt(a[1]), xs(b[0]), zt(b[1])) for a, b in zip(pts, pts[1:])]
    for _ in range(int(24 * v['scratch'])):
        x0, z0 = p.rng.uniform(S.RX0 - 0.05, S.RX1 + 0.005), p.rng.uniform(0.90, 1.14)
        ln, ang = p.rng.uniform(0.008, 0.04), p.rng.uniform(0, math.pi)
        segs.append((xs(x0), zt(z0), xs(x0 + ln * math.cos(ang)), zt(z0 + ln * math.sin(ang))))
    if segs:
        mk = p.lines(segs, 0.0009, blur=0.35) * sstep(0.25, 0.7, p.noise(0.012, 2)) * door
        p.mix(mk * 0.75, (0.56, 0.56, 0.55), r=0.30, m=0.55, dh=-0.00006)
    # fett og håndsverte ved grepet og langs låskanten
    g = (np.exp(-(((X - (S.RXC - 0.02)) / 0.055) ** 2 + ((Z - 1.01) / 0.11) ** 2)) + 0.6 * np.exp(-((X - 0.15) / 0.02) ** 2) * sstep(0.8, 1.0, Z) * sstep(1.45, 1.2, Z))
    g = np.clip(g * (0.35 + 0.9 * p.noise(0.02, 3)), 0, 1) * v['grease'] * door
    p.mul(g, 0.52)
    p.r -= 0.14 * g
    # støv og møkk som samler seg oppå hver spaltehette, og mørk stripe i bretten over
    # forsenket grep: bunnen ligger i skygge, veggene har lys nedenfra
    panf = p.rect(xs(S.RX0 + S.PAN_IN), xs(S.RX1 - S.PAN_IN), zt(S.RZ0 + S.PAN_IN), zt(S.RZ1 - S.PAN_IN))
    pan = p.rect(xs(S.RX0), xs(S.RX1), zt(S.RZ0), zt(S.RZ1))
    wall = pan * (1 - panf)
    p.mul(panf, 0.66)
    p.mul(wall * (Z > (S.RZ0 + S.RZ1) / 2), 0.50)
    p.mul(wall * (Z <= (S.RZ0 + S.RZ1) / 2), 0.92)
    # inne i grepet: lakken er slått av i loddrette striper der hengelåsen dunker, mest under haspen
    pn = p.noise(0, 3, aniso=(0.02, 0.0035))
    hit = np.exp(-((Z - 0.965) / 0.022) ** 2) * np.exp(-((X - S.RXC) / 0.016) ** 2)
    p.mix(panf * sstep(0.62, 0.72, pn + 0.42 * hit * (0.5 + 0.5 * v['scratch'])) * 0.9, (0.47, 0.46, 0.44), r=0.33, m=0.75)
    p.mul(panf * sstep(0.40, 0.28, p.noise(0.012, 2)), 0.82)
    # spalter
    for z1 in S.LOUVRES:
        zb, zl = z1 - S.LOUVRE_H, z1 - S.LOUVRE_HOOD
        inx = p.rect(xs(-S.LOUVRE_HALF), xs(S.LOUVRE_HALF), zt(zb) - 1, zt(z1) + 1, soft_px=0.6)
        hood = inx * (Z >= zl) * (Z <= z1)
        slot = inx * (Z < zl) * (Z >= zb)
        k = np.clip((z1 - Z) / S.LOUVRE_HOOD, 0, 1)
        p.bc *= (1 + hood * (0.10 - 0.06 * k))[..., None]
        dust(p, hood * (1 - k) * 0.9, 0.8)
        lip = hood * (k > 0.72) * (p.noise(0.012, 2) > 0.52)
        p.mix(lip * 0.8, v['primer'], r=0.5)
        p.mix(slot, (0.012, 0.012, 0.014), r=0.9, m=0.0)
        crease = inx * (Z > z1) * (Z < z1 + 0.0025)
        p.mul(crease, 0.72)
        under = p.rect(xs(-S.LOUVRE_HALF), xs(S.LOUVRE_HALF), zt(zb - 0.004), zt(zb), soft_px=1.2)
        p.mul(under, 0.80)
    # nummerskilt (blankt: tallet settes av koden) og navnelomme med blankt kort
    nx, nz, nw, nh = S.NUM_PLATE
    pl = p.rect(xs(nx - nw / 2), xs(nx + nw / 2), zt(nz - nh / 2), zt(nz + nh / 2))
    p.mul(p.rect(xs(nx - nw / 2 - 0.002), xs(nx + nw / 2 + 0.002), zt(nz - nh / 2 - 0.003), zt(nz + nh / 2 + 0.001), soft_px=1.5) * (1 - pl), 0.72)
    br = p.noise(0, 2, aniso=(0.002, 0.05))
    p.mix(pl, np.asarray([0.66, 0.66, 0.64]) * (0.9 + 0.2 * br[..., None]), r=0.36, m=1.0, dh=0.0007)
    p.mix(pl * sstep(0.62, 0.75, p.noise(0.006, 2)), (0.40, 0.39, 0.37), r=0.6, m=0.6)
    for sx in (-1, 1):
        bolt(p, xs(nx + sx * (nw / 2 - 0.006)), zt(nz), 0.0022, col=(0.50, 0.50, 0.48), dome=0.0005)
    cx, cz, cw, chh = S.NAME_STRIP
    fr = p.rect(xs(cx - cw / 2), xs(cx + cw / 2), zt(cz - chh / 2), zt(cz + chh / 2))
    card = p.rect(xs(cx - cw / 2 + 0.004), xs(cx + cw / 2 - 0.004), zt(cz - chh / 2 + 0.004), zt(cz + chh / 2 - 0.003))
    p.mul(p.rect(xs(cx - cw / 2 - 0.002), xs(cx + cw / 2 + 0.002), zt(cz - chh / 2 - 0.003), zt(cz + chh / 2 + 0.001), soft_px=1.5) * (1 - fr), 0.72)
    p.mix(fr, (0.60, 0.60, 0.585), r=0.40, m=1.0, dh=0.0008)
    cn = p.noise(0.02, 3)
    p.mix(card, np.asarray([0.80, 0.765, 0.66]) * (0.86 + 0.2 * cn[..., None]), r=0.8, m=0.0, dh=-0.0004)
    p.mul(card * sstep(0.6, 0.75, p.noise(0.012, 2)), 0.82)
    # klistremerker
    for kind, x, z, ang in v['stickers'].get(letter, []):
        sticker(p, kind, x, z, ang, xs, zt)
    # rust nederst på karmen og døra
    rust_feet(p, 0.022, 0.8)
    # fuga rundt døra (ekte geometri i LOD0, malt i LOD1)
    opening = p.rect(xs(-S.OX), xs(S.OX), zt(S.OZ0), zt(S.OZ1), soft_px=0.6)
    gap = opening * (1 - p.rect(xs(S.DX0), xs(S.DX1), zt(S.DZ0), zt(S.DZ1), soft_px=0.6))
    halo = p.rect(xs(-S.OX - 0.003), xs(S.OX + 0.003), zt(S.OZ0 - 0.003), zt(S.OZ1 + 0.003), soft_px=2.5) * (1 - p.rect(xs(S.DX0 + 0.003), xs(S.DX1 - 0.003), zt(S.DZ0 + 0.003), zt(S.DZ1 - 0.003), soft_px=2.5))
    p.mul(halo, 0.82)
    p.mix(gap, (0.02, 0.02, 0.022), r=0.85, m=0.0)


def paint_side(p):
    v = p.var
    enamel(p, oilcan=0.0006)
    if p.isl.par.get('slope'):
        dust(p, np.ones(p.shape, np.float32) * 0.3)
        return
    dents(p, int(round(2 * v['dents'])), 0.08, p.isl.w - 0.08, 0.5, 1.3, rad=(0.03, 0.06))
    edge = np.minimum(p.s, p.isl.w - p.s)
    wgt = 0.6 * np.exp(-edge / 0.006) * sstep(1.6, 0.4, p.t) + 0.5 * sstep(0.35, 0.05, p.t) * (0.4 + 0.6 * p.noise(0.06, 2))
    hip = np.exp(-((p.t - 0.85) / 0.12) ** 2) * (0.4 + 0.6 * p.noise(0.08, 2)) * 0.5
    chips(p, wgt + hip * v['scratch'], 1.0)
    scuffs(p, 0.6, 1.1, int(9 * v['scratch']), dark=False, width=(0.0008, 0.002), length=(0.05, 0.2), slope=0.08)
    scuffs(p, 0.02, 0.4, 8, dark=True)
    for tz in (0.25, 0.92, 1.60):
        for ss in (0.03, p.isl.w - 0.03):
            bolt(p, ss, tz, 0.0045)
    rust_feet(p, 0.03, 1.0)


def paint_back(p):
    v = p.var
    enamel(p, tone=0.97, oilcan=0.0008)
    if p.isl.par.get('slope'):
        dust(p, np.ones(p.shape, np.float32) * 0.25)
        return
    for seam in (S.W, 2 * S.W):
        ln = np.exp(-((p.s - seam) / 0.0012) ** 2)
        p.mul(ln, 0.25)
        p.h -= 0.0009 * np.exp(-((p.s - seam) / 0.002) ** 2)
        p.mul(np.exp(-((p.s - seam) / 0.012) ** 2) * (p.noise(0.05, 2) > 0.5), 0.88)
    for u in range(3):
        for tz in (0.12, 0.62, 1.20, 1.72):
            for ss in (0.022, S.W - 0.022):
                bolt(p, u * S.W + ss, tz, 0.0042)
    wgt = 0.45 * sstep(0.3, 0.02, p.t) + 0.35 * np.exp(-((p.t - 0.9) / 0.2) ** 2) * (p.noise(0.1, 2) > 0.55)
    chips(p, wgt, 0.9)
    dents(p, int(round(3 * v['dents'])) + 1, 0.1, 0.98, 0.4, 1.5, rad=(0.03, 0.07), depth=(0.001, 0.003))
    scuffs(p, 0.5, 1.3, 12, dark=False, width=(0.0008, 0.002), length=(0.06, 0.25), slope=0.06)
    scuffs(p, 0.02, 0.5, 14, dark=True)
    # renner av gammelt sølevann fra toppen, og et lysere felt der en plakat har hengt
    run = sstep(0.70, 0.84, p.noise(0, 2, aniso=(0.9, 0.006))) * sstep(0.9, 1.8, p.t) * 0.22
    p.mul(run, 0.6)
    post = p.rect(0.44, 0.86, 0.95, 1.52, soft_px=2.0)
    p.bc *= (1 + 0.07 * post)[..., None]
    for sx, tz in ((0.45, 1.51), (0.85, 1.51), (0.45, 0.96), (0.85, 0.96)):
        p.mix(p.rect(sx - 0.012, sx + 0.012, tz - 0.008, tz + 0.008, soft_px=1.0) * 0.55 * (p.noise(0.006, 2) > 0.4), (0.74, 0.69, 0.55), r=0.6)
    rust_feet(p, 0.035, 1.0, corners=False)


def paint_top(p):
    enamel(p, oilcan=0.0005)
    slope = p.isl.par.get('slope')
    dust(p, np.full(p.shape, 0.55 if slope else 0.95, np.float32), 1.0)
    if not slope:
        # ring etter en kaffekopp og et rektangel der en eske har stått lenge
        for sc, tc, rad in ((0.25, 0.20, 0.038), (0.83, 0.27, 0.036)):
            d = np.sqrt((p.s - sc) ** 2 + (p.t - tc) ** 2)
            p.mix(np.exp(-((d - rad) / 0.0022) ** 2) * 0.6 * (p.noise(0.02, 2) > 0.35), (0.20, 0.13, 0.08), r=0.5)
        box = p.rect(0.42, 0.66, 0.10, 0.36, soft_px=2.0)
        enamel_col = np.asarray(p.var['enamel'], np.float32)
        p.mix(box * 0.6, enamel_col * 0.95, r=0.45)
    chips(p, 0.3 * np.exp(-np.minimum(p.t, p.isl.h - p.t) / 0.008), 0.8)
    for seam in (S.W, 2 * S.W):
        p.mul(np.exp(-((p.s - seam) / 0.0012) ** 2), 0.3)
        p.h -= 0.0008 * np.exp(-((p.s - seam) / 0.002) ** 2)


def paint_kick(p):
    enamel(p, tone=0.62)
    p.r += 0.12
    scuffs(p, 0.0, p.isl.h, max(4, int(p.isl.w * 26)), dark=True, length=(0.03, 0.15), slope=0.08, alpha=0.6)
    scuffs(p, 0.0, p.isl.h, max(3, int(p.isl.w * 10)), dark=False, width=(0.0008, 0.0016), length=(0.02, 0.1), slope=0.1, alpha=0.4)
    chips(p, 0.55 * sstep(0.45, 0.8, p.noise(0.09, 2)), 1.0, size=0.008)
    # vaskevannet: grå hinne nederst, så rust
    p.mix(sstep(0.05, 0.0, p.t) * 0.5 * p.noise(0.03, 2), (0.34, 0.32, 0.29), r=0.8)
    rust_feet(p, 0.03, 1.2)
    p.mul(sstep(p.isl.h - 0.012, p.isl.h, p.t), 0.5)            # skygge under overhenget


def paint_enamel(p):
    enamel(p, tone=0.92, oilcan=0.0)
    chips(p, 0.5 * sstep(0.55, 0.8, p.noise(0.05, 2)), 0.8)


def paint_inside(p):
    v, wall = p.var, p.isl.par.get('wall')
    enamel(p, tone=1.06, oilcan=0.0003)
    ed = np.minimum(np.minimum(p.s, p.isl.w - p.s), np.minimum(p.t, p.isl.h - p.t))
    p.mul(np.exp(-ed / 0.035), 0.62)                              # hjørnene er mørke
    if wall in ('l', 'r', 'back'):
        z = p.t + S.IZ0
        p.mul(sstep(1.50, 1.66, z) * sstep(1.90, 1.66, z) * 0.0 + np.exp(-np.abs(z - S.SHELF_Z0) / 0.02) * (z < S.SHELF_Z0), 0.7)
        scuffs(p, 0.0, 0.35, 10, dark=True, length=(0.03, 0.1))
        scuffs(p, 0.3, 1.2, 8, dark=False, width=(0.0008, 0.0016), length=(0.03, 0.12), slope=0.6)
        chips(p, 0.5 * sstep(0.25, 0.0, p.t) + 0.3 * np.exp(-((z - 1.52) / 0.05) ** 2), 0.9)
        rust_feet(p, 0.02, 0.8, corners=True)
        if wall == 'back':
            # tellestreker risset inn med en nøkkel i øyehøyde (netter noen har stått her)
            segs, s0, t0 = [], 0.07, 1.47 - S.IZ0
            for g in range(4):
                n = 5 if g < 3 else 3
                for i in range(min(n, 4)):
                    sx = s0 + g * 0.058 + i * 0.009 + p.rng.normal(0, 0.0012)
                    segs.append((sx, t0 + p.rng.normal(0, 0.002), sx + p.rng.normal(0.001, 0.0015), t0 + 0.034 + p.rng.normal(0, 0.003)))
                if n == 5:
                    segs.append((s0 + g * 0.058 - 0.006, t0 + 0.008, s0 + g * 0.058 + 0.034, t0 + 0.027))
            mk = p.lines(segs, 0.0011, blur=0.3)
            p.mix(mk * 0.9, (0.66, 0.65, 0.63), r=0.3, m=0.6, dh=-0.0002)
    elif wall == 'floor':
        dust(p, 0.5 + 0.5 * np.exp(-ed / 0.05), 1.3)
        scuffs(p, 0.0, p.isl.h, 14, dark=True, length=(0.03, 0.12), slope=1.2)
        chips(p, 0.8 * sstep(0.4, 0.75, p.noise(0.05, 2)), 1.0)
        n = p.noise(0.012, 3)
        p.mix(sstep(0.62, 0.72, n) * 0.8, (0.30, 0.16, 0.08), r=0.88)
    elif wall == 'shelf':
        dust(p, np.full(p.shape, 0.8, np.float32), 1.2)
        d = np.sqrt((p.s - 0.12) ** 2 + (p.t - 0.2) ** 2)
        p.mix(np.exp(-((d - 0.034) / 0.002) ** 2) * 0.5, (0.2, 0.13, 0.08))
    else:
        p.mul(np.ones(p.shape, np.float32), 0.8)


def paint_door_in(p):
    v = p.var
    enamel(p, tone=1.04, oilcan=0.0004)
    X, Z = S.DX1 - p.s, p.t + S.DZ0
    ed = np.minimum(np.minimum(p.s, p.isl.w - p.s), np.minimum(p.t, p.isl.h - p.t))
    p.mul(np.exp(-ed / 0.012), 0.7)
    for z1 in S.LOUVRES:
        zb, zl = z1 - S.LOUVRE_H, z1 - S.LOUVRE_HOOD
        inx = (np.abs(X) < S.LOUVRE_HALF)
        hood = inx * (Z >= zl) * (Z <= z1)
        p.mul(hood, 0.45)                                           # innsiden av hetta er i skygge
        p.mul(inx * (Z < zb) * (Z > zb - 0.004), 0.85)
    pan = p.rect(S.DX1 - S.RX1, S.DX1 - S.RX0, S.RZ0 - S.DZ0, S.RZ1 - S.DZ0)
    p.mul(pan, 0.86)
    p.mix(pan * (p.noise(0.006, 2) > 0.62) * 0.7, (0.5, 0.49, 0.47), r=0.4, m=0.6)
    # lite speil klistret på innsiden, med hvit plastramme, og teip etter noe som har hengt der
    mx0, mx1, mz0, mz1 = -0.085, 0.015, 1.14, 1.28
    s0, s1 = S.DX1 - mx1, S.DX1 - mx0
    fr = p.rect(s0, s1, mz0 - S.DZ0, mz1 - S.DZ0)
    gl = p.rect(s0 + 0.006, s1 - 0.006, mz0 - S.DZ0 + 0.006, mz1 - S.DZ0 - 0.006)
    p.mul(p.rect(s0 - 0.003, s1 + 0.003, mz0 - S.DZ0 - 0.004, mz1 - S.DZ0 + 0.002, soft_px=2) * (1 - fr), 0.7)
    p.mix(fr, (0.78, 0.76, 0.68), r=0.5, m=0.0, dh=0.002)
    spots = sstep(0.80, 0.88, p.noise(0.008, 3) + 0.30 * np.exp(-np.minimum(p.s - s0, s1 - p.s) / 0.012))
    p.mix(gl, (0.72, 0.74, 0.74), r=0.07, m=1.0, dh=-0.001)
    p.mix(gl * spots, (0.16, 0.15, 0.13), r=0.6, m=0.2)
    for (tx, tz, ang) in ((-0.06, 0.78, 6), (0.03, 0.80, -4), (-0.06, 0.62, -3), (0.03, 0.63, 5)):
        sticker(p, 'tape', tx, tz, ang + 90, lambda x: S.DX1 - x, lambda z: z - S.DZ0, wear=0.5)
    pap = p.rect(S.DX1 - 0.045, S.DX1 + 0.075, 0.625 - S.DZ0, 0.785 - S.DZ0, soft_px=1.5)
    p.mix(pap * 0.22, np.asarray(v['enamel']) * 1.25)               # lysere felt der et ark har hengt
    chips(p, 0.35 * np.exp(-ed / 0.01) + 0.2 * sstep(0.3, 0.0, p.t), 0.9)
    scuffs(p, 0.0, 0.4, 8, dark=True)


def paint_metal(p, col, rough, wearcol=(0.30, 0.22, 0.16)):
    n, f = p.noise(0.01, 3), p.noise(0.003, 2)
    p.bc[:] = np.asarray(col, np.float32) * (0.82 + 0.3 * n[..., None])
    p.r[:] = rough + 0.2 * (f - 0.5)
    p.m[:] = 1.0
    w = sstep(0.72, 0.82, p.noise(0.006, 3))
    p.mix(w * 0.6, wearcol, r=0.8, m=0.1)
    p.h[:] = 0.00003 * f
    if p.isl.par.get('part') == 'pull':
        # løftegrepet: mørkere sinkstøp med tre riller for fingrene og blankslitt leppe nederst
        p.bc *= 0.72
        for k in range(3):
            tz = 0.016 + k * 0.007
            g = np.exp(-((p.t - tz) / 0.0011) ** 2)
            p.mul(g, 0.45)
            p.h -= 0.0005 * g
        lip = sstep(0.008, 0.002, p.t)
        p.mix(lip * 0.8, (0.70, 0.70, 0.69), r=0.22, m=1.0)
        p.mul(np.exp(-np.minimum(p.s, p.isl.w - p.s) / 0.002), 0.7)


def paint_brass(p):
    paint_metal(p, (0.70, 0.54, 0.26), 0.34, wearcol=(0.33, 0.27, 0.16))
    br = p.noise(0, 2, aniso=(0.0015, 0.03))
    p.bc *= (0.9 + 0.2 * br)[..., None]
    f = p.isl.par.get('face')
    if f == '-y':
        d = np.sqrt((p.s - p.isl.w / 2) ** 2 + (p.t - p.isl.h * 0.42) ** 2)
        p.mix(np.exp(-((d - 0.0085) / 0.0008) ** 2) * 0.8, (0.30, 0.22, 0.10), dh=-0.0002)
        scuffs(p, 0, p.isl.h, 10, dark=False, width=(0.0004, 0.0008), length=(0.004, 0.02), slope=1.5, alpha=0.5)
    if f == '-z':
        p.mix(p.disc(p.isl.w / 2, p.isl.h / 2, 0.0045), (0.62, 0.62, 0.60), r=0.3, m=1.0)
        p.mix(p.rect(p.isl.w / 2 - 0.0028, p.isl.w / 2 + 0.0028, p.isl.h / 2 - 0.0007, p.isl.h / 2 + 0.0007), (0.03, 0.03, 0.03), r=0.8, m=0.0)


def paint_wood(p):
    part, i = p.isl.par['part'], p.isl.par['i']
    along = p.s if part != 'end' else p.t
    g1 = p.noise(0, 4, aniso=(0.0035, 0.35)) if part != 'end' else p.noise(0.004, 3)
    g2 = p.noise(0, 3, aniso=(0.0012, 0.12)) if part != 'end' else p.noise(0.0015, 2)
    tone = 0.92 + 0.14 * rng_for('slat', i % 3).random()
    base = np.asarray([0.40, 0.26, 0.135], np.float32) * tone
    p.bc[:] = base * (0.80 + 0.30 * g1 + 0.14 * (g2 - 0.5))[..., None]
    lines = sstep(0.70, 0.80, g2) * 0.35
    p.mul(lines, 0.62)
    p.r[:] = 0.34 + 0.10 * g1
    p.m[:] = 0
    p.h[:] = 0.00012 * (g2 - 0.5) - 0.00010 * lines
    if part == 'end':
        rings = 0.5 + 0.5 * np.sin((np.sqrt((p.s - 0.03 - 0.03 * (i % 3)) ** 2 + (p.t + 0.02) ** 2)) * 900)
        p.mul(sstep(0.5, 0.9, rings), 0.78)
        p.mul(np.ones(p.shape, np.float32), 0.82)
        p.r[:] = 0.7
        return
    if part == 'top':
        # lakken er slitt av der folk sitter: bart, gråere tre midt på benken og mellom føttene
        seat = np.exp(-((p.s - 0.36) / 0.16) ** 2) + np.exp(-((p.s - 0.86) / 0.17) ** 2) + 0.4 * np.exp(-((p.s - 0.60) / 0.10) ** 2)
        wear = sstep(0.42, 0.70, seat * (0.45 + 0.75 * p.noise(0.05, 3)))
        raw = np.asarray([0.50, 0.42, 0.31], np.float32) * (0.82 + 0.3 * g1[..., None] + 0.1 * (g2[..., None] - 0.5))
        p.bc += (raw - p.bc) * (wear * 0.55)[..., None]
        p.r += (0.74 - p.r) * wear
        # vognbolter gjennom hver spile over begge føttene
        for bx in (S.BENCH_L / 2 - S.PED_X, S.BENCH_L / 2 + S.PED_X):
            d = np.sqrt((p.s - bx) ** 2 + (p.t - p.isl.h / 2) ** 2)
            p.mul(np.exp(-(d / 0.016) ** 2) * (p.noise(0.01, 2)), 0.45)   # mørk ring av skitt og rust rundt bolten
            bolt(p, bx, p.isl.h / 2, 0.0065, col=(0.40, 0.39, 0.37), dome=0.0018)
        # brennmerker etter sigaretter lagt på kanten
        for _ in range(int(p.rng.integers(1, 3))):
            sc, tc = p.rng.uniform(0.1, 1.1), p.rng.choice([0.012, p.isl.h - 0.012])
            g = np.exp(-(((p.s - sc) / 0.011) ** 2 + ((p.t - tc) / 0.005) ** 2))
            p.mix(sstep(0.2, 0.9, g) * 0.92, (0.035, 0.028, 0.022), r=0.85, dh=-0.0004)
        scuffs(p, 0.0, p.isl.h, 16, dark=False, width=(0.0006, 0.0014), length=(0.02, 0.12), slope=0.5, alpha=0.4)
        scuffs(p, 0.0, p.isl.h, 8, dark=True, width=(0.001, 0.003), length=(0.02, 0.08), slope=0.6, alpha=0.5)
        if i == 1:
            # initialer skåret inn med lommekniv (påfunn)
            segs, x0, t0, hh = [], 0.585, p.isl.h * 0.30, p.isl.h * 0.40
            for dx, strokes in ((0.0, [(0, 0, 0, 1), (0, 1, .5, .55), (.5, .55, 0, .5), (0, .5, .55, 0)]), (0.022, [(0, 0, 0, 1), (0, 0, .55, 0)]),
                                (0.050, [(.25, .2, .25, .8), (0, .5, .5, .5)]), (0.070, [(0, 0, 0, 1), (0, 1, .5, .6), (.5, .6, 1, 1), (1, 1, 1, 0)])):
                for a, b, c, d2 in strokes:
                    segs.append((x0 + dx + a * 0.014, t0 + b * hh, x0 + dx + c * 0.014, t0 + d2 * hh))
            mk = p.lines(segs, 0.0013, blur=0.3)
            p.mix(mk * 0.9, (0.30, 0.20, 0.11), r=0.8, dh=-0.0006)
    else:
        p.mul(np.ones(p.shape, np.float32), 0.86 if part == 'side' else 0.7)
        if part == 'bot':
            p.r[:] = 0.75
    # skitt i endene og langs kantene
    endd = np.minimum(along, (p.isl.w if part != 'end' else p.isl.h) - along)
    p.mul(np.exp(-endd / 0.03) * (0.4 + 0.6 * p.noise(0.02, 2)), 0.68)
    sd = np.minimum(p.t, p.isl.h - p.t)
    p.mul(np.exp(-sd / 0.004) * 0.6, 0.75)


def paint_pedestal(p):
    cap, part = p.isl.kind.endswith('_cap'), p.isl.par.get('part')
    n = p.noise(0.03, 3)
    p.bc[:] = np.asarray([0.085, 0.088, 0.092], np.float32) * (0.85 + 0.35 * n[..., None])
    p.r[:] = 0.42 + 0.12 * (p.noise(0.01, 2) - 0.5)
    p.m[:] = 0
    p.h[:] = 0.00003 * vnoise(p.shape, 2.0, p.rng)
    if cap and part == 'foot':
        r0 = S.PED_FLANGE_R
        d = np.sqrt((p.s - r0) ** 2 + (p.t - r0) ** 2)
        chips(p, 0.6 * sstep(r0 * 0.82, r0, d) * sstep(0.3, 0.6, p.noise(0.02, 2)), 1.0, size=0.004)
        rn = p.noise(0.006, 3)
        ring = np.exp(-((d - S.PED_R - 0.004) / 0.006) ** 2) * sstep(0.45, 0.65, rn)
        p.mix(ring * 0.7, (0.30, 0.16, 0.08), r=0.88)
        for k in range(4):
            a = math.pi / 4 + k * math.pi / 2
            bolt(p, r0 + 0.050 * math.cos(a), r0 + 0.050 * math.sin(a), 0.0075, col=(0.46, 0.45, 0.43), dome=0.003)
            dd = np.sqrt((p.s - r0 - 0.050 * math.cos(a)) ** 2 + (p.t - r0 - 0.050 * math.sin(a)) ** 2)
            p.mix(np.exp(-((dd - 0.010) / 0.004) ** 2) * (rn > 0.45) * 0.7, (0.30, 0.16, 0.08), r=0.88, m=0.0)
        dust(p, np.full(p.shape, 0.3, np.float32), 1.0)
        return
    if part == 'tube':
        # skoene har slått lakken av nederst på røret
        chips(p, 0.7 * sstep(0.14, 0.0, p.t) * sstep(0.35, 0.7, p.noise(0.03, 2)), 1.0, size=0.005)
        rust_feet(p, 0.012, 1.0, corners=False)
        scuffs(p, 0.0, 0.2, 6, dark=False, width=(0.0008, 0.0016), length=(0.01, 0.04), slope=0.8, alpha=0.35)
    else:
        chips(p, 0.45 * sstep(0.55, 0.85, p.noise(0.03, 2)), 0.9, size=0.004)


PAINTERS = {'front': paint_front, 'side': paint_side, 'back': paint_back, 'top': paint_top, 'kick': paint_kick, 'enamel': paint_enamel, 'inside': paint_inside,
            'door_in': paint_door_in, 'zinc': lambda p: paint_metal(p, (0.60, 0.60, 0.58), 0.40), 'zinc_cap': lambda p: paint_metal(p, (0.56, 0.56, 0.54), 0.45),
            'chrome': lambda p: paint_metal(p, (0.80, 0.80, 0.82), 0.20), 'brass': paint_brass, 'wood': paint_wood, 'pedestal': paint_pedestal, 'pedestal_cap': paint_pedestal}


def run(vname):
    var = VARIANTS[vname]
    BC = np.zeros((N, N, 3), np.float32)
    BC[:] = np.asarray(var['enamel'], np.float32) * 0.8
    R = np.full((N, N), 0.5, np.float32)
    M = np.zeros((N, N), np.float32)
    NM = np.zeros((N, N, 3), np.float32)
    NM[..., 2] = 1
    for isl in sorted(A.isl.values(), key=lambda i: i.name):
        p = Patch(isl, var, vname)
        PAINTERS[isl.kind](p)
        gy, gx = np.gradient(p.h)
        dzds, dzdt = gx * p.dx, -gy * p.dy
        n = np.stack([-dzds, -dzdt, np.ones_like(dzds)], -1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        y0, x0 = p.y0, p.x0
        y1, x1 = y0 + p.shape[0], x0 + p.shape[1]
        cy0, cx0, cy1, cx1 = max(y0, 0), max(x0, 0), min(y1, N), min(x1, N)
        sl = (slice(cy0, cy1), slice(cx0, cx1))
        ps = (slice(cy0 - y0, cy1 - y0), slice(cx0 - x0, cx1 - x0))
        BC[sl], R[sl], M[sl], NM[sl] = np.clip(p.bc[ps], 0, 1), np.clip(p.r[ps], 0.04, 1), np.clip(p.m[ps], 0, 1), n[ps]

    def save(arr, role):
        a = (np.clip(arr, 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(a).save(OUT / ('T_CalicheLift_Lockers%s_%s.png' % (vname, role)), optimize=True)

    save(BC, 'BC')
    save(R, 'R')
    save(M, 'M')
    save(NM * 0.5 + 0.5, 'N')
    dx = NM.copy()
    dx[..., 1] *= -1
    save(dx * 0.5 + 0.5, 'N_DX')
    return {'mean_bc': [round(float(x), 3) for x in BC.mean((0, 1))], 'mean_r': round(float(R.mean()), 3), 'metal_px': int((M > 0.5).sum()),
            'max_tilt_deg': round(float(np.degrees(np.arccos(np.clip(NM[..., 2].min(), -1, 1)))), 1)}


if __name__ == '__main__':
    rep = {'size': N, 'scale': A.scale, 'fill': round(A.fill(), 3), 'islands': len(A.isl),
           'px_per_m': {n: round(A.isl[n].px[2] / A.isl[n].w) for n in ('front_A', 'side_l', 'back', 'top', 'in_l', 'door_in', 'slat0_top', 'kick_f')}}
    for vname in VARIANTS:
        rep[vname] = run(vname)
        print(vname, rep[vname], flush=True)
    (OUT / 'paint_report.json').write_text(json.dumps(rep, indent=1) + '\n')
