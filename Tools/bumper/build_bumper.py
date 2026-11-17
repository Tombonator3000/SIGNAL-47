#!/usr/bin/env python3
"""The start-up bumper of SIGNAL / 47: a worn home-video cassette from Tom's Happy Happy Funtimes
Emporium that a late station's sign-off breaks into.

  tape start (PLAY) > the warning card > the logo (logo_scene.py, Blender) > the tracking goes >
  the flag and the anthem from somewhere else > snow

Writes  OUT/bumper.s47tv   'S47TV001', fps, width, height, frame count, the offsets, the JPEGs
        OUT/bumper.wav     PCM16 stereo, as long as the pictures
        OUT/preview.mp4    the same for looking at outside the game
and with --install copies the pack and the sound to the game's Content (both ignored by Git and
staged as loose files, as the TV programme's are).

Needs: the rendered passes in frames/fg and frames/bg (logo_scene.py), numpy, scipy, Pillow, ffmpeg.
The anthem is the U.S. Navy Band's recording already used for the in-game sign-off
(Content/Audio/Raw/tv/anthem.wav, public domain, Tools/anthem/fetch.sh); without it the section is hiss.
Fonts: fonts/ (SIL OFL), VT323 from Content/Fonts, Liberation Sans from the system."""
import argparse
import io
import math
import struct
import subprocess
import wave
from collections import deque
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter, gaussian_filter1d, map_coordinates
from scipy.signal import butter, fftconvolve, sosfilt

HERE = Path(__file__).resolve().parent
p = argparse.ArgumentParser()
p.add_argument('--frames', type=Path, default=HERE / 'frames')
p.add_argument('--out', type=Path, default=HERE / 'out')
p.add_argument('--content', type=Path, default=HERE.parent.parent / 'unreal' / 'Signal47' / 'Content')
p.add_argument('--install', action='store_true')
p.add_argument('--stills', type=int, nargs='*', help='only these frames, as one sheet (no pack, no sound)')
p.add_argument('--no-video', action='store_true')
p.add_argument('--quality', type=int, default=66)
a = p.parse_args()
a.out.mkdir(parents=True, exist_ok=True)

FPS, W, H, BW, BH = 30, 640, 480, 960, 720
# the running order, in frames
N_PLAY, N_WARN, N_LOGO, N_TEAR, N_ANTHEM, N_SNOW = 39, 120, 270, 24, 195, 24
A_PLAY = 0
A_WARN = A_PLAY + N_PLAY
A_LOGO = A_WARN + N_WARN
A_TEAR = A_LOGO + N_LOGO
A_ANTHEM = A_TEAR + N_TEAR
A_SNOW = A_ANTHEM + N_ANTHEM
TOTAL = A_SNOW + N_SNOW
rng = np.random.default_rng(47)


def clamp01(v):
    return max(0.0, min(1.0, v))


def smooth(v):
    v = clamp01(v)
    return v * v * (3 - 2 * v)


def font(name, size):
    for base in (HERE / 'fonts', a.content / 'Fonts', Path('/usr/share/fonts/truetype/liberation'), Path('/usr/share/fonts/truetype/dejavu')):
        if (base / name).exists():
            return ImageFont.truetype(str(base / name), size)
    raise FileNotFoundError(name)


def to_f(img):
    return np.asarray(img.convert('RGB'), dtype=np.float32) / 255.0


# ---------- the cards (drawn at 960 x 720) ----------
def osd(draw, text, xy, size=64, fill=(238, 238, 232), play=False):
    f = font('VT323-Regular.ttf', size)
    draw.text(xy, text, font=f, fill=fill)
    if play:
        x = xy[0] + draw.textlength(text, font=f) + 16
        y = xy[1] + size * 0.22
        draw.polygon([(x, y), (x + size * 0.42, y + size * 0.3), (x, y + size * 0.6)], fill=fill)


def play_card():
    img = Image.new('RGB', (BW, BH), (4, 4, 10))
    d = ImageDraw.Draw(img)
    osd(d, 'PLAY', (62, 44), play=True)
    osd(d, 'SP', (BW - 130, 44))
    return to_f(img)


def sun(d, cx, cy, r, col):
    """The Emporium's mark: a sun with a smile."""
    for k in range(12):
        ang = 2 * math.pi * k / 12
        tip = (cx + 1.62 * r * math.cos(ang), cy + 1.62 * r * math.sin(ang))
        l = (cx + 1.12 * r * math.cos(ang - 0.17), cy + 1.12 * r * math.sin(ang - 0.17))
        rr = (cx + 1.12 * r * math.cos(ang + 0.17), cy + 1.12 * r * math.sin(ang + 0.17))
        d.polygon([tip, l, rr], fill=col)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
    ink = (10, 22, 110)
    e = r * 0.13
    for sx in (-1, 1):
        d.ellipse([cx + sx * r * 0.36 - e, cy - r * 0.25 - e, cx + sx * r * 0.36 + e, cy - r * 0.25 + e], fill=ink)
    d.arc([cx - r * 0.58, cy - r * 0.5, cx + r * 0.58, cy + r * 0.62], 18, 162, fill=ink, width=max(3, int(r * 0.11)))


def warning_card():
    img = Image.new('RGB', (BW, BH), (10, 22, 110))
    d = ImageDraw.Draw(img)
    yellow, white = (250, 214, 60), (240, 240, 235)
    d.rectangle([40, 34, BW - 40, BH - 34], outline=white, width=3)
    d.rectangle([50, 44, BW - 50, BH - 44], outline=white, width=1)
    sun(d, BW // 2, 122, 34, yellow)
    f = font('RussoOne-Regular.ttf', 23)
    t = "TOM'S HAPPY HAPPY FUNTIMES EMPORIUM  ·  HOME VIDEO"
    d.text(((BW - d.textlength(t, font=f)) / 2, 188), t, font=f, fill=yellow)
    f = font('Anton-Regular.ttf', 104)
    t = 'W A R N I N G'
    d.text(((BW - d.textlength(t, font=f)) / 2, 222), t, font=f, fill=white)
    f = font('LiberationSans-Bold.ttf', 31)
    lines = ['This video cassette is licensed for private home',
             'viewing only. Copying, public showing or rebroadcast',
             'of this tape is prohibited by law.',
             '',
             'Reception of signals not listed in your local program',
             "guide is at the viewer's own risk."]
    y = 388
    for line in lines:
        d.text(((BW - d.textlength(line, font=f)) / 2, y), line, font=f, fill=white)
        y += 41 if line else 22
    f = font('VT323-Regular.ttf', 30)
    t = 'CAT. NO. THHFE-0047   (C) MCMLXXXVI   ALL RIGHTS RESERVED'
    d.text(((BW - d.textlength(t, font=f)) / 2, BH - 86), t, font=f, fill=yellow)
    return to_f(img)


# ---------- the flag of the sign-off ----------
def flat_flag():
    fw, fh = 760, 400
    img = Image.new('RGB', (fw, fh), (236, 232, 224))
    d = ImageDraw.Draw(img)
    sh = fh / 13
    for i in range(0, 13, 2):
        d.rectangle([0, round(i * sh), fw, round((i + 1) * sh) - 1], fill=(178, 34, 52))
    cw, ch = round(fw * 0.4), round(sh * 7)
    d.rectangle([0, 0, cw, ch - 1], fill=(48, 46, 110))

    def star(cx, cy, r):
        pts = []
        for k in range(10):
            ang = -math.pi / 2 + k * math.pi / 5
            rad = r if k % 2 == 0 else r * 0.4
            pts.append((cx + rad * math.cos(ang), cy + rad * math.sin(ang)))
        d.polygon(pts, fill=(240, 238, 232))
    for row in range(9):
        n = 6 if row % 2 == 0 else 5
        for col in range(n):
            x = cw * (col * 2 + (1 if n == 6 else 2)) / 12
            y = ch * (row + 1) / 10
            star(x, y, 8.6)
    return to_f(img)


FLAG = flat_flag()


def flag_frame(t):
    """The flag in a slow wind against a night sky, t seconds in; up from black."""
    fh, fw = FLAG.shape[:2]
    ox, oy = (BW - fw) // 2, (BH - fh) // 2 + 6
    out = np.zeros((BH, BW, 3), np.float32)
    out[..., 2] = np.linspace(0.11, 0.03, BH, dtype=np.float32)[:, None]
    out[..., 0] = out[..., 2] * 0.25
    out[..., 1] = out[..., 2] * 0.3
    ys, xs = np.mgrid[0:fh + 60, 0:fw].astype(np.float32)
    ys -= 30
    u = xs / fw
    phase = 9.0 * u - 3.3 * t
    dy = (5 + 26 * u) * np.sin(phase) * 0.55 + 6 * u * np.sin(phase * 2.3 + 1.0)
    dx = 7 * u * np.cos(phase)
    sy, sx = ys + dy, xs + dx
    shade = 0.8 + 0.26 * np.cos(phase + 0.6) * (0.35 + 0.65 * u)
    inside = (sy >= 0) & (sy <= fh - 1) & (sx >= 0) & (sx <= fw - 1)
    patch = out[oy - 30:oy + fh + 30, ox:ox + fw]
    for c in range(3):
        v = map_coordinates(FLAG[..., c], [sy, sx], order=1, mode='nearest') * shade
        patch[..., c] = np.where(inside, v, patch[..., c])
    out[oy - 40:oy + fh + 70, ox - 12:ox - 4] = (0.55, 0.55, 0.5)  # the pole
    return out * smooth(t / 0.7)


# ---------- the logo: both passes, stars, light trails, glow ----------
STAR_N = 300
star_x = rng.integers(0, BW, STAR_N)
star_y = (rng.random(STAR_N) ** 1.25 * BH * 0.6).astype(int)
star_b = 0.25 + 0.75 * rng.random(STAR_N) ** 2.2
star_p = rng.random(STAR_N) * 6.28
star_s = 0.05 + rng.random(STAR_N) * 0.25
star_c = np.stack([0.8 + 0.2 * rng.random(STAR_N), 0.85 + 0.15 * rng.random(STAR_N), np.ones(STAR_N)], 1).astype(np.float32)
TINTS = np.array([(1.0, 0.1, 0.62), (0.72, 0.12, 1.0), (0.22, 0.3, 1.0), (0.1, 0.8, 1.0), (0.1, 1.0, 0.5), (1.0, 0.92, 0.1), (1.0, 0.42, 0.08)], np.float32)
GAINS = [0.5, 0.42, 0.34, 0.27, 0.2, 0.14, 0.09]
echoes = deque(maxlen=len(TINTS))


def stars(f):
    img = np.zeros((BH, BW, 3), np.float32)
    v = star_b * (0.72 + 0.28 * np.sin(f * star_s + star_p))
    for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1)):
        img[np.clip(star_y + dy, 0, BH - 1), np.clip(star_x + dx, 0, BW - 1)] = star_c * v[:, None]
    big = star_b > 0.82
    for dx, dy in ((2, 0), (-1, 0), (0, 2), (0, -1), (3, 0), (-2, 0), (0, 3), (0, -2)):
        yy = np.clip(star_y[big] + dy, 0, BH - 1)
        xx = np.clip(star_x[big] + dx, 0, BW - 1)
        img[yy, xx] = np.maximum(img[yy, xx], star_c[big] * v[big, None] * 0.45)
    fade = np.clip((BH * 0.6 - np.arange(BH)) / (BH * 0.3), 0, 1).astype(np.float32)
    return img * fade[:, None, None]


def logo_frame(f):
    """Logo frame f (1..N_LOGO) at 960 x 720. Called in order: the light trails remember the frames before."""
    bg = to_f(Image.open(a.frames / 'bg' / ('bg_%04d.png' % f)))
    fg = np.asarray(Image.open(a.frames / 'fg' / ('fg_%04d.png' % f)).convert('RGBA'), dtype=np.float32) / 255.0
    al = fg[..., 3:4]
    rgb = fg[..., :3]
    out = bg + stars(f) * (1 - np.clip(bg.max(axis=2, keepdims=True) * 4, 0, 1))
    # the trails (the Scanimate's echoes): every other frame a copy is kept; old copies glow on in turning colours
    for k, snap in enumerate(echoes):
        age = len(echoes) - 1 - k
        out += snap[..., None] * TINTS[age] * GAINS[age] * (1 - al)
    if f % 2 == 0:
        echoes.append((rgb.max(axis=2) * al[..., 0]).astype(np.float32))
    out = out * (1 - al) + rgb * al
    # glow
    small = np.asarray(Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8)).resize((BW // 2, BH // 2), Image.BILINEAR), dtype=np.float32) / 255.0
    bright = np.clip(small - 0.62, 0, 1) * 2
    glow = gaussian_filter(bright, (2.5, 2.5, 0)) * 0.22 + gaussian_filter(bright, (10, 10, 0)) * 0.3
    glow = np.asarray(Image.fromarray((np.clip(glow, 0, 1) * 255).astype(np.uint8)).resize((BW, BH), Image.BILINEAR), dtype=np.float32) / 255.0
    out = out + glow
    return np.clip(out * smooth(f / 12.0), 0, 1.5)


# ---------- the tape ----------
RGB2YIQ = np.array([[0.299, 0.587, 0.114], [0.596, -0.274, -0.322], [0.211, -0.523, 0.312]], np.float32)
YIQ2RGB = np.linalg.inv(RGB2YIQ).astype(np.float32)


def down(img):
    return np.asarray(Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS), dtype=np.float32) / 255.0


def snow_field():
    n = rng.random((H, W), dtype=np.float32)
    n = gaussian_filter1d(n, 0.9, axis=1)
    n = np.clip((n - 0.5) * 3.4 + 0.46, 0, 1)
    return n


def tape(img, n, wear=0.25, track=0.0, band=0.5, snow=0.0, roll=0.0, grey=0.0, ghost=0.0, tear=0.0):
    """One field of worn tape. img 640 x 480 RGB floats.
    wear: noise and wobble; track: a tracking band (strength) at height band (0 top .. 1 bottom);
    snow: mixed to static; roll: vertical roll (0..1 of a frame); grey: colour lost; ghost: a fainter
    picture beside it; tear: lines pulled sideways all over."""
    yiq = img @ RGB2YIQ.T
    y, ci, cq = yiq[..., 0], yiq[..., 1], yiq[..., 2]
    if ghost > 0:
        y = y + ghost * np.roll(y, 17, axis=1) * 0.6
    # luminance: soft, with the edge ringing of a cheap deck
    y = gaussian_filter1d(y, 1.15, axis=1)
    y = y + 0.28 * (y - gaussian_filter1d(y, 2.6, axis=1))
    # colour: far softer, late and a line low
    ci = np.roll(gaussian_filter(ci, (1.1, 6.5)), (1, 3), axis=(0, 1)) * (1.18 * (1 - grey))
    cq = np.roll(gaussian_filter(cq, (1.1, 6.5)), (1, 3), axis=(0, 1)) * (1.18 * (1 - grey))
    # noise
    y = y + gaussian_filter1d(rng.normal(0, 1, (H, W)).astype(np.float32), 0.8, axis=1) * (0.022 + 0.06 * wear)
    cn = np.repeat(np.repeat(rng.normal(0, 1, (H // 4, W // 16)).astype(np.float32), 4, axis=0), 16, axis=1)
    ci = ci + cn * (0.012 + 0.05 * wear)
    cq = cq + np.roll(cn, 37, axis=1) * (0.012 + 0.05 * wear)
    # each line a little to the side; in a tracking band or a tear, a lot
    rows = np.arange(H)
    shift = np.sin(rows * 0.031 + n * 0.37) * (0.5 + 1.2 * wear) + rng.normal(0, 0.25 + 0.5 * wear, H)
    bandmask = np.zeros(H, np.float32)
    if track > 0:
        centre, half = band * H, 12 + 34 * track
        bandmask = np.clip(1 - np.abs(rows - centre) / half, 0, 1).astype(np.float32) * track
        shift = shift + bandmask * (rng.normal(0, 26, H) + 34 * np.sin(rows * 0.5 + n))
    if tear > 0:
        shift = shift + tear * (60 * np.sin(rows * 0.045 + n * 0.9) + rng.normal(0, 14, H) * (rng.random(H) < 0.35))
    # the head switch at the bottom of the picture
    shift[H - 9:] += 22 + 14 * np.sin(n * 0.8) + rng.normal(0, 5, 9)
    ish = np.round(shift).astype(int)
    for r in np.nonzero(ish)[0]:
        y[r] = np.roll(y[r], ish[r])
        ci[r] = np.roll(ci[r], ish[r])
        cq[r] = np.roll(cq[r], ish[r])
    if track > 0:
        streak = (gaussian_filter1d(rng.random((H, W), dtype=np.float32), 9, axis=1) - 0.5) * 9 + 0.5
        m = bandmask[:, None]
        y = y * (1 - 0.75 * m) + np.clip(streak, 0, 1) * 0.85 * m
        ci, cq = ci * (1 - m), cq * (1 - m)
    y[H - 9:] = y[H - 9:] * 0.6 + rng.random((9, W), dtype=np.float32) * 0.3
    # drop-outs: short white scratches
    for _ in range(rng.poisson(1.2 + 7 * wear + 14 * track)):
        r, c, ln = rng.integers(0, H), rng.integers(0, W - 80), rng.integers(8, 70)
        y[r, c:c + ln] = np.maximum(y[r, c:c + ln], np.linspace(0.95, 0.5, ln))
        ci[r, c:c + ln] *= 0.2
        cq[r, c:c + ln] *= 0.2
    if snow > 0:
        s = snow_field()
        y = y * (1 - snow) + s * snow
        ci, cq = ci * (1 - snow), cq * (1 - snow)
    out = np.stack([y, ci, cq], axis=-1) @ YIQ2RGB.T
    if roll:
        off = int(roll * H) % H
        out = np.roll(out, off, axis=0)
        out[max(0, off - 16):off + 2] *= 0.08  # the blanking bar
    out = out * 0.93 + 0.035  # lifted blacks, tired whites
    out[..., 2] += 0.012
    return (np.clip(out, 0, 1) * 255).astype(np.uint8)


def bump(n, at, width):
    return clamp01(1 - abs(n - at) / width)


def frame(n, memo={}):
    """Picture n of the whole tape (called in order)."""
    if n < A_WARN:  # ---- the tape starts
        k = n
        if 'play' not in memo:
            memo['play'] = down(play_card())
        return tape(memo['play'], n, wear=0.5, snow=1.0 if k < 5 else 0.5 * clamp01(1 - (k - 5) / 6), track=0.95 * clamp01(1 - k / 30), band=0.95 - k / 30 * 0.9, tear=0.35 * clamp01(1 - k / 14))
    if n < A_LOGO:  # ---- the warning
        k = n - A_WARN
        if 'warn' not in memo:
            memo['warn'] = down(warning_card())
        return tape(memo['warn'], n, wear=0.22, roll=0.22 * clamp01(1 - k / 5) ** 2, track=0.9 * bump(k, 97, 9), band=0.25 + (k - 88) * 0.03, tear=0.22 * bump(k, 97, 5))
    if n < A_TEAR:  # ---- the logo
        f = n - A_LOGO + 1
        img = down(logo_frame(f))
        memo['last'] = img
        return tape(img, n, wear=0.16 + 0.25 * clamp01(1 - f / 10), roll=0.12 * clamp01(1 - f / 4) ** 2, track=0.5 * bump(f, 236, 10), band=0.86 - (f - 226) * 0.012)
    if n < A_ANTHEM:  # ---- the tracking goes; something else is on this channel
        k = n - A_TEAR
        t = k / N_TEAR
        other = down(flag_frame(0.25 + k / FPS))
        mix = memo['last'] * (1 - 0.75 * t) + other * (0.75 * t)
        return tape(mix, n, wear=0.7, track=1.0, band=(0.2 + t * 1.3) % 1.0, tear=0.4 + 0.6 * math.sin(t * math.pi), snow=0.25 + 0.4 * math.sin(t * math.pi), grey=0.5 * t, roll=0.5 * t * t)
    if n < A_SNOW:  # ---- the sign-off: the flag and the anthem, less and less of them
        k = n - A_ANTHEM
        t = k / FPS
        img = down(flag_frame(1.05 + t))
        if 'last' in memo:  # the cassette still under it for a moment
            img = img + memo['last'] * 0.3 * clamp01(1 - t / 1.2)
        fall = smooth((t - 4.3) / 2.2)  # from 4.3 s it goes
        hit = max(bump(k, 52, 7), bump(k, 104, 8), 0.8 * fall)
        return tape(img, n, wear=0.45 + 0.4 * fall, ghost=0.5, grey=0.35 + 0.3 * math.sin(t * 2.1) + 0.5 * fall, roll=(0.3 * clamp01(1 - t / 0.5) ** 2 + 0.6 * fall * fall) % 1.0, track=hit, band=(0.15 + t * 0.19) % 1.0, snow=0.1 + 0.9 * fall ** 1.6, tear=0.5 * fall)
    return tape(np.zeros((H, W, 3), np.float32), n, wear=1.0, snow=1.0)


# ---------- the sound ----------
SR = 32000
NS = TOTAL * SR // FPS
srng = np.random.default_rng(1986)


def t_of(nframes):
    return nframes / FPS


def midi(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def env(n, att, rel, sus=1.0, dec=0.0):
    e = np.ones(n, np.float32) * sus
    na, nr = max(1, int(att * SR)), max(1, int(rel * SR))
    e[:na] = np.linspace(0, 1, na)
    if dec > 0:
        nd = min(n - na, int(dec * SR))
        if nd > 0:
            e[na:na + nd] = np.linspace(1, sus, nd)
    else:
        e[na:] = sus
        e[:na] *= 1.0
    e[-nr:] *= np.linspace(1, 0, nr)
    return e


def brass(note, dur, bright=1.0):
    """A DX7 kind of brass: two detuned FM voices, the index swelling in."""
    n = int(dur * SR)
    t = np.arange(n) / SR
    out = np.zeros(n, np.float32)
    f0 = midi(note)
    idx = (3.6 * bright) * (1 - np.exp(-t / 0.035)) * (0.5 + 0.5 * np.exp(-t / 0.7))
    for det in (-6, 5):
        f = f0 * 2 ** (det / 1200)
        out += np.sin(2 * np.pi * f * t + idx * np.sin(2 * np.pi * f * t + 0.3 * np.sin(2 * np.pi * 5.2 * t))).astype(np.float32)
    return out * 0.5 * env(n, 0.018, 0.09, 0.8, 0.25)


def saw(note, dur, cut=2200.0):
    """A Juno kind of saw, the top rolled off."""
    n = int(dur * SR)
    t = np.arange(n) / SR
    out = np.zeros(n, np.float32)
    for det in (-7, 0, 8):
        f = midi(note) * 2 ** (det / 1200)
        h = 1
        while h * f < 12000 and h <= 48:
            out += (np.sin(2 * np.pi * h * f * t + det) / h / math.sqrt(1 + (h * f / cut) ** 4)).astype(np.float32)
            h += 1
    return out * 0.3


def bell(note, dur, ratio=3.5, depth=2.4):
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = midi(note)
    return (np.sin(2 * np.pi * f * t + depth * np.exp(-t / 0.12) * np.sin(2 * np.pi * f * ratio * t)) * np.exp(-t / (dur * 0.35))).astype(np.float32) * env(n, 0.002, 0.03)


def noise(n):
    return srng.normal(0, 0.35, n).astype(np.float32)


def band(x, lo, hi):
    return sosfilt(butter(2, [lo, hi], btype='band', fs=SR, output='sos'), x).astype(np.float32)


def lowp(x, f, order=2):
    return sosfilt(butter(order, f, btype='low', fs=SR, output='sos'), x).astype(np.float32)


def highp(x, f, order=2):
    return sosfilt(butter(order, f, btype='high', fs=SR, output='sos'), x).astype(np.float32)


def sweep(dur, f0, f1, q=0.5):
    """Noise through a band that moves from f0 to f1 (the whoosh)."""
    n = int(dur * SR)
    x = noise(n)
    out = np.zeros(n, np.float32)
    steps = 24
    for k in range(steps):
        fc = f0 * (f1 / f0) ** ((k + 0.5) / steps)
        seg = band(x, fc * (1 - q * 0.5), min(fc * (1 + q * 0.5), SR * 0.45))
        w = np.clip(1 - np.abs(np.arange(n) / n * steps - (k + 0.5)) / 1.5, 0, 1)
        out += seg * w
    return out


def put(bus, x, at, gain=1.0, pan=0.0):
    i = int(at * SR)
    if i >= bus.shape[1] or i + len(x) <= 0:
        return
    x = x[:bus.shape[1] - i]
    bus[0, i:i + len(x)] += x * gain * math.cos((pan + 1) * math.pi / 4)
    bus[1, i:i + len(x)] += x * gain * math.sin((pan + 1) * math.pi / 4)


def warp(x, rate):
    """Play x at a changing speed (wow, flutter, a tape that drags)."""
    pos = np.cumsum(rate) - rate[0]
    idx = np.arange(x.shape[-1])
    return np.stack([np.interp(pos, idx, ch, right=0.0) for ch in x]).astype(np.float32)


def sound():
    music = np.zeros((2, NS), np.float32)   # the cassette's own programme
    air = np.zeros((2, NS), np.float32)     # what breaks in
    fx = np.zeros((2, NS), np.float32)      # the machine: static, clunks, crackle
    TL = t_of(A_LOGO)
    L1, L2, L3 = TL + 50 / FPS, TL + 65 / FPS, TL + 96 / FPS

    # the logo: a pedal and a quickening arpeggio under the letters coming in
    arp = [48, 55, 60, 55, 48, 55, 63, 55]
    step = 0.125
    k = 0
    tt = TL + 0.1
    while tt < L3 - 0.05:
        g = 0.1 + 0.3 * (tt - TL) / (L3 - TL)
        put(music, bell(arp[k % 8] + 12, 0.3, 2.0, 1.4), tt, g, pan=0.5 * math.sin(k * 0.8))
        tt += step
        k += 1
    put(music, saw(36, L3 - TL, 380) * env(int((L3 - TL) * SR), 1.2, 0.1), TL, 0.5)
    w = sweep(L1 - TL, 180, 5200)
    put(music, w * np.linspace(0.02, 1, len(w)) ** 2, TL, 0.55, -0.4)
    w = sweep(L2 - L1, 400, 6400)
    put(music, w * np.linspace(0.1, 1, len(w)) ** 2, L1, 0.45, 0.4)
    # the two words: A flat, B flat
    for at, chord in ((L1, (56, 60, 63, 68)), (L2, (58, 62, 65, 70))):
        for m in chord:
            put(music, brass(m, 0.42), at, 0.3)
            put(music, saw(m, 0.42, 3000) * env(int(0.42 * SR), 0.01, 0.1), at, 0.22)
        put(music, saw(chord[0] - 24, 0.42, 500) * env(int(0.42 * SR), 0.01, 0.1), at, 0.6)
        n = int(0.25 * SR)
        put(music, noise(n) * np.exp(-np.arange(n) / (0.05 * SR)), at, 0.5)
    # the rise into the big word
    n = int((L3 - L2 - 0.45) * SR)
    t = np.arange(n) / SR
    rise = np.sin(2 * np.pi * np.cumsum(midi(60) * 2 ** (t / t[-1])) / SR + 2.2 * np.sin(2 * np.pi * np.cumsum(midi(60) * 2 ** (t / t[-1])) / SR))
    put(music, rise.astype(np.float32) * np.linspace(0, 1, n) ** 1.5, L2 + 0.45, 0.2)
    roll = noise(n) * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * np.cumsum(8 + 22 * t / t[-1]) / SR))) * np.linspace(0, 1, n) ** 2
    put(music, highp(roll, 1800), L2 + 0.45, 0.4)
    # FUNTIMES: C major, held
    hold = t_of(A_TEAR) - L3 + 0.6
    for m, g in ((48, 0.3), (55, 0.28), (60, 0.34), (64, 0.3), (67, 0.3), (72, 0.26)):
        put(music, brass(m, hold, 1.15) * np.exp(-np.arange(int(hold * SR)) / (3.6 * SR)), L3, g, pan=(m - 60) / 30)
        put(music, saw(m, hold, 2600) * env(int(hold * SR), 0.03, 0.8) * np.exp(-np.arange(int(hold * SR)) / (4.5 * SR)), L3, g * 0.6, pan=-(m - 60) / 30)
    put(music, saw(24 + 12, hold, 420) * env(int(hold * SR), 0.01, 1.0), L3, 0.5)
    n = int(1.2 * SR)
    t = np.arange(n) / SR
    put(music, (np.sin(2 * np.pi * np.cumsum(60 + 50 * np.exp(-t / 0.06)) / SR) * np.exp(-t / 0.4)).astype(np.float32), L3, 0.9)  # the drum under it
    n = int(2.2 * SR)
    put(music, highp(noise(n), 3500) * np.exp(-np.arange(n) / (0.7 * SR)), L3, 0.55)  # the crash
    # the fanfare over it
    for at, m, d in ((0.0, 72, 0.22), (0.25, 76, 0.22), (0.5, 79, 0.45), (1.0, 84, 1.5)):
        put(music, brass(m, d + 0.15, 1.5), L3 + at, 0.34)
        put(music, bell(m + 12, d + 0.5), L3 + at, 0.12)
    # EMPORIUM closing up: bells running down and up
    E0 = TL + 112 / FPS
    for i, m in enumerate((96, 91, 88, 84, 88, 91, 96, 100)):
        put(music, bell(m, 0.5), E0 + i * 0.125, 0.16, pan=-0.7 + 0.2 * i)
    # the neon signs catching: a tube's buzz with each flicker
    for on, pan in ((TL + 150 / FPS, -0.6), (TL + 172 / FPS, 0.6)):
        for fr, ln in ((1, 2), (7, 2), (12, 1), (16, 40)):
            n = int(ln / FPS * SR)
            t = np.arange(n) / SR
            buzz = np.sign(np.sin(2 * np.pi * 120 * t)) * 0.5 + np.sin(2 * np.pi * 240 * t) * 0.3
            buzz = highp(buzz.astype(np.float32), 300) * (np.exp(-t / 0.5) if ln > 5 else 1)
            put(music, buzz, on + fr / FPS, 0.1 if ln > 5 else 0.2, pan)
            put(music, noise(300) * np.linspace(1, 0, 300), on + fr / FPS, 0.3, pan)
    # the light running over the chrome, and the stars it leaves
    G0 = TL + 196 / FPS
    n = int(1.2 * SR)
    sh = highp(noise(n), 5000) * np.sin(np.linspace(0, math.pi, n)) ** 2
    put(music, sh, G0, 0.3)
    for fr, m in ((206, 103), (224, 108), (53, 100), (68, 103), (99, 96), (105, 103)):
        put(music, bell(m, 0.9, 5.4, 1.2), TL + fr / FPS, 0.14, pan=0.5 if m % 2 else -0.5)
    # the closing chord again, softer, with the ninth
    C2 = TL + 6.3
    for m in (60, 64, 67, 74, 79):
        d = t_of(A_TEAR) - C2 + 0.5
        put(music, saw(m, d, 1800) * env(int(d * SR), 0.5, 0.5), C2, 0.16, pan=(m - 67) / 20)
        put(music, bell(m + 12, 1.6), C2 + 0.02 * (m - 60), 0.07)

    # a hall round the music
    ir_n = int(1.6 * SR)
    wet = np.stack([fftconvolve(music[c], srng.normal(0, 1, ir_n).astype(np.float32) * np.exp(-np.arange(ir_n) / (0.42 * SR)), mode='full')[:NS] for c in range(2)])
    music = music + wet.astype(np.float32) * 0.012
    # the tape: wow and flutter all through, and at the end it drags down and dies
    tsec = np.arange(NS) / SR
    rate = 1 + 0.0022 * np.sin(2 * np.pi * 0.55 * tsec) + 0.0009 * np.sin(2 * np.pi * 7.3 * tsec)
    drag = np.clip((tsec - (t_of(A_TEAR) - 0.05)) / 0.75, 0, 1)
    rate = rate * (1 - 0.42 * drag + 0.1 * drag * np.sin(2 * np.pi * 9 * tsec))
    music = warp(music, rate.astype(np.float64))
    gate = np.clip((tsec - t_of(A_TEAR) - 0.25) / 0.55, 0, 1)
    gate = 1 - gate * gate * (3 - 2 * gate)
    music = music * gate.astype(np.float32)

    # the machine
    n = int(0.35 * SR)
    t = np.arange(n) / SR
    put(fx, (np.sin(2 * np.pi * 62 * t) * np.exp(-t / 0.07)).astype(np.float32), 0.0, 0.9)   # the deck takes the tape
    put(fx, noise(400) * np.linspace(1, 0, 400), 0.0, 0.8)
    put(fx, band(noise(int(0.45 * SR)), 300, 6000) * np.linspace(1, 0, int(0.45 * SR)) ** 0.6, 0.0, 0.55)   # the snow before the picture
    hiss = highp(noise(NS), 2500) * 0.03 + lowp(noise(NS), 900) * 0.012
    hum = (0.006 * np.sin(2 * np.pi * 60 * tsec) + 0.003 * np.sin(2 * np.pi * 180 * tsec)).astype(np.float32)
    fx[0] += hiss + hum
    fx[1] += np.roll(hiss, 911) + hum

    def crackle(at, dur, gain):
        n = int(dur * SR)
        c = band(noise(n), 500, 7000) * (srng.random(n) < 0.35) * np.sin(np.linspace(0, math.pi, n)) ** 0.5
        t = np.arange(n) / SR
        put(fx, c + 0.25 * np.sign(np.sin(2 * np.pi * 60 * t)).astype(np.float32) * np.sin(np.linspace(0, math.pi, n)), at, gain)
    crackle(t_of(A_WARN + 88), 0.6, 0.5)      # the warning's tracking band
    crackle(t_of(A_LOGO + 226), 0.65, 0.3)    # the logo's
    crackle(t_of(A_TEAR) - 0.05, 1.0, 0.9)    # the tracking goes

    # what breaks in: the sign-off's anthem, as a far station gives it
    T0 = t_of(A_TEAR) + 0.35
    dur = t_of(A_SNOW) - T0
    src = a.content / 'Audio' / 'Raw' / 'tv' / 'anthem.wav'
    if src.exists():
        raw = subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-i', str(src), '-ac', '1', '-ar', str(SR), '-t', '%.3f' % (dur + 1.5), '-f', 'f32le', '-'], check=True, capture_output=True).stdout
        an = np.frombuffer(raw, np.float32).copy()
        an = an / max(1e-6, np.abs(an).max())
        an = band(an, 260, 3600)
        tt = np.arange(len(an)) / SR
        an = warp(an[None], (1 + 0.006 * np.sin(2 * np.pi * 0.7 * tt) + 0.002 * np.sin(2 * np.pi * 6.1 * tt)).astype(np.float64))[0]
        an = an[:int(dur * SR)]
        tt = np.arange(len(an)) / SR
        fade = np.clip(tt / 0.7, 0, 1) * (0.72 + 0.28 * np.sin(2 * np.pi * 0.31 * tt + 1.0))   # in, and the far station's fading
        fall = np.clip((tt - (dur - 2.4)) / 2.2, 0, 1)
        an = an * fade * (1 - fall ** 1.5)
        an = an + 0.35 * np.roll(an, int(0.045 * SR))   # the ghost
        put(air, an.astype(np.float32), T0, 0.95)
        st = band(noise(len(an)), 400, 8000) * (0.06 + 0.9 * fall ** 1.4)
        put(air, st, T0, 0.7)
    # snow to the end
    S0 = t_of(A_SNOW) - 0.05
    n = NS - int(S0 * SR)
    put(air, lowp(noise(n), 9000), S0, 0.62)
    put(air, lowp(noise(n), 9000), S0, 0.3, pan=0.8)

    mix = music * 0.7 + air * 1.55 + fx
    mix = np.stack([highp(lowp(ch, 9500, 3), 45) for ch in mix])
    mix = np.tanh(mix * 1.25) / math.tanh(1.25)
    mix = mix / max(1e-6, np.abs(mix).max()) * 0.86
    edge = int(0.004 * SR)
    mix[:, -edge:] *= np.linspace(1, 0, edge)
    return mix


def write_wav(path, mix):
    pcm = (np.clip(mix.T, -1, 1) * 32767).astype('<i2')
    with wave.open(str(path), 'wb') as wv:
        wv.setnchannels(2)
        wv.setsampwidth(2)
        wv.setframerate(SR)
        wv.writeframes(pcm.tobytes())


# ---------- out ----------
if a.stills is not None:
    want = a.stills or [20, 60, 140, 230, 280, 340, 410, 440, 480, 560, 640, 660]
    got = {}
    for n in range(max(want) + 1):
        if n in want or A_LOGO <= n < A_TEAR:   # the logo's trails need every frame before
            pic = frame(n)
            if n in want:
                got[n] = pic
    cols = 4
    sheet = Image.new('RGB', (W * cols, H * ((len(want) + cols - 1) // cols)))
    for i, n in enumerate(want):
        sheet.paste(Image.fromarray(got[n]), ((i % cols) * W, (i // cols) * H))
    sheet.save(a.out / 'stills.jpg', quality=88)
    print('stills:', a.out / 'stills.jpg')
    raise SystemExit

mix = sound()
write_wav(a.out / 'bumper.wav', mix)
print('sound: %.2f s' % (mix.shape[1] / SR))
if not a.no_video:
    jpegs = []
    raw = (a.out / 'frames.rgb').open('wb')
    for n in range(TOTAL):
        pic = frame(n)
        raw.write(pic.tobytes())
        b = io.BytesIO()
        Image.fromarray(pic).save(b, 'JPEG', quality=a.quality)
        jpegs.append(b.getvalue())
        if n % 60 == 0:
            print('frame', n, flush=True)
    raw.close()
    pack = io.BytesIO()
    pack.write(b'S47TV001')
    pack.write(struct.pack('<IIII', FPS, W, H, len(jpegs)))
    off = 24 + 4 * (len(jpegs) + 1)
    for j in jpegs:
        pack.write(struct.pack('<I', off))
        off += len(j)
    pack.write(struct.pack('<I', off))
    for j in jpegs:
        pack.write(j)
    (a.out / 'bumper.s47tv').write_bytes(pack.getvalue())
    print('pack: %d frames, %.2f s, %.1f MB' % (len(jpegs), len(jpegs) / FPS, len(pack.getvalue()) / 1e6))
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '%dx%d' % (W, H), '-r', str(FPS), '-i', str(a.out / 'frames.rgb'),
                    '-i', str(a.out / 'bumper.wav'), '-c:v', 'libx264', '-preset', 'slow', '-crf', '25', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-shortest', str(a.out / 'preview.mp4')], check=True)
    (a.out / 'frames.rgb').unlink()
    print('preview:', a.out / 'preview.mp4')
if a.install:
    (a.content / 'WebData' / 'tv').mkdir(parents=True, exist_ok=True)
    (a.content / 'Audio' / 'Raw' / 'tv').mkdir(parents=True, exist_ok=True)
    (a.content / 'WebData' / 'tv' / 'bumper.s47tv').write_bytes((a.out / 'bumper.s47tv').read_bytes())
    (a.content / 'Audio' / 'Raw' / 'tv' / 'bumper.wav').write_bytes((a.out / 'bumper.wav').read_bytes())
    print('installed into', a.content)
