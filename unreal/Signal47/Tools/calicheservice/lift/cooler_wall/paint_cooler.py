"""Maler kjøleveggens fire kart (BC, N, R, M) i 4K fra rektanglene i cooler_atlas.json.

Kjøres med vanlig Python (numpy + Pillow), ikke Blender:  python paint_cooler.py UTMAPPE
Finnes UTMAPPE/T_CalicheLift_Cooler_AO.png (bakt i Blender av build_cooler_wall.py --ao), ganges den inn i BC.
Alt er eget arbeid fra tall og støy med fast seed; ingen kildeteksturer. Normal er OpenGL (+Y).
"""
import json, math, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

OUT = Path(sys.argv[1])
META = json.loads((OUT / 'cooler_atlas.json').read_text())
S, PPM, PAD = META['size'], META['ppm'], META['pad']
E = PAD // 2
FONT = '/usr/share/fonts/opentype/urw-base35/NimbusSansNarrow-Bold.otf'   # URW Nimbus Sans Narrow (AGPL med fontunntak)
DW, XE = 0.825, 1.65
rng = np.random.default_rng(4711)


def noise(cx, cy=None):
    cy = cy or cx
    T = S + 512
    g = rng.random((T // cy + 3, T // cx + 3)).astype(np.float32)
    im = Image.fromarray(g, 'F').resize(((T // cx + 3) * cx, (T // cy + 3) * cy), Image.BICUBIC)
    a = np.asarray(im)[:S + 512, :S + 512]
    return np.clip((a - 0.5) * 1.15 + 0.5, 0, 1)


def fbm(c):
    return np.clip(0.55 * noise(c) + 0.3 * noise(max(2, c // 2)) + 0.15 * noise(max(2, c // 4)), 0, 1)


NZ = {'n4': fbm(4), 'n16': fbm(16), 'n64': fbm(64), 'n256': fbm(256), 'sx': noise(384, 2), 'sy': noise(2, 384), 'dx': noise(96, 6), 'dy': noise(6, 96)}
for k in NZ:        # trekk ut til hele området 0..1
    lo, hi = np.percentile(NZ[k], [1, 99])
    NZ[k] = np.clip((NZ[k] - lo) / (hi - lo), 0, 1)

BC = np.full((S, S, 3), 0.5, np.float32)
RO = np.full((S, S), 0.5, np.float32)
ME = np.zeros((S, S), np.float32)
NR = np.zeros((S, S, 3), np.float32)
NR[..., 2] = 1


def ss(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def col(*c):
    return np.array(c, np.float32)


class G:
    pass


def mix(g, c, t, ro=None, me=None):
    t = np.clip(t, 0, 1)
    g.c = g.c * (1 - t[..., None]) + col(*c) * t[..., None]
    if ro is not None:
        g.ro = g.ro * (1 - t) + ro * t
    if me is not None:
        g.me = g.me * (1 - t) + me * t


def base(g, c, ro, me=0.0):
    g.c = np.ones(g.X.shape + (3,), np.float32) * col(*c)
    g.ro = np.full(g.X.shape, ro, np.float32)
    g.me = np.full(g.X.shape, me, np.float32)
    g.ht = np.zeros(g.X.shape, np.float32)


def chips(g, amount=1.0, c=(0.27, 0.19, 0.14)):
    """Lakk slått av langs kantene og noen spredte sår: stål og litt rust under."""
    t = ss(0.0035, 0.0005, g.de - 0.004 * g.n16) * ss(0.5, 0.72, g.n64) + ss(0.9, 0.95, g.n16) * ss(0.7, 0.85, g.n256) * ss(0.5, 0.7, g.n64)
    t = np.clip(t * amount, 0, 1)
    mix(g, c, t, ro=0.72, me=0.25)
    g.ht -= 0.00012 * t


def enamel(g):
    base(g, (0.79, 0.75, 0.64), 0.40)
    g.c *= (0.95 + 0.10 * g.n256)[..., None]
    g.ro += 0.10 * (g.n16 - 0.5)
    g.ht += 0.00004 * (g.n4 - 0.5)                                   # appelsinhud i lakken
    mix(g, (0.52, 0.45, 0.33), 0.22 * ss(0.55, 0.85, g.sy) * g.n256, ro=0.6)     # renner av støv og nikotin
    if g.Z is not None:
        mix(g, (0.33, 0.28, 0.22), ss(0.42, 0.0, g.Z) * (0.2 + 0.55 * g.n64), ro=0.75)   # skitt mot gulvet
        mix(g, (0.9, 0.88, 0.82), 0.55 * ss(0.86, 0.95, g.sx) * ss(1.05, 0.2, g.Z) * ss(0.42, 0.6, g.n64), ro=0.55)  # riper etter kasser og traller
        mix(g, (0.25, 0.22, 0.2), 0.4 * ss(0.9, 0.97, g.sx[::-1]) * ss(0.95, 0.15, g.Z) * ss(0.45, 0.62, g.n16), ro=0.6)
    if g.feat == 'end_a' and g.Z is not None:       # lysere felt etter en plakat som hang her, med teipbiter igjen
        inside = (ss(0.16, 0.165, g.X) * ss(0.615, 0.61, g.X) * ss(1.22, 1.225, g.Z) * ss(1.80, 1.795, g.Z))
        mix(g, (0.84, 0.81, 0.72), 0.55 * inside)
        for tx, tz in ((0.175, 1.78), (0.60, 1.785), (0.18, 1.235), (0.595, 1.24)):
            tp = ss(0.024, 0.022, np.abs(g.X - tx)) * ss(0.011, 0.009, np.abs(g.Z - tz))
            mix(g, (0.66, 0.56, 0.36), 0.8 * tp, ro=0.3)
            g.ht += 0.00008 * tp
    chips(g)


def darksteel(g):
    base(g, (0.14, 0.13, 0.125), 0.5, 0.0)
    g.c *= (0.85 + 0.3 * g.n64)[..., None]
    if g.feat == 'captop':
        mix(g, (0.42, 0.39, 0.34), 0.35 + 0.4 * g.n64, ro=0.9)
    t = ss(0.004, 0.0005, g.de - 0.004 * g.n16)
    mix(g, (0.5, 0.5, 0.5), 0.7 * t, ro=0.4, me=0.8)


def alu(g):
    st = g.sx if g.W >= g.H else g.sy
    base(g, (0.75, 0.75, 0.73), 0.36, 1.0)
    g.c *= (0.93 + 0.12 * st)[..., None]
    g.ro += 0.14 * (st - 0.5)
    g.ht += 0.00003 * (st - 0.5)
    ox = ss(0.6, 0.78, g.n64) * ss(0.35, 0.7, g.n16)                 # matte flekker av oksid
    mix(g, (0.63, 0.63, 0.61), 0.45 * ox, ro=0.62)
    f, i = g.feat, g.info
    if f == 'rail':
        s = g.X if i['prof'] == 'u' else g.Y
        m = i['marks']
        mix(g, (0.035, 0.035, 0.035), ss(m[4] + 0.004, m[4] + 0.006, s) * ss(m[8] - 0.004, m[8] - 0.006, s), ro=0.85, me=0.0)   # glasslist og pakning i gummi
        front = ss(m[1] - 0.001, m[1], s) * ss(m[3] + 0.001, m[3], s)
        if i['rail'] == 'left' and g.Z is not None:      # låsesiden: grep og fingre rundt håndtaket
            mix(g, (0.45, 0.43, 0.39), 0.5 * front * ss(0.7, 0.95, g.Z) * ss(1.55, 1.3, g.Z) * (0.4 + 0.6 * g.n64), ro=0.55)
        if i['rail'] == 'bottom':                       # fotspark og vaskevann
            mix(g, (0.3, 0.28, 0.25), 0.55 * front * (0.3 + 0.7 * g.n64), ro=0.7)
            mix(g, (0.88, 0.88, 0.86), 0.5 * front * ss(0.75, 0.9, g.dx), ro=0.25)
        if i['rail'] == 'top':
            mix(g, (0.4, 0.38, 0.33), 0.3 * front * g.n64, ro=0.8)
        if g.Z is not None:
            mix(g, (0.3, 0.28, 0.25), 0.4 * ss(0.5, 0.15, g.Z) * g.n64, ro=0.7)
    elif f in ('mullion', 'mullionside'):
        if g.Z is not None:
            mix(g, (0.3, 0.28, 0.24), 0.5 * ss(0.4, 0.14, g.Z) * (0.3 + 0.7 * g.n64), ro=0.75)
        if f == 'mullion':        # varmetråden ligger under en mørk list midt på stolpen
            mix(g, (0.08, 0.08, 0.08), ss(0.0075, 0.006, np.abs(g.X - g.W / 2)), ro=0.7, me=0.0)
    elif f == 'sill':
        bay = np.abs(((g.X + DW / 2) % DW) - DW / 2) / (DW / 2)     # 0 ved stolpene, 1 midt i dørfeltet
        mix(g, (0.9, 0.9, 0.88), 0.45 * ss(0.2, 0.8, bay) * ss(0.45, 0.8, g.dy), ro=0.22)   # blankslitt der kasser dras inn
        mix(g, (0.12, 0.11, 0.1), ss(0.012, 0.0, g.H - g.Y) * (0.5 + 0.5 * g.n16) + 0.5 * ss(0.6, 0.9, 1 - bay) * g.n64, ro=0.85, me=0.2)
    elif f == 'handle':
        if g.Z is not None:
            grip = ss(0.9, 1.02, g.Z) * ss(1.36, 1.24, g.Z)
            g.ro -= 0.16 * grip
            g.c *= (1 + 0.08 * grip)[..., None]
            mix(g, (0.3, 0.28, 0.25), 0.45 * (1 - grip) * ss(0.35, 0.75, g.n64), ro=0.65)
    elif f == 'nameplate':
        im = Image.new('L', (g.X.shape[1], g.X.shape[0]), 0)
        d = ImageDraw.Draw(im)
        w, h = im.size
        d.rectangle([E + 2, E + 2, w - E - 3, h - E - 3], outline=255)
        fn = ImageFont.truetype(FONT, 9)
        d.text((w // 2, E + 9), 'CALICHE COLD CASE', font=fn, fill=255, anchor='mm')
        d.text((w // 2, E + 20), 'MOD 4G-86  115V 60HZ  NO 04471', font=ImageFont.truetype(FONT, 7), fill=255, anchor='mm')
        t = np.asarray(im, np.float32) / 255
        mix(g, (0.05, 0.05, 0.05), t, ro=0.6, me=0.0)
        for rx in (0.006, g.W - 0.006):
            rv = ss(0.0026, 0.002, np.hypot(g.X - rx, g.Y - g.H / 2))
            mix(g, (0.5, 0.5, 0.5), rv, ro=0.3)
            g.ht += 0.0003 * rv
    else:
        mix(g, (0.3, 0.28, 0.25), 0.25 * ss(0.5, 0.85, g.n64), ro=0.65)
    t = ss(0.0025, 0.0003, g.de) * ss(0.3, 0.6, g.n16)             # blanke kanter
    g.ro -= 0.1 * t


def blackpaint(g):
    base(g, (0.04, 0.04, 0.045), 0.5)
    g.ro += 0.15 * (g.n16 - 0.5)
    mix(g, (0.3, 0.29, 0.27), 0.5 * (ss(0.84, 0.94, g.sx) + 0.4 * ss(0.8, 0.92, g.dx)) * ss(0.35, 0.65, g.n64), ro=0.7)      # sko og mopp
    if g.feat == 'louvre':
        mix(g, (0.34, 0.31, 0.27), ss(0.005, 0.012, g.Y) * (0.25 + 0.5 * g.n16), ro=0.95)      # støv oppå lamellene
    elif g.feat == 'kickfoot' and g.info.get('face') == '-y':
        mix(g, (0.45, 0.43, 0.38), ss(0.012, 0.002, g.Y) * (0.3 + 0.5 * g.n16), ro=0.85)       # kalkrand etter vaskevann
    else:
        mix(g, (0.3, 0.28, 0.25), 0.3 * g.n64 * ss(0.4, 0.8, g.n256), ro=0.85)
    mix(g, (0.33, 0.14, 0.06), ss(0.8, 0.88, g.n16) * ss(0.5, 0.8, g.n256), ro=0.85)            # rustprikker
    t = ss(0.004, 0.0005, g.de - 0.004 * g.n16) * ss(0.3, 0.6, g.n64)
    mix(g, (0.42, 0.42, 0.42), 0.8 * t, ro=0.4, me=0.7)


def void(g):
    base(g, (0.012, 0.012, 0.012), 1.0)


def sign_text(g):
    h, w = g.X.shape
    im = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(im)
    ppm = g.ppm
    fn = ImageFont.truetype(FONT, int(0.150 * ppm))
    words = ['ICE COLD', 'DRINKS', 'MILK', 'JUICE']
    track = 0.012 * ppm
    wid = [sum(d.textlength(ch, font=fn) + track for ch in wd) - track for wd in words]
    gap = (w - 2 * E - 0.30 * ppm - sum(wid)) / (len(words) - 1)
    x = E + 0.15 * ppm
    cy = h / 2 + 0.004 * ppm
    for wd, ww in zip(words, wid):
        for ch in wd:
            d.text((x, cy), ch, font=fn, fill=255, anchor='lm')
            x += d.textlength(ch, font=fn) + track
        x += gap - track
        if wd != words[-1]:
            cx, r = x - gap / 2, 0.011 * ppm
            d.polygon([(cx - r, cy), (cx, cy - r), (cx + r, cy), (cx, cy + r)], fill=255)
    return np.asarray(im, np.float32) / 255


def lit(g):
    if g.feat == 'tube':
        base(g, (0.95, 0.96, 1.0), 0.3)
        if g.Z is not None:
            z0, z1 = g.r['zmap']
            end = ss(0.07, 0.0, np.minimum(g.Z - z0, z1 - g.Z) + 0.02 * (g.n16 - 0.5))
            mix(g, (0.30, 0.25, 0.2), 0.75 * end)              # svertede ender på gamle rør
        g.c *= (0.94 + 0.06 * g.n64)[..., None]
        return
    # skiltet: gulnet akryl med rødt trykk, lyst opp bakfra
    base(g, (0.60, 0.57, 0.47), 0.25)
    glow = 0.80 + 0.2 * (0.5 + 0.5 * np.cos((g.X / g.W) * 2 * math.pi * 4)) * ss(0.0, 0.07, g.Y) * ss(g.H, g.H - 0.07, g.Y)
    g.c *= (glow * (0.93 + 0.07 * g.n256))[..., None]
    t = sign_text(g)
    t = np.maximum(t, ss(0.0018, 0.001, np.abs(g.Y - 0.020)) + ss(0.0018, 0.001, np.abs(g.Y - (g.H - 0.020))))
    mix(g, (0.42, 0.025, 0.02), t * (0.9 + 0.1 * g.n16))
    mix(g, (0.16, 0.13, 0.08), 0.55 * ss(0.03, 0.0, g.Y) * (0.3 + 0.7 * g.n16) + 0.25 * ss(g.H - 0.02, g.H, g.Y))   # støv og døde fluer i bunnen av kassa
    mix(g, (0.08, 0.06, 0.05), ss(0.93, 0.96, g.n4) * ss(0.045, 0.0, g.Y))
    mix(g, (0.34, 0.28, 0.16), 0.25 * ss(0.6, 0.9, g.n64) * ss(0.4, 0.7, g.sy))


def liner(g):
    base(g, (0.85, 0.86, 0.85), 0.5)
    g.ht += 0.0005 * (g.n4 - 0.5)                                    # preget plate
    g.c *= (0.96 + 0.07 * g.n4)[..., None]
    mix(g, (0.42, 0.39, 0.33), 0.45 * ss(0.07, 0.0, g.de) * (0.4 + 0.6 * g.n64), ro=0.75)    # skitt og skygge i hjørnene
    f = g.feat
    if g.Z is not None:
        mix(g, (0.6, 0.5, 0.33), 0.5 * ss(0.36, 0.105, g.Z + 0.1 * (g.n64 - 0.5)) * (0.4 + 0.6 * g.n256), ro=0.6)   # tidevannsmerker fra kondens
        mix(g, (0.55, 0.42, 0.28), 0.22 * ss(0.6, 0.9, g.sy) * ss(0.45, 0.7, g.n256), ro=0.6)                      # renner nedover
    if f == 'floor':
        mix(g, (0.5, 0.45, 0.36), 0.35 * g.n64 + 0.25 * ss(0.5, 0.8, g.n256), ro=0.65)
        r2 = np.random.default_rng(86)
        for _ in range(34):        # rustringer etter bokser som har stått i vann
            cx, cy, rr = r2.uniform(0.05, g.W - 0.05), r2.uniform(0.06, g.H - 0.08), r2.choice([0.031, 0.033, 0.033, 0.05])
            ring = ss(0.0035, 0.001, np.abs(np.hypot(g.X - cx, g.Y - cy) - rr)) * r2.uniform(0.25, 0.8)
            mix(g, (0.45, 0.24, 0.1), ring * (0.4 + 0.6 * g.n16), ro=0.8)
        dd = np.hypot(g.X - g.W / 2 - 0.2, g.Y - (g.H - 0.07))
        mix(g, (0.3, 0.27, 0.22), 0.6 * ss(0.12, 0.02, dd))
        dr = ss(0.024, 0.022, dd)
        mix(g, (0.45, 0.45, 0.44), dr, ro=0.4, me=0.9)
        mix(g, (0.02, 0.02, 0.02), dr * ss(0.5, 0.6, np.sin(g.X * 2 * math.pi / 0.008) * 0.5 + 0.5) * ss(0.02, 0.018, dd), ro=1.0, me=0.0)
        g.ht -= 0.001 * dr
    elif f == 'ceil':
        mix(g, (0.6, 0.55, 0.42), 0.2 * ss(0.55, 0.85, g.n64))


def linerpaint(g):
    base(g, (0.82, 0.83, 0.82), 0.5)
    g.c *= (0.95 + 0.08 * g.n64)[..., None]
    if g.feat == 'evap_front':
        row = sum(ss(0.006, 0.0045, np.abs(g.Y - yy)) for yy in (0.03, 0.05, 0.07))
        slot = row * ss(0.3, 0.38, np.abs(((g.X / 0.05) % 1.0) - 0.5) * -1 + 0.5)
        mix(g, (0.02, 0.02, 0.02), slot, ro=1.0)
        g.ht -= 0.002 * slot
        mix(g, (0.5, 0.42, 0.3), 0.3 * ss(0.03, 0.0, g.Y) * g.n16)
    elif g.feat == 'evap_bottom':
        for d in range(4):
            cx = XE - (d + 0.5) * DW + XE - 0.01
            rr = np.hypot(g.X - cx, g.Y - g.H / 2)
            disc = ss(0.078, 0.075, rr)
            rings = disc * ss(0.5, 0.75, np.sin(rr * 2 * math.pi / 0.011) * 0.5 + 0.5)
            ang = np.arctan2(g.Y - g.H / 2, g.X - cx)
            spoke = ss(0.0045, 0.003, np.abs(np.sin(ang * 2)) * rr) * disc
            mix(g, (0.015, 0.015, 0.015), np.clip(rings - spoke, 0, 1), ro=1.0)
            mix(g, (0.25, 0.25, 0.25), ss(0.017, 0.015, rr), ro=0.4)
            g.ht -= 0.0015 * np.clip(rings - spoke, 0, 1)
            mix(g, (0.45, 0.4, 0.3), 0.35 * ss(0.11, 0.078, rr) * (1 - disc) * g.n16)
    mix(g, (0.42, 0.39, 0.33), 0.3 * ss(0.03, 0.0, g.de) * g.n64, ro=0.7)
    chips(g, 0.5)


def galv(g):
    base(g, (0.58, 0.6, 0.61), 0.45, 1.0)
    g.c *= (0.9 + 0.2 * g.n16)[..., None]
    g.ro += 0.2 * (g.n16 - 0.5)
    if g.feat == 'standard' and g.Z is not None:
        z0 = g.r['zmap'][0]
        per = ((g.Z - z0) / 0.025) % 1.0
        slot = ss(0.26, 0.3, per) * ss(0.74, 0.7, per) * (ss(0.0022, 0.0016, np.abs(g.X - 0.008)) + ss(0.0022, 0.0016, np.abs(g.X - 0.020)))
        mix(g, (0.015, 0.015, 0.015), slot, ro=1.0, me=0.0)
        g.ht -= 0.0015 * slot
    mix(g, (0.36, 0.2, 0.1), 0.6 * ss(0.74, 0.86, g.n64) * ss(0.4, 0.7, g.n16), ro=0.85, me=0.2)
    if g.Z is not None:
        mix(g, (0.4, 0.26, 0.14), 0.5 * ss(0.3, 0.11, g.Z) * g.n16, ro=0.85, me=0.3)


def zinc(g):
    base(g, (0.69, 0.70, 0.71), 0.3, 1.0)
    g.ro += 0.16 * (g.n16 - 0.5)
    g.c *= (0.9 + 0.16 * g.n64)[..., None]
    mix(g, (0.36, 0.2, 0.1), 0.7 * ss(0.8, 0.9, g.n64) * ss(0.45, 0.7, g.n16), ro=0.85, me=0.15)     # rust der sinken er slitt bort
    mix(g, (0.4, 0.4, 0.4), 0.3 * ss(0.3, 0.1, g.n256), ro=0.55)
    if g.feat == 'screw':
        rr = np.hypot(g.X - g.W / 2, g.Y - g.H / 2)
        cross = np.minimum(np.abs(g.X - g.W / 2), np.abs(g.Y - g.H / 2))
        sl = ss(0.0007, 0.0004, cross) * ss(g.W * 0.36, g.W * 0.32, rr)
        mix(g, (0.04, 0.035, 0.03), sl, ro=0.9, me=0.0)
        g.ht -= 0.0004 * sl
        g.ht += 0.0003 * ss(g.W * 0.5, 0.0, rr)


def steel(g):
    base(g, (0.4, 0.4, 0.41), 0.38, 1.0)
    mix(g, (0.06, 0.05, 0.04), 0.5 * ss(0.4, 0.8, g.n16), ro=0.5, me=0.3)      # gammelt fett på hengselpinnen


def plastic(g):
    base(g, (0.83, 0.78, 0.64), 0.48)
    g.c *= (0.94 + 0.1 * g.n64)[..., None]
    f = g.feat
    if f in ('pricerail', 'railedge'):      # prislista er hvitere enn lampeholderne
        base(g, (0.80, 0.80, 0.76), 0.4)
        g.c *= (0.95 + 0.08 * g.n64)[..., None]
    if f == 'thermoside':
        base(g, (0.05, 0.05, 0.05), 0.5)
    elif f == 'thermo':
        cx = g.W / 2
        dx, dy = g.X - cx, g.Y - cx
        rr, ang = np.hypot(dx, dy), np.degrees(np.arctan2(dx, dy))
        base(g, (0.9, 0.89, 0.84), 0.2)
        mix(g, (0.05, 0.05, 0.05), ss(0.029, 0.031, rr))
        arc = ss(0.019, 0.02, rr) * ss(0.026, 0.025, rr) * ss(138, 135, np.abs(ang))
        mix(g, (0.1, 0.25, 0.7), arc * ss(-135, -134, ang) * ss(-19, -20, ang))
        mix(g, (0.75, 0.1, 0.08), arc * ss(40, 41, ang))
        tick = ss(0.6, 0.8, np.cos(np.radians(ang) * 24)) * ss(0.02, 0.021, rr) * ss(0.027, 0.026, rr) * ss(138, 135, np.abs(ang))
        mix(g, (0.05, 0.05, 0.05), tick)
        na = math.radians(-52)
        along = dx * math.sin(na) + dy * math.cos(na)
        across = np.abs(dx * math.cos(na) - dy * math.sin(na))
        mix(g, (0.7, 0.08, 0.05), ss(0.0012, 0.0007, across) * ss(-0.006, -0.005, along) * ss(0.024, 0.023, along))
        mix(g, (0.1, 0.1, 0.1), ss(0.004, 0.0035, rr))
        mix(g, (0.5, 0.45, 0.35), 0.25 * g.n64)
    elif f == 'pricerail':
        paper = ss(0.0045, 0.0055, g.Y) * ss(g.H - 0.0045, g.H - 0.0055, g.Y)
        mix(g, (0.9, 0.9, 0.86), paper * (0.85 + 0.15 * g.n16), ro=0.6)
        mix(g, (0.66, 0.6, 0.45), 0.3 * paper * ss(0.55, 0.9, g.n64))                 # fuktskjolder i papirstripa
        g.ro -= 0.2 * (1 - paper)
    elif f == 'holder':
        mix(g, (0.25, 0.2, 0.15), 0.3 * ss(0.5, 0.85, g.n16))
    mix(g, (0.4, 0.36, 0.28), 0.3 * ss(0.003, 0.0, g.de) * g.n16)


def grip(g):
    base(g, (0.045, 0.045, 0.05), 0.42)
    g.ro += 0.12 * (g.n16 - 0.5)
    if g.Z is not None:           # svart eloksering slitt ned til aluminium der hånda tar
        hold = ss(0.92, 1.05, g.Z) * ss(1.38, 1.22, g.Z)
        mix(g, (0.7, 0.7, 0.68), ss(0.25, 0.75, hold * (0.75 + 0.5 * g.n256) + 0.12 * (g.n16 - 0.5)), ro=0.28, me=1.0)
        mix(g, (0.25, 0.23, 0.2), 0.35 * (1 - hold) * ss(0.4, 0.8, g.n64), ro=0.7)
    t = ss(0.003, 0.0005, g.de - 0.002 * g.n16) * ss(0.25, 0.55, g.n64)
    mix(g, (0.7, 0.7, 0.68), 0.85 * t, ro=0.3, me=1.0)


def rubber(g):
    base(g, (0.035, 0.035, 0.035), 0.85)
    mix(g, (0.3, 0.28, 0.25), 0.3 * ss(0.5, 0.9, g.n64))


def glass(g):
    base(g, (0.55, 0.62, 0.62), 0.05)


SURF = {'enamel': enamel, 'darksteel': darksteel, 'alu': alu, 'blackpaint': blackpaint, 'void': void, 'lit': lit, 'liner': liner,
        'linerpaint': linerpaint, 'galv': galv, 'zinc': zinc, 'steel': steel, 'plastic': plastic, 'rubber': rubber, 'grip': grip, 'glass': glass}

for r in META['rects']:
    px, py, pw, ph = r['px']
    W, H = r['size_m']
    g = G()
    g.r, g.feat, g.info, g.W, g.H = r, r['feat'], r['info'], W, H
    g.ppm = PPM * r['dens']
    jj = np.clip((np.arange(pw + 2 * E) - E + 0.5) / pw, 0, 1)
    ii = np.clip(1 - (np.arange(ph + 2 * E) - E + 0.5) / ph, 0, 1)
    g.X, g.Y = np.meshgrid(jj * W, ii * H)
    g.X, g.Y = g.X.astype(np.float32), g.Y.astype(np.float32)
    g.Z = (r['zmap'][0] + g.Y / H * (r['zmap'][1] - r['zmap'][0])) if r['zmap'] else None
    g.de = np.minimum(np.minimum(g.X, W - g.X), np.minimum(g.Y, H - g.Y))
    ox, oy = (r['id'] * 131) % 500, (r['id'] * 197) % 500
    for k, n in NZ.items():
        setattr(g, k, n[oy:oy + ph + 2 * E, ox:ox + pw + 2 * E])
    SURF[r['surf']](g)
    c, ro, me, ht = g.c, g.ro, g.me, g.ht
    if r['rot']:                                  # samme vending som Rect.uv i cooler_geom.py
        c, ro, me, ht = (a[::-1, ::-1].swapaxes(0, 1) for a in (c, ro, me, ht))
    hh, ww = ro.shape
    gy, gx = np.gradient(ht.astype(np.float32))
    n = np.stack([-gx * g.ppm, gy * g.ppm, np.ones_like(gx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    y0, x0 = py - E, px - E
    BC[y0:y0 + hh, x0:x0 + ww] = c
    RO[y0:y0 + hh, x0:x0 + ww] = ro
    ME[y0:y0 + hh, x0:x0 + ww] = me
    NR[y0:y0 + hh, x0:x0 + ww] = n

ao_path = OUT / 'T_CalicheLift_Cooler_AO.png'
if ao_path.is_file():
    ao = np.asarray(Image.open(ao_path).convert('L').resize((S, S), Image.BILINEAR), np.float32) / 255
    ao = np.clip(ao * 1.08, 0, 1)
    lit_mask = np.zeros((S, S), bool)
    for r in META['rects']:
        if r['surf'] == 'lit':
            px, py, pw, ph = r['px']
            w, h = (ph, pw) if r['rot'] else (pw, ph)
            lit_mask[py - E:py + h + E, px - E:px + w + E] = True
    k = np.where(lit_mask, 1.0, 1 - 0.8 * (1 - ao))
    BC *= k[..., None]
    RO += 0.12 * (1 - ao) * (~lit_mask)
    print('AO ganget inn fra', ao_path.name)


def save(a, name, mode):
    Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8), mode).save(OUT / name, optimize=False, compress_level=6)
    print('skrev', name, a.shape)


save(BC, 'T_CalicheLift_Cooler_BC.png', 'RGB')
save(NR * 0.5 + 0.5, 'T_CalicheLift_Cooler_N.png', 'RGB')
save(NR * np.array([0.5, -0.5, 0.5], np.float32) + 0.5, 'T_CalicheLift_Cooler_N_DX.png', 'RGB')      # samme kart for Unreal (grønn snudd)
save(RO, 'T_CalicheLift_Cooler_R.png', 'L')
save(ME, 'T_CalicheLift_Cooler_M.png', 'L')
Image.fromarray((np.clip(BC, 0, 1) * 255).astype(np.uint8), 'RGB').resize((1024, 1024), Image.LANCZOS).save(OUT / 'atlas_oversikt.jpg', quality=88)
