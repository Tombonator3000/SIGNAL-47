"""PHOTO86-20261120 (Tom, 20 November 2026: a game picture -> GPT's 1986 film photograph of the same framing -> the game moved toward
it): the day grade's material, /Game/Signal47/Look/M_Photo86, drawn by FS47Photo86 (S47Photo86.cpp) on a volume of its own.

Like M_StationLook (Tools/stationlook/make_look.py) it runs at Scene Color After Tonemapping, after M_WebTone: one Custom HLSL node,
the values as material parameters (S47Photo86.cpp's table sets them; photo86.py holds the same lines in numpy for the offline fit):
  Amount (0..1: 0 returns the picture exactly as it came in; the code fades it out with the daylight and removes the blendable at 0,
  so the night and its star sky are never drawn through this material), Gain (rgb white balance), ToneA/ToneB (the print's tone curve on
  luminance: five knots at 0, .25, .5, .75, 1, a Catmull-Rom spline; knot 0 is the film base, added neutral), Saturation,
  SkyGamma/SkySaturation/SkyTint (the day sky dome only, everything further than 24 km: deeper and bluer, white clouds kept),
  GreenHue/GreenSaturation/GreenGain (green-dominant pixels, the plants: toward dusty olive), Grain (fine film grain).
PLAY-1126-13 (Tom, 26 Nov 2026: beige "double exposure" ghosts of lamp posts, roof edges and the mountains' edge in Bodycam by day): the
sky/land split read the depth under the pixel, but Bodycam's picture (M_WebTone, film_tone.hlsl sc()) is bent by its barrel lens before
this pass, so the split lay where the land would be without the lens: land graded as sky and sky as land in a band along every
silhouette, wider toward the corners. With BodyBend 1 the split reads the depth where the lens took the pixel from (the same sum as
sc(): MPC_Body's BodyLens and BodyCam, MPC_Web's PictureMode, Vhs, PictureStrength, PictureCalm). BodyBend 0 (the material's default):
the split exactly as before. S47_P86_NAME=M_Photo86Body builds the copy FS47Photo86 draws with s47.look.Photo86.BodyBend 1; M_Photo86
itself stays as it is in Git.
Runs headless: bash Tools/photo86/make_photo86.sh (through the queue). The material is ours and lives in Git.
"""
import json
import os
import traceback
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
REPORT = Path(os.environ.get('S47_P86_REPORT', '/tmp/s47-photo86.json'))
FOLDER = '/Game/Signal47/Look'
NAME = os.environ.get('S47_P86_NAME', 'M_Photo86')
PATH = FOLDER + '/' + NAME
report = {'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'steps': []}

HLSL = r'''
if (Amount <= 0.0) return Color.rgb;
float3 LW = float3(0.299, 0.587, 0.114);
float3 c0 = saturate(Color.rgb);
float3 x = c0 * Gain.rgb;
// the print's tone on luminance: Catmull-Rom through five knots at 0, .25, .5, .75, 1 (ToneA.rgb, ToneB.rg); knot 0 is the film base
float k[7];
k[1] = ToneA.r; k[2] = ToneA.g; k[3] = ToneA.b; k[4] = ToneB.r; k[5] = ToneB.g;
k[0] = 2.0 * k[1] - k[2]; k[6] = 2.0 * k[5] - k[4];
float L = max(dot(x, LW), 0.0001);
float u = saturate(L) * 4.0;
int i = min(int(u), 3);
float t = u - float(i);
float p0 = k[i], p1 = k[i + 1], p2 = k[i + 2], p3 = k[i + 3];
float Lc = 0.5 * (2.0 * p1 + (p2 - p0) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t * t + (3.0 * p1 - p0 - 3.0 * p2 + p3) * t * t * t);
float Lb = max(Lc - k[1], 0.0);
x = x * (Lb / L);
x = Lb + (x - Lb) * Saturation + k[1];
bool sky = length(WP) > 2400000.0;
// PLAY-1126-13: Bodycam's barrel lens (film_tone.hlsl sc()): the depth where the lens took this pixel from
[branch] if (BodyBend > 0.5 && Mode > 4.5 && Vhs > 0.00001) {
  float gate = saturate(Lens.z) * saturate(Strength);
  float bend = max(Lens.x, 0.0) * gate;
  [branch] if (gate > 0.0) {
    float2 vsz = max(View.ViewSizeAndInvSize.xy, 1.0);
    float aspect = vsz.x / vsz.y;
    float2 pan = clamp(Cam.yz, -6.0, 6.0) * float2(0.004, 0.003) * (1.0 - saturate(Calm)) * gate;
    float2 pc = (UV - 0.5) * float2(aspect, 1.0);
    float2 at = 0.5 + (UV - 0.5) * (1.0 + bend * dot(pc, pc)) / (1.0 + bend * 0.25 * (aspect * aspect + 1.0));
    at += pan * (UV.y - 0.5);
    float2 he = View.ViewSizeAndInvSize.zw * 0.5;
    float dz = SceneTextureLookup(ViewportUVToBufferUV(clamp(at, he, 1.0 - he)), 1, false).r;
    float2 tv = (at * 2.0 - 1.0) * float2(View.ClipToView[0][0], View.ClipToView[1][1]);
    sky = dz * sqrt(1.0 + dot(tv, tv)) > 2400000.0;
  }
}
if (!sky) {
  // the plants' green to dusty olive: green-dominant pixels only
  float wg = smoothstep(0.04, 0.22, (x.g - max(x.r, x.b)) / max(x.g, 0.0001));
  float lg = dot(x, LW);
  float3 ol = float3(x.r + (x.g - x.r) * GreenHue, x.g, x.b);
  float lo = dot(ol, LW);
  ol = lo + (ol - lo) * GreenSaturation;
  ol *= lg / max(lo, 0.00001) * GreenGain;
  x = lerp(x, ol, wg);
} else {
  // the day sky: deeper (a gamma, white clouds stay white), more colour, bluer where it is not cloud
  float3 s = saturate(x);
  float ls = max(dot(s, LW), 0.00001);
  float l2 = pow(ls, SkyGamma);
  float3 s2 = s * (l2 / ls);
  s2 = l2 + (s2 - l2) * SkySaturation;
  x = s2 * (1.0 + (SkyTint.rgb - 1.0) * (1.0 - l2));
}
x = saturate(x);
// fine film grain: a hash per pixel block, a new one 24 times a second, a little more in the midtones' dark side
float2 px = floor(UV * VS / 1.5);
float f = floor(T * 24.0);
float n = frac(sin(dot(px + f * 7.13, float2(12.9898, 78.233))) * 43758.5453);
float n2 = frac(sin(dot(px + f * 3.71 + 11.0, float2(26.651, 59.149))) * 23421.631);
float lx = dot(x, LW);
x += (n + n2 - 1.0) * 0.5 * Grain * 0.09 * (0.45 + 0.55 * (1.0 - lx));
return lerp(c0, saturate(x), saturate(Amount));
'''


def check(name, condition, detail=None):
    report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    unreal.log(('S47PHOTO86 PASS ' if condition else 'S47PHOTO86 FAIL ') + name + ('' if detail is None else ' ' + str(detail)))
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
    mat.set_editor_property('blendable_location', unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    mat.set_editor_property('blendable_priority', -1)   # before M_StationLook (0): the shop's own look grades the day picture
    scene = expression(mat, unreal.MaterialExpressionSceneTexture, -900, -200, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    uv = expression(mat, unreal.MaterialExpressionScreenPosition, -900, -60)
    tm = expression(mat, unreal.MaterialExpressionTime, -900, 20)
    vs = expression(mat, unreal.MaterialExpressionViewSize, -900, 80)
    wp = expression(mat, unreal.MaterialExpressionWorldPosition, -900, 100,
                    world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    # (every default is neutral: Amount 0 returns the picture as it came in)
    scalars = {'Amount': 0.0, 'Saturation': 1.0, 'SkyGamma': 1.0, 'SkySaturation': 1.0, 'GreenHue': 0.0, 'GreenSaturation': 1.0, 'GreenGain': 1.0, 'Grain': 0.0, 'BodyBend': 0.0}
    vectors = {'Gain': (1, 1, 1, 1), 'ToneA': (0, .25, .5, 1), 'ToneB': (.75, 1, 0, 1), 'SkyTint': (1, 1, 1, 1)}
    params = {}
    y = 120
    for name, v in scalars.items():
        params[name] = expression(mat, unreal.MaterialExpressionScalarParameter, -900, y, parameter_name=name, default_value=float(v))
        y += 90
    for name, v in vectors.items():
        params[name] = expression(mat, unreal.MaterialExpressionVectorParameter, -900, y, parameter_name=name, default_value=unreal.LinearColor(*v))
        y += 110
    # PLAY-1126-13: the picture collections' values the lens is made of, and a scene depth node (SceneTextureLookup needs one)
    web = unreal.load_asset('/Game/Web/Base/MPC_Web')
    body = unreal.load_asset('/Game/Web/Base/MPC_Body')
    check('picture collections', web is not None and body is not None)
    shared = (('Mode', web, 'PictureMode'), ('Vhs', web, 'Vhs'), ('Strength', web, 'PictureStrength'), ('Calm', web, 'PictureCalm'), ('Lens', body, 'BodyLens'), ('Cam', body, 'BodyCam'))
    depth = expression(mat, unreal.MaterialExpressionSceneTexture, -1200, -200, scene_texture_id=unreal.SceneTextureId.PPI_SCENE_DEPTH)
    order = ['Color', 'UV', 'T', 'VS', 'WP'] + list(scalars) + list(vectors) + [s[0] for s in shared] + ['Depth']
    own = list(scalars) + list(vectors)
    inputs = []
    for n in order:   # (unreal.CustomInput takes no arguments in its constructor)
        ci = unreal.CustomInput()
        ci.set_editor_property('input_name', n)
        inputs.append(ci)
    custom = expression(mat, unreal.MaterialExpressionCustom, -400, 0, code=HLSL.strip(), output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                        description='S47 photo86 day grade', inputs=inputs)
    check('scene colour connected', M.connect_material_expressions(scene, 'Color', custom, 'Color'))
    check('viewport uv connected', M.connect_material_expressions(uv, 'ViewportUV', custom, 'UV'))
    check('time connected', M.connect_material_expressions(tm, '', custom, 'T'))
    check('view size connected', M.connect_material_expressions(vs, '', custom, 'VS'))
    check('camera-relative world position connected', M.connect_material_expressions(wp, '', custom, 'WP'))
    for name, node in params.items():
        check('parameter %s connected' % name, M.connect_material_expressions(node, '', custom, name))
    for k, (pin, coll, name) in enumerate(shared):
        e = expression(mat, unreal.MaterialExpressionCollectionParameter, -1200, 100 + k * 120)
        e.set_editor_property('collection', coll)
        e.set_editor_property('parameter_name', name)
        check('collection value %s connected' % name, M.connect_material_expressions(e, '', custom, pin))
    check('scene depth connected', M.connect_material_expressions(depth, 'Color', custom, 'Depth'))
    check('emissive connected', M.connect_material_property(custom, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR))
    M.recompile_material(mat)
    check('saved', E.save_loaded_asset(mat), PATH)
    back = unreal.load_asset(PATH)
    check('domain post process', back.get_editor_property('material_domain') == unreal.MaterialDomain.MD_POST_PROCESS)
    check('location after tonemapping', back.get_editor_property('blendable_location') == unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    names = sorted(str(n) for n in M.get_scalar_parameter_names(back)) + sorted(str(n) for n in M.get_vector_parameter_names(back))
    check('parameters', set(names) == set(own), names)
    report['asset'] = PATH + '.' + NAME


def main():
    try:
        make()
        report['status'] = 'PASS' if all(c['pass'] for c in report['checks']) else 'FAIL'
    except Exception as e:  # noqa: BLE001 - the report carries it
        report['status'] = 'ERROR'
        report['error'] = '%s\n%s' % (e, traceback.format_exc())
        unreal.log_error('S47PHOTO86 ' + report['error'])
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=1))
    unreal.log('S47PHOTO86 ' + report['status'] + ' ' + str(REPORT))


main()
