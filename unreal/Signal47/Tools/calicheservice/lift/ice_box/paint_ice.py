"""Maler kartene til isboksen (BC, N, N_DX, R, M, 2048 px) rett i oeyrommet fra ice_spec.py.

  <venv>/bin/python paint_ice.py UTMAPPE

Ingen Blender. Slitasjen har aarsak: kondens og smeltevann renner fra doerenes underkant og nedover fronten, rust
under hengsler, skruer og foten, rim inne i fryserommet og paa doerenes innside, haandfett ved haandtakene,
solbleking mot soer og oppover, caliche-stoev nederst og paa toppen. Engelsk tekst, oppdiktet merke.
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
import ice_spec as S
from liftpaint import Canvas, col, hexc, sstep

OUT = os.path.abspath(sys.argv[1])
k0, k1 = S.kits(os.path.join(OUT, 'layout.json'), repack=True)
A = P.Atlas(k0, bg=(0.70, 0.71, 0.70))

WHITE = (0.89, 0.89, 0.85)
BLUE, BLUED = (0.09, 0.25, 0.55), (0.06, 0.17, 0.42)
RED = (0.72, 0.09, 0.07)
SNOW = (0.97, 0.98, 1.0)
PAL = dict(white=(WHITE, 0.36, 0.0), blue=(BLUE, 0.38, 0.0), black=((0.075, 0.075, 0.075), 0.5, 0.0), galv=((0.56, 0.57, 0.56), 0.5, 0.9),
           alu=((0.77, 0.77, 0.76), 0.36, 1.0), steel=((0.60, 0.60, 0.585), 0.33, 1.0), chrome=((0.84, 0.84, 0.85), 0.14, 1.0),
           rubber=((0.05, 0.05, 0.05), 0.9, 0.0), liner=((0.74, 0.77, 0.79), 0.45, 0.0), jamb=((0.80, 0.80, 0.76), 0.5, 0.0), bag=((0.78, 0.85, 0.90), 0.22, 0.0))
GROUND = -0.05


def at(cv, x=None, y=None, z=None):
    i = cv.i
    p = np.array([i.O[0] if x is None else x, i.O[1] if y is None else y, i.O[2] if z is None else z], float) - i.O
    return float(p @ i.U), float(p @ i.V)


def sunk(isl):
    n = isl.N
    return max(0.10, 0.85 * max(0, n[2]) + 0.62 * max(0, n[1]) + 0.45 * max(0, n[0]) + 0.22 * max(0, -n[1]))


def snow_text(cv, txt, u, v, cap, c, fnt='sansb', snow=0.07, track=0.0, squeeze=1.0, outline=None, icicles=True, seed=0):
    """Bokstaver med snoe paa alle flater som vender opp, og istapper under."""
    if outline is not None:
        cv.paint(cv.text(txt, u, v, cap, fnt, 'mm', stroke=cap * 0.045, track=track, squeeze=squeeze), outline)
    M = cv.text(txt, u, v, cap, fnt, 'mm', track=track, squeeze=squeeze)
    cv.paint(M, c)
    solid = M > 0.5
    run = np.zeros(cv.pw, np.int32)
    depth = np.zeros((cv.ph, cv.pw), np.int32)
    for r in range(cv.ph):
        run = (run + 1) * solid[r]
        depth[r] = run
    rng = np.random.RandomState(1986 + seed)
    kx = P.noise((1, cv.pw), max(2.0, cap * cv.ppm * 0.18), 77 + seed, octaves=3)[0]
    thick = (snow * cap * cv.ppm * (0.45 + 1.1 * kx)).astype(np.int32) + 1
    sn = solid & (depth <= thick[None, :])
    # snoeen ligger ogsaa litt oppaa (over bokstavkanten)
    up = np.zeros_like(sn)
    lift = max(1, int(snow * cap * cv.ppm * 0.6))
    up[:-lift] = sn[lift:]
    sn = sn | (up & ~solid) | up
    from PIL import Image, ImageFilter
    rim = np.asarray(Image.fromarray((sn * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(3)), np.float32) / 255.0
    cv.paint(rim, (0.52, 0.66, 0.84))
    cv.paint(sn.astype(np.float32), SNOW, r=0.75, h=0.0004)
    cv.shade((np.roll(sn, 2, 0) & solid & ~sn).astype(np.float32), 0.25)
    if icicles:
        cols = np.where(sn.any(0))[0]
        if len(cols):
            for _ in range(int(len(cols) / max(3.0, cap * cv.ppm * 0.16))):
                cx = int(rng.choice(cols))
                rows = np.where(sn[:, cx])[0]
                if not len(rows):
                    continue
                r0 = rows.max()
                ln = int(cap * cv.ppm * rng.uniform(0.06, 0.26))
                wd = max(1.0, cap * cv.ppm * rng.uniform(0.012, 0.03))
                for d in range(ln):
                    w = wd * (1 - d / ln)
                    a, b = int(round(cx - w)), int(round(cx + w)) + 1
                    if r0 + d < cv.ph:
                        cv.bc[r0 + d, max(0, a):b] = SNOW
                        cv.r[r0 + d, max(0, a):b] = 0.3
    return M


def flake(cv, u, v, r, c, a=1.0):
    def f(d, X, Y, Sx):
        wd = max(1, int(Sx(r * 0.13)))
        for k in range(6):
            t = math.pi * k / 3
            ex, ey = u + r * math.cos(t), v + r * math.sin(t)
            d.line([(X(u), Y(v)), (X(ex), Y(ey))], fill=255, width=wd)
            for sg in (-1, 1):
                bx, by = u + 0.6 * r * math.cos(t), v + 0.6 * r * math.sin(t)
                d.line([(X(bx), Y(by)), (X(bx + 0.3 * r * math.cos(t + sg * 1.0)), Y(by + 0.3 * r * math.sin(t + sg * 1.0)))], fill=255, width=wd)
    cv.paint(cv.pil(f), c, a=a)


def painted_wear(cv, chips=0.4, rust=1.0, dust=0.55, streaks=True, zrust=0.04):
    cv.tone(0.05)
    cv.fade(min(0.7, sunk(cv.i) * 0.9))
    if streaks and abs(cv.i.N[2]) < 0.6 and cv.h > 0.3:
        for kx in np.linspace(0.03, cv.w - 0.03, max(3, int(cv.w / 0.06))):
            cv.streak(kx + 0.015 * math.sin(kx * 61), cv.h - 0.003, 0.10 + 0.40 * ((kx * 17.3) % 1), 0.010, c=(0.36, 0.30, 0.24), a=0.26)
    cv.bc *= (1 - 0.13 * sstep(0.45, 0.8, cv.n(0.3, 21, octaves=3)))[..., None]
    if chips:
        cv.chips(0.007, chips, c=(0.30, 0.17, 0.10))
    if rust:
        cv.rust_low(zrust, 0.20, rust)
    if dust:
        cv.dust(GROUND, 0.45, dust)


def frost(cv, amt=0.6, top=True):
    """Rim: krystallhvitt, tykkest oeverst og i hjoernene, ru."""
    n1 = cv.n(0.05, 31, octaves=5)
    n2 = cv.n(0.008, 32, octaves=3)
    zf = np.clip((cv.z - cv.z.min()) / max(1e-6, float(cv.z.max() - cv.z.min())), 0, 1) if top else 0.5
    corner = 1 - sstep(0.0, 0.12, cv.edge)
    k = sstep(0.62 - amt * 0.5, 0.80 - amt * 0.3, n1 * 0.7 + n2 * 0.3 + 0.25 * corner + 0.18 * (zf - 0.5))
    cv.paint(k, (0.93, 0.96, 0.99), r=0.85, m=0.0)
    cv.hgt += k * (0.0006 + 0.0012 * n2)
    return k


def ice_art(cv, u, v, cap, c=BLUE, seed=0, outline=None):
    return snow_text(cv, 'ICE', u, v, cap, c, 'sansb', track=0.10, outline=outline, seed=seed)


# ---------------------------------------------------------------- flatene
def front(cv):
    u0, v0 = at(cv, y=0.0, z=0.565)
    ice_art(cv, u0, v0, 0.29)
    for sg in (-1, 1):
        flake(cv, u0 + sg * 0.50, v0 + 0.03, 0.065, BLUE)
        flake(cv, u0 + sg * 0.60, v0 - 0.10, 0.03, BLUE, 0.8)
    _, vs = at(cv, z=0.765)
    cv.paint(cv.rect(0.03, vs, cv.w - 0.03, vs + 0.012), BLUE)
    u1, v1 = at(cv, y=0.0, z=0.345)
    cv.paint(cv.text('BLUE NORTHER ICE CO.', u1, v1, 0.026, 'sansb', 'mm', track=0.35), RED)
    # bak rista er det moerkt
    a, b = at(cv, y=-0.60, z=0.085); c, d = at(cv, y=0.60, z=0.295)
    cv.paint(cv.rect(a, b, c, d), (0.02, 0.02, 0.02), r=0.8, h=-0.004)
    painted_wear(cv, streaks=False)
    # smeltevann og kondens fra doerenes underkant: lyse kalkrenner og rust
    rng = np.random.RandomState(12)
    for _ in range(46):
        x = rng.uniform(0.03, cv.w - 0.03)
        ln = rng.uniform(0.10, 0.52)
        if rng.rand() < 0.35:
            cv.streak(x, cv.h - 0.002, ln, rng.uniform(0.005, 0.012), c=(0.50, 0.26, 0.10), a=0.5)
        else:
            cv.streak(x, cv.h - 0.002, ln, rng.uniform(0.006, 0.016), c=(0.55, 0.52, 0.46), a=0.45)
    u, v = at(cv, y=0.585, z=0.745)
    cv.shade(cv.ring(u, v, 0.030, 0.042), 0.4)
    cv.streak(u, v - 0.03, 0.22, 0.012, a=0.5)
    cv.dent(*at(cv, y=-0.38, z=0.50), 0.09, 0.006)
    cv.scratches(50, (0, 0, cv.w, 0.4), c=(0.30, 0.22, 0.16), a=0.5, lmax=0.12)


def slope(cv):
    painted_wear(cv, rust=0, dust=0.0)
    # rust og skitt rundt aapningene der pakningen ligger, og under hengslene
    for sg in (-1, 1):
        u, _ = at(cv, y=sg * S.HY)
        for z in (0.11, 0.62):
            v = z + 0.0
            cv.streak(u, v, 0.20, 0.014, a=0.6)
    cv.grime(cv.rect(cv.w / 2 - 0.035, 0.07, cv.w / 2 + 0.035, 0.775, soft=0.01), a=0.4)
    cv.dust_top(0.2)


def side(cv, south):
    u0, v0 = at(cv, x=-0.03, z=0.52)
    ice_art(cv, u0, v0, 0.23, seed=3 + south)
    _, vs = at(cv, z=0.765)
    cv.paint(cv.rect(0.03, vs, cv.w - 0.03, vs + 0.012), BLUE)
    cv.paint(cv.text('BLUE NORTHER ICE CO.', u0, v0 - 0.20, 0.021, 'sansb', 'mm', track=0.3), RED)
    u1, v1 = at(cv, x=-0.16, z=1.22)
    cv.paint(cv.text('PARTY ICE', u1, v1, 0.05, 'serifbi', 'mm'), RED)
    cv.paint(cv.text('CRUSHED  ·  BLOCK', u1, v1 - 0.075, 0.022, 'sansb', 'mm', track=0.25), BLUE)
    flake(cv, u1, v1 + 0.13, 0.05, BLUE)
    painted_wear(cv)
    for (x, z) in ((-0.35, 1.56), (-0.35, 0.09), (0.35, 0.09), (0.35, 0.78), (0.0, 0.09), (-0.35, 0.82)):
        cv.screw(*at(cv, x=x, z=z), r=0.006, rust=0.8)
    cv.dent(*at(cv, x=0.12, z=0.62 if south else 0.40), 0.10, 0.006)
    if not south:                    # avloepet drypper paa nordsiden
        u, v = at(cv, x=0.22, z=0.10)
        cv.shade(cv.ring(u, v, 0.012, 0.022), 0.4)
        cv.streak(u, v - 0.01, 0.12, 0.03, c=(0.36, 0.20, 0.10), a=0.7)


def header(cv):
    w, h = cv.w, cv.h
    cv.paint(cv.frame(0.012, 0.012, w - 0.012, h - 0.012, 0.005, rad=0.012), SNOW, a=0.9)
    snow_text(cv, 'ICE', w / 2, h * 0.47, 0.125, RED, 'sansb', track=0.35, outline=SNOW, seed=9)
    cv.paint(cv.text('CRUSHED', w * 0.19, h * 0.5, 0.042, 'sansb', 'mm', track=0.2), SNOW)
    cv.paint(cv.text('BLOCK', w * 0.81, h * 0.5, 0.042, 'sansb', 'mm', track=0.2), SNOW)
    for uu in (0.05, w * 0.345, w * 0.655, w - 0.05):
        flake(cv, uu, h * 0.5, 0.032, SNOW)
    painted_wear(cv, rust=0, dust=0.0, chips=0.5)
    cv.dust_top(0.12)


def door(cv, right):
    w, h = cv.w, cv.h
    cv.paint(cv.frame(0.035, 0.035, w - 0.035, h - 0.035, 0.006, rad=0.03), BLUE)
    cv.hgt += cv.rect(0.03, 0.03, w - 0.03, h - 0.03, rad=0.03, soft=0.004) * 0.0012        # presset speil i doerplata
    uc = w * (0.56 if right else 0.44)
    if right:
        snow_text(cv, 'ICE', uc, h * 0.70, 0.135, RED, 'sansb', track=0.12, seed=21)
        cv.paint(cv.text('8 LB BAG', uc - 0.02, h * 0.435, 0.036, 'sansb', 'rm'), BLUE)
        cv.paint(cv.text('89¢', uc + 0.02, h * 0.435, 0.058, 'sansb', 'lm'), RED)
        cv.paint(cv.text('BLOCK', uc - 0.02, h * 0.325, 0.036, 'sansb', 'rm'), BLUE)
        cv.paint(cv.text('69¢', uc + 0.02, h * 0.325, 0.058, 'sansb', 'lm'), RED)
        cv.paint(cv.text('PAY INSIDE FIRST', uc, h * 0.215, 0.026, 'sansb', 'mm', track=0.12), BLUE)
    else:
        flake(cv, uc, h * 0.78, 0.075, BLUE)
        cv.paint(cv.text('BLUE', uc, h * 0.60, 0.075, 'sansb', 'mm', track=0.25), BLUE)
        cv.paint(cv.text('NORTHER', uc, h * 0.485, 0.075, 'sansb', 'mm', track=0.06, squeeze=0.95), BLUE)
        cv.paint(cv.rect(uc - 0.19, h * 0.405, uc + 0.19, h * 0.412), RED)
        cv.paint(cv.text('Party Ice', uc, h * 0.325, 0.058, 'serifbi', 'mm'), RED)
        cv.paint(cv.text('COLD AS A WELL DIGGER’S LUNCH', uc, h * 0.215, 0.0165, 'sansb', 'mm', track=0.1), BLUE)
    cv.paint(cv.text('KEEP DOOR CLOSED', uc, h * 0.105, 0.021, 'sansb', 'mm', track=0.2), RED)
    cv.tone(0.05)
    cv.fade(0.35)
    cv.chips(0.008, 0.5, c=(0.30, 0.17, 0.10))
    # haandfett og riper ved haandtaket (innerkanten), kondens som renner fra overkanten
    uh = 0.075 if right else w - 0.075
    cv.grime(cv.rect(uh - 0.07, 0.22, uh + 0.07, 0.62, soft=0.05), c=(0.20, 0.17, 0.13), a=0.45)
    cv.scratches(60, (uh - 0.09, 0.2, uh + 0.09, 0.65), c=(0.45, 0.42, 0.38), a=0.5, lmax=0.06)
    rng = np.random.RandomState(5 + right)
    for _ in range(14):
        cv.streak(rng.uniform(0.02, w - 0.02), h - 0.002, rng.uniform(0.08, 0.4), rng.uniform(0.005, 0.012), c=(0.50, 0.46, 0.40), a=0.35)
    # rim som kryper ut langs underkanten og hengselsiden (kald pakning)
    k = (1 - sstep(0.0, 0.05, cv.v)) * sstep(0.35, 0.7, cv.n(0.03, 41))
    cv.paint(k, (0.93, 0.96, 0.99), r=0.8, a=0.8)
    cv.dent(w * (0.3 if right else 0.7), h * 0.2, 0.06, 0.004)


def door_inside(cv):
    frost(cv, 0.75)
    cv.paint(cv.frame(0.01, 0.01, cv.w - 0.01, cv.h - 0.01, 0.014), (0.06, 0.06, 0.06), r=0.9, a=0.9)        # pakningen


def liner(cv):
    key = cv.i.key
    cv.tone(0.08)
    for uu in np.arange(0.09, cv.w, 0.18):                       # profilert galvanisert plate
        cv.seam(uu, 0, uu, cv.h, 0.004, 0.0008, 0.18)
    if key.endswith('floor'):
        cv.paint(sstep(0.4, 0.7, cv.n(0.08, 3)), (0.50, 0.55, 0.58), r=0.12, a=0.8)       # smeltevann som har frosset
        cv.paint(sstep(0.62, 0.8, cv.n(0.03, 4)), (0.35, 0.30, 0.24), a=0.5)               # skitt fra posene
        frost(cv, 0.45, top=False)
    else:
        frost(cv, 0.85 if key.endswith('ceil') or key.endswith('back') else 0.7)


def jamb(cv):
    cv.tone(0.08)
    frost(cv, 0.6, top=False)
    cv.paint((cv.n(0.01, 9) > 0.7) * 0.5, (0.35, 0.30, 0.24), r=0.8)


def bag_top(cv, top=True):
    w, h = cv.w, cv.h
    # isbiter bak klar plast: celler med lyse kanter
    c1 = cv.n(0.028, 3, octaves=2)
    c2 = cv.n(0.012, 4, octaves=2)
    cube = np.abs(np.sin(cv.u * 95 + c1 * 9)) * np.abs(np.sin(cv.v * 95 + c2 * 9 + c1 * 4))
    cv.bc[:] = col((0.66, 0.76, 0.84))[None, None] * (0.80 + 0.28 * cube[..., None]) + 0.10 * c2[..., None]
    cv.hgt += cube * 0.0016
    cv.r[:] = 0.16 + 0.25 * c2
    if top:
        pm = cv.rect(0.035, 0.085, w - 0.035, h - 0.085, rad=0.012)
        cv.paint(pm, BLUE, a=0.93, r=0.3)
        cv.paint(cv.frame(0.043, 0.093, w - 0.043, h - 0.093, 0.003, rad=0.008), SNOW)
        snow_text(cv, 'ICE', w / 2, h * 0.60, 0.068, SNOW, 'sansb', track=0.1, icicles=False, seed=40)
        flake(cv, w / 2, h * 0.445, 0.020, SNOW)
        cv.paint(cv.text('BLUE NORTHER', w / 2, h * 0.36, 0.0155, 'sansb', 'mm', track=0.15), SNOW)
        cv.paint(cv.text('NET WT 8 LBS', w / 2, h * 0.295, 0.011, 'sansb', 'mm', track=0.2), (0.98, 0.85, 0.3))
        cv.paint(cv.text('CALICHE, N.M.', w / 2, h * 0.25, 0.008, 'sansb', 'mm', track=0.2), SNOW)
    # sammenknepet hals med metallklips i den ene enden, sveis i den andre
    neck = cv.rect(-1, h - 0.045, 9, h + 1)
    cv.paint(neck * (0.5 + 0.5 * np.abs(np.sin(cv.u * 260))), (0.86, 0.90, 0.94), a=0.75, r=0.3)
    cv.hgt += neck * np.sin(cv.u * 260) * 0.0008
    cv.paint(cv.rect(w / 2 - 0.02, h - 0.03, w / 2 + 0.02, h - 0.018), (0.75, 0.75, 0.74), r=0.3, m=1.0, h=0.0006)
    cv.paint(cv.rect(-1, 0.012, 9, 0.02), (0.90, 0.93, 0.96), a=0.7)
    # rim og kondens paa plasten, blanke folder
    fr = sstep(0.55, 0.8, cv.n(0.04, 7))
    cv.paint(fr, (0.94, 0.97, 1.0), a=0.5, r=0.6)
    fold = np.abs(cv.n(0.05, 8, octaves=2, stretch=(3, 0.6)) - 0.5) < 0.012
    cv.paint(fold.astype(np.float32), (1, 1, 1), a=0.5, r=0.08, h=0.0004)


def top(cv):
    cv.tone(0.06)
    cv.fade(0.6)
    cv.dust_top(0.6)
    rng = np.random.RandomState(31)
    for _ in range(5):
        x, y = rng.uniform(0.1, cv.w - 0.1), rng.uniform(0.05, cv.h - 0.05)
        for _ in range(5):
            cv.paint(cv.disc(x + rng.normal(0, 0.012), y + rng.normal(0, 0.012), rng.uniform(0.004, 0.014)), (0.93, 0.92, 0.88), r=0.9)
    cv.paint((cv.n(0.03, 11) > 0.74) * (1 - sstep(0.0, 0.05, cv.edge)), (0.40, 0.22, 0.10), r=0.85, a=0.8)


def thermo(cv):
    w = cv.w
    c = w / 2
    cv.paint(cv.disc(c, c, w / 2 - 0.004), (0.93, 0.92, 0.86), r=0.2, m=0.0)

    def f(d, X, Y, Sx):
        for k in range(21):
            t = math.radians(220 - k * 13)
            r0 = (w / 2 - 0.008) * (0.80 if k % 5 else 0.68)
            d.line([(X(c + r0 * math.cos(t)), Y(c + r0 * math.sin(t))), (X(c + (w / 2 - 0.007) * math.cos(t)), Y(c + (w / 2 - 0.007) * math.sin(t)))], fill=255, width=max(1, int(Sx(0.0008))))
    cv.paint(cv.pil(f), (0.08, 0.08, 0.08))
    cv.paint(cv.text('°F', c, c - 0.011, 0.006, 'sansb', 'mm'), (0.08, 0.08, 0.08))

    def nd(d, X, Y, Sx):
        t = math.radians(196)
        d.line([(X(c), Y(c)), (X(c + 0.021 * math.cos(t)), Y(c + 0.021 * math.sin(t)))], fill=255, width=max(1, int(Sx(0.0012))))
    cv.paint(cv.pil(nd), (0.75, 0.08, 0.06))
    cv.paint(cv.disc(c, c, 0.003), (0.2, 0.2, 0.2))
    cv.paint(cv.ring(c, c, w / 2 - 0.006, w / 2), (0.84, 0.84, 0.85), r=0.15, m=1.0, h=0.001)
    cv.paint(sstep(0.5, 0.8, cv.n(0.01, 3)) * 0.5, (0.9, 0.93, 0.96), r=0.6)                 # dugg bak glasset


def generic(cv):
    kd = cv.i.kind
    if kd in ('white', 'blue'):
        painted_wear(cv, rust=1.0 if cv.z.min() < 0.3 else 0.0, dust=0.5 if cv.z.min() < 0.5 else 0.0)
        if cv.i.N[2] > 0.5:
            cv.dust_top(0.5)
    elif kd == 'black':
        cv.tone(0.2, 0.05)
        cv.chips(0.004, 0.35, c=(0.28, 0.15, 0.08))
        cv.rust_low(-0.11, 0.13, 1.0)
        cv.dust(GROUND, 0.5, 0.75)
    elif kd in ('alu', 'steel', 'chrome', 'galv'):
        cv.brushed(0.05, vertical=cv.h >= cv.w)
        if kd == 'alu':
            cv.paint(sstep(0.70, 0.85, cv.n(0.006, 3, octaves=2)) * 0.6, (0.86, 0.86, 0.84), r=0.7, m=0.3)
        if kd in ('steel', 'galv') and cv.z.min() < 0.3:
            cv.rust_low(-0.12, 0.17, 1.0)
        elif kd == 'steel':
            cv.paint(sstep(0.55, 0.8, cv.n(0.01, 5)) * 0.7, (0.36, 0.18, 0.08), r=0.85, m=0.0)       # hengsler ruster i kondensen
        if kd == 'galv':
            cv.paint(sstep(0.66, 0.82, cv.n(0.012, 3, octaves=3)) * 0.4, (0.74, 0.75, 0.74), r=0.6)
        if kd == 'chrome':
            cv.grime(cv.rect(0, cv.h * 0.2, cv.w, cv.h * 0.8, soft=0.03), a=0.18)
        cv.dust(GROUND, 0.5, 0.35)
    elif kd == 'rubber':
        cv.tone(0.3, 0.02)
        cv.paint(sstep(0.6, 0.85, cv.n(0.01, 3)) * 0.6, (0.9, 0.93, 0.96), r=0.8)
    elif kd == 'liner':
        liner(cv)
    elif kd == 'jamb':
        jamb(cv)
    elif kd == 'bag':
        bag_top(cv, False)


SPECIAL = {'cab.front': front, 'cab.slope': slope, 'cab.+y': lambda c: side(c, True), 'cab.-y': lambda c: side(c, False), 'header.+x': header,
           'doorL.+x': lambda c: door(c, False), 'doorR.+x': lambda c: door(c, True), 'doorL.-x': door_inside, 'doorR.-x': door_inside,
           'cab.top': top, 'header.+z': top, 'thermo.c1': thermo, 'bag.top': lambda c: bag_top(c, True), 'bag.bot': lambda c: bag_top(c, False)}

for key, isl in sorted(k0.isl.items()):
    base, rough, metal = PAL[isl.kind]
    cv = Canvas(isl, base, rough, metal)
    SPECIAL.get(key, generic)(cv)
    A.put(cv, nstr=1.0, micro=0.0 if isl.kind in ('chrome', 'bag') else 0.00005)
missing, bad = A.save(OUT, S.TSET)
rep = dict(tex=k0.tex, px_per_m=round(k0.D, 1), atlas_fill=round(k0.fill, 3), islands=len(k0.isl), missing=missing, banned=bad, texts=sorted(set(P.TEXTS)),
           density={k: round(i.ppm) for k, i in k0.isl.items() if k in ('cab.front', 'cab.+y', 'cab.back', 'cab.top', 'doorL.+x', 'header.+x', 'liner.back', 'bag.top')})
json.dump(rep, open(os.path.join(OUT, 'paint_report.json'), 'w'), indent=1)
print(json.dumps(rep, indent=1))
assert not missing and not bad, (missing, bad)
