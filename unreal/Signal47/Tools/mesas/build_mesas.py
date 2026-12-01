#!/usr/bin/env python3
"""SM_S47_Mesas: flat-topped mesas, buttes and a spire round Freeform's land, as one GLB in the range's own frame.

Plain NumPy (and Pillow for the preview); starts neither Blender nor Unreal. Reads the range's surface as build_range.py left it
(cache/range_R.npy, 4097 x 4097 over 24 km, road-local metres), so that every mesa stands on the land that is drawn round it and
its apron goes down under that land: nothing floats, and the foot is the line where two surfaces cross, not an edge of its own.

    python3 build_mesas.py --terrain <terreng-2026-11-07/freeformterrain> --out <dir> [--preview]

Mesa ~ MESA-20261201 (Tom 1 Dec: «i alle fall få inn noen mesaer, og ikke bare runde fjellhauger»; his pictures were RealBiomes'
Desert Cliffs, which we do not buy). All of it is made here; no scan, no bought or extracted asset. What it is:
- The plan of each is a capsule along a spine (half length A - B, radius B), its rim pushed in and out by noise along the rim,
  with side canyons cut deep into the rim (U-shaped, narrow at the head), promontories, and on the long ones a saddle where the
  top drops and a canyon comes in from either side (round 4, 1 Dec: lobed, not elliptical). Every ring of the mesh is the rim moved along the capsule's own normal, so no ring
  crosses another, whatever the noise: the cliff stays a cliff and the talus a talus all round.
- The rim breaks where blocks have fallen (a scar a few metres in and down, rubble on the talus under it); every band's height,
  ledges and alcoves (overhangs under a ledge) vary round the rim; joints come in two sets with wandering spacing and depth; the
  talus under each cliff starts in coarse blocks (quantized noise) and the top carries patches of soil and scrub.
- The profile, outward from the rim: a top tilted 0.7-1.8 degrees with low relief (metres over 45-600 m), the cap cliff
  (84-87 degrees, with ledges a metre or two wide where harder beds stand out), then talus at its rest angle and concave below, a
  second cliff band and a long concave lower slope on the big ones, then an apron at 2-4 degrees that goes down under the range's
  surface. Vertical joints: the rim and the cliffs are notched every 25-45 m (ridged noise along the rim), the talus under each
  notch is cut into a chute and the apron below it pushed out in a fan, so the foot is never a straight line.
- Sites: where the range's plain (or low hills) lets a 200-300 m mesa stand clear of the near hills from SARO, the highway and
  Caliche, at least 0.9 km outside the open land's rim (S47OpenLand), so nothing of it is reached on foot or by truck. Measured
  with this file's --sites: the angle of each top over the horizon of the land in front of it, from five eye points.
- Geology chosen between Tom's pictures and the country: basalt-capped mesas north and west of the road (as round Socorro),
  pale sandstone caps over red beds to the south and west (Tom's Desert Cliffs look, a little drier). Which one is in UV1.y;
  the material (import_mesas.py) paints the beds by height above the foot (UV1.x).

Out: SM_S47_Mesas.glb (positions as SM_FF_Range: road-local x, height, z - 2060, metres, y up), mesas.json (sites, sizes,
counts), preview_*.png with --preview.

Vertex colour: R bare rock (cliffs, the cap's edge), G caprock, B talus, A the apron (the range's own soil, T_FF_Range_C/M at UV0).
UV0: the range's map (T_FF_Range_*), so the apron is the same land as the range round it. UV1: (height over the foot / top height, cap kind).
"""
import argparse
import json
import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'freeformterrain'))

CELLS = 4096
EXTENT = 24000.0
CELL = EXTENT / CELLS
X0, Z0 = -1100.0 - EXTENT / 2, -200.0 - EXTENT / 2      # build_range.py PLACE_X, PLACE_Z
MESA_Z = 2060.0                                         # build_range.py: the range's node stands at road-local (0, 0, 2060)
RIM = (-2950.0, 2250.0, -2650.0, 4350.0)                # S47OpenLand RimX0, RimX1, RimZ0, RimZ1
RIM_CLEAR = 900.0                                       # no vertex above the range's surface nearer the rim than this
APRON_SINK = 6.0                                        # the last ring this far under the range
VIEWS = (('SARO', 24, -300), ('Caliche', 0, 2000), ('hwy north', 8, -1500), ('hwy 1000', 8, 1000), ('hwy south', 8, 3500))

# name, kind, centre x, z (road-local m, x east, z south), yaw (deg, the long axis from +x toward +z), A, B (rim half length and
# half width, m), top over the foot (m), cap ('basalt' or 'sand'), seed
SITES = (
    ('south', 'mesa2', -2050, 7020, -8, 1100, 500, 320, 'sand', 11),
    ('north', 'mesa1', -1750, -5000, 80, 800, 380, 310, 'basalt', 23),
    ('northwest', 'mesa2', -4800, -6700, 22, 1350, 600, 300, 'basalt', 37),
    ('northeast', 'mesa2', 4380, -4480, -38, 820, 380, 320, 'basalt', 41),
    ('west', 'mesa2', -6500, 1500, 70, 560, 280, 300, 'sand', 53),
    ('south butte', 'butte', 1300, 6400, 15, 300, 190, 230, 'sand', 67),
    ('spire', 'spire', 2350, 5650, 0, 70, 55, 230, 'sand', 79),
)
# Segments from the rim down: (what, share of the top height, slope at its top and at its bottom in degrees, rows)
PROFILES = {
    'mesa2': (('cliff', .30, 84, 84, 0), ('talus', .22, 36, 29, 7), ('cliff', .15, 72, 72, 0), ('talus', .33, 31, 7, 10)),
    'mesa1': (('cliff', .40, 85, 85, 0), ('talus', .60, 35, 7, 12)),
    'butte': (('cliff', .44, 86, 86, 0), ('talus', .56, 36, 9, 11)),
    'spire': (('cliff', .74, 87, 87, 0), ('talus', .26, 37, 13, 6)),
}
# a cliff band's rows: (share of its height, metres out from its top over and above the slope): harder beds stand out as ledges
CLIFF_ROWS = ((0, 0), (.27, .6), (.29, 2.2), (.55, 2.9), (.57, 4.3), (.81, 4.9), (.83, 6.0), (1, 6.4))
CAP_M = {'basalt': 16.0, 'sand': 24.0}
SPACING = {'mesa2': 4.0, 'mesa1': 4.0, 'butte': 3.0, 'spire': 1.6}
JOINT = {'mesa2': (58.0, 6.0), 'mesa1': (52.0, 5.5), 'butte': (40.0, 4.5), 'spire': (16.0, 1.6)}   # wavelength, depth (m)
APRON = {'mesa2': (230, 3.0), 'mesa1': (200, 3.0), 'butte': (150, 3.5), 'spire': (90, 4.0)}      # width (m), slope (deg)


def log(*a):
    print(*a, flush=True)


class Land:
    def __init__(self, terrain):
        self.R = np.load(terrain / 'cache' / 'range_R.npy', mmap_mode='r')

    def at(self, x, z):
        fx = np.clip((np.asarray(x, np.float64) - X0) / CELL, 0, CELLS - 1.001)
        fz = np.clip((np.asarray(z, np.float64) - Z0) / CELL, 0, CELLS - 1.001)
        j, i = np.floor(fx).astype(np.int64), np.floor(fz).astype(np.int64)
        tx, tz = fx - j, fz - i
        R = self.R
        return (R[i, j] * (1 - tx) * (1 - tz) + R[i, j + 1] * tx * (1 - tz) + R[i + 1, j] * (1 - tx) * tz + R[i + 1, j + 1] * tx * tz).astype(np.float64)


def loop_noise(rng, s, period, wavelength, octaves=3, gain=.5):
    """Smooth noise in [-1, 1] round a closed loop of this length, value noise with cubic easing, several octaves."""
    out = np.zeros_like(s)
    amp, total = 1.0, 0.0
    for o in range(octaves):
        k = max(3, int(round(period / (wavelength / 2 ** o))))
        knots = rng.uniform(-1, 1, k)
        f = (s / period % 1.0) * k
        i = np.floor(f).astype(int) % k
        t = f - np.floor(f)
        t = t * t * (3 - 2 * t)
        out += amp * (knots[i] * (1 - t) + knots[(i + 1) % k] * t)
        total += amp
        amp *= gain
    return out / total


def ridged(rng, s, period, wavelength):
    """0 between joints, 1 in a joint: narrow grooves about every wavelength, their spacing and depth wandering."""
    n = loop_noise(rng, s, period, wavelength, octaves=2, gain=.35)
    g = 1 - np.abs(n)
    return np.clip((g - .55) / .45, 0, 1) ** 2.2


def ridged2(rng, s, period, wavelength):
    """Joints in two sets (one every wavelength, a finer one), their spacing wandering more and their depth varying round the rim."""
    a = np.clip((1 - np.abs(loop_noise(rng, s, period, wavelength, octaves=3, gain=.6)) - .5) / .5, 0, 1) ** 2.0
    b = np.clip((1 - np.abs(loop_noise(rng, s, period, wavelength * .43, octaves=2, gain=.6)) - .62) / .38, 0, 1) ** 2.0
    env = .5 + .5 * loop_noise(rng, s, period, max(period / 6, 3 * wavelength), octaves=2)
    return np.maximum(a * (.35 + 1.1 * env), b * .65 * (1.2 - env))


def smooth_loop(v, metres, spacing):
    """Gaussian along the loop."""
    sig = max(metres / spacing, .5)
    k = np.arange(-int(3 * sig), int(3 * sig) + 1)
    w = np.exp(-.5 * (k / sig) ** 2)
    w /= w.sum()
    return sum(w[j] * np.roll(v, k[j]) for j in range(len(k)))


def talus_rows(h, s_top, s_bot, rows):
    """Heights (from 0 at its top down to h) and metres out of a concave slope, its angle going from s_top to s_bot."""
    t = np.linspace(0, 1, 64)
    ang = np.radians(s_top + (s_bot - s_top) * t ** .8)
    dx = np.concatenate([[0], np.cumsum((h / 63) / np.tan(.5 * (ang[1:] + ang[:-1])))])
    tr = np.linspace(0, 1, rows + 1)[1:] ** 1.45
    return tr * h, np.interp(tr, t, dx)


def build_one(site, land, rng_seed, lift=0.0):
    name, kind, cx, cz, yaw, A, B, Ht, cap, seed = site
    rng = np.random.default_rng(rng_seed * 7919 + seed)
    spacing = SPACING[kind]
    Ls = max(A - B, 0.0)
    perim = 4 * Ls + 2 * math.pi * B
    N = int(round(perim / spacing))
    s = np.arange(N) * perim / N
    # the reference capsule: its spine point and outward normal at each s (local u along the spine, v across)
    a1 = 2 * Ls
    a2 = a1 + math.pi * B
    a3 = a2 + 2 * Ls
    su, sv, nu, nv = (np.zeros(N) for _ in range(4))
    m = s < a1                       # +v side, u from -Ls to +Ls
    su[m], sv[m], nu[m], nv[m] = -Ls + s[m], 0, 0, 1
    m = (s >= a1) & (s < a2)         # the +u end
    th = math.pi / 2 - (s[m] - a1) / B
    su[m], sv[m], nu[m], nv[m] = Ls, 0, np.cos(th), np.sin(th)
    m = (s >= a2) & (s < a3)         # -v side, u from +Ls to -Ls
    su[m], sv[m], nu[m], nv[m] = Ls - (s[m] - a2), 0, 0, -1
    m = s >= a3                      # the -u end
    th = -math.pi / 2 - (s[m] - a3) / B
    su[m], sv[m], nu[m], nv[m] = -Ls, 0, np.cos(th), np.sin(th)
    # the rim's half width over its spine: broad wander, a few spurs and wide re-entrants, the joints' notches
    w = B * (1 + .24 * loop_noise(rng, s, perim, perim / 6, octaves=4, gain=.55))

    def loopd(at):
        return np.minimum(np.abs(s - at), perim - np.abs(s - at))

    nbays = {'mesa2': 7, 'mesa1': 5, 'butte': 3, 'spire': 1}[kind]
    for _ in range(nbays):
        at, width, depth = rng.uniform(0, perim), rng.uniform(.02, .05) * perim, rng.uniform(.10, .26) * B
        w -= depth * np.exp(-.5 * (loopd(at) / (width / 2.5)) ** 2) * (1 if rng.uniform() < .6 else -.8)
    # side canyons: narrow at the head, deep into the rim, U-shaped in plan (a sharp re-entrant, not a dent)
    ncan = {'mesa2': 5, 'mesa1': 3, 'butte': 2, 'spire': 0}[kind]
    cans = [(rng.uniform(0, perim), rng.uniform(40, 90) if kind != 'butte' else rng.uniform(25, 45), rng.uniform(.42, .78) * B) for _ in range(ncan)]
    # promontories: a lobe of the rim pushed out, a little narrower at its neck
    for _ in range({'mesa2': 3, 'mesa1': 2, 'butte': 1, 'spire': 0}[kind]):
        at, width, out_ = rng.uniform(0, perim), rng.uniform(.035, .07) * perim, rng.uniform(.22, .45) * B
        d = loopd(at)
        w += out_ * np.exp(-(d / (width / 2)) ** 4) - .12 * out_ * np.exp(-.5 * ((d - width * .7) / (width * .15)) ** 2)
    # a saddle across the long ones: the top drops, a canyon comes in from either side to meet it
    saddles = []
    if kind in ('mesa2', 'mesa1') and Ls > 250:
        for _ in range(1 if kind == 'mesa1' else 2):
            u0 = rng.uniform(-.55, .55) * Ls
            if any(abs(u0 - q[0]) < 200 for q in saddles):
                continue
            saddles.append((u0, rng.uniform(70, 130), rng.uniform(.22, .38) * Ht))
            cans.append((u0 + Ls, rng.uniform(50, 80), rng.uniform(.30, .45) * B))
            cans.append((a2 + Ls - u0, rng.uniform(50, 80), rng.uniform(.30, .45) * B))
    for at, width, depth in cans:
        d = loopd(at)
        w -= depth * np.clip(1 - (d / width) ** 2, 0, 1) ** .45
    w = np.maximum(w, .22 * B)
    jw, jd = JOINT[kind]
    joint = ridged2(rng, s, perim, jw)
    w -= jd * joint
    # where blocks fell off the rim: a scar a few metres in, the rim a few metres down, rubble under it
    brk = smooth_loop((loop_noise(rng, s, perim, 55.0, octaves=2, gain=.6) > .38).astype(float), 3.0, spacing)
    brk_drop = 2.5 + 5.0 * (.5 + .5 * loop_noise(rng, s, perim, 140.0, octaves=1))
    w -= brk * (2.0 + 4.0 * (.5 + .5 * loop_noise(rng, s, perim, 90.0, octaves=1)))
    chute = smooth_loop(joint, jw * .35, spacing)
    lobe = smooth_loop(joint, jw * 1.2, spacing)
    # rills down the lower slopes, every 80-160 m, not only under the joints: no slope is one smooth skirt
    rill = smooth_loop(ridged(rng, s, perim, {'mesa2': 130.0, 'mesa1': 120.0, 'butte': 90.0, 'spire': 40.0}[kind]), 6.0, spacing)
    # how wide each slope is varies slowly round the rim
    vary = loop_noise(rng, s, perim, perim / 7, octaves=2)
    vary2 = loop_noise(rng, s, perim, perim / 4, octaves=2)
    vary3 = loop_noise(rng, s, perim, max(perim / 18, 60), octaves=2)   # the cliff's foot up and down between buttresses
    # each band its own height round the rim, its ledges standing out more or less, alcoves under them
    bandv = [loop_noise(rng, s, perim, max(perim / 9, 70), octaves=3, gain=.55) for _ in range(3)]
    ledge = [1 + .9 * loop_noise(rng, s, perim, max(perim / 14, 50), octaves=2) for _ in range(3)]
    alcove = [np.clip(loop_noise(rng, s, perim, 70.0, octaves=2, gain=.5) - .25, 0, 1) / .75 for _ in range(3)]
    # blocks at the cliff foot: plateaus of a few metres, quantized noise
    blk = loop_noise(rng, s, perim, 16.0, octaves=2, gain=.7)
    blk = np.round(blk * 3.0) / 3.0
    blk2 = np.round(loop_noise(rng, s, perim, 26.0, octaves=2, gain=.6) * 2.5) / 2.5
    cy, sy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

    def to_xz(u, v):
        return cx + u * cy - v * sy, cz + u * sy + v * cy

    # the foot: the land round the rim and its talus, a low share of it (so a hill beside it does not lift the mesa)
    ux, vx = su + nu * (w + .4 * Ht), sv + nv * (w + .4 * Ht)
    fx, fz = to_xz(ux, vx)
    ix, iz = to_xz(su + nu * w * .5, sv + nv * w * .5)
    under = np.concatenate([land.at(fx, fz), land.at(ix, iz)])
    Hb = float(np.percentile(under, 30)) + lift
    inside_max = float(land.at(ix, iz).max())
    dip_dir = rng.uniform(0, 2 * math.pi)
    dip = math.tan(math.radians(rng.uniform(.7, 1.8)))
    swell = [(rng.uniform(0, 2 * math.pi), rng.uniform(200, 600), rng.uniform(1.5, 3.5)) for _ in range(4)]
    swell += [(rng.uniform(0, 2 * math.pi), rng.uniform(45, 110), rng.uniform(.5, 1.4)) for _ in range(5)]

    def saddle(x, z):
        u = (x - cx) * cy + (z - cz) * sy
        out = np.zeros_like(np.asarray(u, np.float64))
        for u0, wid, dep in saddles:
            out = out + dep * np.exp(-((u - u0) / wid) ** 2)
        return out

    def top_height(x, z):
        u = (x - cx) * cy + (z - cz) * sy
        v = -(x - cx) * sy + (z - cz) * cy
        h = Hb + Ht + dip * (u * math.cos(dip_dir) + v * math.sin(dip_dir))
        for ang, lam, amp in swell:
            h += amp * np.sin((u * math.cos(ang) + v * math.sin(ang)) / lam * 2 * math.pi + ang * 3)
        return h

    rows = []   # (d offset array (m out from the rim along the normal), height array, colour (N,4), hn array)
    # the top: rings toward the spine, the innermost a thin convex capsule closed by a fan
    for f in (.12, .26, .40, .54, .66, .77, .86, .93):
        rows.append(('top', -(1 - f) * w, None))
    for d in (-12.0, -5.0, -2.0, 0.0):
        rows.append(('top', np.full(N, d), None))
    # down the profile
    segs = PROFILES[kind]
    out_d = np.zeros(N)                # metres out from the rim so far
    h_rel = np.zeros(N)                # metres down from the top so far
    prof = []                          # (d, depth below the top, segment kind, index within)
    first_cliff = True
    ncl = 0
    for what, share, s_top, s_bot, nrows in segs:
        H = share * Ht * (1 + (.22 if kind in ('butte', 'spire') else .12) * vary + (.16 * vary3 + .26 * bandv[ncl % 3] if what == 'cliff' else 0))
        if what == 'cliff':
            # its top ring twice: the rim's ring is the top's, this one the cliff's (a hard edge, no rounded shading down the cap)
            prof.append((out_d.copy(), h_rel.copy(), 'cliff', first_cliff))
            for j, (f, extra) in enumerate(CLIFF_ROWS):
                if j == 0:
                    continue
                batter = 1 / math.tan(math.radians(s_top))
                hh = h_rel + f * H
                ex = extra * ledge[ncl % 3] * (H / 80) ** .5
                if .45 < f < .9:
                    ex = ex - alcove[ncl % 3] * (4.0 + .03 * H)      # an alcove under the ledge above: it overhangs
                dd = out_d + f * H * batter + ex
                prof.append((dd.copy(), hh.copy(), 'cliff', first_cliff))
            # the same ring again at its foot (and at its top, below a talus): the crease keeps a hard edge in the normals
            prof.append((prof[-1][0], prof[-1][1], 'talus', 0.0))
            out_d = out_d + H / math.tan(math.radians(s_top)) + CLIFF_ROWS[-1][1] * ledge[ncl % 3] * (H / 80) ** .5
            h_rel = h_rel + H
            first_cliff = False
            ncl += 1
        else:
            # slopes a few degrees steeper or gentler round the rim, a chute under every joint
            hh0, xx0 = talus_rows(1.0, s_top, s_bot, nrows)
            for j in range(nrows):
                t = hh0[j]
                slope_scale = 1 + .18 * vary2
                hh = h_rel + t * H
                dd = out_d + xx0[j] * H * slope_scale
                cut = (chute * 12.0 - (1 - lobe) * 4.0) * (1.0 if kind != 'spire' else .3) * math.sin(math.pi * min(t * 1.15, 1.0))
                fan = lobe * (40.0 if kind != 'spire' else 10.0) * t ** 2
                cut = cut + rill * H * .10 * math.sin(math.pi * min(t * 1.05, 1.0))
                # fallen blocks: coarse plateaus near the foot of the cliff above, more under a broken rim
                near = math.exp(-j / 2.2) if kind != 'spire' else .4 * math.exp(-j / 2.0)
                bl = (blk * (3.0 + .02 * Ht) + blk2 * 2.5 + brk * 4.0) * near
                dd = dd + (blk2 * 6.0 + brk * 10.0) * near
                prof.append((dd + fan, hh + cut - bl, 'talus', j / max(nrows - 1, 1)))
            out_d = out_d + xx0[-1] * H * (1 + .18 * vary2) + lobe * (40.0 if kind != 'spire' else 10.0)
            h_rel = h_rel + H
    # the apron: on at a few degrees, then down under the range's surface
    aw, aslope = APRON[kind]
    aw_v = aw * (1 + .35 * vary) + lobe * 60
    ex, ez = to_xz(su + nu * (w + out_d + aw_v), sv + nv * (w + out_d + aw_v))
    drop = np.maximum(top_height(ex, ez) - h_rel - land.at(ex, ez), 0)
    aw_v = aw_v + np.minimum(drop / math.tan(math.radians(9)), 450)
    for f in (.35, .7, 1.0):
        prof.append((out_d + f * aw_v, h_rel + f * aw_v * math.tan(math.radians(aslope)), 'apron', f))
    prof.append((out_d + aw_v + 60, None, 'sink', 1.0))

    P_rows, C_rows, H_rows = [], [], []
    for what, dd, _ in rows:
        u, v = su + nu * (w + dd), sv + nv * (w + dd)
        x, z = to_xz(u, v)
        y = top_height(x, z) - saddle(x, z)
        if dd[0] > -6:
            y = y - brk * brk_drop * (1.0 if dd[0] > -3 else .4)
        P_rows.append((x, y, z))
        c = np.zeros((N, 4))
        c[:, 0] = .35 if dd[0] < -1 else .9
        c[:, 1] = 1
        if dd[0] < -1:
            # scrub and thin soil over the cap in patches, rubble where the rim broke
            patch = np.clip(loop_noise(rng, s, perim, 60.0, octaves=2) * 1.6, 0, 1)
            c[:, 0] = .12 + .2 * (1 - patch)
            c[:, 3] = .55 * patch
        else:
            c[:, 2] = .7 * brk
        C_rows.append(c)
        H_rows.append(np.ones(N))
    for dd, hh, what, idx in prof:
        u, v = su + nu * (w + dd), sv + nv * (w + dd)
        x, z = to_xz(u, v)
        c = np.zeros((N, 4))
        if what == 'sink':
            y = land.at(x, z) - APRON_SINK
            c[:, 3] = 1
            hn = np.zeros(N)
        else:
            y = top_height(x, z) - hh - saddle(x, z) * np.clip(1.15 - hh / Ht, 0, 1) - brk * brk_drop * np.clip(1 - hh / 12.0, 0, 1)
            if what == 'apron':
                g = land.at(x, z) - APRON_SINK
                k = idx ** 1.5
                y = np.where(y > g, y * (1 - k) + g * k, y)    # down to the land, never up to a hill: under it is under it
                c[:, 3] = .6 + .4 * idx
                c[:, 2] = np.clip(.3 + .5 * lobe + .3 * blk2, 0, 1) * (1 - idx)
            elif what == 'cliff':
                c[:, 0] = 1
                c[:, 1] = (hh < CAP_M[cap]).astype(float) if idx else 0
            else:
                c[:, 0] = .25 * (1 - idx)
                c[:, 2] = 1 - .35 * idx
                c[:, 3] = .45 * idx ** 2
            hn = np.clip(1 - hh / Ht, 0, 1)
        P_rows.append((x, y, z))
        C_rows.append(c)
        H_rows.append(hn)
    K = len(P_rows)
    X = np.stack([p[0] for p in P_rows])       # (K, N)
    Y = np.stack([np.broadcast_to(p[1], (N,)) for p in P_rows])
    Z = np.stack([p[2] for p in P_rows])
    C = np.stack(C_rows)
    Hn = np.stack(H_rows)
    # the centre of the innermost ring closes the top
    ccx, ccz = X[0].mean(), Z[0].mean()
    pos = np.concatenate([np.stack([X.ravel(), Y.ravel(), Z.ravel()], 1), [[ccx, float(top_height(np.array([ccx]), np.array([ccz]))[0]), ccz]]])
    col = np.concatenate([C.reshape(-1, 4), [[.35, 1, 0, 0]]])
    hn = np.concatenate([Hn.ravel(), [1.0]])
    idx = np.arange(K * N).reshape(K, N)
    a, b = idx[:-1], np.roll(idx[:-1], -1, axis=1)
    c_, d_ = np.roll(idx[1:], -1, axis=1), idx[1:]
    quads = np.stack([a, b, c_, d_], -1).reshape(-1, 4)
    tris = np.concatenate([quads[:, [0, 2, 1]], quads[:, [0, 3, 2]]])
    centre = K * N
    fan = np.stack([np.full(N, centre), idx[0], np.roll(idx[0], -1)], 1)
    tris = np.concatenate([fan, tris])
    # anticlockwise seen from above / outside (glTF, y up): the top as a whole must face up (a vote by area over the top's
    # triangles; one fan triangle is not enough when a canyon pinches the innermost ring)
    top = hn[tris].min(1) >= .999
    tp = pos[tris[top]]
    if np.cross(tp[:, 1] - tp[:, 0], tp[:, 2] - tp[:, 0])[:, 1].sum() < 0:
        tris = tris[:, ::-1]
    info = {'name': name, 'kind': kind, 'centre': [cx, cz], 'yaw': yaw, 'rim_half_length': A, 'rim_half_width': B, 'top_m': Ht, 'cap': cap,
            'foot_m': round(Hb, 1), 'top_at_m': round(Hb + Ht, 1), 'land_highest_inside_rim_m': round(inside_max, 1),
            'rim_samples': N, 'rings': K, 'vertices': int(len(pos)), 'triangles': int(len(tris)),
            'reach_m': round(float(np.hypot(X[-1] - cx, Z[-1] - cz).max()), 0)}
    # the land under each ring above the foot: a hill that comes up through a cliff band reads as a blob on it
    above = []
    for (dd, hh, what, _), (px, py, pz) in zip(prof, P_rows[len(rows):]):
        if what == 'cliff' and _ and hh is not None:      # the cap's cliff only: lower down a hill may meet the flank as a spur
            lift = land.at(px, pz) - np.asarray(py)
            above.append(float(lift.max()))
    info['land_over_cliffs_m'] = round(max(above), 1) if above else None
    info['rim_clearance_m'] = round(rim_clearance(pos, land), 0)
    if inside_max > Hb + .55 * Ht:
        info['warning'] = 'the land inside the rim reaches %.0f m, over half the mesa' % inside_max
    return pos, col, hn, tris, info, (cap == 'basalt')


def vertex_normals(P, T):
    a, b, c = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]
    fn = np.cross(b - a, c - a)
    N = np.zeros_like(P)
    for k in range(3):
        for col in range(3):
            N[:, col] += np.bincount(T[:, k], fn[:, col], minlength=len(P))
    N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    return N


def rim_clearance(P, land):
    """Nearest a vertex above the land comes to the open land's rim (m)."""
    x, y, z = P[:, 0], P[:, 1], P[:, 2]
    above = y > land.at(x, z) + .5
    dx = np.maximum.reduce([RIM[0] - x, np.zeros_like(x), x - RIM[1]])
    dz = np.maximum.reduce([RIM[2] - z, np.zeros_like(z), z - RIM[3]])
    d = np.hypot(dx, dz)
    return float(d[above].min()) if above.any() else 1e9


def sight(info, land):
    out = {}
    cx, cz = info['centre']
    top = info['top_at_m']
    r = info['rim_half_width']
    for vn, vx, vz in VIEWS:
        eye = float(land.at(np.array([vx]), np.array([vz]))[0]) + 1.7
        dx, dz = cx - vx, cz - vz
        D = math.hypot(dx, dz)
        dd = np.arange(60, max(D - r, 61), 15.)
        hh = land.at(vx + dx / D * dd, vz + dz / D * dd)
        hor = float(np.degrees(np.arctan2(hh - eye, dd)).max())
        ang = math.degrees(math.atan2(top - eye, D - r * .5))
        out[vn] = {'km': round(D / 1000, 1), 'bearing': round(math.degrees(math.atan2(dx, -dz)) % 360), 'top_over_horizon_deg': round(ang - hor, 2)}
    return out


def preview(P, T, C, out, eye, yaw_deg, name, land=None, width=1600, height=520, fov=60):
    """A flat-shaded painter's render from an eye point (road-local), sun from the west-south-west at 15 degrees: a check of shape only."""
    from PIL import Image, ImageDraw
    sun = np.array([-.9, .35, .25])
    sun /= np.linalg.norm(sun)
    yaw = math.radians(yaw_deg)
    f = np.array([math.sin(yaw), 0, -math.cos(yaw)])
    r = np.array([math.cos(yaw), 0, math.sin(yaw)])
    up = np.array([0, 1, 0])
    V = P - np.asarray(eye)
    zc = V @ f
    xc = V @ r
    yc = V @ up
    k = (width / 2) / math.tan(math.radians(fov / 2))
    sx = width / 2 + k * xc / np.maximum(zc, 1)
    sy = height * .62 - k * yc / np.maximum(zc, 1)
    a, b, c = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]
    n = np.cross(b - a, c - a)
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    lit = np.clip(n @ sun, 0, 1) * .8 + .2
    base = np.array([196, 150, 112]) * (1 - C[T[:, 0], 1:2] * .5)
    depth = zc[T].mean(1)
    ok = (zc[T].min(1) > 50) & (np.abs(sx[T]).max(1) < 4 * width)
    img = Image.new('RGB', (width, height), (120, 140, 170))
    d = ImageDraw.Draw(img)
    d.rectangle([0, int(height * .62), width, height], fill=(150, 120, 95))
    order = np.argsort(-depth[ok])
    tri = T[ok][order]
    shade = (base[ok][order] * lit[ok][order, None]).astype(int)
    for t, s_ in zip(tri, shade):
        d.polygon([(sx[t[0]], sy[t[0]]), (sx[t[1]], sy[t[1]]), (sx[t[2]], sy[t[2]])], fill=tuple(s_))
    img.save(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--terrain', type=Path, required=True)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--preview', action='store_true')
    ap.add_argument('--only', default='')
    args = ap.parse_args()
    from build_mesh import write_glb
    land = Land(args.terrain)
    args.out.mkdir(parents=True, exist_ok=True)
    Ps, Cs, Hs, Ks, Ts, infos = [], [], [], [], [], []
    base = 0
    for i, site in enumerate(SITES):
        if args.only and site[0] not in args.only.split(','):
            continue
        P, C, hn, T, info, basalt = build_one(site, land, 4747)
        # raised as a whole until no hill of the range comes up through a cliff band (8 m under it at least)
        if info['land_over_cliffs_m'] is not None and info['land_over_cliffs_m'] > -8:
            lift = info['land_over_cliffs_m'] + 8
            P, C, hn, T, info, basalt = build_one(site, land, 4747, lift)
            info['raised_m'] = round(lift, 1)
        info['sight'] = sight(info, land)
        log('   sight: ' + '  '.join('%s %+.1f (%s km, %s deg)' % (k, v['top_over_horizon_deg'], v['km'], v['bearing']) for k, v in info['sight'].items()))
        log(json.dumps({k: info.get(k) for k in ('name', 'foot_m', 'raised_m', 'top_at_m', 'land_highest_inside_rim_m', 'land_over_cliffs_m', 'rim_clearance_m', 'vertices', 'triangles', 'reach_m')} | ({'warning': info['warning']} if 'warning' in info else {})))
        Ps.append(P); Cs.append(C); Hs.append(hn); Ks.append(np.full(len(P), 1.0 if basalt else 0.0)); Ts.append(T + base); infos.append(info)
        base += len(P)
    P = np.concatenate(Ps)
    C = np.concatenate(Cs)
    T = np.concatenate(Ts)
    N = vertex_normals(P, T)
    uv0 = np.stack([((P[:, 0] - X0) / CELL + .5) / (CELLS + 1), ((P[:, 2] - Z0) / CELL + .5) / (CELLS + 1)], 1)
    uv1 = np.stack([np.concatenate(Hs), np.concatenate(Ks)], 1)
    clear = rim_clearance(P, land)
    Pl = P.copy()
    Pl[:, 2] -= MESA_Z
    write_glb(args.out / 'SM_S47_Mesas.glb', 'SM_S47_Mesas', Pl, N, uv0, uv1, C, T)
    report = {'sites': infos, 'vertices': int(len(P)), 'triangles': int(len(T)), 'rim_clearance_m': round(clear, 0), 'rim_clear_needed_m': RIM_CLEAR}
    (args.out / 'mesas.json').write_text(json.dumps(report, indent=1) + '\n')
    log('total', len(P), 'vertices', len(T), 'triangles, nearest the rim above the land', round(clear), 'm')
    if clear < RIM_CLEAR:
        log('FAIL: a mesa comes within %.0f m of the open land' % clear)
        return 1
    if args.preview:
        for vn, vx, vz in VIEWS[:3]:
            eye = (vx, float(land.at(np.array([vx]), np.array([vz]))[0]) + 1.7, vz)
            for info in infos:
                cx, cz = info['centre']
                yaw = math.degrees(math.atan2(cx - vx, -(cz - vz)))
                preview(P, T, C, args.out / ('preview_%s_%s.png' % (vn.replace(' ', ''), info['name'].replace(' ', ''))), eye, yaw, info['name'])
                break
    return 0


if __name__ == '__main__':
    sys.exit(main())
