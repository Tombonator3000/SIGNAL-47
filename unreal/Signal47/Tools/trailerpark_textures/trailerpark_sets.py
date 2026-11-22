"""TRAILERPARK-TEXTURES-20261122: the one table of Codex's trailer park material sets and the consistency check. Plain Python 3.

Shared by import_textures.py (Unreal editor Python) and by the check below, which needs no engine:

    python3 trailerpark_sets.py [--src <Docs/Design/World/TrailerPark>] [--no-sha]

It prints one PASS or FAIL line per check and exits 1 on any FAIL. It holds the set list, the metres per tile and every asset path
against Codex's texture_manifest.json and README (the source files, their hashes, the tile table), against the game's copy of the
table (S47TownSites.cpp TrailerTexSets, the ETrailerTex order in S47TownSites.h, the instance path and the UV rows Wear sets) and
against the cook list (Config/DefaultGame.ini). import_textures.py runs the same check first and imports nothing when it fails.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]                       # unreal/Signal47/Tools/trailerpark_textures -> the repository root
DEST = '/Game/TrailerPark'
TEX_DEST = DEST + '/Textures'
MAT_DEST = DEST + '/Materials'

# name, metres one tile covers across U and V (Codex's README "Meter per flis"); in S47TownSites' ETrailerTex order after None
SETS = [
    ('Siding', 1.2, 1.2),
    ('Trim', 1.0, 1.0),
    ('Door', 1.0, 1.0),
    ('Skirting', 1.12, 1.12),
    ('Roof', 2.4, 2.4),
    ('TankSteel', 2.5132741228718345, 2.5),   # 8 tiles round a 6.4 m tank (0.8 pi), 2 up its 5 m
    ('TowerSteel', 1.6, 1.6),
    ('Concrete', 1.25, 1.25),
    ('Caliche', 3.0, 3.0),
]
# d177: the web's lit master has no AO input, so bake_ao.py multiplies AO into each BaseColor before import; AO and Height
# (unused) are not imported.
MAPS = ('BaseColor', 'Normal', 'Roughness')
# Siding has one BaseColor per paint (six files, the same Normal, Roughness, AO and Height); MI_TP_Siding wears the first palette's body
SIDING_COLOURS = ('Brown', 'Cream', 'Green', 'Turquoise', 'White', 'Yellow')
SIDING_DEFAULT = 'Cream'
DECAL_FILE = 'Textures/Decals/Decals_BaseColor.png'
DECAL_ASSET = TEX_DEST + '/Decals/T_Decals_BaseColor'

# Import settings per map (Codex's README): names of unreal enum members, so this module loads without the engine.
# Roughness and AO are linear grey but compressed as TC_DEFAULT (BC1, the grey in all three channels), not Grayscale: the master
# samples them as Linear Color and reads G (roughness) and R (AO); a G8 or BC4 texture would read 0 in G there.
MAP_SETTINGS = {
    'BaseColor': {'srgb': True, 'compression': 'TC_DEFAULT', 'lod_group': 'TEXTUREGROUP_WORLD', 'address': 'TA_WRAP'},
    'Normal': {'srgb': False, 'compression': 'TC_NORMALMAP', 'lod_group': 'TEXTUREGROUP_WORLD_NORMAL_MAP', 'address': 'TA_WRAP', 'flip_green_channel': False},
    'Roughness': {'srgb': False, 'compression': 'TC_DEFAULT', 'lod_group': 'TEXTUREGROUP_WORLD', 'address': 'TA_WRAP'},
    'AO': {'srgb': False, 'compression': 'TC_DEFAULT', 'lod_group': 'TEXTUREGROUP_WORLD', 'address': 'TA_WRAP'},
    # 16-bit linear source kept (Grayscale keeps G16 for a 16-bit source); not used by any material in pass 1
    'Height': {'srgb': False, 'compression': 'TC_GRAYSCALE', 'lod_group': 'TEXTUREGROUP_WORLD', 'address': 'TA_WRAP'},
}
# The decal sheet: straight alpha kept (compression_no_alpha off), clamped, sRGB (README, "Bruk alfa på hvert merke"). No material in pass 1.
DECAL_SETTINGS = {'srgb': True, 'compression': 'TC_DEFAULT', 'lod_group': 'TEXTUREGROUP_WORLD', 'address': 'TA_CLAMP', 'compression_no_alpha': False}

# The master every instance is made from: the web's lit opaque material, the one the trailer park's boxes already wear (S47TownSites
# LitPath). Its maps each take their own UV rows (u' = R0 . (u, v, 1), v' = R1 . (u, v, 1)), so a part's tiling is per axis.
MASTER = '/Game/Web/Base/M_Web_Lit_Opaque'
MASTER_PARAMS = {
    'texture': ['Map', 'NormalMap', 'RoughnessMap'],
    'scalar': ['UseMap', 'MapIsLinear', 'UseRoughnessMap', 'Roughness', 'Metallic'],
    'vector': ['Color', 'MapU', 'MapV', 'NormalU', 'NormalV', 'RoughU', 'RoughV'],
    'switch': [],
}
UV_ROWS = (('MapU', 'MapV'), ('NormalU', 'NormalV'), ('RoughU', 'RoughV'))   # the game sets these per tiling (Wear)
INSTANCE_SCALARS = {'UseMap': 1.0, 'MapIsLinear': 0.0, 'UseRoughnessMap': 1.0, 'Roughness': 1.0, 'Metallic': 0.0}
INSTANCE_VECTORS = dict({'Color': (1.0, 1.0, 1.0, 1.0)},
                        **{u: (1.0, 0.0, 0.0, 0.0) for u, _ in UV_ROWS}, **{v: (0.0, 1.0, 0.0, 0.0) for _, v in UV_ROWS})
INSTANCE_SWITCHES = {}


def set_names():
    return [s[0] for s in SETS]


def texture_asset(set_name, map_name, variant=None):
    return '%s/%s/T_%s_%s%s' % (TEX_DEST, set_name, set_name, map_name, '_' + variant if variant else '')


def texture_file(set_name, map_name, variant=None):
    return 'Textures/%s/%s_%s%s.png' % (set_name, set_name, map_name, '_' + variant if variant else '')


def instance_asset(set_name, variant=None):
    return '%s/MI_TP_%s%s' % (MAT_DEST, set_name, '_' + variant if variant else '')


def texture_rows(skip_height=False, only=None):
    """Every texture to import: set, map, variant, source file (relative to --src), asset path, settings."""
    rows = []
    for name, _, _ in SETS:
        if only and name not in only:
            continue
        for m in MAPS:
            if skip_height and m == 'Height':
                continue
            for variant in (SIDING_COLOURS if (name, m) == ('Siding', 'BaseColor') else (None,)):
                rows.append({'set': name, 'map': m, 'variant': variant, 'file': texture_file(name, m, variant),
                             'asset': texture_asset(name, m, variant), 'settings': MAP_SETTINGS[m]})
    if not only or 'Decals' in only:
        rows.append({'set': 'Decals', 'map': 'BaseColor', 'variant': None, 'file': DECAL_FILE, 'asset': DECAL_ASSET, 'settings': DECAL_SETTINGS})
    return rows


def instance_rows(only=None):
    """Every material instance: MI_TP_<Set> (Siding: the Cream body), and MI_TP_Siding_<Colour> for each Siding paint."""
    rows = []
    for name, tile_u, tile_v in SETS:
        if only and name not in only:
            continue
        for variant, colour in ([(None, SIDING_DEFAULT)] + [(c, c) for c in SIDING_COLOURS] if name == 'Siding' else [(None, None)]):
            rows.append({'set': name, 'variant': variant, 'asset': instance_asset(name, variant), 'tile_m': [tile_u, tile_v],
                         'textures': {'Map': texture_asset(name, 'BaseColor', colour), 'NormalMap': texture_asset(name, 'Normal'),
                                      'RoughnessMap': texture_asset(name, 'Roughness')}})
    return rows


def default_src():
    return REPO / 'Docs/Design/World/TrailerPark'


def _num(text):
    return float(text.replace(',', '.'))


def _sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def check(src, repo=REPO, sha=True):
    """[(name, ok, detail)]: the table against Codex's delivery, the game's code and the cook list."""
    out = []

    def add(name, ok, detail=None):
        out.append((name, bool(ok), detail))

    src = Path(src)
    names = set_names()
    # -- the table itself
    add('nine sets, named apart', len(SETS) == 9 and len(set(names)) == 9, names)
    add('tiles .5 to 5 m', all(.5 <= u <= 5 and .5 <= v <= 5 for _, u, v in SETS), [(n, u, v) for n, u, v in SETS])
    tank = dict((n, (u, v)) for n, u, v in SETS)['TankSteel']
    add('TankSteel: 8 tiles round the 6.4 m tank, 2 up its 5 m', abs(3.141592653589793 * 6.4 / tank[0] - 8) < 1e-9 and abs(5 / tank[1] - 2) < 1e-9, tank)
    textures, instances = texture_rows(), instance_rows()
    assets = [r['asset'] for r in textures] + [r['asset'] for r in instances]
    add('every asset under ' + DEST + ', none twice', all(a.startswith(DEST + '/') for a in assets) and len(set(assets)) == len(assets), len(assets))
    add('texture names T_<Set>_<Map> in Textures/<Set>', all(re.fullmatch(re.escape(TEX_DEST) + r'/(\w+)/T_\1_(BaseColor|Normal|Roughness|AO|Height)(_[A-Z][a-z]+)?', r['asset'])
                                                             for r in textures), None)
    add('instance names MI_TP_<Set> in Materials', all(re.fullmatch(re.escape(MAT_DEST) + r'/MI_TP_' + r['set'] + r'(_[A-Z][a-z]+)?', r['asset']) for r in instances), None)
    planned = {r['asset'] for r in textures}
    add('each instance wears planned textures', all(t in planned for r in instances for t in r['textures'].values()), None)
    add('instance values cover the master parameters they set', set(INSTANCE_SCALARS) <= set(MASTER_PARAMS['scalar'])
        and set(INSTANCE_VECTORS) <= set(MASTER_PARAMS['vector']) and set(INSTANCE_SWITCHES) <= set(MASTER_PARAMS['switch']), None)
    # -- Codex's manifest: the same sets in the same order, the same tiles, the same files (present, and their hashes)
    manifest_path = src / 'texture_manifest.json'
    if not manifest_path.is_file():
        add('manifest ' + str(manifest_path), False, 'missing')
    else:
        man = json.loads(manifest_path.read_text(encoding='utf-8'))
        rows = man.get('textures', [])
        add('manifest: the same sets in the same order', [r.get('material') for r in rows] == names, [r.get('material') for r in rows])
        bad = [(r.get('material'), r.get('coverage_m')) for r in rows if r.get('material') in names
               and any(abs(float(a) - b) > 1e-9 for a, b in zip(r.get('coverage_m', []), dict((n, (u, v)) for n, u, v in SETS)[r['material']]))]
        add('manifest: the same metres per tile', not bad, bad)
        listed = {m['file']: m for r in rows for m in r.get('maps', [])}
        decal = man.get('decal') or {}
        if decal.get('file'):
            listed[decal['file']] = decal
        files = [r['file'] for r in textures]
        add('manifest: every planned file listed', all(f in listed for f in files), sorted(set(files) - set(listed)))
        unplanned = sorted(f for f in set(listed) - set(files) if not re.search(r'_(AO|Height)\.png$', f))   # AO baked in, Height unused
        add('manifest: every listed file planned', not unplanned, unplanned)
        missing = [f for f in files if not (src / f).is_file()]
        add('source files present', not missing, missing)
        if sha and not missing:
            wrong = [f for f in files if f in listed and listed[f].get('sha256') and _sha(src / f) != listed[f]['sha256']]
            add('source files match the manifest hashes', not wrong, wrong)
    # -- Codex's README tile table ("| Siding | 1,20 × 1,20. ...")
    readme = src / 'README.md'
    if readme.is_file():
        table = {m.group(1): (_num(m.group(2)), _num(m.group(3)))
                 for m in re.finditer(r'^\|\s*(\w+)\s*\|\s*([\d,]+)\s*×\s*([\d,]+)', readme.read_text(encoding='utf-8'), re.M) if m.group(1) in names}
        add('README: the same metres per tile', set(table) == set(names) and all(abs(table[n][0] - u) < 1e-5 and abs(table[n][1] - v) < 1e-5 for n, u, v in SETS), table)
    else:
        add('README ' + str(readme), False, 'missing')
    # -- the game's copy (S47TownSites.h / .cpp)
    header = repo / 'unreal/Signal47/Source/Signal47/Public/S47TownSites.h'
    source = repo / 'unreal/Signal47/Source/Signal47/Private/S47TownSites.cpp'
    if header.is_file() and source.is_file():
        h, c = header.read_text(encoding='utf-8'), source.read_text(encoding='utf-8')
        m = re.search(r'enum class ETrailerTex\s*:\s*uint8\s*\{([^}]*)\}', h)
        enum = [x.strip() for x in m.group(1).split(',')] if m else []
        add('game: ETrailerTex is None then the sets in order', enum == ['None'] + names, enum)
        rows = [(r.group(1), r.group(2), float(r.group(3)), float(r.group(4)))
                for r in re.finditer(r'\{\s*E::(\w+),\s*TEXT\("(\w+)"\),\s*([\d.]+),\s*([\d.]+)\s*\}', c)]
        add('game: TrailerTexSets rows match (kind, name, tiles)', [(k, n) for k, n, _, _ in rows] == [(n, n) for n in names]
            and all(abs(u - su) < 1e-9 and abs(v - sv) < 1e-9 for (_, _, u, v), (_, su, sv) in zip(rows, SETS)), rows)
        add('game: instance path ' + MAT_DEST + '/MI_TP_<Set>.MI_TP_<Set>', 'TEXT("%s/MI_TP_%%s.MI_TP_%%s")' % MAT_DEST in c, None)
        uv = re.search(r'static const FName Rows\[\]\[2\]\s*=\s*\{(.*?)\};', c)
        got = re.findall(r'\{\s*TEXT\("(\w+)"\),\s*TEXT\("(\w+)"\)\s*\}', uv.group(1)) if uv else []
        add('game: Wear sets every UV row of the master', set(UV_ROWS) <= set(tuple(g) for g in got), got)   # an extra row (AOU/AOV) is ignored
        add('game: the cvar s47.town.TrailerTextures', 'TEXT("s47.town.TrailerTextures"), 1,' in c, None)
    else:
        add('game source', False, 'S47TownSites.h/.cpp not found under ' + str(repo))
    # -- the cook list
    ini = repo / 'unreal/Signal47/Config/DefaultGame.ini'
    if ini.is_file():
        lines = [x.strip() for x in ini.read_text(encoding='utf-8').splitlines()]
        add('cooked: +DirectoriesToAlwaysCook=(Path="%s")' % DEST, '+DirectoriesToAlwaysCook=(Path="%s")' % DEST in lines, None)
        never = [x for x in lines if x.startswith('+DirectoriesToNeverCook=') and ('"%s"' % DEST in x or '"%s/' % DEST in x or x.endswith('(Path="/Game")'))]
        add('cooked: nothing of it on the never-cook list', not never, never)
    else:
        add('DefaultGame.ini', False, 'not found under ' + str(repo))
    return out


def main(argv=None):
    p = argparse.ArgumentParser(description='Check the trailer park material sets against the manifest, the game code and the cook list.')
    p.add_argument('--src', default=str(default_src()), help="Codex's TrailerPark folder (texture_manifest.json, README.md, Textures/)")
    p.add_argument('--repo', default=str(REPO), help='the repository root (S47TownSites, DefaultGame.ini)')
    p.add_argument('--no-sha', action='store_true', help='skip hashing the source files')
    a = p.parse_args(argv)
    results = check(Path(a.src).expanduser(), Path(a.repo).expanduser(), sha=not a.no_sha)
    for name, ok, detail in results:
        print(('PASS ' if ok else 'FAIL ') + name + ('' if ok or detail is None else ': ' + json.dumps(detail, default=str, ensure_ascii=False)))
    fails = sum(1 for _, ok, _ in results if not ok)
    print('trailerpark sets: %d checks, %d failed' % (len(results), fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
