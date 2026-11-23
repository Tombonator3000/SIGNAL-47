"""Tom's Fab/Megascans of 23 November, list A (prepared by prepare.py) into /Game/Licensed/Fab20261123. Unreal Python.

Run by run_import.sh (the engine queue, the editor closed, no game, no other engine job; README.md has the exact command). The
helpers are fab20261116/import_assets.py's own (texture, new_material, finish, node, wire, prop, require), loaded from its file and
pointed here; the meshes go through the measured FBX recipe (fieldintegration/import_recipe.py). Neither file is changed.

S47_FAB_1123_OUT: the prepared folder (default ~/Assets/fab-20261123, with manifest.json). S47_FAB_1123_ONLY: a comma list of parts
(surfaces, masters, instances, meshes). Report: <OUT>/import-report.json, status PASS_FAB1123 when every part passed, every mesh is the
size Megascans gives with its height on Unreal's Z, and the two signs' rows in Config/Props/catalogue.json say what was measured here.
Owns only /Game/Licensed/Fab20261123 (Content/Licensed is ignored by Git; /Game/Licensed is cooked whole).

- surfaces: T_Fab1123_{CrackedMud,MudCoarse,GravelRoad}_{BaseColor,Normal,ORH}: 2K at most, sRGB only on colour, the normal as
  TC_NORMALMAP without a green flip (prepare.py made it DirectX), ORH (AO, roughness, height) as masks.
- masters: M_Fab1123_WorldSurface (a surface laid from above in road-local metres, for meshes with poor UVs: the mud's patches; marked
  for instanced and Nanite meshes, the game refuses it otherwise) and M_Fab1123_SurfaceDecal (the same as a deferred decal: a Shape
  picture on the decal's own UV, a soft region in road-local metres torn by noise, none on a face that stands).
- instances: MI_Fab1123_StockMud (the mud coarse scan, darker and wetter), MI_Fab1123_Playa (the dry cracked mud),
  MI_Fab1123_LotGravel (the gravel dirt road under the old lot's outline). Each value is read back from the instance (UE 5.8's
  MaterialEditingLibrary setters return false whatever they do).
- meshes: SM_Fab1123_{CliffXL02,CliffXL06,CliffXL14,Cactus11,BranchCactus,SignKeepOut,SignHighVoltage}: one material each, usable on
  instances (and Nanite for the cliffs), three LODs in LOD0's frame (within 1 % of the mesh's longest side, at least 3 cm), no
  collision but a box on the signs (sight and use rays). Each is imported and checked in Meshes/Incoming and moved into Meshes only
  when it passed. A mesh that is not the size Megascans gives (any axis: their "height" of a plant is its depth, which is why the 16 Nov
  cactus was thrown out), whose height is not on Z (against the FBX measured by prepare.py) or that fails any other check is deleted
  from Incoming, and what stood in Meshes before (an earlier run's) stays.

S47_FAB_1123_LIST=B (run_import.sh B): list B instead, from manifest-b.json (prepare.py B) into the same folder, the meshes part only:
SM_Fab1123_<Role> for the office kit, the dressing and the gas station's pump (29), the same checks and the same staging through
Meshes/Incoming, a box for sight and use rays where the manifest says 'box' (furniture, the posts, the pump) and none on cables, paper
and small things. Every mesh but the pump has a row fab1123b<Role> in Config/Props/catalogue.json, which must give its path, the size
measured here (3 cm) and the front prepare.py read off the views (the import measures the FBX to Unreal turn and refuses a front on
any other than (x,-y,z), the one every A mesh came in on). Report: <OUT>/import-report-b.json, status PASS_FAB1123B. List A's
manifest, report and assets are not touched.
"""
from pathlib import Path
import importlib.util
import json
import os
import re
import sys
import traceback

import unreal

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('S47_FAB_1123_OUT', str(Path.home() / 'Assets/fab-20261123')))
LIST = (os.environ.get('S47_FAB_1123_LIST') or 'A').strip().upper()
# Each list its own manifest, report and status (list A's names as they were).
NAMES = {'A': ('manifest.json', 'import-report.json', 'import-recipe-report.json', 'PASS_FAB1123'),
         'B': ('manifest-b.json', 'import-report-b.json', 'import-recipe-report-b.json', 'PASS_FAB1123B')}
MANIFEST, REPORT_FILE, RECIPE_REPORT, PASS = NAMES.get(LIST, NAMES['A'])
os.environ['S47_FIELD_REPORT'] = str(ROOT / RECIPE_REPORT)   # before import_recipe loads (fab20261116 only sets a default)
DEST = '/Game/Licensed/Fab20261123'
OWNER = 'S47Fab1123_v1'


def tool(name):
    """A sibling tool folder; a sparse worktree may lack it, then the main copy's (S47_TOOLS overrides; the folders are the same)."""
    for root in (os.environ.get('S47_TOOLS'), HERE.parent, Path.home() / 'SIGNAL-47/unreal/Signal47/Tools'):
        if root and (Path(root) / name).is_dir():
            return Path(root) / name
    raise FileNotFoundError('no Tools/%s beside %s or in ~/SIGNAL-47' % (name, HERE))


sys.path.insert(0, str(tool('fieldintegration')))
import import_recipe as R  # noqa: E402


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


F16 = _load('fab1116_import_assets', tool('fab20261116') / 'import_assets.py')
REPORT = {'status': 'RUNNING', 'list': LIST, 'dest': DEST, 'checks': [], 'parts': {}}


def flush():
    """The report, under this list's own name (fab20261116's flush writes import-report.json; its require calls it by this name)."""
    (ROOT / REPORT_FILE).write_text(json.dumps(REPORT, indent=1, ensure_ascii=False) + '\n')


# fab20261116's helpers, pointed at this folder, this owner and this report
F16.DEST, F16.OWNER, F16.ROOT, F16.REPORT, F16.flush = DEST, OWNER, ROOT, REPORT, flush
E, L, T, TC = F16.E, F16.L, F16.T, F16.TC
require, node, wire, prop = F16.require, F16.node, F16.wire, F16.prop
R.check = require

NOISE = '/Game/FreeformTerrain/T_FF_Noise'
WHITE = '/Engine/EngineResources/WhiteSquareTexture'
LOT_SHAPE = '/Game/Lived/Town/Materials/Textures/T_M_Lived_LotGravel'
# The catalogue's rows (Config/Props/catalogue.json) the placements stand these by: list A's two signs; every one of list B but the gas
# station's pump (S47Fab1123B swaps that itself, behind s47.look.Fab1123Pump).
B_ROLES = ('Desk', 'FilingCabinet', 'Chair', 'DrawerUnit', 'MapRoll', 'Pinboard', 'Shelf', 'Calendar', 'FilePapers', 'Fan', 'Lamp',
           'Radiator', 'ElectricalBox', 'ElectricalCabinet', 'PowerCable', 'RadioCable', 'FireAlarmBox', 'HandTools', 'MetalTable',
           'Toolbox', 'CementBags', 'TrashCan', 'Mailbox', 'Newspaper', 'CrushedCan', 'Tarp', 'WireSpool', 'RustyWheel', 'GasPump')
CATALOGUE_IDS = {'SignKeepOut': 'fab1123KeepOut', 'SignHighVoltage': 'fab1123HighVoltage'} if LIST != 'B' else \
    {r: 'fab1123b' + r for r in B_ROLES if r != 'GasPump'}
LOG = {'pos': 0}

# ---------------------------------------------------------------- the materials' code (checked against its inputs before it is used)

UV_HLSL = 'return (World.xy * 0.01 - Origin.xy) / max(Span, 0.01);'
BIG_HLSL = 'return float2(UV.x * 0.28 - UV.y * 0.96, UV.x * 0.96 + UV.y * 0.28) * 0.31 + float2(0.37, 0.11);'
ROUGH_HLSL = 'return saturate(Rough * Scale + Add);'
AO_HLSL = 'return lerp(1.0, AO, saturate(K));'
# Where a decal lies (0-1): the Shape picture's alpha on the decal's own UV, times a soft region in road-local metres (Region: middle
# x, z and radii; radii 0: everywhere), turned by Turn and torn at its edge by the noise over TearSpan metres, times none on a face
# that stands (the surface's slope from its screen derivatives, as M_S47_FarmGroundPatch). No early return: every pixel runs the
# samples and the derivatives.
DECAL_HLSL = """
float2 p = World.xy * 0.01;
float2 r = p - Origin.xy;
float2 c = r - Region.xy;
float ca = cos(Turn), sa = sin(Turn);
float2 q = float2(c.x * ca + c.y * sa, -c.x * sa + c.y * ca);
float2 rad = max(Region.zw, float2(0.01, 0.01));
float d = length(q / rad);
float n1 = Texture2DSample(Noise, NoiseSampler, r / max(TearSpan, 1.0)).g;
float n2 = Texture2DSample(Noise, NoiseSampler, r / max(TearSpan * 0.29, 1.0) + 0.37).r;
float e = d + (n1 * 0.7 + n2 * 0.3 - 0.5) * Tear / max(min(rad.x, rad.y), 0.01);
float f = max(Fade, 0.01) / max(min(rad.x, rad.y), 0.01);
float inside = 1.0 - smoothstep(1.0 - f, 1.0, e);
float region = Region.z > 0.0 ? inside : 1.0;
float3 n = cross(ddx(World), ddy(World));
float up = abs(n.z) / max(length(n), 0.000001);
return saturate(Shape * region * smoothstep(0.55, 0.85, up) * Opacity);
"""
SWIZZLE = re.compile(r'\b([A-Za-z_]\w*)\.([xyzwrgba]{1,4})\b')


def lint(code, widths):
    """Every .xyzw a Custom node's code reads on an input against the channels that input carries (d181: a VectorParameter's unnamed pin
    is RGB, and Region.w would not compile)."""
    bad = []
    for name, sw in SWIZZLE.findall(code):
        if name not in widths:
            continue
        top = max('xyzw'.find(ch) if ch in 'xyzw' else 'rgba'.find(ch) for ch in sw)
        if top >= widths[name]:
            bad.append('%s.%s reads channel %d of %d' % (name, sw, top, widths[name]))
    return bad


def custom(mat, code, inputs, output, x, y):
    """A Custom node with the named inputs (name -> (expression, pin, channels)); linted first."""
    problems = lint(code, {k: v[2] for k, v in inputs.items()})
    require('custom code reads only the channels it is given', not problems, problems)
    n = node(mat, unreal.MaterialExpressionCustom, x, y, code=code, output_type=output)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    n.set_editor_property('inputs', pins)
    for name, (expr, out, _) in inputs.items():
        wire(expr, out, n, name)
    return n


def vec4(mat, vec, x, y):
    """A VectorParameter as a float4 (its unnamed pin is RGB only)."""
    a = node(mat, unreal.MaterialExpressionAppendVector, x, y)
    wire(vec, '', a, 'A')
    wire(vec, 'A', a, 'B')
    return a


def log_errors(names):
    log = Path(unreal.Paths.project_log_dir()) / (unreal.SystemLibrary.get_game_name() + '.log')
    if not log.exists():
        return []
    with log.open('rb') as f:
        f.seek(LOG['pos'])
        text = f.read().decode('utf-8', 'replace')
    return [l.strip() for l in text.splitlines() if any(n in l for n in names) and ('Failed to compile Material' in l or ': error' in l or 'out of bounds' in l)]


def compiled(names):
    try:
        unreal.AssetCompilingManager.get().finish_all_compilation()
    except Exception:
        pass
    errors = log_errors(names)
    require('no material errors in the log: ' + ', '.join(names), not errors, errors)


# ---------------------------------------------------------------- surfaces

def surfaces(m):
    src = ROOT / 'prepared/surfaces'
    out = REPORT['parts'].setdefault('surfaces', {})
    for role, row in m['surfaces'].items():
        files = row['files']
        got = {'BaseColor': F16.texture(src / files['BaseColor'], 'Surfaces', 'T_Fab1123_%s_BaseColor' % role, True, TC.TC_DEFAULT),
               'Normal': F16.texture(src / files['Normal'], 'Surfaces', 'T_Fab1123_%s_Normal' % role, False, TC.TC_NORMALMAP),
               'ORH': F16.texture(src / files['ORH'], 'Surfaces', 'T_Fab1123_%s_ORH' % role, False, TC.TC_MASKS)}
        for t in got.values():
            t.set_editor_property('address_x', unreal.TextureAddress.TA_WRAP)
            t.set_editor_property('address_y', unreal.TextureAddress.TA_WRAP)
            require('saved ' + t.get_name(), E.save_loaded_asset(t, only_if_is_dirty=False))
        out[role] = {k: v.get_path_name() for k, v in got.items()}
        out[role]['span_m'] = row['span_m']


def tex(role, kind):
    t = E.load_asset('%s/Surfaces/T_Fab1123_%s_%s' % (DEST, role, kind))
    require('texture T_Fab1123_%s_%s' % (role, kind), isinstance(t, unreal.Texture2D))
    return t


# ---------------------------------------------------------------- masters

def layer(mat, defaults):
    """The scan laid from above: road-local metres (Origin: the road's origin in the world's metres; SpanM: the scan's own size), a
    second, larger and turned sample of the colour a third in (as M_Fab1116_Asphalt), AO, roughness scaled and the normal's strength.
    Returns (colour, normal, roughness, ao) expressions."""
    colour = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    masks = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1900, 0)
    origin = node(mat, unreal.MaterialExpressionVectorParameter, -1900, 120, parameter_name='Origin', default_value=unreal.LinearColor(0, 0, 0, 0))
    span = node(mat, unreal.MaterialExpressionScalarParameter, -1900, 240, parameter_name='SpanM', default_value=2.)
    uv = custom(mat, UV_HLSL, {'World': (wp, '', 3), 'Origin': (origin, '', 3), 'Span': (span, '', 1)}, unreal.CustomMaterialOutputType.CMOT_FLOAT2, -1650, 80)
    big = custom(mat, BIG_HLSL, {'UV': (uv, '', 2)}, unreal.CustomMaterialOutputType.CMOT_FLOAT2, -1450, 200)
    c1 = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1150, -300, parameter_name='BaseColor', texture=defaults['BaseColor'], sampler_type=colour)
    wire(uv, '', c1, 'UVs')
    c2 = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1150, -120, parameter_name='BaseColor', texture=defaults['BaseColor'], sampler_type=colour)
    wire(big, '', c2, 'UVs')
    mix = node(mat, unreal.MaterialExpressionLinearInterpolate, -900, -220, const_alpha=.33)
    wire(c1, 'RGB', mix, 'A')
    wire(c2, 'RGB', mix, 'B')
    orh = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1150, 300, parameter_name='ORH', texture=defaults['ORH'], sampler_type=masks)
    wire(uv, '', orh, 'UVs')
    aok = node(mat, unreal.MaterialExpressionScalarParameter, -1150, 480, parameter_name='AOStrength', default_value=.7)
    ao = custom(mat, AO_HLSL, {'AO': (orh, 'R', 1), 'K': (aok, '', 1)}, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -900, 380)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -900, -400, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    tinted = node(mat, unreal.MaterialExpressionMultiply, -700, -300)
    wire(mix, '', tinted, 'A')
    wire(tint, 'RGB', tinted, 'B')
    shaded = node(mat, unreal.MaterialExpressionMultiply, -550, -250)
    wire(tinted, '', shaded, 'A')
    wire(ao, '', shaded, 'B')
    n = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1150, 60, parameter_name='Normal', texture=defaults['Normal'], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(uv, '', n, 'UVs')
    flat = node(mat, unreal.MaterialExpressionConstant3Vector, -900, 150, constant=unreal.LinearColor(0, 0, 1, 0))
    strength = node(mat, unreal.MaterialExpressionScalarParameter, -900, 240, parameter_name='NormalStrength', default_value=.85)
    nl = node(mat, unreal.MaterialExpressionLinearInterpolate, -700, 100)
    wire(flat, '', nl, 'A')
    wire(n, 'RGB', nl, 'B')
    wire(strength, '', nl, 'Alpha')
    nn = node(mat, unreal.MaterialExpressionNormalize, -550, 100)
    wire(nl, '', nn, 'VectorInput')
    rs = node(mat, unreal.MaterialExpressionScalarParameter, -1150, 620, parameter_name='RoughnessScale', default_value=1.)
    ra = node(mat, unreal.MaterialExpressionScalarParameter, -1150, 700, parameter_name='RoughnessAdd', default_value=0.)
    rough = custom(mat, ROUGH_HLSL, {'Rough': (orh, 'G', 1), 'Scale': (rs, '', 1), 'Add': (ra, '', 1)}, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -900, 600)
    return shaded, nn, rough, (orh, 'R'), wp, origin


def masters(m):
    out = REPORT['parts'].setdefault('masters', {})
    defaults = {k: tex('MudCoarse', k) for k in ('BaseColor', 'Normal', 'ORH')}
    # the surface: the mud's patches (an instanced dome, laid from above)
    mat = F16.new_material('Surfaces', 'M_Fab1123_WorldSurface')
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    colour, normal, rough, (orh, ao_pin), _, _ = layer(mat, defaults)
    prop(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
    prop(normal, '', unreal.MaterialProperty.MP_NORMAL)
    prop(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    prop(orh, ao_pin, unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    for flag in ('used_with_instanced_static_meshes', 'used_with_nanite'):
        mat.set_editor_property(flag, True)
    F16.finish(mat, 'M_Fab1123_WorldSurface')
    out['surface'] = mat.get_path_name()
    # the decal: the playa and the gravel lots
    noise = E.load_asset(NOISE)
    require('noise texture ' + NOISE, isinstance(noise, unreal.Texture2D))
    white = unreal.load_asset(WHITE)
    require('white square texture', isinstance(white, unreal.Texture2D))
    dec = F16.new_material('Surfaces', 'M_Fab1123_SurfaceDecal')
    dec.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    dec.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    colour, normal, rough, _, wp, origin = layer(dec, defaults)
    prop(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
    prop(normal, '', unreal.MaterialProperty.MP_NORMAL)
    prop(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    duv = node(dec, unreal.MaterialExpressionTextureCoordinate, -1150, 900)
    shape = node(dec, unreal.MaterialExpressionTextureSampleParameter2D, -950, 900, parameter_name='Shape', texture=white,
                 sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    wire(duv, '', shape, 'UVs')
    nt = node(dec, unreal.MaterialExpressionTextureObject, -950, 1100, texture=noise, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    region = vec4(dec, node(dec, unreal.MaterialExpressionVectorParameter, -1150, 1250, parameter_name='Region', default_value=unreal.LinearColor(0, 0, 0, 0)), -950, 1250)
    s = lambda name, v, y: node(dec, unreal.MaterialExpressionScalarParameter, -1150, y, parameter_name=name, default_value=v)
    opacity = custom(dec, DECAL_HLSL, {
        'World': (wp, '', 3), 'Origin': (origin, '', 3), 'Region': (region, '', 4), 'Noise': (nt, '', 0), 'Shape': (shape, 'A', 1),
        'Turn': (s('Turn', 0., 1350), '', 1), 'Fade': (s('Fade', 12., 1420), '', 1), 'Tear': (s('Tear', 14., 1490), '', 1),
        'TearSpan': (s('TearSpan', 60., 1560), '', 1), 'Opacity': (s('Opacity', .92, 1630), '', 1)},
        unreal.CustomMaterialOutputType.CMOT_FLOAT1, -650, 1100)
    prop(opacity, '', unreal.MaterialProperty.MP_OPACITY)
    F16.finish(dec, 'M_Fab1123_SurfaceDecal')
    out['decal'] = dec.get_path_name()
    compiled(['M_Fab1123_WorldSurface', 'M_Fab1123_SurfaceDecal'])


# ---------------------------------------------------------------- instances

def instance(name, parent_path, textures, scalars, vectors):
    path = DEST + '/Surfaces/' + name
    F16.owned_or_new(path)
    mi = E.load_asset(path) if E.does_asset_exist(path) else \
        T.create_asset(name, DEST + '/Surfaces', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    parent = E.load_asset(parent_path)
    require('parent ' + parent_path, isinstance(parent, unreal.Material))
    L.set_material_instance_parent(mi, parent)
    # Every name one the parent has (a misspelt one would be set on the instance and do nothing).
    names = {'texture': {str(n) for n in L.get_texture_parameter_names(parent)}, 'scalar': {str(n) for n in L.get_scalar_parameter_names(parent)},
             'vector': {str(n) for n in L.get_vector_parameter_names(parent)}}
    for kind, given in (('texture', textures), ('scalar', scalars), ('vector', vectors)):
        require(name + ' ' + kind + ' parameters on ' + parent.get_name(), set(given) <= names[kind], sorted(set(given) - names[kind]))
    # The setters are not asked: in UE 5.8 MaterialEditingLibrary's SetMaterialInstance*ParameterValue return false whatever happens
    # (bResult is never set; the 23 Nov run stopped on the first one). What the instance reads back is the check.
    for k, v in textures.items():
        L.set_material_instance_texture_parameter_value(mi, k, v)
    for k, v in scalars.items():
        L.set_material_instance_scalar_parameter_value(mi, k, float(v))
    for k, v in vectors.items():
        L.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v))
    L.update_material_instance(mi)
    for k, v in textures.items():
        got = L.get_material_instance_texture_parameter_value(mi, k)
        require(name + ' texture ' + k + ' reads back', got is not None and got.get_path_name() == v.get_path_name(), got.get_path_name() if got else None)
    for k, v in scalars.items():
        got = L.get_material_instance_scalar_parameter_value(mi, k)
        require(name + ' scalar ' + k + ' reads back', abs(got - float(v)) < 1e-4, {'want': float(v), 'got': got})
    for k, v in vectors.items():
        got = L.get_material_instance_vector_parameter_value(mi, k)
        have = [got.r, got.g, got.b, got.a]
        require(name + ' vector ' + k + ' reads back', all(abs(a - float(b)) < 1e-4 for a, b in zip(have, v)), {'want': list(v), 'got': have})
    E.set_metadata_tag(mi, 'S47Owner', OWNER)
    require(name + ' saved', E.save_loaded_asset(mi, only_if_is_dirty=False))
    return mi.get_path_name()


def instances(m):
    out = REPORT['parts'].setdefault('instances', {})
    S = lambda role: {k: tex(role, k) for k in ('BaseColor', 'Normal', 'ORH')}
    span = lambda role: m['surfaces'][role]['span_m']
    surface, decal = DEST + '/Surfaces/M_Fab1123_WorldSurface', DEST + '/Surfaces/M_Fab1123_SurfaceDecal'
    # The mud round the tank: darker and wetter than the scan (S47Fab1123 sets nothing more on it).
    out['StockMud'] = instance('MI_Fab1123_StockMud', surface, S('MudCoarse'),
                               {'SpanM': span('MudCoarse'), 'NormalStrength': .9, 'RoughnessScale': .55, 'RoughnessAdd': -.04, 'AOStrength': .8},
                               {'Tint': (.62, .54, .47, 1)})
    # The playa: its region, turn and origin are set by S47TerrainOwned on its own instance; these are the look's.
    out['Playa'] = instance('MI_Fab1123_Playa', decal, S('CrackedMud'),
                            {'SpanM': span('CrackedMud'), 'NormalStrength': .9, 'AOStrength': .75, 'Opacity': .95, 'Fade': 14., 'Tear': 16., 'TearSpan': 60.},
                            {'Tint': (1., .97, .93, 1)})
    # The gravel lots: the old lot picture's ragged outline (S47Fab1123 sets it again at run time), no region.
    shape = E.load_asset(LOT_SHAPE)
    require('old lot outline ' + LOT_SHAPE, isinstance(shape, unreal.Texture2D))
    out['LotGravel'] = instance('MI_Fab1123_LotGravel', decal, dict(S('GravelRoad'), Shape=shape),
                                {'SpanM': span('GravelRoad'), 'NormalStrength': .8, 'AOStrength': .6, 'Opacity': .92},
                                {'Tint': (1.04, .97, .86, 1)})


# ---------------------------------------------------------------- meshes

UE_MAPS = {   # FBX (Z up, prepare.py) -> Unreal, as (axis, sign) per Unreal axis
    '(x,-y,z)': ((0, 1), (1, -1)), '(x,y,z)': ((0, 1), (1, 1)), '(-x,y,z)': ((0, -1), (1, 1)), '(-x,-y,z)': ((0, -1), (1, -1)),
    '(-y,-x,z)': ((1, -1), (0, -1)), '(y,x,z)': ((1, 1), (0, 1)), '(-y,x,z)': ((1, -1), (0, 1)), '(y,-x,z)': ((1, 1), (0, -1))}


def mapping_of(row, lo, hi):
    """Which of the eight turns and mirrors about Z takes the FBX's bounds to the imported mesh's (cm), and how far off it is."""
    best = None
    for name, ((ax, sx), (ay, sy)) in UE_MAPS.items():
        err = 0.
        for k, (axis, sign) in enumerate(((ax, sx), (ay, sy))):
            a, b = row['fbx_min_m'][axis] * 100 * sign, row['fbx_max_m'][axis] * 100 * sign
            err = max(err, abs(min(a, b) - lo[k]), abs(max(a, b) - hi[k]))
        err = max(err, abs(row['fbx_min_m'][2] * 100 - lo[2]), abs(row['fbx_max_m'][2] * 100 - hi[2]))
        if best is None or err < best[1]:
            best = (name, err)
    return best


def front_in_ue(row, mapping):
    if not row.get('front_fbx'):
        return None
    (ax, sx), (ay, sy) = UE_MAPS[mapping]
    axis, sign = 'XYZ'.index(row['front_fbx'][1]), 1 if row['front_fbx'][0] == '+' else -1
    for k, (a, s) in enumerate(((ax, sx), (ay, sy))):
        if a == axis:
            return ('+' if sign * s > 0 else '-') + 'XY'[k]
    return None


def catalogue():
    for root in (HERE.parent.parent / 'Config/Props', Path.home() / 'SIGNAL-47/unreal/Signal47/Config/Props'):
        f = root / 'catalogue.json'
        if f.is_file():
            return json.loads(f.read_text()).get('models', {}), str(f)
    return {}, None


INCOMING = DEST + '/Meshes/Incoming'   # a mesh is imported and checked here, and moved into Meshes only when it passed
ASIDE = DEST + '/Meshes/Previous'      # what stood in Meshes, kept until the new one is in its place


def lod_tolerance_cm(mesh):
    """How far a reduced LOD's bounds may lie from LOD0's: 1 % of the mesh's longest side, at least 6 cm (a small radiator's LOD2 drifts 5.3 cm). A
    turned LOD (what LOD-AUDIT is for) is off by metres; a 54 m cliff's LOD2 drifts 27.8 cm, a 26 m one's 18.1 cm (23 Nov second
    run; they are Nanite and drawn from LOD0), a sign's under 1."""
    b = mesh.get_bounding_box()
    return max(6.0, .01 * max(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z))


def recover(stem):
    """A run that stopped between moving the old mesh aside and the new one in: the old one back. Leftovers in Incoming go."""
    final, aside, staged = DEST + '/Meshes/' + stem, ASIDE + '/' + stem, INCOMING + '/' + stem
    if E.does_asset_exist(aside):
        there = E.load_asset(final) if E.does_asset_exist(final) else None
        if there is None:
            require('the mesh set aside by an earlier run back in ' + final, E.rename_asset(aside, final))
        elif there.get_path_name().split('.')[0] == final:
            E.delete_asset(aside)   # (the new one got in; only the old copy's delete was cut short)
        else:   # (a redirector in Meshes to the copy set aside: the redirector goes, the old mesh back in its place)
            require('the redirector in ' + final + ' cleared', E.delete_asset(final))
            require('the mesh set aside by an earlier run back in ' + final, E.rename_asset(aside, final))
    if E.does_asset_exist(staged):
        require('an earlier run\'s unchecked ' + staged + ' cleared', E.delete_asset(staged))


def settle(stem):
    """The checked mesh from Incoming into Meshes. What stood there is moved aside first and deleted only once the new one is in; if
    the new one does not go in, the old one goes back."""
    final, aside, staged = DEST + '/Meshes/' + stem, ASIDE + '/' + stem, INCOMING + '/' + stem
    had = E.does_asset_exist(final)
    if had:
        require('what stood in ' + final + ' set aside', E.rename_asset(final, aside))
        if E.does_asset_exist(final):
            # a redirector left behind by the rename (the old mesh had referencers): it goes, so the new one can take the name;
            # if anything else stands there, the old mesh goes back and the step fails
            if not (E.load_asset(final) is not None and E.load_asset(final).get_path_name().split('.')[0] != final and E.delete_asset(final)):
                back = not E.does_asset_exist(final) and E.rename_asset(aside, final)
                require('what stood in ' + final + ' set aside', False, {'before': 'back in place' if back else 'left at ' + aside})
    if not E.rename_asset(staged, final):
        back = had and E.rename_asset(aside, final)
        require('the new mesh into ' + final, False, {'before': 'back in place' if back else ('left at ' + aside + ' (the next run puts it back)' if had else 'none')})
    if had:
        E.delete_asset(aside)
    mesh = E.load_asset(final)
    require(stem + ' in its place', isinstance(mesh, unreal.StaticMesh) and E.save_loaded_asset(mesh, only_if_is_dirty=False), final)
    return mesh


def empty_dir(path):
    if E.does_directory_exist(path) and not E.list_assets(path, recursive=True, include_folder=False):
        E.delete_directory(path)


def meshes(m):
    out = REPORT['parts'].setdefault('meshes', {})
    cat, cat_file = catalogue()
    REPORT['catalogue'] = {'file': cat_file, 'rows': {}, 'ok': True}
    for row in m['meshes']:
        role = row['role']
        fbx = ROOT / 'prepared' / row['fbx']
        stem = fbx.stem
        staged = INCOMING + '/' + stem
        try:
            # (a rerun that fails leaves the mesh an earlier run put in Meshes: the import, every check and the save are on a copy in
            # Incoming, and only a mesh that passed takes its place; 23 Nov: the old loop imported over it and deleted it on a failure)
            recover(stem)
            mesh = R.import_mesh(fbx, INCOMING)
            require(role + ' imported as ' + staged, mesh.get_path_name().split('.')[0] == staged, mesh.get_path_name())
            textures = {k: str(ROOT / 'prepared' / v) for k, v in row['files'].items() if k in ('base_color', 'normal', 'roughness', 'metallic')}
            material = R.material({'name': 'M_Fab1123_' + role, 'roughness': .8, 'metallic': 0., 'specular': .5, 'normal_strength': 1.,
                                   'textures': textures}, DEST + '/Meshes/Materials', ROOT / 'prepared')
            # Every one may go on instances (RouteNature, the range's foot); the cliffs are Nanite, and a Nanite mesh whose material is not
            # marked for it is grey in the packaged game (D44). The game refuses a mesh whose material lacks the usage it needs.
            material.set_editor_property('used_with_instanced_static_meshes', True)
            if row.get('nanite'):
                material.set_editor_property('used_with_nanite', True)
            F16.finish(material, 'M_Fab1123_' + role)
            for i in range(len(mesh.get_editor_property('static_materials'))):
                mesh.set_material(i, material)
            mesh.set_editor_property('allow_cpu_access', False)
            R.S.remove_collisions(mesh)
            if row['kind'] == 'sign' or row.get('collision') == 'box':
                # a box for sight and the use ray (S47Props answers the use ray only for what replaces something: these do not; list B:
                # furniture, the posts and the pump; the walk is the placement's own)
                require(role + ' box collision', R.S.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX) >= 0)
            options = unreal.StaticMeshReductionOptions()
            options.set_editor_property('auto_compute_lod_screen_size', False)
            levels = []
            for ratio, screen in ((1., 1.), (.45, .25), (.15, .07)):
                s = unreal.StaticMeshReductionSettings()
                s.set_editor_property('percent_triangles', ratio)
                s.set_editor_property('screen_size', screen)
                levels.append(s)
            options.set_editor_property('reduction_settings', levels)
            require(role + ' LODs', R.S.set_lods(mesh, options) == 3)
            tolerance = lod_tolerance_cm(mesh)
            try:
                R.check_lod_frames(mesh, role, tolerance)   # LOD-AUDIT: every LOD in LOD0's frame (the reduced LODs, before Nanite)
            except AttributeError as missing:     # (the reading API not in this editor: the report says so)
                REPORT.setdefault('notes', []).append('%s: LOD frames not read (%s)' % (role, missing))
            nanite = False
            if row.get('nanite'):
                # Best effort: without Nanite the cliff is drawn from its LODs (SM5 does that anyway); the game takes either.
                try:
                    settings = R.S.get_nanite_settings(mesh)
                    settings.set_editor_property('enabled', True)
                    R.S.set_nanite_settings(mesh, settings, True)
                    nanite = bool(R.S.get_nanite_settings(mesh).get_editor_property('enabled'))
                except Exception as why:
                    REPORT.setdefault('notes', []).append('%s: Nanite not set (%s); drawn from its LODs' % (role, why))
            b = mesh.get_bounding_box()
            lo, hi = [b.min.x, b.min.y, b.min.z], [b.max.x, b.max.y, b.max.z]
            size = [hi[k] - lo[k] for k in range(3)]
            want = sorted(v * 100 for v in row['size_m'])
            # Megascans' three sizes, any axis (their 'height' of a plant is its depth); the height on Z as the FBX itself has it.
            scale_ok = len(want) == 3 and all(abs(a - w) <= .15 * w + 2 for a, w in zip(sorted(size), want))
            up_ok = abs(size[2] - row['fbx_size_m'][2] * 100) <= .05 * row['fbx_size_m'][2] * 100 + 1
            require(role + ' size (Megascans) and height on Z (FBX), cm', scale_ok and up_ok, {'got': size, 'megascans': want, 'fbx_z': row['fbx_size_m'][2] * 100})
            mapping, err = mapping_of(row, lo, hi)
            E.set_metadata_tag(mesh, 'S47Owner', OWNER)
            require(role + ' saved', E.save_loaded_asset(mesh, only_if_is_dirty=False))
            mesh = settle(stem)   # (passed: into Meshes, where the game looks)
            out[role] = {'mesh': mesh.get_path_name(), 'size_cm': [round(v, 2) for v in size], 'lods': mesh.get_num_lods(),
                         'triangles': [mesh.get_num_triangles(i) for i in range(mesh.get_num_lods())], 'nanite': nanite,
                         'fbx_to_ue': mapping, 'fbx_to_ue_error_cm': round(err, 2), 'lod_frame_tolerance_cm': round(tolerance, 2)}
            if row['kind'] == 'cliff' and 'open_fbx' in row:
                (ax, sx), (ay, sy) = UE_MAPS[mapping]
                o = row['open_fbx']
                out[role]['open_ue'] = [round(o[ax] * sx, 4), round(o[ay] * sy, 4), round(o[2], 4)]
                out[role]['open_ue_in_code'] = row.get('open_ue')
            if role in CATALOGUE_IDS:
                cid = CATALOGUE_IDS[role]
                # (list B: the front prepare.py read off the views, in the axes of the turn every mesh came in on; none on another)
                front = front_in_ue(row, mapping) if LIST != 'B' else (row.get('front_ue') if mapping == '(x,-y,z)' and err < 1. else None)
                have = cat.get(cid, {})
                same = have.get('asset') == mesh.get_path_name() and have.get('front') == front and \
                    len(have.get('size_cm', [])) == 3 and all(abs(a - b) <= 3 for a, b in zip(have['size_cm'], size))
                REPORT['catalogue']['rows'][cid] = {'asset': mesh.get_path_name(), 'size_cm': [round(v, 1) for v in size], 'front': front,
                                                    'in_catalogue': have, 'same': same}
                REPORT['catalogue']['ok'] &= same
        except Exception as error:
            # A mesh that is not right is not left for the game to find: only the unchecked copy goes, what stood in Meshes stays.
            if E.does_asset_exist(staged):
                E.delete_asset(staged)
            out[role] = {'error': str(error), 'kept_from_before': E.does_asset_exist(DEST + '/Meshes/' + stem)}
            REPORT.setdefault('failed', []).append(role)
    for d in (INCOMING, ASIDE):
        empty_dir(d)


def main():
    try:
        log = Path(unreal.Paths.project_log_dir()) / (unreal.SystemLibrary.get_game_name() + '.log')
        LOG['pos'] = log.stat().st_size if log.exists() else 0
        require('list A or B (S47_FAB_1123_LIST)', LIST in NAMES, LIST)
        m = json.loads((ROOT / MANIFEST).read_text())
        if LIST == 'B':
            roles = [r.get('role') for r in m.get('meshes', [])]
            require('manifest has the B list', m.get('list') == 'B' and not m.get('missing') and sorted(roles) == sorted(B_ROLES),
                    {'missing': m.get('missing'), 'roles': roles})
        else:
            require('manifest has the A list', not m.get('missing') and len(m['surfaces']) == 3 and len(m['meshes']) == 7, m.get('missing'))
        only = set(os.environ['S47_FAB_1123_ONLY'].split(',')) if os.environ.get('S47_FAB_1123_ONLY') else None
        for d in ('', '/Surfaces', '/Meshes', '/Meshes/Materials'):
            if not E.does_directory_exist(DEST + d):
                E.make_directory(DEST + d)
        # (list B is meshes only: the surfaces, masters and instances are list A's)
        parts = (('meshes', meshes),) if LIST == 'B' else (('surfaces', surfaces), ('masters', masters), ('instances', instances), ('meshes', meshes))
        for part, fn in parts:
            if only and part not in only:
                continue
            try:
                fn(m)
                REPORT['parts'].setdefault(part, {})['status'] = 'PASS'
            except Exception as error:
                REPORT['parts'].setdefault(part, {}).update(status='FAIL', error=str(error), trace=traceback.format_exc())
        compiled(['M_Fab1123_'])
        failed = [p for p, v in REPORT['parts'].items() if v.get('status') != 'PASS'] + REPORT.get('failed', [])
        if 'catalogue' in REPORT and not REPORT['catalogue']['ok']:
            failed.append('catalogue (the assets are in; Config/Props/catalogue.json must take report.catalogue.rows)')
        REPORT['status'] = PASS if not failed else 'FAIL ' + ', '.join(failed)
    except Exception as error:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = str(error)
        REPORT['trace'] = traceback.format_exc()
    flush()
    unreal.log(('FAB1123 IMPORT B ' if LIST == 'B' else 'FAB1123 IMPORT ') + REPORT['status'])


if __name__ == '__main__':
    main()
