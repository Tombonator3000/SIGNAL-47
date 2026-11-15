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
COLLISION = {'SM_Alderete_Shell': 'complex', 'SM_Alderete_Structure': 'ucx', 'SM_Alderete_Stairs': 'ucx',
             'SM_Alderete_Walk': 'none', 'SM_Alderete_DoorFrames': 'none', 'SM_Alderete_DoorLeaf': 'complex'}

R.report.update({'status': 'RUNNING', 'source': str(SOURCE), 'dest': DEST})
R.flush()
contract = json.loads((SOURCE / 'alderete-contract.json').read_text())
materials = {row['name']: R.material(row, DEST + '/Materials', SOURCE) for row in json.loads((SOURCE / 'alderete-materials.json').read_text())}
for name, c in contract['meshes'].items():
    path = DEST + '/' + name
    if R.E.does_asset_exist(path):
        R.check('replace ' + name, R.E.delete_asset(path))
    mesh = R.import_mesh(SOURCE / contract.get('export_dir', 'Export') / (name + '.fbx'), DEST)
    bound = []
    for i, slot in enumerate(mesh.get_editor_property('static_materials')):
        n = str(slot.material_slot_name)
        R.check(name + ' material ' + n, n in materials, sorted(materials))
        mesh.set_material(i, materials[n])
        bound.append(n)
    R.check(name + ' all materials', set(bound) == set(c['materials']), [sorted(bound), sorted(c['materials'])])
    R.check(name + ' triangles', .9 * c['triangles'] <= mesh.get_num_triangles(0) <= c['triangles'] * 1.01, [mesh.get_num_triangles(0), c['triangles']])
    low, high = c['bounds_local_m']
    box = mesh.get_bounding_box()
    want = [low[0] * 100, -high[1] * 100, low[2] * 100, high[0] * 100, -low[1] * 100, high[2] * 100]
    got = [box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z]
    R.check(name + ' shared origin and axes', max(abs(a - b) for a, b in zip(got, want)) < 1.0, {'got': got, 'want': want})
    n = mesh.get_editor_property('nanite_settings')
    n.enabled = False
    mesh.set_editor_property('nanite_settings', n)
    body = mesh.get_editor_property('body_setup')
    kind = COLLISION[name]
    if body:
        if kind == 'complex':
            body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        elif kind == 'ucx':
            R.check(name + ' UCX collision', R.S.get_convex_collision_count(mesh) == c['ucx'], [R.S.get_convex_collision_count(mesh), c['ucx']])
        else:
            inst = body.get_editor_property('default_instance')
            inst.set_editor_property('collision_profile_name', 'NoCollision')
            body.set_editor_property('default_instance', inst)
    for lod in range(R.S.get_lod_count(mesh)):
        for s in range(mesh.get_num_sections(lod)):
            R.S.enable_section_collision(mesh, kind == 'complex', lod, s)
    R.check('saved ' + name, R.E.save_loaded_asset(mesh))
    R.report['meshes'].append({'asset': mesh.get_path_name(), 'triangles': c['triangles'], 'collision': kind})
R.report['measured_from_export'] = contract.get('measured_from_export')
R.report['status'] = 'PASS'
R.flush()
unreal.log('S47 ALDERETE V2 IMPORT PASS')
