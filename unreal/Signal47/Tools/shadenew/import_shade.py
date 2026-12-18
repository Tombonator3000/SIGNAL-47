"""SHADE-NEW-20261203: import the prepared V2 Shadow Man as /Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2.

Unreal editor Python (UnrealEditor-Cmd -run=pythonscript, legacy FBX), as Tools/triponpcs/import_assets.py imports the old
TripoNPC figures: the measured fieldintegration recipe for mesh and material, no collision, three LODs, the height checked.
The material is lit, opaque, matte charcoal near-black, set here (a re-import is enough, no new prepare): the baked atlas
desaturated toward neutral and tinted down to a mean linear albedo, low specular, high roughness, metallic 0, emissive 0
(EmissiveFactor black), the normal map at full strength so that ribs and smile still catch a grazing light. The old
SM_Tripo_shadow_man and its M_Tripo_shadow_man are not touched.

    S47_SHADE_DIR=<prepared folder with manifest.json>  (default ~/scratch-bm/shade-new-20261203)
    S47_SHADE_ALBEDO=.004  S47_SHADE_SPECULAR=.1  S47_SHADE_ROUGHNESS=.92  S47_SHADE_DESATURATE=.8  (0 keeps the atlas' hue)

d244 (3 December, installed build): at .035 albedo, specular .3 and roughness .82 he read grey-olive with a sheen in the full
flashlight at 6 m, like a grey visitor; the outline at 12 m against the lit tower was right.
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


def look():
    """The charcoal's parameters, each overridable from the environment."""
    value = lambda key, default: float(os.environ.get(key, default))
    return {'albedo': value('S47_SHADE_ALBEDO', .004), 'specular': value('S47_SHADE_SPECULAR', .1),
            'roughness': value('S47_SHADE_ROUGHNESS', .92), 'desaturate': value('S47_SHADE_DESATURATE', .8)}


def charcoal(row, params):
    """The manifest's material row with the look set: the tint brings the atlas' measured mean down to the albedo wanted."""
    mat = dict(row['material'])
    mean = float(row.get('base_color_mean_linear') or .011)
    tint = min(1., params['albedo'] / max(mean, 1e-5))
    mat.update({'texture_tint_linear': [tint, tint, tint], 'specular': params['specular'], 'roughness': params['roughness'],
                'metallic': 0, 'normal_strength': 1., 'emission_strength': 0, 'emission': [0, 0, 0, 1]})
    return mat, tint


def desaturate(material, fraction):
    """Put a Desaturation between the tinted atlas and Base Color (the recipe has no such step)."""
    if fraction <= 0:
        return False
    source = R.M.get_material_property_input_node(material, unreal.MaterialProperty.MP_BASE_COLOR)
    require('base colour input to desaturate', source is not None)
    node = R.expression(material, unreal.MaterialExpressionDesaturation)
    amount = R.expression(material, unreal.MaterialExpressionScalarParameter, parameter_name='Desaturate', default_value=float(fraction))
    output = R.M.get_material_property_input_node_output_name(material, unreal.MaterialProperty.MP_BASE_COLOR)
    require('desaturation input', R.M.connect_material_expressions(source, output, node, ''))
    require('desaturation fraction', R.M.connect_material_expressions(amount, '', node, 'Fraction'))
    require('desaturated base colour', R.M.connect_material_property(node, '', unreal.MaterialProperty.MP_BASE_COLOR))
    errors = list(R.M.recompile_material(material))
    require('charcoal material compiles', not errors, errors)
    require('charcoal material saved', R.E.save_loaded_asset(material))
    return True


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
    params = look()
    require('charcoal parameters in range', 0 < params['albedo'] <= .05 and 0 <= params['specular'] <= .5
            and .5 <= params['roughness'] <= 1 and 0 <= params['desaturate'] <= 1, params)
    mat_row, tint = charcoal(row, params)
    material = R.material(mat_row, DEST + '/Materials', ROOT)
    require('charcoal is not emissive', all(v == 0 for v in mat_row['emission'][:3]) and mat_row['emission_strength'] == 0)
    desaturated = desaturate(material, params['desaturate'])
    unreal.log('SHADE NEW LOOK ' + json.dumps(dict(params, tint=tint, desaturated=desaturated)))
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
              'look': dict(params, tint=tint, desaturated=desaturated),
              'bounds_cm': [[bounds.min.x, bounds.min.y, bounds.min.z], [bounds.max.x, bounds.max.y, bounds.max.z]],
              'lods': R.S.get_lod_count(mesh), 'triangles_blender': row['triangles']}
    (ROOT / 'imported.json').write_text(json.dumps(result, indent=2) + '\n')
    unreal.log('SHADE NEW IMPORTED ' + json.dumps(result))


if __name__ == '__main__':
    main()
