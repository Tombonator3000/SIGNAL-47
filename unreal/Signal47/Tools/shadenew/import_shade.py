"""SHADE-NEW-20261203: import the prepared V2 Shadow Man as /Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2.

Unreal editor Python (UnrealEditor-Cmd -run=pythonscript, legacy FBX), as Tools/triponpcs/import_assets.py imports the old
TripoNPC figures: the measured fieldintegration recipe for mesh and material, no collision, three LODs, the height checked.
The material is lit, opaque, matte charcoal: the baked atlas times a tint that brings it to charcoal, roughness .82, metallic 0,
emissive 0 (EmissiveFactor black). The old SM_Tripo_shadow_man and its M_Tripo_shadow_man are not touched.

    S47_SHADE_DIR=<prepared folder with manifest.json>  (default ~/scratch-bm/shade-new-20261203)
"""
from pathlib import Path
import json
import os
import sys

import unreal

ROOT = Path(os.environ.get('S47_SHADE_DIR', str(Path.home() / 'scratch-bm/shade-new-20261203')))
DEST = '/Game/Licensed/TripoNPC'
OLD = DEST + '/SM_Tripo_shadow_man'
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'fieldintegration'))
import import_recipe as R  # noqa: E402


def require(name, condition, detail=None):
    if not condition:
        raise RuntimeError(str((name, detail)))


def main():
    R.check = require
    require('legacy FBX importer', unreal.SystemLibrary.get_console_variable_int_value('Interchange.FeatureFlags.Import.FBX') == 0,
            'run with -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0')
    row = json.loads((ROOT / 'manifest.json').read_text())['assets'][0]
    require('manifest row', row['name'] == 'SM_Tripo_shadow_man_v2', row['name'])
    old_before = R.E.does_asset_exist(OLD)
    material = R.material(row['material'], DEST + '/Materials', ROOT)
    require('charcoal is not emissive', all(v == 0 for v in row['material']['emission'][:3]) and row['material']['emission_strength'] == 0)
    mesh = R.import_mesh(ROOT / row['fbx'], DEST)
    mesh.set_material(0, material)
    mesh.set_editor_property('allow_cpu_access', False)
    mesh.set_editor_property('support_ray_tracing', True)
    body = mesh.get_editor_property('body_setup')
    if body:
        instance = body.get_editor_property('default_instance')
        instance.set_editor_property('collision_profile_name', 'NoCollision')
        body.set_editor_property('default_instance', instance)
    options = unreal.StaticMeshReductionOptions()
    options.set_editor_property('auto_compute_lod_screen_size', False)
    levels = []
    for ratio, screen in ((1., 1.), (.45, .25), (.15, .07)):
        setting = unreal.StaticMeshReductionSettings()
        setting.set_editor_property('percent_triangles', ratio)
        setting.set_editor_property('screen_size', screen)
        levels.append(setting)
    options.set_editor_property('reduction_settings', levels)
    require('LODs', R.S.set_lods(mesh, options))
    bounds = mesh.get_bounding_box()
    height = bounds.max.z - bounds.min.z
    require('expected height', abs(height - row['height_m'] * 100) < .5, (height, row['height_m']))
    require('foot pivot', abs(bounds.min.z) < .5, bounds.min.z)
    # The game frames the shade by the old figure's height: the new one within 3 percent of it, read from the old asset itself.
    old_mesh = R.E.load_asset(OLD)
    require('old figure to measure against', isinstance(old_mesh, unreal.StaticMesh), OLD)
    old_box = old_mesh.get_bounding_box()
    old_height = old_box.max.z - old_box.min.z
    require('as tall as the old figure (3%)', abs(height - old_height) <= .03 * old_height, (height, old_height))
    # Blender -Y forward lands on UE +Y (the old figure's way). Only a hint: toes and face out in front of heels and back.
    if not bounds.max.y > -bounds.min.y:
        unreal.log_warning('SHADE NEW: more of him behind the pivot than in front; check that he faces +Y (%.1f, %.1f)' % (bounds.min.y, bounds.max.y))
    require('saved', R.E.save_loaded_asset(mesh, only_if_is_dirty=False))
    require('the old figure is untouched', R.E.does_asset_exist(OLD) == old_before)
    result = {'mesh': mesh.get_path_name(), 'material': material.get_path_name(), 'height_cm': height, 'old_height_cm': old_height,
              'bounds_cm': [[bounds.min.x, bounds.min.y, bounds.min.z], [bounds.max.x, bounds.max.y, bounds.max.z]],
              'lods': R.S.get_lod_count(mesh), 'triangles_blender': row['triangles']}
    (ROOT / 'imported.json').write_text(json.dumps(result, indent=2) + '\n')
    unreal.log('SHADE NEW IMPORTED ' + json.dumps(result))


if __name__ == '__main__':
    main()
