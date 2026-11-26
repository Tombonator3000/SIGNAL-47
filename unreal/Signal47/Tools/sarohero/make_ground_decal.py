"""SARO-HERO-20261126, round 6: /Game/Signal47/Look/M_SaroHero_GroundDecal. Unreal Python.

A deferred decal of one flat colour with a ragged, soft outline and no texture (ours, in Git): FS47SaroHero::Dress (S47SaroHeroDress.cpp)
lays it as damp earth in soft patches over the bare ground round SARO's lots (the ground a shade darker and matte) and as tongues of
the ground's dust over the asphalt's edge (the hard line broken up).

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<this file> -unattended -nullrhi -nosplash -NoSound
    (through q.py: make_ground_decal.sh; S47_SAROHERO_REPORT=<json> takes the report, the report decides, not the exit code)

Parameters: Color, Opacity (the most it covers), Roughness, Size (cm: the outline's noise), Break (0: a soft disc; 1: ragged tongues),
Soft (0..1: where the disc starts to fall off toward the decal's rim).
"""
import json
import os
import traceback

import unreal

DEST = '/Game/Signal47/Look'
NAME = 'M_SaroHero_GroundDecal'
OWNER = 'S47SaroHero_v1'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = {'status': 'RUNNING', 'asset': DEST + '/' + NAME, 'checks': []}
OUT = os.environ.get('S47_SAROHERO_REPORT', os.path.expanduser('~/scratch-bm/saro-hero-20261126/logs/make_ground_decal.json'))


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


# x: the cover 0..1, y: a second noise for the colour. Three octaves of value noise in world centimetres over Size; the decal's own
# disc (UV 0..1 across its box) falls from Soft to the rim, and the noise eats into it by Break.
MASK = '''float2 p = WP.xy / max(Size, 1.0) + float2(3.7, 9.2);
float n = 0.0, a = 0.5, n2 = 0.0;
for (int i = 0; i < 3; ++i)
{
    float2 ip = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    float h00 = frac(sin(dot(ip, float2(127.1, 311.7))) * 43758.5453);
    float h10 = frac(sin(dot(ip + float2(1.0, 0.0), float2(127.1, 311.7))) * 43758.5453);
    float h01 = frac(sin(dot(ip + float2(0.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
    float h11 = frac(sin(dot(ip + float2(1.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
    float v = lerp(lerp(h00, h10, f.x), lerp(h01, h11, f.x), f.y);
    n += a * v;
    if (i == 1) n2 = v;
    p = float2(p.x * 0.6 + p.y * 0.8, p.y * 0.6 - p.x * 0.8) * 2.07 + float2(17.3, 9.1);
    a *= 0.5;
}
n /= 0.875;
float r = saturate(length(UV - 0.5) * 2.0);
float fall = 1.0 - smoothstep(saturate(Soft), 1.0, r);
float ragged = smoothstep(0.30, 0.62, fall * 2.0 * n);
return float2(lerp(fall, ragged, saturate(Break)), n2);'''


def build():
    path = DEST + '/' + NAME
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        require('owned', E.get_metadata_tag(mat, 'S47Owner') in (OWNER, '', None), E.get_metadata_tag(mat, 'S47Owner'))
        for previous in list(L.get_material_expressions(mat)):
            L.delete_material_expression(mat, previous)
    else:
        mat = T.create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
    require('material object', isinstance(mat, unreal.Material))
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1200, 0)
    uv = node(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 150)
    mask = custom(mat, -800, 0, MASK, ['WP', 'UV', 'Size', 'Break', 'Soft'], unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    wire(wp, '', mask, 'WP')
    wire(uv, '', mask, 'UV')
    wire(scalar(mat, -1200, 300, 'Size', 300.), '', mask, 'Size')
    wire(scalar(mat, -1200, 400, 'Break', .5), '', mask, 'Break')
    wire(scalar(mat, -1200, 500, 'Soft', .2), '', mask, 'Soft')
    colour = node(mat, unreal.MaterialExpressionVectorParameter, -800, -250, parameter_name='Color', default_value=unreal.LinearColor(.1, .08, .06, 1))
    col = custom(mat, -450, -200, 'return C * (0.86 + 0.28 * M.y);', ['C', 'M'], unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    wire(colour, 'RGB', col, 'C')
    wire(mask, '', col, 'M')
    prop(col, '', unreal.MaterialProperty.MP_BASE_COLOR)
    prop(scalar(mat, -450, 100, 'Roughness', .92), '', unreal.MaterialProperty.MP_ROUGHNESS)
    op = custom(mat, -450, 250, 'return saturate(M.x * O);', ['M', 'O'], unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    wire(mask, '', op, 'M')
    wire(scalar(mat, -800, 350, 'Opacity', .5), '', op, 'O')
    prop(op, '', unreal.MaterialProperty.MP_OPACITY)
    errors = [str(e) for e in (L.recompile_material(mat) or [])]
    require('compiles', not errors, errors)
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    require('saved', E.save_loaded_asset(mat, only_if_is_dirty=False))
    back = E.load_asset(path)
    require('domain decal', back.get_editor_property('material_domain') == unreal.MaterialDomain.MD_DEFERRED_DECAL)
    names = sorted(str(n) for n in L.get_scalar_parameter_names(back)) + sorted(str(n) for n in L.get_vector_parameter_names(back))
    require('parameters', set(names) == {'Size', 'Break', 'Soft', 'Roughness', 'Opacity', 'Color'}, names)


try:
    build()
    REPORT['status'] = 'PASS'
except Exception:
    REPORT['status'] = 'FAIL'
    REPORT['error'] = traceback.format_exc()
flush()
