#!/usr/bin/env python3
"""ALIEN-VOICES-20261118: the made alien voices, copied from S47AlienVoice.cpp (keep in step), for listening without Unreal.

python3 alien_voice.py <dir>       writes one WAV per clip (48 kHz, PCM16 mono) and prints rms, peak and where the energy sits
python3 alien_voice.py --check     renders them and fails when one is silent, clips, or has lost its character (the same limits
                                   as S47AlienVoice::SelfTest), and when an appearance (ES47Appearance) is not wired: a body must be
                                   handed to the voices in S47FieldRadio.cpp, a moment must be played (S47AlienVoice::Moment) by
                                   the system that presents it, and the voices must be stepped and the set's bleed asked for

Standard library only. The game makes the same sounds in code (no files needed); this is the ear's copy.
"""
import math, os, struct, sys

RATE = 48000
TWO_PI = 2.0 * math.pi


class Rng:
    """S47AlienKinds' xorshift, the same draws on every machine."""
    def __init__(self, seed):
        self.s = seed & 0xffffffff or 0x9e3779b9
        for _ in range(4):
            self.next()

    def next(self):
        s = self.s
        s ^= (s << 13) & 0xffffffff
        s ^= s >> 17
        s ^= (s << 5) & 0xffffffff
        self.s = s
        return float(s & 0xffffff) / 16777216.0

    def range(self, a, b):
        return a + (b - a) * self.next()

    def noise(self):
        return 2.0 * self.next() - 1.0


class Band:
    """RBJ band-pass (0 dB peak), as the C++ FBand."""
    def __init__(self, fc, q):
        self.x1 = self.x2 = self.y1 = self.y2 = 0.0
        self.tune(fc, q)

    def tune(self, fc, q):
        w = TWO_PI * min(fc, RATE * 0.45) / RATE
        al = math.sin(w) / (2.0 * q)
        a0 = 1.0 + al
        self.b0, self.b2 = al / a0, -al / a0
        self.a1, self.a2 = -2.0 * math.cos(w) / a0, (1.0 - al) / a0

    def __call__(self, x):
        y = self.b0 * x + self.b2 * self.x2 - self.a1 * self.y1 - self.a2 * self.y2
        self.x2, self.x1, self.y2, self.y1 = self.x1, x, self.y1, y
        return y


def smooth(x):
    x = min(1.0, max(0.0, x))
    return x * x * (3.0 - 2.0 * x)


def hump(u):
    """0 at both ends, 1 in the middle (sin^2)."""
    return math.sin(math.pi * u) ** 2 if 0.0 <= u <= 1.0 else 0.0


def level(out, peak):
    p = max((abs(v) for v in out), default=0.0)
    if p > 1e-9:
        k = peak / p
        for i in range(len(out)):
            out[i] *= k
    return out


# ---- the small grey ones: short wet breaths through a small nose, and the chitter ----

def grey_breath(seed):
    """A loop of 6.4 s: quick shallow breaths, uneven, one held now and then. Silent at both ends, so it loops."""
    r = Rng(seed)
    n = int(RATE * 6.4)
    out = [0.0] * n
    t = 0.25
    while t < 6.4 - 1.3:
        ins, gap, outs = r.range(0.30, 0.46), r.range(0.04, 0.09), r.range(0.38, 0.62)
        fi, fo = r.range(2300.0, 2900.0), r.range(1300.0, 1700.0)
        bi, bo = Band(fi, 1.3), Band(fo, 0.9)
        whistle = r.range(2850.0, 3300.0)
        a = r.range(0.7, 1.0)
        i0, i1 = int(t * RATE), int((t + ins) * RATE)
        for i in range(i0, min(i1, n)):
            u = (i - i0) / max(1, i1 - i0)
            e = hump(u) * a
            out[i] += e * (bi(r.noise()) * 1.4 + 0.05 * math.sin(TWO_PI * whistle * i / RATE))
        o0, o1 = int((t + ins + gap) * RATE), int((t + ins + gap + outs) * RATE)
        for i in range(o0, min(o1, n)):
            u = (i - o0) / max(1, o1 - o0)
            e = (math.sin(math.pi * min(1.0, u / 0.25) / 2.0) ** 2) * (1.0 - u) ** 1.5 * a
            flutter = 1.0 + 0.35 * math.sin(TWO_PI * 24.0 * i / RATE)
            out[i] += e * flutter * bo(r.noise()) * 1.2
        t += ins + gap + outs
        if r.next() < 0.3:  # a wet click of the lips after it
            tick(out, r, t + 0.02, r.range(3800.0, 4600.0), 0.25, 0.0025)
        t += r.range(1.0, 1.4) if r.next() < 0.2 else r.range(0.22, 0.62)
    return level(out, 0.5)


def tick(out, r, at, fc, amp, tau):
    """One dry click: a little noise through a narrow band, gone in a few milliseconds."""
    b = Band(fc, 6.0)
    i0 = int(at * RATE)
    for k in range(int(tau * 8 * RATE)):
        i = i0 + k
        if i >= len(out):
            break
        x = r.noise() if k < int(0.0006 * RATE) else 0.0
        out[i] += amp * 9.0 * b(x) * math.exp(-k / (tau * RATE))


def grey_chitter(seed):
    """1.4 s: a run of small clicks that quickens and slows again, and ends higher, as if it asked."""
    r = Rng(seed)
    out = [0.0] * int(RATE * 1.4)
    clicks = 7 + int(r.next() * 8.0)
    t, base = 0.06, r.range(2900.0, 3600.0)
    for k in range(clicks):
        x = k / max(1, clicks - 1)
        ask = k >= clicks - 2
        fc = base * (1.0 + 0.25 * x) * (1.32 if ask else 1.0) * r.range(0.96, 1.04)
        tick(out, r, t, fc, r.range(0.55, 1.0), 0.0018)
        t += 0.085 - 0.06 * math.sin(math.pi * x) + r.range(-0.008, 0.008)
    for _ in range(1 + int(r.next() * 2.0)):  # the tongue: lower, wetter
        tick(out, r, r.range(0.05, t), r.range(700.0, 950.0), 0.6, 0.007)
    return level(out, 0.7)


# ---- the Tall One: the hum under the floor, and the breath that is too long ----

def tall_hum(seed):
    """A loop of 8 s: 17 Hz felt more than heard, its 34 and 51 above, two tones beating, a faint octave for small speakers.
    Every frequency makes whole cycles in the 8 s, so the loop has no seam; the rumble is cross-faded into its start."""
    r = Rng(seed)
    L = 8.0
    n = int(RATE * L)
    out = [0.0] * n
    ph = r.range(0.0, 1.0)
    parts = ((17.0, 0.50), (34.0, 0.34), (51.0, 0.22), (38.0, 0.16), (39.25, 0.16), (68.0, 0.07), (136.0, 0.035))
    xf = int(RATE * 1.0)
    rumble = [0.0] * (n + xf)
    lo = 0.0
    a = 1.0 - math.exp(-TWO_PI * 55.0 / RATE)
    for i in range(n + xf):
        lo += a * (r.noise() - lo)
        rumble[i] = lo
    for i in range(n):
        tt = i / RATE
        swell = 0.7 + 0.3 * math.sin(TWO_PI * 0.625 * tt)
        v = 0.0
        for f, amp in parts:
            m = swell if f in (51.0, 68.0, 136.0) else 1.0
            v += amp * m * math.sin(TWO_PI * (f * tt + ph))
        g = i / xf if i < xf else 1.0
        rb = rumble[i] * g + (rumble[n + i] * (1.0 - g) if i < xf else 0.0)
        out[i] = v + 2.2 * rb
    return level(out, 0.6)


def tall_inhale(seed):
    """2.9 s: one long breath in that goes on too long and sinks as it fills, then stops dead. No breath out."""
    r = Rng(seed)
    out = [0.0] * int(RATE * 2.9)
    dur, cut = r.range(2.3, 2.55), 0.025
    f0, f1 = r.range(1600.0, 1900.0), r.range(380.0, 460.0)
    b, b2 = Band(f0, 1.4), Band(f0 * 2.1, 3.0)
    throat_ph = 0.0
    for i in range(int((dur + cut) * RATE)):
        tt = i / RATE
        x = min(1.0, tt / dur)
        fc = f0 * (f1 / f0) ** (x ** 0.8)
        if i % 64 == 0:
            b.tune(fc, 1.4)
            b2.tune(fc * 2.1, 3.0)
        e = x ** 1.6 * (1.0 if tt < dur else max(0.0, 1.0 - (tt - dur) / cut))
        throat_ph += (140.0 - 45.0 * x) / RATE
        throat = 0.06 * math.sin(TWO_PI * throat_ph) * (0.5 + 0.5 * r.next())
        out[i] = e * (b(r.noise()) * 1.5 + b2(r.noise()) * 0.5 + throat)
    i0 = int((dur + cut) * RATE)  # and under it, as it stops, something large settles
    for k in range(int(0.45 * RATE)):
        if i0 + k >= len(out):
            break
        tt = k / RATE
        out[i0 + k] += 0.3 * math.exp(-tt / 0.12) * math.sin(TWO_PI * 34.0 * tt) * min(1.0, tt / 0.01)
    return level(out, 0.6)


# ---- the Pale One and the crab: quick rasping breath, low ----

def pale_rasp(seed):
    """A loop of 4.2 s: five quick breaths, in and out, rasped 45 times a second, through a low throat."""
    r = Rng(seed)
    L = 4.2
    n = int(RATE * L)
    out = [0.0] * n
    per = L / 5.0
    bi, bo = Band(r.range(1000.0, 1250.0), 0.8), Band(r.range(700.0, 850.0), 0.8)
    for i in range(n):
        tt = i / RATE
        p = (tt / per + 0.9) % 1.0  # the seam falls in the pause between breaths
        ein = hump(p / 0.36) if p < 0.36 else 0.0
        eout = hump((p - 0.42) / 0.45) if 0.42 <= p < 0.87 else 0.0
        rasp = 0.4 + 0.6 * (1.6 if (tt * 45.0) % 1.0 < 0.35 else 0.15)
        out[i] = rasp * (0.7 * ein * bi(r.noise()) + eout * bo(r.noise()))
    return level(out, 0.55)


# ---- contact: a made voice that is almost speech ----

def contact_voice(seed):
    """3.4 s: syllables from a throat too slow and too long, mouths no person makes (a low mouth with a very high second
    resonance), each one swelling and cut short and lifted at its end, rung at 31 Hz. No words, no person's voice."""
    r = Rng(seed)
    L = 3.4
    n = int(RATE * L)
    out = [0.0] * n
    syl = []
    t = 0.18
    while t < L - 0.45:
        ln = r.range(0.22, 0.48)
        syl.append((t, ln, r.range(260.0, 420.0), r.range(2200.0, 2900.0)))
        t += ln + (r.range(0.18, 0.34) if r.next() < 0.3 else r.range(0.05, 0.11))
    f1, f2, f3 = Band(300.0, 6.0), Band(2500.0, 9.0), Band(3400.0, 8.0)
    ph, s = 0.0, 0
    tilt, ta = 0.0, 1.0 - math.exp(-TWO_PI * 700.0 / RATE)  # a throat's pulse is soft, not a click
    period = 1.0
    comb = [0.0] * int(RATE * 0.007)
    ci = 0
    for i in range(n):
        tt = i / RATE
        while s < len(syl) - 1 and tt > syl[s][0] + syl[s][1]:
            s += 1
            f1.tune(syl[s][2], 6.0)
            f2.tune(syl[s][3], 9.0)
        if i == 0:
            f1.tune(syl[0][2], 6.0)
            f2.tune(syl[0][3], 9.0)
        at, ln, _, _ = syl[s]
        u = (tt - at) / ln
        env = (min(1.0, u / 0.7) ** 1.5) * (1.0 if u < 0.92 else max(0.0, (1.0 - u) / 0.08)) if 0.0 <= u <= 1.0 else 0.0
        f0 = 64.0 * (1.0 + 0.3 * smooth((u - 0.6) / 0.4) if 0.0 <= u <= 1.0 else 1.0)
        ph += f0 / RATE
        pulse = 0.0
        if ph >= period:
            ph -= period
            period = 1.0 + r.range(-0.06, 0.06)  # the throat does not keep time
            pulse = 1.0
        tilt += ta * (pulse * env * 40.0 - tilt)
        src = tilt + 0.05 * r.noise() * max(env, 0.15)
        v = f1(src) * 1.0 + f2(src) * 0.5 + f3(src) * 0.25
        v *= 0.55 + 0.45 * math.sin(TWO_PI * 31.0 * tt)
        d = comb[ci]
        comb[ci] = v + 0.45 * d
        ci = (ci + 1) % len(comb)
        out[i] = math.atan((v + 0.6 * d) * 3.0)
    return level(out, 0.6)


def radio_bleed(seed):
    """2.6 s: the contact voice as the walkie or the CB picks it up when one is near: the squelch opens, a piece of it comes
    through the set's narrow band, breaking up, under hiss, and the squelch closes."""
    r = Rng(seed)
    voice = contact_voice(seed ^ 0x5a5a)
    L, op, cl = 2.6, 0.12, 0.12
    n = int(RATE * L)
    out = [0.0] * n
    start = int(r.range(0.1, 0.6) * RATE)
    hp, lp = Band(900.0, 0.5), Band(1700.0, 0.7)
    drop = 0.0
    for i in range(n):
        tt = i / RATE
        open_ = op <= tt <= L - cl
        v = voice[(start + i) % len(voice)] if open_ else 0.0
        if r.next() < 0.00015:
            drop = r.range(0.03, 0.12)
        keep = 0.12 if drop > 0 else 1.0
        drop = max(0.0, drop - 1.0 / RATE)
        flutter = 0.75 + 0.25 * math.sin(TWO_PI * 7.0 * tt + 2.0 * math.sin(TWO_PI * 0.9 * tt))
        v = lp(hp(v)) * 7.0 * keep * flutter
        hiss = r.noise() * (0.45 if not open_ else 0.06)
        click = math.exp(-tt * 340.0) * 0.25 + (math.exp(-(tt - (L - cl)) * 340.0) * 0.2 if tt > L - cl else 0.0)
        out[i] = math.atan((v + hiss + click) * 1.5) * 0.66 * min(1.0, (L - tt) / 0.01)
    return level(out, 0.42)


# Seeds as in S47AlienVoice.cpp (ClipSeed): 4747 + 131 * clip + 17 * variant
CLIPS = [("grey_breath", grey_breath, 1), ("grey_chitter", grey_chitter, 4), ("tall_hum", tall_hum, 1),
         ("tall_inhale", tall_inhale, 3), ("pale_rasp", pale_rasp, 1), ("contact_voice", contact_voice, 3),
         ("radio_bleed", radio_bleed, 3)]


def seed_of(clip, variant):
    return 4747 + 131 * clip + 17 * variant


def measure(x):
    n = len(x)
    rms = math.sqrt(sum(v * v for v in x) / n)
    peak = max(abs(v) for v in x)
    # energy under 80 Hz (one-pole low-pass at 80 Hz) and above 1.5 kHz (one-pole high-pass), as shares of the whole
    a = 1.0 - math.exp(-TWO_PI * 80.0 / RATE)
    b = 1.0 - math.exp(-TWO_PI * 1500.0 / RATE)
    lo = hl = 0.0
    el = eh = 0.0
    for v in x:
        lo += a * (v - lo)
        hl += b * (v - hl)
        el += lo * lo
        eh += (v - hl) ** 2
    tot = max(1e-12, rms * rms * n)
    return rms, peak, el / tot, eh / tot


# The character each must keep (S47AlienVoice::SelfTest has the same): low share, high share bounds
LIMITS = {
    "grey_breath": dict(high_min=0.35, low_max=0.05),
    "grey_chitter": dict(high_min=0.45, low_max=0.05),
    "tall_hum": dict(low_min=0.75),
    "tall_inhale": dict(low_max=0.35),
    "pale_rasp": dict(low_max=0.1),
    "contact_voice": dict(high_min=0.05, low_max=0.3),
    "radio_bleed": dict(low_max=0.05),
}


def write(path, x):
    with open(path, "wb") as f:
        data = b"".join(struct.pack("<h", int(round(max(-1.0, min(1.0, v)) * 32767))) for v in x)
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, RATE, RATE * 2, 2, 16)
                + b"data" + struct.pack("<I", len(data)) + data)


SOURCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Source", "Signal47")


# Where each appearance must be wired: (file, function, a text in that function before the call or None). A body is handed to the
# voices in the radio's gathering (Nearby or AlienBodies); a moment is played by what presents it, in the branch that presents it.
WIRING = {
    "Glimpse": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "Individuals()")],
    "DoorVisit": [("S47FieldRadio.cpp", "FS47FieldRadio::AlienBodies", "BodyEye()")],
    "DoorLoop": [("S47FieldRadio.cpp", "FS47FieldRadio::AlienBodies", "OutsideAt()")],
    "GreyErrand": [("S47FieldRadio.cpp", "FS47FieldRadio::AlienBodies", "PhotoBodies(")],
    "FarmRoswell": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "VisitKind()")],
    "FarmPale": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "VisitKind()")],
    "FarmTall": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "VisitKind()")],
    "ScreenTall": [("S47FieldRadio.cpp", "FS47FieldRadio::AlienBodies", "ScreenTallChest()")],
    "Hunter": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "Secure()")],
    "IndoorPeek": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "PeekEye()")],
    "Taken": [("S47FieldRadio.cpp", "FS47FieldRadio::Nearby", "RadioAt()")],
    "Contact": [("S47Taken.cpp", "FS47Taken::StartFlood", "Now=EStage::Flood"),
                ("S47Happenings.cpp", "FS47Happenings::StepFigure", "++Now.Stage"),
                ("S47Happenings.cpp", "FS47Happenings::BeginMore", "eyes_window")],
    "WalkieAnswer": [("S47FieldRadio.cpp", "FS47FieldRadio::Pattern", "Then=")],
}
# And the calls that make the bodies heard at all: each must sit in the function named.
CALLS = [("S47FieldRadio.cpp", "FS47FieldRadio::Step", r"AlienVoices\.Step\(M->Audio,Eye,AlienBodies\(Near\)"),
         ("S47FieldRadio.cpp", "FS47FieldRadio::Step", r"Sound\.Bleed\("),
         ("S47FieldRadio.cpp", "FS47FieldRadio::Step", r"=Nearby\(\)"),
         ("S47FieldRadio.cpp", "FS47FieldRadio::AlienBodies", r"for\(const FPresence& P:Near\)"),
         ("S47HUD.cpp", None, r"S47AlienVoice::SelfTest\(Lines\)")]


def function_body(text, name):
    """The body of the function defined as Name( at the start of a line, without comments; None if not there."""
    import re
    m = re.search(r"^[^\n;{}]*\b" + re.escape(name) + r"\([^;{]*\{", text, re.M)
    if not m:
        return None
    i, depth = m.end() - 1, 0
    for j in range(i, len(text)):
        if text[j] == "{":
            depth += 1
        elif text[j] == "}":
            depth -= 1
            if depth == 0:
                return text[i:j + 1]
    return None


def wired():
    """Every appearance in S47AlienVoice.h at its expected call site. Returns the failures."""
    import re
    src = os.path.normpath(SOURCE)
    head = open(os.path.join(src, "Public", "S47AlienVoice.h")).read()
    body = re.search(r"enum class ES47Appearance : uint8\s*\{(.*?)\};", head, re.S).group(1)
    names = [m.group(1) for m in re.finditer(r"^\s*(\w+),", body, re.M) if m.group(1) != "Num"]
    cache = {}

    def text(f):
        if f not in cache:
            t = open(os.path.join(src, "Private", f), errors="replace").read()
            cache[f] = re.sub(r"//[^\n]*", "", t)  # comments do not count
        return cache[f]
    bad = []
    for n in names:
        rows = WIRING.get(n)
        if not rows:
            print(f"FAIL wired {n}: no expected call site in WIRING (add one)")
            bad.append(n)
            continue
        for f, fn, anchor in rows:
            b = function_body(text(f), fn)
            if n in ("Contact", "WalkieAnswer"):
                pat = r"S47AlienVoice::Moment\([^;]*ES47Appearance::" + n + r"\b"
            else:
                pat = r"ES47Appearance::" + n + r"\b"
            m = re.search(pat, b) if b else None
            ok = m is not None and (anchor is None or anchor in b[:m.start()])
            print(f"{'ok  ' if ok else 'FAIL'} wired {n}: {f} {fn}" + ("" if anchor is None else f" after '{anchor}'"))
            if not ok:
                bad.append(n)
    for f, fn, pat in CALLS:
        b = text(f) if fn is None else function_body(text(f), fn)
        ok = b is not None and re.search(pat, b) is not None
        print(f"{'ok  ' if ok else 'FAIL'} wired call {pat} in {f} {fn or ''}")
        if not ok:
            bad.append(pat)
    return bad


def main():
    check = "--check" in sys.argv
    out_dir = None if check else (sys.argv[1] if len(sys.argv) > 1 else ".")
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    bad = 0
    for k, (name, fn, variants) in enumerate(CLIPS):
        for v in range(variants):
            x = fn(seed_of(k, v))
            rms, peak, low, high = measure(x)
            lim = LIMITS[name]
            ok = rms > 0.01 and peak <= 0.75 and low >= lim.get("low_min", 0) and low <= lim.get("low_max", 1) and high >= lim.get("high_min", 0)
            bad += not ok
            print(f"{'ok  ' if ok else 'FAIL'} {name}_{v}: {len(x) / RATE:.1f} s rms {rms:.3f} peak {peak:.2f} under80Hz {low:.0%} over1.5kHz {high:.0%}")
            if out_dir:
                write(os.path.join(out_dir, f"alienvoice_{name}_{v}.wav"), x)
    if check:
        bad += len(wired())
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
