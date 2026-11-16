#!/usr/bin/env python3
"""INVASION-VOICES-20261116 (Tom, 16 November 2026: «Monsters, Boss & Zombies er 'stemmer' som kanskje kan brukes til INVASION på
aliens»). The aliens' voices in INVASION, made from the bundle's "Monsters, Boss & Zombies" takes and never one of them as it is:
every file staged here is worked (tape pitch, filters, grains, resonators, a room) until no word and no zombie is left in it.

  invasion_voices.py [--bundle DIR] [--content DIR] [--previews DIR]

  kind     what it is                         made from
  pale     clicks in the throat, breath       Zombie Bile (15-40 ms grains, high-passed), Zombie Wheezing (band-passed, up a little)
  small    the same, smaller and quicker      the pale chain three to five semitones higher
  tall     a deep growl                       Zombie Roar 03/06/07/10, ten to fourteen semitones down, dark, in a room
  crab     scraping, chirping                 Bile grains as a rasp (a 30-40 Hz stridulation), Roar 02 grains as rising chirps
  nordic   a low harmonic tone                the steady vowel of Boss "Nooooo" frozen into a tone (grains), seven down, and an octave
  cosmic   a glassy ring                      the onsets of Boss "I see you" / "Die" through a bank of narrow resonators (no voice left)

Four events per kind (notice: it has seen the player / comes out; attack: it reaches; hit: a round struck it; death), two
variants each: 48 files of 16-bit 44.1 kHz mono WAVE in DIR/Audio/Raw/sound_design/invasion_voices/<kind>_<event>_<n>.wav, with
manifest.json beside them (S47DevWaves reads it; absent, the game keeps its alienRadio stand-in). Every file is at -20 LUFS
(short-term peak window) and -3 dBFS peak at most, closed at 4.2 kHz (the clicks and rasps at 3.4 kHz), and starts and ends at zero. Nothing of this is in Git but
this recipe (Content/Audio is ignored; the bundle is Tom's, bought). --previews: one listening reel per kind (mp3, -16 LUFS).
Needs numpy, scipy and ffmpeg (here: /home/tom/stable-diffusion-webui-forge/venv/bin/python3 -I Tools/music/invasion_voices.py).
"""
import argparse
import json
import os
import subprocess
import sys

import numpy as np
from scipy.signal import butter, fftconvolve, sosfilt, lfilter

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(os.path.dirname(HERE))
BUNDLE = os.path.expanduser('~/Desktop/SIGNAL 47/bt25_ultimatesfxforgames_softwarebundle')
SR = 44100
TOP_HZ = 4200.0
EVENTS = ('notice', 'attack', 'hit', 'death')
KINDS = ('pale', 'small', 'tall', 'crab', 'nordic', 'cosmic')


def load(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True).stdout
    x = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
    if len(x) < SR // 10:
        sys.exit('S47 voices: empty or missing: %s' % path)
    return x


def sos(kind, hz, order=2):
    return butter(order, hz, kind, fs=SR, output='sos')


def lp(x, hz, order=4):
    return sosfilt(sos('lowpass', hz, order), x)


def hp(x, hz, order=2):
    return sosfilt(sos('highpass', hz, order), x)


def bp(x, lo, hi, order=2):
    return sosfilt(sos('bandpass', (lo, hi), order), x)


def ramp(n, up=True):
    t = np.sin(np.linspace(0, np.pi / 2, max(2, n))) ** 2
    return t if up else t[::-1]


def tape(x, semi=0.0, glide=None):
    """Pitch and time together, as a deck: semi semitones; glide (semi at the end): the speed slides there over the sound."""
    r0 = 2 ** (semi / 12.0)
    r1 = 2 ** ((glide if glide is not None else semi) / 12.0)
    n_out = int(len(x) / ((r0 + r1) / 2))
    rate = np.linspace(r0, r1, max(2, n_out))
    pos = np.concatenate([[0.0], np.cumsum(rate)[:-1]])
    pos = pos[pos < len(x) - 1]
    return np.interp(pos, np.arange(len(x)), x)


def env(x, a=0.005, r=0.03):
    x = x.copy()
    n = min(len(x) // 2, int(a * SR))
    x[:n] *= ramp(n)
    n = min(len(x) // 2, int(r * SR))
    x[-n:] *= ramp(n, False)
    return x


def onsets(x, win=0.01, k=6.0):
    w = int(win * SR)
    e = np.sqrt((x[:len(x) // w * w].reshape(-1, w) ** 2).mean(1)) + 1e-9
    d = np.diff(np.log(e))
    hits = np.where((d > np.log(k) / 2) & (e[1:] > e.max() * 0.05))[0]
    out, last = [], -99
    for h in hits:
        if h - last > 4:
            out.append((h + 1) * w)
            last = h
    return out


def loudest(x, secs):
    """The loudest stretch of a take (where the voice is)."""
    w = int(secs * SR)
    if len(x) <= w:
        return x.copy()
    e = np.convolve(x ** 2, np.ones(int(0.02 * SR)), 'same')
    c = np.convolve(e, np.ones(w), 'valid')
    s = int(np.argmax(c))
    return x[s:s + w].copy()


def grains(x, rng, n, lo=0.015, hi=0.04, hp_hz=800):
    """Short grains taken at the take's onsets (and around them): clicks with a sharp front."""
    starts = onsets(x) or [int(len(x) * 0.3)]
    out = []
    for _ in range(n):
        s = int(rng.choice(starts)) + int(rng.integers(-int(0.03 * SR), int(0.06 * SR)))
        s = max(0, min(len(x) - int(hi * SR) - 1, s))
        g = x[s:s + int(rng.uniform(lo, hi) * SR)]
        g = hp(g, hp_hz) * np.exp(-np.linspace(0, 5, len(g)))
        out.append(env(g, 0.0008, 0.004))
    return out


def place(parts, total):
    y = np.zeros(int(total * SR))
    for at, g in parts:
        s = int(at * SR)
        e = min(len(y), s + len(g))
        if e > s:
            y[s:e] += g[:e - s]
    return y


def mix(*xs):
    y = np.zeros(max(len(x) for x in xs))
    for x in xs:
        y[:len(x)] += x
    return y


def freeze(x, secs, grain=0.09, rng=None):
    """A steady stretch held as a tone: overlapping Hann grains read from within it, a little jittered."""
    rng = rng or np.random.default_rng(1)
    n, g = int(secs * SR), int(grain * SR)
    hop = g // 4
    y = np.zeros(n + g)
    w = np.hanning(g)
    for s in range(0, n, hop):
        r = int(rng.integers(0, max(1, len(x) - g)))
        y[s:s + g] += x[r:r + g] * w
    return y[:n] / 2.0


def resonators(exc, freqs, q=180.0, decay=None):
    """A bank of narrow two-pole resonators (glass, a bowl): each freq rings for about q / (pi f) seconds."""
    y = np.zeros(len(exc))
    for k, f in enumerate(freqs):
        r = np.exp(-np.pi * f / q / SR)
        th = 2 * np.pi * f / SR
        b = [(1 - r * r) * 0.5]
        a = [1, -2 * r * np.cos(th), r * r]
        y += lfilter(b, a, exc) * (0.8 ** k)
    return y


def room(x, secs=1.6, wet=0.3, seed=47, dark=2600):
    n = int(secs * SR)
    tt = np.arange(n) / SR
    ir = np.random.default_rng(seed).standard_normal(n) * np.exp(-6.9 * tt / secs)
    ir = lp(hp(ir, 200), dark)
    ir[:int(0.012 * SR)] = 0
    ir /= np.sqrt((ir ** 2).sum())
    y = np.concatenate([x, np.zeros(n)])
    w = fftconvolve(y, ir)[:len(y)]
    return y * (1 - wet * 0.5) + w * wet


def finish(y, top=TOP_HZ):
    """Closed at TOP_HZ, no DC, the tail trimmed where it is 60 dB down, ends at zero, -20 LUFS (as 400 ms windows: its loudest
    stretch) with the peak at -3 dBFS at most."""
    y = lp(hp(y, 45), top, 6)
    w = int(0.01 * SR)
    e = np.sqrt(np.convolve(y ** 2, np.ones(w) / w, 'same'))
    keep = np.where(e > e.max() * 1e-3)[0]
    y = y[:keep[-1] + w] if len(keep) else y
    y = env(y, 0.002, min(0.08, len(y) / SR / 4))
    m = int(0.4 * SR)
    p = np.convolve(y ** 2, np.ones(m) / m, 'valid') if len(y) > m else np.array([(y ** 2).mean()])
    level = 10 * np.log10(p.max() + 1e-20) + 0.69   # (~ LUFS for a mono voice in this band)
    y *= 10 ** ((-20.0 - level) / 20)
    pk = np.abs(y).max()
    if pk > 10 ** (-3 / 20):
        y *= 10 ** (-3 / 20) / pk
    return y


def measure(y):
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-af', 'ebur128=peak=true', '-f', 'null', '-'],
                       input=y.astype('<f4').tobytes(), capture_output=True)
    t = r.stderr.decode('utf-8', 'replace')
    t = t[t.rfind('Summary:'):]
    import re
    i = re.search(r'I:\s+(-?[\d.]+) LUFS', t)
    return float(i.group(1)) if i else float('nan')


def hiss_db(y):
    f = np.fft.rfftfreq(len(y), 1 / SR)
    P = np.abs(np.fft.rfft(y)) ** 2
    return -10 * np.log10(P[(f >= 4000) & (f < 12000)].sum() / (P[f >= 20].sum() + 1e-30) + 1e-30)


def write_wav(path, y):
    import wave
    q = np.clip(np.round(y * 32767.0), -32768, 32767).astype('<i2')
    tmp = path + '.tmp-%d' % os.getpid()
    with wave.open(tmp, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(q.tobytes())
    os.replace(tmp, path)


def make(bundle):
    m = os.path.join(bundle, 'Monsters, Boss & Zombies', 'FL_GFX_Voice_Monster_')
    src = lambda name: (name, load(m + name + '.wav'))
    bile = [src('Zombie_Bile_%02d' % k) for k in (1, 2, 3)]
    wheeze = [src('Zombie_Wheezing_%02d' % k) for k in (1, 2)]
    roar = {k: src('Zombie_Roar_%02d' % k) for k in (2, 3, 6, 7, 10)}
    no = src('Boss_Nooooo')
    see, die = src('Boss_I_see_you'), src('Boss_Die')
    out = []   # (kind, event, n, samples, sources, how)

    def add(kind, event, n, y, sources, how):
        out.append((kind, event, n, finish(y, 3400.0 if kind in ("pale", "small", "crab") else TOP_HZ), sources, how))

    # ---- pale (and small): clicks and breath ----
    for kind, up in (('pale', 0.0), ('small', 4.0)):
        for n in range(2):
            rng = np.random.default_rng(100 + n + (50 if kind == 'small' else 0))
            bname, bx = bile[n]
            wname, wx = wheeze[n]
            clicks = grains(bx, rng, 7, hp_hz=900)
            breath = bp(tape(loudest(wx, 1.1), 2.0 + up + n), 350, 3200)
            sp = 0.8 if kind == 'small' else 1.0
            t0 = 0.0
            parts = []
            for g in clicks[:5]:
                t0 += rng.uniform(0.05, 0.16) * sp
                parts.append((t0, tape(g, up + rng.uniform(-1, 1)) * rng.uniform(0.6, 1.0)))
            parts.append((t0 + 0.12, breath * 0.5))
            add(kind, 'notice', n, room(place(parts, t0 + 0.2 + len(breath) / SR), 1.2, 0.35), [bname, wname],
                'Bile grains (15-40 ms, high-passed at 900 Hz) as a click train, then the wheeze up %g semitones, band-passed, a room' % (2 + up + n))
            ex = bp(tape(loudest(wx, 0.55), 4.0 + up + n), 500, 3800)
            parts = [(0.0, ex)]
            for i, g in enumerate(clicks[2:7]):
                parts.append((0.03 + i * 0.045 * sp, tape(g, up + 2) * 0.8))
            add(kind, 'attack', n, room(place(parts, len(ex) / SR + 0.3), 0.9, 0.25), [bname, wname],
                'a sharp breath (the wheeze up %g, band-passed) with a quick run of clicks over it' % (4 + up + n))
            catch = env(bp(tape(loudest(wx, 0.22), 5.0 + up + n * 2), 600, 3800), 0.004, 0.05)
            add(kind, 'hit', n, room(place([(0, catch), (0.02, tape(clicks[0], up + 3))], 0.4), 0.6, 0.2), [bname, wname],
                'a breath caught short (220 ms of the wheeze up %g) and one click' % (5 + up + n * 2))
            sag = bp(tape(loudest(wx, 1.8), 1.0 + up, glide=-6.0 + up), 250, 2600)
            sag *= np.linspace(1, 0.2, len(sag))
            parts = [(0.0, sag)] + [(0.3 + i * 0.25 + rng.uniform(0, 0.1), tape(g, up - 2 - i) * (0.6 - i * 0.12)) for i, g in enumerate(clicks[:4])]
            add(kind, 'death', n, room(place(parts, len(sag) / SR + 0.2), 1.8, 0.4), [bname, wname],
                'a long breath out with the tape slowing (%+g to %+g semitones), the clicks thinning and falling' % (1 + up, -6 + up))

    # ---- tall: a deep growl ----
    rows = {'notice': (10, -12, None, 1.6), 'attack': (3, -9, None, 0.8), 'hit': (6, -10, None, 0.45), 'death': (7, -11, -17, 2.2)}
    for event, (k, semi, glide, secs) in rows.items():
        for n in range(2):
            name, x = roar[k if n == 0 else {10: 7, 3: 6, 6: 3, 7: 10}[k]]
            # (the stretch of the take that comes out `secs` long at this speed)
            y = tape(loudest(x, secs * 2 ** ((semi - n) / 12.0)), semi - n, glide=None if glide is None else glide - n)
            y = lp(hp(y, 35), 900 if event != 'hit' else 1200)
            if event == 'notice':
                y *= ramp(len(y)) ** 0.5
            add('tall', event, n, room(y, 2.4 if event == 'death' else 1.6, 0.45, dark=1800), [name],
                'the roar %+d semitones%s, low-passed at %d Hz, a large dark room' % (semi - n, '' if glide is None else ' sliding to %+d' % (glide - n), 900 if event != 'hit' else 1200))

    # ---- crab: scrape and chirp ----
    def rasp(x, rng, secs, hz, semi):
        g = grains(x, rng, int(secs * hz) + 2, 0.012, 0.03, hp_hz=600)
        parts = [(i / hz + rng.uniform(0, 0.004), tape(gg, semi) * (0.7 + 0.3 * rng.random())) for i, gg in enumerate(g)]
        return bp(place(parts, secs + 0.05), 500, 3000)

    def chirps(x, rng, count, semi, gap):
        g = loudest(x, 0.09)
        parts = []
        for i in range(count):
            c = env(tape(g, semi + rng.uniform(-1, 1), glide=semi + 5 + rng.uniform(0, 2)), 0.002, 0.02)
            parts.append((i * gap + rng.uniform(0, gap * 0.3), bp(c, 700, 4000)))
        return place(parts, count * gap + 0.2)

    for n in range(2):
        rng = np.random.default_rng(300 + n)
        bname, bx = bile[2 - n]
        rname, rx = roar[2]
        add('crab', 'notice', n, room(mix(chirps(rx, rng, 3 + n, 6 + n, 0.11), 0.4 * place([(0.3, rasp(bx, rng, 0.5, 34, 0))], 0.9)), 0.9, 0.3),
            [rname, bname], 'three or four rising chirps (Roar 02, 90 ms, up %d and gliding up 5-7) and a short rasp under them' % (6 + n))
        add('crab', 'attack', n, room(mix(rasp(bx, rng, 0.6, 40 + 4 * n, 2), 0.5 * place([(0.05, chirps(rx, rng, 1, 9, 0.1))], 0.7)), 0.7, 0.2),
            [bname, rname], 'a fast rasp (Bile grains at %d a second, band-passed 500-3000 Hz) and a squeal' % (40 + 4 * n))
        add('crab', 'hit', n, room(chirps(rx, rng, 1, 10 + n, 0.1), 0.5, 0.2), [rname], 'one squealing chirp, up %d and gliding' % (10 + n))
        slow = rasp(bx, rng, 1.4, 30, -2)
        slow = tape(slow, 0, glide=-7)
        slow *= np.linspace(1, 0.1, len(slow))
        add('crab', 'death', n, room(slow, 1.4, 0.35), [bname], 'the rasp slowing down to a stop (the tape sliding to -7), fading')

    # ---- nordic: a low harmonic tone ----
    name, x = no
    vowel = x[int(0.45 * SR):int(1.5 * SR)]   # (the held vowel, no consonant)
    for n in range(2):
        rng = np.random.default_rng(500 + n)
        base = tape(freeze(vowel, 4.0, rng=rng), -7 - n)
        octave = tape(freeze(vowel, 8.0, rng=rng), -19 - n)[:len(base)]
        tone = lp(base + 0.5 * octave[:len(base)], 1400)
        t = np.arange(len(tone)) / SR
        a = tone[:int(1.8 * SR)] * ramp(int(1.8 * SR)) ** 1.5
        add('nordic', 'notice', n, room(a, 2.2, 0.5, dark=1600), [name],
            'the held vowel of "Nooooo" frozen into a tone (90 ms grains), %d and %d semitones down, swelling in' % (-7 - n, -19 - n))
        b = tone[:int(1.0 * SR)] * (1 + 0.5 * np.sin(2 * np.pi * 7 * t[:int(1.0 * SR)]))
        b = tape(b, 0, glide=2)
        add('nordic', 'attack', n, room(env(b, 0.03, 0.2), 1.6, 0.4, dark=1600), [name], 'the tone with a quick tremolo, rising two semitones')
        c = tape(tone[:int(0.5 * SR)], 0, glide=-3)
        add('nordic', 'hit', n, room(env(c, 0.005, 0.15), 1.2, 0.35, dark=1600), [name], 'the tone cut short, dropping three semitones')
        d = tape(tone[:int(3.0 * SR)], 0, glide=-5)
        d *= np.linspace(1, 0, len(d)) ** 1.5
        add('nordic', 'death', n, room(env(d, 0.05, 0.5), 2.8, 0.5, dark=1600), [name], 'the tone gliding down a fourth and dying away')

    # ---- cosmic: a glassy ring ----
    glass = [(466.16, 1284.7, 2519.2, 3613.0), (415.3, 1144.6, 2244.3, 3700.0)]   # A sharp / G sharp and the partials of a free bar
    for n in range(2):
        name, x = (see, die)[n]
        exc = hp(x, 1500)
        exc = exc * (np.abs(exc) > np.abs(exc).max() * 0.25)   # only its sharpest edges strike the glass
        fr = glass[n]
        ring = resonators(exc[:int(1.2 * SR)], fr, q=260)
        add('cosmic', 'notice', n, room(env(np.concatenate([ring, np.zeros(SR)]) * ramp(len(ring) + SR) ** 0.7, 0.3, 0.3), 2.4, 0.5, dark=4000), [name],
            'the onsets of the Boss line (high-passed, gated) striking four narrow resonators (%s Hz), swelling' % ', '.join('%.0f' % f for f in fr))
        strike = resonators(np.concatenate([exc[onsets(x)[0]:onsets(x)[0] + int(0.05 * SR)] if onsets(x) else exc[:int(0.05 * SR)], np.zeros(int(1.2 * SR))]), [f * 1.06 for f in fr], q=200)
        add('cosmic', 'attack', n, room(strike, 1.8, 0.4, dark=4000), [name], 'one sharp strike on the resonators, a semitone up')
        tick = resonators(np.concatenate([exc[(onsets(x) or [0])[0]:(onsets(x) or [0])[0] + int(0.03 * SR)] * 3, np.zeros(int(0.5 * SR))]), [f * 2 ** (3 / 12) for f in fr], q=90)
        add('cosmic', 'hit', n, room(tick, 1.0, 0.3, dark=4000), [name], 'a short ting, three semitones up')
        long = resonators(np.concatenate([exc[:int(0.8 * SR)], np.zeros(int(2.5 * SR))]), fr, q=420)
        long = tape(long, 0, glide=-4)
        add('cosmic', 'death', n, room(env(long, 0.01, 0.8), 3.0, 0.55, dark=4000), [name], 'a long ring, its pitch drifting down four semitones as it fades')
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--bundle', default=BUNDLE)
    ap.add_argument('--content', default=os.path.join(PROJECT, 'Content'))
    ap.add_argument('--previews')
    args = ap.parse_args()
    if not os.path.isdir(os.path.join(args.bundle, 'Monsters, Boss & Zombies')):
        print('S47 voices: no bought bundle at %s: left out (the game keeps its stand-in)' % args.bundle)
        return
    folder = os.path.join(args.content, 'Audio', 'Raw', 'sound_design', 'invasion_voices')
    os.makedirs(folder, exist_ok=True)
    rows = []
    reels = {}
    for kind, event, n, y, sources, how in make(args.bundle):
        name = '%s_%s_%d.wav' % (kind, event, n)
        write_wav(os.path.join(folder, name), y)
        lu, hs = measure(np.concatenate([y, np.zeros(SR // 2)])), hiss_db(y)
        rows.append(dict(file=name, kind=kind, event=event, variant=n, seconds=round(len(y) / SR, 2), lufs=round(lu, 1),
                         peak_dbfs=round(20 * np.log10(np.abs(y).max() + 1e-12), 1), hiss_4_12k_under_db=round(hs, 1),
                         sources=sources, how=how))
        print('S47 voices: %-22s %5.2f s %6.1f LUFS  4-12 kHz %5.1f dB under  (%s)' % (name, len(y) / SR, lu, hs, ', '.join(sources)))
        reels.setdefault(kind, []).append(y)
    manifest = dict(note='INVASION-VOICES-20261116: made by Tools/music/invasion_voices.py from Tom\'s bought "Monsters, Boss & Zombies" '
                         '(Function Loops bundle); worked, never raw; not in Git.',
                    rate=SR, events=list(EVENTS), kinds=list(KINDS), rows=rows)
    tmp = os.path.join(folder, 'manifest.json.tmp')
    with open(tmp, 'w', encoding='utf-8') as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
    os.replace(tmp, os.path.join(folder, 'manifest.json'))
    print('S47 voices: %d files and manifest.json in %s' % (len(rows), folder))
    if args.previews:
        os.makedirs(args.previews, exist_ok=True)
        for kind, ys in reels.items():
            gap = np.zeros(int(0.7 * SR))
            reel = np.concatenate([np.concatenate([y, gap]) for y in ys])
            lu = measure(reel)
            reel *= 10 ** ((-16.0 - lu) / 20)
            pk = np.abs(reel).max()
            if pk > 10 ** (-1.5 / 20):
                reel *= 10 ** (-1.5 / 20) / pk
            dst = os.path.join(args.previews, 'stemmer_%s.mp3' % kind)
            r = subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libmp3lame', '-b:a', '160k', dst],
                               input=reel.astype('<f4').tobytes(), capture_output=True)
            if r.returncode != 0:
                sys.exit('S47 voices: reel failed: %s' % r.stderr.decode()[-300:])
            print('S47 voices: listening reel %s (%.1f s, %.1f LUFS before the reel gain)' % (dst, len(reel) / SR, lu))


if __name__ == '__main__':
    main()
