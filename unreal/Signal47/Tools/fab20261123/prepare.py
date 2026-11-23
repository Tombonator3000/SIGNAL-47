#!/usr/bin/env python3
"""Tom's Fab/Megascans download of 23 November 2026, the A list of USE_PLAN.md: the prepared files and manifest.json for the Unreal
import (import_assets.py). Without Unreal and without Blender.

    uv run --no-project --with numpy --with pillow --with scipy python -I prepare.py          # unzip, prepare, measure, manifest

Sources: the zips in S47_FAB_1123_SRC (default ~/Desktop/SIGNAL 47/FAB), only read. Out: S47_FAB_1123_OUT (default
~/Assets/fab-20261123), outside Git (Fab licence):
  raw/<zip>/      each zip of the A list unpacked whole, in a folder of its own (nothing else is written there)
  prepared/surfaces/  T_Fab1123_<Role>_{BaseColor,Normal,ORH}.png: 2K, colour as scanned (sRGB), the normal made DirectX from the
                  convention measured against the set's own bump (fab20261116's green_convention), ORH = AO, roughness, height in R, G, B
  prepared/meshes/<Role>/  SM_Fab1123_<Role>.fbx as it came, and its 2K maps (base colour, DirectX normal, roughness, metalness)
  manifest.json   names, Megascans' own sizes, the FBX measured (fbxread.py: bounds with Z up, the open side of a scanned shell, which side
                  of a sign is printed) and what that gives in Unreal's axes through the import recipe (fieldintegration/import_recipe.py)
The functions that read and write the maps are fab20261116/prepare.py's own, loaded from its file and not changed.
"""
import importlib.util
import json
import math
import os
import re
import sys
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(name):
    """A sibling tool folder; a sparse worktree may lack it, then the main copy's (S47_TOOLS overrides; the folders are the same in both)."""
    for root in (os.environ.get('S47_TOOLS'), HERE.parent, Path.home() / 'SIGNAL-47/unreal/Signal47/Tools'):
        if root and (Path(root) / name).is_dir():
            return Path(root) / name
    raise FileNotFoundError('no Tools/%s beside %s or in ~/SIGNAL-47' % (name, HERE))


P = _load('fab1116_prepare', tool('fab20261116') / 'prepare.py')   # key_of, info, load, member, save, normal_dx, green_convention
FBX = _load('fab1123_fbxread', HERE / 'fbxread.py')

SRC = Path(os.environ.get('S47_FAB_1123_SRC', str(Path.home() / 'Desktop/SIGNAL 47/FAB')))
OUT = Path(os.environ.get('S47_FAB_1123_OUT', str(Path.home() / 'Assets/fab-20261123')))
DEST = '/Game/Licensed/Fab20261123'

# USE_PLAN.md, list A (23 November): what, and the role it plays in the game.
USE = {
    'dry_cracked_mud': ('surface', 'CrackedMud'),                      # the playa east of the Baca lease (land:playa)
    'desert_western_ground_mud_coarse_02': ('surface', 'MudCoarse'),   # the mud round the stock tank and the trough (ff:mud)
    'gravel_dirt_road': ('surface', 'GravelRoad'),                     # Caliche's gravel lots (M_Lived_LotGravel)
    'desert_western_cliff_layered_xl_02': ('mesh', 'CliffXL02'),        # the range's foot (S47TerrainOwned)
    'desert_western_cliff_layered_xl_06': ('mesh', 'CliffXL06'),
    'desert_western_cliff_layered_xl_14': ('mesh', 'CliffXL14'),
    'desert_american_plant_cactus_medium_11': ('mesh', 'Cactus11'),     # round RouteNature's outcrops (the 16 Nov mesh never came in)
    'desert_american_plant_branch_cactus_large_01': ('mesh', 'BranchCactus'),
    'industrial_construction_sign_keepout_metal_damaged_01': ('mesh', 'SignKeepOut'),          # SARO's walk gate
    'industrial_construction_sign_highvoltage_metal_scratched_01': ('mesh', 'SignHighVoltage'),  # the substation's fence
}
KINDS = {'CliffXL02': 'cliff', 'CliffXL06': 'cliff', 'CliffXL14': 'cliff', 'Cactus11': 'plant', 'BranchCactus': 'plant',
         'SignKeepOut': 'sign', 'SignHighVoltage': 'sign'}


def zip_for(key):
    """The zip of a key: never a browser's '(1)' copy (INVENTORY.md: exact duplicates)."""
    best = None
    for path in sorted(SRC.glob('*.zip')):
        if '(' in path.name:
            continue
        k, _, tier = P.key_of(path.name)
        if k == key and (best is None or tier in ('2k', 'mid')):
            best = path
    return best


def unpack(zpath):
    """The whole zip into raw/<its name>/, a folder of its own; names with a path in them are refused."""
    dest = OUT / 'raw' / zpath.stem
    dest.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zpath) as z:
        for info in z.infolist():
            name = info.filename
            if '/' in name or '\\' in name or name.startswith('.') or '..' in name:
                raise RuntimeError('refused member %r in %s' % (name, zpath.name))
            target = dest / name
            if target.exists() and target.stat().st_size == info.file_size:
                continue
            target.write_bytes(z.read(name))
    return dest


def meta_of(d):
    return {m.get('key'): m.get('value') for m in d.get('meta', [])}


def metres(v):
    m = re.findall(r'[\d.]+', str(v or ''))
    return float(m[0]) if m else None


def orh(z):
    """AO, roughness and height in R, G, B (the height stretched over its own 1st to 99th percentile, its middle at .5)."""
    ao = P.load(z, P.member(z, 'AO'), 'L') if P.member(z, 'AO') else None
    rough = P.load(z, P.member(z, 'Roughness'), 'L')
    hname = P.member(z, 'Displacement') or P.member(z, 'Bump')
    h = P.load(z, hname, 'L') if hname else np.full_like(rough, .5)
    lo, hi = np.percentile(h, [1, 99])
    h = np.clip((h - lo) / max(hi - lo, 1e-3), 0, 1)
    if ao is None:
        ao = np.ones_like(rough)
    return np.dstack([ao, rough, h])


def to_ue(v):
    """fieldintegration/import_recipe.py's import_mesh (yaw 90 baked): the FBX's Z-up axes (fbxread) to Unreal's, (x, y, z) -> (x, -y, z)."""
    return [v[0], -v[1], v[2]]


def axis_name(v):
    k = max(range(3), key=lambda i: abs(v[i]))
    return ('+' if v[k] >= 0 else '-') + 'XYZ'[k]


def open_side(faces):
    """A scanned shell's opening: the faces' area-weighted normals of a closed surface sum to nothing, so what they sum to is the
    missing cap's area turned the other way. Its outward normal (Z-up FBX axes) and that area in square metres."""
    s = [0., 0., 0.]
    total = 0.
    for n, a, _, _ in faces:
        for k in range(3):
            s[k] += n[k] * a
        total += a
    mag = math.sqrt(sum(c * c for c in s))
    if mag <= 1e-9:
        return [0., 0., 0.], 0., total
    return [-c / mag for c in s], mag, total


def printed_side(z, faces, uvpolys, size):
    """Which of a flat sign's two faces carries the print: the base colour's local contrast (gradient of its luminance) inside the UV
    triangles of the faces looking each way along the plate's thin axis (its smallest extent; the edges are left out). Returns (front
    axis in the FBX's Z-up frame, scores)."""
    thin = 'XYZ'[min(range(3), key=lambda k: size[k])]
    base = P.load(z, P.member(z, 'BaseColor'), size=512)
    lum = base @ np.array([.2126, .7152, .0722], np.float32)
    gy, gx = np.gradient(lum)
    energy = np.hypot(gx, gy)
    h, w = lum.shape
    sums = {}
    for (n, a, _, _), poly in zip(faces, uvpolys):
        ax = axis_name(n)
        if abs(n['XYZ'.index(ax[1])]) < .9 or ax[1] != thin:
            continue
        sums.setdefault(ax, []).append(poly)
    score = {}
    for ax, polys in sums.items():
        mask = Image.new('L', (w, h), 0)
        d = ImageDraw.Draw(mask)
        for poly in polys:
            d.polygon([(u * w, (1 - v) * h) for u, v in poly], fill=255)
        m = np.asarray(mask) > 0
        score[ax] = {'pixels': int(m.sum()), 'contrast': float(energy[m].mean()) if m.any() else 0.}
    usable = {k: v for k, v in score.items() if v['pixels'] > 200}
    if not usable:
        return None, score
    best = max(usable, key=lambda k: usable[k]['contrast'])
    return best, score


def keep_out_only(maps):
    """The KEEP OUT sign as scanned reads DANGER / EXPLOSIVES / KEEP OUT. SARO's walk gate into the array holds no explosives, so the
    middle line goes (USE_PLAN.md: what a scan says that the game does not mean is painted over). The print's rows are found on the base
    colour (dark ink over more than 1 % of a row); the texture holds the plate's printed face above and its bare back below, two UV
    islands with a seam between them (found on the normal map: its rows bend sharply there). From under the DANGER panel to under KEEP
    OUT every map takes plain plate from the back's island, with KEEP OUT moved up into the middle of that span, its margins and the
    span's ends blended over a few rows. The same rows go in every map (colour, normal, roughness, metalness), so the print's relief goes
    with it. Nothing is done if the rows are not the three lines expected; the second value says what was done."""
    base = maps['base_color']
    h = base.shape[0]
    dark = (base @ np.array([.2126, .7152, .0722], np.float32)) < .3
    share = dark.mean(1)
    bands, start = [], None
    for y, v in enumerate(share):
        if v > .01 and start is None:
            start = y
        elif v <= .01 and start is not None:
            bands.append((start, y))
            start = None
    cols = np.where(dark.mean(0) > .005)[0]
    if len(bands) != 3 or not (bands[0][1] - bands[0][0] > 2 * (bands[1][1] - bands[1][0])) or bands[2][1] > h * .6 or len(cols) < 10:
        return maps, {'done': False, 'bands': bands, 'why': 'not the three lines DANGER, EXPLOSIVES, KEEP OUT'}
    # the seam between the printed island and the back's: rows under the print where the normal bends sharply across the print's width
    nrm = maps['normal']
    bend = np.abs(nrm[:, cols[0]:cols[-1] + 1, :2] - .5).mean((1, 2))
    calm = float(np.median(bend[bands[2][1]:bands[2][1] + h // 40]))
    seam = [y for y in range(bands[2][1], h) if bend[y] > max(.04, 4 * calm)]
    if not seam:
        return maps, {'done': False, 'bands': bands, 'why': 'no seam to the back island found'}
    back = next((y for y in range(seam[0], h) if bend[y] < max(.02, 2 * calm)), None)
    pad = max(4, h // 100)
    top, bottom = bands[0][1] + pad, bands[2][1] + 2 * pad              # from under the DANGER panel to under KEEP OUT
    keep0, keep1 = bands[2][0] - pad, bands[2][1] + pad                  # KEEP OUT with a margin of plate
    feather = 2 * pad
    if back is None or back + 2 * pad + (bottom - top) + feather >= h or bottom + feather >= seam[0]:
        return maps, {'done': False, 'bands': bands, 'why': 'no plain plate on the back island'}
    clean = back + 2 * pad - top                                         # a row of the span takes row y + clean
    new0 = (top + bottom) // 2 - (keep1 - keep0) // 2
    plate = np.arange(h)
    span = np.zeros(h)                                                   # how much of the plain plate a row takes (else as it was)
    for y in range(top - feather, bottom + feather):
        plate[y] = y + clean
        span[y] = 1. if top <= y < bottom else (y - (top - feather)) / feather if y < top else 1 - (y - bottom) / feather
    line = np.arange(h)
    over = np.zeros(h)                                                   # how much of the moved KEEP OUT line a row takes
    for k in range(keep1 - keep0):
        y = new0 + k
        line[y] = keep0 + k
        over[y] = min(1., k / pad, (keep1 - keep0 - 1 - k) / pad)
    out = {}
    for name, a in maps.items():
        if a.shape[0] != h:
            out[name] = a
            continue
        shape = (-1,) + (1,) * (a.ndim - 1)
        s, o = span.reshape(shape), over.reshape(shape)
        mixed = a * (1 - s) + a[np.clip(plate, 0, h - 1)] * s
        out[name] = mixed * (1 - o) + a[np.clip(line, 0, h - 1)] * o
    return out, {'done': True, 'bands': bands, 'seam_rows': [seam[0], back], 'rows_replaced': [top, bottom],
                 'keep_out_now_at': [int(new0), int(new0 + keep1 - keep0)], 'reads': 'DANGER / KEEP OUT'}


def measure_mesh(fbx_path, z, kind):
    m = FBX.measure(str(fbx_path))
    faces = m.pop('faces')
    polys = m.pop('uv_polys', None)
    out = {'fbx_min_m': m['min_m'], 'fbx_max_m': m['max_m'], 'fbx_size_m': m['size_m'], 'fbx_axes': m['axes'], 'fbx_unit_cm': m['unit_cm'],
           'fbx_area_by_facing_m2': {k: round(v, 4) for k, v in m['area_by_facing_m2'].items()}, 'faces': len(faces)}
    lo, hi = to_ue(m['min_m']), to_ue(m['max_m'])
    out['ue_min_cm'] = [round(min(a, b) * 100, 2) for a, b in zip(lo, hi)]
    out['ue_max_cm'] = [round(max(a, b) * 100, 2) for a, b in zip(lo, hi)]
    out['ue_size_cm'] = [round(v * 100, 2) for v in m['size_m']]
    if kind == 'cliff':
        n, area, total = open_side(faces)
        out['open_fbx'] = [round(c, 4) for c in n]
        out['open_ue'] = [round(c, 4) for c in to_ue(n)]
        out['open_area_m2'] = round(area, 2)
        out['surface_m2'] = round(total, 1)
    if kind == 'sign' and polys:
        front, score = printed_side(z, faces, polys, m['size_m'])
        out['print_score'] = score
        if front:
            v = [0., 0., 0.]
            v['XYZ'.index(front[1])] = 1. if front[0] == '+' else -1.
            out['front_fbx'] = front
            out['front_ue'] = axis_name(to_ue(v))
    return out


def prepare():
    prepared = OUT / 'prepared'
    manifest = {'source': str(SRC), 'out': str(OUT), 'dest': DEST, 'owner': 'S47Fab1123_v1',
                'ue_axes_from_fbx': '(x, y, z) -> (x, -y, z): import_recipe.import_mesh, yaw 90 baked; checked again after the import',
                'surfaces': {}, 'meshes': []}
    missing = []
    for key, (kind, role) in USE.items():
        zpath = zip_for(key)
        if not zpath:
            print('MANGLER', key)
            missing.append(key)
            continue
        raw = unpack(zpath)
        z = zipfile.ZipFile(zpath)
        d = P.info(z)
        meta = meta_of(d)
        convention, measured = P.green_convention(z)
        entry = {'key': key, 'zip': zpath.name, 'raw': str(raw), 'name': d.get('name') or key.replace('_', ' ').title(), 'role': role,
                 'green': convention, 'green_measured': measured}
        print(key, role, convention, measured)
        if kind == 'surface':
            out = prepared / 'surfaces'
            span = metres(meta.get('scanArea')) or 2.0
            entry.update(span_m=span, height_m=metres(meta.get('height')),
                         files={'BaseColor': P.save(out / ('T_Fab1123_%s_BaseColor.png' % role), P.load(z, P.member(z, 'BaseColor'))),
                                'Normal': P.save(out / ('T_Fab1123_%s_Normal.png' % role), P.normal_dx(z, convention)),
                                'ORH': P.save(out / ('T_Fab1123_%s_ORH.png' % role), orh(z))})
            manifest['surfaces'][role] = entry
        else:
            out = prepared / 'meshes' / role
            out.mkdir(parents=True, exist_ok=True)
            fbx = [n for n in z.namelist() if n.lower().endswith('.fbx')][0]
            fbx_path = out / ('SM_Fab1123_%s.fbx' % role)
            fbx_path.write_bytes(z.read(fbx))
            maps = {'base_color': P.load(z, P.member(z, 'BaseColor')), 'normal': P.normal_dx(z, convention),
                    'roughness': P.load(z, P.member(z, 'Roughness'), 'L')}
            if P.member(z, 'Metalness'):
                maps['metallic'] = P.load(z, P.member(z, 'Metalness'), 'L')
            if P.member(z, 'Opacity'):
                maps['opacity'] = P.load(z, P.member(z, 'Opacity'), 'L')
            if role == 'SignKeepOut':
                maps, entry['print_edit'] = keep_out_only(maps)
            files = {k: P.save(out / (k + '.png'), v) for k, v in maps.items()}
            size_m = [v for v in (metres(meta.get('length')), metres(meta.get('width')), metres(meta.get('height'))) if v is not None]
            entry.update(kind=KINDS[role], size_m=size_m, fbx='meshes/%s/SM_Fab1123_%s.fbx' % (role, role),
                         files={k: 'meshes/%s/%s' % (role, v) for k, v in files.items()}, nanite=KINDS[role] == 'cliff')
            entry.update(measure_mesh(fbx_path, z, KINDS[role]))
            manifest['meshes'].append(entry)
    manifest['missing'] = missing
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=1, ensure_ascii=False) + '\n')
    lines = ['| Rolle | Type | Megascans l x b x h (m) | FBX med Z opp (m) | Merknad |', '|---|---|---|---|---|']
    for r in manifest['surfaces'].values():
        lines.append('| %s | flate | %s m flis | - | grønn %s |' % (r['role'], r['span_m'], r['green']))
    for r in manifest['meshes']:
        note = (('åpen side %s' % axis_name(r['open_ue'])) if r['open_area_m2'] >= 1 else 'lukket skall') if 'open_ue' in r else ('trykt side %s' % r.get('front_ue', '?')) if r['kind'] == 'sign' else ''
        lines.append('| %s | %s | %s | %s | %s |' % (r['role'], r['kind'], ' x '.join('%.2f' % v for v in r['size_m']),
                                                  ' x '.join('%.2f' % v for v in r['fbx_size_m']), note))
    (OUT / 'inventory.md').write_text('# Fab 23. november: A-lista forberedt\n\n' + '\n'.join(lines) + '\n')
    print('\n'.join(lines))
    print('manifest', OUT / 'manifest.json')
    return manifest


if __name__ == '__main__':
    prepare()
