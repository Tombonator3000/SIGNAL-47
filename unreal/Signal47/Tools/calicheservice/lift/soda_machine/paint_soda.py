"""Maler kartene til brusautomaten (BC, N, N_DX, R, M, 2048 px) rett i oeyrommet fra soda_spec.py.

  <venv>/bin/python paint_soda.py UTMAPPE

Ingen Blender. All slitasje har aarsak: solbleking mot soer og oppover, rust ved foten og under skruer og lister,
avskalling langs doerkanter, riper rundt myntinnkast og uttak, sparkemerker paa sparkeplata, stoev fra plata.
Tekst er engelsk, merkene er Toms egne oppdiktede (gs_labels.py). Fast seed (crc32 av oeynavnet).
"""
import math
import os
import sys
import json
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import liftkit as K
import liftpaint as P
import soda_spec as S
from liftpaint import Canvas, col, hexc, sstep

OUT = os.path.abspath(sys.argv[1])
k0, k1 = S.kits(os.path.join(OUT, 'layout.json'), repack=True)
A = P.Atlas(k0, bg=(0.40, 0.14, 0.12))

RED, REDD = (0.63, 0.105, 0.085), (0.50, 0.07, 0.06)
WHITE = (0.87, 0.85, 0.78)
PAL = dict(red=(RED, 0.40, 0.0), black=((0.075, 0.075, 0.075), 0.5, 0.0), galv=((0.56, 0.57, 0.56), 0.5, 0.9), alu=((0.77, 0.77, 0.76), 0.36, 1.0),
           steel=((0.60, 0.60, 0.585), 0.33, 1.0), chrome=((0.84, 0.84, 0.85), 0.14, 1.0), rubber=((0.045, 0.045, 0.045), 0.9, 0.0),
           dark=((0.035, 0.035, 0.035), 0.65, 0.0), brass=((0.66, 0.52, 0.24), 0.35, 1.0), smoke=((0.10, 0.075, 0.06), 0.22, 0.0), panel=((0.9, 0.9, 0.85), 0.2, 0.0), button=((0.9, 0.88, 0.76), 0.25, 0.0))
GROUND = -0.05
BRAND = dict([('FIZZ COLA', 0xb01818), ('LIME RICKY', 0x2f9238), ('SUNNY ORANGE', 0xe8781c), ('DR. PECOS', 0x5a1a20), ('OLD CORRAL', 0x6a3a1a)])


def at(cv, x=None, y=None, z=None):
    i = cv.i
    p = np.array([i.O[0] if x is None else x, i.O[1] if y is None else y, i.O[2] if z is None else z], float) - i.O
    return float(p @ i.U), float(p @ i.V)


def sunk(isl):
    """Hvor mye sol flaten faar: topp og soer mest, front (oest) middels, nord og bak minst."""
    n = isl.N
    return max(0.12, 0.85 * max(0, n[2]) + 0.62 * max(0, n[1]) + 0.45 * max(0, n[0]) + 0.22 * max(0, -n[1]))


def band(cv, zlo=0.455, zhi=0.575):
    """Det hvite baandet rundt hele automaten, med tynne striper."""
    _, v0 = at(cv, z=zlo); _, v1 = at(cv, z=zhi)
    cv.paint(cv.rect(-1, v0, 9, v1), WHITE, r=0.42)
    for vv in (v0 - 0.012, v1 + 0.006):
        cv.paint(cv.rect(-1, vv, 9, vv + 0.006), WHITE)


def painted_wear(cv, fade=None, chips=0.45, rust=1.0, dust=0.55):
    cv.tone(0.07)
    cv.fade(min(0.8, sunk(cv.i) * 1.05) if fade is None else fade)
    if cv.i.N[2] < 0.5 and cv.h > 0.5:                      # regn og stoev har rent fra toppen
        for kx in np.linspace(0.03, cv.w - 0.03, max(3, int(cv.w / 0.07))):
            cv.streak(kx + 0.015 * math.sin(kx * 61), cv.h - 0.003, 0.08 + 0.30 * ((kx * 17.3) % 1), 0.009, c=(0.25, 0.19, 0.15), a=0.22)
    cv.bc *= (1 - 0.16 * sstep(0.45, 0.8, cv.n(0.3, 21, octaves=3)))[..., None]
    if chips:
        cv.chips(0.007, chips)
    if rust:
        cv.rust_low(0.03, 0.20, rust)
    if dust:
        cv.dust(GROUND, 0.45, dust)


def logo(cv, u, v, cap, c, shadow=None, stroke=0.0):
    """Fizz-ordmerket: skraa, fet antikva med sving under."""
    if shadow is not None:
        cv.paint(cv.text('Fizz', u + cap * 0.035, v - cap * 0.035, cap, 'serifbi', 'mm', stroke=stroke), shadow, a=0.8)
    cv.paint(cv.text('Fizz', u, v, cap, 'serifbi', 'mm', stroke=stroke), c)
    w = cap * 1.25

    def sw(d, X, Y, Sx):
        pts = []
        for k in range(41):
            t = k / 40.0
            x = u - w + 2 * w * t
            y = v - cap * 0.78 - cap * 0.10 * math.sin(t * math.pi * 1.1 - 0.4)
            pts.append((x, y, cap * (0.02 + 0.09 * math.sin(t * math.pi) ** 1.5)))
        poly = [(X(x), Y(y + t / 2)) for (x, y, t) in pts] + [(X(x), Y(y - t / 2)) for (x, y, t) in reversed(pts)]
        d.polygon(poly, fill=255)
    cv.paint(cv.pil(sw), c)


# ---------------------------------------------------------------- flatene
def door_front(cv):
    D, Sg, H, C = S.DOOR, S.SIGN, S.HOLE, S.COL
    band(cv)
    u0, v0 = at(cv, y=0.0, z=0.515)
    cv.paint(cv.text('ICE COLD DRINKS', u0, v0, 0.058, 'sansb', 'mm', track=0.12), REDD)
    ut, vt = at(cv, y=-0.13, z=1.782)
    cv.paint(cv.text('SERVE YOURSELF', ut, vt, 0.024, 'sansb', 'mm', track=0.35), WHITE, a=0.9)
    painted_wear(cv, chips=0.5)
    # skygge og skitt rundt lister og plater (AO i BC)
    for (y0, y1, z0, z1, g) in ((Sg['y0'] - 0.028, Sg['y1'] + 0.028, Sg['z0'] - 0.028, Sg['z1'] + 0.028, 0.012), (C['y0'], C['y1'], C['z0'], C['z1'], 0.01),
                                (H['y0'] - 0.02, H['y1'] + 0.02, H['z0'] - 0.02, H['z1'] + 0.02, 0.012)):
        a, b = at(cv, y=y0, z=z0); c, d = at(cv, y=y1, z=z1)
        cv.shade(cv.rect(a - g, b - g, c + g, d + g, soft=g * 0.8), 0.45)
        # renning under nedre hjoerner og langs underkanten
        for uu in (a + 0.004, c - 0.004, a + (c - a) * 0.37, a + (c - a) * 0.71):
            cv.streak(uu, b - 0.002, 0.07 + 0.09 * ((uu * 37) % 1), 0.006, a=0.55)
    # sparke- og stoetmerker lavt, riper rundt uttaket (hender, flasker, kasser)
    a, b = at(cv, y=H['y0'], z=H['z0']); c, d = at(cv, y=H['y1'], z=H['z1'])
    cv.scratches(70, (a - 0.05, b - 0.12, c + 0.05, d + 0.06), a=0.45, lmax=0.07)
    cv.scratches(40, (0.0, 0.0, cv.w, 0.42), c=(0.2, 0.12, 0.09), a=0.6, lmax=0.10, seed=3)
    cv.dent(*at(cv, y=-0.31, z=0.52), 0.08, 0.010)
    cv.dent(*at(cv, y=0.33, z=0.21), 0.05, 0.004)
    # lappen ved uttaket: gulnet papir med maskeringsteip
    a, b = at(cv, y=0.205, z=0.215); c, d = at(cv, y=0.435, z=0.375)
    paper = cv.rect(a, b, c, d)
    cv.paint(paper, (0.86, 0.80, 0.62), r=0.85, h=0.0003)
    cv.bc *= (1 - 0.10 * paper * cv.n(0.03, 41))[..., None]
    for (tx, ty) in ((a + 0.02, d - 0.004), (c - 0.02, d - 0.004)):
        cv.paint(cv.rect(tx - 0.025, ty - 0.012, tx + 0.025, ty + 0.012), (0.80, 0.72, 0.50), r=0.6, a=0.9, h=0.0002)
    um = (a + c) / 2
    for n, (t, cp) in enumerate((('MACHINE EATS', 0.021), ('QUARTERS', 0.027), ('TELL THE CLERK', 0.017))):
        cv.paint(cv.text(t, um + 0.003 * math.sin(n * 2.1), d - 0.038 - n * 0.043, cp, 'sansbi', 'mm', shear=0.08), (0.08, 0.08, 0.16), a=0.92)
    cv.paint(cv.rect(a + 0.03, b + 0.012, c - 0.03, b + 0.015), (0.08, 0.08, 0.16), a=0.7)


def sign(cv):
    w, h = cv.w, cv.h
    t = cv.v / h
    cv.bc[:] = col((0.80, 0.075, 0.06))[None, None] * (0.86 + 0.14 * t[..., None])
    # hvit boelge nederst
    wave = h * (0.36 + 0.035 * np.sin(cv.u / w * math.pi * 2.0 + 0.6))
    wm = np.clip((wave - cv.v) * cv.ppm + 0.5, 0, 1)
    cv.paint(wm, (0.97, 0.95, 0.88))
    cv.paint(np.clip((wave + 0.014 - cv.v) * cv.ppm + 0.5, 0, 1) - np.clip((wave + 0.006 - cv.v) * cv.ppm + 0.5, 0, 1), (0.97, 0.95, 0.88))
    # bobler i det roede
    rng = np.random.RandomState(8612)
    for _ in range(26):
        bu, bv = rng.uniform(0.04, w - 0.04), rng.uniform(0.42 * h, 0.97 * h)
        r = rng.uniform(0.006, 0.026)
        if abs(bv - 0.74 * h) < 0.16 and abs(bu - w / 2) < 0.22:
            continue
        cv.paint(cv.ring(bu, bv, r - 0.0025, r), (1.0, 0.86, 0.82), a=0.55)
        cv.paint(cv.disc(bu - r * 0.35, bv + r * 0.35, r * 0.18), (1, 0.95, 0.92), a=0.6)
    logo(cv, w / 2, 0.76 * h, 0.165, (0.99, 0.97, 0.92), shadow=(0.38, 0.02, 0.02))
    cv.paint(cv.text('COLA', w / 2, 0.555 * h, 0.05, 'sansb', 'mm', track=0.7), (0.99, 0.97, 0.92))
    cv.paint(cv.text('SINCE 1931', w / 2, 0.487 * h, 0.014, 'sansb', 'mm', track=0.5), (1.0, 0.86, 0.80))
    cv.paint(cv.text('ICE COLD', w / 2 - 0.045, 0.245 * h, 0.066, 'sansb', 'mm', squeeze=0.9), (0.72, 0.06, 0.05))
    cv.paint(cv.text('DRINKS', w / 2 - 0.045, 0.150 * h, 0.046, 'sansb', 'mm', track=0.28, squeeze=0.9), (0.72, 0.06, 0.05))
    # prisstjerne
    pu, pv, pr = w - 0.085, 0.085 * h + 0.03, 0.062

    def star(d, X, Y, Sx):
        pts = []
        for k in range(28):
            a = math.pi * 2 * k / 28
            rr = pr * (1.0 if k % 2 == 0 else 0.84)
            pts.append((X(pu + rr * math.cos(a)), Y(pv + rr * math.sin(a))))
        d.polygon(pts, fill=255)
    cv.paint(cv.pil(star), (0.98, 0.80, 0.16))
    cv.paint(cv.text('50¢', pu, pv, 0.042, 'sansb', 'mm'), (0.62, 0.05, 0.04))
    # tynn innrammingsstrek
    cv.paint(cv.frame(0.014, 0.014, w - 0.014, h - 0.014, 0.003, rad=0.02), (0.99, 0.95, 0.88), a=0.8)
    # baklys: to roer, moerkere mot kanter og bunn, gulnet plast, bleket trykk
    tube = 0.80 + 0.20 * (np.exp(-((cv.u - 0.28 * w) / (0.16 * w)) ** 2) + np.exp(-((cv.u - 0.72 * w) / (0.16 * w)) ** 2))
    vig = 0.78 + 0.22 * sstep(0.0, 0.07, cv.edge)
    low = 0.80 + 0.20 * sstep(0.0, 0.22, cv.v)
    cv.bc *= (tube * vig * low)[..., None]
    cv.bc *= col((1.0, 0.965, 0.86))[None, None]
    f = 0.22 * (0.5 + cv.n(0.2, 3))
    lum = cv.bc @ np.array([0.3, 0.55, 0.15], np.float32)
    cv.bc += ((cv.bc * 0.6 + lum[..., None] * 0.4 + 0.05) - cv.bc) * f[..., None]
    # doede insekter og stoev som har samlet seg nederst bak plata
    pile = (cv.v < 0.012 + 0.012 * cv.n(0.03, 5)) * 0.75
    cv.shade(pile, 0.8)
    sp = (cv.n(0.004, 6, octaves=2) > 0.80) * (cv.v < 0.11) * (1 - cv.v / 0.11)
    cv.shade(sp, 0.7)
    # sprekk fra nedre venstre hjoerne
    pts = [(0.0, 0.10), (0.05, 0.16), (0.075, 0.25), (0.13, 0.30), (0.15, 0.39)]

    def crack(d, X, Y, Sx):
        d.line([(X(x), Y(y)) for x, y in pts], fill=255, width=max(1, int(Sx(0.0014))))
        d.line([(X(0.075), Y(0.25)), (X(0.04), Y(0.30))], fill=255, width=max(1, int(Sx(0.001))))
    ck = cv.pil(crack)
    cv.paint(ck, (0.12, 0.05, 0.04), a=0.75, h=-0.0004)
    cv.r[:] = 0.16 + 0.10 * cv.n(0.05, 7)
    cv.r += sstep(0.3, 0.0, cv.v) * 0.25 * cv.n(0.03, 8)        # stoev nederst paa utsiden
    cv.scratches(25, a=0.18, lmax=0.2)


def button(cv, n):
    name = S.SELECT[n]
    c = hexc(BRAND[name])
    w, h = cv.w, cv.h
    cv.bc[:] = col((0.95, 0.92, 0.78))
    cv.paint(cv.rect(0.006, 0.006, 0.048, h - 0.006, rad=0.004), c)
    cv.paint(cv.disc(0.027, h / 2, 0.013), (0.97, 0.95, 0.88))
    cv.paint(cv.disc(0.027, h / 2, 0.008), c)
    words = name.split(' ')
    if len(words) == 1:
        words = [name, '']
    for j, wd in enumerate(words[:2]):
        cv.paint(cv.text(wd, 0.056, h / 2 + 0.014 - j * 0.027, 0.0165, 'narrowb', 'lm'), c * 0.8)
    if n != 2:
        cv.paint(cv.text('PUSH', w - 0.008, 0.012, 0.007, 'sansb', 'rm'), (0.3, 0.3, 0.3))
    cv.bc *= (0.80 + 0.20 * sstep(0.0, 0.012, cv.edge))[..., None]
    if n == 4:
        cv.bc *= 0.42                                           # paeren bak denne har gaatt
    if n == 2:
        cv.paint(cv.rect(w - 0.064, 0.005, w - 0.005, 0.023, rad=0.002), (0.78, 0.10, 0.08))
        cv.paint(cv.text('SOLD OUT', w - 0.0345, 0.014, 0.0085, 'sansb', 'mm'), (1.0, 0.93, 0.85))
    # fingerfett midt paa, slitt trykk
    g = cv.disc(w * 0.55, h * 0.5, 0.03, soft=0.02) * cv.n(0.01, 3)
    cv.bc += (col((0.80, 0.76, 0.62)) - cv.bc) * (g * 0.35)[..., None]
    cv.r[:] = 0.22 + 0.3 * g
    cv.hgt += sstep(0.0, 0.004, cv.edge) * 0.0006


def colplate(cv):
    C = S.COL
    cv.brushed(0.07)
    cv.tone(0.04)
    u, v = at(cv, y=0.32, z=1.712)
    cv.paint(cv.text('MAKE SELECTION', u, v, 0.0135, 'sansb', 'mm', track=0.15), (0.08, 0.08, 0.08), a=0.9, r=0.5)
    for (y0, y1, z0, z1) in S.BUTTONS:                          # skygge og fett rundt knappene
        a, b = at(cv, y=y0, z=z0); c, d = at(cv, y=y1, z=z1)
        cv.shade(cv.rect(a - 0.006, b - 0.008, c + 0.006, d + 0.004, soft=0.006), 0.45)
        cv.grime(cv.rect(a - 0.012, b - 0.012, c + 0.012, d + 0.012, soft=0.012), a=0.25)
    # prisvindu
    a, b = at(cv, y=0.24, z=0.985); c, d = at(cv, y=0.40, z=1.055)
    cv.paint(cv.rect(a, b, c, d, rad=0.004), (0.03, 0.03, 0.03), r=0.2, m=0.0, h=-0.0008)
    cv.paint(cv.text('PRICE', a + 0.012, (b + d) / 2, 0.010, 'sansb', 'lm'), (0.75, 0.75, 0.7))
    cv.paint(cv.text('50¢', c - 0.012, (b + d) / 2, 0.036, 'sansb', 'rm'), (0.96, 0.90, 0.70))
    # tekst ved innkast og retur
    u, v = at(cv, y=0.365, z=0.853)
    cv.paint(cv.text('NICKELS', u, v + 0.008, 0.0075, 'narrowb', 'mm'), (0.08, 0.08, 0.08), a=0.85)
    cv.paint(cv.text('DIMES  QUARTERS', u - 0.03, v - 0.006, 0.0075, 'narrowb', 'mm'), (0.08, 0.08, 0.08), a=0.85)
    u, v = at(cv, y=0.265, z=0.868)
    cv.paint(cv.text('COIN RETURN', u + 0.01, v + 0.1, 0.0075, 'narrowb', 'mm'), (0.08, 0.08, 0.08), a=0.85)
    a, b = at(cv, y=0.265, z=0.67); c, d = at(cv, y=0.375, z=0.755)
    cv.paint(cv.rect(a, b, c, d), (0.02, 0.02, 0.02), r=0.5, m=0.0, h=-0.002)
    cv.paint(cv.rect(a + 0.004, b + 0.03, c - 0.004, b + 0.033), (0.3, 0.3, 0.3), m=0.6)
    for sx in (-0.02, 0.02):
        cv.shade(cv.rect(a - 0.004 + min(sx, 0) + 0.02, b - 0.02, c + 0.004, d + 0.01, soft=0.008), 0.12)
    # servicemerke nederst
    a, b = at(cv, y=0.215, z=0.607); c, d = at(cv, y=0.425, z=0.648)
    lab = cv.rect(a, b, c, d, rad=0.003)
    cv.paint(lab, (0.88, 0.80, 0.30), r=0.55, m=0.0, h=0.0002)
    cv.paint(cv.text('FOR SERVICE CALL', (a + c) / 2, d - 0.011, 0.0085, 'narrowb', 'mm'), (0.05, 0.05, 0.05))
    cv.paint(cv.text('555-0126', (a + c) / 2, b + 0.012, 0.012, 'sansb', 'mm'), (0.05, 0.05, 0.05))
    for (y, z) in ((0.212, 0.612), (0.428, 0.612), (0.212, 1.728), (0.428, 1.728), (0.212, 1.17), (0.428, 1.17)):
        cv.screw(*at(cv, y=y, z=z), r=0.0055, rust=0.5)
    # mynter og noekler har ripet opp rundt innkast og laas
    a, b = at(cv, y=0.30, z=0.78); c, d = at(cv, y=0.41, z=0.99)
    cv.scratches(110, (a, b, c, d), c=(0.9, 0.9, 0.9), a=0.5, lmax=0.035)
    a, b = at(cv, y=0.32, z=0.815)
    cv.grime(cv.ring(a, b, 0.02, 0.05), a=0.3)
    cv.dust(GROUND, 0.9, 0.18)


def coinslot(cv):
    w, h = cv.w, cv.h
    cv.brushed(0.04)
    cv.hgt += cv.frame(0.004, 0.004, w - 0.004, h - 0.004, 0.006, rad=0.006) * 0.001
    sl = cv.rect(w / 2 - 0.0028, h / 2 - 0.021, w / 2 + 0.0028, h / 2 + 0.021, rad=0.002)
    cv.paint(sl, (0.01, 0.01, 0.01), r=0.6, m=0.0, h=-0.003)
    cv.scratches(45, c=(0.95, 0.95, 0.95), a=0.6, lmax=0.03)
    cv.grime(cv.ring(w / 2, h / 2, 0.012, 0.035), a=0.25)


def retlever(cv):
    cv.brushed(0.04)
    cv.paint(cv.text('PUSH', cv.w / 2, cv.h / 2, 0.010, 'sansb', 'mm'), (0.05, 0.05, 0.05), a=0.85, h=-0.0004)
    cv.grime(cv.disc(cv.w / 2, cv.h * 0.4, 0.03, soft=0.02), a=0.2)


def lockcap(cv):
    w = cv.w
    cv.paint(cv.disc(w / 2, w / 2, 0.011), (0.72, 0.60, 0.32), r=0.3, m=1.0, h=0.0005)
    cv.paint(cv.rect(w / 2 - 0.0012, w / 2 - 0.007, w / 2 + 0.0012, w / 2 + 0.007), (0.02, 0.02, 0.02), m=0.0, h=-0.002)
    cv.scratches(20, c=(0.95, 0.95, 0.95), a=0.5, lmax=0.02)


def side(cv, south):
    band(cv)
    u, v = at(cv, x=-0.065, z=1.22)
    cv.paint(cv.disc(u, v, 0.235), WHITE, r=0.42)
    cv.paint(cv.ring(u, v, 0.212, 0.220), REDD)
    logo(cv, u, v + 0.03, 0.125, REDD)
    cv.paint(cv.text('COLA', u, v - 0.125, 0.034, 'sansb', 'mm', track=0.6), REDD)
    # klistremerker
    if south:
        a, b = at(cv, x=-0.30, z=1.62)
        lab = cv.rect(a - 0.10, b - 0.035, a + 0.10, b + 0.035, rad=0.004)
        cv.paint(lab, (0.90, 0.88, 0.80), r=0.5, h=0.00015)
        cv.paint(cv.text('PROPERTY OF', a, b + 0.018, 0.009, 'sansb', 'mm', track=0.2), (0.1, 0.1, 0.1))
        cv.paint(cv.text('FIZZ BOTTLING CO.', a, b + 0.001, 0.0125, 'sansb', 'mm'), (0.55, 0.06, 0.05))
        cv.paint(cv.text('CALICHE, N.M.', a, b - 0.018, 0.009, 'sansb', 'mm', track=0.2), (0.1, 0.1, 0.1))
        a, b = at(cv, x=0.05, z=0.80)
        st = cv.rect(a - 0.14, b - 0.04, a + 0.14, b + 0.04, rad=0.006)
        torn = st * (cv.n(0.03, 51) > 0.33)
        cv.paint(torn, (0.10, 0.20, 0.42), r=0.45, h=0.00015)
        cv.paint(cv.text('GO ROADRUNNERS', a, b + 0.010, 0.019, 'narrowb', 'mm') * torn, (0.96, 0.82, 0.20))
        cv.paint(cv.text("CALICHE HIGH  '86", a, b - 0.019, 0.011, 'sansb', 'mm') * torn, (0.95, 0.95, 0.9))
        cv.paint(st * (1 - (cv.n(0.03, 51) > 0.33)), (0.80, 0.76, 0.66), a=0.75, r=0.8)     # papirrest der merket er revet av
    else:
        a, b = at(cv, x=0.0, z=1.60)
        st = cv.rect(a - 0.09, b - 0.06, a + 0.09, b + 0.06, rad=0.004)
        cv.paint(st * (cv.n(0.025, 52) > 0.45), (0.80, 0.76, 0.66), a=0.8, r=0.8)
        cv.paint(cv.text('NO REFUNDS', a, b + 0.015, 0.016, 'sansb', 'mm') * st * (cv.n(0.025, 52) > 0.45), (0.5, 0.06, 0.05))
        cv.paint(cv.text('SEE ATTENDANT', a, b - 0.015, 0.012, 'sansb', 'mm') * st * (cv.n(0.025, 52) > 0.45), (0.1, 0.1, 0.1))
    painted_wear(cv, chips=0.4)
    for (x, z) in ((-0.36, 1.79), (0.23, 1.79), (-0.36, 0.07), (0.23, 0.07), (-0.065, 0.07)):
        cv.screw(*at(cv, x=x, z=z), r=0.006, rust=0.8)
    if south:
        cv.dent(*at(cv, x=-0.12, z=0.62), 0.12, 0.014)
        cv.dent(*at(cv, x=0.10, z=1.02), 0.07, 0.008)
        cv.scratches(30, (0, 0.3, cv.w, 1.1), c=(0.78, 0.6, 0.55), a=0.4, lmax=0.2)
    else:
        cv.dent(*at(cv, x=0.05, z=0.85), 0.09, 0.010)
        cv.scratches(18, (0, 0.3, cv.w, 1.1), c=(0.78, 0.6, 0.55), a=0.4, lmax=0.15)


def door_side(cv):
    band(cv)
    painted_wear(cv, chips=0.6)


def back(cv):
    V = S.VENT
    cv.bc[:] = col((0.17, 0.17, 0.165))
    cv.r[:] = 0.6
    cv.tone(0.10)
    a, b = at(cv, y=V['y1'], z=V['z0']); c, d = at(cv, y=V['y0'], z=V['z1'])
    a, c = min(a, c), max(a, c)
    cv.paint(cv.rect(a, b, c, d), (0.02, 0.02, 0.02), r=0.8, h=-0.004)
    # servicepanel oeverst: fuge, skruer, typeskilt
    a, b = at(cv, y=0.40, z=0.82); c, d = at(cv, y=-0.40, z=1.72)
    a, c = min(a, c), max(a, c)
    for (x0, y0, x1, y1) in ((a, b, c, b), (a, d, c, d), (a, b, a, d), (c, b, c, d)):
        cv.seam(x0, y0, x1, y1, 0.004, 0.0015)
    for uu in np.linspace(a + 0.03, c - 0.03, 5):
        for vv in (b + 0.025, d - 0.025):
            cv.screw(uu, vv, 0.006, rust=0.9)
    pu, pv = (a + c) / 2, d - 0.16
    cv.paint(cv.rect(pu - 0.11, pv - 0.06, pu + 0.11, pv + 0.06, rad=0.004), (0.72, 0.72, 0.70), r=0.4, m=1.0, h=0.0004)
    for n, (t, cp) in enumerate((('FIZZ BOTTLING CO.', 0.013), ('VENDOR MODEL V-64', 0.010), ('115 V  60 HZ  9.5 A', 0.010), ('SERIAL 08612', 0.010))):
        cv.paint(cv.text(t, pu, pv + 0.038 - n * 0.026, cp, 'sansb', 'mm'), (0.05, 0.05, 0.05), m=0.0)
    cv.rust_low(0.03, 0.22, 1.0)
    cv.dust(GROUND, 0.6, 0.6)


def cap_top(cv):
    cv.tone(0.08, 0.1)
    sp = cv.n(0.012, 3, octaves=3)
    cv.paint(sstep(0.62, 0.8, sp) * 0.5, (0.74, 0.75, 0.74), r=0.6)           # sinkblomst
    cv.dust_top(0.6)
    rng = np.random.RandomState(31)
    for _ in range(4):                                                           # fugleskitt
        x, y = rng.uniform(0.1, cv.w - 0.1), rng.uniform(0.1, cv.h - 0.1)
        for _ in range(5):
            cv.paint(cv.disc(x + rng.normal(0, 0.012), y + rng.normal(0, 0.012), rng.uniform(0.004, 0.014)), (0.90, 0.89, 0.84), r=0.9, m=0.0)
    cv.paint(cv.ring(cv.w * 0.3, cv.h * 0.62, 0.030, 0.034) * (0.5 + cv.n(0.01, 9)), (0.36, 0.18, 0.08), r=0.85, m=0.0, a=0.8)   # ring etter en boks
    k = cv.rust_low(-99, 0.01, 0.0)
    cv.paint((cv.n(0.02, 11) > 0.78) * (1 - sstep(0.0, 0.03, cv.edge)), (0.36, 0.18, 0.08), r=0.85, m=0.0, a=0.8)


def kick(cv):
    cv.tone(0.2, 0.05)
    cv.scratches(90, c=(0.42, 0.40, 0.37), a=0.6, lmax=0.14)
    cv.scratches(30, c=(0.30, 0.15, 0.08), a=0.7, lmax=0.06, seed=5)
    cv.chips(0.01, 0.6, c=(0.30, 0.15, 0.08))
    cv.dust(GROUND, 0.25, 0.9)


def flap_front(cv):
    w, h = cv.w, cv.h
    cv.paint(cv.text('PUSH', w / 2, h * 0.55, 0.034, 'sansb', 'mm', track=0.5), (0.80, 0.78, 0.70), a=0.55)
    cv.scratches(120, c=(0.45, 0.42, 0.38), a=0.45, lmax=0.12)
    g = cv.rect(0.05, 0.0, w - 0.05, h * 0.6, soft=0.05) * cv.n(0.03, 3)
    cv.paint(g, (0.22, 0.19, 0.16), a=0.5, r=0.55)                               # matt der hender skyver
    cv.dust(GROUND, 0.5, 0.25)


def tray(cv):
    cv.brushed(0.06, vertical=False)
    cv.scratches(160, c=(0.9, 0.9, 0.9), a=0.5, lmax=0.10)
    sp = sstep(0.45, 0.7, cv.n(0.06, 3)) * 0.75
    cv.paint(sp, (0.16, 0.08, 0.04), r=0.25, m=0.0)                              # inntoerket brus
    cv.dust_top(0.35)


def generic(cv):
    kd = cv.i.kind
    if kd == 'red':
        band(cv) if cv.i.N[2] == 0 and cv.h > 1.0 else None
        painted_wear(cv)
    elif kd == 'black':
        cv.tone(0.2, 0.05)
        cv.chips(0.004, 0.35, c=(0.28, 0.15, 0.08))
        cv.rust_low(-0.10, 0.12, 1.0)
        cv.dust(GROUND, 0.5, 0.75)
        if cv.i.N[2] > 0.3:
            cv.dust_top(0.6)
    elif kd in ('alu', 'steel', 'chrome', 'galv', 'brass'):
        cv.brushed(0.05, vertical=cv.h >= cv.w)
        if kd == 'alu':
            cv.paint(sstep(0.70, 0.85, cv.n(0.006, 3, octaves=2)) * 0.6, (0.86, 0.86, 0.84), r=0.7, m=0.3)    # hvit oksid
        if kd in ('steel', 'galv') and cv.z.min() < 0.3:
            cv.rust_low(-0.11, 0.16, 1.0)
        if kd == 'galv':
            cv.paint(sstep(0.66, 0.82, cv.n(0.012, 3, octaves=3)) * 0.4, (0.74, 0.75, 0.74), r=0.6)
        cv.dust(GROUND, 0.5, 0.35)
    elif kd == 'dark':
        cv.tone(0.4, 0.04)
        cv.scratches(40, c=(0.25, 0.25, 0.25), a=0.5, lmax=0.1)
    elif kd == 'smoke':
        cv.scratches(30, c=(0.4, 0.38, 0.35), a=0.4, lmax=0.1)
    elif kd == 'rubber':
        cv.tone(0.3, 0.02)


SPECIAL = {'door.front': door_front, 'sign': sign, 'colplate.+x': colplate, 'coinslot.+x': coinslot, 'retlever.+x': retlever, 'lock.c1': lockcap,
           'cab.+y': lambda c: side(c, True), 'cab.-y': lambda c: side(c, False), 'door.+y': door_side, 'door.-y': door_side, 'cab.-x': back,
           'cap.+z': cap_top, 'kick.+x': kick, 'flap.+x': flap_front, 'chute.tray': tray}
for n in range(6):
    SPECIAL['btn%d.+x' % n] = (lambda c, n=n: button(c, n))

for key, isl in sorted(k0.isl.items()):
    base, rough, metal = PAL[isl.kind]
    cv = Canvas(isl, base, rough, metal)
    SPECIAL.get(key, generic)(cv)
    A.put(cv, nstr=1.0, micro=0.0 if isl.kind in ('panel', 'button', 'chrome') else 0.00005)
missing, bad = A.save(OUT, S.TSET)
rep = dict(tex=k0.tex, px_per_m=round(k0.D, 1), atlas_fill=round(k0.fill, 3), islands=len(k0.isl), missing=missing, banned=bad, texts=sorted(set(P.TEXTS)),
           density={k: round(i.ppm) for k, i in k0.isl.items() if k in ('door.front', 'sign', 'cab.+y', 'cab.-x', 'cap.+z', 'colplate.+x', 'btn0.+x')})
json.dump(rep, open(os.path.join(OUT, 'paint_report.json'), 'w'), indent=1)
print(json.dumps(rep, indent=1))
assert not missing and not bad, (missing, bad)
