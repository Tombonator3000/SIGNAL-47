"""Caliche model lift J: paints the canopy's three texture sets from numbers (numpy and Pillow, no Blender).

  T_CalicheLift_Canopy_BC/_N/_N_DX/_R/_M          4096 x 4096   the deck: soffit pans, fascia strips, sign, roof, pipe ...
  T_CalicheLift_CanopyColumn_BC/...               2048 x 2048   the column
  T_CalicheLift_CanopyFixture_BC/...              2048 x 512    the fixture's housing

Every region is painted in its own metres (s along +u, t along +v), so wear can be put where its cause is: rust
weeps under the fascia's seam screws, soot over the two lanes, tea-brown rings under the valley gutter's outlets,
bumper scrapes at bumper height on the column's lane faces. Heights are in metres; the normal map is their slope
(OpenGL, +Y; _N_DX is the same with green turned for import_recipe.material()). AO is painted into the base colour.

Run (the shared venv has numpy and Pillow):
  ~/scratch-bm/night-20261207/lift/cooler_wall/venv/bin/python canopy_paint.py OUTDIR [deck|column|fixture ...]
"""
import math
import os
import sys
import time

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import canopy_spec as SP

F32 = np.float32
FONT_BOLD = '/usr/share/fonts/opentype/urw-base35/NimbusSans-Bold.otf'
FONT_NARROW = '/usr/share/fonts/opentype/urw-base35/NimbusSansNarrow-Bold.otf'
H_GAIN = 2.0          # painted heights are real; their slopes are doubled so they read at the forecourt's distances


# ------------------------------------------------------------------ noise
def _h(ix, iy, seed):
    with np.errstate(over='ignore'):
        h = (ix.astype(np.uint32) * np.uint32(374761393) + iy.astype(np.uint32) * np.uint32(668265263)
             + np.uint32((seed * 1013904223 + 12345) & 0xffffffff))
        h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
        h = h ^ (h >> np.uint32(16))
    return (h & np.uint32(0xffffff)).astype(F32) * F32(1.0 / 16777216.0)


def vn(x, y, seed=0, per=None):
    """Smooth value noise, 0..1; per: the lattice period along x (a wrapped coordinate)."""
    xf, yf = np.floor(x), np.floor(y)
    ix, iy = xf.astype(np.int64), yf.astype(np.int64)
    fx, fy = (x - xf).astype(F32), (y - yf).astype(F32)
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    ix1 = ix + 1
    if per:
        ix, ix1 = ix % per, ix1 % per
    a, b, c, d = _h(ix, iy, seed), _h(ix1, iy, seed), _h(ix, iy + 1, seed), _h(ix1, iy + 1, seed)
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy


def fbm(x, y, seed=0, octaves=4, per=None):
    out, amp, tot = 0.0, 1.0, 0.0
    for o in range(octaves):
        k = 2 ** o
        out = out + amp * vn(x * k, y * k, seed + 17 * o, per * k if per else None)
        tot += amp
        amp *= 0.5
    return np.clip((out / tot - 0.5) * 1.7 + 0.5, 0, 1).astype(F32)


def ss(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return (t * t * (3 - 2 * t)).astype(F32)


def gauss(x, w):
    return np.exp(-(x / w) ** 2).astype(F32)


def spots(S, T, cell, seed, r0, r1, prob=1.0, soft=0.4, stretch=1.0, per=None, gate=None):
    """Scattered round marks (stretch > 1: longer along s). Returns (mask 0..1, a random 0..1 per mark)."""
    gx, gy = S / (cell * stretch), T / cell
    ix, iy = np.floor(gx).astype(np.int64), np.floor(gy).astype(np.int64)
    out = np.zeros(S.shape, F32)
    rnd = np.zeros(S.shape, F32)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            cx, cy = ix + dx, iy + dy
            hx = cx % per if per else cx
            px, py = cx + _h(hx, cy, seed), cy + _h(hx, cy, seed + 1)
            rr = (r0 + (r1 - r0) * _h(hx, cy, seed + 2) ** 2) / cell
            pick = _h(hx, cy, seed + 3)
            d = np.hypot(gx - px, gy - py)
            m = np.clip((rr - d) / (rr * soft), 0, 1) * (pick < prob)
            if gate is not None:
                m = m * (pick < prob * gate)
            rnd = np.where(m > out, _h(hx, cy, seed + 4), rnd)
            out = np.maximum(out, m)
    return out.astype(F32), rnd


def mix(c, c2, m):
    return c + (np.asarray(c2, F32) - c) * np.clip(m, 0, 1)[..., None]


def window(S, T, s0, s1, t0, t1):
    """Slices of the grid that cover s0..s1, t0..t1 (rows run from high t to low t)."""
    ppm = 1.0 / (S[0, 1] - S[0, 0])
    c0 = int(max(0, math.floor((s0 - S[0, 0]) * ppm)))
    c1 = int(min(S.shape[1], math.ceil((s1 - S[0, 0]) * ppm) + 1))
    r0 = int(max(0, math.floor((T[0, 0] - t1) * ppm)))
    r1 = int(min(S.shape[0], math.ceil((T[0, 0] - t0) * ppm) + 1))
    return (slice(r0, max(r0, r1)), slice(c0, max(c0, c1)))


def weep(mask, S, T, s0, t0, length, width, seed, strength=1.0, wobble=0.004):
    """A run downwards (towards -t) from s0, t0: what rust and dirty water leave. Added into mask by maximum."""
    w = window(S, T, s0 - 6 * width - wobble, s0 + 6 * width + wobble, t0 - length, t0 + width)
    s, t = S[w], T[w]
    if s.size == 0:
        return
    d = t0 - t
    along = np.clip(d / length, 0, 1)
    off = s - s0 - wobble * (vn(t * 23.0, t * 0 + 0.5, seed) - 0.5) * 2 * along
    wd = width * (0.55 + 0.9 * along)
    m = gauss(off, wd) * (1 - along) ** 1.2 * ss(-width, width * 0.6, d)
    m *= 0.6 + 0.4 * vn(s * 300.0, t * 40.0, seed + 5)
    mask[w] = np.maximum(mask[w], m * strength)


def rng(seed):
    return np.random.default_rng(SP.SEED * 1000 + seed)


def text_mask(w_px, h_px, draw):
    """A 0..1 mask painted by draw(ImageDraw, scale) at 3x and filtered down."""
    k = 3
    im = Image.new('L', (w_px * k, h_px * k), 0)
    draw(ImageDraw.Draw(im), k)
    return np.asarray(im.resize((w_px, h_px), Image.LANCZOS), F32) / 255.0


# ------------------------------------------------------------------ colours (sRGB 0..1)
ENAMEL = (0.80, 0.79, 0.745)        # the soffit's baked white, twenty years on
FASCIA_WHITE = (0.845, 0.835, 0.79)
RED, RED_FADED = (0.62, 0.115, 0.095), (0.74, 0.36, 0.29)
MUSTARD = (0.76, 0.58, 0.17)
RUST, RUST_DARK, RUST_BRIGHT = (0.40, 0.205, 0.10), (0.235, 0.125, 0.075), (0.56, 0.31, 0.13)
TEA, TIDE = (0.63, 0.515, 0.345), (0.41, 0.30, 0.185)
DUST, SOOT, GRIME = (0.43, 0.39, 0.33), (0.20, 0.195, 0.19), (0.33, 0.29, 0.235)
GALV, GALV_DULL, WHITE_RUST = (0.56, 0.575, 0.58), (0.44, 0.45, 0.45), (0.74, 0.75, 0.74)
STEEL, PRIMER, OLD_YELLOW = (0.34, 0.335, 0.33), (0.47, 0.46, 0.44), (0.80, 0.62, 0.16)
DROPPING = (0.86, 0.85, 0.80)
MUD = (0.37, 0.31, 0.245)
SPECK = (0.13, 0.095, 0.065)


# ------------------------------------------------------------------ the soffit's pans
def paint_soffit(r, S, T):
    v = r['variant']
    k = SP.VARIANTS.index(v)
    X = S - SP.SOF_HX                               # across the canopy, the valley gutter over X = 0
    P = SP.PAN_W
    tone = fbm(S * 0.7, T * 2.5, 100 + k, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray(ENAMEL, F32) * (0.965 + 0.07 * tone)[..., None]
    col *= np.asarray([(1.0, 1.0, 1.0), (1.0, 0.99, 0.965), (0.985, 0.985, 0.985), (1.0, 0.985, 0.96), (0.99, 0.98, 0.95),
                       (0.97, 0.97, 0.97), (0.96, 0.96, 0.96), (0.99, 0.98, 0.96)][k], F32)
    rough = 0.42 + 0.10 * tone
    metal = np.zeros(S.shape, F32)
    hgt = np.zeros(S.shape, F32)

    # the folded geometry under the paint: the lap joint at each edge, two pencil ribs
    joint = np.maximum(ss(SP.JOINT_W / 2 + 0.003, SP.JOINT_W / 2 - 0.002, T), ss(P - SP.JOINT_W / 2 - 0.003, P - SP.JOINT_W / 2 + 0.002, T))
    rib = np.maximum(ss(SP.RIB_W / 2 + 0.003, SP.RIB_W / 2 - 0.003, np.abs(T - SP.RIB_AT[0])),
                     ss(SP.RIB_W / 2 + 0.003, SP.RIB_W / 2 - 0.003, np.abs(T - SP.RIB_AT[1])))
    groove = np.maximum(joint, rib)
    near = np.maximum(np.maximum(gauss(T, 0.02), gauss(T - P, 0.02)), np.maximum(gauss(T - SP.RIB_AT[0], 0.024), gauss(T - SP.RIB_AT[1], 0.024)))
    # dust and old web hold in what is folded up into the deck; the flats stay cleaner
    web = fbm(S * 2.6, T * 30.0, 110 + k, 3)
    col = mix(col, DUST, groove * (0.38 + 0.42 * web))
    col = mix(col, col * 0.86, near * 0.35 * (1 - groove))
    rough = rough + 0.3 * groove
    # the lap: one pan's edge lies over the next, a hair's step beside the joint
    hgt += 0.0005 * ss(0.011, 0.0125, T) * ss(0.02, 0.0135, T)

    # the purlins behind: a faint cool ghost across every pan, and the screws that hold it
    for sp in SP.PURLINS:
        col = mix(col, col * 0.9, gauss(S - sp, 0.03) * 0.5)
    rust = np.zeros(S.shape, F32)
    for n, sp in enumerate(SP.PURLINS):
        for m, tt in enumerate((0.030, P - 0.030)):
            w = window(S, T, sp - 0.05, sp + 0.05, tt - 0.05, tt + 0.05)
            d = np.hypot(S[w] - sp, T[w] - tt)
            head = ss(0.0058, 0.0046, d)
            washer = ss(0.0092, 0.0080, d) * (1 - head)
            col[w] = mix(col[w], (0.47, 0.47, 0.455), washer)
            col[w] = mix(col[w], (0.36, 0.36, 0.35), head)
            col[w] = mix(col[w], col[w] * 0.72, ss(0.016, 0.009, d) * (1 - washer) * (1 - head) * 0.5)
            metal[w] = np.maximum(metal[w], 0.65 * np.maximum(head, washer))
            hgt[w] += 0.0016 * ss(0.0058, 0.003, d) + 0.0006 * washer
            if _h(np.int64(n * 2 + m), np.int64(k), 7) < (0.75 if v[0] == 'L' else 0.3):
                rust[w] = np.maximum(rust[w], ss(0.022, 0.004, d + 0.01 * vn(S[w] * 180, T[w] * 180, 120 + n)))

    # flies gather at the tubes (X = +-2.1) and leave their specks; the enamel yellows a little in their warmth
    lamp = gauss(np.abs(X) - 2.1, 0.5)
    sp_m, _ = spots(S, T, 0.02, 130 + k, 0.0008, 0.0022, 0.22, gate=0.3 + 0.9 * lamp)
    col = mix(col, SPECK, sp_m * 0.8)
    col = mix(col, (0.80, 0.735, 0.575), gauss(np.abs(X) - 2.1, 0.36) * (0.2 if v in ('C1', 'C2', 'S0') else 0.07))

    # where the pans meet the fascia: shadow, dust, web
    end = np.maximum(ss(0.30, 0.0, S), ss(SP.PAN_L - 0.30, SP.PAN_L, S))
    col = mix(col, DUST, end * (0.25 + 0.3 * web))
    col *= (1 - 0.22 * end)[..., None]

    # oil-canning and a dent or two
    hgt += 0.0007 * (fbm(S * 0.9, T * 6.0, 140 + k, 3) - 0.5)
    g = rng(10 + k)
    for _ in range(2 if v != 'C2' else 4):
        ds, dt, dr = g.uniform(0.6, 7.2), g.uniform(0.07, P - 0.07), g.uniform(0.03, 0.07)
        w = window(S, T, ds - 3 * dr, ds + 3 * dr, dt - 3 * dr, dt + 3 * dr)
        hgt[w] += 0.0022 * gauss(np.hypot(S[w] - ds, T[w] - dt), dr)

    if v[0] == 'L':
        # a leak from the valley gutter: tea rings with tide lines, the lap joint rusting, enamel lifting
        x0, rad, depth = (0.25, 0.62, 1.0) if v == 'L0' else (-0.45, 0.95, 0.75)
        f = gauss(X - x0, rad) * 0.95 + 0.42 * (fbm(S * 1.9, T * 1.9, 150 + k, 4) - 0.5) + 0.1 * (fbm(S * 9, T * 9, 151 + k, 2) - 0.5)
        stain = ss(0.40, 0.50, f)
        col = mix(col, TEA, stain * 0.5 * depth)
        for lvl, wd, am in ((0.445, 0.016, 0.6), (0.66, 0.012, 0.3)) if v == 'L0' else ((0.44, 0.014, 0.5), (0.58, 0.011, 0.3), (0.72, 0.010, 0.25)):
            col = mix(col, TIDE, gauss(f - lvl, wd) * am * depth)
        wet = ss(0.5, 0.8, f)
        rust = np.maximum(rust, joint * ss(0.3, 0.55, f) * (0.5 + 0.5 * fbm(S * 14, T * 3, 152 + k, 2)))
        rust = np.maximum(rust, gauss(T, 0.035) * wet * fbm(S * 8, T * 30, 153 + k, 3))
        peel = ss(0.6, 0.66, fbm(S * 11, T * 11, 154 + k, 4)) * ss(0.78, 0.95, f)
        bare = mix(np.ones_like(col) * np.asarray(RUST_DARK, F32), RUST, fbm(S * 40, T * 40, 155 + k, 3))
        col = col * (1 - peel[..., None]) + bare * peel[..., None]
        hgt += -0.00035 * peel
        blister, _ = spots(S, T, 0.018, 156 + k, 0.003, 0.007, 0.55)
        hgt += 0.0006 * blister * ss(0.55, 0.75, f) * (1 - peel)
        mould, _ = spots(S, T, 0.012, 157 + k, 0.001, 0.004, 0.5)
        col = mix(col, (0.16, 0.17, 0.13), mould * ss(0.6, 0.85, f) * (0.7 if v == 'L1' else 0.25) * (1 - peel))
        rough = rough + 0.25 * stain

    if v[0] == 'S':
        # soot over the lanes where engines idle: it rises, spreads, and holds in the folds and round the screws
        side = 1.0 if v == 'S0' else np.where(X < 0, 1.15, 0.55)
        soot = gauss(np.abs(X) - 2.15, 0.95) * (0.3 + 0.7 * fbm(S * 0.8, T * 2.2, 160 + k, 4)) * side
        soot = np.clip(soot + 0.5 * soot * groove + 0.25 * soot * near, 0, 1)
        col = mix(col, SOOT, soot * 0.62)
        rough = rough + 0.3 * soot
        # the wind draws it out in a few fingers
        col = mix(col, SOOT, 0.2 * ss(0.55, 0.8, fbm(S * 0.5, T * 14.0, 161 + k, 3)) * gauss(np.abs(X) - 2.1, 1.3))

    if v == 'N0':
        # a swallow's nest at the fascia end: mud daubs round where it sat, whitewash under the rim
        mud_f = gauss(np.hypot((S - 0.16) * 0.8, T - P * 0.5), 0.16) + 0.5 * (fbm(S * 14, T * 14, 170, 3) - 0.5)
        daub = ss(0.52, 0.62, mud_f)
        col = mix(col, MUD, daub * 0.85)
        hgt += 0.0025 * daub * fbm(S * 60, T * 60, 171, 2)
        splash, _ = spots(S, T, 0.035, 172, 0.004, 0.013, 0.8, gate=1.3 * gauss(np.hypot(S - 0.2, T - P * 0.5), 0.3))
        col = mix(col, DROPPING, splash * 0.85)
        rough = rough + 0.3 * daub
    if v == 'C1':
        f = gauss(X + 1.1, 0.5) * gauss(T - P * 0.6, 0.2) + 0.3 * (fbm(S * 3, T * 3, 180, 3) - 0.5)
        col = mix(col, (0.66, 0.63, 0.57), ss(0.35, 0.5, f) * 0.35)
        col = mix(col, (0.5, 0.46, 0.4), gauss(f - 0.4, 0.02) * 0.35)

    rust = np.clip(rust, 0, 1)
    col = mix(col, RUST, rust * 0.85)
    col = mix(col, RUST_DARK, rust * ss(0.5, 0.9, fbm(S * 60, T * 60, 190 + k, 2)) * 0.6)
    rough = rough + 0.4 * rust
    metal = metal * (1 - rust)
    hgt += 0.0003 * rust * fbm(S * 200, T * 200, 191 + k, 2)
    return col, rough, metal, hgt


# ------------------------------------------------------------------ the fascia strips
def seam_places():
    return [SP.SEAM_FIRST + SP.SEAM_PITCH * i for i in range(4) if SP.SEAM_FIRST + SP.SEAM_PITCH * i < SP.STRIP_L]


def paint_fascia(r, S, T):
    k = 'ABCD'.index(r['strip'])
    fade = (0.5, 0.45, 0.85, 0.25)[k]              # C lies on the sunny end
    rusty = (0.85, 0.75, 1.0, 0.9)[k]
    a = S - 0.02
    H = SP.Z_FT - SP.Z_FB
    tone = fbm(S * 0.6, T * 1.4, 200 + k, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray(FASCIA_WHITE, F32) * (0.96 + 0.08 * tone)[..., None]
    t_b0, t_b1 = SP.BAND_Z0 - SP.Z_FB, SP.BAND_Z1 - SP.Z_FB
    t_p0, t_p1 = SP.PIN_Z0 - SP.Z_FB, SP.PIN_Z1 - SP.Z_FB
    px = S[0, 1] - S[0, 0]
    band = ss(t_b0 - px, t_b0 + px, T) * ss(t_b1 + px, t_b1 - px, T)
    pin = ss(t_p0 - px, t_p0 + px, T) * ss(t_p1 + px, t_p1 - px, T)
    red = mix(np.ones_like(col) * np.asarray(RED, F32), RED_FADED, fade * (0.35 + 0.65 * fbm(S * 0.9, T * 3.0, 201 + k, 3)))
    col = col * (1 - band[..., None]) + red * band[..., None]
    col = mix(col, np.asarray(MUSTARD, F32) * (1 - 0.25 * fade), pin)
    rough = 0.36 + 0.08 * tone + 0.22 * fade * ss(0.3, 0.75, T)
    metal = np.zeros(S.shape, F32)
    hgt = np.zeros(S.shape, F32)
    # chalked by the sun towards the top
    col = mix(col, col * 0.7 + 0.27, ss(0.4, 0.75, T) * 0.22 * fade)

    # dust washed down from the coping in thin runs
    wash = ss(0.56, 0.8, fbm(S * 37.0, T * 0.5, 202 + k, 3)) * ss(0.2 + 0.45 * vn(S * 9.0, T * 0, 199 + k), 0.75, T)
    col = mix(col, GRIME, wash * 0.13)
    # the sheets pillow between their seams
    seams = seam_places()
    rust = np.zeros(S.shape, F32)
    stain = np.zeros(S.shape, F32)
    dirt = np.zeros(S.shape, F32)
    g = rng(20 + k)
    prev = seams[-1] - SP.STRIP_L
    for n, sa in enumerate(seams + [seams[0] + SP.STRIP_L]):
        mid, half = (sa + prev) / 2, (sa - prev) / 2
        w = window(S, T, prev + 0.02, sa + 0.02, -1, 2)
        u = (a[w] - mid) / half
        hgt[w] += 0.0016 * (1 - u * u) * (0.6 + 0.8 * vn(a[w] * 1.3, T[w] * 2.0, 203 + k))
        prev = sa
    for n, sa in enumerate(seams):
        d = np.abs(a - sa)
        gap = ss(0.0028, 0.0010, d)
        batten = ss(SP.BATTEN_W / 2 + 0.001, SP.BATTEN_W / 2 - 0.001, d)
        col = mix(col, col * 0.93, batten * (1 - gap))
        col = mix(col, col * 0.35, gap)
        # the batten's shadow lines (they stay when the batten itself is gone in LOD1)
        col = mix(col, col * 0.6, gauss(d - SP.BATTEN_W / 2 - 0.002, 0.003) * 0.6)
        hgt += 0.0012 * batten - 0.0012 * gap
        # seepage down both edges of the batten
        seep = gauss(d - SP.BATTEN_W / 2 - 0.002, 0.005) * (0.25 + 0.75 * fbm(S * 3, T * 7.0, 204 + k + n, 3)) * ss(0.78, 0.2, T)
        rust = np.maximum(rust, seep * 0.75 * rusty)
        for tt in (0.685, 0.455, 0.065):
            w = window(S, T, sa - 0.03, sa + 0.07, tt - 0.03, tt + 0.03)
            dd = np.hypot(a[w] - sa, T[w] - tt)
            head = ss(0.0062, 0.0048, dd)
            col[w] = mix(col[w], (0.40, 0.385, 0.36), head)
            col[w] = mix(col[w], col[w] * 0.6, ss(0.012, 0.007, dd) * (1 - head) * 0.6)
            hgt[w] += 0.0018 * ss(0.0062, 0.003, dd)
            rust[w] = np.maximum(rust[w], ss(0.016, 0.005, dd) * rusty)
            # the weep: rust carried down from each screw, longest under the top one
            ln = g.uniform(0.16, 0.42) * (1.0 if tt > 0.3 else 0.25) * (0.7 + 0.5 * rusty)
            s_w, w_w = sa + 0.02 + g.uniform(-0.004, 0.004), g.uniform(0.007, 0.015)
            weep(rust, S, T, s_w, tt - 0.004, ln, w_w, 210 + k * 10 + n, g.uniform(0.8, 1.0) * rusty)
            weep(stain, S, T, s_w, tt - 0.004, ln * 1.25, w_w * 3.0, 212 + k * 10 + n, 0.5 * rusty)
            if g.random() < 0.6 * rusty:
                weep(rust, S, T, sa + 0.02 + g.uniform(-0.02, 0.02), tt - 0.004, ln * g.uniform(0.4, 1.3), g.uniform(0.003, 0.006), 215 + k * 10 + n, 0.6 * rusty)

    # the sheets are screwed under the coping every 0.4 m: where a screw has gone, its rust runs down the white and the band
    for i in range(20):
        sx = 0.27 + 0.4 * i + g.uniform(-0.01, 0.01)
        if min(abs(sx - 0.02 - sa) for sa in seams) < 0.06:
            continue
        w = window(S, T, sx - 0.02, sx + 0.02, 0.69, 0.73)
        dd = np.hypot(S[w] - sx, T[w] - 0.712)
        col[w] = mix(col[w], (0.42, 0.40, 0.37), ss(0.0052, 0.004, dd))
        hgt[w] += 0.0015 * ss(0.0052, 0.0025, dd)
        if g.random() < 0.6 * rusty:
            ln, wd, st = g.uniform(0.07, 0.4), g.uniform(0.004, 0.011), g.uniform(0.45, 1.0)
            rust[w] = np.maximum(rust[w], ss(0.014, 0.005, dd) * st)
            weep(rust, S, T, sx, 0.708, ln, wd, 260 + k * 30 + i, st * rusty)
            weep(stain, S, T, sx, 0.708, ln * 1.3, wd * 2.6, 290 + k * 30 + i, 0.45 * st)
    # chips where something struck the enamel, each with its own short weep
    chip, _ = spots(S, T, 0.31, 220 + k, 0.003, 0.011, 0.35, soft=0.25)
    col = mix(col, STEEL, chip)
    metal = np.maximum(metal, chip * 0.5)
    hgt -= 0.0004 * chip
    halo, _ = spots(S, T, 0.31, 220 + k, 0.009, 0.03, 0.35, soft=0.8)
    rust = np.maximum(rust, halo * 0.55 * (1 - chip))
    rust = np.maximum(rust, np.roll(halo, int(0.012 / px), axis=0) * 0.35 * ss(0.0, 0.05, T))

    if r['strip'] in SP.SIGN_STRIPS:
        # under the sign box: dirty water off its frame, heaviest at the two lower corners and three drain holes
        s0, s1 = 4.02 - SP.SIGN_W / 2, 4.02 + SP.SIGN_W / 2
        tz = SP.SIGN_Z0 - SP.Z_FB
        for n, sx in enumerate((s0 + 0.01, s0 + 0.9, 4.02, s1 - 0.9, s1 - 0.01)):
            weep(dirt, S, T, sx, tz, g.uniform(0.12, 0.2), g.uniform(0.008, 0.016), 230 + n, 0.9)
            weep(rust, S, T, sx + 0.004, tz, g.uniform(0.08, 0.17), 0.004, 235 + n, 0.7 if n in (0, 4) else 0.4)
        box = gauss(np.maximum(np.maximum(s0 - S, S - s1), np.maximum(tz - T, T - tz - SP.SIGN_H)), 0.012)
        dirt = np.maximum(dirt, box * 0.6)
    if r['strip'] == 'A':
        # a camper's roof caught the hem here once: a crease, scraped to the steel, rusting since
        cs, cw = 6.3, 0.34
        w = window(S, T, cs - cw, cs + cw, -1, 0.2)
        u = (S[w] - cs) / cw
        crease = gauss(u, 0.55) * ss(0.16, 0.0, T[w] + 0.03 * vn(S[w] * 9, T[w] * 9, 240))
        hgt[w] -= 0.006 * crease * (0.6 + 0.4 * vn(S[w] * 14, T[w] * 5, 241))
        scr = ss(0.5, 0.75, crease * (0.55 + 0.6 * fbm(S[w] * 25, T[w] * 5, 242, 3)))
        col[w] = mix(col[w], STEEL, scr)
        rust[w] = np.maximum(rust[w], ss(0.3, 0.6, crease) * (0.4 + 0.6 * fbm(S[w] * 30, T[w] * 30, 243, 2)))

    # grime rising from the lower edge, rust gathering on the hem
    low = ss(0.13, 0.0, T + 0.035 * (fbm(S * 5.0, T * 2.0, 250 + k, 3) - 0.5))
    dirt = np.maximum(dirt, low * 0.55)
    rust = np.maximum(rust, ss(0.045, 0.0, T + 0.03 * (fbm(S * 11, T * 6, 251 + k, 3) - 0.5)) * ss(0.3, 0.8, fbm(S * 45, T * 60, 254 + k, 4)) * 0.8 * rusty)
    col = mix(col, GRIME, np.clip(dirt, 0, 1) * 0.6)
    col = mix(col, RUST_BRIGHT, np.clip(stain, 0, 1) * 0.38)
    rust = np.clip(rust, 0, 1)
    col = mix(col, mix(np.ones_like(col) * np.asarray(RUST_DARK, F32), RUST, 0.35 + 0.65 * fbm(S * 40, T * 12, 252 + k, 2)), rust * 0.9)
    rough = rough + 0.35 * rust + 0.25 * np.clip(dirt, 0, 1) + 0.12 * wash
    metal = metal * (1 - rust)
    hgt += 0.00025 * rust * fbm(S * 250, T * 250, 253 + k, 2)
    return col, rough, metal, hgt


# ------------------------------------------------------------------ the lit sign: MESA, an invented brand
def paint_sign(r, S, T):
    w_px, h_px = S.shape[1], S.shape[0]
    ppm = r['ppm']
    W, Hh, fr = SP.SIGN_W, SP.SIGN_H, SP.SIGN_FRAME
    off = SP.PAD

    def px(s, t):
        return (off + s * ppm, off + (Hh - t) * ppm)

    def word(d, k):
        f = ImageFont.truetype(FONT_BOLD, int(0.30 * ppm * k * 1.38))
        x = (1.28) * ppm * k + off * k
        for ch in 'MESA':
            box = d.textbbox((0, 0), ch, font=f)
            d.text((x - box[0], (off + (Hh - 0.11) * ppm) * k - box[3]), ch, fill=255, font=f)
            x += (box[2] - box[0]) + 0.085 * ppm * k

    def sun(d, k):
        cx, cy = px(0.62, 0.20)
        rr = 0.17 * ppm
        d.pieslice([(cx - rr) * k, (cy - rr) * k, (cx + rr) * k, (cy + rr) * k], 180, 360, fill=255)

    def mesa(d, k):
        pts = [px(0.26, 0.105), px(0.40, 0.105), px(0.47, 0.215), px(0.77, 0.215), px(0.84, 0.105), px(0.98, 0.105), px(0.98, 0.075), px(0.26, 0.075)]
        d.polygon([(x * k, y * k) for x, y in pts], fill=255)

    def bars(d, k):
        for i, (t0, t1) in enumerate(((0.335, 0.365), (0.265, 0.295), (0.195, 0.225), (0.125, 0.155))):
            a0, a1 = px(2.86 + 0.07 * i, t1), px(3.34, t0)
            d.rectangle([a0[0] * k, a0[1] * k, a1[0] * k, a1[1] * k], fill=255)
    m_word, m_sun, m_mesa, m_bars = (text_mask(w_px, h_px, f) for f in (word, sun, mesa, bars))
    face = ss(fr - 0.002, fr + 0.001, np.minimum(np.minimum(S, W - S), np.minimum(T, Hh - T)))
    # acrylic gone the colour of old teeth; the right-hand panel was replaced after a crack and is whiter
    new = ss(2.555, 2.565, S)
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.90, 0.855, 0.70), F32)
    col = mix(col, (0.93, 0.92, 0.86), new)
    col = mix(col, MUSTARD, m_sun)
    col = mix(col, RED, np.maximum(m_mesa, m_word))
    col = mix(col, RED, m_bars * (np.round((T - 0.125) / 0.07) % 2 == 0))
    col = mix(col, MUSTARD, m_bars * (np.round((T - 0.125) / 0.07) % 2 == 1))
    # the tubes behind show as two warmer bands; the ends fall off; dead flies and dust lie along the bottom inside
    glow = 0.80 + 0.2 * np.maximum(gauss(T - 0.36, 0.085), gauss(T - 0.16, 0.085))
    glow *= 0.86 + 0.14 * ss(0.0, 0.5, np.minimum(S, W - S))
    glow *= 1 - 0.3 * (1 - new) * (0.6 + 0.4 * fbm(S * 1.2, T * 3, 300, 3))
    col *= glow[..., None]
    silt = ss(0.085, 0.03, T + 0.03 * (fbm(S * 6, T * 2, 301, 3) - 0.5))
    col = mix(col, (0.22, 0.18, 0.12), silt * 0.75)
    bugs, _ = spots(S, T, 0.03, 302, 0.002, 0.006, 0.5, gate=1.2 * ss(0.2, 0.03, T))
    col = mix(col, SPECK, bugs * 0.9)
    joint = gauss(S - 2.56, 0.0025)
    col = mix(col, (0.2, 0.19, 0.17), joint * 0.8)
    rough = 0.22 + 0.3 * silt + 0.1 * fbm(S * 3, T * 3, 303, 3)
    hgt = -0.0006 * joint
    # the frame: dark bronze paint on aluminium, chalked, with dirt in its lower rail
    fcol = np.ones_like(col) * np.asarray((0.15, 0.135, 0.115), F32) * (0.85 + 0.3 * fbm(S * 5, T * 30, 304, 3))[..., None]
    fcol = mix(fcol, GALV_DULL, ss(0.62, 0.8, fbm(S * 30, T * 30, 305, 3)) * 0.6)
    fcol = mix(fcol, GRIME, ss(0.06, 0.0, T) * 0.5)
    col = col * face[..., None] + fcol * (1 - face[..., None])
    rough = rough * face + 0.5 * (1 - face)
    metal = np.zeros(S.shape, F32)
    return col, rough, metal, hgt + np.zeros(S.shape, F32)


# ------------------------------------------------------------------ the deck's smaller regions
def paint_roof(r, S, T):
    X = T / SP.ROOF_SCALE - SP.SOF_HX
    Y = S / SP.ROOF_SCALE - SP.SOF_HY
    n1 = fbm(Y * 0.7, X * 0.7, 400, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.17, 0.16, 0.15), F32) * (0.8 + 0.5 * n1)[..., None]
    grit = ss(0.62, 0.8, fbm(Y * 7, X * 7, 401, 2))
    col = mix(col, (0.42, 0.40, 0.37), grit * 0.5)
    # silt where water stands on its way to the valley, the valley itself dark and leafy
    pond = ss(0.5, 0.62, fbm(Y * 0.5, X * 0.9, 402, 3) + 0.25 * gauss(X, 1.6))
    col = mix(col, (0.36, 0.33, 0.28), pond * 0.45)
    col = mix(col, (0.30, 0.27, 0.22), gauss(fbm(Y * 0.5, X * 0.9, 402, 3) + 0.25 * gauss(X, 1.6) - 0.56, 0.02) * 0.5)
    valley = ss(SP.VALLEY_HALF + 0.05, SP.VALLEY_HALF - 0.02, np.abs(X))
    col = mix(col, (0.09, 0.085, 0.075), valley * 0.8)
    col = mix(col, (0.45, 0.36, 0.17), valley * ss(0.6, 0.75, fbm(Y * 5, X * 5, 403, 2)) * 0.7)
    rough = 0.9 - 0.3 * pond
    for py in SP.POST_Y:                                  # tar patches over the two outlets, where it leaked
        patch = ss(0.06, 0.0, np.maximum(np.abs(Y - py) - 0.55, np.abs(X - 0.35) - 0.42))
        col = mix(col, (0.06, 0.06, 0.06), patch * 0.85)
        rough = rough - 0.4 * patch
    return col, rough, np.zeros(S.shape, F32), 0.004 * grit


def galv(S, T, seed, dull=0.0):
    sp = fbm(S * 40, T * 40, seed, 3)
    col = np.ones(S.shape + (3,), F32) * np.asarray(GALV, F32) * (0.86 + 0.28 * sp)[..., None]
    col = mix(col, GALV_DULL, dull + 0.4 * fbm(S * 4, T * 4, seed + 1, 3))
    wr = ss(0.63, 0.78, fbm(S * 18, T * 18, seed + 2, 3))
    col = mix(col, WHITE_RUST, wr * 0.5)
    return col, 0.46 + 0.25 * wr + 0.1 * sp, 0.8 * (1 - wr * 0.7)


def paint_coping(r, S, T):
    col, rough, metal = galv(S, T, 410, 0.15)
    hgt = np.zeros(S.shape, F32)
    top = ss(0.035, 0.04, T) * ss(0.165, 0.16, T)
    drop, rnd = spots(S, T, 0.16, 411, 0.008, 0.03, 0.45, soft=0.5)                   # birds sit on the cap
    col = mix(col, DROPPING, drop * top * 0.9)
    metal = metal * (1 - drop * top)
    rust = np.zeros(S.shape, F32)
    for i in range(3):                                                               # the cap's joints, 3 m apart
        sj = 0.9 + 3.0 * i
        col = mix(col, (0.2, 0.2, 0.19), gauss(S - sj, 0.003) * 0.8)
        rust = np.maximum(rust, gauss(S - sj, 0.02) * ss(0.4, 0.7, fbm(S * 30, T * 30, 412 + i, 2)))
    rust = np.maximum(rust, ss(0.012, 0.0, T) * ss(0.5, 0.75, fbm(S * 6, T * 20, 415, 3)))
    col = mix(col, RUST, rust * 0.8)
    return col, rough + 0.3 * rust, metal * (1 - rust), hgt


def paint_bottom(r, S, T):
    tone = fbm(S * 1.5, T * 12, 420, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.70, 0.685, 0.63), F32) * (0.85 + 0.25 * tone)[..., None]
    col = mix(col, DUST, ss(0.45, 0.75, fbm(S * 4, T * 30, 421, 3)) * 0.5)
    hem = ss(0.016, 0.008, T)
    rust = hem * ss(0.4, 0.62, fbm(S * 5, T * 3, 422, 3))
    drip, _ = spots(S, T, 0.045, 423, 0.004, 0.012, 0.5, gate=1.5 * ss(0.05, 0.0, T))
    rust = np.maximum(rust, drip * 0.8)
    col = mix(col, RUST, rust * 0.85)
    col *= (1 - 0.3 * ss(0.03, 0.112, T))[..., None]                                  # darker in towards the lip
    return col, 0.6 + 0.3 * rust, np.zeros(S.shape, F32), 0.0003 * rust


def paint_lip(r, S, T):
    tone = fbm(S * 2, T * 10, 430, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.66, 0.645, 0.59), F32) * (0.8 + 0.3 * tone)[..., None]
    web = ss(0.5, 0.75, fbm(S * 3, T * 25, 431, 3))
    col = mix(col, (0.5, 0.48, 0.44), web * 0.5)
    sp, _ = spots(S, T, 0.02, 432, 0.001, 0.003, 0.4)
    col = mix(col, SPECK, sp * 0.8)
    return col, 0.7 + 0.0 * tone, np.zeros(S.shape, F32), np.zeros(S.shape, F32)


def paint_collar(r, S, T):
    x, y = S - 0.26, T - 0.26
    m = np.maximum(np.abs(x), np.abs(y))
    col = np.ones(S.shape + (3,), F32) * np.asarray(ENAMEL, F32) * (0.9 + 0.15 * fbm(S * 8, T * 8, 440, 3))[..., None]
    rust = ss(SP.POST_HALF + 0.035, SP.POST_HALF + 0.004, m + 0.02 * (fbm(S * 25, T * 25, 441, 3) - 0.5))
    rust = np.maximum(rust, ss(SP.COLLAR_HALF - 0.012, SP.COLLAR_HALF, m) * 0.6)
    stain = ss(0.4, 0.6, fbm(S * 6, T * 6, 442, 3)) * 0.4
    col = mix(col, TEA, stain)
    hgt = np.zeros(S.shape, F32)
    for sx in (-1, 1):
        for sy in (-1, 1):
            d = np.hypot(x - sx * 0.208, y - sy * 0.208)
            col = mix(col, (0.38, 0.37, 0.35), ss(0.006, 0.0045, d))
            rust = np.maximum(rust, ss(0.02, 0.006, d) * 0.8)
            hgt += 0.0015 * ss(0.006, 0.003, d)
    col = mix(col, RUST, rust * 0.85)
    return col, 0.45 + 0.4 * rust + 0.2 * stain, np.zeros(S.shape, F32), hgt


def paint_mud(r, S, T):
    n = fbm(S * 25, T * 25, 450, 3)
    col = np.ones(S.shape + (3,), F32) * np.asarray(MUD, F32) * (0.7 + 0.6 * n)[..., None]
    pel, rnd = spots(S, T, 0.014, 451, 0.005, 0.0075, 1.0, soft=0.9)
    col *= (0.75 + 0.35 * pel * (0.6 + 0.8 * rnd))[..., None]
    white = ss(0.6, 0.75, fbm(S * 9, T * 3, 452, 3)) * ss(0.2, 0.05, T)
    col = mix(col, DROPPING, white * 0.7)
    return col, 0.92 + 0 * n, np.zeros(S.shape, F32), 0.0035 * pel


def paint_galv(r, S, T):
    col, rough, metal = galv(S, T, 460, 0.1)
    rust = ss(0.6, 0.78, fbm(S * 9, T * 9, 461, 3))
    col = mix(col, RUST, rust * 0.7)
    return col, rough + 0.3 * rust, metal * (1 - rust), np.zeros(S.shape, F32)


def paint_jbox(r, S, T):
    col, rough, metal = galv(S, T, 470, 0.25)
    x, y = S - 0.06, T - 0.06
    m = np.maximum(np.abs(x), np.abs(y))
    hgt = 0.0012 * ss(0.05, 0.044, m)
    rust = ss(0.04, 0.056, m) * ss(0.35, 0.6, fbm(S * 40, T * 40, 471, 2))
    for sx in (-1, 1):
        d = np.hypot(x - sx * 0.036, y + sx * 0.036)
        col = mix(col, (0.3, 0.3, 0.29), ss(0.0055, 0.004, d))
        col = mix(col, (0.12, 0.12, 0.11), ss(0.001, 0.0004, np.abs(x - sx * 0.036 + (y + sx * 0.036) * 0.5)) * ss(0.005, 0.004, d))
        hgt += 0.0012 * ss(0.0055, 0.003, d)
        rust = np.maximum(rust, ss(0.014, 0.005, d) * 0.6)
    col = mix(col, RUST, rust * 0.8)
    return col, rough + 0.3 * rust, metal * (1 - rust), hgt


def paint_pipe(r, S, T):
    P = 2 * math.pi * SP.PIPE_R
    n = 12
    xs = S * 6.0
    ang = T * n / P
    col, rough, metal = galv(S, T, 480, 0.3)
    # once painted white with the fascia: the paint holds under the soffit and is gone where hands and bumpers reach
    keep = ss(0.42, 0.56, fbm(xs * 0.6, ang * 0.5, 481, 4, None) + 0.38 - 0.24 * S)
    paint = np.ones_like(col) * np.asarray(FASCIA_WHITE, F32) * (0.86 + 0.2 * fbm(S * 3, T * 9, 482, 3))[..., None]
    col = col * (1 - keep[..., None]) + paint * keep[..., None]
    metal = metal * (1 - keep)
    rough = rough * (1 - keep) + 0.45 * keep
    hgt = 0.00025 * keep
    rust = gauss(fbm(xs * 0.6, ang * 0.5, 481, 4, None) + 0.38 - 0.24 * S - 0.44, 0.03) * 0.55      # the paint's torn edge
    seam = gauss(T - 0.02, 0.0025)
    hgt = hgt + 0.0012 * seam
    rust = np.maximum(rust, gauss(T - 0.02, 0.006) * ss(0.4, 0.65, fbm(S * 5, T * 2, 483, 3)))
    dirt = np.zeros(S.shape, F32)
    brk = [-(z) - 0.10 for z in SP.PIPE_BRACKETS]
    for i, sj in enumerate([1.36, 2.72] + brk):
        ring = gauss(S - sj, 0.012 if i < 2 else 0.018)
        col = mix(col, GALV_DULL, ring * 0.5)
        hgt = hgt + (0.0015 if i < 2 else 0.0) * gauss(S - sj, 0.006)
        rust = np.maximum(rust, gauss(S - sj - 0.012, 0.016) * (0.45 + 0.55 * fbm(S * 30, T * 30, 484 + i, 2)))
        # what runs down from every joint and strap (down is +s here)
        run = ss(sj, sj + 0.02, S) * ss(sj + 0.55, sj + 0.05, S) * ss(0.5, 0.72, vn(T * 90.0, S * 1.5, 490 + i))
        rust = np.maximum(rust, run * 0.6)
    g = rng(48)
    for _ in range(4):                                     # bumpers and tailgates have had the bottom metre
        ds, dt, dr = g.uniform(3.05, 3.85), g.uniform(0.03, P - 0.03), g.uniform(0.025, 0.05)
        dd = np.hypot((S - ds) * 0.6, T - dt)
        hgt = hgt - 0.004 * gauss(dd, dr)
        col = mix(col, STEEL, ss(dr * 0.5, dr * 0.2, dd) * 0.7)
        rust = np.maximum(rust, gauss(dd - dr * 0.6, dr * 0.35) * 0.7)
    low = ss(3.55, 4.0, S + 0.15 * (fbm(S * 4, T * 12, 485, 3) - 0.5))
    dirt = np.maximum(dirt, low * 0.7)
    hole = ss(0.03, 0.012, np.hypot((S - 3.86) * 0.7, T - P * 0.55) + 0.012 * vn(S * 120, T * 120, 486))
    rust = np.maximum(rust, ss(0.09, 0.02, np.hypot((S - 3.86) * 0.6, T - P * 0.55)))
    # the birds' whitewash from the soffit down the first half metre
    white = ss(0.55, 0.72, vn(T * 60.0, S * 1.2, 487)) * ss(0.75, 0.0, S) * ss(0.0, 0.05, S)
    rust = np.clip(rust, 0, 1)
    col = mix(col, RUST, rust * 0.85)
    col = mix(col, GRIME, dirt * 0.6)
    col = mix(col, DROPPING, white * 0.75)
    col = mix(col, (0.03, 0.025, 0.02), hole)
    return col, rough + 0.35 * rust + 0.2 * dirt, metal * (1 - rust) * (1 - white), hgt + 0.0003 * rust * fbm(S * 200, T * 200, 488, 2)


def paint_conduit(r, S, T):
    col, rough, metal = galv(S, T, 500, 0.35)
    L = r['w']
    cpl = np.maximum(ss(0.04, 0.035, S), ss(L - 0.04, L - 0.035, S))
    col = mix(col, GALV_DULL, cpl * 0.6)
    rust = np.maximum(gauss(S - 0.05, 0.02), gauss(S - L + 0.05, 0.02)) * (0.4 + 0.6 * fbm(S * 30, T * 60, 501, 2))
    rust = np.maximum(rust, ss(0.68, 0.8, fbm(S * 6, T * 40, 502, 3)) * 0.7)
    col = mix(col, RUST, rust * 0.8)
    web = ss(0.55, 0.8, fbm(S * 3, T * 30, 503, 3))
    col = mix(col, DUST, web * 0.35)
    return col, rough + 0.3 * rust, metal * (1 - rust) * (1 - 0.5 * web), 0.0008 * cpl


# ------------------------------------------------------------------ the column
FACE_W = 2 * SP.POST_HALF - 2 * SP.COL_R
ARC = math.pi * SP.COL_R / 2
FACE_MID = [FACE_W / 2 + i * (FACE_W + ARC) for i in range(4)]          # +X, +Y, -X, -Y
CORNER_MID = [FACE_W + ARC / 2 + i * (FACE_W + ARC) for i in range(4)]  # +X+Y, +Y-X, -X-Y, -Y+X


def wrap(d):
    return (d + SP.COL_PERIM / 2) % SP.COL_PERIM - SP.COL_PERIM / 2


def column_surface(S, Z):
    """The square tube's paint and damage at s round it (from the +X face's left edge) and z over the pivot."""
    P = SP.COL_PERIM
    n = 14
    cs = S * n / P                                          # a wrapped noise coordinate, period n
    tone = fbm(cs * 0.5, Z * 1.2, 600, 4, n // 2)
    line = SP.COL_RED + 0.006 * (fbm(cs * 3, Z * 0, 601, 3, n * 3) - 0.5) * 2
    px = abs(Z[1, 0] - Z[0, 0]) if Z.shape[0] > 1 else 0.001
    red = ss(line + px, line - px, Z)
    white = np.ones(S.shape + (3,), F32) * np.asarray((0.835, 0.825, 0.775), F32)
    col = mix(white, np.asarray(RED, F32) * 1.02, red) * (0.94 + 0.12 * tone)[..., None]
    rough = 0.33 - 0.05 * red + 0.08 * tone
    metal = np.zeros(S.shape, F32)
    # brush marks, up and down
    hgt = 0.00008 * (vn(cs * 60, Z * 3.0, 602, n * 60) - 0.5)
    hgt = hgt + 0.00012 * red                                # the red is one coat thicker
    # the corners along the lanes are rubbed through to old yellow, primer and steel between knee and chest
    layers = np.zeros(S.shape, F32)                          # 0 paint .. 1 bare steel
    for c in CORNER_MID:
        e = gauss(wrap(S - c), 0.009) * ss(0.12, 0.3, Z) * ss(1.2, 0.7, Z)
        layers = np.maximum(layers, e * 1.5 * ss(0.38, 0.72, fbm(cs * 2, Z * 9, 603 + int(c * 100), 4, n * 2)))
    # bumper scrapes on the two lane faces (+X and -X), at bumper height
    g = rng(60)
    smear = np.zeros(S.shape, F32)
    dent = np.zeros(S.shape, F32)
    fresh = np.zeros(S.shape, F32)
    for face in (0, 2):
        for i in range(6):
            s0 = FACE_MID[face] + g.uniform(-0.13, 0.15)
            z0 = g.uniform(0.36, 0.68)
            ln, ht = g.uniform(0.05, 0.14), g.uniform(0.006, 0.02)
            ds, dz = wrap(S - s0), Z - z0 - 0.15 * wrap(S - s0) * g.uniform(-1, 1)
            f = gauss(ds, ln) * gauss(dz, ht) * (0.55 + 0.7 * fbm(cs * 9, Z * 60, 610 + face * 10 + i, 3, n * 9))
            layers = np.maximum(layers, f * 1.25)
            if i < 2:
                fresh = np.maximum(fresh, ss(0.6, 0.9, f * 1.25))
            smear = np.maximum(smear, gauss(ds - 0.05, ln * 1.6) * gauss(dz - g.uniform(-0.03, 0.03), ht * 0.8) * g.uniform(0.3, 0.9))
        s0, z0 = FACE_MID[face] + (0.04 if face == 0 else -0.06), (0.53 if face == 0 else 0.47)
        dent = np.maximum(dent, gauss(np.hypot(wrap(S - s0) * 0.7, Z - z0), 0.075))
    hgt = hgt - 0.004 * dent
    layers = np.maximum(layers, gauss(np.abs(dent - 0.55), 0.12) * 0.55 * fbm(cs * 12, Z * 12, 620, 3, n * 12))   # cracked round the dents
    # chips scattered up the shaft, thinning with height
    chip, _ = spots(S, Z, 0.11, 621, 0.002, 0.009, 0.5, soft=0.3, per=None, gate=np.clip(1.5 - Z * 0.45, 0.15, 1.5))
    layers = np.maximum(layers, chip * 0.9)
    yellow = ss(0.30, 0.38, layers) * red
    primer = ss(0.48, 0.56, layers)
    steel = ss(0.68, 0.76, layers)
    col = mix(col, OLD_YELLOW, yellow)
    col = mix(col, PRIMER, primer)
    col = mix(col, STEEL, steel)
    hgt = hgt - 0.00012 * yellow - 0.0001 * primer - 0.00012 * steel
    rust = steel * (1 - fresh) * (0.55 + 0.45 * fbm(cs * 20, Z * 20, 622, 2, n * 20))
    metal = np.maximum(metal, steel * fresh * 0.85)
    col = mix(col, (0.56, 0.55, 0.53), steel * fresh * 0.6)
    rough = rough + 0.1 * primer
    # rubber off the bumpers
    col = mix(col, (0.07, 0.07, 0.07), np.clip(smear, 0, 1) * 0.55 * (1 - steel))
    # every chip above the foot weeps a little rust down the white
    weepm = np.zeros(S.shape, F32)
    for i in range(9):
        s0, z0 = g.uniform(0.05, P - 0.05), g.uniform(1.0, 3.9)
        weep(weepm, S, Z, s0, z0, g.uniform(0.08, 0.3), g.uniform(0.003, 0.006), 630 + i, 0.6)
        w = window(S, Z, s0 - 0.03, s0 + 0.03, z0 - 0.03, z0 + 0.03)
        d = np.hypot(S[w] - s0, Z[w] - z0) + 0.004 * vn(S[w] * 200, Z[w] * 200, 640 + i)
        c = ss(0.009, 0.005, d)
        col[w] = mix(col[w], STEEL, c)
        rust[w] = np.maximum(rust[w], c * 0.8)
    # the plate's screws (the plate itself is its own part): rust from the two lower ones, on both lane faces
    for face in (0, 2):
        for sx in (-1, 1):
            s0 = FACE_MID[face] + sx * (SP.SIGNPLATE_W / 2 - 0.02)
            weep(weepm, S, Z, s0, SP.SIGNPLATE_Z - SP.SIGNPLATE_H / 2 + 0.005, 0.34 + 0.1 * sx, 0.006, 650 + face + sx, 0.8)
    # rust climbing from the weld, the enamel blistering above it; road dirt splashed up the foot
    base = ss(0.21, 0.07, Z + 0.09 * (fbm(cs * 2.5, Z * 5, 660, 4, n * 2 + n // 2) - 0.5))
    rust = np.maximum(rust, base)
    bl, _ = spots(S, Z, 0.02, 661, 0.003, 0.008, 0.7)
    hgt = hgt + 0.0006 * bl * ss(0.34, 0.16, Z) * (1 - base)
    splash = ss(0.5, 0.07, Z) * (0.35 + 0.65 * fbm(cs * 2, Z * 9, 662, 3, n * 2))
    # hands and shoulders at the height people stand; an old notice's paper and tape on the +X face
    hand = gauss(Z - 1.18, 0.2) * ss(0.45, 0.7, fbm(cs * 1.5, Z * 3, 663, 3, n + n // 2)) * 0.5
    ds, dz = wrap(S - FACE_MID[0] + 0.02), Z - 1.17
    paper = ss(0.004, 0.0, np.maximum(np.abs(ds) - 0.085, np.abs(dz) - 0.06)) * ss(0.42, 0.5, fbm(cs * 16, Z * 16, 664, 3, n * 16) + 0.25 * gauss(np.hypot(ds, dz), 0.05))
    tape = ss(0.003, 0.0, np.maximum(np.abs(np.abs(ds) - 0.085) - 0.012, np.abs(np.abs(dz) - 0.06) - 0.02))
    col = mix(col, (0.74, 0.72, 0.65), paper * 0.55 * (1 - red))
    col = mix(col, (0.70, 0.60, 0.36), tape * 0.75 * (1 - red))
    hgt = hgt + 0.00012 * np.maximum(paper, tape) * (1 - red)
    rough = rough + 0.4 * paper * (1 - red)
    # under the collar: the gutter's leak down the +X face, the birds' whitewash down the +Y face, web in the top hand
    top = 4.02
    leak = gauss(wrap(S - FACE_MID[0] - 0.03), 0.07) * ss(top + 0.25, top - 0.3, Z) * ss(1.9, top - 0.2, Z) * ss(0.42, 0.62, vn(S * 55.0, Z * 0.9, 665))
    leak = np.maximum(leak, gauss(wrap(S - FACE_MID[3] + 0.06), 0.05) * ss(2.9, top, Z) * ss(0.5, 0.7, vn(S * 55.0, Z * 0.9, 666)) * 0.7)
    whitew = gauss(wrap(S - FACE_MID[1] + 0.04), 0.06) * ss(3.0, top - 0.1, Z) * ss(top + 0.2, top - 0.05, Z) * ss(0.5, 0.68, vn(S * 70.0, Z * 1.3, 667))
    dusk = ss(top - 0.28, top + 0.05, Z)
    rust = np.clip(np.maximum(rust, weepm * 0.9), 0, 1)
    col = mix(col, TEA, leak * 0.8)
    col = mix(col, RUST, leak * 0.4)
    col = mix(col, mix(np.ones_like(col) * np.asarray(RUST, F32), RUST_DARK, fbm(cs * 30, Z * 30, 668, 2, n * 30)), rust * 0.88)
    col = mix(col, (0.50, 0.43, 0.34), splash * 0.42)
    col = mix(col, GRIME, hand * 0.5 * (1 - red) + dusk * 0.5)
    col = mix(col, DROPPING, whitew * 0.8)
    rough = rough + 0.45 * rust + 0.3 * splash + 0.2 * hand
    metal = metal * (1 - rust)
    hgt = hgt + 0.0004 * rust * fbm(cs * 80, Z * 80, 669, 2, n * 80)
    return col, rough, metal, hgt


def paint_shaft_low(r, S, T):
    return column_surface(S, T + SP.PLATE_TOP)


def paint_shaft_high(r, S, T):
    return column_surface(S, T + SP.COL_SPLIT)


def paint_plate(r, S, T):
    x, y = S - 0.26, T - 0.26
    m = np.maximum(np.abs(x), np.abs(y))
    n = fbm(S * 14, T * 14, 700, 4)
    col = mix(np.ones(S.shape + (3,), F32) * np.asarray(RUST_DARK, F32), RUST, n)
    flake = ss(0.56, 0.62, fbm(S * 9, T * 9, 701, 3))
    col = mix(col, np.asarray(RED, F32) * 0.9, flake * 0.8)
    pool = gauss(fbm(S * 5, T * 5, 702, 3) - 0.5, 0.03)
    col = mix(col, (0.55, 0.42, 0.28), pool * 0.4)
    col *= (1 - 0.45 * ss(SP.POST_HALF + 0.03, SP.POST_HALF, m))[..., None]           # the weld's shadow
    hgt = 0.0005 * n - 0.0003 * flake
    for sx in (-1, 1):
        for sy in (-1, 1):
            d = np.hypot(x - sx * 0.215, y - sy * 0.215)
            col = mix(col, (0.12, 0.08, 0.06), ss(0.035, 0.02, d) * 0.7)
    return col, 0.85 - 0.3 * flake, 0.15 * (1 - flake) * (1 - n), hgt


def paint_grout(r, S, T):
    n = fbm(S * 12, T * 12, 710, 4, 7)
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.54, 0.52, 0.48), F32) * (0.8 + 0.4 * n)[..., None]
    pit, _ = spots(S, T, 0.012, 711, 0.001, 0.004, 0.6)
    col *= (1 - 0.4 * pit)[..., None]
    crack = gauss(vn(S * 10, T * 6, 712, 6) - 0.5, 0.012)
    col *= (1 - 0.5 * crack)[..., None]
    run = ss(0.45, 0.7, vn(S * 60.0, T * 2.0, 713, 36)) * ss(0.0, 0.14, T)
    col = mix(col, RUST, run * 0.6)
    oil = ss(0.6, 0.75, fbm(S * 5, T * 5, 714, 3, 3)) * ss(0.08, 0.0, T)
    col = mix(col, (0.12, 0.11, 0.1), oil * 0.7)
    return col, 0.9 - 0.4 * oil, np.zeros(S.shape, F32), 0.001 * n - 0.0015 * pit - 0.002 * crack


def paint_bolt(r, S, T):
    n = fbm(S * 60, T * 60, 720, 3)
    col = mix(np.ones(S.shape + (3,), F32) * np.asarray(RUST_DARK, F32), RUST, n)
    zinc = ss(0.6, 0.7, fbm(S * 25, T * 25, 721, 3))
    col = mix(col, GALV_DULL, zinc * 0.7)
    thread = 0.5 + 0.5 * np.sin(T * 2 * math.pi / 0.003)
    return col * (0.85 + 0.15 * thread)[..., None], 0.75 - 0.25 * zinc, 0.6 * zinc, 0.0003 * thread + 0.0004 * n


def paint_edge(r, S, T):
    n = fbm(S * 40, T * 40, 730, 3, 24)
    col = mix(np.ones(S.shape + (3,), F32) * np.asarray(RUST_DARK, F32), RUST, n)
    weld = ss(0.023, 0.027, T)
    ripple = 0.5 + 0.5 * np.sin(S * 2 * math.pi / 0.006 + 2.0 * vn(S * 30, T * 0, 731, 18))
    col = mix(col, (0.16, 0.14, 0.13), weld * (0.5 + 0.3 * ripple))
    drag = 0.5 + 0.5 * np.sin(S * 2 * math.pi / 0.004)
    hgt = weld * 0.0012 * ripple + (1 - weld) * 0.0003 * drag
    return col, 0.8 + 0 * n, 0.2 * weld * (1 - n), hgt


def paint_signplate(r, S, T):
    w_px, h_px, ppm, off = S.shape[1], S.shape[0], r['ppm'], SP.PAD
    W, H = SP.SIGNPLATE_W, SP.SIGNPLATE_H

    def centred(d, k, text, font, size_m, t_base):
        f = ImageFont.truetype(font, int(size_m * ppm * k * 1.38))
        box = d.textbbox((0, 0), text, font=f)
        d.text(((off + W / 2 * ppm) * k - (box[0] + box[2]) / 2, (off + (H - t_base) * ppm) * k - box[3]), text, fill=255, font=f)
    head = text_mask(w_px, h_px, lambda d, k: (centred(d, k, 'NO', FONT_BOLD, 0.062, 0.300), centred(d, k, 'SMOKING', FONT_NARROW, 0.052, 0.228)))
    body = text_mask(w_px, h_px, lambda d, k: (centred(d, k, 'STOP', FONT_BOLD, 0.058, 0.118), centred(d, k, 'MOTOR', FONT_BOLD, 0.058, 0.040)))
    edge = np.minimum(np.minimum(S, W - S), np.minimum(T, H - T))
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.88, 0.875, 0.83), F32)
    field = ss(0.205, 0.207, T) * ss(0.012, 0.014, edge)
    col = mix(col, RED, field)
    col = mix(col, (0.9, 0.89, 0.85), head)
    col = mix(col, (0.08, 0.08, 0.08), body)
    col = mix(col, (0.08, 0.08, 0.08), ss(0.0, 0.001, edge) * ss(0.006, 0.005, edge))
    col *= (0.93 + 0.1 * fbm(S * 5, T * 5, 740, 3))[..., None]
    # porcelain chips to black steel at the four screws and along the edges, rust rings and runs
    chip = np.zeros(S.shape, F32)
    hgt = 0.0008 * ss(0.0, 0.012, edge)
    for sx in (0.02, W - 0.02):
        for ty in (0.02, H - 0.02):
            d = np.hypot(S - sx, T - ty)
            chip = np.maximum(chip, ss(0.016, 0.008, d + 0.008 * vn(S * 150, T * 150, 741)) * (1 - ss(0.0048, 0.0038, d)))
            col = mix(col, (0.45, 0.44, 0.41), ss(0.0048, 0.0038, d))
            hgt = hgt + 0.0012 * ss(0.0048, 0.002, d)
    ed, _ = spots(S, T, 0.05, 742, 0.004, 0.014, 0.5, soft=0.25, gate=1.6 * ss(0.03, 0.0, edge))
    chip = np.maximum(chip, ed)
    gouge = gauss((T - 0.165) - 0.3 * (S - 0.2), 0.0025) * ss(0.12, 0.15, S) * ss(0.27, 0.24, S)
    chip = np.maximum(chip, gouge)
    rust = np.zeros(S.shape, F32)
    g = rng(74)
    for sx in (0.02, W - 0.02):
        weep(rust, S, T, sx + 0.002, H - 0.03, g.uniform(0.1, 0.2), 0.005, 745, 0.8)
    halo = np.clip(chip * 0 + ss(0.3, 0.9, np.maximum(chip, 0)), 0, 1)
    col = mix(col, (0.07, 0.065, 0.06), chip)
    rust = np.maximum(rust, ss(0.2, 0.7, chip) * fbm(S * 90, T * 90, 746, 2) * 0.9)
    col = mix(col, RUST, np.clip(rust, 0, 1) * 0.8)
    return col, 0.18 + 0.5 * chip + 0.4 * rust, np.zeros(S.shape, F32), hgt - 0.0004 * chip


# ------------------------------------------------------------------ the fixture
FIX_WHITE, FIX_AGED = (0.84, 0.82, 0.73), (0.78, 0.66, 0.42)


def paint_side(r, S, T):
    k = r['which']
    tone = fbm(S * 2, T * 12, 800 + k, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray(FIX_WHITE, F32) * (0.93 + 0.12 * tone)[..., None]
    # the ballast cooks the enamel over its length; the gutter's water has come down the side twice
    heat = gauss(S - (1.0 if k == 0 else 1.45), 0.42) * ss(0.0, 0.1, T + 0.05)
    col = mix(col, FIX_AGED, heat * 0.55)
    run = np.zeros(S.shape, F32)
    g = rng(80 + k)
    for i in range(3 + k):
        weep(run, S, T, g.uniform(0.2, 2.25), 0.10, g.uniform(0.05, 0.1), g.uniform(0.006, 0.014), 801 + i + 10 * k, 0.8)
    col = mix(col, TEA, run * 0.6)
    rust = ss(0.016, 0.002, T + 0.008 * (fbm(S * 40, T * 40, 805 + k, 3) - 0.5)) * ss(0.45, 0.7, fbm(S * 9, T * 4, 802 + k, 4)) * (0.5 + 0.5 * fbm(S * 90, T * 90, 806 + k, 2))
    rust = np.maximum(rust, np.maximum(ss(0.03, 0.0, S), ss(SP.FIX_L - 0.03, SP.FIX_L, S)) * ss(0.45, 0.65, fbm(S * 30, T * 30, 803 + k, 2)))
    sp, _ = spots(S, T, 0.012, 804 + k, 0.0005, 0.0019, 0.5, gate=0.15 + 0.8 * fbm(S * 2.5, T * 9, 807 + k, 3))
    col = mix(col, SPECK, sp * 0.75)
    col = mix(col, DUST, ss(0.085, 0.104, T) * 0.6)                 # dust and web where it meets the soffit
    col = mix(col, RUST, rust * 0.85)
    return col, 0.4 + 0.4 * rust + 0.1 * tone, np.zeros(S.shape, F32), 0.0003 * rust


def paint_frame(r, S, T):
    k = r['which']
    L = r['w']
    tone = fbm(S * 3, T * 20, 810 + k, 3)
    col = np.ones(S.shape + (3,), F32) * np.asarray(FIX_WHITE, F32) * (0.92 + 0.12 * tone)[..., None]
    # t = 0 is the lens side: there the dead lie in a crust
    crust = ss(0.008, 0.0, T + 0.004 * (fbm(S * 20, T * 20, 811 + k, 2) - 0.5))
    col = mix(col, SPECK, crust * 0.85)
    sp, _ = spots(S, T, 0.01, 812 + k, 0.0005, 0.002, 0.6, gate=0.15 + 0.8 * fbm(S * 2.5, T * 9, 815 + k, 3))
    col = mix(col, SPECK, sp * 0.8)
    rust = np.zeros(S.shape, F32)
    if k < 2:
        for sl in (0.52, 1.92):
            rust = np.maximum(rust, gauss(S - sl, 0.035) * ss(0.4, 0.6, fbm(S * 40, T * 40, 813 + k, 2)))
    rust = np.maximum(rust, ss(0.68, 0.8, fbm(S * 14, T * 50, 814 + k, 4)) * 0.8)
    col = mix(col, RUST, rust * 0.85)
    return col, 0.42 + 0.4 * rust + 0.3 * crust, np.zeros(S.shape, F32), 0.0003 * rust


def paint_end(r, S, T):
    k = r['which']
    tone = fbm(S * 6, T * 6, 820 + k, 4)
    col = np.ones(S.shape + (3,), F32) * np.asarray(FIX_WHITE, F32) * (0.92 + 0.12 * tone)[..., None]
    z = T - 0.155                                                   # 0 at the soffit, -0.15 at the lens's lowest
    x = S - SP.FIX_W / 2
    housing = ss(-0.101, -0.099, z)
    # the lens's end: yellowed moulded plastic
    col = mix(col, (0.80, 0.72, 0.50), (1 - housing) * 0.8)
    # a pressed panel and a knock-out in the housing's cap, the maker's plate on one end
    panel = ss(0.004, 0.0, np.maximum(np.abs(x) - 0.12, np.abs(z + 0.05) - 0.03))
    hgt = 0.0012 * panel * housing
    col = mix(col, col * 0.9, gauss(np.maximum(np.abs(x) - 0.12, np.abs(z + 0.05) - 0.03), 0.003) * 0.6)
    ko = np.hypot(x + 0.07, z + 0.05)
    col = mix(col, col * 0.7, gauss(ko - 0.014, 0.0015) * 0.8)
    if k == 0:
        plate = ss(0.002, 0.0, np.maximum(np.abs(x - 0.05) - 0.035, np.abs(z + 0.05) - 0.016))
        col = mix(col, (0.62, 0.62, 0.6), plate)
        lines = plate * (np.sin(z * 2 * math.pi / 0.006) > 0.3) * ss(0.4, 0.5, vn(S * 300, T * 40, 821))
        col = mix(col, (0.15, 0.15, 0.15), lines * 0.7)
    rust = ss(0.58, 0.72, fbm(S * 20, T * 20, 822 + k, 4)) * (0.2 + 0.8 * ss(-0.07, -0.1, z)) * housing
    col = mix(col, RUST, rust * 0.85)
    col = mix(col, DUST, ss(-0.02, 0.0, z) * 0.6)
    sp, _ = spots(S, T, 0.012, 823 + k, 0.0005, 0.002, 0.25)
    col = mix(col, SPECK, sp * 0.75)
    return col, 0.42 + 0.4 * rust, np.zeros(S.shape, F32), hgt


def paint_latch(r, S, T):
    col, rough, metal = galv(S, T, 830, 0.3)
    rust = ss(0.5, 0.7, fbm(S * 60, T * 60, 831, 3))
    col = mix(col, RUST, rust * 0.8)
    return col, rough + 0.3 * rust, metal * (1 - rust), np.zeros(S.shape, F32)


def paint_bug(r, S, T):
    n = fbm(S * 300, T * 300, 840, 3)
    col = np.ones(S.shape + (3,), F32) * np.asarray((0.075, 0.058, 0.042), F32) * (0.7 + 0.7 * n)[..., None]
    col = mix(col, (0.2, 0.16, 0.1), ss(0.105, 0.16, S) * 0.6)      # the right third: paler moths
    return col, 0.9 + 0 * n, np.zeros(S.shape, F32), np.zeros(S.shape, F32)


PAINTERS = {'soffit': paint_soffit, 'fascia': paint_fascia, 'sign': paint_sign, 'roof': paint_roof, 'coping': paint_coping,
            'bottom': paint_bottom, 'lip': paint_lip, 'collar': paint_collar, 'mud': paint_mud, 'galv': paint_galv,
            'jbox': paint_jbox, 'pipe': paint_pipe, 'conduit': paint_conduit, 'shaft_low': paint_shaft_low,
            'shaft_high': paint_shaft_high, 'plate': paint_plate, 'grout': paint_grout, 'bolt': paint_bolt, 'edge': paint_edge,
            'signplate': paint_signplate, 'side': paint_side, 'frame': paint_frame, 'end': paint_end, 'latch': paint_latch,
            'bug': paint_bug}


# ------------------------------------------------------------------ atlas
def paint_atlas(A, out, only=None):
    t0 = time.time()
    BC = np.full((A.H, A.W, 3), 0.45, F32)
    R = np.full((A.H, A.W), 0.6, F32)
    M = np.zeros((A.H, A.W), F32)
    N = np.zeros((A.H, A.W, 3), F32)
    N[..., 2] = 1
    P = SP.PAD
    stats = {}
    for r in A.regions.values():
        if only and r['key'] not in only:
            continue
        ppm = r['ppm']
        w, h = r['w_px'] + 2 * P, r['h_px'] + 2 * P
        s = ((np.arange(w) + 0.5 - P) / ppm).astype(np.float64)
        t = ((r['h_px'] - (np.arange(h) + 0.5 - P)) / ppm).astype(np.float64)
        S, T = np.meshgrid(s, t)
        col, rough, metal, hgt = PAINTERS[r['kind']](r, S, T)
        hgt = np.asarray(hgt, F32) * H_GAIN
        dhds = np.gradient(hgt, axis=1) * ppm
        dhdt = -np.gradient(hgt, axis=0) * ppm
        n = np.dstack([-dhds, -dhdt, np.ones_like(hgt)])
        n /= np.linalg.norm(n, axis=2, keepdims=True)
        y0, x0 = r['y'] - P, r['x'] - P
        BC[y0:y0 + h, x0:x0 + w] = np.clip(col, 0, 1)
        R[y0:y0 + h, x0:x0 + w] = np.clip(rough, 0.05, 1)
        M[y0:y0 + h, x0:x0 + w] = np.clip(metal, 0, 1)
        N[y0:y0 + h, x0:x0 + w] = n
        stats[r['key']] = {'mean_srgb': [round(float(v), 3) for v in np.clip(col, 0, 1).reshape(-1, 3).mean(0)],
                           'max_slope': round(float(np.abs(n[..., :2]).max()), 3)}
        print('  %-12s %5dx%-4d %.1f s' % (r['key'], w, h, time.time() - t0), flush=True)
    u8 = lambda a: np.clip(a * 255 + 0.5, 0, 255).astype(np.uint8)
    files = {}
    base = os.path.join(out, 'T_CalicheLift_%s_' % A.name)
    n8 = u8(N * 0.5 + 0.5)
    dx = n8.copy()
    dx[..., 1] = 255 - dx[..., 1]
    for key, arr in (('BC', u8(BC)), ('N', n8), ('N_DX', dx), ('R', u8(R)), ('M', u8(M))):
        files[key] = base + key + '.png'
        Image.fromarray(arr).save(files[key], optimize=False, compress_level=4)
    return files, stats


def main():
    out = os.path.abspath(sys.argv[1])
    which = sys.argv[2:] or ['deck', 'column', 'fixture']
    os.makedirs(out, exist_ok=True)
    import json
    report = {}
    for name, make in (('deck', SP.deck_atlas), ('column', SP.column_atlas), ('fixture', SP.fixture_atlas)):
        if name not in which:
            continue
        t0 = time.time()
        A = make()
        print('PAINT', A.name, flush=True)
        files, stats = paint_atlas(A, out)
        report[name] = {'files': {k: os.path.basename(v) for k, v in files.items()}, 'size_px': [A.W, A.H], 'density_px_per_m': round(A.density, 1),
                        'regions': stats, 'seconds': round(time.time() - t0, 1)}
    path = os.path.join(out, 'paint_report.json')
    old = json.load(open(path)) if os.path.exists(path) else {}
    old.update(report)
    json.dump(old, open(path, 'w'), indent=1)
    print('PAINT DONE', json.dumps({k: v['seconds'] for k, v in report.items()}))


if __name__ == '__main__':
    main()
