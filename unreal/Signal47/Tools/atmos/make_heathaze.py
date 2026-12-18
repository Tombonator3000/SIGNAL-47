"""ATMOS-20261119 (Tom, 19 November 2026: «heat haze om dagen ute når det er varmt, kan man lage det?»): the heat shimmer's
post-process material, /Game/Signal47/Look/M_S47HeatHaze, drawn by S47Atmos::StepHeatHaze on its own unbound volume.

One Custom HLSL node: the scene colour is read again a pixel or two off, in rising, wavering bands, where the ground is hot and
far (from about 60 m, whole from 250 m, gone again past 6 km) and near the eye's ground level (within a few metres; the far
mesas and the sky stand clear). Every pixel further than 24 km from the eye (the sky dome, its sun, moon and stars) is returned
exactly as it came in (Tom: «Ikke endre stjernehimmelen punktum»). Parameters (the names S47Atmos sets): Strength (0..1, 0: the
picture as it came in), Pixels (the largest shift at 1080 lines). At Scene Color Before Bloom, so the shimmer is in the HDR picture.
Runs headless like Tools/stationlook: bash Tools/atmos/make_heathaze.sh (through the queue). The material is ours and lives in Git.
"""
import json
import os
import traceback
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
REPORT = Path(os.environ.get('S47_ATMOS_REPORT', '/tmp/s47-heathaze.json'))
FOLDER = '/Game/Signal47/Look'
NAME = 'M_S47HeatHaze'
PATH = FOLDER + '/' + NAME
report = {'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'steps': []}

HLSL = r'''
float3 c0 = Color.rgb;
float d = Depth.r;
// the sky as it came in: the dome is 30 km out, the far land ends at 18 km (centimetres)
if (Strength <= 0.0 || d > 2400000.0) return c0;
// hot ground in the distance: from about 60 m, whole from 250 m, gone again past 3 to 6 km
float k = smoothstep(6000.0, 25000.0, d) * (1.0 - smoothstep(300000.0, 600000.0, d));
// near the ground: within a few metres of the eye's ground (WP camera-relative, cm, z up; the eye about 1.7 m over the ground)
float h = WP.z + 170.0;
k *= 1.0 - smoothstep(250.0, 1200.0, abs(h));
k *= Strength;
if (k < 0.002) return c0;
float s = VS.y / 1080.0;
float2 q = UV * VS / max(s, 0.01);
// rising, wavering bands, drifting a little sideways
float w1 = sin(q.y * 0.27 + T * 6.3 + sin(q.x * 0.031 + T * 0.9) * 2.2);
float w2 = sin(q.y * 0.61 - T * 8.7 + q.x * 0.017 + sin(q.x * 0.07 - T * 1.7));
float2 off = float2(0.35 * w2, 0.8 * w1 + 0.4 * w2) * (Pixels * s * k) / VS;
float2 uvb = ViewportUVToSceneTextureUV(clamp(UV + off, 0.0, 1.0), PPI_PostProcessInput0);
return SceneTextureLookup(uvb, PPI_PostProcessInput0, true).rgb;
'''


def check(name, condition, detail=None):
    report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    unreal.log(('S47ATMOS PASS ' if condition else 'S47ATMOS FAIL ') + name + ('' if detail is None else ' ' + str(detail)))
    return bool(condition)


def expression(mat, cls, x, y, **values):
    node = M.create_material_expression(mat, cls, x, y)
    for key, value in values.items():
        node.set_editor_property(key, value)
    return node


def make():
    if not E.does_directory_exist(FOLDER):
        E.make_directory(FOLDER)
    mat = unreal.load_asset(PATH) if E.does_asset_exist(PATH) else T.create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    M.delete_all_material_expressions(mat)
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property('blendable_location', unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
    mat.set_editor_property('blendable_priority', 0)
    scene = expression(mat, unreal.MaterialExpressionSceneTexture, -900, -300, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    depth = expression(mat, unreal.MaterialExpressionSceneTexture, -900, -180, scene_texture_id=unreal.SceneTextureId.PPI_SCENE_DEPTH)
    uv = expression(mat, unreal.MaterialExpressionScreenPosition, -900, -60)
    tm = expression(mat, unreal.MaterialExpressionTime, -900, 20)
    vs = expression(mat, unreal.MaterialExpressionViewSize, -900, 80)
    wp = expression(mat, unreal.MaterialExpressionWorldPosition, -900, 100,
                    world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    scalars = {'Strength': 0.0, 'Pixels': 1.6}
    params = {}
    y = 200
    for name, v in scalars.items():
        params[name] = expression(mat, unreal.MaterialExpressionScalarParameter, -900, y, parameter_name=name, default_value=float(v))
        y += 90
    order = ['Color', 'Depth', 'UV', 'T', 'VS', 'WP'] + list(scalars)
    inputs = []
    for n in order:
        ci = unreal.CustomInput()
        ci.set_editor_property('input_name', n)
        inputs.append(ci)
    custom = expression(mat, unreal.MaterialExpressionCustom, -400, 0, code=HLSL.strip(), output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                        description='S47 heat haze', inputs=inputs)
    check('scene colour connected', M.connect_material_expressions(scene, 'Color', custom, 'Color'))
    check('scene depth connected', M.connect_material_expressions(depth, 'Color', custom, 'Depth'))
    check('viewport uv connected', M.connect_material_expressions(uv, 'ViewportUV', custom, 'UV'))
    check('time connected', M.connect_material_expressions(tm, '', custom, 'T'))
    check('view size connected', M.connect_material_expressions(vs, '', custom, 'VS'))
    check('camera-relative world position connected', M.connect_material_expressions(wp, '', custom, 'WP'))
    for name, node in params.items():
        check('parameter %s connected' % name, M.connect_material_expressions(node, '', custom, name))
    check('emissive connected', M.connect_material_property(custom, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR))
    M.recompile_material(mat)
    check('saved', E.save_loaded_asset(mat), PATH)
    back = unreal.load_asset(PATH)
    check('domain post process', back.get_editor_property('material_domain') == unreal.MaterialDomain.MD_POST_PROCESS)
    check('location before bloom', back.get_editor_property('blendable_location') == unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
    names = sorted(str(n) for n in M.get_scalar_parameter_names(back))
    check('parameters', set(names) == set(scalars), names)
    report['asset'] = PATH + '.' + NAME


def main():
    try:
        make()
        report['status'] = 'PASS' if all(c['pass'] for c in report['checks']) else 'FAIL'
    except Exception as e:  # noqa: BLE001 - the report carries it
        report['status'] = 'ERROR'
        report['error'] = '%s\n%s' % (e, traceback.format_exc())
        unreal.log_error('S47ATMOS ' + report['error'])
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=1))
    unreal.log('S47ATMOS ' + report['status'] + ' ' + str(REPORT))


main()
