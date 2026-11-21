#!/usr/bin/env python3
"""PHOTO86-20261120 (Tom's method: a game picture -> GPT's 1986 film photograph of the same framing -> the game moved toward it).

Numbers for the day grade s47.look.Photo86 (S47Photo86.cpp, M_Photo86 from make_photo86.py). Needs numpy and Pillow (scipy for fit).

  photo86.py stats <out.csv> <label>=<dir with name.png> ... [--ref <ref dir>]   per pair: game picture(s) against gpt1986.png
  photo86.py fit [--ref <ref dir>]                                                fit the grade to the pairs offline (the game pictures graded in numpy)
  photo86.py sim <out dir> [--ref <ref dir>] [--set Sat=1.3,Tone2=.42]   (the names of s47.look.Photo86.Dev)
  photo86.py simstats [--set ...]                                                 the offline prediction's distance to the photographs, per pair
  photo86.py sim <out dir>                                      the offline prediction as pictures (old | predicted | GPT)
  photo86.py night <out.csv> <view>=<x0,y0,x1,y1> ... -- off=<dir> on=<dir> off2=<dir> ...   the star sky: mean and p95 in a sky-only crop
  photo86.py trip <out dir> <old dir> <new dir> [--ref <ref dir>]                 triptychs old game | new game | GPT, and sheet.jpg

Measures (display values 0..1, both pictures at 400 px wide, 3 % of every edge left out for the photo's border):
  lum     mean luminance (.299 .587 .114)
  p05/p50/p95  luminance percentiles; contrast = p95 - p05; mid = std of luminance
  sat     mean HSV-like chroma / max (pixels over .08 only)
  sky_*   mean r, g, b and luminance in the sky region: where the PHOTO is clear blue (b > 1.12 r, b > g) in its upper 60 %
  sky_blue = b / r there (1 = grey, the photo's sky is about 1.6-2.0)
  green_* mean r, g, b of the game's green-dominant pixels and the photo at the same pixels (bushes)
"""
import csv, glob, os, sys
import numpy as np
from PIL import Image

REF = os.path.expanduser('~/scratch-bm/gpt-ref-20261120/ref')
W = 400
LW = np.array([.299, .587, .114])

# the grade's numbers (the same names in M_Photo86 / S47Photo86.cpp); DEFAULT is what the game draws at strength 1 in full day
DEFAULT = dict(Gain=(1.04, 1.0, 0.92), Tone=(.045, .262, .445, .665, .90), Sat=1.10,
               SkyGamma=1.05, SkySat=1.05, SkyTint=(0.47, 0.84, 1.48),
               GreenHue=0.75, GreenSat=0.60, GreenGain=1.42)


def load(path, w=W):
    im = Image.open(path).convert('RGB')
    # the references are from a 1600 x 872 window; a 1600 x 900 picture from the same camera shows 14 rows more above and below
    if im.size == (1600, 900):
        im = im.crop((0, 14, 1600, 886))
    h = round(w * 872 / 1600)
    return np.asarray(im.resize((w, h), Image.LANCZOS), dtype=np.float64) / 255


def inner(a):
    h, w = a.shape[:2]
    return a[int(h * .03):int(h * .97), int(w * .03):int(w * .97)]


def lum(a):
    return a @ LW


def sky_of(photo):
    r, g, b = photo[..., 0], photo[..., 1], photo[..., 2]
    m = (b > 1.12 * r) & (b > g) & (b > .30)
    m[int(photo.shape[0] * .6):] = False
    return m


def dome_of(photo):
    """The offline stand-in for the game's sky dome (everything past 24 km): each column down to the photo's lowest clear-blue pixel."""
    m = sky_of(photo)
    rows = np.arange(m.shape[0])[:, None]
    low = np.where(m.any(0), (m * rows).max(0), -1)
    return rows <= low[None, :]


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def grade(c, sky, P, amount=1.0):
    """M_Photo86's HLSL line by line (grain left out): display in, display out. sky: the dome mask."""
    c0 = np.clip(c, 0, 1)
    x = c0 * np.array(P['Gain'])
    # the print's tone on luminance: Catmull-Rom through five knots at 0, .25, .5, .75, 1; knot 0 is the film base (added neutral)
    L = np.maximum(x @ LW, 1e-4)
    y = list(P['Tone'])
    k = np.array([2 * y[0] - y[1]] + y + [2 * y[4] - y[3]])
    u = np.clip(L, 0, 1) * 4
    i = np.minimum(u.astype(int), 3)
    t = u - i
    p0, p1, p2, p3 = k[i], k[i + 1], k[i + 2], k[i + 3]
    Lc = .5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t * t * t)
    Lb = np.maximum(Lc - y[0], 0)
    x = x * (Lb / L)[..., None]
    x = Lb[..., None] + (x - Lb[..., None]) * P['Sat'] + y[0]
    # the green of the plants to dusty olive: green-dominant pixels only
    r, g, b = x[..., 0], x[..., 1], x[..., 2]
    wg = smooth(.04, .22, (g - np.maximum(r, b)) / np.maximum(g, 1e-4)) * (1 - sky)
    lg = x @ LW
    ol = np.stack([r + (g - r) * P['GreenHue'], g, b], -1)
    lo = ol @ LW
    ol = lo[..., None] + (ol - lo[..., None]) * P['GreenSat']
    ol = ol * (lg / np.maximum(lo, 1e-5))[..., None] * P['GreenGain']
    x = x + (ol - x) * wg[..., None]
    # the sky dome: deeper (a gamma that keeps white clouds white), more colour, a little bluer
    s = np.clip(x, 0, 1)
    ls = np.maximum(s @ LW, 1e-5)
    l2 = ls ** P['SkyGamma']
    s2 = s * (l2 / ls)[..., None]
    s2 = l2[..., None] + (s2 - l2[..., None]) * P['SkySat']
    s2 = s2 * (1 + (np.array(P['SkyTint']) - 1) * (1 - l2)[..., None])
    x = np.where(sky[..., None], s2, x)
    return c0 + (np.clip(x, 0, 1) - c0) * amount


def measures(game, photo):
    g, p = inner(game), inner(photo)
    out = {}
    sky = inner(sky_of(photo)[..., None])[..., 0]
    r_, g_, b_ = g[..., 0], g[..., 1], g[..., 2]
    green = (g_ > 1.06 * r_) & (g_ > 1.06 * b_) & (g_ > .12) & ~sky
    for tag, a in (('game', g), ('gpt', p)):
        L = lum(a)
        mx, mn = a.max(-1), a.min(-1)
        ok = mx > .08
        out[tag] = dict(lum=L.mean(), p05=np.percentile(L, 5), p50=np.percentile(L, 50), p95=np.percentile(L, 95),
                        contrast=np.percentile(L, 95) - np.percentile(L, 5), mid=L.std(),
                        sat=((mx - mn) / np.maximum(mx, 1e-4))[ok].mean(),
                        warm=(a[..., 0][~sky].mean() / max(a[..., 2][~sky].mean(), 1e-4)))
        if sky.sum() > 200:
            m = a[sky].mean(0)
            out[tag].update(sky_r=m[0], sky_g=m[1], sky_b=m[2], sky_lum=m @ LW, sky_blue=m[2] / max(m[0], 1e-4))
        if green.sum() > 150:
            m = a[green].mean(0)
            out[tag].update(green_r=m[0], green_g=m[1], green_b=m[2], green_n=int(green.sum()))
    return out


KEYS = ['lum', 'p05', 'p50', 'p95', 'contrast', 'mid', 'sat', 'warm', 'sky_r', 'sky_g', 'sky_b', 'sky_lum', 'sky_blue', 'green_r', 'green_g', 'green_b']


def pairs(ref):
    out = []
    for d in sorted(glob.glob(os.path.join(ref, '*'))):
        if os.path.exists(os.path.join(d, 'gpt1986.png')):
            out.append((os.path.basename(d), d))
    bay = os.path.join(os.path.dirname(ref), 'gas-bay')
    if os.path.exists(os.path.join(bay, 'gpt1986.png')):
        out.append(('gas-bay', bay))
    return out


def find(d, name):
    for pat in ('%s.png' % name, '*-%s.png' % name, '*%s*.png' % name):
        hit = sorted(glob.glob(os.path.join(d, pat)))
        if hit:
            return hit[0]
    return None


def cmd_stats(argv, ref):
    out, sets = argv[0], [a.split('=', 1) for a in argv[1:]]
    rows = []
    for name, d in pairs(ref):
        photo = load(os.path.join(d, 'gpt1986.png'))
        cols = [('d157', os.path.join(d, 'ingame.png'))] + [(l, find(p, name)) for l, p in sets]
        base = None
        for label, path in cols:
            if not path:
                continue
            m = measures(load(path), photo)
            if base is None:
                base = m
                rows.append([name, 'gpt'] + [m['gpt'].get(k, '') for k in KEYS] + [''])
            # how far from the photo, as one number: the mean absolute difference of the measures that exist (display units)
            dist = np.mean([abs(m['game'][k] - m['gpt'][k]) for k in ('lum', 'p05', 'p50', 'p95', 'sat', 'sky_r', 'sky_g', 'sky_b') if k in m['game'] and k in m['gpt']])
            rows.append([name, label] + [m['game'].get(k, '') for k in KEYS] + [dist])
    with open(out, 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['pair', 'picture'] + KEYS + ['distance_to_gpt'])
        for r in rows:
            w.writerow([('%.4f' % v) if isinstance(v, float) else v for v in r])
    labels = ['d157'] + [l for l, _ in sets]
    print('%-18s' % 'pair' + ''.join('%10s' % l for l in labels))
    tot = {l: [] for l in labels}
    for name, _ in pairs(ref):
        line = '%-18s' % name
        for l in labels:
            v = [r[-1] for r in rows if r[0] == name and r[1] == l]
            line += '%10.4f' % v[0] if v else '%10s' % '-'
            if v:
                tot[l].append(v[0])
        print(line)
    print('%-18s' % 'MEAN' + ''.join('%10.4f' % np.mean(tot[l]) if tot[l] else '%10s' % '-' for l in labels))
    print('wrote', out)


def cmd_sim(argv, ref, P=DEFAULT):
    os.makedirs(argv[0], exist_ok=True)
    for name, d in pairs(ref):
        photo = load(os.path.join(d, 'gpt1986.png'), 800)
        game = load(os.path.join(d, 'ingame.png'), 800)
        new = grade(game, dome_of(photo), P)
        row = np.concatenate([game, new, photo], 1)
        Image.fromarray((row * 255 + .5).astype(np.uint8)).save(os.path.join(argv[0], name + '.jpg'), quality=88)
    print('wrote', argv[0])


def cmd_simstats(argv, ref):
    tot = []
    for name, d in pairs(ref):
        photo = load(os.path.join(d, 'gpt1986.png'))
        game = load(os.path.join(d, 'ingame.png'))
        dist = []
        for g in (game, grade(game, dome_of(photo), DEFAULT)):
            m = measures(g, photo)
            dist.append(np.mean([abs(m['game'][k] - m['gpt'][k]) for k in ('lum', 'p05', 'p50', 'p95', 'sat', 'sky_r', 'sky_g', 'sky_b') if k in m['game'] and k in m['gpt']]))
        m = measures(grade(game, dome_of(photo), DEFAULT), photo)
        print('%-18s %.4f -> %.4f   lum %.3f/%.3f sat %.3f/%.3f warm %.2f/%.2f skyblue %s' % (name, dist[0], dist[1], m['game']['lum'], m['gpt']['lum'], m['game']['sat'], m['gpt']['sat'],
              m['game']['warm'], m['gpt']['warm'], '%.2f/%.2f' % (m['game']['sky_blue'], m['gpt']['sky_blue']) if 'sky_blue' in m['game'] else '-'))
        tot.append(dist)
    print('MEAN %.4f -> %.4f' % tuple(np.mean(tot, 0)))


def cmd_night(argv, ref):
    """night <out.csv> <name>=<x0,y0,x1,y1> ... -- <label>=<dir> ...   (the first dir is the reference: grade off)
    The star sky's mean and 95th percentile (luminance 0-255, full size, a sky-only crop chosen by looking at the pictures), every other
    folder against the first in per cent. Folders with the same settings as the first (labels starting "off") are the controls: the noise."""
    out = argv[0]; cut = argv.index('--')
    crops = {a.split('=')[0]: [float(v) for v in a.split('=')[1].split(',')] for a in argv[1:cut]}
    sets = [a.split('=', 1) for a in argv[cut + 1:]]
    rows = [['view', 'picture', 'mean', 'p95', 'mean_pct_vs_first', 'p95_pct_vs_first']]
    for name, c in crops.items():
        base = None
        for label, d in sets:
            path = find(d, name)
            if not path:
                continue
            a = np.asarray(Image.open(path).convert('RGB'), dtype=np.float64)
            h, w = a.shape[:2]
            L = (a @ LW)[int(h * c[1]):int(h * c[3]), int(w * c[0]):int(w * c[2])]
            m, p = L.mean(), np.percentile(L, 95)
            if base is None:
                base = (m, p)
            rows.append([name, label, '%.4f' % m, '%.3f' % p, '%+.3f' % ((m / base[0] - 1) * 100), '%+.3f' % ((p / base[1] - 1) * 100 if base[1] else 0)])
    with open(out, 'w', newline='') as f:
        csv.writer(f).writerows(rows)
    for r in rows:
        print(''.join('%-22s' % v for v in r))


def cmd_trip(argv, ref):
    out, old, new = argv[:3]
    os.makedirs(out, exist_ok=True)
    strips = []
    for name, d in pairs(ref):
        a = find(old, name) or os.path.join(d, 'ingame.png')
        b = find(new, name)
        if not b:
            continue
        row = np.concatenate([load(a, 800), load(b, 800), load(os.path.join(d, 'gpt1986.png'), 800)], 1)
        im = Image.fromarray((row * 255 + .5).astype(np.uint8))
        im.save(os.path.join(out, name + '.jpg'), quality=90)
        strips.append(im.resize((1200, round(1200 * im.height / im.width)), Image.LANCZOS))
    if strips:
        half = (len(strips) + 1) // 2
        for i, part in enumerate((strips[:half], strips[half:])):
            if not part:
                continue
            sheet = Image.new('RGB', (1200, sum(s.height for s in part)))
            y = 0
            for s in part:
                sheet.paste(s, (0, y)); y += s.height
            sheet.save(os.path.join(out, 'sheet%d.jpg' % (i + 1)), quality=88)
    print('wrote', out, len(strips), 'triptychs (old | new | GPT)')


def cmd_fit(argv, ref):
    from scipy.optimize import minimize
    data = []
    for name, d in pairs(ref):
        photo = load(os.path.join(d, 'gpt1986.png'), 200)
        data.append((name, load(os.path.join(d, 'ingame.png'), 200), photo, dome_of(photo)))
    # the tone and the white balance are set from the luminance quantiles (outdoors); the fit is for the colour only
    data = [d for d in data if d[0] not in ('garage-door', 'in-front-aisle', 'in-kitchen', 'gas-bay')]
    names = ['Sat', 'SkyGamma', 'SkySat', 'Tr', 'Tg', 'Tb', 'GreenHue', 'GreenSat', 'GreenGain']
    x0 = [1.25, 1.3, 1.5, .85, .97, 1.06, .55, .55, .88]

    def P_of(x):
        return dict(DEFAULT, Sat=x[0], SkyGamma=x[1], SkySat=x[2], SkyTint=(x[3], x[4], x[5]), GreenHue=x[6], GreenSat=x[7], GreenGain=x[8])

    def cost(x):
        P, tot = P_of(x), 0
        for name, game, photo, dome in data:
            m = measures(grade(game, dome, P), photo)
            for k in ('lum', 'p05', 'p50', 'p95', 'sat', 'sky_r', 'sky_g', 'sky_b', 'green_r', 'green_g', 'green_b'):
                if k in m['game'] and k in m['gpt']:
                    tot += (m['game'][k] - m['gpt'][k]) ** 2 * (2 if k.startswith('sky') else 1)
        return tot
    print('start', cost(x0))
    r = minimize(cost, x0, method='Nelder-Mead', options=dict(maxiter=900, xatol=2e-3, fatol=1e-5))
    print('fit', r.fun)
    for n, v in zip(names, r.x):
        print('  %-10s %.3f' % (n, v))


def main():
    a = sys.argv[1:]
    ref = REF
    if '--ref' in a:
        i = a.index('--ref'); ref = a[i + 1]; del a[i:i + 2]
    if '--set' in a:
        i = a.index('--set')
        for part in a[i + 1].split(','):
            key, v = part.split('='); v = float(v)
            if key[:4] == 'Tone': t = list(DEFAULT['Tone']); t[int(key[4])] = v; DEFAULT['Tone'] = tuple(t)
            elif key[:4] == 'Gain' and len(key) == 5: t = list(DEFAULT['Gain']); t['RGB'.index(key[4])] = v; DEFAULT['Gain'] = tuple(t)
            elif key[:7] == 'SkyTint': t = list(DEFAULT['SkyTint']); t['RGB'.index(key[7])] = v; DEFAULT['SkyTint'] = tuple(t)
            else: DEFAULT[{'Sat': 'Sat', 'SkySat': 'SkySat', 'GreenSat': 'GreenSat'}.get(key, key)] = v
        del a[i:i + 2]
    if not a:
        sys.exit(__doc__)
    {'stats': cmd_stats, 'fit': cmd_fit, 'sim': cmd_sim, 'simstats': cmd_simstats, 'night': cmd_night, 'trip': cmd_trip}[a[0]](a[1:], ref)


main()
