"""TOWN-REMODEL-20261118: importer ett ombygd Caliche-bygg (cinema | radio | feed | sheriff) til /Game/TownRemodel/<Id>.

Kjøres av den som har motorvinduet (README.md har kommandoen): UnrealEditor-Cmd -run=pythonscript -script=<denne> med
'-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'. Samme FBX-oppskrift som gårdsbyggene og Alderete V2
(fieldintegration/import_recipe.py: force_front_x_axis og importyaw 90, så Blender (x,y,z) m blir UE (100x,-100y,100z) cm i hver LOD).
Miljø:
  S47_TOWNREMODEL_BUILDING  cinema | radio | feed | sheriff (påkrevd)
  S47_TOWNREMODEL_OUT       mappa med <id>.contract.json, <id>-materials.json, FBX-filene og teksturene
                            (standard ~/Assets/townremodel-20261118/<id>)
  S47_TOWNREMODEL_REPORT    JSON-rapport (standard ~/scratch-bm/townremodel/import-<id>-<klokke>.json); skal ende "status": "PASS"
  S47_TOWNREMODEL_TEXROOTS  ekstra røtter for teksturstier (kolonliste), i tillegg til utmappa og repoet
  S47_TOWNREMODEL_ONLY_MATERIALS  kommaliste med materialnavn: bare disse lages på nytt i den stående mappa (ingen mesh, ingen kontrakt)
  S47_TOWNREMODEL_FORCE=1   importer selv om kontrakten feiler reglene (bare til bilder). En kontrakt som feiler reglene legges
                            ALDRI i Config/TownRemodel (da ville selvtesten i flettegaten feile og den ville blitt pakket): den
                            legges i ~/scratch-bm/townremodel/forced/<id>.json og modellen i /Game/TownRemodel/_Forced_<Id>
                            (ignorert av Git), og spillet leser dem bare med
                            -S47TownRemodelForce -S47TownRemodelContractDir=<den mappa>. Den godkjente modellen og kontrakten
                            blir stående urørt.
Kontrakten kontrolleres først med check_contract.py (samme regler som spillets SelfTest). Alt importeres til
/Game/TownRemodel/_Incoming_<Id> og byttes inn først når hver del er importert og kontrollert: en import som feiler halvveis lar
forrige modell og forrige kontrakt stå urørt. Til slutt kopieres kontrakten til Config/TownRemodel/<id>.json i prosjektet som
importerer (bare når den består reglene), så modell og kontrakt alltid er samme utgave.
"""
import json
import os
import re
import shutil
import sys
import time
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'fieldintegration'))
sys.path.insert(0, str(HERE))
BUILDING = os.environ.get('S47_TOWNREMODEL_BUILDING', '').strip().lower()
if BUILDING not in ('cinema', 'radio', 'feed', 'sheriff'):
    raise AssertionError('S47_TOWNREMODEL_BUILDING must be cinema, radio, feed or sheriff: %r' % BUILDING)
SOURCE = Path(os.environ.get('S47_TOWNREMODEL_OUT', str(Path.home() / 'Assets/townremodel-20261118' / BUILDING)))
os.environ.setdefault('S47_FIELD_REPORT', os.environ.get('S47_TOWNREMODEL_REPORT', str(Path.home() / 'scratch-bm/townremodel' / ('import-%s-%s.json' % (BUILDING, time.strftime('%H%M%S'))))))
import import_recipe as R  # noqa: E402
import check_contract  # noqa: E402

FINAL = '/Game/TownRemodel/' + BUILDING.capitalize()
DEST = '/Game/TownRemodel/_Incoming_' + BUILDING.capitalize()  # byttes inn i FINAL når alt har bestått
FAILED = []


class PartFailed(Exception):
    pass


def check(name, condition, detail=None, fatal=False):
    """Alle deler prøves og rapporteres før skriptet feiler; bare det som gjør resten av delen umulig stopper den delen."""
    R.report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    R.flush()
    if not condition:
        FAILED.append([name, detail])
        unreal.log_error('S47 TOWN REMODEL CHECK FAIL ' + json.dumps([name, detail], default=str))
        if fatal:
            raise PartFailed(name)
    return bool(condition)


R.check = lambda name, condition, detail=None: check(name, condition, detail, fatal=True)  # (R.material, R.import_mesh)
R.report.update({'status': 'RUNNING', 'building': BUILDING, 'source': str(SOURCE), 'dest': FINAL, 'incoming': DEST})
R.flush()
contract_path = SOURCE / (BUILDING + '.contract.json')
if not contract_path.is_file():
    R.report['status'] = 'FAIL'
    R.report['failed'] = [['contract', str(contract_path)]]
    R.flush()
    raise AssertionError('S47 TOWN REMODEL IMPORT FAIL: no contract ' + str(contract_path))
contract = json.loads(contract_path.read_text())
rule_fails, rule_warns = check_contract.check(contract)
R.report['contract'] = {'revision': contract.get('revision'), 'failures': rule_fails, 'warnings': rule_warns}
FORCE = os.environ.get('S47_TOWNREMODEL_FORCE') == '1'
if not check('contract passes check_contract.py', not rule_fails or FORCE, rule_fails) and not FORCE:
    R.report['status'] = 'FAIL'
    R.report['failed'] = FAILED
    R.flush()
    raise AssertionError('S47 TOWN REMODEL IMPORT FAIL: the contract fails its rules: ' + json.dumps(rule_fails))


def stop(why, detail=None):
    R.report['status'] = 'FAIL'
    R.report['failed'] = FAILED + [[why, detail]]
    R.flush()
    raise AssertionError('S47 TOWN REMODEL IMPORT FAIL: %s %s' % (why, json.dumps(detail, default=str)))


# Navn fra kontrakten blir filstier og pakkestier: bare rene navn, ingen skilletegn, ingen '..', ingenting utenfor utmappa.
NAME = re.compile(r'^SM_TR_%s_[A-Za-z0-9_]+$' % BUILDING.capitalize())
FILE = re.compile(r'^[A-Za-z0-9_.-]+$')
bad = []
for part in contract.get('parts', []):
    name = str(part.get('name', ''))
    if not NAME.match(name) or part.get('fbx') != name + '.fbx':
        bad.append(['part name/fbx', name, part.get('fbx')])
    for lod_file in part.get('lods', []):
        if not FILE.match(str(lod_file)) or '..' in str(lod_file) or not str(lod_file).endswith('.fbx'):
            bad.append(['lod file', name, lod_file])
for key in ('materials_file', 'export_dir'):
    value = str(contract.get(key, ''))
    if value and (not FILE.match(value) or '..' in value):
        bad.append([key, value])
if bad or not contract.get('parts'):  # (navnene kontrolleres også ved bare-materialer)
    stop('contract names are not plain file names', bad)
# En tvunget import av en kontrakt som feiler reglene får sin egen mappe: den stående, godkjente modellen og kontrakten i
# Config/TownRemodel blir stående urørt og hører fortsatt sammen. Spillet leser mappa bare med -S47TownRemodelForce.
if rule_fails:
    FINAL = '/Game/TownRemodel/_Forced_' + BUILDING.capitalize()
    R.report['dest'] = FINAL
export_dir = SOURCE / contract.get('export_dir', '')
if contract.get('parts') and not (export_dir / str(contract['parts'][0].get('fbx'))).is_file() and (SOURCE / 'Export' / str(contract['parts'][0].get('fbx'))).is_file():
    export_dir = SOURCE / 'Export'  # (FBX-filene i Export/ ved siden av kontrakten)
rows = json.loads((SOURCE / contract.get('materials_file', BUILDING + '-materials.json')).read_text())
if any(not re.match(r'^M_TR_%s_[A-Za-z0-9_]+$' % BUILDING.capitalize(), str(row.get('name', ''))) for row in rows):
    stop('material names must be M_TR_%s_<Name>' % BUILDING.capitalize(), [row.get('name') for row in rows])
# Et gammelt, avbrutt forsøk ryddes bort; den stående modellen (FINAL) røres ikke før alt har bestått.
if R.E.does_directory_exist(DEST) and not os.environ.get('S47_TOWNREMODEL_ONLY_MATERIALS'):
    R.E.delete_directory(DEST)
# Teksturstiene i radene er relative: til utmappa, til repoet (texture_root "repo": Docs/Design/World/Textures_20261112,
# Tools/townbuildings/textures, unreal/ArtSource/...) eller til en rot i S47_TOWNREMODEL_TEXROOTS (kolonliste, f.eks. modellørens
# arbeidskopi før grenen er flettet). Et kart som ikke finnes tas ut av raden (plassen får ren farge) og står i rapporten.
REPO = HERE.parents[3]
ROOTS = [SOURCE, REPO, REPO / 'unreal'] + [Path(p) for p in os.environ.get('S47_TOWNREMODEL_TEXROOTS', '').split(':') if p]
R.report['textures_missing'] = []


def normalise(row):
    """Radene slik import_recipe.material leser dem, uansett hvilken av modellørenes skrivemåter raden har.

    Gjennomsiktig: `alpha` er oppskriftens felt; `opacity` (radio) og `blend: translucent` (kino) betyr det samme. Glass: hver plass
    som heter ...Glass er gjennomsiktig, tosidig og blank (prosjektets vindusglass: en translucent flate med lav Opacity som lyses per
    piksel, så et opplyst rom leses gjennom den om natta og himmelen speiles svakt om dagen), også når raden ikke sier det.
    Glød: `emission` + `emission_strength` er oppskriftens felt; `emissive` som farge med `glow_max` (kino) betyr det samme."""
    name = row['name']
    translucent = row.get('alpha_mode') == 'translucent' or row.get('blend') == 'translucent'
    glass = name.endswith('Glass') and not row.get('opacity_from_base_color')
    if 'alpha' not in row and not row.get('opacity_from_base_color') and (translucent or glass):
        row['alpha'] = float(row.get('opacity', 0.16))
    if glass:
        row['alpha'] = min(float(row.get('alpha', 0.16)), 0.22)
        row['two_sided'] = True
        row['roughness'] = min(float(row.get('roughness', 0.05)), 0.08)
        row['specular'] = max(float(row.get('specular', 0.5)), 0.5)
    if 'emission' not in row:
        e = row.get('emissive_color_linear') or row.get('emissive')
        if isinstance(e, (list, tuple)) and len(e) >= 3 and max(e[:3]) > 0:
            row['emission'] = list(e[:3]) + [1]
            row['emission_strength'] = float(row.get('glow_max', 1) or 1)
    return row


ONLY = [n for n in os.environ.get('S47_TOWNREMODEL_ONLY_MATERIALS', '').split(',') if n]
rows = [normalise(row) for row in rows]
if ONLY:
    # Bare disse materialene lages på nytt, på plass i den stående mappa: ingen mesh røres, kontrakten installeres ikke.
    rows = [row for row in rows if row['name'] in ONLY]
    for row in rows:
        for role, filename in list(row.get('textures', {}).items()):
            found = next((root / filename for root in ROOTS if (root / filename).is_file()), None)
            if found is None:
                del row['textures'][role]
            else:
                row['textures'][role] = str(found)
    done = []
    for row in rows:
        R.material(row, FINAL + '/Materials', SOURCE)
        done.append(row['name'])
    R.report.update({'status': 'PASS' if len(done) == len(ONLY) else 'FAIL', 'materials_only': done})
    R.flush()
    if len(done) != len(ONLY):
        raise AssertionError('S47 TOWN REMODEL MATERIALS FAIL ' + json.dumps([ONLY, done]))
    unreal.log('S47 TOWN REMODEL MATERIALS PASS ' + json.dumps(done))
    rows = []
    contract['parts'] = []
for row in rows:
    for role, filename in list(row.get('textures', {}).items()):
        found = next((root / filename for root in ROOTS if (root / filename).is_file()), None) if not Path(filename).is_absolute() else Path(filename)
        if found is None or not found.is_file() or '..' in str(filename):
            R.report['textures_missing'].append([row['name'], role, filename])
            del row['textures'][role]
        else:
            row['textures'][role] = str(found)
materials = {}
for row in rows:
    try:
        materials[row['name']] = R.material(row, DEST + '/Materials', SOURCE)
    except PartFailed:
        continue
for part in contract['parts']:
    name = part['name']
    try:
        path = DEST + '/' + name
        if R.E.does_asset_exist(path):
            check('replace ' + name, R.E.delete_asset(path), fatal=True)
        check(name + ' fbx there', (export_dir / part['fbx']).is_file(), str(export_dir / part['fbx']), fatal=True)
        mesh = R.import_mesh(export_dir / part['fbx'], DEST)
        bound = []
        for i, slot in enumerate(mesh.get_editor_property('static_materials')):
            n = str(slot.material_slot_name)
            check(name + ' material ' + n, n in materials, sorted(materials), fatal=True)
            mesh.set_material(i, materials[n])
            bound.append(n)
        # Rekkefølgen er kontraktens: spillet finner glødeplassene på navn, men en byttet rekkefølge betyr at eksporten ikke er den kontrakten beskriver.
        check(name + ' material slots as the contract', bound == list(part.get('materials', [])), [bound, part.get('materials')])
        flat = part.get('triangles_degenerate', 0)
        check(name + ' triangles', .97 * part['triangles'] <= mesh.get_num_triangles(0) <= (part['triangles'] + flat) * 1.01,
              [mesh.get_num_triangles(0), part['triangles'], flat])
        low, high = part['bounds_local_m']
        box = mesh.get_bounding_box()
        want = [low[0] * 100, -high[1] * 100, low[2] * 100, high[0] * 100, -low[1] * 100, high[2] * 100]
        got = [box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z]
        check(name + ' shared origin and axes', max(abs(a - b) for a, b in zip(got, want)) < 1.0, {'got': got, 'want': want})
        for lod, lod_file in enumerate(part.get('lods', []), start=1):
            check(name + ' LOD%d fbx there' % lod, (export_dir / lod_file).is_file(), str(export_dir / lod_file), fatal=True)
            R.import_lod_same_frame(mesh, lod, export_dir / lod_file, DEST)
        if part.get('lods'):
            check(name + ' LOD count', mesh.get_num_lods() == 1 + len(part['lods']), mesh.get_num_lods())
            # Samme ramme som LOD0, men en LOD kan mangle deler (antenne, småting): boksen skal ligge inni LOD0s (3 cm) og dekke minst
            # halve utstrekningen i x og y. En dreid LOD (x og y byttet) faller utenfor eller blir for smal.
            base = R.lod_box(mesh, 0)
            for lod in range(1, mesh.get_num_lods()):
                box = R.lod_box(mesh, lod)
                inside = all(box[0][k] >= base[0][k] - 3 and box[1][k] <= base[1][k] + 3 for k in range(3))
                covers = all(box[1][k] - box[0][k] >= .5 * (base[1][k] - base[0][k]) for k in range(2))
                check(name + ' LOD%d in LOD0 frame' % lod, inside and covers, {'lod0': base, 'lod': box})
        n = mesh.get_editor_property('nanite_settings')
        n.enabled = False
        mesh.set_editor_property('nanite_settings', n)
        body = mesh.get_editor_property('body_setup')
        kind = part.get('collision', 'none' if part.get('role') in ('glass', 'fixtures') else 'complex')
        if body:
            if kind == 'complex':
                body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            else:
                inst = body.get_editor_property('default_instance')
                inst.set_editor_property('collision_profile_name', 'NoCollision')
                body.set_editor_property('default_instance', inst)
        for lod in range(R.S.get_lod_count(mesh)):
            for s in range(mesh.get_num_sections(lod)):
                R.S.enable_section_collision(mesh, kind == 'complex', lod, s)
        check('saved ' + name, R.E.save_loaded_asset(mesh))
        R.report['meshes'].append({'asset': mesh.get_path_name(), 'triangles': mesh.get_num_triangles(0), 'lods': mesh.get_num_lods(), 'collision': kind})
    except PartFailed:
        continue  # (detaljen står i rapporten og loggen; neste del prøves)
if not ONLY:
    if len(R.report['meshes']) != len(contract['parts']):
        check('every part imported', False, [len(R.report['meshes']), len(contract['parts'])])
    if FAILED:
        # Ingenting byttes: det halve forsøket fjernes, forrige modell og forrige kontrakt står.
        R.E.delete_directory(DEST)
        R.report['swapped'] = False
    else:
        # Byttet: den gamle mappa ut, den nye inn under det endelige navnet. Stiene i rapporten er de endelige.
        if R.E.does_directory_exist(FINAL):
            check('old ' + FINAL + ' removed', R.E.delete_directory(FINAL))
        swapped = not FAILED and check('incoming renamed to ' + FINAL, R.E.rename_directory(DEST, FINAL))
        if swapped:
            R.E.save_directory(FINAL, only_if_is_dirty=False, recursive=True)
            if R.E.does_directory_exist(DEST):
                R.E.delete_directory(DEST)  # (omdirigeringene etter flyttingen)
            for part in contract['parts']:
                check(part['name'] + ' loads from ' + FINAL, isinstance(R.E.load_asset(FINAL + '/' + part['name']), unreal.StaticMesh))
            for row in R.report['meshes']:
                row['asset'] = row['asset'].replace(DEST, FINAL)
        R.report['swapped'] = bool(swapped)
    # Kontrakten til prosjektet som nå har modellen. En kontrakt som feiler reglene (tvunget import) kommer aldri i Config/TownRemodel.
    if not FAILED:
        if rule_fails:
            side = Path.home() / 'scratch-bm/townremodel/forced'
            side.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(contract_path, side / (BUILDING + '.json'))
            R.report['contract']['installed'] = None
            R.report['contract']['forced_side_path'] = str(side / (BUILDING + '.json'))
            unreal.log_warning('S47 TOWN REMODEL forced import: the contract fails its rules and is NOT installed in Config/TownRemodel; '
                               'pictures only with -S47TownRemodelForce -S47TownRemodelContractDir=' + str(side))
        else:
            config = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_config_dir())) / 'TownRemodel'
            config.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(contract_path, config / (BUILDING + '.json'))
            R.report['contract']['installed'] = str(config / (BUILDING + '.json'))
    R.report['status'] = 'FAIL' if FAILED else 'PASS'
    R.report['failed'] = FAILED
    R.flush()
    if FAILED:
        raise AssertionError('S47 TOWN REMODEL IMPORT FAIL: ' + json.dumps(FAILED, default=str))
    unreal.log('S47 TOWN REMODEL IMPORT PASS ' + BUILDING)
