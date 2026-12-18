#!/usr/bin/env python3
"""The invented cult broadcast for the TVs of SIGNAL / 47 (UNARIUS-STORY-20261109): replaces the third-party clip.

Four stills (invented people, no text; Codex's T_CultBroadcast_1..4, 1024x768) become a 90 s programme: slow pans and zooms,
dissolves between the stills (and from the last back to the first, so the loop has no seam), and a worn tape on a tube baked in
(line wobble, chroma smear, scan lines, tracking bar, noise, bloom, vignette, a little flicker).

Writes  OUT/cult.s47tv   'S47TV001', fps, width, height, frame count, the offsets, the JPEGs (the format of Scripts/prepare-tv.py
                          and of FS47TvProgramme; 640x480 at 12 fps, 1080 frames; the sources of unarius.s47tv were 12 fps too)
        OUT/preview.mp4   the same pictures for looking at outside the game (needs ffmpeg; --no-video skips it)
and with --preview-wav PATH a synthesized organ drone with tape hiss (90 s, stereo 32 kHz) for Tom to hear. The pack has NO sound:
no sound file goes to the game until Tom approves one (it would be Audio/Raw/tv/cult.wav, mono PCM16 24 kHz, exactly as long as the pack).

Needs: numpy, scipy, Pillow (Tools/bumper/.venv has them). Usage:
  build_culttv.py [--art DIR] [--out DIR] [--preview-wav PATH] [--seed N] [--quality 74] [--no-video]"""
import argparse
import io
import math
import struct
import subprocess
import wave
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, gaussian_filter1d

HERE = Path(__file__).resolve().parent
p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument('--art', type=Path, default=Path('/home/tom/scratch-bm/codex-art-20261122/ready'))
p.add_argument('--out', type=Path, default=HERE / 'out')
p.add_argument('--preview-wav', type=Path)
p.add_argument('--seed', type=int, default=47)
p.add_argument('--quality', type=int, default=74, help='JPEG quality, 1..95')
p.add_argument('--no-video', action='store_true')
a = p.parse_args()

FPS, W, H = 12, 640, 480      # what FS47TvProgramme reads (4:3, even, 320x240 to 1280x960, 1..30 fps)
LENGTH = 90.0
N = int(LENGTH * FPS)          # 1080 frames
SCENES = 4
SPAN = LENGTH / SCENES         # each still owns 22.5 s of the loop
DISSOLVE = 3.0                 # the crossfade, centred on the boundary
rng = np.random.default_rng(a.seed)

# each still's slow move: (zoom0, cx0, cy0, zoom1, cx1, cy1); centre in 0..1 of the still, zoom > 1 crops in
MOVES = [
    (1.05, 0.50, 0.55, 1.30, 0.52, 0.45),   # a slow push in, drifting up
    (1.30, 0.40, 0.50, 1.10, 0.62, 0.50),   # a pan right while backing off
    (1.12, 0.55, 0.45, 1.12, 0.45, 0.58),   # a drift across at a held size
    (1.35, 0.50, 0.50, 1.05, 0.50, 0.50),   # a pull out
]
stills = []
for i in range(1, SCENES + 1):
    im = Image.open(a.art / f'T_CultBroadcast_{i}.png').convert('RGB')
    assert im.size == (1024, 768), im.size
    stills.append(im)


def ease(u):
    u = min(1.0, max(0.0, u))
    return u * u * (3 - 2 * u)


def scene_frame(k, t):
    """The still k, t seconds into its own window (which starts DISSOLVE/2 before its span, so it is already moving when it fades in)."""
    u = t / (SPAN + DISSOLVE)
    z0, x0, y0, z1, x1, y1 = MOVES[k]
    e = ease(u) * 0.35 + u * 0.65          # nearly linear, a little eased
    z = z0 + (z1 - z0) * e
    cx, cy = x0 + (x1 - x0) * e, y0 + (y1 - y0) * e
    bw, bh = 1024 / z, 768 / z
    left = min(max(cx * 1024 - bw / 2, 0), 1024 - bw)
    top = min(max(cy * 768 - bh / 2, 0), 768 - bh)
    # a very slow handheld-less float: a breath of drift so the picture is never quite still
    left = min(max(left + 3 * math.sin(t * 0.7 + k), 0), 1024 - bw)
    top = min(max(top + 2 * math.sin(t * 0.5 + 2 * k), 0), 768 - bh)
    im = stills[k].resize((W, H), Image.BICUBIC, box=(left, top, left + bw, top + bh))
    return np.asarray(im, dtype=np.float32) / 255.0


def programme_frame(f):
    """The clean picture of frame f: one still, or two dissolving."""
    t = f / FPS
    k = int(t // SPAN) % SCENES
    into = t - k * SPAN                       # seconds into this still's span
    base = scene_frame(k, into + DISSOLVE / 2)
    if into > SPAN - DISSOLVE / 2:            # fading out into the next
        nxt = (k + 1) % SCENES
        m = ease((into - (SPAN - DISSOLVE / 2)) / DISSOLVE)
        return base * (1 - m) + scene_frame(nxt, into - (SPAN - DISSOLVE / 2)) * m
    if into < DISSOLVE / 2:                   # the previous one is still fading out (wraps at the loop's start)
        prv = (k - 1) % SCENES
        m = ease(0.5 + into / DISSOLVE)
        return scene_frame(prv, into + SPAN + DISSOLVE / 2) * (1 - m) + base * m
    return base


# the tube and the tape ------------------------------------------------------
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
VIGN = (1 - 0.55 * (((xx / W - 0.5) * 1.5) ** 2 + ((yy / H - 0.5) * 1.5) ** 2))[..., None].clip(0.25, 1)
SCAN = (0.86 + 0.14 * np.cos(yy * math.pi))[..., None]   # a scan line every two rows


def luma(img):
    return img @ np.array([0.299, 0.587, 0.114], dtype=np.float32)


def shift_rows(img, shifts):
    """Each row moved sideways by its own (fractional) number of pixels."""
    base = np.arange(W, dtype=np.float32)[None, :] - shifts[:, None]
    i0 = np.floor(base).astype(np.int32)
    fr = (base - i0)[..., None]
    i0c, i1c = np.clip(i0, 0, W - 1), np.clip(i0 + 1, 0, W - 1)
    r = np.arange(H)[:, None]
    return img[r, i0c] * (1 - fr) + img[r, i1c] * fr


def tape(img, f):
    t = f / FPS
    # chroma smeared and a touch late, luma sharper than colour: the VHS look
    y = luma(img)[..., None]
    chroma = gaussian_filter(img - y, sigma=(0.8, 4.0, 0))
    chroma = np.roll(chroma, 3, axis=1)
    img = y + chroma * 0.8
    img = gaussian_filter(img, sigma=(0.6, 0.9, 0))
    # line wobble: a slow wave down the picture, per-line jitter, and the head switching at the bottom
    wave_ = 1.6 * np.sin(yy[:, 0] * 0.035 + t * 1.9) + 0.9 * np.sin(yy[:, 0] * 0.11 - t * 4.1)
    jitter = rng.normal(0, 0.35, H).astype(np.float32)
    # the tracking bar: a band that rolls slowly up the screen, tearing the lines inside it
    bar_c = (H * (1.15 - ((t * 0.045) % 1.3)))
    bar = np.exp(-((yy[:, 0] - bar_c) / 14.0) ** 2)
    tear = bar * (rng.normal(0, 7.0, H) + 10) * 0.8
    head = np.clip((yy[:, 0] - (H - 14)) / 14.0, 0, 1)
    img = shift_rows(img, (wave_ + jitter + tear + head * 9).astype(np.float32))
    # the bar is also brighter and noisier
    img = img + bar[:, None, None] * 0.10
    # a very little flicker of the whole tube, a slow breathing
    img = img * (1 + 0.025 * math.sin(t * 7.3) + 0.012 * rng.normal())
    # soft bloom from the highlights
    glow = gaussian_filter(np.clip(img - 0.62, 0, 1), sigma=(5, 5, 0))
    img = img + glow * 0.55
    # grain, with more of it low in the picture and in the bar
    img = img + rng.normal(0, 0.035, (H, W, 1)).astype(np.float32) * (1 + 3 * bar[:, None, None])
    # a few bright specks of dropout that live one frame
    for _ in range(int(rng.integers(0, 3))):
        r, c, n = int(rng.integers(0, H)), int(rng.integers(0, W - 60)), int(rng.integers(12, 60))
        img[r, c:c + n] = img[r, c:c + n] * 0.3 + 0.7
    # the tube: scan lines, vignette, a warm worn grade (greens and blues pulled down, blacks lifted)
    img = img * SCAN * VIGN
    img = img * np.array([1.04, 1.0, 0.90], dtype=np.float32) + 0.025
    gray = luma(img)[..., None]
    img = gray + (img - gray) * 0.82
    return np.clip(img, 0, 1)


def to_jpeg(img):
    buf = io.BytesIO()
    Image.fromarray((img * 255 + 0.5).astype(np.uint8)).save(buf, 'JPEG', quality=a.quality, subsampling=2, optimize=True)
    return buf.getvalue()


a.out.mkdir(parents=True, exist_ok=True)
frames = []
for f in range(N):
    frames.append(to_jpeg(tape(programme_frame(f), f)))
    if f % 120 == 0:
        print(f'frame {f}/{N}', flush=True)

# the pack, exactly as Scripts/prepare-tv.py writes it
out = io.BytesIO()
out.write(b'S47TV001')
out.write(struct.pack('<IIII', FPS, W, H, len(frames)))
offset = 24 + 4 * (len(frames) + 1)
for fr in frames:
    assert len(fr) <= 1024 * 1024, 'a frame over 1 MiB (the game refuses it): lower --quality'
    out.write(struct.pack('<I', offset))
    offset += len(fr)
out.write(struct.pack('<I', offset))
for fr in frames:
    out.write(fr)
assert out.tell() == offset < 96 * 1024 * 1024, 'the pack is over 96 MiB (the game refuses it)'
pack = a.out / 'cult.s47tv'
pack.write_bytes(out.getvalue())
print(f'{pack}: {len(frames)} frames of {W}x{H} at {FPS} fps, {len(frames) / FPS:.2f} s, {offset / 1024 / 1024:.2f} MiB')

if not a.no_video:
    src = a.out / '_frames'
    src.mkdir(exist_ok=True)
    for i, fr in enumerate(frames):
        (src / f'{i:05d}.jpg').write_bytes(fr)
    subprocess.run(['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error', '-framerate', str(FPS), '-i', str(src / '%05d.jpg'),
                    '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '23', str(a.out / 'preview.mp4')], check=True)
    for f in src.glob('*.jpg'):
        f.unlink()
    src.rmdir()


# the sound, for Tom only ----------------------------------------------------
def organ_preview(path, seconds=LENGTH, sr=32000):
    """A low organ drone with tape hiss: a stack of slightly detuned pipes on D2 and its fifth, drawbar-like harmonics, a slow swell
    and tremolo, tape wow, a soft room (a few decaying echoes) and hiss. Faded at both ends so the 90 s loops without a click."""
    n = int(seconds * sr)
    t = np.arange(n) / sr
    r = np.random.default_rng(a.seed + 1)
    wow = 1 + 0.0025 * np.sin(2 * math.pi * 0.45 * t) + 0.0012 * np.sin(2 * math.pi * 1.9 * t + 1.0)
    phase_t = np.cumsum(wow) / sr                       # the tape's wobbling clock
    notes = [(73.42, 1.0), (110.0, 0.55), (146.83, 0.35), (36.71, 0.5)]   # D2, A2, D3, and D1 underneath
    drawbars = [1.0, 0.0, 0.55, 0.35, 0.0, 0.2, 0.0, 0.1, 0.06]            # harmonics 1..9
    sig = np.zeros(n)
    for fi, (f0, amp) in enumerate(notes):
        swell = 0.65 + 0.35 * np.sin(2 * math.pi * (0.021 + 0.007 * fi) * t + fi * 1.7)   # each note breathes on its own
        for detune in (-0.9, 0.0, 1.1):                                       # a rank of pipes, a little apart
            ph = 2 * math.pi * (f0 * (1 + detune / 1200 * 12) * phase_t) + r.uniform(0, 6.28)
            for h, d in enumerate(drawbars, start=1):
                if d:
                    sig += amp * d * swell * np.sin(h * ph) / (1 + 0.15 * h)
    sig *= 0.75 + 0.25 * np.sin(2 * math.pi * 5.1 * t)                        # the tremulant
    # a slow chord change: the fifth and the third come and go over the 90 s
    third = 0.25 * np.sin(2 * math.pi * 87.31 * phase_t + 0.3) * (0.5 + 0.5 * np.sin(2 * math.pi * t / seconds * 2 - 1.2)) ** 2
    sig += third
    sig = np.tanh(sig * 0.55)
    # a little room: three soft echoes
    room = sig.copy()
    for d, g in ((0.13, 0.30), (0.29, 0.20), (0.53, 0.12)):
        k = int(d * sr)
        room[k:] += sig[:-k] * g
    sig = room
    # tape hiss, high and a little uneven, and the odd soft thump of a splice
    hiss = r.normal(0, 1, n)
    hiss = hiss - gaussian_filter1d(hiss, 3)                                  # keep the highs
    hiss *= 0.020 * (0.8 + 0.4 * np.sin(2 * math.pi * 0.13 * t))
    sig = sig / np.max(np.abs(sig)) * 0.55 + hiss
    fade = np.minimum(1, np.minimum(t, seconds - t) / 1.5)
    sig = sig * fade
    # a touch of width: the right channel a few ms later
    d = int(0.011 * sr)
    left, right = sig, np.concatenate([np.zeros(d), sig[:-d]])
    pcm = (np.clip(np.stack([left, right], axis=1), -1, 1) * 32767).astype('<i2')
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())
    print(f'{path}: {seconds:.0f} s, {sr} Hz stereo, {path.stat().st_size / 1024 / 1024:.1f} MiB (a preview for Tom; not part of the pack)')


if a.preview_wav:
    organ_preview(a.preview_wav)
