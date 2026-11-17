#!/usr/bin/env python3
"""The start-up bumper of SIGNAL / 47: a worn home-video cassette from Tom's Happy Happy Funtimes
Emporium, which holds on its logo while the game loads and then tears over into the menu, with
something in the snow on the way.

  intro:  tape start (PLAY) > the warning card > the logo (logo_scene.py, Blender)
  loop:   the logo holding, four seconds that repeat until the game is ready
  outro:  the tracking goes > a face in the snow > snow > the face again, pulled long > snow

Writes  OUT/bumper.s47tv   'S47TV002', fps, width, height, frame count, loop start, loop frames,
                           the offsets, the JPEGs (intro, loop, outro one after the other)
        OUT/bumper.wav     PCM16 stereo, laid out the same way
        OUT/preview.mp4    intro, the loop twice, outro: for looking at outside the game
and with --install copies the pack and the sound to the game's Content (both ignored by Git and
staged as loose files, as the TV programme's are).

Needs: the rendered passes in frames/fg and frames/bg (logo_scene.py), numpy, scipy, Pillow, ffmpeg.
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
N_PLAY, N_WARN, N_LOGO, N_LOOP, N_OUT = 39, 120, 270, 120, 57
A_PLAY = 0
A_WARN = A_PLAY + N_PLAY
A_LOGO = A_WARN + N_WARN
A_LOOP = A_LOGO + N_LOGO   # the intro ends here
A_OUT = A_LOOP + N_LOOP
TOTAL = A_OUT + N_OUT
FACE_A, FACE_B, N_FACE_A, N_FACE_B = 9, 25, 5, 16   # the two faces, frames into the outro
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


# ---------- the face in the snow ----------
def face_map(scale=1.0, cx=0.5, cy=0.44, mouth=0.0, stretch=1.0, slide=0.0):
    """A grey's face as a signed map, 480 x 640: +1 where the snow thickens (skin), -1 where it thins (eyes, mouth),
    0 where it is left alone. mouth: 0 shut .. 1 wide; stretch: everything under the eyes pulled down by this much;
    slide: 0..1, the lower face smeared down and dragged sideways (it goes as it screams)."""
    S2 = 2  # drawn at twice the size
    img = Image.new('L', (W * S2, H * S2), 128)
    d = ImageDraw.Draw(img)
    ox, oy, k = cx * W * S2, cy * H * S2, scale * S2

    def pt(x, y):  # face units (the head about 300 tall, the eyes' line at y = 0) to pixels; under the eyes pulled long
        return (ox + x * k, oy + (y * stretch if y > 0 else y) * k)

    def blob(x0, y0, rx, ry, rot, val, n=40):
        pts = []
        for i in range(n):
            a = 2 * math.pi * i / n
            x, y = rx * math.cos(a), ry * math.sin(a)
            pts.append(pt(x0 + x * math.cos(rot) - y * math.sin(rot), y0 + x * math.sin(rot) + y * math.cos(rot)))
        d.polygon(pts, fill=val)

    def head(grow, val):
        pts = []
        for i in range(41):   # the great skull over the eyes
            a = math.pi + math.pi * i / 40
            pts.append(pt(108 * grow * math.cos(a), -38 + 122 * grow * math.sin(a)))
        for i in range(1, 41):  # down the cheek to the small chin
            u = i / 40
            pts.append(pt(108 * grow * (1 - u ** 1.7) ** 0.85 + 9 * grow * (1 - u), -38 + 196 * grow * u))
        for i in range(39, 0, -1):
            u = i / 40
            pts.append(pt(-108 * grow * (1 - u ** 1.7) ** 0.85 - 9 * grow * (1 - u), -38 + 196 * grow * u))
        d.polygon(pts, fill=val)

    d.polygon([pt(-150, 300), pt(-70, 205), pt(-17, 185), pt(17, 185), pt(70, 205), pt(150, 300)], fill=168)  # shoulders
    d.polygon([pt(-17, 130), pt(17, 130), pt(21, 200), pt(-21, 200)], fill=176)                                  # the thin neck
    head(1.0, 196)
    head(0.8, 232)
    for sx in (-1, 1):
        blob(sx * 50, 14, 46, 23 + 5 * (stretch - 1), -sx * 0.42, 0)      # the eyes: the outer corners high
        blob(sx * 6, 86, 2.6, 4, 0, 60, 12)                               # the nostrils
    blob(0, 116 + 26 * mouth, 15 + 9 * mouth, 2.5 + 46 * mouth, 0, 0)     # the mouth
    m = (np.asarray(img.resize((W, H), Image.LANCZOS), dtype=np.float32) - 128) / 127
    m = gaussian_filter(m, 2.2)
    if slide > 0:
        eye = int(cy * H)
        w = np.clip((np.arange(H) - eye) / max(1, H - eye), 0, 1).astype(np.float32) * slide
        m = m * (1 - 0.8 * w[:, None]) + gaussian_filter1d(m, 3 + 26 * slide, axis=0) * (0.8 * w[:, None]) * 1.5
        for r in range(eye, H):
            m[r] = np.roll(m[r], int(22 * w[r] ** 1.6 * math.sin(r * 0.05) + 95 * w[r] ** 2))
    return np.clip(m, -1, 1)


def static_face(S):
    """Snow that is thicker where the face is and nearly none where its eyes are: the face is only in the grain."""
    n = gaussian_filter1d(rng.random((H, W), dtype=np.float32), 0.9, axis=1)
    y = np.clip((n - 0.5) * (3.4 - 1.5 * np.abs(S)) + 0.44 + 0.34 * S, 0, 1)
    return np.stack([y * 0.84, y * 0.97, y * 1.1], axis=-1).astype(np.float32)


# ---------- the logo: both passes, stars, light trails, glow ----------
STAR_N = 300
star_x = rng.integers(0, BW, STAR_N)
star_y = (rng.random(STAR_N) ** 1.25 * BH * 0.6).astype(int)
star_b = 0.25 + 0.75 * rng.random(STAR_N) ** 2.2
star_p = rng.random(STAR_N) * 6.28
star_s = 2 * math.pi * rng.integers(1, 7, STAR_N) / N_LOOP   # whole turns in a loop, so the hold repeats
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
    """Logo frame f (1..N_LOGO, then N_LOOP more: the hold) at 960 x 720. Called in order: the trails remember."""
    src = f
    while src > 1 and not (a.frames / 'fg' / ('fg_%04d.png' % src)).exists():
        src -= 1
    bg = to_f(Image.open(a.frames / 'bg' / ('bg_%04d.png' % src)))
    fg = np.asarray(Image.open(a.frames / 'fg' / ('fg_%04d.png' % src)).convert('RGBA'), dtype=np.float32) / 255.0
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
    """Picture n of the tape: intro, the loop, the outro (called in order)."""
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
    if n < A_OUT:  # ---- the logo, and then the logo holding
        f = n - A_LOGO + 1
        img = down(logo_frame(f))
        memo['last'] = img
        return tape(img, n, wear=0.16 + 0.25 * clamp01(1 - f / 10), roll=0.12 * clamp01(1 - f / 4) ** 2, track=0.5 * bump(f, 236, 10), band=0.86 - (f - 226) * 0.012)
    # ---- the outro: the tracking goes, and there is something in the snow
    k = n - A_OUT
    logo = memo.get('last', np.zeros((H, W, 3), np.float32))
    if k < FACE_A:  # the logo torn away
        t = k / FACE_A
        return tape(logo, n, wear=0.7, track=1.0, band=(0.25 + t * 0.9) % 1.0, tear=0.3 + 0.7 * t, snow=0.12 + 0.55 * t, grey=0.6 * t, roll=0.35 * t * t)
    if k < FACE_A + N_FACE_A:  # it is there, still, looking
        j = k - FACE_A
        return tape(static_face(face_map(1.0, 0.5 + 0.004 * math.sin(j * 2.2), 0.43)), n, wear=0.55, track=0.35, band=0.8 - j * 0.05, tear=0.06)
    if k < FACE_B:  # snow, the logo rolling under it
        t = (k - FACE_A - N_FACE_A) / (FACE_B - FACE_A - N_FACE_A)
        return tape(logo * 0.55, n, wear=0.9, track=1.0, band=(0.1 + t * 1.1) % 1.0, snow=0.72 + 0.2 * math.sin(t * math.pi), roll=(0.2 + 0.7 * t) % 1.0, grey=0.7, tear=0.5)
    if k < FACE_B + N_FACE_B:  # nearer; the mouth opens and the face is pulled long and slides away
        t = (k - FACE_B) / (N_FACE_B - 1)
        S = face_map(1.05 + 0.12 * t, 0.5, 0.4 - 0.16 * t, mouth=smooth(t * 1.7), stretch=1 + 1.0 * t ** 1.5, slide=smooth((t - 0.45) / 0.55))
        return tape(static_face(S), n, wear=0.6 + 0.3 * t, track=0.5 * t, band=0.55 + 0.4 * t, tear=0.08 + 0.5 * t * t)
    t = (k - FACE_B - N_FACE_B) / max(1, N_OUT - FACE_B - N_FACE_B - 1)  # snow to the end
    return tape(np.zeros((H, W, 3), np.float32), n, wear=1.0, snow=1.0, track=0.8 * (1 - t), band=(0.3 + t * 0.8) % 1.0)


# ---------- the sound ----------
SR = 32000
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


def vamp(bus, t0):
    """One turn of the hold's music at t0: four seconds, two bars in C (C, then F and G over it), bells running,
    and the light over the chrome with its two stars at the same places every turn."""
    for at, d, chord in ((0.0, 2.0, (60, 64, 67, 71)), (2.0, 1.0, (60, 65, 69)), (3.0, 1.0, (59, 62, 67))):
        for m in chord:
            put(bus, saw(m, d + 0.25, 1500) * env(int((d + 0.25) * SR), 0.22, 0.3), t0 + at, 0.11, pan=(m - 64) / 16)
    for i, m in enumerate((36, 36, 48, 36, 36, 36, 48, 43, 41, 41, 53, 41, 43, 43, 55, 47)):
        put(bus, saw(m, 0.22, 420) * env(int(0.22 * SR), 0.005, 0.06), t0 + i * 0.25, 0.42)
    run = (72, 76, 79, 83, 84, 83, 79, 76) * 2 + (72, 77, 81, 84, 89, 84, 81, 77) + (71, 74, 79, 83, 86, 83, 79, 74)
    for i, m in enumerate(run):
        put(bus, bell(m, 0.34, 2.0, 1.3), t0 + i * 0.125, 0.065, pan=0.6 * math.sin(i * 0.9))
    put(bus, bell(96, 1.2), t0, 0.07)
    n = int(1.2 * SR)   # the light running over the chrome (loop frames 46 to 82)
    put(bus, highp(vnoise(n), 5000) * np.sin(np.linspace(0, math.pi, n)) ** 2, t0 + 46 / FPS, 0.24)
    for fr, m in ((56, 103), (74, 108)):
        put(bus, bell(m, 0.9, 5.4, 1.2), t0 + fr / FPS, 0.13, pan=0.5 if m % 2 else -0.5)


VN = np.random.default_rng(7).normal(0, 0.35, SR * 2).astype(np.float32)


def vnoise(n):
    """The same noise every time it is asked for: what the hold's music uses, so every turn of it is the same."""
    return VN[:n].copy()


def programme(seconds):
    """The cassette's own sound from the start for this long: the logo's fanfare, then the hold's music turn after turn."""
    ns = int(seconds * SR)
    music = np.zeros((2, ns), np.float32)
    TL = t_of(A_LOGO)
    L1, L2, L3 = TL + 50 / FPS, TL + 65 / FPS, TL + 96 / FPS

    # a pedal and a quickening arpeggio under the letters coming in
    arp = [48, 55, 60, 55, 48, 55, 63, 55]
    k, tt = 0, TL + 0.1
    while tt < L3 - 0.05:
        put(music, bell(arp[k % 8] + 12, 0.3, 2.0, 1.4), tt, 0.1 + 0.3 * (tt - TL) / (L3 - TL), pan=0.5 * math.sin(k * 0.8))
        tt += 0.125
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
    ph = 2 * np.pi * np.cumsum(midi(60) * 2 ** (t / t[-1])) / SR
    put(music, np.sin(ph + 2.2 * np.sin(ph)).astype(np.float32) * np.linspace(0, 1, n) ** 1.5, L2 + 0.45, 0.2)
    roll = noise(n) * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * np.cumsum(8 + 22 * t / t[-1]) / SR))) * np.linspace(0, 1, n) ** 2
    put(music, highp(roll, 1800), L2 + 0.45, 0.4)
    # FUNTIMES: C major, held until the hold's music has taken over
    hold = TL + 7.4 - L3
    for m, g in ((48, 0.3), (55, 0.28), (60, 0.34), (64, 0.3), (67, 0.3), (72, 0.26)):
        put(music, brass(m, hold, 1.15) * np.exp(-np.arange(int(hold * SR)) / (2.6 * SR)) * env(int(hold * SR), 0.01, 1.2), L3, g, pan=(m - 60) / 30)
        put(music, saw(m, hold, 2600) * env(int(hold * SR), 0.03, 1.2) * np.exp(-np.arange(int(hold * SR)) / (3.2 * SR)), L3, g * 0.6, pan=-(m - 60) / 30)
    put(music, saw(36, 1.7, 420) * env(int(1.7 * SR), 0.01, 0.5), L3, 0.5)
    n = int(1.2 * SR)
    t = np.arange(n) / SR
    put(music, (np.sin(2 * np.pi * np.cumsum(60 + 50 * np.exp(-t / 0.06)) / SR) * np.exp(-t / 0.4)).astype(np.float32), L3, 0.9)  # the drum under it
    n = int(2.2 * SR)
    put(music, highp(noise(n), 3500) * np.exp(-np.arange(n) / (0.7 * SR)), L3, 0.55)  # the crash
    for at, m, d in ((0.0, 72, 0.22), (0.25, 76, 0.22), (0.5, 79, 0.45), (1.0, 84, 0.9)):  # the fanfare over it
        put(music, brass(m, d + 0.15, 1.5), L3 + at, 0.34)
        put(music, bell(m + 12, d + 0.5), L3 + at, 0.12)
    for fr, m in ((53, 100), (68, 103), (99, 96), (105, 103)):  # the stars where the words land
        put(music, bell(m, 0.9, 5.4, 1.2), TL + fr / FPS, 0.14, pan=0.5 if m % 2 else -0.5)
    E0 = TL + 112 / FPS  # EMPORIUM closing up: bells running down and up
    for i, m in enumerate((96, 91, 88, 84, 88, 91, 96, 100)):
        put(music, bell(m, 0.5), E0 + i * 0.125, 0.16, pan=-0.7 + 0.2 * i)
    for on, pan in ((TL + 150 / FPS, -0.6), (TL + 172 / FPS, 0.6)):  # the neon signs catching: a tube's buzz with each flicker
        for fr, ln in ((1, 2), (7, 2), (12, 1), (16, 40)):
            n = int(ln / FPS * SR)
            t = np.arange(n) / SR
            buzz = np.sign(np.sin(2 * np.pi * 120 * t)) * 0.5 + np.sin(2 * np.pi * 240 * t) * 0.3
            buzz = highp(buzz.astype(np.float32), 300) * (np.exp(-t / 0.5) if ln > 5 else 1)
            put(music, buzz, on + fr / FPS, 0.1 if ln > 5 else 0.2, pan)
            put(music, noise(300) * np.linspace(1, 0, 300), on + fr / FPS, 0.3, pan)
    # the hold's music: its first turn is the logo's last four seconds, and then it goes round
    t0 = TL + 5.0
    while t0 < seconds:
        vamp(music, t0)
        t0 += N_LOOP / FPS

    # a hall round the music, then the tape's wow and flutter (both come round with the loop)
    ir_n = int(1.6 * SR)
    hall = np.random.default_rng(3)
    wet = np.stack([fftconvolve(music[c], hall.normal(0, 1, ir_n).astype(np.float32) * np.exp(-np.arange(ir_n) / (0.42 * SR)), mode='full')[:ns] for c in range(2)])
    music = music + wet.astype(np.float32) * 0.012
    tsec = np.arange(ns) / SR
    return warp(music, (1 + 0.0022 * np.sin(2 * np.pi * 0.5 * tsec) + 0.0009 * np.sin(2 * np.pi * 7.5 * tsec)).astype(np.float64))


def machine(seconds):
    """The deck and the tape under the programme: the start, hiss and hum, the crackle of the tracking bands."""
    ns = int(seconds * SR)
    fx = np.zeros((2, ns), np.float32)
    tsec = np.arange(ns) / SR
    n = int(0.35 * SR)
    t = np.arange(n) / SR
    put(fx, (np.sin(2 * np.pi * 62 * t) * np.exp(-t / 0.07)).astype(np.float32), 0.0, 0.9)   # the deck takes the tape
    put(fx, noise(400) * np.linspace(1, 0, 400), 0.0, 0.8)
    put(fx, band(noise(int(0.45 * SR)), 300, 6000) * np.linspace(1, 0, int(0.45 * SR)) ** 0.6, 0.0, 0.55)   # the snow before the picture
    hiss = highp(noise(ns), 2500) * 0.03 + lowp(noise(ns), 900) * 0.012
    hum = (0.006 * np.sin(2 * np.pi * 60 * tsec) + 0.003 * np.sin(2 * np.pi * 180 * tsec)).astype(np.float32)
    fx[0] += hiss + hum
    fx[1] += np.roll(hiss, 911) + hum
    put(fx, crackle(0.6), t_of(A_WARN + 88), 0.5)      # the warning's tracking band
    put(fx, crackle(0.65), t_of(A_LOGO + 226), 0.3)    # the logo's
    return fx


def crackle(dur):
    n = int(dur * SR)
    t = np.arange(n) / SR
    c = band(noise(n), 500, 7000) * (srng.random(n) < 0.35) * np.sin(np.linspace(0, math.pi, n)) ** 0.5
    return (c + 0.25 * np.sign(np.sin(2 * np.pi * 60 * t)) * np.sin(np.linspace(0, math.pi, n))).astype(np.float32)


def outro_sound():
    """The end: the tape dragged down, a hole where the first face is, snow, and the second face's shriek pulled long."""
    n = N_OUT * SR // FPS
    o = np.zeros((2, n), np.float32)
    fa0, fa1 = FACE_A / FPS, (FACE_A + N_FACE_A) / FPS
    fb0, fb1 = FACE_B / FPS, (FACE_B + N_FACE_B) / FPS
    # the hold's chord, slowing and sinking as the tape is dragged
    d = 0.75
    chord = sum(saw(m, d, 1500) for m in (36, 48, 60, 64, 67, 71))
    t = np.arange(len(chord)) / SR
    rate = 1 - 0.62 * np.clip(t / (fa0 * 1.6), 0, 1) + 0.08 * np.sin(2 * np.pi * 11 * t)
    drag = warp(np.stack([chord, chord]), rate.astype(np.float64))[:, :int(fa0 * SR)]
    drag *= np.linspace(1, 0.2, drag.shape[1]) ** 0.7
    o[:, :drag.shape[1]] += drag * 0.3
    put(o, crackle(fa0 + 0.05), 0.0, 0.85)
    # the first face: the sound falls into a hole; only a low hum (47 cycles) and a thin tone are left
    m = int((fa1 - fa0) * SR)
    t = np.arange(m) / SR
    hole = (np.sin(2 * np.pi * 47 * t) * 0.6 + np.sin(2 * np.pi * 94 * t) * 0.2 + np.sin(2 * np.pi * 3150 * t) * 0.035) * env(m, 0.004, 0.01)
    put(o, hole.astype(np.float32), fa0, 0.7)
    # snow between the faces, and under the second
    m = int((fb0 - fa1) * SR)
    put(o, lowp(noise(m), 9000) * env(m, 0.003, 0.02), fa1, 0.9)
    put(o, crackle(fb0 - fa1), fa1, 0.5)
    m = int((fb1 - fb0) * SR)
    put(o, lowp(noise(m), 6000), fb0, 0.25)
    # the second face: a shriek in the static, dragged down as the face is dragged long
    d = fb1 - fb0 + 0.1
    sh = sweep(d, 2900, 540, q=0.15) * 3.2 + sweep(d, 4300, 800, q=0.12) * 1.6 + sweep(d, 1450, 270, q=0.2) * 1.4
    t = np.arange(len(sh)) / SR
    sh = sh * (0.62 + 0.38 * np.sign(np.sin(2 * np.pi * 47 * t))) * np.clip(t / 0.05, 0, 1) * (0.55 + 0.45 * t / t[-1])
    put(o, sh.astype(np.float32), fb0, 1.0, pan=-0.25)
    put(o, np.roll(sh, 180).astype(np.float32), fb0, 0.7, pan=0.5)
    # snow to the end
    m = n - int(fb1 * SR)
    put(o, lowp(noise(m), 9000), fb1, 0.8)
    put(o, lowp(noise(m), 9000), fb1, 0.35, pan=0.8)
    return o


def master(x):
    x = np.stack([highp(lowp(ch, 9500, 3), 45) for ch in x])
    return np.tanh(x * 1.25) / math.tanh(1.25)


def sound():
    """The three parts as the game plays them: the intro, one turn of the loop, the outro. The intro and the loop are cut
    from one unbroken take (the intro and three turns), the loop being the second turn after the intro: by then the
    first turn's echoes are in it, so it joins both the intro and itself."""
    turn = N_LOOP / FPS
    cut = t_of(A_LOOP)
    take = master(programme(cut + 3 * turn) * 0.7 + machine(cut + 3 * turn))
    i0, i1, i2, i3 = int(cut * SR), int((cut + turn) * SR), int((cut + 2 * turn) * SR), int((cut + 3 * turn) * SR)
    intro, before, loop = take[:, :i0], take[:, i0:i1], take[:, i1:i2]   # (the third turn only gives the second its tail)
    seam = float(np.abs(lowp(before[0] - loop[0], 2000)).max() / max(1e-9, np.abs(loop[0]).max()))
    print('the loop against the turn before it (hiss apart): %.3f of its peak' % seam)
    out = master(outro_sound() + machine(N_OUT / FPS + 0.5)[:, int(0.5 * SR):])
    gain = 0.86 / max(np.abs(intro).max(), np.abs(loop).max(), np.abs(out).max())
    out = out * gain
    edge = int(0.004 * SR)
    out[:, -edge:] *= np.linspace(1, 0, edge)
    return intro * gain, loop * gain, out


def write_wav(path, mix):
    pcm = (np.clip(mix.T, -1, 1) * 32767).astype('<i2')
    with wave.open(str(path), 'wb') as wv:
        wv.setnchannels(2)
        wv.setsampwidth(2)
        wv.setframerate(SR)
        wv.writeframes(pcm.tobytes())


# ---------- out ----------
if a.stills is not None:
    O = A_OUT
    want = a.stills or [20, 140, 300, 425, 470, O + 4, O + 8, O + 10, O + 12, O + 19, O + 26, O + 30, O + 34, O + 37, O + 40, O + 50]
    got = {}
    if min(want) >= A_OUT:   # only the end: one logo picture is enough to tear
        frame(A_OUT - 1)
        for n in want:
            got[n] = frame(n)
    else:
        for n in range(max(want) + 1):
            if n in want or A_LOGO <= n < A_OUT:   # the logo's trails need every frame before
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

intro, loop, outro = sound()
write_wav(a.out / 'bumper.wav', np.concatenate([intro, loop, outro], axis=1))
write_wav(a.out / 'preview.wav', np.concatenate([intro, loop, loop, outro], axis=1))
print('sound: intro %.2f s, loop %.2f s, outro %.2f s' % (intro.shape[1] / SR, loop.shape[1] / SR, outro.shape[1] / SR))
if not a.no_video:
    jpegs, raws = [], []
    for n in range(TOTAL):
        pic = frame(n)
        raws.append(pic.tobytes())
        b = io.BytesIO()
        Image.fromarray(pic).save(b, 'JPEG', quality=a.quality)
        jpegs.append(b.getvalue())
        if n % 60 == 0:
            print('frame', n, flush=True)
    pack = io.BytesIO()
    pack.write(b'S47TV002')
    pack.write(struct.pack('<IIIIII', FPS, W, H, len(jpegs), A_LOOP, N_LOOP))
    off = 32 + 4 * (len(jpegs) + 1)
    for j in jpegs:
        pack.write(struct.pack('<I', off))
        off += len(j)
    pack.write(struct.pack('<I', off))
    for j in jpegs:
        pack.write(j)
    (a.out / 'bumper.s47tv').write_bytes(pack.getvalue())
    print('pack: %d frames (intro %d, loop %d, outro %d), %.1f MB' % (len(jpegs), A_LOOP, N_LOOP, N_OUT, len(pack.getvalue()) / 1e6))
    with (a.out / 'frames.rgb').open('wb') as raw:   # the preview: as a load of about 24 s would show it
        for r in raws[:A_OUT] + raws[A_LOOP:A_OUT] + raws[A_OUT:]:
            raw.write(r)
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '%dx%d' % (W, H), '-r', str(FPS), '-i', str(a.out / 'frames.rgb'),
                    '-i', str(a.out / 'preview.wav'), '-c:v', 'libx264', '-preset', 'slow', '-crf', '25', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-shortest', str(a.out / 'preview.mp4')], check=True)
    (a.out / 'frames.rgb').unlink()
    print('preview:', a.out / 'preview.mp4')
if a.install:
    (a.content / 'WebData' / 'tv').mkdir(parents=True, exist_ok=True)
    (a.content / 'Audio' / 'Raw' / 'tv').mkdir(parents=True, exist_ok=True)
    (a.content / 'WebData' / 'tv' / 'bumper.s47tv').write_bytes((a.out / 'bumper.s47tv').read_bytes())
    (a.content / 'Audio' / 'Raw' / 'tv' / 'bumper.wav').write_bytes((a.out / 'bumper.wav').read_bytes())
    print('installed into', a.content)
