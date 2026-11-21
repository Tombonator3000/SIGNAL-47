"""Import Tom's five Tripo figures (prepared by prepare.py) into /Game/Licensed/Tripo5. Unreal Python.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
        <project>/Signal47.uproject -run=pythonscript -script=<this file> -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0

The recipe of tripo20261115/import_assets.py (fieldintegration/import_recipe.py): one material per slot by the slot's name, here
with the four baked 2K maps (colour sRGB, normal DirectX, roughness and metallic linear); three LODs from Unreal's reduction (LOD0
the 40k from Blender, LOD1 25 % ~10k, LOD2 8 %); one simple capsule (simple as complex) for the use and sight rays, no complex
collision. Checks size, frame and LOD triangles against the manifest. S47_TRIPO5_ONLY=kelly,petare imports only some.
Content/Licensed is ignored by Git and /Game/Licensed is cooked whole.
"""
from pathlib import Path
import json
import os
import sys

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import tripo5_models as T  # noqa: E402

os.environ.setdefault('S47_FIELD_REPORT', str(T.OUT / 'import-report.json'))
sys.path.insert(0, str(HERE.parent / 'fieldintegration'))
import import_recipe as R  # noqa: E402


def require(name, condition, detail=None):
    R.report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    R.flush()
    if not condition:
        raise RuntimeError(str((name, detail)))


def main():
    R.check = require
    data = json.loads((T.OUT / 'manifest.json').read_text())
    selected = set(os.environ['S47_TRIPO5_ONLY'].split(',')) if os.environ.get('S47_TRIPO5_ONLY') else None
    result = []
    for row in data['assets']:
        if selected and row['role'] not in selected:
            continue
        mesh = R.import_mesh(T.OUT / row['fbx'], T.DEST)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        require(row['role'] + ' material slots', len(slots) == len(row['materials']), slots)
        for m in row['materials']:
            material = R.material(m, T.DEST + '/Materials', T.OUT)
            index = slots.index(m['slot']) if m['slot'] in slots else -1
            require(row['role'] + ' slot ' + m['slot'], index >= 0, slots)
            mesh.set_material(index, material)
        mesh.set_editor_property('allow_cpu_access', False)
        mesh.set_editor_property('support_ray_tracing', True)
        R.S.remove_collisions(mesh)
        require(row['role'] + ' capsule collision', R.S.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.CAPSULE) >= 0)
        body = mesh.get_editor_property('body_setup')
        if body:
            body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        options = unreal.StaticMeshReductionOptions()
        options.set_editor_property('auto_compute_lod_screen_size', False)
        levels = []
        for ratio, screen in ((1., 1.), (.25, .3), (.08, .08)):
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
        lo, hi = row['bounds_blender_m']
        # Blender +Y is Unreal -Y (the recipe's (x, -y, z)); the floor (or Flatwoods' hover) at the bottom.
        require(row['role'] + ' frame', abs(bounds.min.y + hi[1] * 100) < 1.0 and abs(bounds.max.y + lo[1] * 100) < 1.0
                and abs(bounds.min.z - lo[2] * 100) < 1.0, {'min': [bounds.min.x, bounds.min.y, bounds.min.z], 'max': [bounds.max.x, bounds.max.y, bounds.max.z]})
        tris = [mesh.get_num_triangles(i) for i in range(mesh.get_num_lods())]
        require(row['role'] + ' LOD0 budget', tris[0] <= T.LOD0_TRIS and tris[1] <= T.LOD1_TRIS * 1.1, tris)
        require(row['role'] + ' saved', R.E.save_loaded_asset(mesh, only_if_is_dirty=False))
        result.append({'role': row['role'], 'mesh': mesh.get_path_name(), 'size_cm': size, 'lods': mesh.get_num_lods(),
                       'triangles': tris, 'slots': slots})
        unreal.log('TRIPO5 IMPORTED ' + row['role'] + ' ' + mesh.get_path_name() + ' ' + json.dumps(tris))
    (T.OUT / 'imported.json').write_text(json.dumps({'dest': T.DEST, 'assets': result}, indent=2) + '\n')
    unreal.log('TRIPO5 IMPORT COMPLETE ' + str(len(result)))


if __name__ == '__main__':
    main()
