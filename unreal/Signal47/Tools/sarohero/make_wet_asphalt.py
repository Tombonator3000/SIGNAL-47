"""SARO-HERO-20261126: /Game/Licensed/Fab20261116/Asphalt/M_SaroHero_AsphaltWet. Unreal Python.

A copy of M_Fab1116_Asphalt's graph (Tools/fab20261116/import_assets.py asphalt(), the same textures as they are imported: nothing is
reimported and the original material is not touched), with the ground's wet after a shower: Wet 0 is the scan exactly as the original
draws it; toward 1 the tar goes darker and less rough, and water stands in patches (a world-space noise, more of it the wetter):
flat, dark and almost a mirror, so the yard's lamps and the sky lie in it. Content/Licensed is ignored by Git and cooked whole.

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<this file> -unattended -nullrhi -nosplash -NoSound
    (through q.py; S47_SAROHERO_REPORT=<json> takes the report, the report decides, not the exit code)

Parameters: Tint, NormalStrength (as the original); Wet (0), WetDark (.55), WetRough (.22: the scan's roughness times this when soaked),
PuddleRough (.03), PuddleTone (.5: the wet colour times this under standing water), PuddleSize (cm, 300), PuddleAmount (.5: the share of
the lot under water when soaked).
"""
import json
import os
import traceback

import unreal

DEST = '/Game/Licensed/Fab20261116/Asphalt'
NAME = 'M_SaroHero_AsphaltWet'
OWNER = 'S47SaroHero_v1'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = {'status': 'RUNNING', 'asset': DEST + '/' + NAME, 'checks': []}
OUT = os.environ.get('S47_SAROHERO_REPORT', os.path.expanduser('~/scratch-bm/saro-hero-20261126/logs/make_wet_asphalt.json'))


def flush():
    with open(OUT, 'w') as f:
        f.write(json.dumps(REPORT, indent=1) + '\n')


def require(name, condition, detail=None):
    REPORT['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    flush()
    if not condition:
        raise RuntimeError(str((name, detail)))


def node(mat, cls, x, y, **p):
    n = L.create_material_expression(mat, cls, x, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    return n


def wire(a, out, b, pin):
    if not L.connect_material_expressions(a, out, b, pin):
        raise RuntimeError('No such pin: %s %r to %s %r' % (a.get_name(), out, b.get_name(), pin))


def prop(a, out, p):
    if not L.connect_material_property(a, out, p):
        raise RuntimeError('No such property %s from %s %r' % (p, a.get_name(), out))


def custom(mat, x, y, code, inputs, out_type):
    c = node(mat, unreal.MaterialExpressionCustom, x, y)
    c.set_editor_property('code', code)
    c.set_editor_property('output_type', out_type)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    c.set_editor_property('inputs', pins)
    return c


def scalar(mat, x, y, name, value):
    return node(mat, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=value)


# Standing water: three octaves of value noise over the lot (world centimetres over PuddleSize), the share over the threshold the
# wetter it is; nothing at all at Wet 0.
PUDDLE = '''float2 q = WP.xy / max(Size, 1.0);
float2 p = float2(q.x * 0.8 + q.y * 0.6, q.y * 0.8 - q.x * 0.6) + float2(13.7, 4.1);
float n = 0.0, a = 0.5;
for (int i = 0; i < 4; ++i)
{
    float2 ip = floor(p), f = frac(p);
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float h00 = frac(sin(dot(ip, float2(127.1, 311.7))) * 43758.5453);
    float h10 = frac(sin(dot(ip + float2(1.0, 0.0), float2(127.1, 311.7))) * 43758.5453);
    float h01 = frac(sin(dot(ip + float2(0.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
    float h11 = frac(sin(dot(ip + float2(1.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
    n += a * lerp(lerp(h00, h10, f.x), lerp(h01, h11, f.x), f.y);
    // (each octave turned, so the cells' own lines never add up to a straight edge)
    p = float2(p.x * 0.6 + p.y * 0.8, p.y * 0.6 - p.x * 0.8) * 2.03 + float2(17.3, 9.1);
    a *= 0.5;
}
n /= 0.9375;
float w = saturate(Wet);
// the scan's own roughness breaks the water's edge up (the tar's high grain stands out of it)
float thr = lerp(0.80, 0.80 - 0.40 * saturate(Amount * 2.0), w) + (R - 0.5) * 0.04;
return smoothstep(thr - 0.05, thr + 0.11, n) * saturate(w * 4.0);'''


def build():
    paths = {k: DEST + '/T_Fab1116_Asphalt_' + k for k in ('BaseColor', 'Normal', 'Roughness', 'AO')}
    tex = {}
    for k, p in paths.items():
        require('texture ' + k, E.does_asset_exist(p), p)
        tex[k] = E.load_asset(p)
    require('original there', E.does_asset_exist(DEST + '/M_Fab1116_Asphalt'))
    path = DEST + '/' + NAME
    mat = None
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        require('owned', E.get_metadata_tag(mat, 'S47Owner') in (OWNER, '', None), E.get_metadata_tag(mat, 'S47Owner'))
        for previous in list(L.get_material_expressions(mat)):
            L.delete_material_expression(mat, previous)
    else:
        mat = T.create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
    require('material object', isinstance(mat, unreal.Material))
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    span = 200.
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1900, 0)
    xy = node(mat, unreal.MaterialExpressionComponentMask, -1750, 0, r=True, g=True, b=False, a=False)
    wire(wp, '', xy, '')
    uv = node(mat, unreal.MaterialExpressionDivide, -1600, 0, const_b=span)
    wire(xy, '', uv, 'A')
    big = custom(mat, -1600, 150, 'return float2(UV.x * 0.28 - UV.y * 0.96, UV.x * 0.96 + UV.y * 0.28) * 0.31 + float2(0.37, 0.11);', ['UV'],
                 unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    wire(uv, '', big, 'UV')
    colour = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    c1 = node(mat, unreal.MaterialExpressionTextureSample, -1300, -200, texture=tex['BaseColor'], sampler_type=colour)
    wire(uv, '', c1, 'UVs')
    c2 = node(mat, unreal.MaterialExpressionTextureSample, -1300, -50, texture=tex['BaseColor'], sampler_type=colour)
    wire(big, '', c2, 'UVs')
    mix = node(mat, unreal.MaterialExpressionLinearInterpolate, -1050, -150, const_alpha=.33)
    wire(c1, 'RGB', mix, 'A')
    wire(c2, 'RGB', mix, 'B')
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -1050, -300, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    tinted = node(mat, unreal.MaterialExpressionMultiply, -850, -200)
    wire(mix, '', tinted, 'A')
    wire(tint, 'RGB', tinted, 'B')
    n = node(mat, unreal.MaterialExpressionTextureSample, -1300, 100, texture=tex['Normal'], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(uv, '', n, 'UVs')
    flat = node(mat, unreal.MaterialExpressionConstant3Vector, -1100, 250, constant=unreal.LinearColor(0, 0, 1, 0))
    strength = scalar(mat, -1100, 330, 'NormalStrength', .8)
    nl = node(mat, unreal.MaterialExpressionLinearInterpolate, -900, 150)
    wire(flat, '', nl, 'A')
    wire(n, 'RGB', nl, 'B')
    wire(strength, '', nl, 'Alpha')
    r = node(mat, unreal.MaterialExpressionTextureSample, -1300, 400, texture=tex['Roughness'], sampler_type=linear)
    wire(uv, '', r, 'UVs')
    o = node(mat, unreal.MaterialExpressionTextureSample, -1300, 550, texture=tex['AO'], sampler_type=linear)
    wire(uv, '', o, 'UVs')
    # ---- the wet ----
    wet = scalar(mat, -1300, 750, 'Wet', 0.)
    puddle = custom(mat, -1000, 800, PUDDLE, ['WP', 'Wet', 'Size', 'Amount', 'R'], unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    wire(wp, '', puddle, 'WP')
    wire(wet, '', puddle, 'Wet')
    wire(scalar(mat, -1300, 850, 'PuddleSize', 300.), '', puddle, 'Size')
    wire(scalar(mat, -1300, 950, 'PuddleAmount', .5), '', puddle, 'Amount')
    wire(r, 'R', puddle, 'R')
    col = custom(mat, -600, -200, 'float3 c = C * lerp(1.0, Dark, saturate(Wet)); return lerp(c, c * Tone, P);', ['C', 'Wet', 'Dark', 'Tone', 'P'],
                 unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    wire(tinted, '', col, 'C')
    wire(wet, '', col, 'Wet')
    wire(scalar(mat, -850, -60, 'WetDark', .55), '', col, 'Dark')
    wire(scalar(mat, -850, 20, 'PuddleTone', .5), '', col, 'Tone')
    wire(puddle, '', col, 'P')
    prop(col, '', unreal.MaterialProperty.MP_BASE_COLOR)
    rough = custom(mat, -600, 400, 'return lerp(lerp(R, R * K, saturate(Wet)), PR, P);', ['R', 'Wet', 'K', 'PR', 'P'], unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    wire(r, 'R', rough, 'R')
    wire(wet, '', rough, 'Wet')
    wire(scalar(mat, -850, 480, 'WetRough', .22), '', rough, 'K')
    wire(scalar(mat, -850, 560, 'PuddleRough', .03), '', rough, 'PR')
    wire(puddle, '', rough, 'P')
    prop(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    nrm = custom(mat, -600, 150, 'return normalize(lerp(N, float3(0.0, 0.0, 1.0), P));', ['N', 'P'], unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    wire(nl, '', nrm, 'N')
    wire(puddle, '', nrm, 'P')
    prop(nrm, '', unreal.MaterialProperty.MP_NORMAL)
    prop(o, 'R', unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    errors = [str(e) for e in (L.recompile_material(mat) or [])]
    require('compiles', not errors, errors)
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    require('saved', E.save_loaded_asset(mat, only_if_is_dirty=False))


try:
    build()
    REPORT['status'] = 'PASS'
except Exception:
    REPORT['status'] = 'FAIL'
    REPORT['error'] = traceback.format_exc()
flush()
