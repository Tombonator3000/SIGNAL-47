"""TOWN-REMODEL-20261118: importer ett ombygd Caliche-bygg (cinema | radio | feed | sheriff) til /Game/TownRemodel/<Id>.

Kjøres av den som har motorvinduet (README.md har kommandoen): UnrealEditor-Cmd -run=pythonscript -script=<denne> med
'-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'. Samme FBX-oppskrift som gårdsbyggene og Alderete V2
(fieldintegration/import_recipe.py: force_front_x_axis og importyaw 90, så Blender (x,y,z) m blir UE (100x,-100y,100z) cm i hver LOD).
Miljø:
  S47_TOWNREMODEL_BUILDING  cinema | radio | feed | sheriff (påkrevd)
  S47_TOWNREMODEL_OUT       mappa med <id>.contract.json, <id>-materials.json, FBX-filene og teksturene
                            (standard ~/Assets/townremodel-20261118/<id>)
  S47_TOWNREMODEL_REPORT    JSON-rapport (standard ~/scratch-bm/townremodel/import-<id>-<klokke>.json); skal ende "status": "PASS"
  S47_TOWNREMODEL_FORCE=1   importer selv om kontrakten feiler reglene (til bilder; spillet trenger da -S47TownRemodelForce)
Kontrakten kontrolleres først med check_contract.py (samme regler som spillets SelfTest) og kopieres til slutt til
Config/TownRemodel/<id>.json i prosjektet som importerer, så modell og kontrakt alltid er samme utgave.
"""
import json
import os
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

DEST = '/Game/TownRemodel/' + BUILDING.capitalize()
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
R.report.update({'status': 'RUNNING', 'building': BUILDING, 'source': str(SOURCE), 'dest': DEST})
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
export_dir = SOURCE / contract.get('export_dir', '')
rows = json.loads((SOURCE / contract.get('materials_file', BUILDING + '-materials.json')).read_text())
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
            R.check_lod_frames(mesh, name)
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
# Kontrakten inn i prosjektet som nå har modellen: spillet leser Config/TownRemodel/<id>.json.
if not FAILED:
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
