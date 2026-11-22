"""UE Python: the AnyMachine dish (four FBX parts + LOD1, two baked 2K atlases) to /Game/RadioArray/AnyDish.

Run by import.sh (UnrealEditor-Cmd -run=pythonscript, legacy FBX importer, nullrhi). It reuses the radio
array's measured importer (Tools/radioarray/import_assets.py: the asymmetric axis probe, import_mesh and
material) through runpy with S47_RADIOARRAY_ONLY=probe, so the coordinate policy is the array's own:
Blender (x, y, z) m -> UE (x, -y, z) cm. Writes only /Game/RadioArray/AnyDish (and re-imports the probe).
"""
import json
import os
import runpy
import traceback
from pathlib import Path

import unreal

SRC = Path(os.environ.get('ANYDISH_OUT', str(Path.home() / 'scratch-bm/anymachine-dish')))
PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
RADIOARRAY = PROJECT / 'Tools/radioarray/import_assets.py'
DEST = '/Game/RadioArray/AnyDish'
REPORT = Path(os.environ.get('ANYDISH_REPORT', str(SRC / 'reports/unreal-import.json')))
LOD1_SCREEN = float(os.environ.get('ANYDISH_LOD1_SCREEN', '0.15'))
PARTS = ['SM_AnyDish_Base', 'SM_AnyDish_Azimuth', 'SM_AnyDish_Elevation', 'SM_AnyDish_Dish']
report = {'engine': unreal.SystemLibrary.get_engine_version(), 'source': str(SRC), 'checks': [], 'meshes': [], 'status': 'INCOMPLETE'}


def write():
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=2))


def check(name, ok, detail=None):
    report['checks'].append({'name': name, 'pass': bool(ok), 'detail': detail})
    write()
    if not ok:
        raise AssertionError((name, detail))


try:
    manifest = json.loads((SRC / 'exports/manifest.json').read_text())
    check('manifest has 8 meshes', len(manifest['meshes']) == 8, list(manifest['meshes']))
    for name in PARTS:
        for n in (name, name + '_LOD1'):
            check(n + ' FBX exists', (SRC / 'exports' / (n + '.fbx')).is_file())
    # the radio array importer, probe only: its module code imports the asymmetric probe and checks it
    os.environ['S47_RADIOARRAY_ONLY'] = 'probe'
    os.environ['S47_RADIOARRAY_REPORT'] = str(REPORT.with_name('unreal-import-probe.json'))
    bridge = runpy.run_path(str(RADIOARRAY))
    probe = json.loads(REPORT.with_name('unreal-import-probe.json').read_text())
    check('radio array axis probe PASS', probe.get('status') == 'PASS' and not probe.get('meshes'), probe.get('axis_probe_center_cm'))
    bridge['material'].__globals__['check'] = check
    bridge['import_mesh'].__globals__['check'] = check
    E, M, S = bridge['E'], bridge['M'], bridge['S']

    mats = {}
    for atlas in ('Dish', 'Mech'):
        tex = manifest['textures'][atlas]
        row = {'name': 'M_AnyDish_' + atlas, 'base_color_linear': [0.5, 0.5, 0.5, 1], 'metallic': 0.0, 'roughness': 0.6,
               'textures': {'base_color': tex['BC'], 'normal': tex['N_DX'], 'roughness': tex['R']}}
        mat = bridge['material'](row, DEST + '/Materials', SRC)
        # 27 instances per part: the material must be compiled for instanced static meshes in the cooked game
        mat.set_editor_property('used_with_instanced_static_meshes', True)
        errors = list(M.recompile_material(mat))
        check(row['name'] + ' compiles for ISM', not errors, errors)
        E.save_loaded_asset(mat)
        mats[row['name']] = mat

    for name in PARTS:
        row0, row1 = manifest['meshes'][name], manifest['meshes'][name + '_LOD1']
        mesh = bridge['import_mesh'](SRC / 'exports' / (name + '.fbx'), DEST)
        slots = list(mesh.get_editor_property('static_materials'))
        check(name + ' one material slot', len(slots) == 1, len(slots))
        slot_name = str(slots[0].get_editor_property('material_slot_name'))
        check(name + ' slot is its atlas material', slot_name in mats, slot_name)
        mesh.set_material(0, mats[slot_name])
        check(name + ' LOD1', S.import_lod(mesh, 1, str(SRC / 'exports' / (name + '_LOD1.fbx'))) == 1)
        check(name + ' explicit LOD screen sizes', S.set_lod_screen_sizes(mesh, [1.0, LOD1_SCREEN]))
        settings = mesh.get_editor_property('nanite_settings')
        settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        body = mesh.get_editor_property('body_setup')
        if body:
            body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        E.save_loaded_asset(mesh)
        b = mesh.get_bounds()
        lo, hi = row0['bounds_local_m']
        want_size = [(hi[0] - lo[0]) * 100, (hi[1] - lo[1]) * 100, (hi[2] - lo[2]) * 100]
        want_centre = [(hi[0] + lo[0]) * 50, -(hi[1] + lo[1]) * 50, (hi[2] + lo[2]) * 50]
        got = {'name': name, 'asset': mesh.get_path_name(), 'lod_count': S.get_lod_count(mesh),
               'triangles': [mesh.get_num_triangles(i) for i in range(S.get_lod_count(mesh))],
               'center_cm': [b.origin.x, b.origin.y, b.origin.z], 'size_cm': [2 * b.box_extent.x, 2 * b.box_extent.y, 2 * b.box_extent.z],
               'screen_sizes': list(S.get_lod_screen_sizes(mesh)), 'material': mats[slot_name].get_path_name()}
        report['meshes'].append(got)
        check(name + ' two LODs', got['lod_count'] == 2, got['lod_count'])
        # bounds are measured to the cm: (x, -y, z) * 100 of the Blender contract (FBX -> UE policy)
        check(name + ' size cm', max(abs(a - c) for a, c in zip(got['size_cm'], want_size)) < 1.0, [got['size_cm'], want_size])
        check(name + ' centre cm (x,-y,z)', max(abs(a - c) for a, c in zip(got['center_cm'], want_centre)) < 1.0, [got['center_cm'], want_centre])
    report['status'] = 'PASS'
    write()
    unreal.log('ANYDISH IMPORT PASS')
except Exception:
    report['status'] = 'FAIL'
    report['error'] = traceback.format_exc()
    write()
    raise
