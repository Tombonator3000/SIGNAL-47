#!/usr/bin/env python3
"""SCEN-SOUNDS-20261122: cuts the three approved scenario sounds (L, M, N from gen_scenario_pack.py, own synthesis, Tom 22 Nov 20:50
'resten ok') into the cues S47SiegePlay / S47RedHillPlay / S47HaulroadPlay play. Output: 48 kHz 16-bit mono WAVs in unreal/AudioSource/sfx.
Usage: cut_scenario_cues.py [PACK_DIR]   (default: the folder of the three WAVs, ~/scratch-bm/sound-to-tom-20261122/scenario-pack)
Python standard library only. Cuts are exact copies of the approved audio (short fades, no re-level) except the warning rise: the
approved M has heartbeats under the rise, so the rise alone is re-rendered here with the same formula (it has no random part)."""
import math, os, struct, sys, wave
SR = 48000
HERE = os.path.dirname(os.path.abspath(__file__))
PACK = sys.argv[1] if len(sys.argv) > 1 else '/home/tom/scratch-bm/sound-to-tom-20261122/scenario-pack'
OUT = os.path.join(HERE, '..', '..', 'sfx')

def load(name):
    w = wave.open(os.path.join(PACK, name), 'rb')
    assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (SR, 1, 2), name
    d = w.readframes(w.getnframes()); w.close()
    return [v / 32768. for v in struct.unpack('<%dh' % (len(d) // 2), d)]

def save(name, x, peak=None, fade_in=.01, fade_out=.05):
    if peak:
        m = max(abs(v) for v in x) or 1
        x = [v / m * peak for v in x]
    n = len(x); fi = max(1, int(fade_in * SR)); fo = max(1, int(fade_out * SR))
    fr = bytearray()
    for i, v in enumerate(x):
        g = min(1, i / fi, (n - i) / fo)
        fr += struct.pack('<h', int(max(-1, min(1, v * g)) * 32767))
    w = wave.open(os.path.join(OUT, name), 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes(bytes(fr)); w.close()
    print('%s %.2f s' % (name, n / SR))

def cut(x, a, b): return x[int(a * SR):int(b * SR)]

L = load('L_claws_roof_and_tin.wav')
save('scen_roof_scrape.wav', cut(L, .2, 1.25))        # a drag on the roof (0.3 s) and the weight of it (thud at 0.9 s)
save('scen_tin_scrape.wav', cut(L, 4.3, 5.3))         # claws on tin: the first metallic drag with its ringing ticks
M = load('M_double_heartbeat_rising_warning.wav')
save('scen_heartbeat_pair.wav', cut(M, 0, .95), fade_in=.002, fade_out=.08)  # one double beat (0 and 0.30 s)
# the rise, alone: the same formula as gen_scenario_pack.py, its last 1.6 s (220 Hz * 4^p, p .77 to 1), as long as S47RedHill::WarnSeconds
R = []
for i in range(int(7 * SR)):
    t = i / SR + 3.0
    p = (t - 3) / 7; f = 220 * (4 ** p)
    R.append(f)
ph = 0.; Y = []
for i in range(int(7 * SR)):
    t = i / SR + 3.0; p = (t - 3) / 7
    trem = .5 + .5 * math.sin(2 * math.pi * (2 + 8 * p) * t)
    ph += 2 * math.pi * R[i] / SR
    Y.append((math.sin(ph) + .4 * math.sin(2 * ph) + .2 * math.sin(3 * ph)) * .18 * p ** 1.3 * (.4 + .6 * trem))
save('scen_warning_rise.wav', Y[-int(1.6 * SR):], peak=.6, fade_in=.15, fade_out=.04)
N = load('N_dead_CB_keyed_no_voice.wav')
save('scen_cb_keyup.wav', cut(N, .4, 3.0), fade_in=.005, fade_out=.1)  # one keying: click, the carrier hiss, the release click and the squelch tail
