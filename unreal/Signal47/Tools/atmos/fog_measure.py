#!/usr/bin/env python3
"""Measure the -S47AtmosViews pictures (S47AtmosViews.cpp): the star sky outdoors and the beam's contrast indoors.

usage:
  fog_measure.py pairs <out dir> <views dir>:<tour log> [<views dir>:<tour log> ...]
  fog_measure.py quad  <out dir> <views dir>:<tour log>

Every view is of one KIND, by its name (VIEWS below, the first pattern that the name holds). A name that no pattern holds stops the run
with an error: there is no default crop. (FOG4's script fell back to the top tenth of the frame, and so counted the lab's ceiling as sky.)

SKY views (pairs): a crop that holds only sky (fractions x0,y0,x1,y1, chosen by looking at the pictures), and in it the mean, the 95th
percentile and the star count (pixels that are their 5x5 maximum and stand at least STAR over the 5x5 median, luminance 0-255).
  - mean and p95: on within +-1 % of off, as before. (A control that fails this is marked: the view's own noise then reaches the limit.)
  - stars: the stars twinkle, so two pictures with nothing changed do not count alike. The tolerance is measured, not assumed: for each
    crop, every CONTROL difference seen in the run is collected, and the largest is the tolerance, with a floor of FLOOR_REL of the count
    and FLOOR_ABS stars. A control is two pictures from the same camera with the same settings on both sides: a "-ctl"/"-control" pair
    (its off and on halves), and any two pictures whose "atmos fog4" log lines (the CVars as read when shot) are the same for the same
    place and hour. All the folders given on one command line are one run. A crop with no control at all is judged on the floor alone,
    and says so ("no control").
INDOOR views: never a sky or star test. Two strips (fractions, drawn on the output): BEAM inside the expected beam and NEAR beside it on
the same background. The beam's contrast is mean(BEAM) - mean(NEAR), luminance 0-255 as displayed (after the game's tone curve, so not
scene-linear: compare within one camera only). A view whose beam fills all of its dark background has no NEAR strip (None): only the
beam strip's lift is reported there (on a dark, unlit background the lift is the air's own light).
  - pairs: the contrast in off and on, and its change.
  - quad (FOG5's 2 x 2, one camera): A beam off + no pocket, B beam on + no pocket, C beam off + pocket, D beam on + pocket. Picture
    names "<nn>-f5-lab-<camera>-<set>-<hhmm>-off|on.png"; the set "nofog" gives A (off) and B (on), every other set gives C and D
    (a set pairs with the "nofog<suffix>" whose suffix its name ends with: "haze0cd480" with "nofog480", "mooda" with "nofogmooda"). Reported: the strips' means for A-D, the contrast in each, the beam's gain without the
    pocket (B-A) and with it (D-C), and the pocket's share (D-C)-(B-A): what the haze adds to the beam, the surfaces' own light taken out.
    The noise floor is the largest difference between pictures with the same settings (the A halves of "nofog" and "nofog480").
Indoor views may also name the floor pool under the beam: its mean and the share of burnt-out pixels (every channel at 250 or over) are
reported, with the whole frame's mean and 10th percentile (how much of the room can still be read).
"""
import glob, os, re, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageStat

STAR = 30
FLOOR_REL, FLOOR_ABS = .01, 3
SKY, INDOOR = 'sky', 'indoor'
# (pattern, kind, sky crop | (beam strip, near strip, floor pool)); the first pattern that the view's name holds
VIEWS = [
    # wall: the camera aims at the beam, so it is the frame's middle; the bare west wall over the shelf behind both strips
    ('lab-wall', INDOOR, ((.47, .26, .53, .44), (.62, .26, .68, .44), (.42, .90, .58, 1.0))),
    # door: the open personnel door's dark yard under the HUD ring, all of it behind the beam (the cone is wider than the door from
    # anywhere in the room), so there is no strip beside it on the same background: the lift of the one strip is the measure
    ('lab-door', INDOOR, ((.482, .52, .522, .56), None, (.40, .80, .55, .92))),
    ('ew-threshold', INDOOR, ((.45, .36, .49, .58), (.40, .36, .44, .58), (.42, .62, .49, .70))),
    ('ew-bench', INDOOR, ((.41, .37, .46, .46), (.295, .37, .345, .46), None)),
    ('sky-up', SKY, (0, 0, .88, 1)), ('sky-horizon', SKY, (0, .05, .88, .38)), ('sky-town', SKY, (0, 0, 1, .30)),
    ('sky-yard', SKY, (0, 0, 1, .45)), ('sky-ew-roof', SKY, (0, 0, 1, .25)), ('sky-gas', SKY, (0, 0, 1, .2)),
    ('ew-yard', SKY, (0, 0, .35, .10)), ('gas-street', SKY, (0, 0, 1, .12)), ('street', SKY, (.15, 0, .65, .25)),
    ('plaza', SKY, (0, 0, 1, .12)), ('heads', SKY, (0, 0, 1, .15)), ('highway', SKY, (0, 0, 1, .38)), ('gas', SKY, (0, 0, 1, .12)),
]


def spec_of(name):
    for pat, kind, geo in VIEWS:
        if pat in name:
            return pat, kind, geo
    sys.exit('fog_measure: unknown view "%s": add it to VIEWS as sky (with a sky-only crop) or indoor (with its two strips)' % name)


def box_px(frac, w, h):
    return (int(w * frac[0]), int(h * frac[1]), int(w * frac[2]), int(h * frac[3]))


def sky_stats(img, box):
    L = img.convert('L').crop(box)
    h = L.histogram(); n = sum(h); acc = 0; p95 = 0.
    for v, c in enumerate(h):
        if acc + c >= .95 * n:
            p95 = v - .5 + (.95 * n - acc) / max(c, 1)  # (interpolated inside the bin)
            break
        acc += c
    mean = ImageStat.Stat(L).mean[0]
    mx = L.filter(ImageFilter.MaxFilter(5)); md = L.filter(ImageFilter.MedianFilter(5))
    ismax = ImageChops.difference(mx, L).point(lambda v: 255 if v == 0 else 0)
    lifted = ImageChops.subtract(L, md).point(lambda v: 255 if v >= STAR else 0)
    return mean, p95, ImageChops.multiply(ismax, lifted).histogram()[255]


def strip_mean(img, frac):
    if frac is None: return float('nan')  # (a view with no near strip: its contrast is not a number, its lift is)
    w, h = img.size
    return ImageStat.Stat(img.convert('L').crop(box_px(frac, w, h))).mean[0]


def clip_of(img, frac):
    """the floor pool under the beam: mean luminance and the share of pixels with every channel at 250 or over (burnt out to white)"""
    if frac is None: return float('nan'), float('nan')
    c = img.convert('RGB').crop(box_px(frac, *img.size))
    burnt = Image.eval(ImageChops.darker(ImageChops.darker(c.getchannel('R'), c.getchannel('G')), c.getchannel('B')), lambda v: 255 if v >= 250 else 0).histogram()[255]
    return ImageStat.Stat(c.convert('L')).mean[0], 100. * burnt / (c.size[0] * c.size[1])


def frame_of(img):
    """how readable the whole frame is: mean luminance and its 10th percentile (the dark end)"""
    L = img.convert('L'); h = L.histogram(); n = sum(h); acc = 0; p10 = 0
    for v, c in enumerate(h):
        acc += c
        if acc >= .10 * n: p10 = v; break
    return ImageStat.Stat(L).mean[0], p10


def read_log(path):
    """per picture: gpu (mean, p95, frame p95), the CVars as read (fog4 line), the lab's real state (fog5 lines)"""
    gpu, cv, lab, labcv = {}, {}, {}, {}
    if path and os.path.exists(path):
        for line in open(path, errors='replace'):
            m = re.search(r'atmos picture (\S+)\.png .* (ON|OFF) gpu=([\d.]+) ms p95 ([\d.]+) frame p95 ([\d.]+)', line)
            if m: gpu[m.group(1)] = (float(m.group(3)), float(m.group(4)), float(m.group(5)))
            m = re.search(r'atmos fog4 (\S+)\.png (.*)', line)
            if m: cv[m.group(1)] = m.group(2).strip()
            m = re.search(r'atmos fog5 (\S+)\.png (.*)', line)
            if m: lab[m.group(1)] = m.group(2).strip()
            m = re.search(r'atmos fog5cv (\S+)\.png (.*)', line)
            if m: labcv[m.group(1)] = m.group(2).strip()
    return gpu, cv, lab, labcv


def place_of(n):
    """'73-f4-1-ew-yard-s4-0215' -> ('f4-1-ew-yard-s4', '0215')"""
    m = re.match(r'\d+-(.*)-(\d{4})$', n)
    return (m.group(1), m.group(2)) if m else (n, '')


def camera_of(place):
    """the camera's name: the place without the test's prefix and its variant's suffix (for grouping repeats of one frame)"""
    return re.sub(r'^(f4-\d[a-z]?-|pk-)', '', place)


def pairs(out, sources):
    os.makedirs(out, exist_ok=True)
    items = []  # every off/on pair of every folder
    for src in sources:
        d, _, log = src.partition(':')
        gpu, cv, _, _ = read_log(log)
        for off in sorted(glob.glob(os.path.join(d, '*-off.png'))):
            on = off[:-8] + '-on.png'
            if not os.path.exists(on): continue
            n = os.path.basename(off)[:-8]
            pat, kind, geo = spec_of(n)
            items.append(dict(d=d, n=n, off=off, on=on, pat=pat, kind=kind, geo=geo, gpu=gpu, cv=cv, tag=os.path.basename(os.path.normpath(d))))
    # the sky's numbers, and the controls: same crop, same camera frame (place without variant is not enough: the frame is the
    # view's eye and aim, which the name's pattern and hour stand for only inside one test's family), same CVars as read
    shots = {}  # (pattern, hour, cvars as read) -> [star counts]
    for it in items:
        if it['kind'] != SKY: continue
        a = Image.open(it['off']).convert('RGB'); b = Image.open(it['on']).convert('RGB')
        box = box_px(it['geo'], *a.size)
        it['a'] = sky_stats(a, box); it['b'] = sky_stats(b, box)
        place, hour = place_of(it['n'])
        it['ctl'] = bool(re.search(r'-(ctl|control)$', place))
        for half, st in (('off', it['a']), ('on', it['b'])):
            c = it['cv'].get(it['n'] + '-' + half)
            # a frame is the same camera only when the place's camera part is the same (street-a/-b, yard/-after are one frame)
            frame = re.sub(r'-(ctl|control|after|a|b|s4|s8|built)$', '', re.sub(r'^(f4-\d[a-z]?-)((hi|lo|r\d+)-)?', '', place))
            if c is not None: shots.setdefault((frame, hour, c), []).append(st[2])
    tol = {}  # pattern -> (largest control difference relative to the count, how many controls)
    def note(pat, lo, hi):
        rel = (hi - lo) / max(lo, 1)
        was = tol.get(pat, (0., 0)); tol[pat] = (max(was[0], rel), was[1] + 1)
    for it in items:
        if it['kind'] == SKY and it['ctl']: note(it['pat'], min(it['a'][2], it['b'][2]), max(it['a'][2], it['b'][2]))
    for (frame, hour, c), counts in shots.items():
        if len(counts) > 1: note(spec_of(frame)[0], min(counts), max(counts))
    rows = []
    for it in items:
        a = Image.open(it['off']).convert('RGB'); b = Image.open(it['on']).convert('RGB'); w, h = a.size
        allm = sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3
        g0 = it['gpu'].get(it['n'] + '-off'); g1 = it['gpu'].get(it['n'] + '-on')
        perf = 'gpu off %.2f on %.2f (%+.2f) p95 %.2f/%.2f' % (g0[0], g1[0], g1[0] - g0[0], g0[1], g1[1]) if g0 and g1 else 'gpu n/a'
        W = 1280; H = int(h * W / w)
        s = Image.new('RGB', (W * 2, H + 54), (0, 0, 0)); s.paste(a.resize((W, H)), (0, 54)); s.paste(b.resize((W, H)), (W, 54))
        dr = ImageDraw.Draw(s)
        def rect(frac, colour):
            for x in (0, W):
                dr.rectangle([x + int(frac[0] * W), 54 + int(frac[1] * H), x + int(frac[2] * W) - 1, 54 + int(frac[3] * H) - 1], outline=colour)
        if it['kind'] == SKY:
            (ma, pa, sa), (mb, pb, sb) = it['a'], it['b']
            dm = 100 * (mb - ma) / max(ma, .01); dp = 100 * (pb - pa) / max(pa, .5)
            rel, nctl = tol.get(it['pat'], (0., 0))
            allow = max(FLOOR_ABS, FLOOR_REL * max(sa, 1), rel * max(sa, 1))
            okm, okp, oks = abs(dm) <= 1, abs(dp) <= 1, abs(sb - sa) <= allow
            why = ', '.join(t for t, o in (('mean', okm), ('p95', okp), ('stars', oks)) if not o)
            text = 'SKY %s mean %.2f->%.2f (%+.2f%%) p95 %.2f->%.2f (%+.2f%%) stars %d->%d (allowed +-%.0f: %s) %s' % (
                it['pat'], ma, mb, dm, pa, pb, dp, sa, sb, allow, '%d control(s), largest %.1f %%' % (nctl, 100 * rel) if nctl else 'no control, floor', 'PASS' if okm and okp and oks else 'FAIL (' + why + (': a control, so this limit is inside the view\'s own noise' if it['ctl'] else '') + ')')
            rect(it['geo'], (60, 60, 255)); legend = '(blue box: sky crop)'
        else:
            beam, near, pool = it['geo']
            ca = strip_mean(a, beam) - strip_mean(a, near); cb = strip_mean(b, beam) - strip_mean(b, near)
            (fa, da), (fb, db) = frame_of(a), frame_of(b); (pa_, ka), (pb_, kb) = clip_of(a, pool), clip_of(b, pool)
            text = 'INDOOR %s beam strip %.2f->%.2f near strip %.2f->%.2f contrast (beam-near) %+.2f->%+.2f (change %+.2f of 255) | frame mean %.1f->%.1f p10 %d->%d | pool mean %.0f->%.0f burnt %.1f%%->%.1f%%; no sky test' % (
                it['pat'], strip_mean(a, beam), strip_mean(b, beam), strip_mean(a, near), strip_mean(b, near), ca, cb, cb - ca, fa, fb, da, db, pa_, pb_, ka, kb)
            rect(beam, (255, 220, 0))
            if near: rect(near, (0, 220, 255))
            if pool: rect(pool, (255, 90, 90))
            legend = '(yellow: beam strip, cyan: near strip, red: floor pool)'
        dr.text((8, 4), '%s   OFF: %s' % (it['n'], it['cv'].get(it['n'] + '-off', '?')), fill=(255, 255, 255))
        dr.text((8, 20), 'ON: %s' % it['cv'].get(it['n'] + '-on', '?'), fill=(255, 255, 255))
        dr.text((8, 36), '%s   frame diff %.2f   %s   %s' % (text, allm, perf, legend), fill=(255, 255, 160))
        s.save(os.path.join(out, '%s-%s.jpg' % (it['tag'], it['n'])), quality=88)
        rows.append('%-8s %-34s %s  frame %.2f  %s' % (it['tag'], it['n'], text, allm, perf))
    rows.append('')
    for pat, (rel, nctl) in sorted(tol.items()):
        rows.append('star tolerance %-12s largest control difference %.2f %% over %d control(s) (floor %.0f %% / %d stars)' % (pat, 100 * rel, nctl, 100 * FLOOR_REL, FLOOR_ABS))
    open(os.path.join(out, 'summary.txt'), 'w').write('\n'.join(rows) + '\n')
    print('\n'.join(rows))


def quad(out, src):
    os.makedirs(out, exist_ok=True)
    d, _, log = src.partition(':')
    _, _, lab, labcv = read_log(log)
    shots = {}  # camera -> set -> half -> (file, name)
    for f in sorted(glob.glob(os.path.join(d, '*-f5-lab-*.png'))):
        n = os.path.basename(f)[:-4]
        m = re.match(r'\d+-f5-lab-([a-z0-9]+)-([a-z0-9]+)-\d{4}-(off|on)$', n)
        if not m: sys.exit('fog_measure: "%s" is not <nn>-f5-lab-<camera>-<set>-<hhmm>-off|on' % n)
        spec_of(n)
        shots.setdefault(m.group(1), {}).setdefault(m.group(2), {})[m.group(3)] = (f, n)
    rows = []
    for cam, sets in sorted(shots.items()):
        _, kind, (beam, near, pool) = spec_of('f5-lab-' + cam)
        if kind != INDOOR: sys.exit('fog_measure: the quad is for indoor views')
        def m2(file): img = Image.open(file).convert('RGB'); return strip_mean(img, beam), strip_mean(img, near)
        # the noise floor: the same settings shot twice (the beam-off halves of the pocket-less sets)
        # (same settings = the same logged state of beam and pocket; without a log, every pocket-less beam-off half)
        groups = {}
        for k, s in sorted(sets.items()):
            if k.startswith('nofog') and 'off' in s: groups.setdefault(re.sub(r'(beam vis=0) cd=[\d.]+', r'\1', lab.get(s['off'][1], '')), []).append(m2(s['off'][0]))  # (an unlit beam's candela is not a setting)
        offs = max(groups.values(), key=len, default=[])
        noise = max([abs(offs[i][0] - offs[0][0]) for i in range(1, len(offs))] + ([abs(offs[i][1] - offs[0][1]) for i in range(1, len(offs))] if near else []), default=float('nan'))
        rows.append('camera %s: beam strip %s, near strip %s; noise floor (same settings twice) %s' % (cam, beam, near, '%.2f of 255' % noise if noise == noise else 'n/a (no two pictures alike in this run)'))
        for name, s in sorted(sets.items()):
            if name.startswith('nofog'): continue
            # its pocket-less pair: the "nofog<suffix>" with the longest suffix that this set's name ends with ("nofog" itself otherwise)
            bname = max((k for k in sets if k.startswith('nofog') and name.endswith(k[5:])), key=len, default='nofog')
            base = sets.get(bname)
            if not base or 'off' not in base or 'on' not in base or 'off' not in s or 'on' not in s:
                rows.append('  %s: incomplete (needs %s off/on and its own off/on)' % (name, bname)); continue
            files = {'A': base['off'], 'B': base['on'], 'C': s['off'], 'D': s['on']}
            v = {k: m2(f[0]) for k, f in files.items()}
            c = {k: v[k][0] - v[k][1] for k in v}
            gain0, gain1 = c['B'] - c['A'], c['D'] - c['C']
            lift0, lift1 = v['B'][0] - v['A'][0], v['D'][0] - v['C'][0]
            if near:
                rows.append('  %-12s beam/near  A %.2f/%.2f  B %.2f/%.2f  C %.2f/%.2f  D %.2f/%.2f' % ((name,) + tuple(x for k in 'ABCD' for x in v[k])))
                rows.append('  %-12s contrast   A %+.2f  B %+.2f  C %+.2f  D %+.2f | beam gain: no pocket (B-A) %+.2f, pocket (D-C) %+.2f, pocket share %+.2f | beam strip lift B-A %+.2f, D-C %+.2f | pocket veil on near strip (C-A) %+.2f' % (
                    name, c['A'], c['B'], c['C'], c['D'], gain0, gain1, gain1 - gain0, lift0, lift1, v['C'][1] - v['A'][1]))
                verdict = 'beam gain without pocket (B-A) %+.2f, with pocket (D-C) %+.2f, pocket share %+.2f of 255' % (gain0, gain1, gain1 - gain0)
            else:
                rows.append('  %-12s beam strip A %.2f  B %.2f  C %.2f  D %.2f | lift: no pocket (B-A) %+.2f, pocket (D-C) %+.2f, pocket share %+.2f | pocket veil (C-A) %+.2f | D over C %.2fx' % (
                    name, v['A'][0], v['B'][0], v['C'][0], v['D'][0], lift0, lift1, lift1 - lift0, v['C'][0] - v['A'][0], v['D'][0] / max(v['C'][0], .01)))
                verdict = 'beam strip lift without pocket (B-A) %+.2f, with pocket (D-C) %+.2f, pocket share %+.2f of 255 (no near strip here)' % (lift0, lift1, lift1 - lift0)
            if pool:
                pc = {k: clip_of(Image.open(f[0]), pool) for k, f in files.items()}
                rows.append('  %-12s floor pool mean/burnt  ' % name + '  '.join('%s %.0f/%.1f%%' % (k, pc[k][0], pc[k][1]) for k in 'ABCD') + '   frame mean/p10  ' + '  '.join('%s %.0f/%d' % ((k,) + frame_of(Image.open(files[k][0]))) for k in 'ABCD'))
            for k in 'ABCD':
                rows.append('     %s %s: %s' % (k, files[k][1], lab.get(files[k][1], 'state not logged')))
                if files[k][1] in labcv: rows.append('        %s' % labcv[files[k][1]])
            im = {k: Image.open(f[0]).convert('RGB') for k, f in files.items()}
            w, h = im['A'].size; W = 1280; H = int(h * W / w); T = 40
            sheet = Image.new('RGB', (W * 2, (H + T) * 2 + 40), (0, 0, 0)); dr = ImageDraw.Draw(sheet)
            cap = {'A': 'A beam off, no pocket', 'B': 'B beam on, no pocket', 'C': 'C beam off, pocket (%s)' % name, 'D': 'D beam on, pocket (%s)' % name}
            for i, k in enumerate('ABCD'):
                x, y = (i % 2) * W, (i // 2) * (H + T)
                sheet.paste(im[k].resize((W, H)), (x, y + T))
                for frac, colour in ((beam, (255, 220, 0)), (near, (0, 220, 255))):
                    if frac is None: continue
                    dr.rectangle([x + int(frac[0] * W), y + T + int(frac[1] * H), x + int(frac[2] * W) - 1, y + T + int(frac[3] * H) - 1], outline=colour)
                dr.text((x + 8, y + 4), ('%s   beam %.2f near %.2f contrast %+.2f' % (cap[k], v[k][0], v[k][1], c[k])) if near else '%s   beam strip %.2f' % (cap[k], v[k][0]), fill=(255, 255, 255))
                dr.text((x + 8, y + 20), (lab.get(files[k][1], '?'))[:205], fill=(190, 190, 190))
            dr.text((8, (H + T) * 2 + 4), 'f5-lab-%s %s: %s; noise floor %s' % (cam, name, verdict, '%.2f' % noise if noise == noise else 'n/a'), fill=(255, 255, 160))
            dr.text((8, (H + T) * 2 + 20), 'yellow: beam strip, cyan: near strip (same background, where there is one); luminance as displayed, 0-255', fill=(255, 255, 160))
            sheet.save(os.path.join(out, 'quad-%s-%s.jpg' % (cam, name)), quality=88)
            # the difference D-C and B-A, eight times, to see where the beam's light is at all
            for tag, hi, lo in (('DminusC', 'D', 'C'), ('BminusA', 'B', 'A')):
                ImageChops.subtract(im[hi], im[lo]).point(lambda p: min(255, p * 8)).resize((W, H)).save(os.path.join(out, 'diff-%s-%s-%s-x8.jpg' % (cam, name, tag)), quality=85)
    open(os.path.join(out, 'summary.txt'), 'w').write('\n'.join(rows) + '\n')
    print('\n'.join(rows))


if __name__ == '__main__':
    if len(sys.argv) < 4 or sys.argv[1] not in ('pairs', 'quad'): sys.exit(__doc__)
    if sys.argv[1] == 'pairs': pairs(sys.argv[2], sys.argv[3:])
    else: quad(sys.argv[2], sys.argv[3])
