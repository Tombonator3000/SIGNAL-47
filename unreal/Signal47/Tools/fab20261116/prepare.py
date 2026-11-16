#!/usr/bin/env python3
"""Toms Fab/Megascans-nedlasting 16. november 2026: oversikt og forberedte filer for Unreal-importen. Uten Unreal og Blender.

    uv run --no-project --with numpy --with pillow --with scipy python prepare.py inventory   # tabellen (inventory.md/json)
    uv run --no-project --with numpy --with pillow --with scipy python prepare.py prepare     # 2K-teksturer, pakkede lag, FBX

Kildene er zip-filene i S47_FAB_1116_SRC (standard ~/Desktop/SIGNAL 47/FAB). De leses direkte fra zip-ene og endres aldri; bare det
spillet bruker pakkes ut, til S47_FAB_1116_OUT (standard ~/Assets/fab-20261116). Ingenting herfra går i Git (Fab-lisens).

Ut (prepared/):
  ground/   T_Fab1116_{Gravel,Crust}_{D,N}, T_Fab1116_Grit, T_Fab1116_Sand_{H,N,R}: samme pakkede format som
            freeformterrain/make_ground_textures.py (forhold til eget snitt / RATIO, høyde i A, DirectX-normal), så bakkematerialets
            graf kan brukes urørt med Megascans-skanninger i stedet for Poly Haven-lagene.
  asphalt/  T_Fab1116_AsphaltDetail (RG helling, B ruhet, A lyshet; webmaterialets SurfaceDetailTex) og hele PBR-settet til
            parkeringsasfalten (BaseColor, Normal DX, Roughness, AO).
  decals/   oljeflekker, asfaltlapp og veirusk: BaseColor, Opacity, Normal DX, Roughness.
  meshes/   FBX og 2K-kart for steiner, haug, formasjon og kaktus.
  manifest.json: alt importskriptet trenger (navn, mål, fysisk størrelse, normalkonvensjon målt per sett).
"""
import io
import json
import os
import re
import sys
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as ni

Image.MAX_IMAGE_PIXELS = None
SRC = Path(os.environ.get('S47_FAB_1116_SRC', str(Path.home() / 'Desktop/SIGNAL 47/FAB')))
OUT = Path(os.environ.get('S47_FAB_1116_OUT', str(Path.home() / 'Assets/fab-20261116')))
RATIO = 2.5          # som make_ground_textures.py
SIZE = 2048          # 2K maks for overflater

# Hva spillet bruker nå, og hvor (MEGASCANS_SAMLET.md sier formålet; dette er valget for denne runden).
USE = {
    'desert_western_ground_gravel_coarse': ('ground', 'Gravel'),
    'desert_western_ground_mud_eroded_02': ('ground', 'Crust'),
    'desert_western_ground_sand_fine_01': ('ground', 'Grit'),
    'desert_western_ground_dirt_coarse_07': ('ground', 'Sand'),
    'asphalt_road': ('asphalt', 'Asphalt'),
    'oil_stain': ('decal', 'OilStain'),
    'large_oil_stain': ('decal', 'LargeOilStain'),
    'asphalt_patch_oil': ('decal', 'AsphaltPatch'),
    'road_debris_pile': ('decal', 'RoadDebris'),
    'desert_western_cluster_rock_medium_05': ('mesh', 'ClusterRock'),
    'desert_western_pile_rock_small_01': ('mesh', 'PileRock'),
    'desert_western_mound_mud_rough_01': ('mesh', 'Mound'),
    'desert_western_formation_layered_xl_06': ('mesh', 'Formation'),
    'desert_american_plant_cactus_medium_11': ('mesh', 'Cactus'),
}
MAP_KINDS = ('BaseColor', 'Diffuse', 'Normal', 'Roughness', 'Gloss', 'AO', 'Displacement', 'Bump', 'Cavity', 'Specular', 'Opacity',
             'Metalness', 'Translucency')


def key_of(zip_name):
    """'asphalt_road_tiggcjdo_2k.zip' -> ('asphalt_road', 'tiggcjdo', '2k')."""
    stem = zip_name[:-4]
    m = re.match(r'^(.*)_([a-z0-9]{6,10})_(2k|1k|mid|low|usd)$', stem)
    if not m:
        m2 = re.match(r'^(.*)_(usd)$', stem)
        return (m2.group(1), '', 'usd') if m2 else (stem, '', '')
    return m.group(1), m.group(2), m.group(3)


def norm(s):
    return re.sub(r'[^a-z0-9]', '', s.lower())


def places():
    """MEGASCANS_SAMLET.md: (normalised name) -> (priority, group, purpose)."""
    out, group = {}, ''
    md = SRC / 'MEGASCANS_SAMLET.md'
    if not md.exists():
        return out
    for line in md.read_text().splitlines():
        if line.startswith('## '):
            group = line[3:].strip()
        m = re.match(r'^- (P\d) \[(.+?)\]\(.*?\)\s*[–-]\s*(.*)$', line)
        if m:
            out.setdefault(norm(m.group(2)), (m.group(1), group, m.group(3).strip()))
            out.setdefault(norm(m.group(2).split(':')[-1]), (m.group(1), group, m.group(3).strip()))   # 'Megaplants: Greasewood'
    return out


def place_for(table, key, title):
    for k in (norm(title or ''), norm(key)):
        if k in table:
            return table[k]
    # 'Megaplants: Greasewood' / 'shrub_greasewood_01', 'Old Wooden Trough' / 'old_wooden_trough'
    for k, v in table.items():
        if norm(key).startswith(k) or k.startswith(norm(key)) or (len(k) > 6 and k in norm(key)):
            return v
    for k, v in table.items():
        words = [w for w in key.split('_') if len(w) > 3 and not w.isdigit()]
        if words and all(w in k for w in words[-2:]):
            return v
    return ('', '', '')


def info(z):
    js = [n for n in z.namelist() if n.endswith('.json') and 'DynamicWind' not in n]
    return json.loads(z.read(js[0])) if js else {}


def inventory():
    table = places()
    rows = []
    for path in sorted(SRC.glob('*.zip')):
        key, aid, tier = key_of(path.name)
        z = zipfile.ZipFile(path)
        names = z.namelist()
        d = info(z)
        meta = {m.get('key'): m.get('value') for m in d.get('meta', [])}
        res = sorted({m.group(1) for n in names for m in [re.search(r'_(\d)K_', n)] if m})
        maps = sorted({k for n in names for k in MAP_KINDS if re.search(r'_%s\.(jpg|png|exr)$' % k, n)})
        fbx = [n for n in names if n.lower().endswith('.fbx')]
        usd = [n for n in names if n.lower().endswith('.usd')]
        kind = ('3D %s' % tier) if fbx else ('plante USD' if usd else ('dekal %s' % tier.upper() if 'decal' in ''.join(d.get('tags', [])).lower() else 'overflate %s' % tier.upper()))
        size = meta.get('scanArea') or ' x '.join(v for v in (meta.get('length'), meta.get('width'), meta.get('height')) if v) or ''
        pri, group, purpose = place_for(table, key, d.get('name'))
        rows.append(dict(zip=path.name, key=key, id=aid, name=d.get('name') or key.replace('_', ' ').title(), kind=kind,
                         resolution=('/'.join(r + 'K' for r in res) or '-'), maps=maps, fbx=len(fbx), usd=len(usd), size=size,
                         priority=pri, group=group, purpose=purpose, use=':'.join(USE.get(key, ('', ''))).strip(':'), mb=round(path.stat().st_size / 1e6, 1)))
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'inventory.json').write_text(json.dumps(rows, indent=1, ensure_ascii=False) + '\n')
    short = {'BaseColor': 'albedo', 'Normal': 'normal', 'Roughness': 'roughness', 'AO': 'AO', 'Displacement': 'disp', 'Opacity': 'opacity', 'Metalness': 'metal'}
    lines = ['# Fab/Megascans 16. november 2026: innhold', '',
             'Fra `%s`, %d zip-filer. Kart: albedo, normal, roughness, AO, disp (displacement), opacity, metal; alle har i tillegg bump/cavity/gloss/specular der ikke annet står.' % (SRC, len(rows)), '',
             '| Asset | Type | Oppløsning | Kart | Mål | Hjemme i spillet (MEGASCANS_SAMLET) | Brukt nå |', '|---|---|---|---|---|---|---|']
    for r in rows:
        lines.append('| %s | %s | %s | %s | %s | %s %s | %s |' % (r['name'], r['kind'], r['resolution'], ', '.join(short[m] for m in r['maps'] if m in short) + (' (+%d FBX)' % r['fbx'] if r['fbx'] > 1 else ''),
                                                       r['size'], r['priority'], (r['group'] + ': ' + r['purpose']).strip(': '), r['use'] or '-'))
    (OUT / 'inventory.md').write_text('\n'.join(lines) + '\n')
    print('\n'.join(lines))
    return rows


# ---------------------------------------------------------------- bilder

def load(z, name, mode='RGB', size=SIZE):
    im = Image.open(io.BytesIO(z.read(name))).convert(mode)
    if size and im.size[0] > size:
        im = im.resize((size, int(size * im.size[1] / im.size[0])), Image.LANCZOS)
    return np.asarray(im, np.float32) / 255


def member(z, kind):
    for n in z.namelist():
        if re.search(r'_%s\.(jpg|png)$' % kind, n):
            return n
    return None


def linear(c):
    return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def blur(a, sigma):
    return ni.gaussian_filter(a, sigma if a.ndim == 2 else (sigma, sigma, 0), mode='wrap')


def save(path, a):
    path.parent.mkdir(parents=True, exist_ok=True)
    a = np.clip(a, 0, 1)
    mode = 'L' if a.ndim == 2 else ('RGBA' if a.shape[2] == 4 else 'RGB')
    Image.fromarray((a * 255 + .5).astype(np.uint8), mode).save(path)
    return path.name


def green_convention(z):
    """'opengl' or 'directx', measured: the normal's slopes against the set's own bump/displacement (no guessing from the vendor)."""
    n = member(z, 'Normal')
    h = member(z, 'Bump') or member(z, 'Displacement')
    if not n or not h:
        return 'opengl', None
    nn = load(z, n, size=512)
    hh = blur(load(z, h, 'L', size=512), 1.0)
    dh_row, dh_col = np.gradient(hh)
    def corr(a, b):
        a, b = a - a.mean(), b - b.mean()
        return float((a * b).sum() / max(np.sqrt((a * a).sum() * (b * b).sum()), 1e-9))
    cr, cg = corr(nn[..., 0] - .5, dh_col), corr(nn[..., 1] - .5, dh_row)
    # n.x = -dh/dcol in both conventions; OpenGL n.y = +dh/drow, DirectX -dh/drow. A bump with the opposite sign flips both.
    gl = (cg * -cr) > 0
    return ('opengl' if gl else 'directx'), {'corr_r': round(cr, 3), 'corr_g': round(cg, 3)}


def normal_dx(z, convention):
    n = load(z, member(z, 'Normal'))
    if convention == 'opengl':
        n = n.copy()
        n[..., 1] = 1 - n[..., 1]
    return n


def scan_layer(z, convention, sigma, chroma):
    """make_ground_textures.scan_layer: colour as a ratio of mean 1 to its own blur, height in A; and the DirectX normal."""
    d = linear(load(z, member(z, 'BaseColor')))
    h = load(z, member(z, 'Displacement'), 'L')
    r = d / np.maximum(blur(d, sigma), 1e-3)
    grey = (r @ np.array([.3, .5, .2], np.float32))[..., None]
    r = grey + (r - grey) * chroma
    r = np.maximum(r, .22)
    r = r / r.reshape(-1, 3).mean(0)
    return np.dstack([r / RATIO, np.clip(.5 + (h - np.median(h)), 0, 1)]), normal_dx(z, convention), np.percentile(r, [1, 50, 99]).round(3).tolist()


def grit(z, convention):
    d = linear(load(z, member(z, 'BaseColor')))
    h = load(z, member(z, 'Displacement'), 'L')
    n = normal_dx(z, convention)
    lum = d @ np.array([.2126, .7152, .0722], np.float32)
    r = lum / np.maximum(blur(lum, 100), 1e-3)
    r = r / r.mean()
    return np.dstack([n[..., 0], n[..., 1], r / RATIO, np.clip(.5 + (h - np.median(h)), 0, 1)])


def asphalt_detail(z, convention):
    """The web material's SurfaceDetailTex (import_web.py SURFACE_NORMAL): RG = .5 + .25 * world slope (dh/du, dh/dv with v down the
    rows), B = .5 + the roughness about its mean, A = the colour's brightness as a ratio / 2. Strength 2 gives the scan's own slope."""
    n = normal_dx(z, convention) * 2 - 1                    # DirectX: y down the rows
    nz = np.maximum(n[..., 2], .2)
    sx, sy = -n[..., 0] / nz, -n[..., 1] / nz               # dh/dcol, dh/drow (DirectX n.y = -dh/drow)
    rough = load(z, member(z, 'Roughness'), 'L')
    lum = linear(load(z, member(z, 'BaseColor'))) @ np.array([.2126, .7152, .0722], np.float32)
    ratio = lum / max(float(lum.mean()), 1e-4)
    # B: the roughness about its mean, its 99th percentile at 0 and 1 (the scan's own spread is +-0.035; S47Fab1116 scales it back)
    dev = rough - rough.mean()
    spread = max(float(np.percentile(np.abs(dev), 99)), 1e-3)
    print('asphalt roughness spread', round(spread, 4))
    return np.dstack([.5 + .25 * np.clip(sx, -2, 2), .5 + .25 * np.clip(sy, -2, 2), .5 + .5 * dev / spread, ratio / 2])


def prepare():
    rows = {r['key']: r for r in inventory()}
    prepared = OUT / 'prepared'
    manifest = {'source': str(SRC), 'dest': '/Game/Licensed/Fab20261116', 'ratio': RATIO, 'ground': {}, 'asphalt': {}, 'decals': [], 'meshes': []}
    for key, (kind, role) in USE.items():
        row = rows.get(key)
        if not row:
            print('MANGLER', key)
            continue
        z = zipfile.ZipFile(SRC / row['zip'])
        d = info(z)
        size_m = [float(v) for v in re.findall(r'[\d.]+', row['size'])] if row['size'] else []
        convention, measured = green_convention(z)
        entry = {'key': key, 'zip': row['zip'], 'name': row['name'], 'role': role, 'green': convention, 'green_measured': measured, 'size_m': size_m}
        print(key, role, convention, measured)
        if kind == 'ground':
            out = prepared / 'ground'
            if role in ('Gravel', 'Crust'):
                dd, nn, pct = scan_layer(z, convention, 400 if role == 'Gravel' else 200, .9 if role == 'Gravel' else .5)
                entry['files'] = {'D': save(out / ('T_Fab1116_%s_D.png' % role), dd), 'N': save(out / ('T_Fab1116_%s_N.png' % role), nn)}
                entry['ratio_p1_p50_p99'] = pct
            elif role == 'Grit':
                entry['files'] = {'Grit': save(out / 'T_Fab1116_Grit.png', grit(z, convention))}
            else:   # Sand: the base layer's height, roughness and normal; its colour stays the old one (one mean colour for every layer)
                h = load(z, member(z, 'Displacement'), 'L')
                entry['files'] = {'H': save(out / 'T_Fab1116_Sand_H.png', h), 'R': save(out / 'T_Fab1116_Sand_R.png', load(z, member(z, 'Roughness'), 'L')),
                                  'N': save(out / 'T_Fab1116_Sand_N.png', normal_dx(z, convention))}
            entry['span_m'] = size_m[0] if size_m else 2.0
            manifest['ground'][role] = entry
        elif kind == 'asphalt':
            out = prepared / 'asphalt'
            entry['files'] = {'Detail': save(out / 'T_Fab1116_AsphaltDetail.png', asphalt_detail(z, convention)),
                              'BaseColor': save(out / 'T_Fab1116_Asphalt_BaseColor.png', load(z, member(z, 'BaseColor'))),
                              'Normal': save(out / 'T_Fab1116_Asphalt_Normal.png', normal_dx(z, convention)),
                              'Roughness': save(out / 'T_Fab1116_Asphalt_Roughness.png', load(z, member(z, 'Roughness'), 'L')),
                              'AO': save(out / 'T_Fab1116_Asphalt_AO.png', load(z, member(z, 'AO'), 'L'))}
            entry['span_m'] = size_m[0] if size_m else 2.0
            manifest['asphalt'] = entry
        elif kind == 'decal':
            out = prepared / 'decals'
            files = {'BaseColor': save(out / ('T_Fab1116_%s_BaseColor.png' % role), load(z, member(z, 'BaseColor'))),
                     'Opacity': save(out / ('T_Fab1116_%s_Opacity.png' % role), load(z, member(z, 'Opacity'), 'L'))}
            if member(z, 'Normal'):
                files['Normal'] = save(out / ('T_Fab1116_%s_Normal.png' % role), normal_dx(z, convention))
            if member(z, 'Roughness'):
                files['Roughness'] = save(out / ('T_Fab1116_%s_Roughness.png' % role), load(z, member(z, 'Roughness'), 'L'))
            entry['files'] = files
            manifest['decals'].append(entry)
        else:
            out = prepared / 'meshes' / role
            out.mkdir(parents=True, exist_ok=True)
            fbx = [n for n in z.namelist() if n.lower().endswith('.fbx')][0]
            (out / ('SM_Fab1116_%s.fbx' % role)).write_bytes(z.read(fbx))
            files = {'base_color': save(out / 'base_color.png', load(z, member(z, 'BaseColor'))),
                     'normal': save(out / 'normal.png', normal_dx(z, convention)),
                     'roughness': save(out / 'roughness.png', load(z, member(z, 'Roughness'), 'L'))}
            if member(z, 'Opacity'):
                files['opacity'] = save(out / 'opacity.png', load(z, member(z, 'Opacity'), 'L'))
            entry.update(fbx='meshes/%s/SM_Fab1116_%s.fbx' % (role, role), files={k: 'meshes/%s/%s' % (role, v) for k, v in files.items()})
            manifest['meshes'].append(entry)
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=1, ensure_ascii=False) + '\n')
    print('manifest', OUT / 'manifest.json')


if __name__ == '__main__':
    what = sys.argv[1] if len(sys.argv) > 1 else 'inventory'
    inventory() if what == 'inventory' else prepare()
