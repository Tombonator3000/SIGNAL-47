"""Import Tom's Tripo models of 15 November (prepared by prepare.py) into /Game/Licensed/Tripo20261115. Unreal Python.

Run by Tom (README), never by an agent while the merge queue owns the engine:

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<this file> -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0

S47_TRIPO_1115_OUT: the prepared folder (default ~/Assets/tripo-20261115-unreal, with manifest.json). S47_TRIPO_1115_ONLY: a comma
list of roles (hereford, angus, charolais, singlewide_165 ...). The measured FBX recipe (fieldintegration/import_recipe.py, as
triponpcs/import_assets.py): one material per slot, matched by the slot's name; three LODs from Unreal's reduction (100/45/15 %);
one simple box collision for the use and sight rays (the walker and the truck are held by the game's own boxes); the 2K basecolor.
Content/Licensed is ignored by Git and /Game/Licensed is cooked whole.
"""
from pathlib import Path
import json
import os
import sys

import unreal

ROOT = Path(os.environ.get('S47_TRIPO_1115_OUT', str(Path.home() / 'Assets/tripo-20261115-unreal')))
os.environ.setdefault('S47_FIELD_REPORT', str(ROOT / 'import-report.json'))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'fieldintegration'))
import import_recipe as R  # noqa: E402

DEST = '/Game/Licensed/Tripo20261115'


def require(name, condition, detail=None):
    R.report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    R.flush()
    if not condition:
        raise RuntimeError(str((name, detail)))


def main():
    R.check = require
    data = json.loads((ROOT / 'manifest.json').read_text())
    selected = set(os.environ['S47_TRIPO_1115_ONLY'].split(',')) if os.environ.get('S47_TRIPO_1115_ONLY') else None
    result = []
    for row in data['assets']:
        if selected and row['role'] not in selected:
            continue
        mesh = R.import_mesh(ROOT / row['fbx'], DEST)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        require(row['role'] + ' material slots', len(slots) == len(row['materials']), slots)
        for m in row['materials']:
            material = R.material(m, DEST + '/Materials', ROOT)
            index = slots.index(m['slot']) if m['slot'] in slots else -1
            require(row['role'] + ' slot ' + m['slot'], index >= 0, slots)
            mesh.set_material(index, material)
        mesh.set_editor_property('allow_cpu_access', False)
        mesh.set_editor_property('support_ray_tracing', True)
        R.S.remove_collisions(mesh)
        require(row['role'] + ' box collision', R.S.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX) >= 0)
        body = mesh.get_editor_property('body_setup')
        if body:
            # Simple collision only: the use ray and the camera's sight stop at the box; nothing complex per triangle.
            body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        options = unreal.StaticMeshReductionOptions()
        options.set_editor_property('auto_compute_lod_screen_size', False)
        levels = []
        for ratio, screen in ((1., 1.), (.45, .25), (.15, .07)):
            setting = unreal.StaticMeshReductionSettings()
            setting.set_editor_property('percent_triangles', ratio)
            setting.set_editor_property('screen_size', screen)
            levels.append(setting)
        options.set_editor_property('reduction_settings', levels)
        require(row['role'] + ' LODs', R.S.set_lods(mesh, options) == 3)
        bounds = mesh.get_bounding_box()
        size = [bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y, bounds.max.z - bounds.min.z]
        want = [v * 100 for v in row['size_m']]
        require(row['role'] + ' size in cm', all(abs(a - b) < 1.0 for a, b in zip(size, want)), {'got': size, 'want': want})
        # The frame: a cow's head and a single-wide's lane end. Blender +Y is Unreal -Y (the recipe's (x, -y, z)).
        lo, hi = row['bounds_blender_m']
        require(row['role'] + ' frame', abs(bounds.min.y + hi[1] * 100) < 1.0 and abs(bounds.max.y + lo[1] * 100) < 1.0
                and abs(bounds.min.z - lo[2] * 100) < 1.0, {'min': [bounds.min.x, bounds.min.y, bounds.min.z], 'max': [bounds.max.x, bounds.max.y, bounds.max.z]})
        require(row['role'] + ' saved', R.E.save_loaded_asset(mesh, only_if_is_dirty=False))
        result.append({'role': row['role'], 'mesh': mesh.get_path_name(), 'size_cm': size, 'lods': mesh.get_num_lods(),
                       'triangles': [mesh.get_num_triangles(i) for i in range(mesh.get_num_lods())], 'slots': slots})
        unreal.log('TRIPO1115 IMPORTED ' + row['role'] + ' ' + mesh.get_path_name())
    (ROOT / 'imported.json').write_text(json.dumps({'dest': DEST, 'assets': result}, indent=2) + '\n')
    unreal.log('TRIPO1115 IMPORT COMPLETE ' + str(len(result)))


if __name__ == '__main__':
    main()
