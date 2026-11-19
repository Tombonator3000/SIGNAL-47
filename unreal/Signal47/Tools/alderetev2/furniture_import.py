"""Import Alderete V2's furniture (furniture.py) into /Game/AldereteV2/Furniture. Unreal Python, editor only. Own models, in Git.

    S47_ALDERETE_FURNITURE_OUT=<furniture.py's out> UnrealEditor-Cmd <project> -run=pythonscript -script=<this> -unattended -nullrhi
      -nosplash -NoSound "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0"

The FBX recipe of the farm's buildings (fieldintegration/import_recipe.py); every slot takes the material that already exists
(furniture-materials.json: the old house's M_House_*, M_Lived_Card, the farm's M_Farm_*). The furnishings collide as drawn (the
eye ray, the torch, cover); the walker's boxes are S47FarmHouseV2's (S47AldereteFurnitureRows.inl). The lit panes collide with
nothing. Ends with "S47 ALDERETE FURNITURE IMPORT PASS"."""
import json
import os
import sys
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'fieldintegration'))
SOURCE = Path(os.environ.get('S47_ALDERETE_FURNITURE_OUT', str(Path.home() / 'Assets/alderete-furniture-unreal')))
os.environ.setdefault('S47_FIELD_REPORT', str(Path(unreal.Paths.project_saved_dir()) / 'alderete-furniture-import.json'))
import import_recipe as R  # noqa: E402

DEST = '/Game/AldereteV2/Furniture'
R.report.update({'status': 'RUNNING', 'source': str(SOURCE), 'dest': DEST})
R.flush()
contract = json.loads((SOURCE / 'furniture-contract.json').read_text())
materials = {}
for row in json.loads((SOURCE / 'furniture-materials.json').read_text()):
    m = R.E.load_asset(row['reuse'])
    R.check('reuse ' + row['name'], isinstance(m, unreal.MaterialInterface), row['reuse'])
    materials[row['name']] = m
for name, c in contract['meshes'].items():
    path = DEST + '/' + name
    if R.E.does_asset_exist(path):
        R.check('replace ' + name, R.E.delete_asset(path))
    mesh = R.import_mesh(SOURCE / contract['export_dir'] / (name + '.fbx'), DEST)
    bound = []
    for i, slot in enumerate(mesh.get_editor_property('static_materials')):
        n = str(slot.material_slot_name)
        R.check('material ' + n, n in materials)
        mesh.set_material(i, materials[n])
        bound.append(n)
    R.check(name + ' all materials', set(bound) == set(c['materials']), [sorted(bound), sorted(c['materials'])])
    R.check(name + ' triangles', .8 * c['triangles'] <= mesh.get_num_triangles(0) <= c['triangles'] * 1.01, mesh.get_num_triangles(0))
    low, high = c['bounds_local_m']
    box = mesh.get_bounding_box()
    el = [low[0] * 100, -high[1] * 100, low[2] * 100]
    eh = [high[0] * 100, -low[1] * 100, high[2] * 100]
    al = [box.min.x, box.min.y, box.min.z]
    ah = [box.max.x, box.max.y, box.max.z]
    R.check(name + ' shared origin', max(abs(a - b) for x, y in ((al, el), (ah, eh)) for a, b in zip(x, y)) < .5, {'min': al, 'max': ah, 'exp': [el, eh]})
    collide = c.get('collision') == 'complex'
    n = mesh.get_editor_property('nanite_settings')
    n.enabled = False
    mesh.set_editor_property('nanite_settings', n)
    body = mesh.get_editor_property('body_setup')
    if body:
        if collide:
            body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        else:
            inst = body.get_editor_property('default_instance')
            inst.set_editor_property('collision_profile_name', 'NoCollision')
            body.set_editor_property('default_instance', inst)
    for lod in range(R.S.get_lod_count(mesh)):
        for s in range(mesh.get_num_sections(lod)):
            R.S.enable_section_collision(mesh, collide, lod, s)
    R.check('saved ' + name, R.E.save_loaded_asset(mesh))
    R.report['meshes'].append({'asset': mesh.get_path_name(), 'triangles': c['triangles']})
failed = [c for c in R.report['checks'] if not c['pass']]
R.report['status'] = 'FAIL' if failed else 'PASS'
R.flush()
unreal.log_warning('S47 ALDERETE FURNITURE IMPORT %s (%d failed)' % (R.report['status'], len(failed)))
