#!/usr/bin/env python3
"""ARRAY-SOUND3-20261124 (Tom, 24 Nov): the array's own sounds, made here from nothing but arithmetic (no recording, no download, no
sample: the licence is ours). Pure Python (wave, math, random), no numpy. Mono, 44.1 kHz, 16 bit, as the night's clips
(Tools/nightsounds/prepare.py): the loud part levelled to -18 dBFS RMS with the peak under -1 dBFS; the loops seamless.

  arraywind0.wav            12 s loop: wind through a reflector's expanded-metal mesh: airy band noise with a few faint whistles
                            in the holes, breathing with gusts (S47ArrayQuick: the nearest dish, by S47Wind's strength)
  arraycreak0..3.wav        one-shots: the steel of a big dish loading and unloading in the wind: a stick-slip groan, a sharp tick
                            with its ring, a long low creak, a double knock (picked at random)
  arrayhum0.wav             10 s loop: a pedestal: low mains hum (60 Hz and its odd harmonics through a tired transformer), a
                            little cooling-fan air with its blade flutter, a faint servo/gearbox whine
  arraychatter0..2.wav      one-shots: a burnt drive relay failing to hold: an irregular fast clatter of its contacts with the
                            coil's 120 Hz buzz between (SKEWED)
  arraywhine0.wav           8 s loop (ARRAY-SOUND4): a dish's drive as it turns: the gear train's whine (a mesh tone near 640 Hz
                            with its harmonics, wavering with the load), the motor's brushes hissing above it, a slow growl
                            under it (on top of the recorded slew, at the nearest turning dish: heard on any speaker)
  arraythunk0..1.wav        one-shots (ARRAY-SOUND4): a dish's brake falling in as it reaches its target: a heavy THUNK (the
                            pedestal's steel knocked low, a sub thump, a short ring), then the contactor dropping out

1986 character: everything through a soft saturation, a tape-ish low-pass near 9 kHz, a high-pass at 40 Hz, a breath of hiss.

  python3 -I Scripts/make-array-sounds.py --make            write the WAVs beside this script (Scripts/arraysounds/)
  python3 -I Scripts/make-array-sounds.py --stage [CONTENT] copy them to CONTENT/Audio/Raw/night/ (default: this project's
                                                            Content), which the game reads at run time (S47Ambience NightClip)
  python3 -I Scripts/make-array-sounds.py --measure [DIR]   duration, peak, RMS and the loop seam of each
The output is the same every run (seeded)."""
import argparse
import math
import os
import random
import shutil
import struct
import sys
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'arraysounds')
RATE = 44100
TARGET_RMS_DB = -18.0
PEAK_DB = -1.0
TAU = 2 * math.pi


# ---- small DSP, sample by sample ----
def lowpass(x, hz):
    a = math.exp(-TAU * hz / RATE)
    y, s = [0.0] * len(x), 0.0
    for i, v in enumerate(x):
        s = (1 - a) * v + a * s
        y[i] = s
    return y


def highpass(x, hz):
    lo = lowpass(x, hz)
    return [v - l for v, l in zip(x, lo)]


def resonator(x, hz, q, gain=1.0):
    # a two-pole band-pass (RBJ), peak gain 1 at hz
    w = TAU * hz / RATE
    alpha = math.sin(w) / (2 * q)
    b0, b2 = alpha, -alpha
    a0, a1, a2 = 1 + alpha, -2 * math.cos(w), 1 - alpha
    b0, b2, a1, a2 = b0 / a0, b2 / a0, a1 / a0, a2 / a0
    y = [0.0] * len(x)
    x1 = x2 = y1 = y2 = 0.0
    for i, v in enumerate(x):
        o = b0 * v + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, v, y1, o
        y[i] = o * gain
    return y


def pink(n, rng):
    # Voss-McCartney-ish: a sum of held randoms at octave rates, then a little white
    rows = [rng.uniform(-1, 1) for _ in range(8)]
    out = [0.0] * n
    for i in range(n):
        k = 0
        c = i
        while c & 1 == 0 and k < 7:
            c >>= 1
            k += 1
        rows[k] = rng.uniform(-1, 1)
        out[i] = (sum(rows) + rng.uniform(-1, 1)) / 9.0
    return out


def analog(x, rng, drive=1.4, hiss=0.0015):
    # the 1986 path: soft saturation, the tape's top rolled off, the rumble out, a breath of hiss
    y = [math.tanh(drive * v) / math.tanh(drive) for v in x]
    y = lowpass(lowpass(y, 9000), 12000)
    y = highpass(y, 40)
    return [v + hiss * rng.uniform(-1, 1) for v in y]


def analog_loop(x, rng, drive=1.4, hiss=0.0015):
    # a loop through the same path, its filters already running from the loop's own end (so the seam stays a seam of nothing)
    return analog(x + x, rng, drive, hiss)[len(x):]


def level(x):
    win = int(RATE * 0.05)
    rms = sorted(math.sqrt(sum(v * v for v in x[i:i + win]) / win) for i in range(0, max(1, len(x) - win), win))
    loud = rms[int(len(rms) * 0.7):] or rms
    now = math.sqrt(sum(v * v for v in loud) / len(loud)) if loud else 0
    if now <= 1e-9:
        return x
    g = 10 ** (TARGET_RMS_DB / 20) / now
    peak = max(abs(v) for v in x) * g
    if peak > 10 ** (PEAK_DB / 20):
        g *= 10 ** (PEAK_DB / 20) / peak
    return [v * g for v in x]


def loop_xfade(x, fade):
    # the tail crossfaded over the head (equal power: the noise is uncorrelated), then dropped: seamless
    n = int(RATE * fade)
    head, body, tail = x[:n], x[n:-n], x[-n:]
    mixed = [tail[i] * math.cos(0.5 * math.pi * i / n) + head[i] * math.sin(0.5 * math.pi * i / n) for i in range(n)]
    return mixed + body


def fades(x, fin, fout):
    n_in, n_out = max(1, int(RATE * fin)), max(1, int(RATE * fout))
    for i in range(min(n_in, len(x))):
        x[i] *= i / n_in
    for i in range(min(n_out, len(x))):
        x[-1 - i] *= i / n_out
    return x


def write(path, x):
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b''.join(struct.pack('<h', int(round(max(-1.0, min(1.0, v)) * 32767))) for v in x))


def read(path):
    with wave.open(path, 'rb') as w:
        n = w.getnframes()
        raw = w.readframes(n)
    return [v / 32768.0 for v in struct.unpack('<%dh' % n, raw)]


# ---- the sounds ----
def wind(rng):
    L, X = 12.0, 2.0
    n = int(RATE * (L + X))
    air = pink(n, rng)
    # the body of the air through the mesh, and three faint whistles in its holes (narrow, their pitch wandering with the gusts)
    body = resonator(air, 700, 0.6)
    hiss = resonator(air, 2600, 0.9, 0.5)
    whistles = [0.0] * n
    for hz, q, g in ((1180, 22, .30), (1730, 30, .22), (2410, 35, .16)):
        wv = resonator(air, hz, q, g)
        whistles = [a + b for a, b in zip(whistles, wv)]
    noise = [b + h + w for b, h, w in zip(body, hiss, whistles)]
    noise = loop_xfade(noise, X)
    m = len(noise)
    # gusts: slow swells, each a whole number of cycles in the loop (so the breath has no seam), the whistles coming up more in them
    out = [0.0] * m
    for i in range(m):
        t = i / RATE
        g = .45 + .25 * math.sin(TAU * t / L + .4) + .18 * math.sin(TAU * 3 * t / L + 1.9) + .12 * math.sin(TAU * 7 * t / L + .2)
        out[i] = noise[i] * max(.08, g) ** 1.6
    return level(analog_loop(out, rng, 1.2))


def creak(rng, kind):
    # a big steel structure loading and unloading: a stick-slip train (its rate rising and falling) ringing the dish's low modes
    dur = (1.6, 0.7, 2.2, 1.1)[kind]
    n = int(RATE * dur)
    ex = [0.0] * n
    if kind in (0, 2):
        t, i = 0.0, 0
        while i < n:
            k = i / n
            rate = (38 + 50 * math.sin(math.pi * k)) if kind == 0 else (14 + 22 * math.sin(math.pi * k) ** 2)
            amp = math.sin(math.pi * k) ** 0.7 * rng.uniform(.6, 1.0)
            ex[i] = amp * rng.choice((-1, 1))
            if i + 1 < n:
                ex[i + 1] = -.5 * ex[i]
            i += max(1, int(RATE / rate * rng.uniform(.8, 1.25)))
    else:
        # a sharp tick (1) or a double knock (3): the bolt slipping in its hole
        for at, amp in ((0.01, 1.0),) if kind == 1 else ((0.01, 1.0), (0.23, .7)):
            j = int(at * RATE)
            for d in range(60):
                if j + d < n:
                    ex[j + d] += amp * (1 - d / 60) * rng.uniform(-1, 1)
    modes = (((183, 18, 1.0), (412, 24, .7), (737, 30, .45), (1260, 40, .3)) if kind != 1
             else ((640, 30, .5), (1490, 60, .8), (2870, 80, .7), (4100, 90, .4)))
    if kind == 2:
        modes = ((96, 14, 1.0), (231, 20, .8), (505, 26, .4), (880, 30, .2))
    out = [0.0] * n
    for hz, q, g in modes:
        r = resonator(ex, hz * rng.uniform(.97, 1.03), q, g)
        out = [a + b for a, b in zip(out, r)]
    out = fades(out, .004, .25)
    return level(fades(analog(out, rng, 1.6), .002, .04))


def hum(rng):
    L, X = 10.0, 2.0
    n = int(RATE * L)
    # the tones: every one a whole number of cycles in the loop, so they need no crossfade (60 Hz, 600 cycles; the whine 1130 Hz)
    tone = [0.0] * n
    for i in range(n):
        t = i / RATE
        v = (math.sin(TAU * 60 * t) * .55 + math.sin(TAU * 120 * t + .4) * .30 + math.sin(TAU * 180 * t + 1.1) * .22
             + math.sin(TAU * 300 * t + .3) * .10 + math.sin(TAU * 420 * t + 2.0) * .05)
        v = math.tanh(1.8 * v) * .6  # the transformer's iron, a little driven
        # the servo's gearbox whine: faint, its pitch wandering a few hertz (an FM whole in the loop), with its second harmonic
        ph = TAU * 1130 * t + 2.6 * math.sin(TAU * t / L) + 1.1 * math.sin(TAU * 3 * t / L + .7)
        v += .045 * math.sin(ph) + .012 * math.sin(2 * ph + .5)
        tone[i] = v
    # the cooling fan: low air with its blade flutter (23 Hz, 230 cycles in the loop), crossfaded as noise
    m = int(RATE * (L + X))
    air = lowpass(lowpass(pink(m, rng), 1400), 2200)
    air = loop_xfade(air, X)
    out = [0.0] * n
    for i in range(n):
        t = i / RATE
        out[i] = tone[i] + air[i] * 1.6 * (.8 + .2 * math.sin(TAU * 23 * t))
    return level(analog_loop(out, rng, 1.3, .001))


def chatter(rng, kind):
    # a contactor failing to hold: its armature slamming in and dropping out, fast and irregular, the coil's buzz between
    dur = (1.4, 2.0, 1.7)[kind]
    n = int(RATE * dur)
    ex = [0.0] * n
    thunk = [0.0] * n
    t = 0.02
    while t < dur - .05:
        burst = rng.random() < (.25, .4, .3)[kind]
        gap = rng.uniform(.012, .028) if burst else rng.uniform(.03, .11)
        j = int(t * RATE)
        amp = rng.uniform(.5, 1.0)
        for d in range(40):
            if j + d < n:
                ex[j + d] += amp * (1 - d / 40) * rng.uniform(-1, 1)
        if j < n:
            thunk[j] += amp
        t += gap
        if rng.random() < .06:
            t += rng.uniform(.12, .3)  # it holds a moment, then lets go again
    out = [0.0] * n
    for hz, q, g in ((1830, 25, .8), (3240, 30, .6), (5100, 35, .35)):
        r = resonator(ex, hz * rng.uniform(.98, 1.02), q, g)
        out = [a + b for a, b in zip(out, r)]
    low = resonator(thunk, 150, 6, 1.4)
    for i in range(n):
        tt = i / RATE
        buzz = .05 * math.copysign(min(1.0, abs(3 * math.sin(TAU * 120 * tt))), math.sin(TAU * 120 * tt))
        out[i] += low[i] + buzz * (.6 + .4 * math.sin(TAU * 1.7 * tt))
    out = fades(out, .003, .08)
    return level(fades(analog(out, rng, 1.8), .002, .04))


def whine(rng):
    L, X = 8.0, 1.5
    n = int(RATE * L)
    out = [0.0] * n
    # the gear mesh: every wobble a whole number of cycles in the loop, the carrier 640 Hz (5120 cycles), so it needs no crossfade
    for i in range(n):
        t = i / RATE
        load = .5 + .5 * math.sin(TAU * 3 * t / L + .6)  # the load coming and going as the dish swings its weight
        ph = TAU * 640 * t + 5.0 * math.sin(TAU * 2 * t / L) + 1.6 * math.sin(TAU * 7 * t / L + 1.3) + .5 * math.sin(TAU * 11 * t)
        v = (.50 * math.sin(ph) + .30 * math.sin(2 * ph + .7) + .17 * math.sin(3 * ph + 1.9) + .09 * math.sin(5 * ph + .2)) * (.75 + .25 * load)
        # the motor's shaft under it: a growl at 80 Hz with its teeth (a pulse train softened)
        g = math.sin(TAU * 80 * t) + .5 * math.sin(TAU * 160 * t + .9) + .3 * math.sin(TAU * 240 * t + 2.2)
        v += .22 * math.tanh(1.5 * g) * (.8 + .2 * math.sin(TAU * 13 * t))
        out[i] = v
    # the brushes: hiss between 2 and 5 kHz, fluttering at the commutator's rate (crossfaded as noise)
    m = int(RATE * (L + X))
    hiss = highpass(lowpass(pink(m, rng), 5200), 1900)
    hiss = loop_xfade(hiss, X)
    for i in range(n):
        t = i / RATE
        out[i] += hiss[i] * 2.4 * (.7 + .3 * math.sin(TAU * 40 * t))
    return level(analog_loop(out, rng, 1.5, .001))


def thunk(rng, kind):
    # the brake's shoe falling onto its drum and the pedestal taking the knock: a sub thump sinking, the steel's low modes rung by a
    # burst, a short higher ring of the housing; 0.14 s later (0.19 s) the contactor dropping out, smaller
    dur = 1.5
    n = int(RATE * dur)
    ex = [0.0] * n
    hits = ((.012, 1.0), ((.15, .20)[kind], .42), ((.30, .38)[kind], .12))
    for at, amp in hits:
        j = int(at * RATE)
        for d in range(220):
            if j + d < n:
                ex[j + d] += amp * (1 - d / 220) ** 2 * rng.uniform(-1, 1)
    k = (1.0, .92)[kind]
    # the steel's modes, each rung by every hit and dying at its own rate (the low ones long, the housing's ring short)
    modes = [(96 * k, .20, 1.0), (148 * k, .17, .85), (236 * k, .13, .65), (410 * k, .09, .40), (890 * k, .05, .20), (1460 * k, .035, .12)]
    modes = [(hz * rng.uniform(.98, 1.02), tau, g, rng.uniform(0, TAU)) for hz, tau, g in modes]
    click = highpass(lowpass(ex, 3200), 700)
    out = [0.0] * n
    for i in range(n):
        t = i / RATE
        v = 0.0
        for at, amp in hits:
            if t >= at:
                u = t - at
                for hz, tau, g, ph in modes:
                    v += amp * g * math.sin(TAU * hz * u + ph) * math.exp(-u / tau) * min(1.0, u / .002)
                # the thump under it: 62 Hz sinking to 40 as it dies (felt more than heard; the knock above carries on small speakers)
                v += amp * .55 * math.sin(TAU * (40 * u + 22 * .09 * (1 - math.exp(-u / .09)))) * math.exp(-u / .16)
        out[i] = v + click[i] * 1.6
    out = fades(out, .001, .25)
    return level(fades(analog(out, rng, 2.0), .001, .2))


def make():
    os.makedirs(OUT, exist_ok=True)
    rng = random.Random(1986)
    files = {'arraywind0': wind(rng), 'arrayhum0': hum(rng)}
    for k in range(4):
        files['arraycreak%d' % k] = creak(rng, k)
    for k in range(3):
        files['arraychatter%d' % k] = chatter(rng, k)
    # (ARRAY-SOUND4: made last, from their own seed, so the files above stay the same to the sample)
    rng4 = random.Random(19861124)
    files['arraywhine0'] = whine(rng4)
    for k in range(2):
        files['arraythunk%d' % k] = thunk(rng4, k)
    for name, x in files.items():
        write(os.path.join(OUT, name + '.wav'), x)
        print('S47: array sound %s: %.2f s' % (name, len(x) / RATE))


def measure(folder):
    for name in sorted(os.listdir(folder)):
        if not name.endswith('.wav'):
            continue
        x = read(os.path.join(folder, name))
        peak = max(abs(v) for v in x)
        rms = math.sqrt(sum(v * v for v in x) / len(x))
        # the loop seam: the step from the last sample to the first, against the typical step inside
        steps = sorted(abs(x[i + 1] - x[i]) for i in range(0, len(x) - 1, 7))
        typical = steps[len(steps) // 2] or 1e-9
        seam = abs(x[0] - x[-1])
        print('%-20s %6.2f s  peak %6.1f dBFS  rms %6.1f dBFS  seam step %.4f (median step %.4f)' % (
            name, len(x) / RATE, 20 * math.log10(max(peak, 1e-9)), 20 * math.log10(max(rms, 1e-9)), seam, typical))


def stage(content):
    dest = os.path.join(content, 'Audio', 'Raw', 'night')
    os.makedirs(dest, exist_ok=True)
    names = [n for n in sorted(os.listdir(OUT)) if n.endswith('.wav')] if os.path.isdir(OUT) else []
    if not names:
        sys.exit('S47: array sounds: none in %s (run --make first)' % OUT)
    for name in names:
        shutil.copyfile(os.path.join(OUT, name), os.path.join(dest, name))
    print('S47: array sounds staged: %d in %s' % (len(names), dest))


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--make', action='store_true')
    ap.add_argument('--stage', nargs='?', const=os.path.join(os.path.dirname(HERE), 'Content'))
    ap.add_argument('--measure', nargs='?', const=OUT)
    a = ap.parse_args()
    if a.make:
        make()
    if a.stage:
        stage(a.stage)
    if a.measure:
        measure(a.measure)
    if not (a.make or a.stage or a.measure):
        ap.print_help()
