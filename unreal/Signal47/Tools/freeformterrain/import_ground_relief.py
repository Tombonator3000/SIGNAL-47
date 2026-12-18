"""/Game/FreeformTerrain/M_S47_FreeformGround: Freeform's ground material. UnrealEditor-Cmd Python.

Does not touch import_ground.py or M_S47_DesertGround, which Story uses. Reuses their sand
(T_GroundSand_{D,H,N,R}), the same parameter names, and adds:

- UV1.x sediment: light sand in arroyo beds (above .55), gravel where a bed meets its banks and on fans (.12-.46)
- UV1.y exposed stone, and slope from VertexNormalWS (smoothstep 22-37 deg), rock projected from the sides
- every boundary by height blending against the layers' own height maps, so no hard edge anywhere
- one soil that changes on three scales: T_FF_Noise over 40-200 m and 3-15 m, T_FF_Patch_D (a real 20 m of dry ground) between them
- crust and gravel from real ground: dry cracked clay and dense mixed gravel (T_FF_Crust_*, T_FF_Gravel_*), as ratios over one soil, and a grain under everything (T_FF_Grit)
- no count of tiles: each layer's offset jumps by a smooth index (T_FF_Noise.a), the sand crossfaded over the jump and the rest picked
- stones lying in the ground: T_FF_Stones_*, whole stones by rank, more on slopes, on fans and in gravel washes, standing up by displacement
- PlainMesh (scalar, 0): for a flat mesh with no sediment in UV1 and no vertex colours of its own (the SARO corridor's ground, S47FreeformTerrain): no sediment, and the ring's own shade
- WetK (scalar, 0): the ground after a stray shower (S47WeatherLive), darker, richer and less rough in patches and drops; 0 changes nothing
- soil and plants agree: T_FF_Field holds what S47Flora decides by road-local metres, so the soil is darker under each creosote and against
  the farm's buildings, a little darker where the stands are, and the stones lie where the flora's own rocks lie

All the new colour is a ratio of mean 1 (ground_textures: tools/make_ground_textures.py), so the middle tone stays where GroundTint sets it.
World-space normals as in M_S47_DesertGround. No light or engine state is read or changed.
"""
import os
from pathlib import Path

import unreal

DEST = '/Game/FreeformTerrain'
NAME = 'M_S47_FreeformGround'
OWNER = 'S47FreeformGround_v1'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
STONE = '/Game/CalicheStreet/Backdrop/Materials/Textures/T_M_Caliche_Mesa_1_'
# Material colour that makes the average bare ground sRGB (165, 130, 105) as albedo, with the textures'
# measured means and the mesh's vertex colour. Freeform's own daylight settles the final value via MID.
# Without tint, with the default amounts: linear (.482, .304, .208), sRGB 184, 150, 126.
DEFAULT_TINT = unreal.LinearColor(.78, .734, .68, 1)
SPAN = {'Sand': 2.4, 'Crust': 3.2, 'Gravel': 1.6}
STONE_SPAN = 7.0
# (name, compression, sampler). Made by tools/make_ground_textures.py under S47_FF_ROOT/textures/out; KILDER.md beside them.
GROUND_TEXTURES = (('T_FF_Stones_D', 'TC_BC7'), ('T_FF_Stones_N', 'TC_BC7'), ('T_FF_Patch_D', 'TC_DEFAULT'), ('T_FF_Noise', 'TC_VECTOR_DISPLACEMENTMAP'), ('T_FF_Field', 'TC_BC7'),
                   ('T_FF_Gravel_D', 'TC_BC7'), ('T_FF_Gravel_N', 'TC_NORMALMAP'), ('T_FF_Crust_D', 'TC_BC7'), ('T_FF_Crust_N', 'TC_NORMALMAP'), ('T_FF_Grit', 'TC_BC7'))
RATIO = 2.5                  # what the ratio textures were divided by
PEBBLE_SPAN, PATCH_SPANS, NOISE_SPANS = (4.0, 1.63), (23.0, 71.0), (1100.0, 67.0)
CRUST_SPAN, GRAVEL_SPAN, GRIT_SPAN = 4.0, 2.0, 2.53    # the scans' own sizes. (SPAN above stays: import_range.py reads it)
# Linear means of T_GroundCrust_D and T_GroundGravel_D, whose place the scans take. S47MesaRock's CrustTint and GravelTint are reckoned against
# these (sand / layer), so with these under the scans' ratios the tints still mean what they say, by day and by night.
CRUST_MEAN, GRAVEL_MEAN = (.726, .581, .431), (.581, .425, .306)


def node(mat, cls, x, y, **p):
    if isinstance(mat, unreal.MaterialFunction):
        n = L.create_material_expression_in_function(mat, cls, x, y)
    else:
        n = L.create_material_expression(mat, cls, x, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    return n


def shared(n):
    n.set_editor_property('sampler_source', unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    return n


def sample(mat, texture, uv, x, y, sampler=None):
    if texture is None:
        raise RuntimeError('Missing texture')
    s = node(mat, unreal.MaterialExpressionTextureSample, x, y)
    s.set_editor_property('texture', texture)
    if sampler is not None:
        s.set_editor_property('sampler_type', sampler)
    shared(s)
    wire(uv, '', s, 'UVs')
    return s


def world_uv(mat, wp, channels, metres, x, y):
    m = node(mat, unreal.MaterialExpressionComponentMask, x - 250, y, **channels)
    wire(wp, '', m, '')
    d = node(mat, unreal.MaterialExpressionDivide, x - 120, y, const_b=metres * 100.)
    wire(m, '', d, 'A')
    return d


def custom(mat, code, inputs, output, x, y):
    """inputs: name -> expression or (expression, output pin)."""
    n = node(mat, unreal.MaterialExpressionCustom, x, y)
    n.set_editor_property('code', code)
    n.set_editor_property('output_type', output)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    n.set_editor_property('inputs', pins)
    for name, value in inputs.items():
        expression, out = value if isinstance(value, tuple) else (value, '')
        if not L.connect_material_expressions(expression, out, n, name):
            raise RuntimeError('Could not connect custom input ' + name)
    return n


def wire(a, out, b, pin):
    # A pin that does not exist fails quietly, and an open Multiply is 0: the whole ground black. Never again quietly.
    if not L.connect_material_expressions(a, out, b, pin):
        raise RuntimeError('No such pin: %s output %r to %s input %r' % (a.get_name(), out, b.get_name(), pin))


def lerp(mat, a, b, alpha, x, y, pin_a='', pin_b='', pin_alpha=''):
    r = node(mat, unreal.MaterialExpressionLinearInterpolate, x, y)
    wire(a, pin_a, r, 'A')
    wire(b, pin_b, r, 'B')
    wire(alpha, pin_alpha, r, 'Alpha')
    return r


def mul(mat, a, b, x, y, pin_a='', pin_b=''):
    r = node(mat, unreal.MaterialExpressionMultiply, x, y)
    wire(a, pin_a, r, 'A')
    wire(b, pin_b, r, 'B')
    return r


def sample_grad(mat, texture, uv, dx, dy, x, y, sampler=None):
    """A sample whose UV jumps: the mip comes from the smooth UV's own derivatives, so no line of blur along a jump."""
    s = sample(mat, texture, uv, x, y, sampler)
    s.set_editor_property('mip_value_mode', unreal.TextureMipValueMode.TMVM_DERIVATIVE)
    wire(dx, '', s, 'DDX(UVs)')
    wire(dy, '', s, 'DDY(UVs)')
    return s


def derivatives(mat, uv, x, y):
    dx = node(mat, unreal.MaterialExpressionDDX, x, y)
    wire(uv, '', dx, 'Value')
    dy = node(mat, unreal.MaterialExpressionDDY, x, y + 60)
    wire(uv, '', dy, 'Value')
    return dx, dy


def channels(mat, source, x, y, **pick):
    m = node(mat, unreal.MaterialExpressionComponentMask, x, y, **dict(dict(r=False, g=False, b=False, a=False), **pick))
    wire(source, '', m, '')
    return m


def parallax_offset(mat, wp, height, pick, y):
    """World XY, fixed 8 steps, gone by 16 m, grazing clamp, as M_S47_DesertGround; centimetres to move all layers by. One march
    against the stones' height (its alpha), not one for each layer."""
    cam = node(mat, unreal.MaterialExpressionCameraPositionWS, -3600, y)
    depth = node(mat, unreal.MaterialExpressionScalarParameter, -3600, y + 80, parameter_name='MicroReliefCm', default_value=1.2)
    tex = node(mat, unreal.MaterialExpressionTextureObject, -3600, y + 160, texture=height)
    span = node(mat, unreal.MaterialExpressionConstant, -3600, y + 240, r=PEBBLE_SPAN[0] * 100.)
    code = """
float2 uv = World.xy / Span + Pick;
float3 delta = Camera - World;
float distanceCm = length(delta);
float fade = 1.0 - smoothstep(600.0,1600.0,distanceCm);
float3 v = normalize(delta + float3(0,0,0.00001));
float2 dx = ddx(uv), dy = ddy(uv);
if (fade <= 0.0 || Depth <= 0.0) return float2(0,0);
float2 ray = v.xy / max(abs(v.z),0.3) * clamp(Depth,0.0,2.0) / Span * fade;
float2 p = uv + ray * 0.5;
float layer = 1.0;
float previous = layer - Texture2DSampleGrad(Height,HeightSampler,p,dx,dy).a;
[unroll] for(int i=0;i<8;i++)
{
    float2 nextP = p - ray * 0.125;
    layer -= 0.125;
    float difference = layer - Texture2DSampleGrad(Height,HeightSampler,nextP,dx,dy).a;
    if(difference <= 0.0)
        return (lerp(p,nextP,saturate(previous / max(previous-difference,0.00001))) - uv) * Span;
    p = nextP;
    previous = difference;
}
return (p - uv) * Span;
"""
    return custom(mat, code, dict(World=wp, Camera=cam, Span=span, Depth=depth, Height=tex, Pick=pick), unreal.CustomMaterialOutputType.CMOT_FLOAT2, -3100, y)


def masks_code(heights):
    # Height blend: m = 0 gives exactly 0 and m = 1 exactly 1 whatever the heights are, and between
    # them the top layer takes the high grains first.
    h = ('Hs', 'Hc', 'Hg', 'Hr') if heights else ('0.5', '0.5', '0.5', '0.5')
    return """
float sedSand = smoothstep(0.55, 0.85, Sed.x);
float sedGravel = smoothstep(0.12, 0.34, Sed.x) * (1.0 - smoothstep(0.46, 0.62, Sed.x));
float crust0 = saturate((T150 - 0.46) / 0.16) * Crust * (1.0 - sedSand) * (1.0 - 0.7 * sedGravel);
float gravel0 = max(saturate(((1.0 - T40) - 0.58) / 0.16) * Gravel, 0.95 * sedGravel) * (1.0 - sedSand);
float deg = acos(saturate(normalize(N).z)) * 57.29578;
// the baked stone only where the ground has a slope to show it on: never on flat land
float rock0 = max(smoothstep(22.0, 37.0, deg), Sed.y * smoothstep(8.0, 16.0, deg));
float k = 0.35;
float hs = %s, hc = %s, hg = %s, hr = %s;
float mc = smoothstep(0.0, 1.0, crust0 * (1.0 + 2.0 * k) - k + (hc - hs) * k);
float under = lerp(hs, hc, mc);
float mg = smoothstep(0.0, 1.0, gravel0 * (1.0 + 2.0 * k) - k + (hg - under) * k);
under = lerp(under, hg, mg);
float mr = smoothstep(0.0, 1.0, rock0 * (1.0 + 2.0 * k) - k + (hr - under) * k);
return float3(mc, mg, mr);
""" % h


# How many of the stones lie here, 0-1: a few everywhere, more in the gravel washes, on fans, where stone shows and on slopes, few in sand.
PRESENCE = """
float sedSand = smoothstep(0.55, 0.85, Sed.x);
float sedGravel = smoothstep(0.12, 0.34, Sed.x) * (1.0 - smoothstep(0.46, 0.62, Sed.x));
float deg = acos(saturate(normalize(N).z)) * 57.29578;
float wash = smoothstep(0.50, 0.74, N1.b * 0.8 + N2.g * 0.2);
float p = 0.22 + 0.70 * wash + 0.40 * Fld.g + 0.35 * Fld.b + 0.60 * smoothstep(5.0, 22.0, deg) + 0.65 * sedGravel + 0.55 * Sed.y;
p *= (0.5 + 0.59 * Gravel) * (0.7 + 0.6 * N2.r) * (1.0 - 0.85 * sedSand);
return min(p, 0.98);
"""


# SHOWER-LOOK-20261109: wet ground where a stray shower has been (WetK from S47WeatherLive: the slick dirt's own Wet, 0 to 1).
# Wet desert soil goes about half as bright, a little richer in colour and less rough; wet stone darker and glossier still. It is not
# one even sheet: the water stays longest in the washes and the low patches and leaves the rises and slopes first (the 67 m field,
# the 23 m patch, the grain tearing the edge), and drops lie about as dark spots of 1 to 2 cm around the wet and over the dry,
# averaged out to their share of darkness where they are too small to draw. At WetK 0 the colour and roughness pass through.
WET = """
float k = saturate(K);
if (k <= 0.0) return float4(C, R);
float deg = acos(saturate(normalize(N).z)) * 57.29578;
float sedSand = smoothstep(0.55, 0.85, Sed.x);
float lump = dot(P1.rgb * Ratio, float3(0.3, 0.6, 0.1)) - 1.0;
float hold = 0.5 + 0.9 * (N2.r - 0.5) + 0.35 * (N1.b - 0.5) + 0.6 * lump + 0.25 * sedSand - 0.3 * smoothstep(8.0, 25.0, deg) + 0.22 * (Grit.a - 0.5);
float edge = 1.0 - 1.3 * k;
float wet = saturate((hold - edge) / 0.12);
// the drops: one cell of 7 cm in two holds one, near the wet and while it is still wet
float2 p = World.xy / 7.0;
float2 c = floor(p); c -= 4096.0 * floor(c / 4096.0);
float2 f = frac(p);
float3 q = frac(float3(c.xyx) * float3(0.1031, 0.1030, 0.0973));
q += dot(q, q.yzx + 33.33);
float3 h = frac((q.xxy + q.yzz) * q.zyx);
float rad = 0.11 + 0.15 * h.z;
float w = max(fwidth(p.x), fwidth(p.y));
float density = 0.5 * saturate(k * 2.5) * saturate((hold - edge + 0.4) / 0.4);
float spot = (1.0 - smoothstep(rad - w, rad + w, length(f - (h.xy * 0.6 + 0.2)))) * step(h.z * 0.6 + h.x * 0.4, density);
spot = lerp(spot, density * 0.17, saturate(w * 2.0 - 0.2));
float m = max(wet, spot);
if (m <= 0.0) return float4(C, R);
float l = dot(C, float3(0.3, 0.59, 0.11));
float3 rich = max(lerp(float3(l, l, l), C, 1.18), 0.0);
float dark = lerp(lerp(0.52, 0.6, Gravel), 0.46, max(Stone, Rock));
float rough = min(R, lerp(0.52, 0.34, max(Stone, Rock)));
return float4(lerp(C, rich * dark, m), lerp(R, rough, m));
"""


def build(mat, tex, stone, ff, report):
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -3600, -1800)
    uv1_raw = node(mat, unreal.MaterialExpressionTextureCoordinate, -3600, -1700, coordinate_index=1)
    n_ws = node(mat, unreal.MaterialExpressionVertexNormalWS, -3600, -1600)
    color = dict(r=True, g=True, b=False, a=False)
    gray = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
    normal = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    f2, f3, f4, f1 = (getattr(unreal.CustomMaterialOutputType, 'CMOT_FLOAT%d' % i) for i in (2, 3, 4, 1))
    plain = node(mat, unreal.MaterialExpressionScalarParameter, -3600, -1500, parameter_name='PlainMesh', default_value=0.)
    uv1 = custom(mat, 'return UV * (1.0 - Plain);', dict(UV=uv1_raw, Plain=plain), f2, -3400, -1700)

    # the fields. The second is turned 37 degrees and pulled about by the first, so neither runs in lines
    n1 = sample(mat, ff['T_FF_Noise'], world_uv(mat, wp, color, NOISE_SPANS[0], -3300, -2300), -3100, -2300, linear)
    span2 = node(mat, unreal.MaterialExpressionConstant, -3300, -2150, r=NOISE_SPANS[1] * 100.)
    uv_n2 = custom(mat, 'return float2(World.x * 0.8 - World.y * 0.6, World.x * 0.6 + World.y * 0.8) / Span + (N1.rg - 0.5) * 0.16;',
                   dict(World=wp, Span=span2, N1=n1), f2, -3100, -2150)
    n2 = sample(mat, ff['T_FF_Noise'], uv_n2, -2900, -2150, linear)
    # the flora's map. Road-local from the world: the road's area stands 8000 m along X, SARO's at (-24, +300), S47FreeformTerrain ReliefRoadXZ
    uv_f = custom(mat, 'float2 t = World.xy / 100.0; float2 r = t.x > 3400.0 ? t - float2(8000.0, 0.0) : t + float2(24.0, -300.0); return saturate(r / 4096.0 + 0.5);',
                  dict(World=wp), f2, -3100, -2450)
    fld = sample(mat, ff['T_FF_Field'], uv_f, -2900, -2450, linear)
    # the stochastic tiling: eight sets of offsets, the index smooth, so each set meets only the next
    index = custom(mat, 'return N1 * 0.7 + N2 * 0.3;', dict(N1=(n1, 'A'), N2=(n2, 'A')), f1, -2700, -2400)
    offsets = custom(mat, 'float i = floor(Index * 8.0); return float4(sin(float2(3.0, 7.0) * i), sin(float2(3.0, 7.0) * (i + 1.0)));',
                     dict(Index=index), f4, -2700, -2300)
    fade = custom(mat, 'float l = Index * 8.0; return smoothstep(0.33, 0.67, l - floor(l));', dict(Index=index), f1, -2700, -2200)
    pick = custom(mat, 'return Fade < 0.5 ? O.xy : O.zw;', dict(O=offsets, Fade=fade), f2, -2700, -2100)

    relief = parallax_offset(mat, wp, ff['T_FF_Stones_N'], pick, -2000)

    def layer_uvs(metres, y):
        """(smooth UV, ddx, ddy, UV of the first set, of the second, of the picked one)."""
        base = world_uv(mat, wp, color, metres, -2800, y)
        dx, dy = derivatives(mat, base, -2650, y)
        span = node(mat, unreal.MaterialExpressionConstant, -2800, y + 60, r=metres * 100.)
        both = custom(mat, 'float2 p = (World.xy + Relief) / Span; return float4(p + O.xy, p + O.zw);', dict(World=wp, Relief=relief, Span=span, O=offsets), f4, -2650, y + 120)
        picked = custom(mat, 'return (World.xy + Relief) / Span + Pick;', dict(World=wp, Relief=relief, Span=span, Pick=pick), f2, -2650, y + 200)
        return base, dx, dy, channels(mat, both, -2500, y, r=True, g=True), channels(mat, both, -2500, y + 60, b=True, a=True), picked

    # the sand from the old set, crossfaded over the jump; its height, roughness and normal from the picked set alone
    d, h_blend, r, n = {}, {}, {}, {}
    _, dx, dy, ua, ub, up = layer_uvs(SPAN['Sand'], -1400)
    da = sample_grad(mat, tex['Sand', 'D'], ua, dx, dy, -2400, -1400)
    db = sample_grad(mat, tex['Sand', 'D'], ub, dx, dy, -2400, -1340)
    d['Sand'] = lerp(mat, da, db, fade, -2200, -1400, 'RGB', 'RGB')
    h_blend['Sand'] = sample_grad(mat, tex['Sand', 'H'], up, dx, dy, -2400, -1280, gray)
    r['Sand'] = sample_grad(mat, tex['Sand', 'R'], up, dx, dy, -2400, -1220, gray)
    n['Sand'] = sample_grad(mat, tex['Sand', 'N'], up, dx, dy, -2400, -1160, normal)
    # the scans, picked: a stone or a crack is not to be seen twice over
    _, dx, dy, _, _, up = layer_uvs(CRUST_SPAN, -1000)
    crust_d = sample_grad(mat, ff['T_FF_Crust_D'], up, dx, dy, -2400, -1000, linear)
    crust_n = sample_grad(mat, ff['T_FF_Crust_N'], up, dx, dy, -2400, -940, normal)
    _, dx, dy, _, _, up = layer_uvs(GRAVEL_SPAN, -600)
    gravel_d = sample_grad(mat, ff['T_FF_Gravel_D'], up, dx, dy, -2400, -600, linear)
    gravel_n = sample_grad(mat, ff['T_FF_Gravel_N'], up, dx, dy, -2400, -540, normal)
    _, dx, dy, _, _, up = layer_uvs(GRIT_SPAN, -200)
    grit = sample_grad(mat, ff['T_FF_Grit'], up, dx, dy, -2400, -200, linear)

    crust_amount = node(mat, unreal.MaterialExpressionScalarParameter, -2200, -2100, parameter_name='CrustAmount', default_value=.7)
    gravel_amount = node(mat, unreal.MaterialExpressionScalarParameter, -2200, -2000, parameter_name='GravelAmount', default_value=.6)
    # in the terms of masks_code: crust above .46, gravel below .42, mean of a field .5
    # (T16-03, Tom 7 November: "store flater med overlapp mellom to teksturer". At twice the field's slope the crust came as whole
    # orange lakes 20-40 m across with a cut edge on the grey gravel. Now 1.4 times, and the small field breaks each lake up.)
    t150 = custom(mat, 'return 0.46 + (N1.g * 0.6 + N2.r * 0.25 + N2.b * 0.15 - 0.55) * 1.4;', dict(N1=n1, N2=n2), f1, -2000, -2100)
    # gravel where the washes run, where the flora's rocks lie, and on slopes
    t40 = custom(mat, """
float g = N1.b * 0.75 + N2.g * 0.25 + 0.25 * Fld.g + 0.22 * Fld.b + 0.35 * smoothstep(6.0, 24.0, acos(saturate(normalize(N).z)) * 57.29578);
return 1.0 - (0.58 + (g - 0.57) * 2.0);
""", dict(N1=n1, N2=n2, Fld=(fld, 'RGBA'), N=n_ws), f1, -2000, -2000)
    # (the pixels alone: the edges torn by the grain. No derivatives on the displacement's path)
    t150_torn = custom(mat, 'return T + (Grit - 0.5) * 0.35;', dict(T=t150, Grit=(grit, 'A')), f1, -1800, -2100)
    t40_torn = custom(mat, 'return T - (Grit - 0.5) * 0.35;', dict(T=t40, Grit=(grit, 'A')), f1, -1800, -2000)

    # the stones: a big scale and a small one turned from it, each stone whole
    presence = custom(mat, PRESENCE, dict(Sed=uv1, N=n_ws, N1=n1, N2=n2, Fld=(fld, 'RGBA'), Gravel=gravel_amount), f1, -2000, -1900)
    _, bdx, bdy, _, _, ubig = layer_uvs(PEBBLE_SPAN[0], 1500)
    big_d = sample_grad(mat, ff['T_FF_Stones_D'], ubig, bdx, bdy, -2400, 1500, linear)
    big_n = sample_grad(mat, ff['T_FF_Stones_N'], ubig, bdx, bdy, -2400, 1560, linear)
    span_small = node(mat, unreal.MaterialExpressionConstant, -2800, 1700, r=PEBBLE_SPAN[1] * 100.)
    base_small = custom(mat, 'return float2(World.x * 0.8 + World.y * 0.6, World.y * 0.8 - World.x * 0.6) / Span;', dict(World=wp, Span=span_small), f2, -2650, 1700)
    sdx, sdy = derivatives(mat, base_small, -2500, 1700)
    usmall = custom(mat, 'return Base + Pick.yx;', dict(Base=base_small, Pick=pick), f2, -2500, 1800)
    small_d = sample_grad(mat, ff['T_FF_Stones_D'], usmall, sdx, sdy, -2400, 1800, linear)
    stones = custom(mat, """
float mb = smoothstep(1.0 - P, 1.06 - P, Big.a);
float ms = smoothstep(1.0 - P * 0.8, 1.06 - P * 0.8, Small.a);
float3 c = lerp(float3(1.0, 1.0, 1.0), Big.rgb * Ratio, mb);
c = lerp(c, Small.rgb * Ratio, ms);
return float4(c, mb);
""", dict(Big=(big_d, 'RGBA'), Small=(small_d, 'RGBA'), P=presence, Ratio=node(mat, unreal.MaterialExpressionConstant, -2000, 1400, r=RATIO)), f4, -1800, 1500)
    stones_rgb = channels(mat, stones, -1600, 1500, r=True, g=True, b=True)
    stones_big = channels(mat, stones, -1600, 1560, a=True)

    # stone from the sides: three projections (UVs per the whiteout blend below: zy, xz, xy)
    uvx = world_uv(mat, wp, dict(r=False, g=True, b=True, a=False), STONE_SPAN, -2500, 300)
    uvy = world_uv(mat, wp, dict(r=True, g=False, b=True, a=False), STONE_SPAN, -2500, 500)
    uvz = world_uv(mat, wp, color, STONE_SPAN, -2500, 700)
    sx = sample(mat, stone['D'], uvx, -2400, 300)
    sy = sample(mat, stone['D'], uvy, -2400, 500)
    sz = sample(mat, stone['D'], uvz, -2400, 700)
    nx = sample(mat, stone['N'], uvx, -2200, 300, normal)
    ny = sample(mat, stone['N'], uvy, -2200, 500, normal)
    nz = sample(mat, stone['N'], uvz, -2200, 700, normal)
    weights = custom(mat, 'float3 w = pow(abs(normalize(N)), 5.0); return w / max(w.x + w.y + w.z, 0.0001);',
                     dict(N=n_ws), unreal.CustomMaterialOutputType.CMOT_FLOAT3, -2000, 300)
    stone_d = custom(mat, 'return X * W.x + Y * W.y + Z * W.z;', dict(X=(sx, 'RGB'), Y=(sy, 'RGB'), Z=(sz, 'RGB'), W=weights),
                     unreal.CustomMaterialOutputType.CMOT_FLOAT3, -1800, 300)
    stone_h = custom(mat, 'return saturate(dot(C, float3(0.3, 0.6, 0.1)) * 2.4);', dict(C=stone_d), unreal.CustomMaterialOutputType.CMOT_FLOAT1, -1600, 300)
    stone_n = custom(mat, """
float3 n = normalize(N);
float3 w = W;
float3 tx = float3(X.xy + n.zy, abs(X.z) * n.x);
float3 ty = float3(Y.xy + n.xz, abs(Y.z) * n.y);
float3 tz = float3(Z.xy + n.xy, abs(Z.z) * n.z);
return normalize(tx.zyx * w.x + ty.xzy * w.y + tz.xyz * w.z);
""", dict(X=(nx, 'RGB'), Y=(ny, 'RGB'), Z=(nz, 'RGB'), N=n_ws, W=weights), unreal.CustomMaterialOutputType.CMOT_FLOAT3, -1600, 500)

    # what lies where
    pins = dict(Sed=uv1, T150=t150_torn, T40=t40_torn, Crust=crust_amount, Gravel=gravel_amount, N=n_ws,
                Hs=(h_blend['Sand'], 'R'), Hc=(crust_d, 'A'), Hg=(gravel_d, 'A'), Hr=stone_h)
    masks = custom(mat, masks_code(True), pins, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -1400, -1500)
    mc, mg, mr = channels(mat, masks, -1200, -1700, r=True), channels(mat, masks, -1200, -1600, g=True), channels(mat, masks, -1200, -1500, b=True)

    # colour
    crust_tint = node(mat, unreal.MaterialExpressionVectorParameter, -1500, -800, parameter_name='CrustTint', default_value=unreal.LinearColor(.94, .94, .94, 1))
    gravel_tint = node(mat, unreal.MaterialExpressionVectorParameter, -1500, -700, parameter_name='GravelTint', default_value=unreal.LinearColor(.94, .94, .94, 1))
    ratio = node(mat, unreal.MaterialExpressionConstant, -1500, -900, r=RATIO)
    crust_mean = node(mat, unreal.MaterialExpressionConstant3Vector, -1500, -860, constant=unreal.LinearColor(CRUST_MEAN[0], CRUST_MEAN[1], CRUST_MEAN[2], 1))
    gravel_mean = node(mat, unreal.MaterialExpressionConstant3Vector, -1500, -820, constant=unreal.LinearColor(GRAVEL_MEAN[0], GRAVEL_MEAN[1], GRAVEL_MEAN[2], 1))
    # crust a little paler than the soil it dried from; the gravel the scan's own mix of colours over the same soil
    # (T16-03: the crust's own hue stood orange on the sand beside it, a second texture laid over the first. Now the sand under it
    # gives the hue, and the crust keeps its cracks and a little warmth: the same soil, dried, not another one.)
    crust = custom(mat, """
float3 own = Soil * Tint.rgb * lerp(1.0, clamp(D.rgb * Ratio, 0.3, 2.5), 0.35 + 0.65 * smoothstep(0.3, 0.7, N2.b)) * float3(1.13, 1.12, 1.11);
float3 sand = Sand.rgb;
float lo = dot(own, float3(0.3, 0.59, 0.11)), ls = max(dot(sand, float3(0.3, 0.59, 0.11)), 0.001);
float3 same = sand * clamp(lo / ls, 0.85, 1.25) * float3(1.03, 1.0, 0.97);
return lerp(own, same, 0.72);
""", dict(Soil=crust_mean, Tint=crust_tint, D=crust_d, N2=n2, Ratio=ratio, Sand=d['Sand']), f3, -1300, -850)
    # (a little darker and greyer than the soil as a whole: so a wash still reads at 100 m, when its stones have gone to one mip)
    gravel = custom(mat, 'return Soil * Tint.rgb * D.rgb * Ratio * float3(0.86, 0.87, 0.92);', dict(Soil=gravel_mean, Tint=gravel_tint, D=gravel_d, Ratio=ratio), f3, -1300, -700)
    l1 = lerp(mat, d['Sand'], crust, mc, -1100, -900)
    l2 = lerp(mat, l1, gravel, mg, -950, -850)
    # stone in the land's own colour: the rock's pattern, normalised by its mean, over the soil beside it
    local_stone = custom(mat, 'return Soil * clamp(Rock / float3(0.183, 0.132, 0.109), 0.25, 1.7) * 0.72;', dict(Soil=l2, Rock=stone_d), unreal.CustomMaterialOutputType.CMOT_FLOAT3, -950, -760)
    l3 = lerp(mat, l2, local_stone, mr, -800, -800)
    # the soil's own detail, the cracks most of all on crust, gone under stone
    # the grain over all of it, least on gravel, which has its own
    soil = custom(mat, """
float3 c = C * lerp(1.0, Detail * Ratio, lerp(lerp(0.45, 0.2, Crust), 0.2, Rock));
return c * lerp(1.0, Grit * Ratio, 0.85 * (1.0 - 0.6 * Gravel) * (1.0 - 0.7 * Rock));
""", dict(C=l3, Detail=(big_n, 'B'), Grit=(grit, 'B'), Crust=mc, Gravel=mg, Rock=mr, Ratio=ratio), f3, -700, -800)
    patch1 = sample(mat, ff['T_FF_Patch_D'], custom(mat, 'return float2(World.x * 0.28 - World.y * 0.96, World.x * 0.96 + World.y * 0.28) / Span;',
                                                     dict(World=wp, Span=node(mat, unreal.MaterialExpressionConstant, -1300, -560, r=PATCH_SPANS[0] * 100.)), f2, -1150, -560), -950, -560, linear)
    patch2 = sample(mat, ff['T_FF_Patch_D'], custom(mat, 'return float2(World.x * 0.6 + World.y * 0.8, World.y * 0.6 - World.x * 0.8) / Span + N1.gb * 0.02;',
                                                     dict(World=wp, N1=n1, Span=node(mat, unreal.MaterialExpressionConstant, -1300, -470, r=PATCH_SPANS[1] * 100.)), f2, -1150, -470), -950, -470, linear)
    macro = custom(mat, """
// mean 1 in every factor. Brightness +-12 % over 40-200 m and +-8 % over 3-15 m, the hue from a redder soil to a greyer one
float3 c = (1.0 + 0.40 * (N1.r - 0.5)) * (1.0 + 0.27 * (N2.r - 0.5));
c *= lerp(float3(1.025, 0.998, 0.97), float3(0.975, 1.0, 1.03), smoothstep(0.25, 0.75, N1.g));
// between them a real patch of dry ground, 1-20 m, kept to about +-12 % and 8 %
c *= clamp(lerp(float3(1.0, 1.0, 1.0), P1.rgb * Ratio, 0.26), 0.76, 1.3);
c *= clamp(lerp(float3(1.0, 1.0, 1.0), P2.rgb * Ratio, 0.24), 0.78, 1.26);
// what the plants have done to it: a stand's soil darker, its mean kept (stands .31, meadows .58); under a bush and against a building dark and damp
c *= (1.03 - 0.09 * F.r) * (1.015 - 0.026 * F.a);
// (torn by the fine field: a stain with an edge, not a soft cloud)
c *= lerp(float3(1.0, 1.0, 1.0), float3(0.77, 0.75, 0.73), saturate(F.b * 1.3 - 0.5 * (1.0 - N2.g)));
// back to 165,130,105 over nature-flat-desert, -roadside and -yard together (7 November): the gravel and the bushes take from the mean, the blue most
return c * float3(1.37, 1.61, 1.74);
""", dict(N1=n1, N2=n2, F=(fld, 'RGBA'), P1=patch1, P2=patch2, Ratio=node(mat, unreal.MaterialExpressionConstant, -950, -380, r=RATIO)), f3, -950, -600)
    # (the ring's vertex colour, Exterior.ts ground, as S47FarmWorld's MakeYardGround has it: road-local minus the site's offset is the SARO world's own)
    vc = custom(mat, 'float2 p = World.xy * 0.01; float s = 0.81 + 0.25 * sin(p.x * 0.013) * cos(p.y * 0.011); return lerp(VC.rgb, float3(s, s, s), Plain);',
                dict(World=wp, VC=node(mat, unreal.MaterialExpressionVertexColor, -1000, -600), Plain=plain), f3, -800, -600)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -800, -500, parameter_name='GroundTint', default_value=DEFAULT_TINT)
    # (a VertexColor's first output has no name: it was asked for 'RGB' here, which left this Multiply's A open at 0)
    vt = mul(mat, vc, tint, -600, -550)
    tinted = mul(mat, soil, vt, -450, -700)
    with_macro = mul(mat, tinted, macro, -300, -700)
    base = mul(mat, with_macro, stones_rgb, -200, -700)

    # roughness
    rl1 = lerp(mat, r['Sand'], node(mat, unreal.MaterialExpressionConstant, -1300, -300, r=.95), mc, -1100, -300, 'R')
    rl2 = lerp(mat, rl1, node(mat, unreal.MaterialExpressionConstant, -1100, -240, r=.84), mg, -950, -300)
    rl3 = lerp(mat, rl2, node(mat, unreal.MaterialExpressionConstant, -1100, -200, r=.93), mr, -800, -300)
    rough = lerp(mat, rl3, node(mat, unreal.MaterialExpressionConstant, -800, -200, r=.72), stones_big, -650, -300)

    # normal, as M_S47_DesertGround: world XY, reconstructed on the geometric slope; then stone over it
    nl1 = lerp(mat, n['Sand'], crust_n, mc, -1100, 0, 'RGB', 'RGB')
    nl2 = lerp(mat, nl1, gravel_n, mg, -950, 0, '', 'RGB')
    # the scan's normal over them: a stone that is not here leaves no bump
    detail_n = custom(mat, """
float off = step(0.002, A) * (1.0 - M);
float2 xy = (N.xy * 2.0 - 1.0) * (1.0 - off);
float2 grain = (Grit.rg * 2.0 - 1.0) * (1.0 - 0.5 * Gravel);
return float3(Detail.xy + xy + grain, Detail.z);
""", dict(N=big_n, A=(big_d, 'A'), M=stones_big, Detail=nl2, Grit=(grit, 'RGBA'), Gravel=mg), f3, -950, 100)
    ground_n = custom(mat, 'float3 n = normalize(MacroN); float3 t = normalize(float3(1,0,0) - n * n.x + float3(0,0.00001,0)); float3 b = normalize(cross(n,t)); return normalize(t * Detail.x + b * Detail.y + n * Detail.z);',
                      dict(Detail=detail_n, MacroN=n_ws), unreal.CustomMaterialOutputType.CMOT_FLOAT3, -800, 0)
    world_n = custom(mat, 'return normalize(lerp(A, B, Alpha));', dict(A=ground_n, B=stone_n, Alpha=mr), unreal.CustomMaterialOutputType.CMOT_FLOAT3, -600, 0)

    # displacement: no parallax, camera or derivatives on this path, as M_S47_DesertGround. The same stones, by the same pick, stand up here
    disp_pins = dict(Sed=uv1, T150=t150, T40=t40, Crust=crust_amount, Gravel=gravel_amount, N=n_ws)
    disp_masks = custom(mat, masks_code(False), disp_pins, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -1300, 1100)
    uv_d = custom(mat, 'return World.xy / Span + Pick;', dict(World=wp, Pick=pick, Span=node(mat, unreal.MaterialExpressionConstant, -1700, 1100, r=PEBBLE_SPAN[0] * 100.)), f2, -1600, 1100)
    disp_d = sample(mat, ff['T_FF_Stones_D'], uv_d, -1500, 1100, linear)
    disp_h = sample(mat, ff['T_FF_Stones_N'], uv_d, -1500, 1180, linear)
    uv_g = custom(mat, 'return World.xy / Span + Pick;', dict(World=wp, Pick=pick, Span=node(mat, unreal.MaterialExpressionConstant, -1700, 1280, r=GRAVEL_SPAN * 100.)), f2, -1600, 1280)
    disp_g = sample(mat, ff['T_FF_Gravel_D'], uv_g, -1500, 1280, linear)
    uv_c = custom(mat, 'return World.xy / Span + Pick;', dict(World=wp, Pick=pick, Span=node(mat, unreal.MaterialExpressionConstant, -1700, 1360, r=CRUST_SPAN * 100.)), f2, -1600, 1360)
    disp_c = sample(mat, ff['T_FF_Crust_D'], uv_c, -1500, 1360, linear)
    disp = custom(mat, """
float m = smoothstep(1.0 - P, 1.06 - P, A);
float off = step(0.002, A) * (1.0 - m);
float h = lerp(H, 0.5, off);
h = lerp(lerp(h, Hc, M.x), Hg, M.y);
return lerp(h, 0.5, M.z);
""", dict(H=(disp_h, 'A'), A=(disp_d, 'A'), P=presence, Hc=(disp_c, 'A'), Hg=(disp_g, 'A'), M=disp_masks), unreal.CustomMaterialOutputType.CMOT_FLOAT1, -1000, 1100)

    # SHOWER-LOOK-20261109: the ground after a stray shower (WetK, 0 dry: then this node changes nothing)
    wet_k = node(mat, unreal.MaterialExpressionScalarParameter, -400, 200, parameter_name='WetK', default_value=0.)
    wet = custom(mat, WET, dict(C=base, R=rough, K=wet_k, World=wp, N1=n1, N2=n2, P1=patch1, Sed=uv1, Stone=stones_big, Gravel=mg, Rock=mr,
                                N=n_ws, Grit=(grit, 'RGBA'), Ratio=ratio), f4, -300, 200)
    base = channels(mat, wet, -200, 200, r=True, g=True, b=True)
    rough = channels(mat, wet, -200, 260, a=True)

    attrs = node(mat, unreal.MaterialExpressionMakeMaterialAttributes, -100, -100)
    # (Specular stays the open pin's .5. Tom, 7 November: "behold farger bakke". Down to .15 it read 56,41,31 against 61,46,36 at 18:00; the track of light toward a low sun is the price.)
    for out, pin in ((base, 'BaseColor'), (rough, 'Roughness'), (world_n, 'Normal'), (disp, 'Displacement')):
        if not L.connect_material_expressions(out, '', attrs, pin):
            raise RuntimeError('Could not connect ground attribute ' + pin)
    mat.set_editor_property('tangent_space_normal', False)
    mat.set_editor_property('use_material_attributes', True)
    L.connect_material_property(attrs, '', unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
    mat.set_editor_property('enable_tessellation', True)
    mat.set_editor_property('used_with_nanite', True)
    scaling = mat.get_editor_property('displacement_scaling')
    scaling.set_editor_property('magnitude', 7.0)
    scaling.set_editor_property('center', .5)
    mat.set_editor_property('displacement_scaling', scaling)


def ground_textures(report):
    """The detail textures: imported again only if the PNG under S47_FF_ROOT has changed. Without that folder the assets stand."""
    root = os.environ.get('S47_FF_ROOT')
    out = report.setdefault('ground_textures', {})
    made = {}
    for name, compression in GROUND_TEXTURES:
        path = DEST + '/' + name
        png = Path(root) / 'textures/out' / (name + '.png') if root else None
        state = '%d:%d' % (png.stat().st_size, png.stat().st_mtime) if png and png.exists() else None
        texture = E.load_asset(path) if E.does_asset_exist(path) else None
        if state and (texture is None or E.get_metadata_tag(texture, 'S47Source') != state):
            task = unreal.AssetImportTask()
            task.set_editor_property('filename', str(png))
            task.set_editor_property('destination_path', DEST)
            task.set_editor_property('destination_name', name)
            task.set_editor_property('replace_existing', True)
            task.set_editor_property('automated', True)
            task.set_editor_property('save', False)
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            texture = E.load_asset(path)
            if texture is None:
                raise RuntimeError('Could not import ' + str(png))
            texture.set_editor_property('srgb', False)
            texture.set_editor_property('compression_settings', getattr(unreal.TextureCompressionSettings, compression))
            E.set_metadata_tag(texture, 'S47Source', state)
            E.set_metadata_tag(texture, 'S47Owner', OWNER)
            if not E.save_loaded_asset(texture):
                raise RuntimeError('Could not save ' + path)
            out[name] = 'imported ' + state
        else:
            out[name] = 'kept'
        if texture is None:
            raise RuntimeError('Missing ground texture ' + path)
        made[name] = texture
    return made


# The outer lip should already match world soil before the dither runs out.
COUNTY_VERGE_COLOUR = 'return lerp(Soil.rgb,Road.rgb,.45*smoothstep(.35,1.,K));'


def feather_county_lane(mat, width):
    """Only the long edges fade. Overlapping segment ends must stay opaque across the lane."""
    prop = unreal.MaterialProperty.MP_OPACITY_MASK
    if mat.get_editor_property('blend_mode') != unreal.BlendMode.BLEND_OPAQUE or L.get_material_property_input_node(mat, prop):
        raise RuntimeError('Expected intact opaque road')
    dither = unreal.load_object(None, '/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA.DitherTemporalAA')
    if not dither:
        raise RuntimeError('Missing DitherTemporalAA')
    mat.modify()
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property('used_with_instanced_static_meshes', True)
    # Y spans -50..50 before the gate's WPO. Shader offsets must not shift the fade.
    pos = node(mat, unreal.MaterialExpressionLocalPosition, -1520, 2760,
               included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -2540, 2240)
    def grain(path, span, y):
        uv = custom(mat, 'return P.xy/%s;' % span, dict(P=wp), unreal.CustomMaterialOutputType.CMOT_FLOAT2, -2180, y)
        return sample(mat, E.load_asset(path), uv, -1790, y, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    edge = grain('/Game/RoadEdge/T_RoadEdge_M', 175., 1880)
    noise = grain(DEST+'/T_FF_Noise', 1100., 2280)
    amount = node(mat, unreal.MaterialExpressionScalarParameter, -1510, 3010,
                  parameter_name='EdgeFraction', default_value=width)
    # Reveal actual terrain, shoulders or intersecting pavement, not a painted sand line across a junction.
    cover = custom(mat, """
float t = saturate((1.-abs(Pos.y)*.02)/clamp(Width,.01,.35));
float j = (.55*Edge.g+.25*Edge.r+.20*Field.b-.5)*.64;
return smoothstep(0.,1.,t+j*4.*t*(1.-t));
""", dict(Pos=pos, Width=amount, Edge=edge, Field=noise), unreal.CustomMaterialOutputType.CMOT_FLOAT1, -990, 2290)
    mask = node(mat, unreal.MaterialExpressionMaterialFunctionCall, -530, 2290, material_function=dither)
    wire(cover, '', mask, 'Alpha Threshold')
    if not L.connect_material_property(mask, '', prop):
        raise RuntimeError('County lane mask')


def build_county_materials(folder):
    """Build two new, unsaved materials. The caller owns assignment, cast shadows and saving."""
    folder = str(folder).rstrip('/')
    if not folder.startswith('/Game/') or any(not s.isidentifier() for s in folder.split('/')[2:]):
        raise ValueError('Expected a /Game package folder')
    names = ('M_S47_CountyLandscape', 'M_S47_CountyVerge')
    for name in names:
        path = folder + '/' + name
        if E.does_asset_exist(path):
            raise FileExistsError(path)

    tex = _county_textures()
    dither = unreal.load_object(None, '/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA.DitherTemporalAA')
    if not dither:
        raise RuntimeError('Missing DitherTemporalAA')

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    made = []
    for name in names:
        mat = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
        if not mat or mat.get_name() != name:
            raise RuntimeError('Could not create ' + name)
        _county_graph(mat, tex, dither if name == names[1] else None)
        errors = [str(e) for e in L.recompile_material(mat)]
        if errors:
            raise RuntimeError(name + ': ' + '; '.join(errors))
        made.append(mat)
    return tuple(made)


def _county_textures():
    # Resolve every dependency before creating either package. Never import or retag a scan here.
    paths = {'Sand': '/Game/Backdrop/Textures/T_GroundSand_D', 'Edge': '/Game/RoadEdge/T_RoadEdge_M'}
    for role in ('Patch_D', 'Noise', 'Grit', 'RangeCliff_D', 'RangeBasalt_D', 'RangeRock_N', 'Range_B'):
        paths[role] = DEST + '/T_FF_' + role
    for role in ('Sand_H', 'Sand_N', 'Sand_R', 'Crust_D', 'Crust_N', 'Gravel_D', 'Gravel_N', 'Grit'):
        paths['Fab' + role] = '/Game/Licensed/Fab20261116/Ground/T_Fab1116_' + role
    for layer in ('GravelRoad', 'CrackedMud'):
        for suffix in ('BaseColor', 'Normal', 'ORH'):
            role = layer + '_' + suffix
            paths[role] = '/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_' + role
    tex = {}
    for role, path in paths.items():
        tex[role] = E.load_asset(path)
        if not isinstance(tex[role], unreal.Texture2D):
            raise RuntimeError('Missing County texture ' + path)
    return tex


def county_elevation_texture(folder, samples, filename):
    """UE Landscape vertex layout. RG = unsigned height, BA = normal XY.
    Preserve the exact 0.5 cm quantum. One uncompressed texel per shared
    vertex, no streaming or filtering across the Landscape diagonal.
    """
    import array
    import math
    import struct
    size = 1009
    if len(samples) != size*size:
        raise ValueError('County survey extent')
    normals = array.array('d', [0.]) * (3 * len(samples))
    for y in range(size-1):
        for x in range(size-1):
            i = x+y*size
            k = i+size+1
            for j, dx, dy in ((i+1, samples[i]-samples[i+1], samples[i+1]-samples[k]),
                              (i+size, samples[i+size]-samples[k], samples[i]-samples[i+size])):
                scale = 1./math.sqrt(dx*dx + dy*dy + 400.*400.)
                for v in (3*i, 3*j, 3*k):
                    normals[v] += dx*scale
                    normals[v+1] += dy*scale
                    normals[v+2] += 400.*scale
    # TGA stores BGRA. Keep the actual vertex grid in the upper left of a
    # power-of-two texture, sampled with integer texel Load in the function.
    pixels = bytearray(1024*1024*4)
    for i, z in enumerate(samples):
        h = int((z-7500.)*2)+32768
        if not (0<=h<65536 and 7500.+(h-32768)*.5==z):
            raise ValueError('not a County height')
        x,y,w = normals[3*i:3*i+3]
        k = 127.5/math.sqrt(x*x+y*y+w*w)
        struct.pack_into('4B',pixels,4*(i%size+i//size*1024),int(128+x*k),h&255,h>>8,int(128+y*k))
    with filename.open('xb') as f:
        f.write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,1024,1024,32,40))
        f.write(pixels)
    path = folder+'/'+filename.stem
    if E.does_asset_exist(path):
        raise FileExistsError(path)
    task = unreal.AssetImportTask()
    for key, value in dict(filename=str(filename),destination_path=folder,automated=True,save=False,
                           replace_existing=False).items():
        task.set_editor_property(key,value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    image = E.load_asset(path)
    if not image or image.blueprint_get_size_x()!=1024 or image.blueprint_get_size_y()!=1024:
        raise RuntimeError('County height texture import')
    for key, value in dict(srgb=False,never_stream=True,compression_settings=unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
                           mip_gen_settings=unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                           filter=unreal.TextureFilter.TF_NEAREST).items():
        image.set_editor_property(key,value)
    return image


def county_blend_function(folder, image):
    name = 'MF_S47_GroundBlend'
    if E.does_asset_exist(folder+'/'+name):
        raise FileExistsError(name)
    fn = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,unreal.MaterialFunction,
                                                                unreal.MaterialFunctionFactoryNew())
    if not fn or fn.get_name()!=name:
        raise RuntimeError(name)
    _county_graph(fn, _county_textures(), None, image)
    L.update_material_function(fn)
    return fn


def contact_lookup(mat, image, world):
    # A rebased world still projects in the active Landscape's coordinate
    # system. Add the survey origin ONLY for addressing the height texture.
    origin = node(mat, unreal.MaterialExpressionVectorParameter,-7200,-1550,
                  parameter_name='CountySurveyOriginCm',default_value=unreal.LinearColor(0.,0.,0.,0.),
                  use_custom_primitive_data=True,primitive_data_index=24)
    grid = node(mat, unreal.MaterialExpressionTextureObject,-7200,-1230,texture=image,
                sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    f3, f4 = unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT4
    height = custom(mat, """
float2 g = (Pos.xy + Shift.xy)/400. + 504.;
int2 p = clamp(int2(floor(g)),int2(0,0),int2(1007,1007));
float2 f = saturate(g-p);
int2 mid = f.x>f.y ? int2(1,0) : int2(0,1);
float4 a = Grid.Load(int3(p,0));
float4 b = Grid.Load(int3(p+mid,0));
float4 c = Grid.Load(int3(p+1,0));
float4 surveySample = a*(1.-max(f.x,f.y))+b*abs(f.x-f.y)+c*min(f.x,f.y);
float2 xy = surveySample.ba*2.-1.;
float h = 7500. + (dot(surveySample.rg,float2(65280.,255.))-32768.)*.5-Shift.z;
return float4(xy,sqrt(saturate(1.-dot(xy,xy))),h);
""", dict(Pos=world,Shift=origin,Grid=grid),f4,-6490,-1160)
    pos = custom(mat,'return float3(P.xy,H.w);',dict(P=world,H=height),f3,-5640,-1230)
    normal = custom(mat,'return normalize(H.xyz);',dict(H=height),f3,-5640,-730)
    return pos,normal


def add_ground_contact(mat, function, height_cm):
    """Decorate only the three existing PBR outputs of a County-local master copy."""
    mp = unreal.MaterialProperty
    call = L.create_material_function_call(mat,function,-1150,8800)
    if not mat.get_editor_property('tangent_space_normal') or not call:
        raise RuntimeError('Expected tangent-space input '+mat.get_name())
    # Material-specific falloff without changing object UVs or vertex displacement.
    k = custom(mat, 'return pow(saturate(K),%.6f);' % (24./height_cm),
               dict(K=(call,'Contact')),unreal.CustomMaterialOutputType.CMOT_FLOAT1,-730,9360)
    for i,(prop,output) in enumerate(((mp.MP_BASE_COLOR,'Soil'),(mp.MP_NORMAL,'NormalWS'),(mp.MP_ROUGHNESS,'Rough'))):
        src = L.get_material_property_input_node(mat,prop)
        if not src:
            raise RuntimeError('Missing '+str(prop)+' on '+mat.get_name())
        pin = L.get_material_property_input_node_output_name(mat,prop)
        sample_node = call
        if prop==mp.MP_NORMAL:
            sample_node = node(mat,unreal.MaterialExpressionTransform,-870,8910,
                               transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                               transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
            wire(call,output,sample_node,'')
            output = ''
        result = lerp(mat,src,sample_node,k,-490,8550+i*320,pin_a=pin,pin_b=output)
        if prop==mp.MP_NORMAL:
            unit = node(mat,unreal.MaterialExpressionNormalize,-250,8820)
            wire(result,'',unit,'')
            result = unit
        if not L.connect_material_property(result,'',prop):
            raise RuntimeError('Contact failed: '+mat.get_name()+' '+str(prop))
    errors = list(map(str,L.recompile_material(mat)))
    if errors:
        raise RuntimeError(mat.get_name()+': '+' / '.join(errors))


def _county_graph(mat, tex, dither, image=None):
    """Centimetres in world space. No mesh UVs, vertex paint, runtime tint or parallax required."""
    f1, f2, f3, f4 = (getattr(unreal.CustomMaterialOutputType, 'CMOT_FLOAT%d' % i) for i in range(1, 5))
    st = unreal.MaterialSamplerType
    linear, normal = st.SAMPLERTYPE_LINEAR_COLOR, st.SAMPLERTYPE_NORMAL
    gray, colour, masks = st.SAMPLERTYPE_LINEAR_GRAYSCALE, st.SAMPLERTYPE_COLOR, st.SAMPLERTYPE_MASKS
    if image is None:
        mat.set_editor_property('tangent_space_normal', False)
    if dither:
        mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
        mat.set_editor_property('used_with_instanced_static_meshes', True)
    world = node(mat, unreal.MaterialExpressionWorldPosition, -7100 if image else -4700, -1000)
    if image is not None:
        wp, n = contact_lookup(mat,image,world)
    else:
        wp = world
        n = node(mat, unreal.MaterialExpressionVertexNormalWS, -4700, -740)

    def expr(code, out, x, y, **inputs):
        return custom(mat, code, inputs, out, x, y)

    def uv(span, y, plane='xy'):
        return expr('return P.%s / %.3f;' % (plane, span * 100.), f2, -4320, y, P=wp)

    def scan(key, coord, y, sampler=linear, x=-3080):
        return sample(mat, tex[key], coord, x, y, sampler)

    def tint(name, rgb, y):
        return node(mat, unreal.MaterialExpressionVectorParameter, -2120, y, parameter_name=name,
                    default_value=unreal.LinearColor(*rgb, 1.))

    # Keep the mip footprint of each unwarped field. Break up both repeats with the rotated field.
    wide = uv(NOISE_SPANS[0], -3400)
    a = sample_grad(mat, tex['Noise'], wide, *derivatives(mat, wide, -4030, -3400), -3690, -3400, linear)
    turn = expr('return float2(.798636*P.x-.601815*P.y,.601815*P.x+.798636*P.y)/6700.;',
                f2, -4320, -3050, P=wp)
    warp = expr('return UV + (A.rg-.5)*.16;', f2, -3660, -3050, UV=turn, A=a)
    b = sample_grad(mat, tex['Noise'], warp, *derivatives(mat, turn, -4030, -3050), -3080, -3050, linear)
    p, q = (scan('Patch_D', uv(span, y), y) for span, y in zip(PATCH_SPANS, (-2690, -2370)))
    macro = expr('return 1.+clamp((P.g+Q.g-.8)*.37+(A.r+B.g-1.)*.10,-.12,.12);',
                 f1, -2410, -2840, P=p, Q=q, A=a, B=b)
    soil_uv = expr('return P.xy/200. + .38*(B.rg-.5);', f2, -4320, -1970, P=wp, B=b)
    sand = scan('Sand', soil_uv, -2010, colour)
    sand_n = scan('FabSand_N', soil_uv, -1680, normal)
    sand_h = scan('FabSand_H', soil_uv, -1350, gray)
    sand_r = scan('FabSand_R', soil_uv, -1020, gray)
    crust_uv = expr('return P.yx/200. + .3*(A.rg-.5);', f2, -4320, -650, P=wp, A=a)
    crust = scan('FabCrust_D', crust_uv, -690)
    crust_n = scan('FabCrust_N', crust_uv, -360, normal)
    grit = scan('FabGrit', uv(2., 0), 0)
    mix = expr('return smoothstep(.34,.70,.55*A.g+.45*B.r+.25*(H-S));',
               f1, -2450, -900, A=a, B=b, H=(crust, 'A'), S=(sand_h, 'R'))
    # GroundTint is the linear albedo target (sRGB 165,130,105). Sand mean from S47MesaRock,
    # other Fab1116 colour maps are linear ratios divided by 2.5.
    ground = tint('GroundTint', (.37626, .22323, .14126), -2240)
    soil = expr("""
float3 r = lerp(S.rgb/float3(.617,.387,.272),C.rgb*2.5,K);
return Tint.rgb * clamp(r,.45,1.65) * Macro * clamp(.76+.6*G.b,.83,1.17);
""", f3, -1770, -1630, S=sand, C=crust, K=mix, Tint=ground, Macro=macro, G=grit)
    soil_n = expr('return lerp(S.xy,C.yx,K)+.32*(2.*G.rg-1.);',
                  f2, -1770, -930, S=sand_n, C=crust_n, K=mix, G=grit)
    road_uv = uv(2.5, 380)
    road = scan('GravelRoad_BaseColor', road_uv, 380, colour)
    road_n = scan('GravelRoad_Normal', road_uv, 710, normal)
    road_m = scan('GravelRoad_ORH', road_uv, 1040, masks)
    rough = expr('return .86+.09*saturate(lerp(S,G,K));', f1, -940, -870,
                 S=(sand_r, 'R'), G=(road_m, 'G'), K=mix)

    if dither:
        # Both shoulders use the same rotations. Instance-local Y spans -50..50 cm on
        # /Engine/BasicShapes/Plane. The thin soil lip faces the road on either side.
        local = node(mat, unreal.MaterialExpressionLocalPosition, -2460, 1440)
        edge = scan('Edge', uv(5.3, 1420), 1420)
        cover = expr("""
float u = saturate(abs(Pos.y)/50.);
float j = (.55*Edge.g+.25*Edge.r+.20*Field.b-.5)*.45;
return 1.-smoothstep(.25,1.,u+j*saturate(4.*(u-.25))*saturate(6.*(1.-u)));
""", f1, -1820, 1280, Pos=local, Edge=edge, Field=b)
        mask = node(mat, unreal.MaterialExpressionMaterialFunctionCall, -810, 1140, material_function=dither)
        wire(cover, '', mask, 'Alpha Threshold')
        base = expr(COUNTY_VERGE_COLOUR,
                    f3, -900, -1520, Soil=soil, Road=road, K=cover)
        detail = expr('return lerp(S.xy,G.xy,K);', f2, -940, 240, S=soil_n, G=road_n, K=cover)
    else:
        keys = ('Sand', 'Arroyo', 'Gravel', 'Cliff', 'RoadClear')
        if image is not None:
            # The read-only survey must prove zero weight on all five targets.
            zero = node(mat, unreal.MaterialExpressionConstant,-2450,1460,r=0.)
            layers = dict.fromkeys(keys,zero)
        else:
            layers = {key: node(mat, unreal.MaterialExpressionLandscapeLayerSample, -2450, 1460+i*170,
                                parameter_name=key, preview_weight=0.) for i,key in enumerate(keys)}
        grain = scan('Grit', uv(GRIT_SPAN, 1420), 1420)
        weights = expr("""
float slope = degrees(acos(saturate(normalize(N).z)));
float low = 1.-smoothstep(7.,38.,P.z*.01);
float channel = smoothstep(.52,.74,.55*A.b+.45*B.g)*low*(1.-smoothstep(4.,12.,slope));
float fan = smoothstep(4.,9.,slope)*(1.-smoothstep(13.,18.,slope))*smoothstep(.32,.69,B.b);
float keep = 1.-saturate(max(Sand,RoadClear));
float cliff = max(Cliff,smoothstep(18.,34.,slope+(Grain-.5)*5.));
float wash = max(Arroyo,channel);
return float3(saturate(max(max(Gravel,wash),fan)),wash,cliff)*keep;
""", f3, -1660, 1570, N=n, P=wp, A=a, B=b, Grain=(grain, 'A'), **layers)
        mud_uv = uv(2., 1850)
        mud = scan('CrackedMud_BaseColor', mud_uv, 1800, colour)
        mud_n = scan('CrackedMud_Normal', mud_uv, 2130, normal)
        mud_m = scan('CrackedMud_ORH', mud_uv, 2460, masks)
        gravel_uv = uv(1., 2810)
        gravel = scan('FabGravel_D', gravel_uv, 2790)
        gravel_n = scan('FabGravel_N', gravel_uv, 3120, normal)
        wash = expr("""
float3 r = lerp(Road.rgb/float3(.194,.1581,.129),Gravel.rgb*2.5,.38);
r = lerp(r,Mud.rgb/float3(.2414,.1154,.0754),.67*W.y);
return lerp(Soil.rgb,Tint.rgb*Macro*clamp(r,.36,1.52)*float3(.83,.83,.79),W.x);
""", f3, -1140, 100, Road=road, Gravel=gravel, Mud=mud, W=weights, Soil=soil, Tint=ground, Macro=macro)
        detail = expr('return lerp(S.xy,lerp(lerp(R.xy,G.xy,.38),M.xy,.67*W.y),W.x);',
                      f2, -1140, 540, S=soil_n, R=road_n, G=gravel_n, M=mud_n, W=weights)
        rough = expr('return lerp(S,.86+.09*lerp(G,M,W.y),W.x);', f1, -590, -870,
                     S=rough, G=(road_m, 'G'), M=(mud_m, 'G'), W=weights)

        # Side projections follow world Z. The upper projection uses the basalt's non-directional grain.
        tri = expr('float3 v=pow(abs(normalize(N)),4.); return v/max(.001,v.x+v.y+v.z);',
                   f3, -2020, 3620, N=n)
        rock = {}
        for axis, plane, y in (('X', 'yz', 3510), ('Y', 'xz', 4530), ('Z', 'xy', 5550)):
            key = 'RangeBasalt_D' if axis == 'Z' else 'RangeCliff_D'
            near_uv = uv(18., y, plane)
            rock[axis] = scan(key, near_uv, y, colour)
            rock['Far'+axis] = scan(key, uv(75., y+330, plane), y+330, colour)
            rock['N'+axis] = (scan('RangeRock_N', near_uv, y+660), 'RGBA')
        bed_uv = expr('return float2((P.z*.01+.00018*P.x+.00008*P.y+26.*A.r+3.*B.g)/512.,.5);',
                      f2, -4310, 6580, P=wp, A=a, B=b)
        beds = scan('Range_B', bed_uv, 6580)
        ochre = tint('RockTint', (1.05, .76, .58), 3970)
        base = expr("""
float3 side = lerp(X*T.x+Y*T.y,FarX*T.x+FarY*T.y,.38);
float3 top = lerp(Z,FarZ,.38)*T.z;
float k = dot(side/float3(.30,.20,.14)+top/.10,float3(.3,.59,.11));
float3 cliff = float3(.37,.23,.15)*Tint.rgb*Beds.rgb*2.5*clamp(k,.43,1.62);
return lerp(Soil.rgb,cliff,W.z);
""", f3, -890, 3790, Soil=wash, W=weights, T=tri, Beds=beds, Tint=ochre,
                    **{k: v for k, v in rock.items() if not k.startswith('N')})

    # Project the normal perturbation into the actual surface tangent plane.
    delta = expr('return float3(D.xy,0.);', f3, -600, 500, D=detail)
    if not dither:
        delta = expr("""
float2 x = NX.rg*2.-1., y = NY.rg*2.-1., z = NZ.ba*2.-1.;
return lerp(D,float3(y.x*T.y+z.x*T.z,x.x*T.x+z.y*T.z,x.y*T.x+y.y*T.y),W.z);
""", f3, -330, 1900, D=delta, W=weights, T=tri, NX=rock['NX'], NY=rock['NY'], NZ=rock['NZ'])
    world_normal = expr('float3 v=normalize(N); return normalize(v+.78*(D-v*dot(v,D)));',
                        f3, -230, 420, N=n, D=delta)
    if image is not None:
        # Mask follows the triangle under each pixel. Disturb the transition
        # width rather than the height, so that the foot itself stays closed.
        width = node(mat, unreal.MaterialExpressionScalarParameter,-1520,7600,
                     parameter_name='GroundContactCm',default_value=24.)
        cover = expr("""
float band = max(.1, Width*(.70+.40*G.b+.25*(A.g-.5)+.22*(C.r-.5)));
float z = Pos.z-FloorPos.z;
return (Width>0.) ? (1.-smoothstep(.015,1.,z/band)) : 0.;
""",f1,-850,7690,Pos=world,FloorPos=wp,Width=width,G=grit,A=a,C=crust)
        for i,(key,value) in enumerate((('Soil',base),('NormalWS',world_normal),
                                        ('Rough',rough),('Contact',cover))):
            dst = node(mat, unreal.MaterialExpressionFunctionOutput,420,i*390,output_name=key,sort_priority=i)
            wire(value,'',dst,'')
        return
    spec = node(mat, unreal.MaterialExpressionScalarParameter, -410, -570, parameter_name='DrySpecular', default_value=.3)
    props = unreal.MaterialProperty
    output = {props.MP_BASE_COLOR: base, props.MP_NORMAL: world_normal,
              props.MP_ROUGHNESS: rough, props.MP_SPECULAR: spec}
    if dither:
        output[props.MP_OPACITY_MASK] = mask
    for prop, expr_node in output.items():
        if not L.connect_material_property(expr_node, '', prop):
            raise RuntimeError('Cannot connect County material property ' + str(prop))


def main(report):
    path = DEST + '/' + NAME
    out = report.setdefault('material', {'status': 'RUNNING'})
    tex = {}
    for layer in ('Sand',):
        for role in ('D', 'H', 'N', 'R'):
            t = E.load_asset('/Game/Backdrop/Textures/T_Ground%s_%s' % (layer, role))
            if t is None:
                raise RuntimeError('Missing ground texture ' + layer + role)
            tex[layer, role] = t
    stone = {'D': E.load_asset(STONE + 'base_color'), 'N': E.load_asset(STONE + 'normal')}
    if stone['D'] is None or stone['N'] is None:
        raise RuntimeError('Missing stone textures: ' + STONE)
    out['stone'] = {k: v.get_path_name() for k, v in stone.items()}
    out['stone_normal_compression'] = str(stone['N'].get_editor_property('compression_settings'))
    ff = ground_textures(report)
    mat = E.load_asset(path) if E.does_asset_exist(path) else None
    if mat is not None and E.get_metadata_tag(mat, 'S47Owner') != OWNER:
        raise RuntimeError('not owned: ' + path)
    if mat is None:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
    else:
        L.delete_all_material_expressions(mat)
    build(mat, tex, stone, ff, out)
    errors = [str(e) for e in L.recompile_material(mat)]
    out['compile_errors'] = errors
    if errors:
        raise RuntimeError('Freeform ground material failed: ' + '; '.join(errors))
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mat):
        raise RuntimeError('Freeform ground material save failed')
    out['path'] = mat.get_path_name()
    out['status'] = 'PASS'
    return mat

