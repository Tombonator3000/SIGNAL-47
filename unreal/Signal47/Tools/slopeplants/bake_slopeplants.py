#!/usr/bin/env python3
"""Where the slope plants stand: one-seed juniper, creosote, mormon tea, yucca and grama on the range's hills and the mesas.

Plain NumPy; starts neither Blender nor Unreal. Samples the meshes the game draws (SM_FF_Range.glb from
Tools/freeformterrain/build_range.py, SM_S47_Mesas.glb from Tools/mesas/build_mesas.py) triangle by triangle, so every plant
stands on the surface that is actually drawn, with that triangle's own slope and aspect. The range's cache (range_G, the lowest
ground the game draws; range_M, the material's masks) says how far a point stands over the plain and where the material already
paints shrubs and bare rock.

    python3 bake_slopeplants.py --terrain <terreng-2026-11-07/freeformterrain> --mesas <build_mesas.py --out> --out <dir> [--stats]

Run it again whenever the range or the mesas are built again (their shape is what the plants stand on). The input hashes are in
slope_plants.json; S47SlopePlants logs them.

Out: slope_plants.bin (records, below), slope_plants.json (kinds, counts, rules, input hashes), preview_slopeplants.png (map).

Frame: the range's own (build_range.py): x east, y up, z south - 2060, metres, as both GLBs. The game puts the components on the
range's parent with the range's transform, so a record is in the same terms as a vertex of SM_FF_Range.

Record, 16 bytes little-endian: float32 x, y, z; uint8 kind (KINDS index); uint8 yaw (/256 turns); uint8 scale ((s - .5) / 1.5 * 255);
uint8 spare (0). Sorted by kind.

Rules (SPECIES below; densities are plants per hectare where everything favours them):
- None on the plain (less than ABOVE_MIN over the lowest ground the game draws), none inside S47OpenLand's rim unless WALK_ABOVE
  over the ground (above what the player and the truck can reach: S47Relief stops them 5 m up a fan), none on cliffs.
- Slope from the triangle's own normal; aspect: north-facing (normal toward -z) is cooler and wetter, so junipers crowd there and on
  benches (gentle ground high on a hill); creosote takes the low, warm, south-facing fans; mormon tea the rocky slopes; yucca the
  middle slopes; grama the gentle ground near the rim only (it is a dot of a pixel past 700 m).
- The range material's own shrub mask (range_M red: washes and lower slopes) and rock mask (green) push the plants into the gullies
  and off the bare rock, so the geometry agrees with the speckle the material paints from afar.
- Patchiness from a 150-600 m noise, as real juniper stands are.
- Within 1.2-2.5 km of the rim, flat ground (under 2.5-5 degrees) gets none: that is the plain beyond the walk, and a ring of
  plants round the land the player is on would draw its edge.
- Each kind fades out with distance from S47OpenLand's rim (the nearest the camera can be) toward its cull distance.
- Mesas: plants on the soil patches of the tops (vertex colour A on caprock), thin on the talus (B), on the apron (A) where it stands
  over the range; never on the cliffs (R). Range points under a mesa are dropped.
"""
import argparse
import hashlib
import json
import math
import struct
import sys
from pathlib import Path

import numpy as np

CELLS = 4096
EXTENT = 24000.0
CELL = EXTENT / CELLS
X0, Z0 = -1100.0 - EXTENT / 2, -200.0 - EXTENT / 2      # build_range.py PLACE_X/Z: road-local
MESA_Z = 2060.0                                         # the range's node stands at road-local z 2060
RIM = (-2950.0, 2250.0, -2650.0, 4350.0)                # S47OpenLand RimX0, RimX1, RimZ0, RimZ1 (road-local)
RIM_MARGIN = 60.0
ABOVE_MIN = 2.0                                         # over the lowest drawn ground: not the plain
WALK_ABOVE = 7.0                                        # inside the rim: higher than anyone gets (S47Relief: 5 m up a fan)
SEED = 4711

# name, file stem of each variant (and its share), base density per hectare, cull distance (m from the camera), size range
# (scale on the model), sink radius (m: how much of the trunk goes under on a slope)
SPECIES = {
    'juniper':   dict(variants=(('SM_SP_Juniper_A', .55), ('SM_SP_Juniper_B', .45)), per_ha=48.0, cull=9500.0, scale=(.85, 1.45), sink=.45),   # (NATURE-20261201 round 5: 22 -> 48, larger: a clear dark speckle at 1-3 km)
    'creosote':  dict(variants=(('SM_SP_Creosote_A', .5), ('SM_SP_Creosote_B', .5)), per_ha=34.0, cull=3200.0, scale=(.7, 1.25), sink=.25),
    'mormontea': dict(variants=(('SM_SP_MormonTea_A', 1.0),), per_ha=16.0, cull=2200.0, scale=(.75, 1.3), sink=.2),
    'yucca':     dict(variants=(('SM_SP_Yucca_A', .7), ('SM_SP_Yucca_B', .3)), per_ha=6.0, cull=1700.0, scale=(.8, 1.2), sink=.15),
    'grama':     dict(variants=(('SM_SP_Grama_A', 1.0),), per_ha=30.0, cull=800.0, scale=(.8, 1.25), sink=.1),
}
# at most this many of each, the density scaled down as a whole if more (the cost: S47SlopePlants.h)
CAPS = {'juniper': 300000, 'creosote': 90000, 'mormontea': 40000, 'yucca': 16000, 'grama': 30000}
KINDS = [v for sp in SPECIES.values() for v, _ in sp['variants']]


def log(*a):
    print(*a, flush=True)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def read_glb(path, want_color=False):
    data = Path(path).read_bytes()
    n = struct.unpack('<I', data[12:16])[0]
    j = json.loads(data[20:20 + n])
    binary = data[20 + n + 8:]

    def acc(i, comps):
        a = j['accessors'][i]
        bv = j['bufferViews'][a['bufferView']]
        off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
        dt = {5126: np.float32, 5125: np.uint32, 5123: np.uint16}[a['componentType']]
        return np.frombuffer(binary, dt, a['count'] * comps, off).reshape(a['count'], comps) if comps > 1 else np.frombuffer(binary, dt, a['count'], off)
    prim = j['meshes'][0]['primitives'][0]
    P = acc(prim['attributes']['POSITION'], 3).astype(np.float64)
    I = acc(prim['indices'], 1).astype(np.int64).reshape(-1, 3)
    C = acc(prim['attributes']['COLOR_0'], 4).astype(np.float32) if want_color else None
    return P, I, C, hashlib.sha256(data).hexdigest()


class Grid:
    """A field over the range's map, sampled bilinearly at road-local (x, z). Row 0 is the smallest z."""
    def __init__(self, a):
        self.a = a
        self.n = a.shape[0]
        self.cell = EXTENT / (self.n - 1)

    def at(self, x, z):
        fx = np.clip((x - X0) / self.cell, 0, self.n - 1.001)
        fz = np.clip((z - Z0) / self.cell, 0, self.n - 1.001)
        j, i = np.floor(fx).astype(np.int64), np.floor(fz).astype(np.int64)
        tx, tz = fx - j, fz - i
        a = self.a
        return (a[i, j] * (1 - tx) * (1 - tz) + a[i, j + 1] * tx * (1 - tz) + a[i + 1, j] * (1 - tx) * tz + a[i + 1, j + 1] * tx * tz).astype(np.float64)


def blur(a, sigma_cells):
    """Gaussian blur by FFT (wraps; fine for noise)."""
    n0, n1 = a.shape
    f0, f1 = np.fft.fftfreq(n0)[:, None], np.fft.fftfreq(n1)[None, :]
    k = np.exp(-2 * (math.pi * sigma_cells) ** 2 * (f0 * f0 + f1 * f1))
    return np.real(np.fft.ifft2(np.fft.fft2(a) * k))


def rim_distance(x, z):
    """Metres from S47OpenLand's rim rectangle (0 inside), road-local."""
    dx = np.maximum(np.maximum(RIM[0] - x, x - RIM[1]), 0)
    dz = np.maximum(np.maximum(RIM[2] - z, z - RIM[3]), 0)
    return np.hypot(dx, dz)


def inside_rim(x, z, margin):
    return (x > RIM[0] - margin) & (x < RIM[1] + margin) & (z > RIM[2] - margin) & (z < RIM[3] + margin)


def tri_fields(P, I):
    a, b, c = P[I[:, 0]], P[I[:, 1]], P[I[:, 2]]
    n = np.cross(b - a, c - a)
    area2 = np.linalg.norm(n, axis=1)
    n = n / np.maximum(area2, 1e-12)[:, None]
    # glTF winding is counter-clockwise seen from the front; the ground faces up either way here: take the upward one
    flip = n[:, 1] < 0
    n[flip] *= -1
    return a, b, c, area2 * .5, n


def sample_points(rng, a, b, c, count):
    """count[i] uniform points on triangle i: (tri index, positions)."""
    idx = np.repeat(np.arange(len(count)), count)
    u, v = rng.random(len(idx)), rng.random(len(idx))
    over = u + v > 1
    u[over], v[over] = 1 - u[over], 1 - v[over]
    p = a[idx] + (b[idx] - a[idx]) * u[:, None] + (c[idx] - a[idx]) * v[:, None]
    return idx, p


def density(sp, deg, north, above, veg, rock, patch, drim):
    """Plants per m2 of this species at these points (before the cap). north: -1 south-facing .. 1 north-facing."""
    cliff = 1 - smooth(34, 44, deg)
    if sp == 'juniper':
        # benches and north slopes up the hills; thinner on the low fans (creosote country) and on the steep
        bench = 1 + .5 * smooth(4, 9, deg) * (1 - smooth(16, 24, deg)) * smooth(40, 120, above)
        f = (.5 + .5 * north) ** 1.3 * 1.6 + .15
        h = .25 + .75 * smooth(10, 120, above)
        s = (.45 + .55 * smooth(2, 7, deg)) * (1 - .75 * smooth(26, 38, deg))
        g = .55 + 1.1 * veg
        return sp_ha(sp) * f * h * s * g * bench * (1 - .8 * rock) * cliff * patch
    if sp == 'creosote':
        f = .35 + .65 * (.5 - .5 * north) + .1
        h = 1 - .9 * smooth(40, 220, above)
        s = 1 - smooth(16, 28, deg)
        return sp_ha(sp) * f * h * s * (.7 + .6 * veg) * (1 - rock) * cliff * (.5 + .5 * patch)
    if sp == 'mormontea':
        s = smooth(6, 16, deg) * (1 - smooth(32, 40, deg))
        return sp_ha(sp) * s * (.5 + .9 * rock) * (.6 + .4 * veg) * cliff * (.6 + .4 * patch)
    if sp == 'yucca':
        s = smooth(3, 8, deg) * (1 - smooth(26, 34, deg))
        f = .6 + .4 * (.5 - .5 * north)
        h = smooth(5, 30, above) * (1 - .6 * smooth(200, 500, above))
        return sp_ha(sp) * s * f * h * (1 - .7 * rock) * cliff * (.4 + .6 * patch)
    if sp == 'grama':
        s = 1 - smooth(14, 24, deg)
        return sp_ha(sp) * s * (1 - rock) * (.5 + .5 * (1 - veg)) * (.3 + .7 * patch)
    raise KeyError(sp)


def sp_ha(sp):
    return SPECIES[sp]['per_ha'] / 10000.0


def fade(sp, drim):
    """With distance from the rim: full near, gone at the cull distance (the camera is never nearer than drim)."""
    cull = SPECIES[sp]['cull']
    if sp == 'juniper':
        return 1 - .65 * smooth(3500, cull, drim) - .35 * smooth(cull - 600, cull, drim)
    return 1 - smooth(cull * .55, cull, drim)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--terrain', type=Path, required=True, help='terreng-2026-11-07/freeformterrain (mesh/SM_FF_Range.glb, cache/)')
    ap.add_argument('--range-glb', type=Path, default=None)
    ap.add_argument('--mesas', type=Path, required=True, help='build_mesas.py --out (SM_S47_Mesas.glb)')
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--stats', action='store_true', help='counts only, nothing written')
    args = ap.parse_args()
    rng = np.random.default_rng(SEED)
    terrain = args.terrain
    range_glb = args.range_glb or terrain / 'mesh' / 'SM_FF_Range.glb'
    log('reading', range_glb)
    RP, RI, _, range_sha = read_glb(range_glb)
    log('reading', args.mesas / 'SM_S47_Mesas.glb')
    MP, MI, MC, mesa_sha = read_glb(args.mesas / 'SM_S47_Mesas.glb', want_color=True)
    G = Grid(np.load(terrain / 'cache' / 'range_G.npy', mmap_mode='r'))
    R = Grid(np.load(terrain / 'cache' / 'range_R.npy', mmap_mode='r'))
    Mraw = np.load(terrain / 'cache' / 'range_M.npy', mmap_mode='r')
    VEG, ROCK = Grid(Mraw[:, :, 0].astype(np.float32) / 255), Grid(Mraw[:, :, 1].astype(np.float32) / 255)
    # patchiness: noise at two sizes over the map, 0..~1.4, mean about 1
    n1 = blur(rng.standard_normal((1024, 1024)), 1024 / EXTENT * 160)
    n2 = blur(rng.standard_normal((1024, 1024)), 1024 / EXTENT * 600)
    n = n1 / n1.std() * .6 + n2 / n2.std() * .4
    PATCH = Grid(np.clip(.9 + .55 * n, .05, 1.6).astype(np.float32))

    # the mesas' footprint: the highest mesa vertex in each 4 m cell, grown by a cell (a range point under it is inside a mesa)
    mcell = 4.0
    mx0, mz0 = MP[:, 0].min() - 8, MP[:, 2].min() - 8
    nmx, nmz = int((MP[:, 0].max() + 8 - mx0) / mcell) + 1, int((MP[:, 2].max() + 8 - mz0) / mcell) + 1
    top = np.full((nmz, nmx), -1e9, np.float32)
    # vertices and triangle centroids and edge midpoints (the mesh is about 4 m apart, finer in the cliffs)
    ma, mb, mc = MP[MI[:, 0]], MP[MI[:, 1]], MP[MI[:, 2]]
    for pts in (MP, (ma + mb + mc) / 3, (ma + mb) / 2, (mb + mc) / 2, (ma + mc) / 2):
        ix = ((pts[:, 0] - mx0) / mcell).astype(np.int64)
        iz = ((pts[:, 2] - mz0) / mcell).astype(np.int64)
        np.maximum.at(top, (iz, ix), pts[:, 1].astype(np.float32))
    grown = top.copy()
    for di in (-1, 0, 1):
        for dj in (-1, 0, 1):
            grown = np.maximum(grown, np.roll(np.roll(top, di, 0), dj, 1))

    def mesa_top(x, z):
        ix = np.clip(((x - mx0) / mcell).astype(np.int64), 0, nmx - 1)
        iz = np.clip(((z - mz0) / mcell).astype(np.int64), 0, nmz - 1)
        inside = (x >= mx0) & (x < mx0 + nmx * mcell) & (z >= mz0) & (z < mz0 + nmz * mcell)
        return np.where(inside, grown[iz, ix], -1e9)

    out = {sp: [] for sp in SPECIES}       # per species: arrays (x, y, z, deg) per source
    report = {'inputs': {'range_glb': str(range_glb), 'range_sha256': range_sha, 'mesas_glb': str(args.mesas / 'SM_S47_Mesas.glb'), 'mesas_sha256': mesa_sha},
              'rules': {'above_min_m': ABOVE_MIN, 'walk_above_m': WALK_ABOVE, 'rim': RIM, 'rim_margin_m': RIM_MARGIN, 'species': SPECIES, 'caps': CAPS},
              'sources': {}}

    for source, (P, I, C) in (('range', (RP, RI, None)), ('mesas', (MP, MI, MC))):
        a, b, c, area, nrm = tri_fields(P, I)
        cen = (a + b + c) / 3
        x, y, zl = cen[:, 0], cen[:, 1], cen[:, 2]
        zr = zl + MESA_Z
        deg = np.degrees(np.arccos(np.clip(nrm[:, 1], -1, 1)))
        hl = np.hypot(nrm[:, 0], nrm[:, 2])
        north = np.where(hl > 1e-3, -nrm[:, 2] / np.maximum(hl, 1e-3), 0) * smooth(2, 8, deg)
        above = y - G.at(x, zr)
        drim = rim_distance(x, zr)
        veg, rock, patch = VEG.at(x, zr), ROCK.at(x, zr), PATCH.at(x, zr)
        ok = (above > ABOVE_MIN) & (deg < 42) & (drim < max(s['cull'] for s in SPECIES.values()))
        ok &= ~inside_rim(x, zr, RIM_MARGIN) | (above > WALK_ABOVE)
        if source == 'mesas':
            col = (C[I[:, 0]] + C[I[:, 1]] + C[I[:, 2]]) / 3
            # the cliffs never; the top only on its soil patches; the talus thin; the apron where it stands over the range
            cliff = col[:, 0] > .6
            soil = col[:, 3]
            talus = col[:, 2]
            on_top = (col[:, 1] > .5) & ~cliff
            kmesa = np.where(on_top, smooth(.1, .45, soil) * 1.1, np.where(talus > .2, .45, smooth(.5, .8, soil) * .9))
            kmesa = kmesa * ~cliff
            ok &= y > R.at(x, zr) + .5
            # (the material's masks are the range's: over a mesa they mean nothing)
            veg = np.full_like(veg, .35)
            rock = np.where(talus > .2, .45, .1)
        else:
            kmesa = np.ones_like(x)
            ok &= y > mesa_top(x, zl) - .5   # not under a mesa (mesa_top in the mesh's own z; -1e9 where none)
        src_report = {'triangles': int(len(I)), 'kept_area_km2': float(area[ok].sum() / 1e6)}
        for sp in SPECIES:
            d = density(sp, deg, north, above, veg, rock, patch, drim) * fade(sp, drim) * kmesa
            # near the rim the range's flats are the plain beyond the walk (Flora's scatter stops at the rim): slopes only there,
            # so no band of new plants rings the land the player is on
            d = d * (1 - (1 - smooth(2.5, 5.0, deg)) * (1 - smooth(1200, 2500, drim)))
            d = np.where(ok, np.maximum(d, 0), 0)
            src_report[sp + '_expected'] = float((d * area).sum())
            out[sp].append((d, area, a, b, c))
        report['sources'][source] = src_report
        log(source, json.dumps(src_report))

    # the cap: one factor per species over both sources
    factors = {}
    for sp in SPECIES:
        expected = sum(float((d * ar).sum()) for d, ar, *_ in out[sp])
        factors[sp] = min(1.0, CAPS[sp] / max(expected, 1))
    report['cap_factor'] = factors
    log('cap factors', json.dumps(factors))

    recs = []
    counts = {}
    for sp in SPECIES:
        cfg = SPECIES[sp]
        pts_all = []
        for d, ar, a, b, c in out[sp]:
            lam = d * ar * factors[sp]
            k = rng.poisson(lam)
            if k.sum() == 0:
                continue
            idx, p = sample_points(rng, a, b, c, k)
            # slope at the point for the sink: the triangle's
            nrm = np.cross(b[idx] - a[idx], c[idx] - a[idx])
            nrm /= np.maximum(np.linalg.norm(nrm, axis=1), 1e-12)[:, None]
            tan = np.sqrt(np.maximum(1 - nrm[:, 1] ** 2, 0)) / np.maximum(np.abs(nrm[:, 1]), .3)
            p = p.copy()
            p[:, 1] -= cfg['sink'] * tan + .04
            pts_all.append(p)
        P = np.concatenate(pts_all) if pts_all else np.zeros((0, 3))
        # thin pairs closer than a plant's width (two junipers on one spot read as one blob anyway, but z-fight their crowns)
        if len(P):
            P = thin(P, {'juniper': 2.6, 'creosote': 1.2, 'mormontea': .9, 'yucca': 1.0, 'grama': 1.4}[sp])
        n = len(P)
        shares = np.array([s for _, s in cfg['variants']])
        var = rng.choice(len(shares), n, p=shares / shares.sum())
        lo, hi = cfg['scale']
        scale = lo + (hi - lo) * rng.random(n) ** 1.4
        yaw = rng.integers(0, 256, n)
        counts[sp] = int(n)
        for vi, (stem, _) in enumerate(cfg['variants']):
            m = var == vi
            kind = KINDS.index(stem)
            rec = np.zeros(int(m.sum()), dtype=[('x', '<f4'), ('y', '<f4'), ('z', '<f4'), ('kind', 'u1'), ('yaw', 'u1'), ('scale', 'u1'), ('spare', 'u1')])
            rec['x'], rec['y'], rec['z'] = P[m, 0], P[m, 1], P[m, 2]
            rec['kind'] = kind
            rec['yaw'] = yaw[m]
            rec['scale'] = np.clip(np.round((scale[m] - .5) / 1.5 * 255), 0, 255)
            recs.append(rec)
            counts[stem] = int(m.sum())
    allrec = np.concatenate(recs) if recs else np.zeros(0)
    report['counts'] = counts
    report['total'] = int(len(allrec))
    report['kinds'] = KINDS
    report['culls_m'] = {stem: SPECIES[sp]['cull'] for sp in SPECIES for stem, _ in SPECIES[sp]['variants']}
    report['record'] = '16 bytes: float32 x, y, z (range frame, metres), uint8 kind, uint8 yaw (/256 turns), uint8 scale ((s - .5) / 1.5 * 255), uint8 spare'
    log('counts', json.dumps(counts), 'total', len(allrec))
    by_band = {}
    for sp in SPECIES:
        stems = [KINDS.index(s) for s, _ in SPECIES[sp]['variants']]
        m = np.isin(allrec['kind'], stems)
        dr = rim_distance(allrec['x'][m].astype(np.float64), allrec['z'][m].astype(np.float64) + MESA_Z)
        by_band[sp] = {lab: int(((dr >= lo_) & (dr < hi_)).sum()) for lab, lo_, hi_ in (('0-1km', 0, 1000), ('1-3km', 1000, 3000), ('3-6km', 3000, 6000), ('6km+', 6000, 1e9))}
    report['by_distance_from_rim'] = by_band
    log('by distance', json.dumps(by_band))
    if args.stats:
        return 0
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / 'slope_plants.bin').write_bytes(allrec.tobytes())
    report['bin_sha256'] = hashlib.sha256(allrec.tobytes()).hexdigest()
    report['bin_bytes'] = int(allrec.nbytes)
    (args.out / 'slope_plants.json').write_text(json.dumps(report, indent=1) + '\n')
    preview(allrec, args.out / 'preview_slopeplants.png', R)
    log('wrote', args.out)
    return 0


def thin(P, r):
    """Drop points within r of an earlier one (grid hash on x, z)."""
    key = np.floor(P[:, [0, 2]] / r).astype(np.int64)
    order = np.lexsort((key[:, 1], key[:, 0]))
    keep = np.ones(len(P), bool)
    # one per cell, then a check against the 8 neighbours' survivors
    k = key[order]
    first = np.ones(len(k), bool)
    first[1:] = np.any(k[1:] != k[:-1], axis=1)
    keep[:] = False
    keep[order[first]] = True
    survivors = np.flatnonzero(keep)
    cells = {}
    for i in survivors:
        cells[(key[i, 0], key[i, 1])] = i
    drop = []
    for i in survivors:
        kx, kz = key[i]
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                if dx == 0 and dz == 0:
                    continue
                j = cells.get((kx + dx, kz + dz))
                if j is not None and j < i and (P[i, 0] - P[j, 0]) ** 2 + (P[i, 2] - P[j, 2]) ** 2 < r * r:
                    drop.append(i)
                    break
            else:
                continue
            break
    keep[drop] = False
    return P[keep]


def preview(rec, path, R):
    try:
        from PIL import Image
    except ImportError:
        return
    n = 2048
    hs = np.asarray(R.a[::2, ::2], np.float32)
    gz, gx = np.gradient(hs, EXTENT / (hs.shape[0] - 1))
    shade = np.clip(.55 + .45 * (-gx * .6 - gz * .6) / np.sqrt(1 + gx * gx + gz * gz), 0, 1)
    img = np.dstack([shade * 215, shade * 180, shade * 150])[:n, :n].astype(np.float32)
    colors = {'juniper': (25, 60, 20), 'creosote': (120, 130, 40), 'mormontea': (170, 190, 60), 'yucca': (40, 120, 140), 'grama': (230, 220, 150)}
    for sp, col in colors.items():
        stems = [KINDS.index(s) for s, _ in SPECIES[sp]['variants']]
        m = np.isin(rec['kind'], stems)
        j = ((rec['x'][m] - X0) / EXTENT * n).astype(int)
        i = ((rec['z'][m] + MESA_Z - Z0) / EXTENT * n).astype(int)
        ok = (i >= 0) & (i < n) & (j >= 0) & (j < n)
        img[i[ok], j[ok]] = col
    # the rim
    for xr in RIM[:2]:
        j = int((xr - X0) / EXTENT * n)
        i0, i1 = int((RIM[2] - Z0) / EXTENT * n), int((RIM[3] - Z0) / EXTENT * n)
        img[i0:i1, j] = (255, 0, 0)
    for zr in RIM[2:]:
        i = int((zr - Z0) / EXTENT * n)
        j0, j1 = int((RIM[0] - X0) / EXTENT * n), int((RIM[1] - X0) / EXTENT * n)
        img[i, j0:j1] = (255, 0, 0)
    Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).save(path)


if __name__ == '__main__':
    sys.exit(main())
