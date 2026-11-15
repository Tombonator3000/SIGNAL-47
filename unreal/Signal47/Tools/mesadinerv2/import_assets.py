"""Import Mesa Diner V2 (prepared by prepare.py) into /Game/Licensed/Tripo20261115/Diner. Unreal Python.

Run by Tom (README), never by an agent while the merge queue owns the engine:

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<this file> -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0

S47_MESA_DINER_V2_OUT: the prepared folder (default ~/Assets/mesadinerv2-unreal, with manifest.json). The measured FBX recipe
(fieldintegration/import_recipe.py): FBX (x, y, z) -> UE (x, -y, z). Each slot named after one of the old kit's materials is bound to
that material (/Game/MesaDiner/Materials/M_Mesa_*) when the project has it, else a plain fallback is made beside the meshes; the
shell's own slot gets the Tripo basecolor. Collision: the UCX_ boxes are authored in the FBX, but the legacy FBX path does not bring
them in (farmbuildings/import_assets.py measured this), so as the farm buildings: complex as simple with section collision on LOD 0,
for the floor, use and sight traces. The walker is held by the game's own boxes (S47MesaDinerV2.cpp). No LOD reduction: the
interior parts are a few hundred triangles; the shell gets two (100/50 %). Content/Licensed is ignored by Git.
"""
from pathlib import Path
import json
import os
import sys

import unreal

ROOT = Path(os.environ.get('S47_MESA_DINER_V2_OUT', str(Path.home() / 'Assets/mesadinerv2-unreal')))
os.environ.setdefault('S47_FIELD_REPORT', str(ROOT / 'import-report.json'))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'fieldintegration'))
import import_recipe as R  # noqa: E402

DEST = '/Game/Licensed/Tripo20261115/Diner'


def require(name, condition, detail=None):
    R.report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    R.flush()
    if not condition:
        raise RuntimeError(str((name, detail)))


def bind(row):
    reuse = row.get('reuse')
    if reuse and R.E.does_asset_exist(reuse.split('.')[0]):
        return R.E.load_asset(reuse.split('.')[0])
    return R.material(row, DEST + '/Materials', ROOT)


def main():
    R.check = require
    data = json.loads((ROOT / 'manifest.json').read_text())
    require('plan check in Blender', data.get('plan_check') == 'OK', data.get('plan_check'))
    mats = {m['slot']: bind(m) for m in data['materials']}
    result = []
    for row in data['parts']:
        mesh = R.import_mesh(ROOT / row['fbx'], DEST)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        require(row['name'] + ' material slots', sorted(slots) == sorted(row['slots']), {'got': slots, 'want': row['slots']})
        for i, s in enumerate(slots):
            mesh.set_material(i, mats[s])
        mesh.set_editor_property('allow_cpu_access', False)
        nanite = mesh.get_editor_property('nanite_settings')
        nanite.enabled = False
        mesh.set_editor_property('nanite_settings', nanite)
        hulls = R.S.get_simple_collision_count(mesh)
        body = mesh.get_editor_property('body_setup')
        require(row['name'] + ' body setup', body is not None)
        body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        for section in range(mesh.get_num_sections(0)):
            if not R.S.is_section_collision_enabled(mesh, 0, section):
                R.S.enable_section_collision(mesh, True, 0, section)
        if row['name'] == 'SM_MesaV2_Shell':
            options = unreal.StaticMeshReductionOptions()
            options.set_editor_property('auto_compute_lod_screen_size', False)
            levels = []
            for ratio, screen in ((1., 1.), (.5, .2)):
                setting = unreal.StaticMeshReductionSettings()
                setting.set_editor_property('percent_triangles', ratio)
                setting.set_editor_property('screen_size', screen)
                levels.append(setting)
            options.set_editor_property('reduction_settings', levels)
            require('shell LODs', R.S.set_lods(mesh, options) == 2)
        bounds = mesh.get_bounding_box()
        size = [bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y, bounds.max.z - bounds.min.z]
        want = [v * 100 for v in row['size_m']]
        require(row['name'] + ' size in cm', all(abs(a - b) < 1.0 for a, b in zip(size, want)), {'got': size, 'want': want})
        lo, hi = row['bounds_blender_m']
        # the frame: Blender +Y is Unreal -Y, pivot kept (site origin, or the hinge for D02/D03)
        require(row['name'] + ' frame', abs(bounds.min.x - lo[0] * 100) < 1.0 and abs(bounds.min.y + hi[1] * 100) < 1.0
                and abs(bounds.min.z - lo[2] * 100) < 1.0, {'min': [bounds.min.x, bounds.min.y, bounds.min.z]})
        require(row['name'] + ' saved', R.E.save_loaded_asset(mesh, only_if_is_dirty=False))
        result.append({'name': row['name'], 'mesh': mesh.get_path_name(), 'size_cm': size, 'lods': mesh.get_num_lods(),
                       'triangles': [mesh.get_num_triangles(i) for i in range(mesh.get_num_lods())], 'slots': slots,
                       'simple_hulls': hulls, 'ucx_authored': row['ucx']})
        unreal.log('MESADINERV2 IMPORTED ' + row['name'] + ' ' + mesh.get_path_name())
    (ROOT / 'imported.json').write_text(json.dumps({'dest': DEST, 'assets': result}, indent=2) + '\n')
    unreal.log('MESADINERV2 IMPORT COMPLETE ' + str(len(result)))


if __name__ == '__main__':
    main()
