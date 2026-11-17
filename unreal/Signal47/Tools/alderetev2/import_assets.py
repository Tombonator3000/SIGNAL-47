"""Importer Alderete V2 (prepare.py-utdata) til /Game/Licensed/Tripo20261115/Alderete. Private Tripo-kilder: aldri i Git.

Kjøres av Tom (README.md har kommandoen): UnrealEditor-Cmd -run=pythonscript -script=<denne> med
'-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0', samme FBX-oppskrift som gårdsbyggene
(fieldintegration/import_recipe.py: force_front_x_axis og importyaw 90, så Blender (x,y,z) m blir UE (100x,-100y,100z) cm).
Miljø: S47_ALDERETE_OUT (prepare.py-utmappa), S47_ALDERETE_REPORT (JSON-rapport).
"""
import json
import os
import sys
import time
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'fieldintegration'))
SOURCE = Path(os.environ.get('S47_ALDERETE_OUT', str(Path.home() / 'Assets/tripo-20261115-unreal/alderete')))
os.environ.setdefault('S47_FIELD_REPORT', os.environ.get('S47_ALDERETE_REPORT', str(Path.home() / 'scratch-bm/Signal47-alderete' / ('import-' + time.strftime('%H%M%S') + '.json'))))
import import_recipe as R  # noqa: E402

DEST = '/Game/Licensed/Tripo20261115/Alderete'
# Hvem som har kollisjon: skallet treffes som det er tegnet (lommelykt, sikte), dekker/vegger/trapper har UCX-boksene sine,
# dørbladet treffes som tegnet (FS47FarmHouseDoors har sin egen gangkollisjon), gangstripa og karmene har ingen.
# Vinduene (FARM-V2-WINDOWS-20261116) har ingen: siktstråler (feltkamera, bruk, ECC_Visibility) går gjennom glasset, mens gangeren
# holdes av veggens gangboks, som går hel forbi vinduet (S47FarmHouseV2::WalkBoxes). Strukturens UCX er åpne i vindushullet.
COLLISION = {'SM_Alderete_Shell': 'complex', 'SM_Alderete_Structure': 'ucx', 'SM_Alderete_Stairs': 'ucx',
             'SM_Alderete_Walk': 'none', 'SM_Alderete_DoorFrames': 'none', 'SM_Alderete_DoorLeaf': 'complex',
             'SM_Alderete_Windows': 'none'}

# Alle deler prøves og rapporteres før skriptet feiler: en feilet sjekk noteres (R.report['checks'], loggen) og skriptet går
# videre; bare det som gjør resten av delen umulig (import, erstatning, ukjent materiale) stopper den delen.
FAILED = []


class PartFailed(Exception):
    pass


def check(name, condition, detail=None, fatal=False):
    R.report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    R.flush()
    if not condition:
        FAILED.append([name, detail])
        unreal.log_error('S47 ALDERETE V2 CHECK FAIL ' + json.dumps([name, detail], default=str))
        if fatal:
            raise PartFailed(name)
    return bool(condition)


R.check = lambda name, condition, detail=None: check(name, condition, detail, fatal=True)  # (R.material, R.import_mesh)
R.report.update({'status': 'RUNNING', 'source': str(SOURCE), 'dest': DEST})
R.flush()
contract = json.loads((SOURCE / 'alderete-contract.json').read_text())
materials = {row['name']: R.material(row, DEST + '/Materials', SOURCE) for row in json.loads((SOURCE / 'alderete-materials.json').read_text())}
for name, c in contract['meshes'].items():
    try:
        path = DEST + '/' + name
        if R.E.does_asset_exist(path):
            check('replace ' + name, R.E.delete_asset(path), fatal=True)
        mesh = R.import_mesh(SOURCE / contract.get('export_dir', 'Export') / (name + '.fbx'), DEST)
        bound = []
        for i, slot in enumerate(mesh.get_editor_property('static_materials')):
            n = str(slot.material_slot_name)
            check(name + ' material ' + n, n in materials, sorted(materials), fatal=True)
            mesh.set_material(i, materials[n])
            bound.append(n)
        check(name + ' all materials', set(bound) == set(c['materials']), [sorted(bound), sorted(c['materials'])])
        # prepare.py teller trekantene med areal og for seg dem uten (Unreal fjerner dem; FBX-SDK-trianguleringen av n-gonene kan gi
        # noen færre eller flere slike enn Blenders), så Unreal skal ligge mellom de to tallene
        flat = c.get('triangles_degenerate', 0)
        check(name + ' triangles', .97 * c['triangles'] <= mesh.get_num_triangles(0) <= (c['triangles'] + flat) * 1.01,
              [mesh.get_num_triangles(0), c['triangles'], flat])
        low, high = c['bounds_local_m']
        box = mesh.get_bounding_box()
        want = [low[0] * 100, -high[1] * 100, low[2] * 100, high[0] * 100, -low[1] * 100, high[2] * 100]
        got = [box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z]
        check(name + ' shared origin and axes', max(abs(a - b) for a, b in zip(got, want)) < 1.0, {'got': got, 'want': want})
        n = mesh.get_editor_property('nanite_settings')
        n.enabled = False
        mesh.set_editor_property('nanite_settings', n)
        body = mesh.get_editor_property('body_setup')
        kind = COLLISION[name]
        if body:
            if kind == 'complex':
                body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            elif kind == 'ucx':
                check(name + ' UCX collision', R.S.get_convex_collision_count(mesh) == c['ucx'], [R.S.get_convex_collision_count(mesh), c['ucx']])
            else:
                inst = body.get_editor_property('default_instance')
                inst.set_editor_property('collision_profile_name', 'NoCollision')
                body.set_editor_property('default_instance', inst)
        for lod in range(R.S.get_lod_count(mesh)):
            for s in range(mesh.get_num_sections(lod)):
                R.S.enable_section_collision(mesh, kind == 'complex', lod, s)
        check('saved ' + name, R.E.save_loaded_asset(mesh))
        R.report['meshes'].append({'asset': mesh.get_path_name(), 'triangles': c['triangles'], 'collision': kind})
    except PartFailed:
        continue  # (detaljen står i rapporten og loggen; neste del prøves)
R.report['measured_from_export'] = contract.get('measured_from_export')
# Vinduene slik prepare.py leste dem tilbake: 13 ekte og 2 blinde, glasset først utenfra, fri sikt gjennom veggen, karmen uten glipp.
wins = contract.get('windows') or []
check('windows from the contract', len(wins) == 15 and sum(w['real'] for w in wins) == 13
      and all(w['first_hit'] == 'M_Alderete_Glass' and w['frame_cover_missed'][0] == 0 for w in wins)
      and all(w['clear_through_wall_m'] > .35 and w['opening_m'] for w in wins if w['real']),
      [[w['name'], w['first_hit'], w['clear_through_wall_m'], w['frame_cover_missed']] for w in wins])
R.report['windows'] = wins
R.report['status'] = 'FAIL' if FAILED else 'PASS'
R.report['failed'] = FAILED
R.flush()
if FAILED:
    raise AssertionError('S47 ALDERETE V2 IMPORT FAIL: ' + json.dumps(FAILED, default=str))
unreal.log('S47 ALDERETE V2 IMPORT PASS')
