"""liftpaint: maling av kart i oeyrommet (numpy + Pillow, kjoeres i venv, ikke i Blender).

Hver oey fra liftkit males for seg i meterkoordinater (u mot hoeyre, v opp). Hoeydefeltet (meter) blir normalkart.
Fargene er sRGB 0..1. Eget arbeid; skriftene er systemets Liberation og DejaVu (SIL OFL / Bitstream Vera-lisens), bare
rasterisert til tekstur. Samme fil ligger i lift/soda_machine/ og lift/ice_box/.
"""
import math
import zlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

import liftkit as K

FD = '/usr/share/fonts/truetype/'
FONTS = dict(
    sansb=FD + 'liberation/LiberationSans-Bold.ttf', sans=FD + 'liberation/LiberationSans-Regular.ttf',
    sansbi=FD + 'liberation/LiberationSans-BoldItalic.ttf', narrowb=FD + 'liberation/LiberationSansNarrow-Bold.ttf',
    narrow=FD + 'liberation/LiberationSansNarrow-Regular.ttf', serifb=FD + 'liberation/LiberationSerif-Bold.ttf',
    serifbi=FD + 'liberation/LiberationSerif-BoldItalic.ttf', dejab=FD + 'dejavu/DejaVuSans-Bold.ttf',
    dserifb=FD + 'dejavu/DejaVuSerif-Bold.ttf', mono=FD + 'liberation/LiberationMono-Bold.ttf')
TEXTS = []          # alt som skrives, for ordkontrollen
_fc = {}


def font(name, px):
    k = (name, int(px))
    if k not in _fc:
        _fc[k] = ImageFont.truetype(FONTS[name], max(4, int(px)))
    return _fc[k]


def noise(shape, cell, seed, octaves=4, pers=0.5, stretch=(1.0, 1.0)):
    """Verdistoey 0..1. cell = stoerste celle i piksler. stretch (sx, sy) > 1 strekker langs aksen."""
    h, w = shape
    rng = np.random.RandomState(seed)
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        c = max(1.0, cell / (2 ** o))
        gw, gh = max(2, int(w / (c * stretch[0])) + 2), max(2, int(h / (c * stretch[1])) + 2)
        g = Image.fromarray((rng.rand(gh, gw) * 255).astype(np.uint8))
        out += amp * np.asarray(g.resize((w, h), Image.BICUBIC), np.float32) / 255.0
        tot += amp
        amp *= pers
    return np.clip(out / tot, 0, 1)


def sstep(a, b, x):
    t = np.clip((x - a) / (b - a + 1e-12), 0, 1)
    return t * t * (3 - 2 * t)


def col(c):
    return np.array(c, np.float32)


def hexc(h):
    return np.array([(h >> 16 & 255) / 255.0, (h >> 8 & 255) / 255.0, (h & 255) / 255.0], np.float32)


class Canvas:
    def __init__(s, isl, base=(0.5, 0.5, 0.5), rough=0.5, metal=0.0):
        s.i = isl
        s.pw, s.ph, s.ppm = isl.pw, isl.ph, isl.ppm
        s.w, s.h = isl.w, isl.h
        s.bc = np.empty((s.ph, s.pw, 3), np.float32); s.bc[:] = base
        s.r = np.full((s.ph, s.pw), rough, np.float32)
        s.m = np.full((s.ph, s.pw), metal, np.float32)
        s.hgt = np.zeros((s.ph, s.pw), np.float32)
        u = (np.arange(s.pw) + 0.5) / s.ppm
        v = (s.ph - 0.5 - np.arange(s.ph)) / s.ppm
        s.u, s.v = np.meshgrid(u.astype(np.float32), v.astype(np.float32))
        if isl.cyl is not None:
            c0, a = isl.cyl
            s.z = c0[2] + a[2] * s.v
        else:
            s.z = isl.O[2] + isl.U[2] * s.u + isl.V[2] * s.v
        s.edge = np.minimum(np.minimum(s.u, s.w - s.u), np.minimum(s.v, s.h - s.v))
        s.seed = zlib.crc32(isl.key.encode()) % 100000

    # ---- masker
    def rect(s, x0, y0, x1, y1, rad=0.0, soft=0.0):
        k = s.ppm if soft <= 0 else 1.0 / soft
        if rad <= 0:
            dx = np.minimum(s.u - x0, x1 - s.u)
            dy = np.minimum(s.v - y0, y1 - s.v)
            return np.clip(np.minimum(dx, dy) * k + 0.5, 0, 1)
        cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
        qx = np.abs(s.u - cx) - ((x1 - x0) / 2 - rad)
        qy = np.abs(s.v - cy) - ((y1 - y0) / 2 - rad)
        d = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - rad
        return np.clip(-d * k + 0.5, 0, 1)

    def disc(s, x, y, r, soft=0.0):
        k = s.ppm if soft <= 0 else 1.0 / soft
        return np.clip((r - np.hypot(s.u - x, s.v - y)) * k + 0.5, 0, 1)

    def ring(s, x, y, r0, r1):
        d = np.hypot(s.u - x, s.v - y)
        return np.clip(np.minimum(d - r0, r1 - d) * s.ppm + 0.5, 0, 1)

    def frame(s, x0, y0, x1, y1, t, rad=0.0):
        return np.clip(s.rect(x0, y0, x1, y1, rad) - s.rect(x0 + t, y0 + t, x1 - t, y1 - t, max(0.0, rad - t)), 0, 1)

    def pil(s, fn, aa=2):
        """Tegn med PIL: fn(draw, X, Y, S) der X(x), Y(y) gir piksler og S(len) lengde. -> maske 0..1."""
        im = Image.new('L', (s.pw * aa, s.ph * aa), 0)
        d = ImageDraw.Draw(im)
        fn(d, lambda x: x * s.ppm * aa, lambda y: (s.h - y) * s.ppm * aa, lambda l: l * s.ppm * aa)
        if aa > 1:
            im = im.resize((s.pw, s.ph), Image.BOX)
        return np.asarray(im, np.float32) / 255.0

    def text(s, txt, x, y, cap, fnt='sansb', anchor='mm', stroke=0.0, squeeze=1.0, shear=0.0, track=0.0):
        """Tekst med versalhoeyde cap (meter). squeeze < 1 gjoer den smalere. track = ekstra avstand (andel av cap)."""
        TEXTS.append(txt)
        aa = 2
        px = cap * s.ppm * aa / 0.72
        f = font(fnt, px)
        sw = int(round(stroke * s.ppm * aa))
        if track:
            widths = [f.getlength(ch) for ch in txt]
            tw = sum(widths) + track * cap * s.ppm * aa * (len(txt) - 1)
        else:
            tw = f.getlength(txt)
        asc = px * 0.72
        W, H = int(tw + 4 * sw + px), int(px * 1.6 + 4 * sw)
        im = Image.new('L', (W, H), 0)
        d = ImageDraw.Draw(im)
        bx, by = px / 2 + sw, px * 1.15 + sw          # grunnlinje
        if track:
            cx = bx
            for ch, wd in zip(txt, widths):
                d.text((cx, by), ch, font=f, anchor='ls', fill=255, stroke_width=sw, stroke_fill=255)
                cx += wd + track * cap * s.ppm * aa
        else:
            d.text((bx, by), txt, font=f, anchor='ls', fill=255, stroke_width=sw, stroke_fill=255)
        if shear:
            im = im.transform(im.size, Image.AFFINE, (1, shear, -shear * by, 0, 1, 0), Image.BICUBIC)
        nw = max(1, int(W * squeeze / aa)); nh = max(1, int(H / aa))
        im = im.resize((nw, nh), Image.LANCZOS)
        tw2, bx2, by2, asc2 = tw * squeeze / aa, bx * squeeze / aa, by / aa, asc / aa
        ax = {'l': 0.0, 'm': 0.5, 'r': 1.0}[anchor[0]]
        ay = {'b': 0.0, 's': 0.0, 'm': 0.5, 't': 1.0}[anchor[1]]
        X = x * s.ppm - bx2 - tw2 * ax
        Y = (s.h - y) * s.ppm - by2 + asc2 * ay
        full = Image.new('L', (s.pw, s.ph), 0)
        full.paste(im, (int(round(X)), int(round(Y))))
        return np.asarray(full, np.float32) / 255.0

    # ---- paafoering
    def paint(s, mask, c=None, r=None, m=None, h=None, a=1.0):
        k = np.clip(mask * a, 0, 1)
        if c is not None:
            s.bc += (col(c) - s.bc) * k[..., None]
        if r is not None:
            s.r += (r - s.r) * k
        if m is not None:
            s.m += (m - s.m) * k
        if h is not None:
            s.hgt += h * k

    def shade(s, mask, amount):
        s.bc *= (1 - np.clip(mask, 0, 1) * amount)[..., None]

    def n(s, cell_m, seed=0, **kw):
        return noise((s.ph, s.pw), max(1.5, cell_m * s.ppm), s.seed + seed, **kw)

    # ---- slitasje med aarsak
    def tone(s, amt=0.07, cell=0.25):
        s.bc *= (1 + amt * (s.n(cell, 1) - 0.5) * 2)[..., None]

    def fade(s, amt, top_bias=0.5):
        """Solbleking: krittet, lysere, mindre mettet. Mer oeverst."""
        zf = np.clip((s.z - s.z.min()) / max(1e-6, float(s.z.max() - s.z.min())), 0, 1) if s.z.max() - s.z.min() > 0.05 else 1.0
        k = amt * (1 - top_bias + top_bias * zf) * (0.7 + 0.6 * s.n(0.4, 2, octaves=3))
        k = np.clip(k, 0, 1)
        lum = s.bc @ np.array([0.3, 0.55, 0.15], np.float32)
        chalk = s.bc * 0.45 + lum[..., None] * 0.55 + 0.16
        s.bc += (chalk - s.bc) * k[..., None]
        s.r += (0.82 - s.r) * k * 0.8

    def dust(s, zref=0.0, reach=0.35, amt=0.6, c=(0.60, 0.52, 0.40)):
        """Caliche-stoev og sprut fra bakken: sterkest nederst."""
        k = (1 - sstep(0.0, reach, s.z - zref)) * amt * (0.45 + 0.75 * s.n(0.08, 3))
        s.paint(np.clip(k, 0, 1), c, r=0.92, m=0.0)

    def dust_top(s, amt=0.45, c=(0.62, 0.54, 0.42)):
        k = amt * (0.3 + 0.9 * s.n(0.15, 4)) * (0.6 + 0.4 * sstep(0.0, 0.04, s.edge) )
        s.paint(np.clip(k, 0, 1), c, r=0.93)

    def rust_low(s, zref=0.0, reach=0.16, amt=1.0, seedk=5):
        """Rust ved foten: kryper opp fra underkanten, med blaerer i lakken over."""
        zz = s.z - zref
        n1 = s.n(0.035, seedk, octaves=5)
        n2 = s.n(0.012, seedk + 1, octaves=3)
        thr = sstep(-0.02, reach, zz) * 0.75 + 0.25
        k = sstep(thr - 0.06, thr + 0.04, n1 * 0.75 + n2 * 0.25 + (1 - amt) * -0.3 + 0.12) * (zz < reach * 1.6)
        rustc = col((0.20, 0.085, 0.04))[None, None] * (1 - n2[..., None]) + col((0.50, 0.24, 0.09))[None, None] * n2[..., None]
        s.bc += (rustc - s.bc) * k[..., None]
        s.r += (0.9 - s.r) * k
        s.m *= (1 - k)
        s.hgt += k * (n2 - 0.6) * 0.0006
        halo = np.clip(sstep(thr - 0.16, thr - 0.04, n1 * 0.75 + n2 * 0.25 + 0.12) - k, 0, 1) * (zz < reach * 1.8)
        s.bc += (col((0.42, 0.22, 0.10)) - s.bc) * (halo * 0.35)[..., None]
        s.hgt += halo * 0.0002
        return k

    def chips(s, width=0.007, amt=0.5, c=(0.21, 0.12, 0.08), sides='lrtb'):
        """Avskallet lakk langs kanter (der ting stoeter borti). sides velger hvilke kanter."""
        d = np.full_like(s.u, 9.0)
        if 'l' in sides: d = np.minimum(d, s.u)
        if 'r' in sides: d = np.minimum(d, s.w - s.u)
        if 'b' in sides: d = np.minimum(d, s.v)
        if 't' in sides: d = np.minimum(d, s.h - s.v)
        nn = s.n(0.02, 7, octaves=4)
        k = sstep(1 - amt, 1 - amt + 0.12, nn + (1 - sstep(0, width, d)) * 0.45 - 0.2) * (d < width * 2.2)
        s.paint(k, c, r=0.8, h=-0.00015)
        line = (1 - sstep(0.0, 0.0022, d)) * 0.22
        s.bc += line[..., None] * (1 - s.bc) * 0.5
        return k

    def streak(s, x, y, length, width, c=(0.30, 0.16, 0.08), a=0.6, wob=0.004):
        """Renning nedover fra (x, y): rust eller skittent vann under skruer, laaser og riller."""
        t = np.clip((y - s.v) / max(1e-6, length), -0.5, 1.0)
        wv = width * (0.6 + 0.4 * t)
        cx = x + wob * np.sin(t * 9 + x * 50)
        k = (t > 0) * (t < 1) * np.clip(1 - np.abs(s.u - cx) / np.maximum(wv, 1e-6), 0, 1) ** 1.5 * np.clip(1 - t, 0, 1) ** 0.8
        k = k * (0.55 + 0.45 * s.n(0.01, 9, stretch=(0.4, 4)))
        s.paint(k, c, a=a, r=0.8)

    def dent(s, x, y, r, depth=0.004, scuff=0.25):
        d = np.hypot(s.u - x, s.v - y) / r
        s.hgt -= depth * np.exp(-d * d * 2.2)
        k = np.exp(-d * d * 5) * scuff * s.n(0.006, 11)
        s.paint(k, (0.75, 0.74, 0.72), a=1.0, r=0.6)

    def scratches(s, n, box=None, c=(0.8, 0.8, 0.78), a=0.5, lmax=0.12, seed=0, depth=0.00008):
        rng = np.random.RandomState(s.seed + 31 + seed)
        x0, y0, x1, y1 = box or (0, 0, s.w, s.h)
        segs = []
        for _ in range(n):
            x, y = rng.uniform(x0, x1), rng.uniform(y0, y1)
            ang = rng.uniform(-0.6, 0.6) + (0 if rng.rand() < 0.7 else 1.57)
            l = rng.uniform(0.02, lmax)
            segs.append((x, y, x + l * math.cos(ang), y + l * math.sin(ang)))

        def draw(d, X, Y, S):
            for (xa, ya, xb, yb) in segs:
                d.line([(X(xa), Y(ya)), (X(xb), Y(yb))], fill=255, width=max(1, int(S(0.0012))))
        k = s.pil(draw)
        s.paint(k, c, a=a, h=-depth)

    def seam(s, x0, y0, x1, y1, width=0.003, depth=0.0012, dark=0.35):
        """Fuge eller platekant: smal mork rille (hoeyde + skygge)."""
        if abs(x1 - x0) < 1e-9:
            k = s.rect(x0 - width / 2, min(y0, y1), x0 + width / 2, max(y0, y1))
        else:
            k = s.rect(min(x0, x1), y0 - width / 2, max(x0, x1), y0 + width / 2)
        s.hgt -= depth * k
        s.shade(k, dark)
        return k

    def screw(s, x, y, r=0.005, c=(0.62, 0.62, 0.60), slot=True, rust=0.0, ang=0.6):
        k = s.disc(x, y, r)
        d = np.hypot(s.u - x, s.v - y) / r
        s.paint(k, c, r=0.35, m=1.0)
        s.hgt += k * 0.0012 * np.sqrt(np.clip(1 - d * d * 0.8, 0, 1))
        s.shade(s.ring(x, y, r, r * 1.35), 0.35)
        if slot:
            ca, sa = math.cos(ang), math.sin(ang)
            t = np.abs((s.u - x) * sa - (s.v - y) * ca)
            sl = (t < r * 0.16) * k
            s.shade(sl, 0.7); s.hgt -= sl * 0.0006
            if True:
                t2 = np.abs((s.u - x) * ca + (s.v - y) * sa)
                sl2 = (t2 < r * 0.16) * k
                s.shade(sl2, 0.7); s.hgt -= sl2 * 0.0006
        if rust > 0:
            s.paint(k * s.n(0.004, 13) * rust, (0.36, 0.17, 0.07), r=0.85, m=0.0)
            s.streak(x, y - r * 0.6, 0.05 + 0.10 * rust, r * 1.6, a=0.45 * rust)

    def brushed(s, amt=0.06, vertical=True):
        st = (0.15, 6.0) if vertical else (6.0, 0.15)
        s.bc *= (1 + amt * (s.n(0.02, 15, octaves=3, stretch=st) - 0.5) * 2)[..., None]
        s.r += (s.n(0.03, 16, octaves=2, stretch=st) - 0.5) * 0.12

    def grime(s, mask, c=(0.10, 0.09, 0.08), a=0.5):
        s.paint(mask * (0.4 + 0.6 * s.n(0.02, 17)), c, a=a, r=0.75)


# ====================================================================== atlas
class Atlas:
    def __init__(s, kit, bg=(0.35, 0.33, 0.30)):
        T = kit.tex
        s.T, s.kit = T, kit
        s.bc = np.empty((T, T, 3), np.float32); s.bc[:] = bg
        s.r = np.full((T, T), 0.6, np.float32)
        s.m = np.zeros((T, T), np.float32)
        s.n = np.zeros((T, T, 3), np.float32); s.n[..., 2] = 1
        s.done = set()

    def put(s, cv, nstr=1.0, pad=4, micro=0.00004):
        i = cv.i
        if micro:
            cv.hgt = cv.hgt + (noise((cv.ph, cv.pw), 3.0, cv.seed + 99, octaves=2) - 0.5) * micro
        hp = np.pad(cv.hgt, 1, mode='edge')
        du = (hp[1:-1, 2:] - hp[1:-1, :-2]) * 0.5 * cv.ppm * nstr
        dv = -(hp[2:, 1:-1] - hp[:-2, 1:-1]) * 0.5 * cv.ppm * nstr
        nz = 1.0 / np.sqrt(du * du + dv * dv + 1)
        nm = np.stack([-du * nz, -dv * nz, nz], -1)
        y0, x0 = i.py - pad, i.px - pad
        sl = (slice(y0, y0 + cv.ph + 2 * pad), slice(x0, x0 + cv.pw + 2 * pad))
        s.bc[sl] = np.pad(np.clip(cv.bc, 0, 1), ((pad, pad), (pad, pad), (0, 0)), mode='edge')
        s.r[sl] = np.pad(np.clip(cv.r, 0.04, 1), pad, mode='edge')
        s.m[sl] = np.pad(np.clip(cv.m, 0, 1), pad, mode='edge')
        s.n[sl] = np.pad(nm, ((pad, pad), (pad, pad), (0, 0)), mode='edge')
        s.done.add(i.key)

    def save(s, out, tset):
        import os
        os.makedirs(out, exist_ok=True)
        Image.fromarray((np.clip(s.bc, 0, 1) * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, tset + '_BC.png'))
        Image.fromarray((s.r * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, tset + '_R.png'))
        Image.fromarray((s.m * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, tset + '_M.png'))
        n8 = ((s.n * 0.5 + 0.5) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(n8).save(os.path.join(out, tset + '_N.png'))
        dx = n8.copy(); dx[..., 1] = 255 - dx[..., 1]
        Image.fromarray(dx).save(os.path.join(out, tset + '_N_DX.png'))
        missing = sorted(set(s.kit.isl) - s.done)
        bad = {t: K.text_ok(t) for t in TEXTS if K.text_ok(t)}
        return missing, bad
