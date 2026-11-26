"""Tom's owned FAB building surfaces (prepare.py) into /Game/Licensed/Fab20261126, plus ONE stucco family. Unreal Python.

Run through the engine queue against the main project (editor closed, no game of yours, no other engine job):
    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
      ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=<this file> -unattended -nop4 -nosplash -NullRHI -NoSound
Everything lands in Content/Licensed (ignored by Git; the Fab licence). Report: <OUT>/import-report.json, status PASS_FAB1126.

- Surfaces/T_Fab1126_<Role>_{BaseColor,Normal,ORH}: 2K, colour sRGB, DirectX normal (TC_NORMALMAP, no flip), ORH = AO/roughness/height masks.
- Materials/M_Fab1126_Stucco: the stucco family's master (base 512 px/m = 4 m per 2K tile, a second less-repeating colour sample, and a
  detail normal at 1024 px/m = 2 m per 2K tile). Textures: OldStucco base, Stucco detail normal (the scan is 0.35 m wide; laid at 2 m it
  is a coarse grain; DetailScale changes that).
- Materials/MI_Fab1126_Stucco_{Sun,Sand,Green}: palette tints (FARGEDESIGN #D8CBB0, #C4A77D, #596B5B), tint = target / the scan's mean.
- Surfaces/MI_Fab1126_<Role>: the other surfaces on the project's M_TR_Surface (UVScale = 1/tile_m, TextureAmount 1).
"""
from pathlib import Path
import importlib.util
import json
import os
import traceback

import unreal

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('S47_FAB_OUT', str(Path.home() / 'Assets/fab-20261126')))
DEST = '/Game/Licensed/Fab20261126'
OWNER = 'S47Fab1126_v1'
TR_SURFACE = '/Game/TownRemodel/_Look/M_TR_Surface'


def tool(name):
    for root in (os.environ.get('S47_TOOLS'), HERE.parent, Path.home() / 'SIGNAL-47/unreal/Signal47/Tools'):
        if root and any((Path(root) / name).glob('*.py')):
            return Path(root) / name
    raise FileNotFoundError(name)


spec = importlib.util.spec_from_file_location('fab1116_import_assets', tool('fab20261116') / 'import_assets.py')
F16 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(F16)
REPORT = {'status': 'RUNNING', 'dest': DEST, 'checks': [], 'parts': {}}


def flush():
    (ROOT / 'import-report.json').write_text(json.dumps(REPORT, indent=1, ensure_ascii=False) + '\n')


F16.DEST, F16.OWNER, F16.ROOT, F16.REPORT, F16.flush = DEST, OWNER, ROOT, REPORT, flush
E, L, T, TC = F16.E, F16.L, F16.T, F16.TC
require, node, wire, prop = F16.require, F16.node, F16.wire, F16.prop
MS = unreal.MaterialSamplerType

# Tile size (m) per role = 2K px / tile. Stucco family per ART_BIBLE section 3: base 512 px/m, detail 1024 px/m.
TILE_M = {'OldStucco': 4.0, 'Stucco': 2.0, 'OldPlaster': 4.0, 'CrackedPlaster': 4.0, 'CinderBlocks': 2.0, 'ConcreteWall': 2.0,
          'ConcreteSlab': 2.0, 'CorrugatedMetal': 2.0, 'PaintedPlanks': 2.0, 'FlakyPlanks': 2.0}
PALETTE = {'Sun': '#D8CBB0', 'Sand': '#C4A77D', 'Green': '#596B5B'}


def srgb_to_linear(h):
    v = [int(h[i:i + 2], 16) / 255. for i in (1, 3, 5)]
    return [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in v]


def surfaces(m):
    out = REPORT['parts'].setdefault('surfaces', {})
    src = ROOT / 'prepared/surfaces'
    for role, row in m['surfaces'].items():
        files = row['files']
        got = {'BaseColor': F16.texture(src / files['BaseColor'], 'Surfaces', 'T_Fab1126_%s_BaseColor' % role, True, TC.TC_DEFAULT),
               'Normal': F16.texture(src / files['Normal'], 'Surfaces', 'T_Fab1126_%s_Normal' % role, False, TC.TC_NORMALMAP),
               'ORH': F16.texture(src / files['ORH'], 'Surfaces', 'T_Fab1126_%s_ORH' % role, False, TC.TC_MASKS)}
        for t in got.values():
            t.set_editor_property('address_x', unreal.TextureAddress.TA_WRAP)
            t.set_editor_property('address_y', unreal.TextureAddress.TA_WRAP)
            require('saved ' + t.get_name(), E.save_loaded_asset(t, only_if_is_dirty=False))
        out[role] = {k: v.get_path_name() for k, v in got.items()}
        out[role].update(span_m=row['span_m'], tile_m=TILE_M[role], px_per_m=round(2048 / TILE_M[role]))


def tex(role, kind):
    t = E.load_asset('%s/Surfaces/T_Fab1126_%s_%s' % (DEST, role, kind))
    require('texture %s %s' % (role, kind), isinstance(t, unreal.Texture2D))
    return t


def instance(path, folder, parent, textures, scalars, vectors):
    name = path.rsplit('/', 1)[1]
    F16.owned_or_new(path)
    mi = E.load_asset(path) if E.does_asset_exist(path) else \
        T.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    L.set_material_instance_parent(mi, parent)
    names = {'texture': {str(n) for n in L.get_texture_parameter_names(parent)}, 'scalar': {str(n) for n in L.get_scalar_parameter_names(parent)},
             'vector': {str(n) for n in L.get_vector_parameter_names(parent)}}
    for kind, given in (('texture', textures), ('scalar', scalars), ('vector', vectors)):
        require('%s %s parameters exist on %s' % (name, kind, parent.get_name()), set(given) <= names[kind], sorted(set(given) - names[kind]))
    for k, v in textures.items():
        L.set_material_instance_texture_parameter_value(mi, k, v)       # UE 5.8: returns False whatever happens; read back below
    for k, v in scalars.items():
        L.set_material_instance_scalar_parameter_value(mi, k, float(v))
    for k, v in vectors.items():
        L.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v))
    L.update_material_instance(mi)
    for k, v in textures.items():
        got = L.get_material_instance_texture_parameter_value(mi, k)
        require(name + ' texture ' + k, got is not None and got.get_path_name() == v.get_path_name())
    for k, v in scalars.items():
        got = L.get_material_instance_scalar_parameter_value(mi, k)
        require(name + ' scalar ' + k, abs(got - float(v)) < 1e-4, {'want': v, 'got': got})
    for k, v in vectors.items():
        g = L.get_material_instance_vector_parameter_value(mi, k)
        require(name + ' vector ' + k, all(abs(a - b) < 1e-4 for a, b in zip((g.r, g.g, g.b, g.a), v)))
    E.set_metadata_tag(mi, 'S47Owner', OWNER)
    require(name + ' saved', E.save_loaded_asset(mi, only_if_is_dirty=False))
    return mi


def master(m):
    out = REPORT['parts'].setdefault('stucco', {})
    mat = F16.new_material('Materials', 'M_Fab1126_Stucco')
    N = lambda cls, x, y, **p: node(mat, cls, x, y, **p)   # noqa: E731
    S = lambda name, v, y: N(unreal.MaterialExpressionScalarParameter, -1700, y, parameter_name=name, default_value=v)   # noqa: E731
    uv0 = N(unreal.MaterialExpressionTextureCoordinate, -1900, 0, coordinate_index=0)
    uvs, dscale = S('UVScale', .25, 100), S('DetailScale', .5, 200)
    uv = N(unreal.MaterialExpressionMultiply, -1500, 0)
    wire(uv0, '', uv, 'A')
    wire(uvs, '', uv, 'B')
    duv = N(unreal.MaterialExpressionMultiply, -1500, 200)
    wire(uv0, '', duv, 'A')
    wire(dscale, '', duv, 'B')
    macro = S('MacroScale', .37, 300)           # second colour sample at 0.37 x the base scale: no visible repeat
    uv2 = N(unreal.MaterialExpressionMultiply, -1500, 400)
    wire(uv, '', uv2, 'A')
    wire(macro, '', uv2, 'B')
    base, old_n, orh_t, det = tex('OldStucco', 'BaseColor'), tex('OldStucco', 'Normal'), tex('OldStucco', 'ORH'), tex('Stucco', 'Normal')

    def sample(name, t, kind, coords, y):
        s = N(unreal.MaterialExpressionTextureSampleParameter2D, -1200, y, parameter_name=name, texture=t, sampler_type=kind)
        wire(coords, '', s, 'UVs')
        return s
    c1 = sample('BaseColorTex', base, MS.SAMPLERTYPE_COLOR, uv, -400)
    c2 = N(unreal.MaterialExpressionTextureSampleParameter2D, -1200, -200, parameter_name='BaseColorTex', texture=base, sampler_type=MS.SAMPLERTYPE_COLOR)
    wire(uv2, '', c2, 'UVs')
    mix = N(unreal.MaterialExpressionLinearInterpolate, -900, -300, const_alpha=.35)
    wire(c1, 'RGB', mix, 'A')
    wire(c2, 'RGB', mix, 'B')
    tint = N(unreal.MaterialExpressionVectorParameter, -900, -450, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    col = N(unreal.MaterialExpressionMultiply, -700, -350)
    wire(mix, '', col, 'A')
    wire(tint, 'RGB', col, 'B')
    prop(col, '', unreal.MaterialProperty.MP_BASE_COLOR)
    orh = sample('ORHTex', orh_t, MS.SAMPLERTYPE_MASKS, uv, 100)
    rs, rb = S('RoughScale', .45, 560), S('RoughBias', .45, 640)
    r1 = N(unreal.MaterialExpressionMultiply, -700, 150)
    wire(orh, 'G', r1, 'A')
    wire(rs, '', r1, 'B')
    r2 = N(unreal.MaterialExpressionAdd, -550, 150)
    wire(r1, '', r2, 'A')
    wire(rb, '', r2, 'B')
    r3 = N(unreal.MaterialExpressionSaturate, -400, 150)
    wire(r2, '', r3, '')
    prop(r3, '', unreal.MaterialProperty.MP_ROUGHNESS)
    one = N(unreal.MaterialExpressionConstant, -700, 300, r=1.0)
    aok = S('AOStrength', .7, 720)
    ao = N(unreal.MaterialExpressionLinearInterpolate, -550, 300)
    wire(one, '', ao, 'A')
    wire(orh, 'R', ao, 'B')
    wire(aok, '', ao, 'Alpha')
    prop(ao, '', unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    flat = N(unreal.MaterialExpressionConstant3Vector, -900, 500, constant=unreal.LinearColor(0, 0, 1, 1))
    nb = sample('NormalTex', old_n, MS.SAMPLERTYPE_NORMAL, uv, 450)
    nd = sample('DetailNormalTex', det, MS.SAMPLERTYPE_NORMAL, duv, 650)
    ns, ds = S('NormalStrength', .8, 800), S('DetailStrength', .6, 880)
    bn = N(unreal.MaterialExpressionLinearInterpolate, -700, 480)
    wire(flat, '', bn, 'A')
    wire(nb, 'RGB', bn, 'B')
    wire(ns, '', bn, 'Alpha')
    dn = N(unreal.MaterialExpressionLinearInterpolate, -700, 650)
    wire(flat, '', dn, 'A')
    wire(nd, 'RGB', dn, 'B')
    wire(ds, '', dn, 'Alpha')
    # detail added as its tilt away from flat (xy add, z kept), then normalised: UE 5.8's Python has no BlendAngleCorrectedNormals node
    dd = N(unreal.MaterialExpressionSubtract, -550, 650)
    wire(dn, '', dd, 'A')
    wire(flat, '', dd, 'B')
    sm = N(unreal.MaterialExpressionAdd, -400, 560)
    wire(bn, '', sm, 'A')
    wire(dd, '', sm, 'B')
    blend = N(unreal.MaterialExpressionNormalize, -250, 560)
    wire(sm, '', blend, 'VectorInput')
    prop(blend, '', unreal.MaterialProperty.MP_NORMAL)
    F16.finish(mat, 'M_Fab1126_Stucco')
    out['master'] = mat.get_path_name()
    out['parameters'] = {k: [str(n) for n in v] for k, v in (
        ('texture', L.get_texture_parameter_names(mat)), ('scalar', L.get_scalar_parameter_names(mat)), ('vector', L.get_vector_parameter_names(mat)))}
    mean = m['surfaces']['OldStucco']['mean_linear']
    out['instances'] = {}
    for variant, hexcol in PALETTE.items():
        want = srgb_to_linear(hexcol)
        tint = [min(4.0, want[i] / mean[i]) for i in range(3)] + [1.0]
        mi = instance('%s/Materials/MI_Fab1126_Stucco_%s' % (DEST, variant), DEST + '/Materials', mat,
                      {'BaseColorTex': base, 'NormalTex': old_n, 'ORHTex': orh_t, 'DetailNormalTex': det},
                      {'UVScale': 1. / TILE_M['OldStucco'], 'DetailScale': 1. / TILE_M['Stucco'], 'NormalStrength': .8, 'DetailStrength': .6},
                      {'Tint': tint})
        out['instances'][variant] = {'path': mi.get_path_name(), 'target': hexcol, 'tint': [round(t, 3) for t in tint]}


def others(m):
    out = REPORT['parts'].setdefault('others', {})
    parent = E.load_asset(TR_SURFACE)
    require('M_TR_Surface', isinstance(parent, unreal.Material))
    for role in m['surfaces']:
        if role == 'Stucco':
            continue
        tile = TILE_M[role]
        mi = instance('%s/Surfaces/MI_Fab1126_%s' % (DEST, role), DEST + '/Surfaces', parent,
                      {'BaseColorTex': tex(role, 'BaseColor'), 'NormalTex': tex(role, 'Normal'), 'ORHTex': tex(role, 'ORH')},
                      {'UVScale': 1. / tile, 'ReliefRatio': 1.0, 'TextureAmount': 1.0, 'NormalStrength': .8},
                      {})
        out[role] = mi.get_path_name()


def main():
    try:
        m = json.loads((ROOT / 'manifest.json').read_text())
        for d in ('', '/Surfaces', '/Materials'):
            if not E.does_directory_exist(DEST + d):
                E.make_directory(DEST + d)
        for part, fn in (('surfaces', surfaces), ('stucco', master), ('others', others)):
            try:
                fn(m)
                REPORT['parts'].setdefault(part, {})['status'] = 'PASS'
            except Exception as error:
                REPORT['parts'].setdefault(part, {}).update(status='FAIL', error=str(error), trace=traceback.format_exc())
        failed = [p for p, v in REPORT['parts'].items() if v.get('status') != 'PASS'] + REPORT.get('failed', [])
        REPORT['status'] = 'PASS_FAB1126' if not failed else 'FAIL ' + ','.join(failed)
    except Exception as error:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = str(error)
        REPORT['trace'] = traceback.format_exc()
    flush()
    unreal.log('FAB1126 IMPORT ' + REPORT['status'])


if __name__ == '__main__':
    main()
