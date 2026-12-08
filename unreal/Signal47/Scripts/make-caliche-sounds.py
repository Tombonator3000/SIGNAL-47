#!/usr/bin/env python3
"""CALICHE-SOUNDS-20261208 (Tom, 8 Dec: «ordentlig butikk-ding-ding når en kunde kommer inn, biler som tuter når de vil ha bensin»):
the Night Shift station's own sounds, made here from nothing but arithmetic (no recording, no download, no sample: the licence is
ours). Pure Python (wave, math, random), no numpy. Mono, 44.1 kHz, 16 bit, as the night's clips (Scripts/make-array-sounds.py): the
loud part levelled to -18 dBFS RMS with the peak under -1 dBFS; the loops seamless. Physical models, not sine beeps: each struck
metal part is a sum of its own inharmonic modes, each dying at its own rate; the engine is a train of exhaust pulses through pipes.

  shopchime0.wav        the shop door's electromechanical chime (a NuTone-style two-bar chime over the door): a solenoid plunger
                        strikes the high tone bar as the door opens, its spring throws it back onto the low bar: ding-dong (E5, C5;
                        free-free bar modes 1 : 2.756 : 5.404 : 8.933, the plunger's knock under each)
  shopchimeout0.wav     the same chime, one soft strike of the high bar alone (the door closing behind someone leaving)
  hosebell0.wav         a service-station driveway bell: the air hose across the lane closes a pneumatic switch and a single-stroke
                        bell (a 4-inch steel gong) is struck once per axle; the game rings it as each axle crosses (ding ... ding)
  v8idle0.wav           6 s loop: a late-1970s American V8 idling in drive (640 rpm, cross-plane firing order 1-8-4-3-6-5-7-2, the
                        two banks' uneven pulses through their own pipes and a chambered muffler, a little lope, valve tick, fan)
  v8in0.wav             the same engine rolling in on a whiff of throttle, coasting down to idle, tyres on concrete, a brake squeak
  v8out0.wav            the same engine pulling away: a blip, first gear wound up, the shift, second gear, fading off
  carhorntap0.wav       a GM dual-tone horn (two diaphragm buzzers, about F#4 and A#4 with their trumpets' formant): one short tap
  carhornlong0.wav      the same horn, impatient: a short blast and a long one
  nozzleclick0.wav      a fuel nozzle's automatic shut-off: the latch snapping out (the cast body's ring), the lever dropping, the
                        last of the flow gurgling off
  tillbell0.wav         a mechanical cash register: two keys, the crank, the drawer's bell (a small single-stroke dome) and the
                        drawer running out on its rollers to its stop
  counterbell0.wav      a desk call bell on the counter (a steel dome on a plunger), rung by the customer waiting at the till
  coolerhum0.wav        10 s loop: the cooler's compressor (a 60 Hz motor: 120 Hz and its harmonics through the cabinet) and its
                        condenser fan (blade pass and air)

  python3 -I Scripts/make-caliche-sounds.py --make            write the WAVs beside this script (Scripts/calichesounds/)
  python3 -I Scripts/make-caliche-sounds.py --stage [CONTENT] copy them to CONTENT/Audio/Raw/night/ (default: this project's
                                                              Content), which the game reads at run time (FS47Ambience::NightClip)
  python3 -I Scripts/make-caliche-sounds.py --measure [DIR]   duration, peak, RMS, DC and the loop seam of each
  python3 -I Scripts/make-caliche-sounds.py --make --listen DIR   also write, for listening only (never staged), DIR/hosebell-two-
                                                              axles.wav and DIR/car-visit.wav (in, idle with both horns, out)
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
OUT = os.path.join(HERE, 'calichesounds')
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


def add(a, b, g=1.0):
    return [u + g * v for u, v in zip(a, b)]


def analog(x, rng, drive=1.4, hiss=0.0012, top=9000):
    # the 1986 path: soft saturation, the top rolled off, the rumble out, a breath of hiss
    y = [math.tanh(drive * v) / math.tanh(drive) for v in x]
    y = lowpass(lowpass(y, top), top * 1.3)
    y = highpass(y, 35)
    return [v + hiss * rng.uniform(-1, 1) for v in y]


def analog_loop(x, rng, drive=1.4, hiss=0.0012, top=9000):
    # a loop through the same path, its filters already running from the loop's own end (the seam stays a seam of nothing)
    return analog(x + x, rng, drive, hiss, top)[len(x):]


def level(x, rms_db=TARGET_RMS_DB):
    win = int(RATE * 0.05)
    rms = sorted(math.sqrt(sum(v * v for v in x[i:i + win]) / win) for i in range(0, max(1, len(x) - win), win))
    loud = rms[int(len(rms) * 0.7):] or rms
    now = math.sqrt(sum(v * v for v in loud) / len(loud)) if loud else 0
    if now <= 1e-9:
        return x
    g = 10 ** (rms_db / 20) / now
    peak = max(abs(v) for v in x) * g
    if peak > 10 ** (PEAK_DB / 20):
        g *= 10 ** (PEAK_DB / 20) / peak
    return [v * g for v in x]


def loop_xfade(x, fade):
    # the tail crossfaded over the head (equal power: the noise is uncorrelated), then dropped: seamless
    n = int(RATE * fade)
    head, body, tail = x[:n], x[n:-n], x[-n:]
    return [tail[i] * math.cos(0.5 * math.pi * i / n) + head[i] * math.sin(0.5 * math.pi * i / n) for i in range(n)] + body


def dc_out(x):
    m = sum(x) / len(x)
    return [v - m for v in x]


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


def modal(n, at, modes, amp, rng, onset=0.0006):
    # one strike: each mode (Hz, decay tau s, gain) rung at time at, split in two a hair apart (the part is never quite round: it
    # beats slowly), with the strike's own short onset
    out = [0.0] * n
    i0 = int(at * RATE)
    for hz, tau, g in modes:
        if hz >= RATE * 0.45:
            continue
        split = hz * rng.uniform(0.0004, 0.0012)
        for f, share in ((hz - split, 0.55), (hz + split, 0.45)):
            ph = rng.uniform(0, TAU)
            w = TAU * f / RATE
            k = math.exp(-1.0 / (tau * RATE))
            e = amp * g * share
            for i in range(i0, n):
                u = i - i0
                if e < 1e-6:
                    break
                out[i] += e * math.sin(w * u + ph) * min(1.0, u / (onset * RATE))
                e *= k
    return out


def knock(n, at, amp, rng, bright=2600, dur=0.006):
    # the hammer or plunger meeting the metal: a short filtered burst
    out = [0.0] * n
    i0 = int(at * RATE)
    m = int(dur * RATE)
    for j in range(m):
        if i0 + j < n:
            out[i0 + j] = amp * rng.uniform(-1, 1) * (1 - j / m) ** 2
    return add(resonator(out, bright, 1.2), lowpass(out, 500), 0.6)


# ---- the door chime ----
BAR = (1.0, 2.756, 5.404, 8.933)  # a free-free bar's modes


def bar_modes(f, tau):
    return [(f * r, t, g) for r, t, g in zip(BAR, (tau, tau * .33, tau * .12, tau * .06), (1.0, .38, .16, .07))] + [(f * 2.0, tau * .5, .05)]


def shop_chime(rng):
    dur = 3.4
    n = int(RATE * dur)
    hi, lo = 659.3, 523.3  # E5 then C5, the major third every 1970s shop door rang
    x = modal(n, 0.0, bar_modes(hi, 1.5), 1.0, rng)
    x = add(x, modal(n, 0.42, bar_modes(lo, 1.8), 0.92, rng))
    x = add(x, knock(n, 0.0, .5, rng, 2200))
    x = add(x, knock(n, 0.42, .42, rng, 1900))
    # the plunger's body: a dull thump in the chime's box as it is thrown and caught
    x = add(x, resonator(knock(n, 0.003, .9, rng, 300, .012), 210, 3.0), .5)
    return level(fades(analog(x, rng, 1.2), .0005, .4))


def shop_chime_out(rng):
    dur = 2.4
    n = int(RATE * dur)
    x = modal(n, 0.0, bar_modes(659.3, 1.3), .7, rng)
    x = add(x, knock(n, 0.0, .25, rng, 2000))
    return level(fades(analog(x, rng, 1.1), .0005, .35), -21.0)


# ---- the driveway bell ----
def hose_bell_strike(n, at, rng, amp=1.0):
    # a small steel gong: its partials (the dome's inharmonic modes) over a hum note, struck hard by the single-stroke hammer
    f = 1170.0
    modes = [(f * .52, .9, .18), (f, 1.05, 1.0), (f * 2.33, .55, .55), (f * 2.97, .42, .38), (f * 4.12, .26, .22),
             (f * 5.47, .16, .14), (f * 6.9, .09, .08)]
    x = modal(n, at, modes, amp, rng, onset=.0003)
    return add(x, knock(n, at, .6 * amp, rng, 4200, .004))


def hose_bell(rng):
    n = int(RATE * 1.6)
    x = hose_bell_strike(n, 0.0, rng)
    # the hammer bouncing once off the gong (single-stroke bells chatter a hair)
    x = add(x, hose_bell_strike(n, 0.028, rng, .18))
    return level(fades(analog(x, rng, 1.3, top=11000), .0003, .3))


# ---- the engine ----
FIRING = (1, 8, 4, 3, 6, 5, 7, 2)  # GM small and big block, every 90 degrees of crank
PULSE_PEAK = max(lowpass(lowpass([1.0] + [0.0] * 400, 380), 520))  # one pulse's own peak (the pulses are made 1 high)


def engine(rpm_at, dur, rng, load_at=lambda t: 0.0, seed=7, periodic_cycles=None):
    """Exhaust pulses of a cross-plane V8 at rpm_at(t), each bank through its own pipe, both into a chambered muffler. load_at(t)
    0..1: throttle (louder, brighter pulses, more intake roar). periodic_cycles: the per-cycle variation repeats every that many
    cycles (a loop)."""
    n = int(RATE * dur)
    crng = random.Random(seed)
    cyl_gain = {c: crng.uniform(.74, 1.22) for c in range(1, 9)}  # (a tired engine: no two cylinders alike)
    banks = ([0.0] * n, [0.0] * n)
    ticks = [0.0] * n
    phase = 0.0  # in engine cycles (two revolutions)
    cycle_var = {}
    last_slot = -1
    for i in range(n):
        t = i / RATE
        rpm = rpm_at(t)
        phase += rpm / 120.0 / RATE
        slot = int(phase * 8)
        if slot != last_slot:
            last_slot = slot
            cyc = slot // 8
            key = cyc % periodic_cycles if periodic_cycles else cyc
            if key not in cycle_var:
                v = random.Random(seed * 1000003 + key)
                cycle_var[key] = [v.uniform(.9, 1.08) * (0.74 if v.random() < .06 else 1.0) for _ in range(8)]
            cyl = FIRING[slot % 8]
            load = load_at(t)
            a = cyl_gain[cyl] * cycle_var[key][slot % 8] * (0.55 + 1.1 * load)
            frac = phase * 8 - slot
            back = frac / (rpm / 120.0 * 8 / RATE) if rpm > 0 else 0
            j = max(0, i - int(back))
            b = banks[0 if cyl % 2 else 1]
            b[j] += a
            # the valve train: two clicks per firing (intake and exhaust), small
            k = min(n - 1, j + int(RATE * 0.004))
            ticks[k] += 4.5 * crng.uniform(.6, 1.0)
    out = [0.0] * n
    # the near bank's pipe louder than the far one's (heard from beside the car): the banks' uneven beats are the V8's burble
    for b, (p1, p2), bank_gain in zip(banks, ((98, 205), (121, 247)), (1.0, .6)):
        # the pressure pulse (a critically damped shape about 1.6 ms long), then its pipe's two resonances
        s = [v * bank_gain / PULSE_PEAK for v in lowpass(lowpass(b, 380), 520)]
        out = add(out, add(resonator(s, p1, 2.2, 3.0), resonator(s, p2, 3.0, 1.6)))
        out = add(out, s, 2.2)
    # the chambered muffler: a fat low hump and the rest rolled off
    mufl = add(resonator(out, 64, 1.6, .9), lowpass(lowpass(out, 520), 900))
    # throttle: the intake's roar (noise shaped by the pulses) and a harder edge
    roar = [rng.uniform(-1, 1) * (0.08 + 0.35 * load_at(i / RATE)) for i in range(n)]
    roar = resonator(roar, 780, 1.1)
    tick = resonator(highpass(ticks, 2500), 3600, 2.0, 1.0)
    # the fan and belts: a faint blade tone at 7 blades on the crank, and the alternator's whine
    fan = [0.0] * n
    ph1 = ph2 = 0.0
    for i in range(n):
        rpm = rpm_at(i / RATE)
        ph1 += TAU * rpm / 60 * 7 / RATE
        ph2 += TAU * rpm / 60 * 2.6 * 12 / RATE
        fan[i] = .04 * math.sin(ph1) + .01 * math.sin(ph2)
    x = add(add(add(mufl, roar), tick, .6), fan)
    if os.environ.get('S47_CALICHE_DEBUG'):
        def r(v):
            return 20 * math.log10(max(1e-9, math.sqrt(sum(u * u for u in v) / len(v))))
        print('  engine parts (dB rms): muffler %.1f  roar %.1f  tick %.1f  fan %.1f' % (r(mufl), r(roar), r([.6 * u for u in tick]), r(fan)))
    return dc_out(x)


def v8_idle(rng):
    L = 6.0
    base = 640.0  # 640 rpm: 5 1/3 cycles a second, 32 in the loop

    def rpm(t):
        return base + 9 * math.sin(TAU * 2 * t / L + .3) + 5 * math.sin(TAU * 5 * t / L + 1.1)
    x = engine(rpm, L * 2, rng, seed=78, periodic_cycles=32)
    # the second half: the filters warmed by a whole loop before it (so the end runs into the start)
    x = x[int(L * RATE):int(L * RATE) + int(L * RATE)]
    return level(analog(x + x, rng, 1.6, top=7000)[len(x):])


def tyres(n, rng, speed_at):
    # tyres rolling on old concrete and grit: a low rumble with the grit's crackle in it
    out = [0.0] * n
    for i in range(n):
        out[i] = rng.uniform(-1, 1) * speed_at(i / RATE) * (12.0 if rng.random() > .002 else 60.0)
    out = resonator(lowpass(out, 900), 240, .8, 1.0)
    return out


def v8_in(rng):
    dur = 4.8

    def rpm(t):
        # a whiff of throttle up the drive, then off it, coasting down to idle as it stops
        if t < 1.0:
            return 900 + 80 * t
        return 640 + 340 * math.exp(-(t - 1.0) / 1.0)

    def load(t):
        return .35 * max(0.0, 1 - t / 1.2)

    def speed(t):
        return .05 * max(0.0, 1 - t / 4.1)
    x = engine(rpm, dur, rng, load, seed=78)
    n = len(x)
    x = add(x, tyres(n, rng, speed))
    # the brakes as it stops: a short squeal of the drums
    sq = [0.0] * n
    for i in range(int(3.55 * RATE), int(4.05 * RATE)):
        u = (i / RATE - 3.55) / .5
        sq[i] = .05 * math.sin(TAU * (2350 + 60 * u) * i / RATE) * math.sin(math.pi * u) ** 2
    x = add(x, sq)
    return level(fades(analog(x, rng, 1.6, top=7000), .25, .5))


def v8_out(rng):
    dur = 7.4

    def rpm(t):
        if t < .35:
            return 640
        if t < 2.6:  # first gear, wound up
            return 640 + 1150 * (1 - math.exp(-(t - .35) / .9))
        return 1250 + 420 * (1 - math.exp(-(t - 2.6) / 1.6))  # the shift: down, then second gear pulling

    def load(t):
        if t < .35:
            return 0.0
        if t < 2.6:
            return .8
        return .55

    def speed(t):
        return .07 * min(1.0, max(0.0, (t - .5) / 3.0))
    x = engine(rpm, dur, rng, load, seed=78)
    x = add(x, tyres(len(x), rng, speed))
    x = analog(x, rng, 1.8, top=7000)
    # leaving: it goes off down the road (the game's panner follows the car to the lane's end; the rest dies here)
    for i in range(len(x)):
        t = i / RATE
        if t > 4.2:
            x[i] *= max(0.0, 1 - (t - 4.2) / 3.2) ** 1.5
    return level(fades(x, .25, .1))


# ---- the horn ----
def horn(rng, blasts):
    """A GM dual-tone horn: two electromagnetic diaphragm buzzers, each a rasping pulse train (the diaphragm slapping its stop), through
    its trumpet (a high-pass and a broad formant near 2 kHz). blasts: (start s, length s)."""
    end = max(a + d for a, d in blasts) + .25
    n = int(RATE * end)
    out = [0.0] * n
    for f0, g in ((371.0, 1.0), (466.0, .85)):
        ph = rng.uniform(0, 1)
        for i in range(n):
            t = i / RATE
            env, since = 0.0, 0.0
            for a, d in blasts:
                if a <= t < a + d + .06:
                    u = t - a
                    e = min(1.0, u / .018) * (1.0 if u < d else max(0.0, 1 - (u - d) / .05))
                    if e > env:
                        env, since = e, u
            if env <= 0:
                continue
            # the pitch starts a hair high and sags as the battery takes the load; the diaphragm is never quite steady
            f = f0 * (1 + .012 * math.exp(-since / .05)) * (1 + .002 * math.sin(TAU * 6.3 * t))
            ph = (ph + f / RATE) % 1.0
            # an asymmetric slap: a narrow pulse with a ringing tail inside each period
            p = ph
            v = (1.0 if p < .18 else -.22) + .35 * math.sin(TAU * p * 3) * math.exp(-p * 4)
            out[i] += g * env * v
    out = highpass(highpass(out, 260), 260)
    bright = add(resonator(out, 1900, 1.1, 1.4), resonator(out, 3100, 2.0, .6))
    x = add(lowpass(out, 2400), bright, .8)
    return level(fades(analog(dc_out(x), rng, 2.2, top=8000), .002, .05))


# ---- the nozzle and the till ----
def nozzle_click(rng):
    n = int(RATE * .7)
    body = [(2310, .035, 1.0), (3870, .022, .7), (6120, .012, .45), (1180, .05, .35)]
    x = modal(n, .0, body, .8, rng, onset=.0002)
    x = add(x, knock(n, .0, 1.0, rng, 3000, .003))
    # the lever dropping onto its guard, 70 ms later
    x = add(x, modal(n, .07, [(1640, .03, 1.0), (2950, .02, .5)], .35, rng, onset=.0002))
    x = add(x, knock(n, .07, .4, rng, 1800, .003))
    # a low thunk in the hose as the flow stops, and the last of it gurgling off
    th = knock(n, .002, 1.0, rng, 180, .02)
    x = add(x, resonator(th, 140, 2.0, 1.0), .8)
    gur = [0.0] * n
    for i in range(int(.04 * RATE), int(.45 * RATE)):
        u = i / RATE - .04
        gur[i] = rng.uniform(-1, 1) * .08 * math.exp(-u / .1) * (.6 + .4 * math.sin(TAU * 23 * u))
    x = add(x, resonator(gur, 650, 3.0, 1.0))
    return level(fades(analog(dc_out(x), rng, 1.5), .0002, .12))


def till_bell(rng):
    n = int(RATE * 1.5)
    x = [0.0] * n
    # two keys going down (sheet steel levers on their stops)
    for at in (0.0, .11):
        x = add(x, modal(n, at, [(1450, .02, 1.0), (2760, .014, .6)], .32, rng, onset=.0002))
        x = add(x, knock(n, at, .35, rng, 2400, .003))
    # the crank thrown: the drawer's bell (a small single-stroke dome), and the drawer running out on its rollers
    at = .26
    f = 2280.0
    bell = [(f * .62, .5, .15), (f, .62, 1.0), (f * 2.41, .3, .45), (f * 3.1, .2, .3), (f * 4.5, .1, .15)]
    x = add(x, modal(n, at, bell, .9, rng, onset=.0003))
    x = add(x, knock(n, at, .5, rng, 4500, .003))
    roll = [0.0] * n
    for i in range(int((at + .02) * RATE), int((at + .30) * RATE)):
        u = i / RATE - at - .02
        roll[i] = rng.uniform(-1, 1) * .5 * (.5 + .5 * math.sin(TAU * 38 * u)) * min(1.0, u / .03)
    x = add(x, resonator(lowpass(roll, 1500), 420, 1.0, 1.0))
    # the drawer hitting its stop
    stop = knock(n, at + .30, 1.0, rng, 260, .015)
    x = add(x, resonator(stop, 180, 2.0, 1.0), .7)
    x = add(x, modal(n, at + .30, [(820, .06, 1.0), (1730, .03, .5)], .25, rng))
    return level(fades(analog(dc_out(x), rng, 1.4), .0002, .3))


def counter_bell(rng):
    # a desk call bell on the counter: the customer's palm on its plunger, the hammer on a nickel-plated steel dome that rings on
    n = int(RATE * 2.6)
    f = 1730.0
    dome = [(f * .58, 1.2, .12), (f, 1.6, 1.0), (f * 2.21, .8, .5), (f * 2.83, .55, .35), (f * 3.96, .3, .2), (f * 5.2, .16, .1)]
    x = modal(n, .012, dome, 1.0, rng, onset=.0003)
    x = add(x, knock(n, .012, .35, rng, 5200, .003))
    # the palm on the plunger, the bell's base knocking the counter
    x = add(x, resonator(knock(n, 0.0, .8, rng, 350, .012), 240, 2.0), .5)
    return level(fades(analog(dc_out(x), rng, 1.2, top=11000), .0003, .4))


# ---- the cooler ----
def cooler_hum(rng):
    L = 10.0
    n = int(RATE * L)
    out = [0.0] * n
    # the compressor: a 60 Hz induction motor's 120 Hz pull on the cabinet and its harmonics (each a whole number of cycles in the loop)
    parts = [(120, .5), (240, .32), (360, .16), (480, .1), (600, .05), (60, .08), (180, .06)]
    phs = [rng.uniform(0, TAU) for _ in parts]
    for i in range(n):
        t = i / RATE
        w = 1 + .06 * math.sin(TAU * 3 * t / L) + .03 * math.sin(TAU * 7 * t / L + .5)  # the load breathing
        v = 0.0
        for (hz, g), p in zip(parts, phs):
            v += g * math.sin(TAU * hz * t + p)
        out[i] = v * w
    # the condenser fan: 5 blades at about 1550 rpm (blade pass 130 Hz, a whole number in the loop) and the air through the grille
    X = 1.5
    air = [rng.uniform(-1, 1) for _ in range(n + int(X * RATE))]
    air = loop_xfade(add(resonator(air, 900, .7, .5), resonator(air, 2600, 1.0, .25)), X)
    for i in range(n):
        t = i / RATE
        air[i] *= .35 * (1 + .25 * math.sin(TAU * 130 * t))
    x = add(out, air, .9)
    # (the noise's ends crossfaded through the loop's own filters)
    return level(analog_loop(dc_out(x), rng, 1.3, top=6000), -20.0)


def make(listen=None):
    os.makedirs(OUT, exist_ok=True)
    rng = random.Random(19861208)
    files = {
        'shopchime0': shop_chime(rng),
        'shopchimeout0': shop_chime_out(rng),
        'hosebell0': hose_bell(rng),
        'v8idle0': v8_idle(rng),
        'v8in0': v8_in(rng),
        'v8out0': v8_out(rng),
        'carhorntap0': horn(rng, [(0.0, .17)]),
        'carhornlong0': horn(rng, [(0.0, .26), (.46, 1.25)]),
        'nozzleclick0': nozzle_click(rng),
        'tillbell0': till_bell(rng),
        'coolerhum0': cooler_hum(rng),
        'counterbell0': counter_bell(rng),
    }
    for name, x in files.items():
        write(os.path.join(OUT, name + '.wav'), x)
        print('S47: caliche sound %s: %.2f s' % (name, len(x) / RATE))
    if not listen:
        return
    os.makedirs(listen, exist_ok=True)
    # for listening only: the hose bell as the two axles cross (0.87 s apart at the fleet car's 3.35 m/s), the car's whole visit
    b = files['hosebell0']
    gap = int(.87 * RATE)
    two = [0.0] * (gap + len(b))
    for k, v in enumerate(b):
        two[k] += v * .9
        two[gap + k] += v * .9
    write(os.path.join(listen, 'hosebell-two-axles.wav'), two)
    vin, idle, vout = files['v8in0'], files['v8idle0'], files['v8out0']
    visit = list(vin)
    for _ in range(2):
        visit += idle
    tap, lng = files['carhorntap0'], files['carhornlong0']
    at = int(len(vin) * .6) + len(idle) // 2
    for k, v in enumerate(tap):
        visit[at + k] += .8 * v
    at2 = len(vin) + int(1.4 * len(idle))
    for k, v in enumerate(lng):
        visit[at2 + k] += .8 * v
    visit += vout
    write(os.path.join(listen, 'car-visit.wav'), level(visit))


def measure(folder):
    for name in sorted(os.listdir(folder)):
        if not name.endswith('.wav'):
            continue
        x = read(os.path.join(folder, name))
        peak = max(abs(v) for v in x)
        rms = math.sqrt(sum(v * v for v in x) / len(x))
        dc = sum(x) / len(x)
        steps = sorted(abs(x[i + 1] - x[i]) for i in range(0, len(x) - 1, 7))
        typical = steps[len(steps) // 2] or 1e-9
        seam = abs(x[0] - x[-1])
        print('%-20s %6.2f s  peak %6.1f dBFS  rms %6.1f dBFS  dc %+.5f  seam step %.4f (median step %.4f)' % (
            name, len(x) / RATE, 20 * math.log10(max(peak, 1e-9)), 20 * math.log10(max(rms, 1e-9)), dc, seam, typical))


def stage(content):
    dest = os.path.join(content, 'Audio', 'Raw', 'night')
    os.makedirs(dest, exist_ok=True)
    names = [n for n in sorted(os.listdir(OUT)) if n.endswith('.wav')] if os.path.isdir(OUT) else []
    if not names:
        sys.exit('S47: caliche sounds: none in %s (run --make first)' % OUT)
    for name in names:
        shutil.copyfile(os.path.join(OUT, name), os.path.join(dest, name))
    print('S47: caliche sounds staged: %d in %s' % (len(names), dest))


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--make', action='store_true')
    ap.add_argument('--listen', metavar='DIR')
    ap.add_argument('--stage', nargs='?', const=os.path.join(os.path.dirname(HERE), 'Content'))
    ap.add_argument('--measure', nargs='?', const=OUT)
    a = ap.parse_args()
    if a.make:
        make(a.listen)
    if a.stage:
        stage(a.stage)
    if a.measure:
        measure(a.measure)
    if not (a.make or a.stage or a.measure):
        ap.print_help()
