"""Station signs: paints the texture sets from numbers (numpy and Pillow, no Blender).

  T_CalicheLift_StationSignPole_*      4096 x 4096   the roadside pole sign
  T_CalicheLift_StationSignFascia_*    2048 x 2048   the name board, the gooseneck lamp, the bay's wall sign
  T_CalicheLift_StationSignSmall_*     2048 x 2048   the forecourt's small signs
  T_CalicheLift_SignDigits_BC/_R       1024 x 512    the price numerals' atlas (6 x 2 cells)
  T_CalicheLift_SignLetters_BC/_R      2048 x 1024   the reader board's letter atlas (12 x 4 cells)

Each region is painted in its own metres (s along +u, t along +v), so wear sits where its cause is. Heights are metres;
the normal map is their slope (OpenGL +Y; _N_DX has green turned). AO and dirt are in the base colour.

  ~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python signs_paint.py OUTDIR [pole|fascia|small|glyphs ...]
"""
import json
import math
import os
import sys
import time

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import signs_spec as SP
from signs_lib import PAD

F32 = np.float32
FD = '/usr/share/fonts/opentype/urw-base35/'
SANS, NARROW, BOOK, BOOK_IT, GOTHIC, SCRIPT = (FD + 'NimbusSans-Bold.otf', FD + 'NimbusSansNarrow-Bold.otf', FD + 'URWBookman-Demi.otf',
                                               FD + 'URWBookman-DemiItalic.otf', FD + 'URWGothic-Demi.otf', FD + 'Z003-MediumItalic.otf')
H_GAIN = 2.0


# ------------------------------------------------------------------ noise
def _h(ix, iy, seed):
    with np.errstate(over='ignore'):
        h = (ix.astype(np.uint32) * np.uint32(374761393) + iy.astype(np.uint32) * np.uint32(668265263)
             + np.uint32((seed * 1013904223 + 12345 + SP.SEED) & 0xffffffff))
        h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
        h = h ^ (h >> np.uint32(16))
    return (h & np.uint32(0xffffff)).astype(F32) * F32(1.0 / 16777216.0)


def vn(x, y, seed=0):
    xf, yf = np.floor(x), np.floor(y)
    ix, iy = xf.astype(np.int64), yf.astype(np.int64)
    fx, fy = (x - xf).astype(F32), (y - yf).astype(F32)
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    a, b, c, d = _h(ix, iy, seed), _h(ix + 1, iy, seed), _h(ix, iy + 1, seed), _h(ix + 1, iy + 1, seed)
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy


def fbm(x, y, seed=0, octaves=4):
    out, amp, tot = 0.0, 1.0, 0.0
    for o in range(octaves):
        k = 2 ** o
        out = out + amp * vn(x * k, y * k, seed + 17 * o)
        tot += amp
        amp *= 0.5
    return np.clip((out / tot - 0.5) * 1.7 + 0.5, 0, 1).astype(F32)


def ss(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return (t * t * (3 - 2 * t)).astype(F32)


def gauss(x, w):
    return np.exp(-(x / w) ** 2).astype(F32)


def mix(c, c2, m):
    return c + (np.asarray(c2, F32) - c) * np.clip(m, 0, 1)[..., None]


def flat(S, c):
    return np.ones(S.shape + (3,), F32) * np.asarray(c, F32)


def spots(S, T, cell, seed, r0, r1, prob=1.0, soft=0.4, gate=None):
    gx, gy = S / cell, T / cell
    ix, iy = np.floor(gx).astype(np.int64), np.floor(gy).astype(np.int64)
    out = np.zeros(S.shape, F32)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            cx, cy = ix + dx, iy + dy
            px, py = cx + _h(cx, cy, seed), cy + _h(cx, cy, seed + 1)
            rr = (r0 + (r1 - r0) * _h(cx, cy, seed + 2) ** 2) / cell
            pick = _h(cx, cy, seed + 3)
            d = np.hypot(gx - px, gy - py)
            m = np.clip((rr - d) / (rr * soft), 0, 1) * (pick < prob)
            out = np.maximum(out, m)
    if gate is not None:
        out = out * gate
    return out.astype(F32)


def weep(mask, S, T, s0, t0, length, width, seed, strength=1.0, wobble=0.004):
    """A run downwards (towards -t) from s0, t0: what rust and dirty water leave. Added into mask by maximum."""
    ppm = 1.0 / (S[0, 1] - S[0, 0])
    c0 = int(max(0, math.floor((s0 - 7 * width - wobble - S[0, 0]) * ppm)))
    c1 = int(min(S.shape[1], math.ceil((s0 + 7 * width + wobble - S[0, 0]) * ppm) + 1))
    r0 = int(max(0, math.floor((T[0, 0] - t0 - width) * ppm)))
    r1 = int(min(S.shape[0], math.ceil((T[0, 0] - (t0 - length)) * ppm) + 1))
    if c1 <= c0 or r1 <= r0:
        return
    w = (slice(r0, r1), slice(c0, c1))
    s, t = S[w], T[w]
    d = t0 - t
    along = np.clip(d / length, 0, 1)
    off = s - s0 - wobble * (vn(t * 23.0, t * 0 + 0.5, seed) - 0.5) * 2 * along
    wd = width * (0.55 + 0.9 * along)
    m = gauss(off, wd) * (1 - along) ** 1.2 * ss(-width, width * 0.6, d)
    m *= 0.6 + 0.4 * vn(s * 300.0, t * 40.0, seed + 5)
    mask[w] = np.maximum(mask[w], m * strength)


def rnd(seed, n=1):
    return np.random.default_rng(SP.SEED * 1000 + seed).random(n)


# ------------------------------------------------------------------ lettering
_CAP = {}


def font_for(path, cap_px):
    if path not in _CAP:
        f = ImageFont.truetype(path, 1000)
        b = f.getbbox('H')
        _CAP[path] = (b[3] - b[1]) / 1000.0
    return ImageFont.truetype(path, max(4, int(round(cap_px / _CAP[path]))))


def text_width(text, path, cap_m, track=0.0):
    f = font_for(path, 400)
    return (sum(f.getlength(c) for c in text) / 400.0 + track * (len(text) - 1)) * cap_m


def layer(r, draw, k=2):
    """A 0..1 mask over the region (pads included), painted by draw(ImageDraw, px) where px(s, t) -> pixel."""
    w, h = r['w_px'] + 2 * PAD, r['h_px'] + 2 * PAD
    im = Image.new('L', (w * k, h * k), 0)
    ppm = r['ppm']

    def px(s, t):
        return ((PAD + s * ppm) * k, (PAD + (r['h'] - t) * ppm) * k)
    draw(ImageDraw.Draw(im), px, ppm * k)
    return np.asarray(im.resize((w, h), Image.LANCZOS), F32) / 255.0


def put(d, px, ppk, text, path, cap_m, s, t, anchor='m', track=0.0, fit=None):
    """Text with its baseline at t; anchor l/m/r at s; track: extra space between letters, in cap heights;
    fit: squeeze the cap height so the line is no wider than this."""
    if fit:
        wide = text_width(text, path, cap_m, track)
        if wide > fit:
            cap_m *= fit / wide
    f = font_for(path, cap_m * ppk)
    widths = [f.getlength(c) for c in text]
    total = sum(widths) + track * cap_m * ppk * (len(text) - 1)
    x, y = px(s, t)
    x -= {'l': 0.0, 'm': total / 2, 'r': total}[anchor]
    for c, wd in zip(text, widths):
        d.text((x, y), c, fill=255, font=f, anchor='ls')
        x += wd + track * cap_m * ppk
    return cap_m


def words(r, items, k=2):
    return layer(r, lambda d, px, ppk: [put(d, px, ppk, *it[:6], **(it[6] if len(it) > 6 else {})) for it in items], k)


def wobble(mask, amp_px, seed, scale=18.0):
    """A hand's unsteadiness: the mask read through a slow displacement."""
    h, w = mask.shape
    yy, xx = np.mgrid[0:h, 0:w].astype(F32)
    dx = (fbm(xx / scale, yy / scale, seed, 2) - 0.5) * 2 * amp_px
    dy = (fbm(xx / scale, yy / scale, seed + 9, 2) - 0.5) * 2 * amp_px
    xs = np.clip(np.round(xx + dx), 0, w - 1).astype(np.int64)
    ys = np.clip(np.round(yy + dy), 0, h - 1).astype(np.int64)
    return mask[ys, xs]


# ------------------------------------------------------------------ colours (sRGB 0..1)
MESA_RED, MESA_RED_FADED = (0.62, 0.115, 0.095), (0.72, 0.33, 0.27)
MUSTARD, MUSTARD_FADED = (0.76, 0.58, 0.17), (0.80, 0.70, 0.42)
ACRYLIC, ACRYLIC_NEW = (0.90, 0.855, 0.70), (0.93, 0.92, 0.86)
ENAMEL = (0.80, 0.79, 0.745)
RUST, RUST_DARK, RUST_BRIGHT = (0.40, 0.205, 0.10), (0.235, 0.125, 0.075), (0.56, 0.31, 0.13)
DUST, SOOT, GRIME = (0.43, 0.39, 0.33), (0.20, 0.195, 0.19), (0.33, 0.29, 0.235)
GALV, GALV_DULL, WHITE_RUST = (0.56, 0.575, 0.58), (0.44, 0.45, 0.45), (0.74, 0.75, 0.74)
STEEL, PRIMER = (0.34, 0.335, 0.33), (0.47, 0.40, 0.36)
DROPPING = (0.88, 0.87, 0.82)
CONCRETE, CONCRETE_DARK = (0.56, 0.54, 0.50), (0.36, 0.34, 0.31)
SPECK = (0.13, 0.095, 0.065)
BRONZE = (0.17, 0.15, 0.13)
CREAM = (0.86, 0.80, 0.64)
NAVY = (0.10, 0.16, 0.34)
INK = (0.07, 0.07, 0.07)


def rusted(col, rough, metal, m, S, T, seed):
    """Lay rust over a surface where m says."""
    tone = fbm(S * 60, T * 60, seed, 3)
    rc = mix(mix(flat(S, RUST), RUST_DARK, ss(0.35, 0.75, tone)), RUST_BRIGHT, ss(0.7, 0.95, fbm(S * 140, T * 140, seed + 3, 2)) * 0.6)
    col = mix(col, rc, m)
    rough = rough + (0.88 - rough) * np.clip(m, 0, 1)
    metal = metal * (1 - np.clip(m, 0, 1) * 0.9)
    return col, rough, metal


def painted(S, T, base, seed, chalk=0.25, chips=0.5, rough=0.42):
    """Old paint on steel: tone drift, chalking, chips down to primer and rust. Returns col, rough, metal, hgt."""
    drift = fbm(S * 2.2, T * 2.2, seed, 4)
    col = flat(S, base) * (0.90 + 0.2 * drift)[..., None]
    grey = col.mean(axis=2, keepdims=True)
    ch = ss(0.45, 0.9, fbm(S * 5, T * 5, seed + 1, 3)) * chalk
    col = col + (grey * 1.12 + 0.05 - col) * ch[..., None]
    ro = np.full(S.shape, rough, F32) + 0.25 * ch + 0.08 * (drift - 0.5)
    me = np.zeros(S.shape, F32)
    # chips come in patches (where something knocked or water sat), never as an even speckle
    patch = ss(0.50, 0.78, fbm(S * 3.1, T * 3.1, seed + 7, 3))
    th = 0.93 - 0.05 * min(chips, 2.0)
    chip = ss(th, th + 0.04, fbm(S * 28, T * 28, seed + 2, 4) * (0.80 + 0.2 * patch))
    core = ss(0.4, 0.8, chip)
    col = mix(col, PRIMER, chip * 0.8)
    col, ro, me = rusted(col, ro, me, core * 0.9, S, T, seed + 4)
    hgt = -0.00035 * chip
    return col, ro, me, hgt


def droppings(col, rough, S, T, pts, seed):
    """Birds: a splat at each (s, t, size) and what ran down from it."""
    m = np.zeros(S.shape, F32)
    for i, (s0, t0, size) in enumerate(pts):
        d = np.hypot((S - s0) * (1.0 + 0.5 * (vn(S * 90, T * 90, seed + i) - 0.5)), T - t0)
        m = np.maximum(m, ss(size, size * 0.45, d))
        weep(m, S, T, s0 + size * 0.2 * (rnd(seed + i)[0] - 0.5), t0, size * (3.0 + 6.0 * rnd(seed + 50 + i)[0]), size * 0.22, seed + i, 0.85, 0.01)
    col = mix(col, DROPPING, m * 0.92)
    col = mix(col, (0.30, 0.31, 0.27), ss(0.6, 0.95, m) * ss(0.62, 0.8, fbm(S * 220, T * 220, seed + 7, 2)) * 0.7)
    return col, rough + (0.8 - rough) * m, m


def screw(col, rough, metal, hgt, S, T, s0, t0, r=0.006, rust=0.7, seed=0):
    d = np.hypot(S - s0, T - t0)
    head = ss(r, r * 0.8, d)
    col = mix(col, STEEL, head * 0.9)
    col = mix(col, RUST_DARK, head * rust * 0.8)
    col = mix(col, RUST, ss(r * 2.6, r, d) * (1 - head) * rust * 0.5)
    slot = head * gauss(T - t0 - (S - s0) * 0.4, r * 0.18)
    col = mix(col, (0.05, 0.04, 0.04), slot * 0.8)
    rough = rough + (0.6 - rough) * head
    hgt = hgt + 0.0012 * head - 0.0008 * slot
    return col, rough, metal, hgt


def sun_fade(col, m):
    """Pigment bleached towards a pale version of itself."""
    grey = col.mean(axis=2, keepdims=True)
    pale = col * 0.45 + grey * 0.25 + 0.30
    return col + (pale - col) * np.clip(m, 0, 1)[..., None]


def mesa_mark(d, px, cx, cy, size, part):
    """Tom's MESA mark (canopy sign, gs_labels): a half sun rising behind a flat-topped mesa. size: the sun's radius."""
    if part == 'sun':
        (x0, y0), (x1, y1) = px(cx - size, cy + size * 1.0 + size), px(cx + size, cy + size * 1.0 - size)
        d.pieslice([x0, y0, x1, y1], 180, 360, fill=255)
    else:
        pts = [(-2.1, 0.60), (-1.3, 0.60), (-0.9, 1.25), (0.9, 1.25), (1.3, 0.60), (2.1, 0.60), (2.1, 0.40), (-2.1, 0.40)]
        d.polygon([px(cx + a * size, cy + (b - 0.25) * size) for a, b in pts], fill=255)


# ================================================================== the pole sign
def lit_bands(S, T, w, pitch, dead=(), seed=0):
    """The fluorescent tubes behind a face: upright bands a little warmer and brighter; dead ones leave a dull strip."""
    k = np.round((S - pitch / 2) / pitch)
    near = gauss(S - (k * pitch + pitch / 2), pitch * 0.33)
    g = 0.84 + 0.16 * near
    for kd in dead:
        g = g * (1 - 0.42 * gauss(S - (kd * pitch + pitch / 2), pitch * 0.6))
    return g * (0.94 + 0.06 * fbm(S * 2, T * 2, seed, 2))


def face_frame(S, T, W, H, fr, seed, base=BRONZE):
    """A cabinet's retainer frame round a face: returns (face mask, frame col, rough, metal, hgt)."""
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    face = ss(fr - 0.0015, fr + 0.0015, edge)
    fc, fro, fme, fh = painted(S, T, base, seed, chalk=0.5, chips=0.9, rough=0.5)
    fc = mix(fc, GRIME, ss(fr * 1.2, 0.0, T) * 0.45)
    rust = ss(0.5, 0.8, fbm(S * 9, T * 9, seed + 20, 3)) * ss(fr * 1.3, 0.0, np.minimum(T, np.minimum(S, W - S))) * 0.8
    fc, fro, fme = rusted(fc, fro, fme, rust, S, T, seed + 21)
    return face, fc, fro, fme, fh


def paint_oval(r, S, T):
    side = r['side']
    A, B = SP.OVAL_A, SP.OVAL_B
    X, Z = S - A, T - B
    ai, bi = A - SP.RETAIN, B - SP.RETAIN
    e = np.sqrt((X / ai) ** 2 + (Z / bi) ** 2)
    face = ss(1.002, 0.998, e)
    sd = 30 if side == 'A' else 60
    # the art: a white field, a red line round it, the mark over the word
    m_line = ss(0.012, 0.004, np.abs(np.sqrt((X / (ai - 0.11)) ** 2 + (Z / (bi - 0.11)) ** 2) - 1.0)) if False else gauss((np.sqrt((X / (ai - 0.10)) ** 2 + (Z / (bi - 0.10)) ** 2) - 1.0) * (bi - 0.10), 0.022)
    m_sun = layer(r, lambda d, px, k: mesa_mark(d, px, A, B + 0.20, 0.30, 'sun'))
    m_mesa = layer(r, lambda d, px, k: mesa_mark(d, px, A, B + 0.20, 0.30, 'mesa'))
    m_word = words(r, [('MESA', SANS, 0.50, A, B - 0.52, 'm', dict(track=0.16))])
    m_sub = words(r, [('GASOLINE', NARROW, 0.105, A, B - 0.75, 'm', dict(track=0.55))])
    col = flat(S, ACRYLIC)
    col = mix(col, MUSTARD, m_sun * (1 - m_mesa))
    red = np.maximum(np.maximum(m_mesa, m_word), np.maximum(m_line, m_sub))
    col = mix(col, MESA_RED, red)
    # sun: face A looks south and has had thirty years of it
    fade = (0.55 if side == 'A' else 0.22) * (0.6 + 0.4 * fbm(S * 0.9, T * 0.9, sd, 3)) * (0.65 + 0.35 * ss(0.0, 2 * B, T))
    col = sun_fade(col, fade * np.maximum(red, m_sun))
    yellowing = 0.5 + 0.5 * fbm(S * 0.7, T * 0.7, sd + 1, 3)
    col = col * (0.93 + 0.07 * yellowing)[..., None]
    # two sheets joined on an H strip down the middle; face B's east sheet was replaced and is whiter
    if side == 'B':
        new = ss(A - 0.004, A + 0.004, S) if False else ss(A + 0.004, A - 0.004, S)
        col = mix(col, flat(S, ACRYLIC_NEW) * (col / np.asarray(ACRYLIC, F32)), new * 0.75 * (1 - np.clip(red + m_sun, 0, 1)))
    joint = gauss(S - A, 0.006)
    col = mix(col, (0.55, 0.53, 0.47), joint * 0.85)
    glow = lit_bands(S, T, 2 * A, 0.34, dead=(2,) if side == 'A' else (), seed=sd + 2)
    col = col * glow[..., None]
    # dirt washed down from the retainer, silt and dead insects inside along the bottom
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(sd + 3, 26)):
        s0 = 0.15 + u * (2 * A - 0.3)
        top = B + bi * math.sqrt(max(0.0, 1 - ((s0 - A) / ai) ** 2))
        weep(wash, S, T, s0, top, 0.25 + 0.9 * rnd(sd + 100 + i)[0], 0.012 + 0.02 * rnd(sd + 200 + i)[0], sd + i, 0.5, 0.012)
    col = mix(col, GRIME, wash * 0.55)
    low = ss(0.30, 0.02, (1 - e) * bi) * ss(0.1, -0.6, Z / bi)
    silt = low * (0.5 + 0.5 * fbm(S * 5, T * 9, sd + 4, 3))
    col = mix(col, (0.24, 0.20, 0.14), silt * 0.7)
    col = mix(col, SPECK, spots(S, T, 0.035, sd + 5, 0.002, 0.007, 0.55, gate=low) * 0.9)
    rough = 0.20 + 0.3 * wash + 0.3 * silt + 0.08 * fbm(S * 3, T * 3, sd + 6, 3)
    hgt = -0.0008 * joint
    # birds on the top of the band
    spl = [(A + (u - 0.5) * 2.2, B + bi * math.sqrt(max(0.0, 1 - (((u - 0.5) * 2.2) / ai) ** 2)) - 0.01, 0.018 + 0.03 * v) for u, v in zip(rnd(sd + 7, 7), rnd(sd + 8, 7))]
    col, rough, _ = droppings(col, rough, S, T, spl, sd + 9)
    if side == 'B':
        # a stone's crack from the lower west rim, a shard gone: the dark of the box and one tube behind
        crack = layer(r, lambda d, px, k: [d.line([px(*p) for p in line], fill=255, width=max(1, int(0.004 * k))) for line in (
            [(2.72, 0.30), (2.55, 0.52), (2.38, 0.60), (2.10, 0.86), (1.98, 1.08)], [(2.55, 0.52), (2.62, 0.80), (2.86, 0.98)],
            [(2.38, 0.60), (2.20, 0.50), (2.02, 0.44)], [(2.72, 0.30), (2.50, 0.28), (2.36, 0.20)])])
        hole = layer(r, lambda d, px, k: d.polygon([px(*p) for p in ((2.72, 0.30), (2.55, 0.52), (2.62, 0.80), (2.80, 0.62), (2.88, 0.44))], fill=255))
        col = mix(col, (0.16, 0.14, 0.11), np.clip(crack * 1.6, 0, 1) * 0.85)
        tube = gauss(S - 2.72, 0.016) * hole
        col = mix(col, (0.035, 0.032, 0.03), hole)
        col = mix(col, (0.80, 0.80, 0.74), tube * 0.9)
        rough = rough + (0.7 - rough) * hole
        hgt = hgt - 0.0015 * np.clip(crack * 1.6, 0, 1) - 0.004 * hole
    # the retainer ring: red enamel on steel, chalked on top, rusting from the screws
    rc, rro, rme, rh = painted(S, T, MESA_RED, sd + 10, chalk=0.6 if side == 'A' else 0.35, chips=0.8, rough=0.45)
    ang = np.arctan2(Z / B, X / A)
    rust = ss(0.45, 0.8, fbm(S * 7, T * 7, sd + 11, 3)) * ss(0.2, -0.9, np.sin(ang)) * 0.75
    for k in range(28):
        a = 2 * math.pi * (k + 0.5) / 28
        s0, t0 = A + (A - SP.RETAIN / 2) * math.cos(a), B + (B - SP.RETAIN / 2) * math.sin(a)
        rc, rro, rme, rh = screw(rc, rro, rme, rh, S, T, s0, t0, 0.007, 0.8, sd + k)
    rc, rro, rme = rusted(rc, rro, rme, rust, S, T, sd + 12)
    f3 = face[..., None]
    col = col * f3 + rc * (1 - f3)
    rough = rough * face + rro * (1 - face)
    metal = rme * (1 - face)
    return col, rough, metal, hgt * face + rh * (1 - face)


def grade_art(r, S, T):
    """The price face's fixed art: three grade bands and the 9/10 tiles. Returns col over an acrylic ground."""
    col = flat(S, ACRYLIC)
    for (name, tone), tc in zip(SP.GRADES, SP.PRICE_ROW_T):
        band = ss(SP.DIGIT_H / 2 + 0.002, SP.DIGIT_H / 2 - 0.002, np.abs(T - tc)) * ss(SP.GRADE_S[0] - 0.002, SP.GRADE_S[0] + 0.002, S) * ss(SP.GRADE_S[1] + 0.002, SP.GRADE_S[1] - 0.002, S)
        col = mix(col, tone, band)
        word = words(r, [(name, NARROW, 0.215, (SP.GRADE_S[0] + SP.GRADE_S[1]) / 2, tc - 0.107, 'm', dict(track=0.10, fit=1.22))])
        col = mix(col, (0.93, 0.91, 0.84), word)
        # the fixed nine tenths
        f0, f1 = SP.FRACTION_S
        frac = words(r, [('9', NARROW, 0.125, (f0 + f1) / 2, tc + 0.025, 'm'), ('10', NARROW, 0.125, (f0 + f1) / 2, tc - 0.165, 'm')])
        bar = ss(0.006, 0.004, np.abs(T - tc + 0.008)) * ss(f0 + 0.012, f0 + 0.016, S) * ss(f1 - 0.012, f1 - 0.016, S)
        col = mix(col, INK, np.maximum(frac, bar))
    return col


def paint_price(r, S, T):
    side = r['side']
    W, H = SP.PRICE_W, SP.PRICE_Z1 - SP.PRICE_Z0
    sd = 300 if side == 'A' else 340
    face, fc, fro, fme, fh = face_frame(S, T, W, H, SP.FRAME, sd, MESA_RED)
    col = grade_art(r, S, T)
    tone = np.clip(1 - np.abs(col - np.asarray(ACRYLIC, F32)).sum(axis=2) * 3, 0, 1)      # 1 on the bare ground
    col = sun_fade(col, (0.5 if side == 'A' else 0.2) * (1 - tone) * (0.6 + 0.4 * fbm(S, T, sd + 1, 3)))
    col = col * (0.92 + 0.08 * fbm(S * 0.8, T * 0.8, sd + 2, 3))[..., None]
    # the numerals' tracks: a dark rail over and under each row, a shadow under the tiles
    hgt = np.zeros(S.shape, F32)
    rough = 0.22 + 0.08 * fbm(S * 3, T * 3, sd + 3, 3)
    for tc in SP.PRICE_ROW_T:
        zone = ss(SP.DIGIT_S[0] - SP.DIGIT_W / 2 - 0.03, SP.DIGIT_S[0] - SP.DIGIT_W / 2 - 0.02, S) * ss(SP.DIGIT_S[2] + SP.DIGIT_W / 2 + 0.03, SP.DIGIT_S[2] + SP.DIGIT_W / 2 + 0.02, S)
        for tt in (tc + SP.DIGIT_H / 2 + 0.012, tc - SP.DIGIT_H / 2 - 0.012):
            rail = gauss(T - tt, 0.007) * zone
            col = mix(col, (0.36, 0.36, 0.35), rail * 0.9)
        col = mix(col, GRIME, ss(0.05, 0.0, T - (tc - SP.DIGIT_H / 2 - 0.012)) * ss(-0.02, 0.0, T - (tc - SP.DIGIT_H / 2 - 0.012)) * zone * 0.25)
    col = col * lit_bands(S, T, W, 0.325, dead=(6,) if side == 'B' else (), seed=sd + 4)[..., None]
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(sd + 5, 16)):
        weep(wash, S, T, 0.1 + u * (W - 0.2), H - SP.FRAME, 0.2 + 0.7 * rnd(sd + 60 + i)[0], 0.012 + 0.016 * rnd(sd + 90 + i)[0], sd + i, 0.5, 0.01)
    col = mix(col, GRIME, wash * 0.5)
    silt = ss(0.16, 0.05, T) * (0.5 + 0.5 * fbm(S * 6, T * 10, sd + 6, 3))
    col = mix(col, (0.24, 0.20, 0.14), silt * 0.65)
    col = mix(col, SPECK, spots(S, T, 0.03, sd + 7, 0.002, 0.006, 0.5, gate=ss(0.22, 0.05, T)) * 0.9)
    spl = [(0.2 + u * (W - 0.4), H - SP.FRAME - 0.005, 0.015 + 0.028 * v) for u, v in zip(rnd(sd + 8, 5), rnd(sd + 9, 5))]
    col, rough, _ = droppings(col, rough + 0.3 * wash + 0.3 * silt, S, T, spl, sd + 10)
    f3 = face[..., None]
    for (s0, t0) in [(x, y) for x in np.linspace(0.3, W - 0.3, 6) for y in (SP.FRAME / 2, H - SP.FRAME / 2)] + [(x, y) for y in np.linspace(0.35, H - 0.35, 3) for x in (SP.FRAME / 2, W - SP.FRAME / 2)]:
        fc, fro, fme, fh = screw(fc, fro, fme, fh, S, T, s0, t0, 0.006, 0.8, sd)
    return col * f3 + fc * (1 - f3), rough * face + fro * (1 - face), fme * (1 - face), hgt * face + fh * (1 - face)


def paint_reader(r, S, T):
    side = r['side']
    W, H = SP.READ_W, SP.READ_Z1 - SP.READ_Z0
    sd = 400 if side == 'A' else 440
    face, fc, fro, fme, fh = face_frame(S, T, W, H, SP.FRAME, sd, MESA_RED)
    col = flat(S, ACRYLIC) * (0.92 + 0.08 * fbm(S * 0.8, T * 0.8, sd + 1, 3))[..., None]
    # where letters sat for years the sheet stayed whiter
    c = np.floor((S - SP.letter_s(0) + SP.LETTER_PITCH / 2) / SP.LETTER_PITCH)
    hgt = np.zeros(S.shape, F32)
    for row, tc in enumerate(SP.READ_ROW_T):
        inrow = ss(SP.LETTER_H / 2, SP.LETTER_H / 2 - 0.004, np.abs(T - tc))
        cs = SP.letter_s(0) + c * SP.LETTER_PITCH
        incol = ss(SP.LETTER_W / 2, SP.LETTER_W / 2 - 0.004, np.abs(S - cs)) * (c >= 0) * (c < SP.READ_COLS)
        was = (_h(c.astype(np.int64), np.full(c.shape, row, np.int64), sd + 2) < 0.6)
        col = mix(col, ACRYLIC_NEW, inrow * incol * was * 0.45)
        for tt in (tc + SP.LETTER_H / 2 + 0.011, tc - SP.LETTER_H / 2 - 0.011):
            rail = gauss(T - tt, 0.006)
            col = mix(col, (0.50, 0.50, 0.48), rail * 0.9)
            col = mix(col, GRIME, ss(0.03, 0.0, tt - T) * ss(-0.01, 0.0, tt - T) * 0.2)
    col = col * lit_bands(S, T, W, 0.325, dead=(1,) if side == 'A' else (), seed=sd + 3)[..., None]
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(sd + 5, 14)):
        weep(wash, S, T, 0.1 + u * (W - 0.2), H - SP.FRAME, 0.2 + 0.6 * rnd(sd + 60 + i)[0], 0.012 + 0.016 * rnd(sd + 90 + i)[0], sd + i, 0.5, 0.01)
    col = mix(col, GRIME, wash * 0.5)
    silt = ss(0.14, 0.05, T) * (0.5 + 0.5 * fbm(S * 6, T * 10, sd + 6, 3))
    col = mix(col, (0.24, 0.20, 0.14), silt * 0.65)
    col = mix(col, SPECK, spots(S, T, 0.03, sd + 7, 0.002, 0.006, 0.5, gate=ss(0.2, 0.05, T)) * 0.9)
    rough = 0.22 + 0.08 * fbm(S * 3, T * 3, sd + 8, 3) + 0.3 * wash + 0.3 * silt
    if side == 'A':
        # the cracked sheet: a rock from the road, low on the east end; a corner piece gone
        crack = layer(r, lambda d, px, k: [d.line([px(*p) for p in line], fill=255, width=max(1, int(0.004 * k))) for line in (
            [(2.55, 0.118), (2.33, 0.122), (2.12, 0.30), (1.86, 0.42), (1.70, 0.40)], [(2.33, 0.122), (2.26, 0.52), (2.36, 0.70), (2.34, 0.86)],
            [(2.12, 0.30), (2.04, 0.16), (2.06, 0.05)], [(2.26, 0.52), (2.06, 0.60)])])
        hole = layer(r, lambda d, px, k: d.polygon([px(*p) for p in ((2.55, 0.118), (2.33, 0.122), (2.30, 0.085), (2.40, 0.05), (2.55, 0.05))], fill=255))
        ck = np.clip(crack * 1.6, 0, 1)
        col = mix(col, (0.16, 0.14, 0.11), ck * 0.85)
        col = mix(col, (0.035, 0.032, 0.03), hole)
        col = mix(col, (0.80, 0.80, 0.74), gauss(S - 2.44, 0.012) * hole * 0.9)
        rough = rough + (0.7 - rough) * hole
        hgt = hgt - 0.0015 * ck - 0.004 * hole
    spl = [(0.2 + u * (W - 0.4), H - SP.FRAME - 0.005, 0.015 + 0.03 * v) for u, v in zip(rnd(sd + 10, 6), rnd(sd + 11, 6))]
    col, rough, _ = droppings(col, rough, S, T, spl, sd + 12)
    for (s0, t0) in [(x, y) for x in np.linspace(0.3, W - 0.3, 6) for y in (SP.FRAME / 2, H - SP.FRAME / 2)] + [(x, H / 2) for x in (SP.FRAME / 2, W - SP.FRAME / 2)]:
        fc, fro, fme, fh = screw(fc, fro, fme, fh, S, T, s0, t0, 0.006, 0.8, sd)
    f3 = face[..., None]
    return col * f3 + fc * (1 - f3), rough * face + fro * (1 - face), fme * (1 - face), hgt * face + fh * (1 - face)


def paint_arrow(r, S, T):
    side = r['side']
    sd = 500 if side == 'A' else 520
    x = (SP.ARROW_W / 2 - S) if side == 'B' else (S - SP.ARROW_W / 2)       # the arrow's own x: its point is at -x (west)
    z = T - SP.ARROW_H / 2
    col, rough, metal, hgt = painted(S, T, (0.82, 0.62, 0.10), sd, chalk=0.5 if side == 'A' else 0.3, chips=0.8)
    # the red border: its distance from the arrow's outline, by hand
    tail = np.maximum(np.abs(z) - SP.ARROW_TAIL, np.maximum(x - SP.ARROW_HALF, SP.ARROW_NECK - x))
    k = SP.ARROW_HEAD / (SP.ARROW_NECK + SP.ARROW_HALF)
    head = np.maximum((np.abs(z) - (x + SP.ARROW_HALF) * k) / math.hypot(1, k), x - SP.ARROW_NECK)
    inside = -np.minimum(tail, head)
    col = mix(col, MESA_RED, ss(0.050, 0.046, inside) * ss(0.014, 0.018, inside))
    # the sockets' scorched rings and what ran from them
    run = np.zeros(S.shape, F32)
    for (bx, bz, _) in bulb_places():
        s0 = SP.ARROW_W / 2 - bx if side == 'B' else SP.ARROW_W / 2 + bx
        d = np.hypot(S - s0, z - bz)
        col = mix(col, SOOT, ss(0.058, 0.036, d) * 0.55)
        weep(run, S, T, s0, SP.ARROW_H / 2 + bz - 0.03, 0.10 + 0.1 * rnd(sd + int(bx * 100) % 50)[0], 0.008, sd + int(bx * 77) % 90, 0.7, 0.004)
    col, rough, metal = rusted(col, rough, metal, run * 0.8, S, T, sd + 2)
    edge = ss(0.03, 0.0, inside) * ss(0.5, 0.8, fbm(S * 10, T * 10, sd + 3, 3)) * (inside > -0.02)
    col, rough, metal = rusted(col, rough, metal, edge * 0.8, S, T, sd + 4)
    return col, rough, metal, hgt


def bulb_places():
    import signs_bulbs
    return signs_bulbs.PLACES


def paint_band_oval(r, S, T):
    """The oval's band. s: once round from the bottom, by the east, the top (s = half), the west. t: from face A to face B."""
    per, D = r['w'], r['h']
    phi = S / per * 2 * math.pi
    up = -np.cos(phi)                                 # -1 at the bottom, +1 on top
    col, rough, metal, hgt = painted(S, T, MESA_RED, 600, chalk=0.3, chips=0.7)
    col = sun_fade(col, ss(0.2, 1.0, up) * 0.5)
    col = mix(col, DUST, ss(0.5, 1.0, up) * (0.3 + 0.4 * fbm(S * 3, T * 12, 601, 3)))
    for k in range(int(per / 0.28)):
        for tt in (0.03, D - 0.03):
            col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, (k + 0.5) * 0.28, tt, 0.007, 0.8, 602 + k)
    seam = gauss(S - per / 2 * 0 - 0.02, 0.004) + gauss(S - per * 0.5, 0.004)
    col = mix(col, (0.12, 0.08, 0.07), np.clip(seam, 0, 1) * 0.8)
    rust = ss(-0.45, -1.0, up) * ss(0.5, 0.8, fbm(S * 6, T * 14, 603, 3))
    drain = sum(gauss(np.hypot(S - s0, T - D / 2), 0.012) for s0 in (0.35, per - 0.35, 1.2, per - 1.2))
    col = mix(col, (0.03, 0.03, 0.03), np.clip(drain * 1.5 - 0.5, 0, 1))
    col, rough, metal = rusted(col, rough, metal, np.clip(rust * 0.85 + drain * 0.9, 0, 1), S, T, 604)
    top = ss(0.75, 1.0, up)
    spl = [(per / 2 + (u - 0.5) * 2.6, 0.04 + v * (D - 0.08), 0.02 + 0.03 * w) for u, v, w in zip(rnd(605, 16), rnd(606, 16), rnd(607, 16))]
    m = np.zeros(S.shape, F32)
    for (s0, t0, size) in spl:
        m = np.maximum(m, ss(size, size * 0.4, np.hypot((S - s0) * 0.5, T - t0) * (1 + 0.5 * (vn(S * 60, T * 60, 608) - 0.5))))
    col = mix(col, DROPPING, m * top * 0.9)
    return col, rough + (0.8 - rough) * m * top, metal, hgt


def paint_cab_edge(r, S, T):
    """A cabinet's returns in one strip: the bottom, the east end, the top, the west end; t from face A to face B."""
    W, H, D = r['w_face'], r['h_face'], r['h']
    sd = 700 + int(W * 10 + H * 100) % 50
    col, rough, metal, hgt = painted(S, T, ENAMEL, sd, chalk=0.35, chips=0.6)
    bottom, east = ss(W + 0.002, W - 0.002, S), ss(W - 0.002, W + 0.002, S) * ss(W + H + 0.002, W + H - 0.002, S)
    top = ss(W + H - 0.002, W + H + 0.002, S) * ss(2 * W + H + 0.002, 2 * W + H - 0.002, S)
    west = ss(2 * W + H - 0.002, 2 * W + H + 0.002, S)
    # the top: dust, droppings; the bottom: rust at the drain holes and along the lap; the ends: runs down from the top corners
    col = mix(col, DUST, top * (0.35 + 0.35 * fbm(S * 4, T * 14, sd + 1, 3)))
    spl = np.zeros(S.shape, F32)
    for u, v, w in zip(rnd(sd + 2, 22), rnd(sd + 3, 22), rnd(sd + 4, 22)):
        s0, t0, size = W + H + 0.1 + u * (W - 0.2), 0.03 + v * (D - 0.06), 0.018 + 0.03 * w
        spl = np.maximum(spl, ss(size, size * 0.4, np.hypot((S - s0) * 0.6, T - t0) * (1 + 0.5 * (vn(S * 60, T * 60, sd + 5) - 0.5))))
    col = mix(col, DROPPING, spl * top * 0.9)
    rust = bottom * ss(0.55, 0.82, fbm(S * 6, T * 14, sd + 6, 3))
    drain = sum(gauss(np.hypot(S - s0, T - D / 2), 0.010) for s0 in (0.3, W / 2 - 0.25, W / 2 + 0.25, W - 0.3)) * bottom
    col = mix(col, (0.03, 0.03, 0.03), np.clip(drain * 1.5 - 0.5, 0, 1))
    seam = gauss(T - D / 2, 0.003) * (east + west)
    col = mix(col, GRIME, seam * 0.7)
    streak = (east + west) * ss(0.5, 0.8, fbm(S * 2.2, T * 60, sd + 7, 3)) * 0.45
    col = mix(col, GRIME, streak)
    col, rough, metal = rusted(col, rough, metal, np.clip(rust * 0.85 + drain * 0.9 + seam * 0.5 * ss(0.5, 0.7, fbm(S * 8, T * 8, sd + 8, 2)), 0, 1), S, T, sd + 9)
    for s0 in list(np.arange(0.15, 2 * (W + H), 0.42)):
        for tt in (0.022, D - 0.022):
            col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, s0, tt, 0.005, 0.7, sd)
    return col, rough + 0.3 * spl * top, metal, hgt


def pole_surface(S, Z, girth, seed):
    """The shaft: white paint gone chalky, rust climbing from the weld and running from every clamp. Z: metres over the pivot."""
    col, rough, metal, hgt = painted(S, Z * 0.6, (0.80, 0.79, 0.76), seed, chalk=0.5, chips=0.75, rough=0.5)
    # the south-west side takes the sun and the wind's sand: thinner paint there
    sunny = 0.5 + 0.5 * np.cos((S / girth - 0.62) * 2 * math.pi)
    thin = ss(0.74, 0.90, fbm(S * 9, Z * 3, seed + 1, 4) * (0.70 + 0.3 * sunny))
    col = mix(col, PRIMER, thin * 0.6)
    col, rough, metal = rusted(col, rough, metal, ss(0.5, 0.9, thin) * 0.6, S, Z, seed + 2)
    # the weld at the flange: rust creeping up, blistering the paint
    creep = ss(0.34 + 0.22 * fbm(S * 7, Z * 2, seed + 3, 3), 0.0, Z - SP.FLANGE_Z1)
    blister = spots(S + 0.02 * fbm(S * 30, Z * 30, seed + 8, 2), Z, 0.045, seed + 4, 0.003, 0.012, 0.3, gate=ss(0.55, 0.12, Z - SP.FLANGE_Z1) * ss(0.35, 0.65, fbm(S * 6, Z * 4, seed + 9, 3)))
    col, rough, metal = rusted(col, rough, metal, np.clip(creep * 0.95 + blister * 0.7, 0, 1), S, Z, seed + 5)
    hgt = hgt + 0.0006 * blister - 0.0003 * creep
    # splash and dust low down
    col = mix(col, DUST, ss(1.0, 0.45, Z) * 0.3 * (0.6 + 0.4 * fbm(S * 12, Z * 5, seed + 6, 3)))
    return col, rough, metal, hgt


def paint_pole_low(r, S, T):
    girth = r['w']
    Z = T + SP.FLANGE_Z1
    col, rough, metal, hgt = pole_surface(S, Z, girth, 800)
    run = np.zeros(S.shape, F32)
    west = girth * 0.5
    # the hand hole's cover (west side, 0.95 m), the switch box's two straps (1.22 and 1.52), the conduit's clips
    cov = ss(1.0, 0.9, np.hypot((S - west + 0.19) / 0.055, (Z - 0.95) / 0.095))
    col = mix(col, (0.72, 0.71, 0.68), cov * 0.8)
    hgt = hgt + 0.002 * cov
    for dz in (-0.075, 0.075):
        col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, west - 0.19, 0.95 + dz - SP.FLANGE_Z1, 0.006, 0.9, 801)
        weep(run, S, T, west - 0.19, 0.95 + dz - SP.FLANGE_Z1, 0.3, 0.007, 802, 0.8, 0.003)
    weep(run, S, T, west - 0.19, 0.855 - SP.FLANGE_Z1, 0.42, 0.03, 803, 0.6, 0.006)
    for zz in (1.22, 1.52):
        for i, u in enumerate(rnd(804 + int(zz * 10), 9)):
            weep(run, S, T, u * girth, zz - 0.02 - SP.FLANGE_Z1, 0.15 + 0.5 * rnd(820 + i)[0], 0.006 + 0.008 * rnd(840 + i)[0], 805 + i, 0.75, 0.004)
    # the card bracket's clamps are just above this region: their runs come down into it
    for i, u in enumerate(rnd(860, 7)):
        weep(run, S, T, girth * (0.3 + 0.4 * u), r['h'] + 0.02, 0.4 + 0.9 * rnd(870 + i)[0], 0.007 + 0.008 * rnd(880 + i)[0], 861 + i, 0.7, 0.005)
    col, rough, metal = rusted(col, rough, metal, run * 0.85, S, T, 890)
    # a bumper's kiss on the road side (east, s 0), down to steel; tape and the ghost of a notice facing the forecourt (west)
    sw = np.minimum(S, girth - S)
    scrape = ss(0.05, 0.02, np.abs(Z - 0.62 - 0.05 * np.sin(sw * 40))) * ss(0.17, 0.05, sw) * ss(0.35, 0.6, fbm(S * 60, Z * 8, 891, 3))
    col = mix(col, STEEL, scrape * 0.85)
    metal = metal + (0.85 - metal) * scrape * 0.7
    rough = rough + (0.38 - rough) * scrape
    hgt = hgt - 0.0005 * scrape
    note = ss(0.105, 0.10, np.abs(S - west - 0.16)) * ss(0.14, 0.135, np.abs(Z - 1.52))
    col = mix(col, (0.86, 0.85, 0.82), note * 0.5 * (0.7 + 0.3 * fbm(S * 30, Z * 30, 892, 2)))
    for (ds, dz) in ((-0.085, 0.125), (0.085, 0.125), (-0.085, -0.125), (0.09, -0.118)):
        tape = ss(0.028, 0.024, np.abs(S - west - 0.16 - ds - (Z - 1.52 - dz) * 0.5)) * ss(0.012, 0.010, np.abs(Z - 1.52 - dz + (S - west - 0.16 - ds) * 0.5))
        col = mix(col, (0.62, 0.55, 0.36), tape * 0.75)
        rough = rough + (0.3 - rough) * tape
    return col, rough, metal, hgt


def paint_pole_high(r, S, T):
    girth = r['w']
    col, rough, metal, hgt = pole_surface(S, T + SP.POLE_LOW_Z1, girth, 900)
    run = np.zeros(S.shape, F32)
    # the bracket's two clamps (t 0.18 and 0.48), the arrow's saddle (0.51), the reader's (1.10), then the two short gaps
    for tt, n, ln in ((0.18, 6, 0.4), (0.48, 6, 0.25), (0.51, 8, 0.25), (1.10, 12, 0.5), (1.35, 8, 0.12), (1.70, 8, 0.2)):
        for i, u in enumerate(rnd(901 + int(tt * 100), n)):
            weep(run, S, T, u * girth, tt, ln * (0.4 + rnd(910 + i + int(tt * 50))[0]), 0.007 + 0.01 * rnd(930 + i)[0], 902 + i, 0.8, 0.005)
    col, rough, metal = rusted(col, rough, metal, run * 0.85, S, T, 940)
    return col, rough, metal, hgt


def concrete(S, T, seed):
    tone = fbm(S * 3, T * 3, seed, 4)
    col = flat(S, CONCRETE) * (0.86 + 0.26 * tone)[..., None]
    pits = spots(S, T, 0.02, seed + 1, 0.0015, 0.006, 0.7)
    agg = spots(S, T, 0.035, seed + 2, 0.004, 0.011, 0.35)
    col = mix(col, CONCRETE_DARK, pits * 0.7)
    col = mix(col, (0.50, 0.44, 0.38), agg * 0.35)
    rough = 0.82 + 0.1 * tone
    hgt = -0.0018 * pits + 0.0006 * agg + 0.0008 * (fbm(S * 40, T * 40, seed + 3, 3) - 0.5)
    return col, rough, np.zeros(S.shape, F32), hgt


def paint_pier_side(r, S, T):
    """The concrete foot's side. s round it (0 = east), t up from 0.30 m under the ground."""
    girth = 2 * math.pi * SP.PIER_R
    col, rough, metal, hgt = concrete(S, T, 1000)
    Z = T + SP.PIER_Z0
    # the cardboard form's spiral, the pour's cold line, a broken lip
    spiral = gauss(((T - S * 0.11) % 0.115) - 0.057, 0.004)
    hgt = hgt + 0.0009 * spiral
    col = mix(col, CONCRETE_DARK, spiral * 0.18)
    cold = gauss(Z - 0.17 - 0.012 * np.sin(S * 9), 0.006)
    col = mix(col, CONCRETE_DARK, cold * 0.35)
    lip = ss(0.06, 0.0, SP.PIER_Z1 - Z) * ss(0.55, 0.75, fbm(S * 8, T * 3, 1001, 3))
    col = mix(col, (0.50, 0.47, 0.42), lip * 0.6)
    hgt = hgt - 0.004 * lip
    # rust from the six anchor bolts and the flange, white paint that ran when the pole was painted
    run = np.zeros(S.shape, F32)
    for k in range(SP.BOLTS):
        s0 = girth * (k + 0.5) / SP.BOLTS
        weep(run, S, T, s0, r['h'] - 0.02, 0.35 + 0.3 * rnd(1002 + k)[0], 0.016 + 0.02 * rnd(1010 + k)[0], 1003 + k, 0.8, 0.012)
    for i, u in enumerate(rnd(1020, 9)):
        weep(run, S, T, u * girth, r['h'] - 0.02, 0.12 + 0.3 * rnd(1030 + i)[0], 0.01, 1021 + i, 0.5, 0.008)
    col = mix(col, mix(flat(S, RUST), RUST_BRIGHT, fbm(S * 20, T * 20, 1040, 2)), run * 0.7)
    drips = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(1050, 7)):
        weep(drips, S, T, girth * (0.35 + 0.4 * u), r['h'] - 0.03, 0.06 + 0.2 * rnd(1060 + i)[0], 0.006, 1051 + i, 0.9, 0.003)
    col = mix(col, (0.80, 0.79, 0.76), ss(0.3, 0.6, drips) * 0.85)
    # the ground's splash, damp and oil at the foot, a dog's corner on the forecourt side
    col = mix(col, DUST, ss(0.22, 0.0, Z) * (0.35 + 0.4 * fbm(S * 9, T * 9, 1070, 3)))
    col = mix(col, CONCRETE_DARK, ss(0.05, -0.02, Z) * 0.6)
    dog = gauss(S - girth * 0.47, 0.10) * ss(0.30, 0.0, Z) * (0.5 + 0.5 * fbm(S * 14, T * 5, 1071, 3))
    col = mix(col, (0.30, 0.27, 0.22), dog * 0.55)
    return col, rough - 0.15 * dog, metal, hgt


def paint_pier_top(r, S, T):
    c = r['w'] / 2
    X, Y = S - c, T - c
    d = np.hypot(X, Y)
    col, rough, metal, hgt = concrete(S, T, 1100)
    grout = ss(SP.GROUT_R + 0.004, SP.GROUT_R - 0.004, d)
    col = mix(col, (0.47, 0.46, 0.44), grout * 0.8)
    ring = ss(0.065, 0.0, d - SP.FLANGE_R) * ss(-0.03, 0.0, d - SP.FLANGE_R) * (0.5 + 0.5 * fbm(S * 14, T * 14, 1101, 3))
    col = mix(col, RUST, ring * 0.75)
    ang = np.arctan2(Y, X)
    crack = np.zeros(S.shape, F32)
    for k in (0, 2, 3, 5):
        a0 = 2 * math.pi * (k + 0.5) / SP.BOLTS
        da = np.angle(np.exp(1j * (ang - a0 - 0.05 * np.sin(d * 60))))
        crack = np.maximum(crack, gauss(da * d, 0.0025) * ss(SP.FLANGE_R - 0.02, SP.FLANGE_R + 0.01, d))
    col = mix(col, (0.16, 0.15, 0.14), crack * 0.85)
    hgt = hgt - 0.002 * crack
    sand = ss(0.5, 0.75, fbm(S * 9, T * 9, 1102, 3)) * ss(SP.FLANGE_R + 0.005, SP.FLANGE_R + 0.03, d)
    col = mix(col, (0.60, 0.52, 0.40), sand * 0.5)
    return col, rough, metal, hgt


def paint_flange(r, S, T):
    c = r['w'] / 2
    X, Y = S - c, T - c
    d = np.hypot(X, Y)
    col, rough, metal, hgt = painted(S, T, (0.80, 0.79, 0.76), 1200, chalk=0.4, chips=1.6)
    rust = np.clip(ss(0.6, 0.85, fbm(S * 9, T * 9, 1201, 3)) * 0.7 + ss(SP.POLE_R + 0.05, SP.POLE_R + 0.005, d) + ss(SP.FLANGE_R - 0.03, SP.FLANGE_R, d), 0, 1)
    for k in range(SP.BOLTS):
        a = 2 * math.pi * (k + 0.5) / SP.BOLTS
        rust = np.maximum(rust, ss(0.055, 0.02, np.hypot(X - SP.BOLT_RING * math.cos(a), Y - SP.BOLT_RING * math.sin(a))))
    col, rough, metal = rusted(col, rough, metal, rust * 0.92, S, T, 1202)
    col = mix(col, DUST, ss(0.5, 0.8, fbm(S * 8, T * 8, 1203, 3)) * 0.35)
    return col, rough, metal, hgt


def paint_steel(r, S, T):
    col, rough, metal, hgt = painted(S, T, (0.72, 0.71, 0.68), 1300, chalk=0.4, chips=1.5)
    col, rough, metal = rusted(col, rough, metal, ss(0.62, 0.85, fbm(S * 6, T * 6, 1301, 3)) * 0.8, S, T, 1302)
    return col, rough, metal, hgt


def paint_galv(r, S, T):
    sp = fbm(S * 45, T * 45, 1400, 2)
    col = mix(flat(S, GALV_DULL), GALV, ss(0.35, 0.65, sp))
    col = mix(col, WHITE_RUST, ss(0.62, 0.85, fbm(S * 12, T * 12, 1401, 3)) * 0.45)
    rust = ss(0.80, 0.95, fbm(S * 5, T * 5, 1402, 3))
    rough = 0.42 + 0.2 * sp
    metal = np.full(S.shape, 0.85, F32)
    col, rough, metal = rusted(col, rough, metal, rust * 0.7, S, T, 1403)
    return col, rough, metal, np.zeros(S.shape, F32)


def paint_swbox(r, S, T):
    """The sign's disconnect: a grey box, its handle on the right, a label. The front is s 0..0.20, t 0..0.30."""
    col, rough, metal, hgt = painted(S, T, (0.42, 0.44, 0.43), 1500, chalk=0.5, chips=1.0, rough=0.45)
    lab = ss(0.062, 0.060, np.abs(S - 0.095)) * ss(0.022, 0.020, np.abs(T - 0.235))
    col = mix(col, (0.80, 0.78, 0.70), lab * 0.9)
    col = mix(col, INK, words(r, [('SIGN LIGHTS', NARROW, 0.014, 0.095, 0.228, 'm', dict(track=0.12))]) * 0.9)
    seam = np.maximum(gauss(np.abs(S - 0.10) - 0.088, 0.0016) * (T < 0.292) * (T > 0.008), gauss(np.abs(T - 0.15) - 0.142, 0.0016) * (S < 0.19) * (S > 0.01))
    col = mix(col, (0.08, 0.08, 0.08), seam * 0.8)
    hgt = hgt - 0.0008 * seam
    rust = ss(0.03, 0.0, T) * (S < 0.2) + ss(0.4, 0.7, fbm(S * 30, T * 30, 1501, 3)) * seam
    col, rough, metal = rusted(col, rough, metal, np.clip(rust, 0, 1) * 0.8, S, T, 1502)
    return col, rough, metal, hgt


def paint_yellow(r, S, T):
    col, rough, metal, hgt = painted(S, T, (0.82, 0.62, 0.10), 1600, chalk=0.4, chips=1.1)
    col, rough, metal = rusted(col, rough, metal, ss(0.68, 0.88, fbm(S * 5, T * 5, 1601, 3)) * 0.6, S, T, 1602)
    return col, rough, metal, hgt


def paint_nest(r, S, T):
    a = fbm(S * 40 + 5 * fbm(S * 9, T * 9, 1700, 2), T * 160, 1701, 3)
    b = fbm(S * 160, T * 40 + 5 * fbm(S * 9, T * 9, 1702, 2), 1703, 3)
    tw = np.maximum(ss(0.55, 0.8, a), ss(0.6, 0.85, b))
    col = mix(flat(S, (0.20, 0.16, 0.11)), (0.52, 0.44, 0.30), tw)
    col = mix(col, DROPPING, spots(S, T, 0.06, 1704, 0.006, 0.02, 0.5) * 0.8)
    return col, np.full(S.shape, 0.95, F32), np.zeros(S.shape, F32), 0.004 * tw


def paint_bulb(r, S, T):
    c = r['w'] / 2
    d = np.hypot(S - c, T - c)
    col = mix(flat(S, (1.0, 0.72, 0.22)), (1.0, 0.92, 0.6), ss(0.03, 0.0, d))
    col = mix(col, (0.5, 0.33, 0.1), ss(0.5, 0.8, fbm(S * 90, T * 90, 1800, 2)) * 0.35)
    return col, np.full(S.shape, 0.25, F32), np.zeros(S.shape, F32), np.zeros(S.shape, F32)


# ================================================================== the fascia set
_BOARD = {}


def board_art(ppm):
    """The whole 7.2 m board's lettering as masks at ppm, made once and cut into the three sheets."""
    if ppm in _BOARD:
        return _BOARD[ppm]
    W, H = SP.BOARD_W, SP.BOARD_H
    r = dict(w_px=int(math.ceil(W * ppm)), h_px=int(math.ceil(H * ppm)), w=W, h=H, ppm=ppm)
    name = [(SP.BOARD_NAME, BOOK, 0.36, W / 2, 0.335, 'm', dict(track=0.07, fit=5.25))]
    cap = 0.36 * min(1.0, 5.25 / text_width(SP.BOARD_NAME, BOOK, 0.36, 0.07))
    m_name = words(r, name)
    m_shadow = words(r, [(SP.BOARD_NAME, BOOK, 0.36, W / 2 + 0.016, 0.335 - 0.016, 'm', dict(track=0.07, fit=5.25))])
    m_small = words(r, [('GROCERY - ICE - GAS - OIL', NARROW, 0.082, W / 2, 0.135, 'm', dict(track=0.45))])
    marks = {}
    for part in ('sun', 'mesa'):
        marks[part] = layer(r, lambda d, px, k: [mesa_mark(d, px, cx, 0.36, 0.19, part) for cx in (0.55, W - 0.55)])
    ring = layer(r, lambda d, px, k: [d.ellipse([px(cx - 0.36, 0.45 + 0.36)[0], px(cx - 0.36, 0.45 + 0.36)[1], px(cx + 0.36, 0.45 - 0.36)[0], px(cx + 0.36, 0.45 - 0.36)[1]], outline=255, width=max(1, int(0.018 * k))) for cx in (0.55, W - 0.55)])
    _BOARD[ppm] = dict(name=m_name, shadow=m_shadow, small=m_small, sun=marks['sun'], mesa=marks['mesa'], ring=ring, cap=cap)
    return _BOARD[ppm]


def paint_board(r, S, T):
    """One of the name board's three steel sheets, sign-painted: s runs on across the sheets."""
    k = r['panel']
    PW, H, W = SP.BOARD_W / SP.BOARD_PANELS, SP.BOARD_H, SP.BOARD_W
    G = S + k * PW
    art = board_art(r['ppm'])
    x0 = int(round(k * PW * r['ppm']))
    cut = {n: art[n][:, x0:x0 + S.shape[1]] for n in ('name', 'shadow', 'small', 'sun', 'mesa', 'ring')}
    for n in cut:                                    # the last sheet's pad may reach past the art
        if cut[n].shape[1] < S.shape[1]:
            cut[n] = np.pad(cut[n], ((0, 0), (0, S.shape[1] - cut[n].shape[1])))
    ground = CREAM if k != 2 else (0.90, 0.86, 0.73)             # the north sheet was replaced and repainted: a shade off
    col = flat(S, ground) * (0.93 + 0.1 * fbm(G * 1.3, T * 1.3, 2000, 4))[..., None]
    brush = fbm(G * 6, T * 160, 2001, 3)
    col = col * (0.97 + 0.05 * brush)[..., None]
    edge = np.minimum(np.minimum(G, W - G), np.minimum(T, H - T))
    stripe = ss(0.052, 0.056, edge) * ss(0.072, 0.068, edge)
    col = mix(col, NAVY, stripe * 0.9)
    col = mix(col, INK, cut['shadow'] * (1 - cut['name']) * 0.85)
    col = mix(col, MESA_RED, cut['name'])
    col = mix(col, NAVY, cut['small'] * 0.95)
    col = mix(col, MUSTARD, cut['sun'] * (1 - cut['mesa']))
    col = mix(col, MESA_RED, np.maximum(cut['mesa'], cut['ring']))
    inked = np.clip(cut['name'] + cut['small'] + cut['sun'] + cut['mesa'] + cut['ring'] + stripe + cut['shadow'], 0, 1)
    # the front looks east: the morning sun has chalked the paint, most on the two old sheets
    col = sun_fade(col, (0.42 if k != 2 else 0.12) * inked * (0.55 + 0.45 * fbm(G * 1.1, T * 2, 2002, 3)))
    rough = 0.55 + 0.15 * brush
    metal = np.zeros(S.shape, F32)
    hgt = 0.00012 * inked + 0.0001 * (brush - 0.5)
    # the sheets' joints and screws; paint lifting along the bottom lap and the joints, rust under it
    js = np.minimum(S, PW - S)
    hgt = hgt - 0.0015 * ss(0.004, 0.0, js)
    col = mix(col, (0.12, 0.11, 0.10), ss(0.003, 0.0, js) * 0.8)
    peel = ss(0.80, 0.90, fbm(G * 16, T * 16, 2003, 4) * (0.78 + 0.22 * fbm(G * 1.7, T * 1.7, 2008, 3)) + 0.34 * ss(0.09, 0.0, T) + 0.26 * ss(0.045, 0.0, js) + 0.10 * ss(0.04, 0.0, H - T) - (0.10 if k == 2 else 0.0))
    col = mix(col, PRIMER, peel * 0.8)
    col, rough, metal = rusted(col, rough, metal, ss(0.45, 0.9, peel) * 0.9, S + k * 3.1, T, 2004)
    hgt = hgt - 0.0004 * peel
    run = np.zeros(S.shape, F32)
    scr = [(x, y) for x in np.arange(0.3, PW - 0.05, 0.6) for y in (0.028, H - 0.028)] + [(x, y) for x in (0.028, PW - 0.028) for y in (0.3, 0.6)]
    for i, (s0, t0) in enumerate(scr):
        col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, s0, t0, 0.006, 0.85, 2005 + i)
        weep(run, S, T, s0, t0 - 0.004, 0.06 + 0.3 * rnd(2100 + i + k * 40)[0], 0.006 + 0.006 * rnd(2200 + i + k * 40)[0], 2006 + i + 31 * k, 0.75, 0.004)
    col, rough, metal = rusted(col, rough, metal, run * 0.7, S, T, 2007)
    # dust washed down from the top rail; the birds that sit on the lamps' arms
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(2300 + k, 12)):
        weep(wash, S, T, u * PW, H - 0.01, 0.2 + 0.5 * rnd(2320 + i + k * 20)[0], 0.015 + 0.02 * rnd(2340 + i)[0], 2301 + i + k * 13, 0.45, 0.01)
    col = mix(col, GRIME, wash * 0.5)
    spl = []
    for gx in SP.GOOSE_X:
        s0 = gx + W / 2 - k * PW
        if -0.2 < s0 < PW + 0.2:
            spl += [(s0 + (u - 0.5) * 0.16, H - 0.012 - 0.1 * v * v, 0.012 + 0.022 * w) for u, v, w in zip(rnd(2400 + int(gx * 10), 4), rnd(2410 + int(gx * 10), 4), rnd(2420 + int(gx * 10), 4))]
    col, rough, _ = droppings(col, rough, S, T, spl, 2430 + k)
    return col, rough, metal, hgt


def paint_board_back(r, S, T):
    col, rough, metal, hgt = paint_galv(r, S, T)
    col = mix(col, RUST, ss(0.7, 0.9, fbm(S * 4, T * 4, 2500, 3)) * 0.5)
    return col * 0.8, rough, metal * 0.6, hgt


def paint_bay(r, S, T):
    """The bay's wall sign: a pan-formed steel sheet, white enamel, navy block letters, red rules."""
    W, H = SP.BAY_W, SP.BAY_H
    col, rough, metal, hgt = painted(S, T, (0.87, 0.86, 0.80), 2600, chalk=0.5, chips=0.45, rough=0.4)
    lines = [(SP.BAY_LINES[0], NARROW, 0.225, W / 2, 1.075, 'm', dict(track=0.10, fit=1.66)),
             (SP.BAY_LINES[1], NARROW, 0.225, W / 2, 0.715, 'm', dict(track=0.30, fit=1.66)),
             (SP.BAY_LINES[2], NARROW, 0.225, W / 2, 0.355, 'm', dict(track=0.14, fit=1.66))]
    m = words(r, lines)
    small = words(r, [(SP.BAY_SMALL, NARROW, 0.058, W / 2, 0.145, 'm', dict(track=0.12, fit=1.66))])
    rules = sum(ss(0.011, 0.009, np.abs(T - tt)) for tt in (1.385, 1.005, 0.645, 0.275)) * ss(0.10, 0.104, S) * ss(W - 0.10, W - 0.104, S)
    col = mix(col, MESA_RED, np.clip(rules, 0, 1) * 0.95)
    col = mix(col, NAVY, m)
    col = mix(col, MESA_RED, small)
    inked = np.clip(m + small + rules, 0, 1)
    col = sun_fade(col, 0.4 * inked * (0.5 + 0.5 * fbm(S * 1.4, T * 1.4, 2601, 3)))
    # eight screws, rust under each; the bottom lap rusting; a dent and a long scrape from a ladder
    run = np.zeros(S.shape, F32)
    for i, (s0, t0) in enumerate([(x, y) for x in (0.05, W / 2, W - 0.05) for y in (0.05, H - 0.05)] + [(0.05, H / 2), (W - 0.05, H / 2)]):
        col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, s0, t0, 0.008, 0.9, 2610 + i)
        weep(run, S, T, s0, t0 - 0.006, 0.15 + 0.45 * rnd(2620 + i)[0], 0.009 + 0.008 * rnd(2630 + i)[0], 2611 + i, 0.8, 0.006)
    low = ss(0.07, 0.0, T + 0.04 * (fbm(S * 5, T * 2, 2640, 3) - 0.5)) * ss(0.45, 0.75, fbm(S * 12, T * 12, 2641, 3))
    col, rough, metal = rusted(col, rough, metal, np.clip(run * 0.75 + low * 0.9, 0, 1), S, T, 2642)
    d = (S - 0.35) * 0.342 + (T - 0.95) * 0.94
    along = (S - 0.35) * 0.94 - (T - 0.95) * 0.342
    scrape = gauss(d, 0.006) * ss(-0.02, 0.05, along) * ss(0.95, 0.7, along) * ss(0.3, 0.6, fbm(S * 70, T * 70, 2643, 2))
    col = mix(col, PRIMER, scrape * 0.8)
    dent = gauss(np.hypot(S - 1.45, T - 0.55), 0.07)
    hgt = hgt - 0.004 * dent
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(2650, 14)):
        weep(wash, S, T, u * W, H - 0.01, 0.3 + 0.8 * rnd(2660 + i)[0], 0.02 + 0.03 * rnd(2670 + i)[0], 2651 + i, 0.45, 0.012)
    col = mix(col, GRIME, wash * 0.5)
    return col, rough, metal, hgt


def paint_shade(r, S, T):
    """The lamp's shade outside: s round it, t from the rim (0) to the neck. Green porcelain enamel, chipped at the rim."""
    col, rough, metal, hgt = painted(S, T, (0.10, 0.25, 0.17), 2700, chalk=0.25, chips=0.5, rough=0.3)
    chip = ss(0.03, 0.0, T) * ss(0.45, 0.7, fbm(S * 25, T * 25, 2701, 3))
    col = mix(col, (0.05, 0.05, 0.06), chip * 0.8)
    col, rough, metal = rusted(col, rough, metal, ss(0.5, 0.9, chip) * 0.8, S, T, 2702)
    col = mix(col, DUST, ss(0.08, 0.24, T) * (0.3 + 0.3 * fbm(S * 8, T * 8, 2703, 3)))
    col = mix(col, DROPPING, spots(S, T, 0.12, 2704, 0.01, 0.03, 0.35, gate=ss(0.05, 0.2, T)) * 0.85)
    return col, rough, metal, hgt


def paint_shade_in(r, S, T):
    c = r['w'] / 2
    d = np.hypot(S - c, T - c)
    col = flat(S, (0.86, 0.85, 0.80)) * (0.9 + 0.1 * fbm(S * 9, T * 9, 2800, 3))[..., None]
    col = mix(col, (0.45, 0.38, 0.26), ss(0.07, 0.02, d) * 0.5)
    col = mix(col, SPECK, spots(S, T, 0.02, 2801, 0.0015, 0.004, 0.5) * 0.8)
    col = mix(col, GRIME, ss(0.13, 0.17, d) * 0.5)
    return col, np.full(S.shape, 0.35, F32), np.zeros(S.shape, F32), np.zeros(S.shape, F32)


def paint_steel_dark(r, S, T):
    col, rough, metal, hgt = painted(S, T, (0.13, 0.13, 0.125), 2900, chalk=0.5, chips=1.4, rough=0.5)
    col, rough, metal = rusted(col, rough, metal, ss(0.64, 0.86, fbm(S * 5, T * 5, 2901, 3)) * 0.75, S, T, 2902)
    return col, rough, metal, hgt


def paint_arm(r, S, T):
    col, rough, metal, hgt = painted(S, T, (0.10, 0.25, 0.17), 3000, chalk=0.4, chips=1.2, rough=0.35)
    col = mix(col, DROPPING, ss(0.55, 0.8, fbm(S * 30, T * 12, 3001, 3)) * ss(0.03, 0.07, T) * 0.7)
    return col, rough, metal, hgt


def paint_roofpad(r, S, T):
    col = flat(S, (0.10, 0.10, 0.10)) * (0.8 + 0.4 * fbm(S * 20, T * 20, 3100, 3))[..., None]
    col = mix(col, DUST, ss(0.45, 0.75, fbm(S * 6, T * 6, 3101, 3)) * 0.5)
    return col, np.full(S.shape, 0.9, F32), np.zeros(S.shape, F32), 0.002 * fbm(S * 30, T * 30, 3102, 2)


def paint_lens(r, S, T):
    c = r['w'] / 2
    d = np.hypot(S - c, T - c)
    col = mix(flat(S, (1.0, 0.86, 0.62)), (1.0, 0.97, 0.88), ss(0.03, 0.0, d))
    return col, np.full(S.shape, 0.2, F32), np.zeros(S.shape, F32), np.zeros(S.shape, F32)


# ================================================================== the small signs
def enamel_plate(S, T, W, H, ground, seed, corner=0.012, fade=0.3, holes=()):
    """A flat enamelled or painted steel plate: chalked, chipped at the edge and round its screws."""
    col, rough, metal, hgt = painted(S, T, ground, seed, chalk=fade, chips=0.4, rough=0.32)
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    chip = ss(0.012, 0.0, edge) * ss(0.55, 0.8, fbm(S * 40, T * 40, seed + 1, 3))
    col = mix(col, (0.06, 0.06, 0.07), chip * 0.8)
    col, rough, metal = rusted(col, rough, metal, ss(0.4, 0.9, chip) * 0.8, S, T, seed + 2)
    run = np.zeros(S.shape, F32)
    for i, (s0, t0) in enumerate(holes):
        col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, s0, t0, 0.005, 0.85, seed + i)
        chipr = ss(0.016, 0.006, np.hypot(S - s0, T - t0)) * ss(0.35, 0.6, fbm(S * 90, T * 90, seed + 3, 2))
        col = mix(col, RUST_DARK, chipr * 0.7)
        weep(run, S, T, s0, t0 - 0.004, min(H * 0.6, 0.05 + 0.2 * rnd(seed + 10 + i)[0]), 0.005, seed + 20 + i, 0.75, 0.003)
    col, rough, metal = rusted(col, rough, metal, run * 0.7, S, T, seed + 4)
    return col, rough, metal, hgt, run


def paint_topper(r, S, T):
    W, H = SP.TOPPER_W, SP.TOPPER_H
    self_serve = r['word'].startswith('SELF')
    sd = 4000 if self_serve else 4100
    tone = MESA_RED if self_serve else NAVY
    col, rough, metal, hgt, _ = enamel_plate(S, T, W, H, (0.88, 0.87, 0.81), sd, holes=[(0.06, H - 0.035), (W - 0.06, H - 0.035)])
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    border = ss(0.016, 0.019, edge) * ss(0.030, 0.027, edge)
    m = words(r, [(r['word'], SANS, 0.118, W / 2, 0.125, 'm', dict(track=0.10, fit=W - 0.14))])
    sub = words(r, [('PAY INSIDE' if self_serve else 'WE PUMP IT FOR YOU', NARROW, 0.036, W / 2, 0.058, 'm', dict(track=0.35))])
    ink = np.clip(border + m, 0, 1)
    col = mix(col, tone, ink)
    col = mix(col, INK, sub * 0.9)
    col = sun_fade(col, 0.25 * np.clip(ink + sub, 0, 1) * (0.5 + 0.5 * fbm(S * 3, T * 3, sd + 30, 3)))
    # under a canopy: no rain, but exhaust and dust, and moths that died on it
    col = mix(col, SOOT, 0.22 * fbm(S * 5, T * 5, sd + 31, 3)[..., None].squeeze() * ss(0.0, H, T))
    col = mix(col, SPECK, spots(S, T, 0.03, sd + 32, 0.0015, 0.004, 0.4) * 0.8)
    return col, rough, metal, hgt


def paint_nosmoke(r, S, T):
    W, H = SP.NOSMOKE_W, SP.TOPPER_H
    col, rough, metal, hgt, _ = enamel_plate(S, T, W, H, (0.88, 0.87, 0.81), 4200, holes=[(0.06, H - 0.035), (W - 0.06, H - 0.035)])
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    border = ss(0.016, 0.019, edge) * ss(0.030, 0.027, edge)
    m = words(r, [('NO SMOKING', SANS, 0.112, W / 2, 0.168, 'm', dict(track=0.10, fit=W - 0.16))])
    m2 = words(r, [('STOP MOTOR', SANS, 0.062, W / 2, 0.062, 'm', dict(track=0.30))])
    rule = ss(0.004, 0.003, np.abs(T - 0.145)) * ss(0.12, 0.125, S) * ss(W - 0.12, W - 0.125, S)
    col = mix(col, MESA_RED, np.clip(border + m + rule, 0, 1))
    col = mix(col, INK, m2 * 0.92)
    col = sun_fade(col, 0.2 * np.clip(border + m, 0, 1) * (0.5 + 0.5 * fbm(S * 3, T * 3, 4230, 3)))
    col = mix(col, SOOT, 0.22 * fbm(S * 5, T * 5, 4231, 3) * ss(0.0, H, T))
    col = mix(col, SPECK, spots(S, T, 0.03, 4232, 0.0015, 0.004, 0.4) * 0.8)
    return col, rough, metal, hgt


def paint_airwater(r, S, T):
    W, H = SP.AIR_W, SP.AIR_H
    col, rough, metal, hgt, run = enamel_plate(S, T, W, H, (0.12, 0.25, 0.50), 4300, fade=0.5, holes=[(W / 2, H - 0.05), (W / 2, 0.05)])
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    border = ss(0.014, 0.017, edge) * ss(0.026, 0.023, edge)
    m = words(r, [('FREE AIR', SANS, 0.098, W / 2, 0.265, 'm', dict(track=0.08, fit=W - 0.10)), ('WATER', SANS, 0.072, W / 2 - 0.045, 0.105, 'm', dict(track=0.12))])
    arrow = layer(r, lambda d, px, k: d.polygon([px(*p) for p in ((0.468, 0.185), (0.498, 0.185), (0.498, 0.118), (0.525, 0.118), (0.483, 0.062), (0.441, 0.118), (0.468, 0.118))], fill=255))
    rule = ss(0.0035, 0.0025, np.abs(T - 0.222)) * ss(0.06, 0.065, S) * ss(W - 0.06, W - 0.065, S)
    ink = np.clip(border + m + arrow + rule, 0, 1) * (1 - np.clip(run * 2, 0, 1))
    col = mix(col, (0.90, 0.89, 0.83), ink)
    col = sun_fade(col, 0.3 * (0.5 + 0.5 * fbm(S * 3, T * 3, 4330, 3)))
    spl = [(0.2 + 0.25 * u, H - 0.004, 0.012 + 0.016 * v) for u, v in zip(rnd(4340, 3), rnd(4341, 3))]
    col, rough, _ = droppings(col, rough, S, T, spl, 4342)
    return col, rough, metal, hgt


def paint_restrooms(r, S, T):
    W, H = SP.REST_W, SP.REST_H
    hs = [(0.022, 0.022), (W - 0.022, 0.022), (0.022, H - 0.022), (W - 0.022, H - 0.022)]
    col, rough, metal, hgt, run = enamel_plate(S, T, W, H, (0.11, 0.13, 0.16), 4400, fade=0.35, holes=hs)
    m = words(r, [('RESTROOMS', SANS, 0.066, 0.045, 0.105, 'l', dict(track=0.08, fit=0.43)), ('INSIDE', NARROW, 0.034, 0.047, 0.040, 'l', dict(track=0.5))])
    arrow = layer(r, lambda d, px, k: d.polygon([px(*p) for p in ((0.492, 0.128), (0.540, 0.128), (0.540, 0.158), (0.592, 0.110), (0.540, 0.062), (0.540, 0.092), (0.492, 0.092))], fill=255))
    col = mix(col, (0.90, 0.89, 0.83), np.clip(m + arrow, 0, 1) * (1 - np.clip(run * 2, 0, 1)))
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(4410, 8)):
        weep(wash, S, T, u * W, H, 0.05 + 0.12 * rnd(4420 + i)[0], 0.006 + 0.01 * rnd(4430 + i)[0], 4411 + i, 0.5, 0.004)
    col = mix(col, DUST, wash * 0.5)
    return col, rough, metal, hgt


def paint_hours(r, S, T):
    W, H = SP.HOURS_W, SP.HOURS_H
    hs = [(0.02, 0.02), (W - 0.02, 0.02), (0.02, H - 0.02), (W - 0.02, H - 0.02)]
    col, rough, metal, hgt, run = enamel_plate(S, T, W, H, (0.88, 0.87, 0.81), 4500, fade=0.3, holes=hs)
    head = ss(H - 0.094, H - 0.092, T) * ss(H - 0.030, H - 0.032, T) * ss(0.028, 0.030, S) * ss(W - 0.028, W - 0.030, S)
    col = mix(col, MESA_RED, head)
    col = mix(col, (0.92, 0.90, 0.84), words(r, [('HOURS', SANS, 0.036, W / 2, H - 0.080, 'm', dict(track=0.35))]))
    body = words(r, [('OPEN', SANS, 0.030, W / 2, 0.238, 'm', dict(track=0.3)), ('6 AM - 10 PM', SANS, 0.030, W / 2, 0.186, 'm', dict(track=0.06, fit=W - 0.06)),
                     ('7 DAYS A WEEK', NARROW, 0.020, W / 2, 0.146, 'm', dict(track=0.2))])
    night = words(r, [('NIGHT WINDOW', NARROW, 0.021, W / 2, 0.088, 'm', dict(track=0.15)), ('AFTER 10  -  RING BELL', NARROW, 0.016, W / 2, 0.054, 'm', dict(track=0.12))])
    rule = ss(0.0018, 0.0012, np.abs(T - 0.125)) * ss(0.04, 0.042, S) * ss(W - 0.04, W - 0.042, S)
    col = mix(col, INK, np.clip(body + rule, 0, 1) * 0.93)
    col = mix(col, MESA_RED, night)
    smear = ss(0.5, 0.8, fbm(S * 14, T * 9, 4520, 3)) * ss(0.0, 0.3, T) * 0.25       # hands
    col = mix(col, GRIME, smear)
    return col, rough, metal, hgt


def paint_aframe(r, S, T):
    """A sandwich board painted by hand on plywood, out in every weather."""
    side = r['side']
    W, H = SP.AFRAME_W, SP.AFRAME_H
    sd = 4600 if side == 'A' else 4700
    grain = fbm(S * 70, T * 3 + 0.4 * fbm(S * 2, T * 2, sd, 2), sd + 1, 4)
    col = flat(S, (0.86, 0.85, 0.79)) * (0.9 + 0.12 * fbm(S * 2, T * 2, sd + 2, 3))[..., None]
    if side == 'A':
        big = wobble(words(r, [('TIRE', BOOK, 0.170, W / 2, 0.640, 'm', dict(track=0.06, fit=W - 0.12)), ('SALE', BOOK, 0.170, W / 2, 0.410, 'm', dict(track=0.06, fit=W - 0.12))]), 2.2, sd + 3)
        small = wobble(words(r, [('NEW & USED', NARROW, 0.058, W / 2, 0.280, 'm', dict(track=0.12)), ('ALL SIZES', NARROW, 0.058, W / 2, 0.185, 'm', dict(track=0.12))]), 1.6, sd + 4)
    else:
        big = wobble(words(r, [('FLATS', BOOK, 0.135, W / 2, 0.660, 'm', dict(track=0.06, fit=W - 0.12)), ('FIXED', BOOK, 0.135, W / 2, 0.470, 'm', dict(track=0.06, fit=W - 0.12))]), 2.2, sd + 3)
        small = wobble(words(r, [('WHILE YOU WAIT', NARROW, 0.052, W / 2, 0.330, 'm', dict(track=0.08, fit=W - 0.1)), ('ASK INSIDE', NARROW, 0.058, W / 2, 0.200, 'm', dict(track=0.12))]), 1.6, sd + 4)
    star = layer(r, lambda d, px, k: d.polygon([px(W / 2 + (0.058 if i % 2 == 0 else 0.024) * math.sin(i * math.pi / 5), 0.845 + (0.058 if i % 2 == 0 else 0.024) * math.cos(i * math.pi / 5)) for i in range(10)], fill=255))
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    border = wobble(ss(0.024, 0.027, edge) * ss(0.040, 0.037, edge), 1.2, sd + 5)
    thin = 0.72 + 0.28 * fbm(S * 60, T * 9, sd + 6, 3)            # brush strokes: the paint thinner at their ends
    col = mix(col, MESA_RED, np.clip(big + star, 0, 1) * thin)
    col = mix(col, NAVY, np.clip(small + border, 0, 1) * thin)
    inked = np.clip(big + small + border + star, 0, 1)
    col = sun_fade(col, (0.5 if side == 'A' else 0.3) * inked * (0.5 + 0.5 * fbm(S * 2, T * 2, sd + 7, 3)))
    # weather: paint gone along the grain, most at the foot where it stands in the wet and gets kicked; mud splash
    worn = ss(0.74, 0.90, grain * 0.5 + 0.5 * fbm(S * 9, T * 9, sd + 8, 3) + 0.40 * ss(0.20, 0.0, T) + 0.15 * ss(0.03, 0.0, edge))
    wood = mix(flat(S, (0.48, 0.38, 0.26)), (0.33, 0.26, 0.18), ss(0.4, 0.7, grain))
    col = mix(col, wood, worn * 0.9)
    col = mix(col, (0.40, 0.33, 0.25), ss(0.16, 0.0, T) * (0.4 + 0.4 * fbm(S * 14, T * 14, sd + 9, 3)))
    rough = 0.6 + 0.3 * worn
    hgt = 0.0005 * (grain - 0.5) * (0.3 + worn) - 0.0004 * worn
    metal = np.zeros(S.shape, F32)
    for i, (s0, t0) in enumerate([(0.03, 0.05), (W - 0.03, 0.05), (0.03, H - 0.05), (W - 0.03, H - 0.05), (0.03, H / 2), (W - 0.03, H / 2)]):
        col, rough, metal, hgt = screw(col, rough, metal, hgt, S, T, s0, t0, 0.005, 0.9, sd + 20 + i)
    return col, rough, metal, hgt


def paint_shingle(r, S, T):
    W, H = SP.SHINGLE_W, SP.SHINGLE_H
    col, rough, metal, hgt, run = enamel_plate(S, T, W, H, (0.88, 0.87, 0.81), 4800, fade=0.35, holes=[(0.07, H - 0.03), (W - 0.07, H - 0.03)])
    col = mix(col, INK, words(r, [('WE HONOR', SANS, 0.044, W / 2, H - 0.105, 'm', dict(track=0.3))]) * 0.93)
    inked = np.zeros(S.shape, F32)
    for i, (name, ground, ink) in enumerate(SP.CARDS):
        tc = H - 0.20 - i * 0.132
        dx, dy = np.abs(S - W / 2) - (W / 2 - 0.05 - 0.02), np.abs(T - tc) - (0.056 - 0.02)
        card = ss(0.021, 0.019, np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dx, dy), 0))
        col = mix(col, ground, card)
        word = words(r, [(name, (SANS, GOTHIC, BOOK, NARROW)[i], 0.042, W / 2 + 0.03, tc - 0.021, 'm', dict(track=0.06, fit=W - 0.24))])
        col = mix(col, ink, word)
        # each card's own little mark at its left end
        cx = 0.105
        if i == 0:
            mk = layer(r, lambda d, px, k: mesa_mark(d, px, cx, tc - 0.03, 0.022, 'sun'))
            col = mix(col, MUSTARD, mk)
        elif i == 1:
            col = mix(col, ink, ss(0.026, 0.024, np.abs(S - cx) + np.abs(T - tc)))
        elif i == 2:
            col = mix(col, MESA_RED, ss(0.027, 0.025, np.hypot(S - cx, T - tc)))
        else:
            col = mix(col, MUSTARD, ss(0.006, 0.004, np.abs(np.hypot(S - cx, T - tc) - 0.02)))
        inked = np.maximum(inked, card)
    col = sun_fade(col, 0.45 * inked * (0.5 + 0.5 * fbm(S * 3, T * 3, 4830, 3)))
    col, rough, metal = rusted(col, rough, metal, run * 0.4, S, T, 4831)
    wash = np.zeros(S.shape, F32)
    for i, u in enumerate(rnd(4840, 9)):
        weep(wash, S, T, u * W, H, 0.1 + 0.4 * rnd(4850 + i)[0], 0.008 + 0.012 * rnd(4860 + i)[0], 4841 + i, 0.5, 0.005)
    col = mix(col, GRIME, wash * 0.5)
    return col, rough, metal, hgt


def paint_wood(r, S, T):
    grain = fbm(S * 90, T * 4 + 0.4 * fbm(S * 2, T * 2, 4900, 2), 4901, 4)
    col = mix(flat(S, (0.50, 0.40, 0.27)), (0.32, 0.25, 0.17), ss(0.35, 0.7, grain))
    paint = ss(0.35, 0.5, fbm(S * 30, T * 6, 4902, 3))
    col = mix(col, (0.84, 0.83, 0.77), paint * 0.75)
    return col, 0.7 + 0.2 * grain, np.zeros(S.shape, F32), 0.0006 * (grain - 0.5)


def paint_steel_small(r, S, T):
    col, rough, metal, hgt = painted(S, T, (0.11, 0.11, 0.11), 5000, chalk=0.4, chips=1.5, rough=0.45)
    col, rough, metal = rusted(col, rough, metal, ss(0.64, 0.86, fbm(S * 6, T * 6, 5001, 3)) * 0.75, S, T, 5002)
    return col, rough, metal, hgt


PAINTERS = {'oval': paint_oval, 'price': paint_price, 'reader': paint_reader, 'arrow': paint_arrow, 'band_oval': paint_band_oval,
            'cab_edge': paint_cab_edge, 'pole_low': paint_pole_low, 'pole_high': paint_pole_high, 'pier_side': paint_pier_side,
            'pier_top': paint_pier_top, 'flange': paint_flange, 'steel': paint_steel, 'galv': paint_galv, 'swbox': paint_swbox,
            'yellow': paint_yellow, 'nest': paint_nest, 'bulb': paint_bulb, 'board': paint_board, 'board_back': paint_board_back,
            'bay': paint_bay, 'shade': paint_shade, 'shade_in': paint_shade_in, 'steel_dark': paint_steel_dark, 'arm': paint_arm,
            'roofpad': paint_roofpad, 'lens': paint_lens, 'topper': paint_topper, 'nosmoke': paint_nosmoke, 'airwater': paint_airwater,
            'restrooms': paint_restrooms, 'hours': paint_hours, 'aframe': paint_aframe, 'shingle': paint_shingle, 'wood': paint_wood,
            'steel_small': paint_steel_small}


# ------------------------------------------------------------------ atlas
def u8(a):
    return np.clip(a * 255 + 0.5, 0, 255).astype(np.uint8)


def paint_atlas(A, out):
    t0 = time.time()
    BC = np.full((A.H, A.W, 3), 0.45, F32)
    R = np.full((A.H, A.W), 0.6, F32)
    M = np.zeros((A.H, A.W), F32)
    N = np.zeros((A.H, A.W, 3), F32)
    N[..., 2] = 1
    for r in A.regions.values():
        ppm = r['ppm']
        w, h = r['w_px'] + 2 * PAD, r['h_px'] + 2 * PAD
        s = ((np.arange(w) + 0.5 - PAD) / ppm).astype(np.float64)
        t = ((r['h_px'] - (np.arange(h) + 0.5 - PAD)) / ppm).astype(np.float64)
        S, T = np.meshgrid(s, t)
        col, rough, metal, hgt = PAINTERS[r['kind']](r, S, T)
        hgt = np.asarray(hgt, F32) * H_GAIN + np.zeros(S.shape, F32)
        dhds = np.gradient(hgt, axis=1) * ppm
        dhdt = -np.gradient(hgt, axis=0) * ppm
        n = np.dstack([-dhds, -dhdt, np.ones_like(hgt)])
        n /= np.linalg.norm(n, axis=2, keepdims=True)
        y0, x0 = r['y'] - PAD, r['x'] - PAD
        BC[y0:y0 + h, x0:x0 + w] = np.clip(col, 0, 1)
        R[y0:y0 + h, x0:x0 + w] = np.clip(rough + np.zeros(S.shape, F32), 0.05, 1)
        M[y0:y0 + h, x0:x0 + w] = np.clip(metal + np.zeros(S.shape, F32), 0, 1)
        N[y0:y0 + h, x0:x0 + w] = n
        print('  %-12s %5dx%-4d %.1f s' % (r['key'], w, h, time.time() - t0), flush=True)
    files = {}
    base = os.path.join(out, 'T_CalicheLift_%s_' % A.name)
    n8 = u8(N * 0.5 + 0.5)
    dx = n8.copy()
    dx[..., 1] = 255 - dx[..., 1]
    for key, arr in (('BC', u8(BC)), ('N', n8), ('N_DX', dx), ('R', u8(R)), ('M', u8(M))):
        files[key] = base + key + '.png'
        Image.fromarray(arr).save(files[key], optimize=False, compress_level=4)
    return files


def paint_glyphs(out, name, cells, size, tile_w, tile_h, font, seed):
    """A tile atlas: one cell per character, each a yellowed plastic tile with its own age and a black character.
    Each tile fills its cell; the character keeps 12 % clear at the sides, so a neighbour's ink never bleeds in."""
    W, H = size
    cols, rows = len(cells[0]), len(cells)
    BC = np.zeros((H, W, 3), F32)
    R = np.zeros((H, W), F32)
    for row, line in enumerate(cells):
        for c, ch in enumerate(line):
            x0, x1 = int(round(c * W / cols)), int(round((c + 1) * W / cols))
            y0, y1 = int(round(row * H / rows)), int(round((row + 1) * H / rows))
            w, h = x1 - x0, y1 - y0
            ppm = h / tile_h
            s = (np.arange(w) + 0.5) / ppm
            t = (h - (np.arange(h) + 0.5)) / ppm
            S, T = np.meshgrid(s, t)
            sd = seed + row * 40 + c
            age = rnd(sd)[0]
            col = mix(flat(S, ACRYLIC_NEW), ACRYLIC, 0.3 + 0.7 * age) * (0.94 + 0.06 * fbm(S * 14, T * 14, sd, 3))[..., None]
            im = Image.new('L', (w * 3, h * 3), 0)
            if ch != ' ':
                cap = tile_h * 0.70
                f = font_for(font, cap * ppm * 3)
                wd = f.getlength(ch)
                d = ImageDraw.Draw(im)
                if ch in ".,'":
                    d.text(((w * 3 - wd) / 2, h * 3 * 0.85), ch, fill=255, font=f, anchor='ls')
                else:
                    b = f.getbbox(ch, anchor='ls')
                    wide = Image.new('L', (int(wd) + 8, h * 3), 0)
                    ImageDraw.Draw(wide).text((4, h * 3 * 0.5 - (b[1] + b[3]) / 2), ch, fill=255, font=f, anchor='ls')
                    fit = int(min(wd + 8, w * 3 * 0.78))                 # a wide letter (M, W) is condensed, not shrunk
                    wide = wide.resize((fit, h * 3), Image.LANCZOS)
                    im.paste(wide, ((w * 3 - fit) // 2, 0))
            m = np.asarray(im.resize((w, h), Image.LANCZOS), F32) / 255.0
            col = mix(col, (0.045, 0.045, 0.045), m * (0.9 + 0.1 * fbm(S * 60, T * 60, sd + 1, 2)))
            edge = np.minimum(np.minimum(S, w / ppm - S), np.minimum(T, tile_h - T))
            col = mix(col, GRIME, ss(0.02, 0.0, T) * 0.55 + ss(0.006, 0.0, edge) * 0.4)
            col = mix(col, DUST, ss(0.5, 0.8, fbm(S * 30, T * 30, sd + 2, 3)) * 0.06)
            BC[y0:y1, x0:x1] = np.clip(col, 0, 1)
            R[y0:y1, x0:x1] = 0.25 + 0.3 * ss(0.03, 0.0, T)
    base = os.path.join(out, 'T_CalicheLift_%s_' % name)
    Image.fromarray(u8(BC)).save(base + 'BC.png')
    Image.fromarray(u8(R)).save(base + 'R.png')
    flatn = np.zeros((H, W, 3), np.uint8)
    flatn[...] = (128, 128, 255)
    Image.fromarray(flatn).save(base + 'N.png')
    Image.fromarray(flatn).save(base + 'N_DX.png')
    Image.fromarray(np.zeros((H, W), np.uint8)).save(base + 'M.png')
    return {'BC': base + 'BC.png', 'R': base + 'R.png'}


def main():
    out = os.path.abspath(sys.argv[1])
    which = sys.argv[2:] or ['pole', 'fascia', 'small', 'glyphs']
    os.makedirs(out, exist_ok=True)
    report = {}
    for name, make in SP.ATLASES.items():
        if name not in which:
            continue
        t0 = time.time()
        A = make()
        print('PAINT', A.name, flush=True)
        files = paint_atlas(A, out)
        report[name] = {'files': {k: os.path.basename(v) for k, v in files.items()}, 'size_px': [A.W, A.H], 'density_px_per_m': A.density,
                        'fill': round(A.fill(), 3), 'seconds': round(time.time() - t0, 1)}
    if 'glyphs' in which:
        paint_glyphs(out, 'SignDigits', SP.DIGIT_CELLS, SP.DIGIT_ATLAS, SP.DIGIT_W, SP.DIGIT_H, NARROW, 6000)
        paint_glyphs(out, 'SignLetters', SP.LETTER_CELLS, SP.LETTER_ATLAS, SP.LETTER_W, SP.LETTER_H, NARROW, 7000)
        report['glyphs'] = {'digits': list(SP.DIGIT_ATLAS), 'letters': list(SP.LETTER_ATLAS)}
    path = os.path.join(out, 'paint_report.json')
    old = json.load(open(path)) if os.path.exists(path) else {}
    old.update(report)
    json.dump(old, open(path, 'w'), indent=1)
    print('PAINT DONE', json.dumps({k: v.get('seconds') for k, v in report.items()}))


if __name__ == '__main__':
    main()
