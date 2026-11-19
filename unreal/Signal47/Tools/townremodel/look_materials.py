"""TOWN-REMODEL look lift: master materials and per-slot instances. UNTESTED IN THE ENGINE (written 18 Nov 2026 without
running Unreal: another agent held the engine). Install as unreal/Signal47/Tools/townremodel/look_materials.py next to
import_assets.py; look/materials.json goes beside it as look_materials.json.

Two uses:
  1. Stand-alone, builds or rebuilds only the seven masters and their default textures:
       UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/townremodel/look_materials.py -unattended -nullrhi
     (through q.py and unreal_guard.py like every engine job). Report: S47_TOWNREMODEL_LOOK_REPORT
     (default ~/scratch-bm/townremodel/look-masters.json), must end "status": "PASS".
  2. From import_assets.py (see import_assets_look.patch): look_materials.instance(row, building, dest, R) returns a
     MaterialInstanceConstant named exactly like the slot (M_TR_<Id>_<Name>), parented to a master, or None when the look
     is off or the family asks for the row's own material; the importer then falls back to R.material(row) as today.

Design decisions (see IMPLEMENTATION.md):
  * No static switches: seven masters, seven shader sets. Every option is a scalar that is 0 when unused (the project
    fights PSO count and cook memory; a switch per option would be 2^n permutations).
  * The parameter the game drives stays `EmissiveFactor` (vector) on every master: S47TownRemodel reads its default as the
    group's base and writes Base * K to a MID (S47TownRemodel.cpp:290, :459). Do not rename it.
  * Every master is marked for Nanite (D44: a Nanite mesh on an unmarked base material draws grey in the packaged game).
  * UV0 is metres. UVScale = 1 / tile. Normal + ORH may tile at their own size (ReliefRatio).
  * ORH texture: R = ambient occlusion, G = roughness, B = height. Normals are DirectX (flip green off).
Pins and property names marked [VERIFY] are the ones most likely to differ in 5.8.4; each connection is checked, so a
wrong name fails loudly with the material and pin named, it never produces a silently broken graph.
"""
import json
import os
import re
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
HERE = Path(__file__).resolve().parent
LOOK = json.loads((HERE / 'look_materials.json').read_text())
ROOT = '/Game/TownRemodel/_Look'
TEX = LOOK.get('texture_dest', ROOT + '/Textures')
PBR = Path(os.environ.get('S47_TOWNREMODEL_PBR', str(Path.home() / 'Assets/townremodel-20261118/pbr')))
REPO = HERE.parents[3]
TOM = Path(os.environ.get('S47_TOWNREMODEL_TOMTEX', str(REPO / 'Docs/Design/World/Textures_20261112')))
OFF = os.environ.get('S47_TOWNREMODEL_LOOK', '1') == '0'   # 0: the importer builds the plain per-slot materials as before
FAILS = []
NOTES = []
_TEX = {}
_MASTER = {}


def check(name, ok, detail=None):
    if not ok:
        FAILS.append([name, detail])
        unreal.log_error('S47 TOWN LOOK CHECK FAIL ' + json.dumps([name, detail], default=str))
    return bool(ok)


def srgb(hex_or_list):
    """'#RRGGBB' (sRGB) or [r, g, b] linear -> unreal.LinearColor (linear)."""
    if isinstance(hex_or_list, (list, tuple)):
        return unreal.LinearColor(float(hex_or_list[0]), float(hex_or_list[1]), float(hex_or_list[2]), 1)
    h = hex_or_list.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    lin = [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]
    return unreal.LinearColor(lin[0], lin[1], lin[2], 1)


# Codex's base colours prepared for a slot's own UV layout (composited signs; outside Git like the PBR sets): codex:<building>/<file>
CODEX = Path(os.environ.get('S47_TOWNREMODEL_CODEX', str(Path.home() / 'Assets/townremodel-20261118/codex-prepared')))


def source(ref):
    if ref.startswith('codex:'):
        return CODEX / ref[6:]
    return (PBR / ref[4:]) if ref.startswith('pbr:') else (TOM / ref[4:]) if ref.startswith('tom:') else Path(ref)


def texture(ref, role, max_size=2048):
    """Imports once per (file, role). role: bc (sRGB), n (normal map, DirectX), orh / mask (linear masks)."""
    path = source(ref)
    key = (str(path), role)
    if key in _TEX:
        return _TEX[key]
    if not check('texture source ' + ref, path.is_file(), str(path)):
        return None
    name = 'T_TRL_' + re.sub(r'[^A-Za-z0-9]+', '_', path.stem) + {'bc': '_BC', 'n': '_N', 'orh': '_ORH', 'mask': '_M'}[role]
    dest = TEX + '/' + name
    tex = E.load_asset(dest) if E.does_asset_exist(dest) else None
    if tex is None:
        task = unreal.AssetImportTask()
        task.filename = str(path)
        task.destination_path = TEX
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        T.import_asset_tasks([task])
        tex = E.load_asset(dest)
    if not check('texture ' + name, isinstance(tex, unreal.Texture2D), dest):
        return None
    tex.set_editor_property('srgb', role == 'bc')
    tex.set_editor_property('compression_settings', {
        'bc': unreal.TextureCompressionSettings.TC_DEFAULT, 'n': unreal.TextureCompressionSettings.TC_NORMALMAP,
        'orh': unreal.TextureCompressionSettings.TC_MASKS, 'mask': unreal.TextureCompressionSettings.TC_MASKS}[role])
    if role == 'n':
        tex.set_editor_property('flip_green_channel', False)
    tex.set_editor_property('max_texture_size', int(max_size))          # the 10 GB card: 2048 everywhere, 4096 only where the set says so
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_WORLD if role != 'n' else unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
    tex.set_editor_property('virtual_texture_streaming', False)
    tex.set_editor_property('never_stream', False)
    E.save_loaded_asset(tex)
    _TEX[key] = tex
    return tex


# ---------------------------------------------------------------- graph helpers
class G:
    def __init__(self, name, blend=unreal.BlendMode.BLEND_OPAQUE, shading=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=False):
        path = ROOT + '/' + name
        self.name = name
        self.mat = E.load_asset(path) if E.does_asset_exist(path) else T.create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())
        # (import_recipe.py: 5.8's DeleteAllMaterialExpressions leaves nodes behind; delete a snapshot)
        for old in list(M.get_material_expressions(self.mat)):
            M.delete_material_expression(self.mat, old)
        check(name + ' graph cleared', M.get_num_material_expressions(self.mat) == 0)
        self.mat.set_editor_property('blend_mode', blend)
        self.mat.set_editor_property('shading_model', shading)
        self.mat.set_editor_property('two_sided', two_sided)
        self.y = 0

    def node(self, cls, **props):
        self.y += 120
        n = M.create_material_expression(self.mat, cls, -900, self.y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def link(self, a, out, b, pin):
        check('%s: %s.%s -> %s.%s' % (self.name, type(a).__name__, out, type(b).__name__, pin), M.connect_material_expressions(a, out, b, pin))
        return b

    def out(self, a, out, prop):
        check('%s: %s.%s -> %s' % (self.name, type(a).__name__, out, prop), M.connect_material_property(a, out, prop))

    def scalar(self, name, default, group='Look'):
        return self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=float(default), group=group)

    def vector(self, name, default, group='Look'):
        return self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=default, group=group)

    def const(self, v):
        return self.node(unreal.MaterialExpressionConstant, r=float(v))

    def const3(self, r, g, b):
        return self.node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(r, g, b, 1))

    def tex(self, name, default, sampler, uv=None, group='Textures'):
        n = self.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name=name, texture=default, sampler_type=sampler, group=group)
        if uv is not None:
            self.link(uv, '', n, 'UVs')
        return n

    def op(self, cls, a, b, aout='', bout=''):
        n = self.node(cls)
        self.link(a, aout, n, 'A')
        self.link(b, bout, n, 'B')
        return n

    def mul(self, a, b, aout='', bout=''):
        return self.op(unreal.MaterialExpressionMultiply, a, b, aout, bout)

    def add(self, a, b, aout='', bout=''):
        return self.op(unreal.MaterialExpressionAdd, a, b, aout, bout)

    def sub(self, a, b, aout='', bout=''):
        return self.op(unreal.MaterialExpressionSubtract, a, b, aout, bout)

    def lerp(self, a, b, alpha, aout='', bout='', alphaout=''):
        n = self.node(unreal.MaterialExpressionLinearInterpolate)
        self.link(a, aout, n, 'A')
        self.link(b, bout, n, 'B')
        self.link(alpha, alphaout, n, 'Alpha')
        return n

    def sat(self, a, aout=''):
        n = self.node(unreal.MaterialExpressionSaturate)
        return self.link(a, aout, n, '')            # [VERIFY] empty pin name = first input (ConnectMaterialExpressions); else 'Input'

    def one_minus(self, a, aout=''):
        n = self.node(unreal.MaterialExpressionOneMinus)
        return self.link(a, aout, n, '')

    def finish(self, nanite=True, extra_usage=()):
        if nanite:
            self.mat.set_editor_property('used_with_nanite', True)           # D44
        for flag in extra_usage:
            self.mat.set_editor_property(flag, True)
        res = M.recompile_material(self.mat)                              # (void in 5.x: None)
        errors = list(res) if res else []
        check(self.name + ' compiles', not errors, errors)
        check(self.name + ' saved', E.save_loaded_asset(self.mat))
        _MASTER[self.name] = self.mat
        return self.mat


def defaults():
    """Neutral defaults with the right sampler types (an engine default of the wrong compression fails the compile)."""
    d = 'pbr:plaster_int/plaster_int_'
    return (texture(d + 'basecolor.jpg', 'bc'), texture(d + 'normal.jpg', 'n'), texture(d + 'orh.png', 'orh'),
            texture(LOOK['masks']['macro_specks']['tex'], 'mask'))


def surface_core(g, bc, n, orh, mask, cloth=False):
    """Shared by M_TR_Surface, M_TR_SurfaceDisp, M_TR_Fabric. Returns (base colour node, roughness node, orh sample)."""
    S = unreal.MaterialSamplerType
    uv0 = g.node(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0)
    uv = g.mul(uv0, g.scalar('UVScale', 1.0, 'UV'))                                   # 1 / tile in metres
    uv_relief = g.mul(uv, g.scalar('ReliefRatio', 1.0, 'UV'))                         # tile / relief tile
    uv_macro = g.mul(uv0, g.scalar('MacroScale', 1.0 / 7.3, 'UV'))                    # 7.3 m: never a multiple of a wall module
    uv_macro2 = g.mul(uv0, g.scalar('MacroScale2', 1.0 / 3.1, 'UV'))
    t_bc = g.tex('BaseColorTex', bc, S.SAMPLERTYPE_COLOR, uv)
    t_n = g.tex('NormalTex', n, S.SAMPLERTYPE_NORMAL, uv_relief)
    t_orh = g.tex('ORHTex', orh, S.SAMPLERTYPE_MASKS, uv_relief)
    t_m = g.tex('MacroTex', mask, S.SAMPLERTYPE_MASKS, uv_macro)
    t_m2 = g.tex('MacroTex2', mask, S.SAMPLERTYPE_MASKS, uv_macro2)
    macro = g.mul(t_m, t_m2, 'R', 'R')                                                # two scales multiplied: no visible repeat
    # base colour: texture (or white when TextureAmount = 0: flat slots), desaturate, tint
    white = g.const3(1, 1, 1)
    col = g.lerp(white, t_bc, g.scalar('TextureAmount', 1.0), bout='RGB')
    lum = g.node(unreal.MaterialExpressionDotProduct)
    g.link(col, '', lum, 'A')
    g.link(g.const3(.3, .59, .11), '', lum, 'B')
    col = g.lerp(col, lum, g.scalar('Desaturate', 0.0))
    col = g.mul(col, g.vector('Tint', unreal.LinearColor(1, 1, 1, 1)))
    # macro variation: value only, darker where the mask is white
    mc = g.one_minus(g.mul(macro, g.scalar('MacroColor', .06, 'Macro')))
    col = g.mul(col, mc)
    # vertex colour Dirt: R ground dirt (outside), G floor-level wear (inside), B sun fade, A relief mask. VertexDirt = 0
    # unless the part really exports the layer: an FBX without colours imports WHITE and would be all dirt.
    vc = g.node(unreal.MaterialExpressionVertexColor)
    vd = g.scalar('VertexDirt', 0.0, 'Dirt')
    dirt = g.mul(g.mul(vc, vd, 'R'), g.scalar('DirtStrength', .6, 'Dirt'))
    dirt = g.sat(g.mul(dirt, g.add(g.const(.55), macro)))                             # ragged upper edge, not a ruler line
    col = g.lerp(col, g.mul(col, g.vector('DirtColor', srgb('#6B5A44'), 'Dirt')), dirt)
    wear = g.mul(g.mul(vc, vd, 'G'), g.scalar('WearStrength', .35, 'Dirt'))
    col = g.lerp(col, g.mul(col, g.const(.72)), wear)
    fade = g.mul(g.mul(vc, vd, 'B'), g.scalar('FadeStrength', .25, 'Dirt'))
    lum2 = g.node(unreal.MaterialExpressionDotProduct)
    g.link(col, '', lum2, 'A')
    g.link(g.const3(.3, .59, .11), '', lum2, 'B')
    col = g.lerp(col, g.mul(lum2, g.const(1.12)), fade)
    g.out(col, '', MP.MP_BASE_COLOR)
    # roughness = ORH.g * scale + bias + (macro - .5) * MacroRough + dirt * .15
    r = g.add(g.mul(t_orh, g.scalar('RoughScale', .4), 'G'), g.scalar('RoughBias', .4))
    r = g.add(r, g.mul(g.sub(macro, g.const(.5)), g.scalar('MacroRough', .08, 'Macro')))
    r = g.sat(g.add(r, g.mul(dirt, g.const(.15))))
    g.out(r, '', MP.MP_ROUGHNESS)
    g.out(g.scalar('Metallic', 0.0), '', MP.MP_METALLIC)
    g.out(g.scalar('Specular', .5), '', MP.MP_SPECULAR)
    g.out(t_orh, 'R', MP.MP_AMBIENT_OCCLUSION)
    # normal: lerp(flat, map, strength), normalised (import_recipe.py's own recipe)
    nb = g.lerp(g.const3(0, 0, 1), t_n, g.scalar('NormalStrength', .7), bout='RGB')
    nn = g.node(unreal.MaterialExpressionNormalize)
    g.link(nb, '', nn, 'VectorInput')
    g.out(nn, '', MP.MP_NORMAL)
    # emissive stays the game's parameter (black here; printed lit faces multiply their texture)
    ef = g.vector('EmissiveFactor', unreal.LinearColor(0, 0, 0, 1), 'Game')
    g.out(g.mul(ef, col), '', MP.MP_EMISSIVE_COLOR)
    return col, r, t_orh, vc


def build_masters():
    bc, n, orh, mask = defaults()
    S = unreal.MaterialSamplerType
    # ---- M_TR_Surface
    g = G('M_TR_Surface')
    surface_core(g, bc, n, orh, mask)
    g.finish()
    # ---- M_TR_SurfaceDisp: the same, plus Nanite displacement, inward only (decal parts lie 3 to 9 mm OUTSIDE the wall)
    g = G('M_TR_SurfaceDisp')
    _, _, t_orh, vc = surface_core(g, bc, n, orh, mask)
    # Displacement in 0..1 with the material's magnitude 2 cm and centre 1: world offset = (value - 1) * 2 cm along the normal.
    # value = 1 - (1 - height) * DisplacementCm / 2 * reliefMask ; reliefMask = lerp(1, VertexColor.A, VertexDirt)
    depth = g.mul(g.one_minus(t_orh, 'B'), g.mul(g.scalar('DisplacementCm', .6, 'Relief'), g.const(.5)))
    mask_a = g.lerp(g.const(1), vc, g.scalar('VertexDirt', 0.0, 'Dirt'), bout='A')   # same parameter name = same parameter
    # (5.8.4's Python has no MaterialProperty.MP_DISPLACEMENT: checked 18 Nov on the first engine run. The master is then the same as
    # M_TR_Surface and displacement is IMPLEMENTATION step 8, left for later; the instances and their DisplacementCm stay valid.)
    if not hasattr(MP, 'MP_DISPLACEMENT'):
        NOTES.append(['displacement_unavailable', 'MaterialProperty.MP_DISPLACEMENT missing in this engine build'])
        g.finish()
        disp_done = True
    else:
        disp_done = False
        g.out(g.one_minus(g.sat(g.mul(depth, mask_a))), '', MP.MP_DISPLACEMENT)
    try:
        if disp_done:
            raise StopIteration
        g.mat.set_editor_property('enable_tessellation', True)                       # [VERIFY] UMaterial::bEnableTessellation
        ds = g.mat.get_editor_property('displacement_scaling')                       # [VERIFY] FDisplacementScaling {magnitude, center}
        ds.set_editor_property('magnitude', 2.0)
        ds.set_editor_property('center', 1.0)
        g.mat.set_editor_property('displacement_scaling', ds)
    except StopIteration:
        pass
    except Exception as err:  # noqa: BLE001
        check('M_TR_SurfaceDisp tessellation properties', False, repr(err))
    if not disp_done:
        g.finish()
    # ---- M_TR_Fabric: cloth shading (velvet, carpet, wool, burlap): fuzz at grazing angles
    g = G('M_TR_Fabric', shading=unreal.MaterialShadingModel.MSM_CLOTH)
    surface_core(g, bc, n, orh, mask)
    g.out(g.vector('FuzzColor', srgb('#B0A99A'), 'Cloth'), '', MP.MP_SUBSURFACE_COLOR)   # Cloth: the Fuzz Color pin
    cloth_pin = next((getattr(MP, n) for n in ('MP_CUSTOM_DATA0', 'MP_CUSTOMDATA0', 'MP_CUSTOM_DATA_0') if hasattr(MP, n)), None)
    if cloth_pin is not None:
        g.out(g.scalar('Cloth', .6, 'Cloth'), '', cloth_pin)                              # Cloth: the Cloth pin
    else:
        NOTES.append(['cloth_pin_unavailable', [n for n in dir(MP) if n.startswith('MP_')]])   # (the Cloth pin then stays 1)
    g.finish()
    # ---- M_TR_Emissive: lamp lenses, bulbs, pilots, lit sign faces. Off: a milky lens that takes the room's light.
    g = G('M_TR_Emissive')
    uv0 = g.node(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0)
    uv = g.mul(uv0, g.scalar('UVScale', 1.0, 'UV'))
    face = g.lerp(g.const3(1, 1, 1), g.tex('FaceTex', bc, S.SAMPLERTYPE_COLOR, uv), g.scalar('TextureAmount', 0.0), bout='RGB')
    g.out(g.mul(face, g.vector('OffColor', srgb('#E4E0D4'))), '', MP.MP_BASE_COLOR)
    g.out(g.scalar('Roughness', .35), '', MP.MP_ROUGHNESS)
    ef = g.vector('EmissiveFactor', unreal.LinearColor(1, 1, 1, 1), 'Game')
    g.out(g.mul(ef, face), '', MP.MP_EMISSIVE_COLOR)
    g.finish()
    # ---- M_TR_Neon: a glass tube: hot near-white core seen face on, saturated colour at the grazing edge
    g = G('M_TR_Neon')
    g.out(g.vector('OffColor', srgb('#5A4A48')), '', MP.MP_BASE_COLOR)
    g.out(g.scalar('Roughness', .12), '', MP.MP_ROUGHNESS)
    ef = g.vector('EmissiveFactor', unreal.LinearColor(1, .12, .08, 1), 'Game')
    core = g.one_minus(g.node(unreal.MaterialExpressionFresnel, exponent=2.0, base_reflect_fraction=0.0))
    level = g.node(unreal.MaterialExpressionDotProduct)
    g.link(ef, '', level, 'A')
    g.link(g.const3(.34, .33, .33), '', level, 'B')
    hot = g.mul(g.mul(core, g.scalar('Core', .55)), level)                             # white added in the core, scaled by the game's level
    g.out(g.add(ef, hot), '', MP.MP_EMISSIVE_COLOR)
    g.finish()
    # ---- M_TR_Glass: thin pane; clear enough to read a lit room from the street, dirt and prints catch the light
    g = G('M_TR_Glass', blend=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    g.mat.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    uv0 = g.node(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0)
    d1 = g.tex('DirtTex', mask, S.SAMPLERTYPE_MASKS, g.mul(uv0, g.scalar('DirtScale', 1.0 / 1.7, 'UV')))
    d2 = g.tex('PrintsTex', mask, S.SAMPLERTYPE_MASKS, g.mul(uv0, g.scalar('PrintsScale', 1.0 / 0.6, 'UV')))
    dirt = g.sat(g.mul(g.add(d1, g.mul(d2, g.const(.5), 'R'), 'R'), g.scalar('Dirt', .45)))
    fres = g.node(unreal.MaterialExpressionFresnel, exponent=5.0, base_reflect_fraction=.04)
    g.out(g.lerp(g.vector('Tint', srgb('#C9D6CF')), g.vector('DirtColor', srgb('#8A7F6A')), dirt), '', MP.MP_BASE_COLOR)
    g.out(g.sat(g.add(g.scalar('Roughness', .06), g.mul(dirt, g.const(.5)))), '', MP.MP_ROUGHNESS)
    op = g.lerp(g.scalar('OpacityClear', .10), g.scalar('OpacityDirty', .55), dirt)
    g.out(g.sat(g.add(op, g.mul(fres, g.const(.5)))), '', MP.MP_OPACITY)
    g.out(g.vector('EmissiveFactor', unreal.LinearColor(0, 0, 0, 1), 'Game'), '', MP.MP_EMISSIVE_COLOR)
    g.finish(nanite=False)
    # ---- M_TR_MeshDecal: stains, wear paths, scuffs on their own thin faces. DBuffer mesh decal: lit by the wall's own
    # lighting, no sorting, no translucent overdraw. [VERIFY] mesh decals need r.DBuffer=1 (engine default) and are not Nanite.
    g = G('M_TR_MeshDecal', blend=unreal.BlendMode.BLEND_TRANSLUCENT)
    g.mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    uv0 = g.node(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0)
    art = g.tex('BaseColorTex', bc, S.SAMPLERTYPE_COLOR, g.mul(uv0, g.scalar('UVScale', 1.0, 'UV')))
    edge = g.tex('EdgeTex', mask, S.SAMPLERTYPE_MASKS, g.mul(uv0, g.scalar('EdgeScale', 1.0 / 0.9, 'UV')))
    vc = g.node(unreal.MaterialExpressionVertexColor)
    g.out(g.mul(g.lerp(g.const3(1, 1, 1), art, g.scalar('TextureAmount', 1.0), bout='RGB'), g.vector('Tint', unreal.LinearColor(1, 1, 1, 1))), '', MP.MP_BASE_COLOR)
    g.out(g.scalar('Roughness', .8), '', MP.MP_ROUGHNESS)
    a = g.lerp(g.const(1), art, g.scalar('TextureAlpha', 1.0), bout='A')
    a = g.mul(a, g.lerp(g.const(1), vc, g.scalar('VertexAlpha', 0.0), bout='A'))      # cinema's Dirt part: strength in vertex alpha
    a = g.mul(a, g.lerp(g.const(1), edge, g.scalar('EdgeBreak', .6), bout='R'))
    g.out(g.sat(g.mul(a, g.scalar('Strength', .8))), '', MP.MP_OPACITY)
    g.finish(nanite=False)
    return _MASTER


# ---------------------------------------------------------------- instances
def family(slot_name, building):
    short = slot_name.split('_', 3)[-1]                    # M_TR_<Id>_<Name> -> <Name>
    for f in LOOK['families']:
        if re.match(f['match'], short) and building in f.get('buildings', [building]):
            return short, f
    return short, None


def pick(f, key, building, short, default=None):
    """key, or key_by_building / key_by_slot (rough_by_slot, tint_by_building, desaturate_by_building)."""
    by = f.get(key + '_by_slot', {}).get(short, f.get(key + '_by_building', {}).get(building))
    if key == 'rough_bias' and short in f.get('rough_by_slot', {}):
        return f['rough_by_slot'][short]
    return by if by is not None else f.get(key, LOOK['defaults'].get(key, default))


def _uv(v):
    """uv_scale as one number: rows write 2.0 or [u, v] (the cinema); a pair takes u (the masters scale both alike)."""
    if isinstance(v, (list, tuple)):
        return float(v[0]) if v else 1.0
    return float(v or 1)


def instance(row, building, dest, part_flags=None, uv_metres=True):
    """row: one row of <id>-materials.json. part_flags: {'vertex_dirt': bool, 'displacement': bool} OR-ed over the parts that
    use the slot (the importer knows). Returns a MaterialInstanceConstant or None (None: build the row's own material)."""
    if OFF:
        return None
    part_flags = part_flags or {}
    short, f = family(row['name'], building)
    if f is None:
        return None
    if not _MASTER:
        for name, path in LOOK['masters'].items():
            _MASTER[name] = E.load_asset(path)
        if not all(_MASTER.values()):
            _MASTER.clear()
            build_masters()
    master_name = f['master']
    if master_name == 'M_TR_SurfaceDisp' and not part_flags.get('displacement'):
        master_name = 'M_TR_Surface'                        # displacement only where the part is Nanite and asks for it
    master = _MASTER.get(master_name)
    if not check(row['name'] + ' master ' + master_name, master is not None):
        return None
    path = dest + '/' + row['name']
    old = E.load_asset(path) if E.does_asset_exist(path) else None
    if old is not None and not isinstance(old, unreal.MaterialInstanceConstant):
        check(row['name'] + ' old plain material removed', E.delete_asset(path))   # same name, other class: replace
        old = None
    mic = old or T.create_asset(row['name'], dest, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mic, master)
    sc = lambda k, v: M.set_material_instance_scalar_parameter_value(mic, k, float(v))          # noqa: E731
    ve = lambda k, v: M.set_material_instance_vector_parameter_value(mic, k, v)                  # noqa: E731
    tx = lambda k, t: t is not None and M.set_material_instance_texture_parameter_value(mic, k, t)   # noqa: E731
    row_col = unreal.LinearColor(*[float(x) for x in row.get('base_color_linear', [1, 1, 1])[:3]], 1)
    tint = row_col if f.get('keep_row_color') else srgb(pick(f, 'tint', building, short, '#FFFFFF'))
    em = [float(x) for x in row.get('emission', [1, 1, 1])[:3]]
    peak = max(max(em), 1e-4)
    nits = float(f.get('nits', 0))
    # (look_materials.json row_textures: a slot's own map replaced by a prepared one, e.g. Codex's FEED & SEED for the painted sign)
    row_tex = dict(row.get('textures', {}), **LOOK.get('row_textures', {}).get(row['name'], {}))
    if master_name in ('M_TR_Surface', 'M_TR_SurfaceDisp', 'M_TR_Fabric'):
        s = LOOK['sets'].get(f.get('set', ''))
        tile = None
        if s and not f.get('keep_row_textures'):
            size = s.get('max_size', 2048)
            tx('BaseColorTex', texture(s['bc'], 'bc', size))
            if 'n' in s:
                tx('NormalTex', texture(s['n'], 'n', size))
                tx('ORHTex', texture(s['orh'], 'orh', size))
            tile = s['tile_m'][0] if isinstance(s['tile_m'], list) else s['tile_m']
            sc('ReliefRatio', tile / float(s.get('relief_tile_m', tile)))
            sc('TextureAmount', 1)
        elif f.get('keep_row_textures') and row_tex.get('base_color'):
            tx('BaseColorTex', texture(row_tex['base_color'], 'bc'))
            if row_tex.get('normal'):
                tx('NormalTex', texture(row_tex['normal'], 'n'))
            sc('TextureAmount', 1)
        else:
            sc('TextureAmount', 0)                           # flat colour slot
        if not s or 'n' not in s:
            sc('NormalStrength', 0 if not row_tex.get('normal') else pick(f, 'normal_strength', building, short))
        else:
            sc('NormalStrength', pick(f, 'normal_strength', building, short))
        keep_uv = f.get('keep_row_uv') or f.get('keep_row_textures') or not uv_metres or tile is None
        sc('UVScale', _uv(row.get('uv_scale')) if keep_uv else 1.0 / tile)
        # COLOUR IDENTITY (lead review 18 Nov 22:45: the lift had replaced the modellers' colours, the red hall went beige, the radio's
        # warm wood near black): a set adds texture, the modeller's row colour stays the slot's colour. The set is desaturated and
        # scaled so its mean equals the row colour (sets.mean_linear, measured from the source); a set marked keep_color (Codex's
        # carpet and damask) keeps its own colour; a flat slot is the row colour.
        desat = pick(f, 'desaturate', building, short, 0)
        if s and not f.get('keep_row_textures') and s.get('mean_linear') and not s.get('keep_color'):
            m = s['mean_linear']
            lum = max(.2126 * m[0] + .7152 * m[1] + .0722 * m[2], .03)
            # (a row with its own base-colour map meant row colour TIMES that map: its mean, measured from the export, is part of the colour)
            own = LOOK.get('row_texture_means', {}).get(Path(str(row.get('textures', {}).get('base_color', ''))).name)
            want = [c * (own[i] if own else 1.0) for i, c in enumerate((row_col.r, row_col.g, row_col.b))]
            tint = unreal.LinearColor(*[min(4.0, c / lum) for c in want], 1)
            desat = max(float(desat), .85)
        elif not s or f.get('keep_row_textures'):
            tint = row_col if not row_tex.get('base_color') or f.get('keep_row_color') else tint
        ve('Tint', tint)
        sc('Desaturate', desat)
        sc('RoughScale', pick(f, 'rough_scale', building, short) if (s and 'orh' in s) else 0)
        sc('RoughBias', pick(f, 'rough_bias', building, short) if (s and 'orh' in s) or 'rough_bias' in f or 'rough_by_slot' in f else float(row.get('roughness', .5)))
        sc('Metallic', f.get('metallic', row.get('metallic', 0)))
        sc('MacroColor', pick(f, 'macro_color', building, short))
        sc('MacroRough', pick(f, 'macro_rough', building, short))
        m = LOOK['masks'].get(pick(f, 'macro', building, short))
        if m:
            t = texture(m['tex'], 'mask')
            tx('MacroTex', t)
            tx('MacroTex2', t)
            # macro size (19 Nov): family macro_tile_m, else the mask's tile_m (fingerprints, scratches are object scale), else 7.3 m;
            # the second layer at 3.1 / 7.3 of it, as the master defaults. Before this every mask tiled at 7.3 m (fingerprints ~0.3 m wide).
            mt = float(f.get('macro_tile_m', m.get('tile_m', LOOK['defaults'].get('macro_tile_m', 7.3))))
            sc('MacroScale', 1.0 / mt)
            sc('MacroScale2', 1.0 / (mt * 3.1 / 7.3))
        sc('VertexDirt', 1 if (f.get('vertex_dirt') and part_flags.get('vertex_dirt')) else 0)
        if master_name == 'M_TR_SurfaceDisp':
            sc('DisplacementCm', f.get('displacement_cm', .6))
        if master_name == 'M_TR_Fabric':
            ve('FuzzColor', srgb(f.get('fuzz', '#B0A99A')))
            sc('Cloth', f.get('cloth', .6))
        strength = float(row.get('emission_strength', 0))
        ve('EmissiveFactor', unreal.LinearColor(em[0] * strength, em[1] * strength, em[2] * strength, 1))
    elif master_name in ('M_TR_Emissive', 'M_TR_Neon'):
        # colour from the row (normalised), level from the look: EmissiveFactor = colour * nits at group level 1
        ve('EmissiveFactor', unreal.LinearColor(em[0] / peak * nits, em[1] / peak * nits, em[2] / peak * nits, 1))
        ve('OffColor', srgb(f.get('off_color', '#D9D2C0')))
        if master_name == 'M_TR_Neon':
            sc('Core', f.get('core', .55))
        elif row_tex.get('base_color'):
            tx('FaceTex', texture(row_tex['base_color'], 'bc'))
            sc('TextureAmount', 1)
            sc('UVScale', _uv(row.get('uv_scale')))
    elif master_name == 'M_TR_Glass':
        ve('Tint', row_col if f.get('keep_row_color') else srgb(f.get('tint', '#C9D6CF')))
        for key, par in (('opacity_clear', 'OpacityClear'), ('opacity_dirty', 'OpacityDirty'), ('dirt', 'Dirt'), ('roughness', 'Roughness')):
            if key in f:
                sc(par, f[key])
        for key, par in (('dirt_mask', 'DirtTex'), ('prints_mask', 'PrintsTex')):
            if f.get(key) in LOOK['masks']:
                tx(par, texture(LOOK['masks'][f[key]]['tex'], 'mask'))
    elif master_name == 'M_TR_MeshDecal':
        if row_tex.get('base_color'):
            tx('BaseColorTex', texture(row_tex['base_color'], 'bc'))
            sc('TextureAmount', 1)
            sc('TextureAlpha', 1 if row.get('opacity_from_base_color') else 0)
        else:
            sc('TextureAmount', 0)
            sc('TextureAlpha', 0)
        ve('Tint', row_col)
        sc('UVScale', _uv(row.get('uv_scale')))
        sc('VertexAlpha', 1 if part_flags.get('vertex_alpha') else 0)
        sc('Strength', float(f.get('strength', .8)) * float(row.get('alpha', 1) if row.get('alpha', 1) < 1 else 1))
        if f.get('edge_mask') in LOOK['masks']:
            tx('EdgeTex', texture(LOOK['masks'][f['edge_mask']]['tex'], 'mask'))
    M.update_material_instance(mic)
    check(row['name'] + ' instance saved', E.save_loaded_asset(mic))
    if f['match'] == '.*':
        NOTES.append(['look_unmapped', row['name']])
    return mic


if __name__ == '__main__' or os.environ.get('S47_TOWNREMODEL_LOOK_BUILD') == '1':
    unreal.log('S47 TOWN LOOK MaterialProperty names: ' + ' '.join(n for n in dir(MP) if n.startswith('MP_')))
    report = Path(os.environ.get('S47_TOWNREMODEL_LOOK_REPORT', str(Path.home() / 'scratch-bm/townremodel/look-masters.json')))
    report.parent.mkdir(parents=True, exist_ok=True)
    try:
        build_masters()
        out = {'status': 'FAIL' if FAILS else 'PASS', 'masters': sorted(_MASTER), 'failed': FAILS, 'engine': unreal.SystemLibrary.get_engine_version()}
    except Exception as err:  # noqa: BLE001
        import traceback
        out = {'status': 'FAIL', 'error': traceback.format_exc(), 'failed': FAILS}
    report.write_text(json.dumps(out, indent=1) + '\n')
    if out['status'] != 'PASS':
        raise AssertionError('S47 TOWN LOOK MASTERS FAIL ' + json.dumps(out.get('failed') or out.get('error'), default=str)[:2000])
    unreal.log('S47 TOWN LOOK MASTERS PASS')
