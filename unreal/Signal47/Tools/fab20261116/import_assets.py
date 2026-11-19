"""Toms Fab/Megascans 16. november (forberedt av prepare.py) inn i /Game/Licensed/Fab20261116. Unreal Python.

Kjøres av Tom eller koordinatoren når ingen spiller og ingen annen motorjobb går (README):

    UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=<denne fila> -unattended -nop4 -nosplash -NullRHI -NoSound \
        -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0

S47_FAB_1116_OUT: den forberedte mappa (standard ~/Assets/fab-20261116, med manifest.json). S47_FAB_1116_ONLY: kommaliste av deler
(ground, asphalt, lot, decals, meshes). Rapport: <OUT>/import-report.json. Eier bare /Game/Licensed/Fab20261116 (Content/Licensed er ignorert
av Git; /Game/Licensed kokes i sin helhet).

- ground: lagteksturene (2K maks, sRGB av, normal som TC_NORMALMAP uten grønnvending: prepare.py har gjort dem DirectX), så
  M_Fab1116_FreeformGround: bakkematerialets egen graf (freeformterrain/import_ground_relief.build, urørt) med Megascans-lagene, og
  M_Fab1116_RoadEdge: veikanten laget fra den kopien (roadedge/import_assets.build_material, urørt). Spillet bruker begge eller ingen.
- asphalt: T_Fab1116_AsphaltDetail (SurfaceDetailTex for motorveistripene) og M_Fab1116_Asphalt (hele skanningen, verdensprojisert).
- lot: M_Fab1116_AsphaltLot, dekalkopien av M_Fab1116_Asphalt for Caliche-tomtene (asphalt-delens teksturer; Shape og Opacity).
- decals: M_Fab1116_Decal_{OilStain,LargeOilStain,AsphaltPatch,RoadDebris} (mesh-uavhengige dekaler: farge, opasitet, normal, ruhet).
- meshes: SM_Fab1116_{ClusterRock,PileRock,Mound,Formation,Cactus} med FBX-oppskriften (fieldintegration/import_recipe.py), ett
  materiale (brukbart på instanser), tre LOD-er og mål kontrollert mot Megascans' egne mål. Feil mål: meshen slettes igjen.
"""
from pathlib import Path
import json
import os
import sys
import traceback

import unreal

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('S47_FAB_1116_OUT', str(Path.home() / 'Assets/fab-20261116')))
os.environ.setdefault('S47_FIELD_REPORT', str(ROOT / 'import-recipe-report.json'))
sys.path.insert(0, str(HERE.parent / 'fieldintegration'))
sys.path.insert(0, str(HERE.parent / 'freeformterrain'))
import import_recipe as R  # noqa: E402

DEST = '/Game/Licensed/Fab20261116'
OWNER = 'S47Fab1116_v1'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
TC = unreal.TextureCompressionSettings
REPORT = {'status': 'RUNNING', 'dest': DEST, 'checks': [], 'parts': {}}


def flush():
    (ROOT / 'import-report.json').write_text(json.dumps(REPORT, indent=1, ensure_ascii=False) + '\n')


def require(name, condition, detail=None):
    REPORT['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    flush()
    if not condition:
        raise RuntimeError(str((name, detail)))


def owned_or_new(path):
    if E.does_asset_exist(path):
        a = E.load_asset(path)
        require('owned ' + path, E.get_metadata_tag(a, 'S47Owner') in (OWNER, '', None), E.get_metadata_tag(a, 'S47Owner'))
        return a
    return None


def texture(png, folder, name, srgb, compression):
    """One PNG as a texture: replaced each run, 2K at most, the colour space and compression the sampler wants."""
    path = DEST + '/' + folder + '/' + name
    owned_or_new(path)
    require('source ' + name, png.is_file(), str(png))
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(png))
    task.set_editor_property('destination_path', DEST + '/' + folder)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    T.import_asset_tasks([task])
    tex = E.load_asset(path)
    require('texture ' + name, isinstance(tex, unreal.Texture2D))
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    tex.set_editor_property('max_texture_size', 2048)
    if compression == TC.TC_NORMALMAP:
        tex.set_editor_property('flip_green_channel', False)   # prepare.py wrote DirectX
    E.set_metadata_tag(tex, 'S47Owner', OWNER)
    require('saved ' + name, E.save_loaded_asset(tex, only_if_is_dirty=False))
    return tex


def new_material(folder, name):
    path = DEST + '/' + folder + '/' + name
    mat = owned_or_new(path)
    if mat is None:
        mat = T.create_asset(name, DEST + '/' + folder, unreal.Material, unreal.MaterialFactoryNew())
    for previous in list(L.get_material_expressions(mat)):
        L.delete_material_expression(mat, previous)
    return mat


def finish(mat, name):
    errors = [str(e) for e in (L.recompile_material(mat) or [])]
    require(name + ' compiles', not errors, errors)
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    require(name + ' saved', E.save_loaded_asset(mat, only_if_is_dirty=False))
    return mat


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


# ---------------------------------------------------------------- ground

def ground(m):
    import import_ground_relief as G
    rows = m['ground']
    src = ROOT / 'prepared/ground'
    lin, nrm, gray = TC.TC_BC7, TC.TC_NORMALMAP, TC.TC_GRAYSCALE
    got = {}
    for role, files in (('Gravel', ('D', 'N')), ('Crust', ('D', 'N'))):
        require('ground layer ' + role, role in rows, list(rows))
        for f in files:
            got['T_FF_%s_%s' % (role, f)] = texture(src / ('T_Fab1116_%s_%s.png' % (role, f)), 'Ground', 'T_Fab1116_%s_%s' % (role, f), False, lin if f == 'D' else nrm)
    require('ground layer Grit', 'Grit' in rows)
    got['T_FF_Grit'] = texture(src / 'T_Fab1116_Grit.png', 'Ground', 'T_Fab1116_Grit', False, lin)
    require('ground layer Sand', 'Sand' in rows)
    sand = {'H': texture(src / 'T_Fab1116_Sand_H.png', 'Ground', 'T_Fab1116_Sand_H', False, gray),
            'R': texture(src / 'T_Fab1116_Sand_R.png', 'Ground', 'T_Fab1116_Sand_R', False, gray),
            'N': texture(src / 'T_Fab1116_Sand_N.png', 'Ground', 'T_Fab1116_Sand_N', False, nrm)}
    # The ground's own inputs, as import_ground_relief.main gathers them; the scans' places taken by ours.
    tex = {('Sand', 'D'): E.load_asset('/Game/Backdrop/Textures/T_GroundSand_D')}
    require('old sand colour', tex['Sand', 'D'] is not None)
    for role in ('H', 'N', 'R'):
        tex['Sand', role] = sand[role]
    stone = {'D': E.load_asset(G.STONE + 'base_color'), 'N': E.load_asset(G.STONE + 'normal')}
    require('stone textures', stone['D'] is not None and stone['N'] is not None)
    os.environ.pop('S47_FF_ROOT', None)                     # the ground's own detail textures as they stand: never reimported from here
    out = REPORT['parts'].setdefault('ground', {})
    ff = G.ground_textures(out)
    ff.update(got)
    # The scans' own sizes (their json): the layer UVs are worked out from these.
    G.CRUST_SPAN = float(rows['Crust']['span_m'])
    G.GRAVEL_SPAN = float(rows['Gravel']['span_m'])
    G.GRIT_SPAN = float(rows['Grit']['span_m'])
    out['spans_m'] = {'crust': G.CRUST_SPAN, 'gravel': G.GRAVEL_SPAN, 'grit': G.GRIT_SPAN, 'sand': G.SPAN['Sand']}
    mat = new_material('Ground', 'M_Fab1116_FreeformGround')
    G.build(mat, tex, stone, ff, out)
    finish(mat, 'M_Fab1116_FreeformGround')
    out['material'] = mat.get_path_name()
    # The road edge from this copy: Tools/roadedge's own function, with its constants pointed here.
    edge_src = (HERE.parent / 'roadedge/import_assets.py').read_text()
    edge_src = edge_src[:edge_src.rindex('\nmain()')]
    ns = {'__name__': 'fab1116_roadedge', '__file__': str(HERE.parent / 'roadedge/import_assets.py')}
    exec(compile(edge_src, ns['__file__'], 'exec'), ns)
    ns.update(DEST=DEST + '/Ground', NAME='M_Fab1116_RoadEdge', SOURCE=DEST + '/Ground/M_Fab1116_FreeformGround', OWNER=OWNER)
    mask = E.load_asset('/Game/RoadEdge/T_RoadEdge_M')
    require('road edge mask /Game/RoadEdge/T_RoadEdge_M', mask is not None)
    edge = {}
    ns['build_material'](mask, edge)
    out['road_edge'] = edge


# ---------------------------------------------------------------- asphalt

def asphalt(m):
    a = m['asphalt']
    require('asphalt in manifest', bool(a))
    src = ROOT / 'prepared/asphalt'
    out = REPORT['parts'].setdefault('asphalt', {})
    detail = texture(src / 'T_Fab1116_AsphaltDetail.png', 'Asphalt', 'T_Fab1116_AsphaltDetail', False, TC.TC_BC7)
    detail.set_editor_property('address_x', unreal.TextureAddress.TA_WRAP)
    detail.set_editor_property('address_y', unreal.TextureAddress.TA_WRAP)
    E.save_loaded_asset(detail, only_if_is_dirty=False)
    base = texture(src / 'T_Fab1116_Asphalt_BaseColor.png', 'Asphalt', 'T_Fab1116_Asphalt_BaseColor', True, TC.TC_DEFAULT)
    normal = texture(src / 'T_Fab1116_Asphalt_Normal.png', 'Asphalt', 'T_Fab1116_Asphalt_Normal', False, TC.TC_NORMALMAP)
    rough = texture(src / 'T_Fab1116_Asphalt_Roughness.png', 'Asphalt', 'T_Fab1116_Asphalt_Roughness', False, TC.TC_DEFAULT)
    ao = texture(src / 'T_Fab1116_Asphalt_AO.png', 'Asphalt', 'T_Fab1116_Asphalt_AO', False, TC.TC_DEFAULT)
    span = float(a.get('span_m', 2.0)) * 100.
    mat = new_material('Asphalt', 'M_Fab1116_Asphalt')
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    # Projected from above in world centimetres, one tile every 2 m as scanned; a second, larger and turned copy of the colour
    # blended a third in, so the tile does not show across a lot.
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1600, 0)
    xy = node(mat, unreal.MaterialExpressionComponentMask, -1450, 0, r=True, g=True, b=False, a=False)
    wire(wp, '', xy, '')
    uv = node(mat, unreal.MaterialExpressionDivide, -1300, 0, const_b=span)
    wire(xy, '', uv, 'A')
    big = node(mat, unreal.MaterialExpressionCustom, -1300, 150)
    big.set_editor_property('code', 'return float2(UV.x * 0.28 - UV.y * 0.96, UV.x * 0.96 + UV.y * 0.28) * 0.31 + float2(0.37, 0.11);')
    big.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', 'UV')
    big.set_editor_property('inputs', [pin])
    wire(uv, '', big, 'UV')
    colour = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    c1 = node(mat, unreal.MaterialExpressionTextureSample, -1000, -200, texture=base, sampler_type=colour)
    wire(uv, '', c1, 'UVs')
    c2 = node(mat, unreal.MaterialExpressionTextureSample, -1000, -50, texture=base, sampler_type=colour)
    wire(big, '', c2, 'UVs')
    mix = node(mat, unreal.MaterialExpressionLinearInterpolate, -750, -150, const_alpha=.33)
    wire(c1, 'RGB', mix, 'A')
    wire(c2, 'RGB', mix, 'B')
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -750, -300, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    tinted = node(mat, unreal.MaterialExpressionMultiply, -550, -200)
    wire(mix, '', tinted, 'A')
    wire(tint, 'RGB', tinted, 'B')
    prop(tinted, '', unreal.MaterialProperty.MP_BASE_COLOR)
    n = node(mat, unreal.MaterialExpressionTextureSample, -1000, 100, texture=normal, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(uv, '', n, 'UVs')
    flat = node(mat, unreal.MaterialExpressionConstant3Vector, -800, 250, constant=unreal.LinearColor(0, 0, 1, 0))
    strength = node(mat, unreal.MaterialExpressionScalarParameter, -800, 330, parameter_name='NormalStrength', default_value=.8)
    nl = node(mat, unreal.MaterialExpressionLinearInterpolate, -600, 150)
    wire(flat, '', nl, 'A')
    wire(n, 'RGB', nl, 'B')
    wire(strength, '', nl, 'Alpha')
    nn = node(mat, unreal.MaterialExpressionNormalize, -450, 150)
    wire(nl, '', nn, 'VectorInput')
    prop(nn, '', unreal.MaterialProperty.MP_NORMAL)
    r = node(mat, unreal.MaterialExpressionTextureSample, -1000, 400, texture=rough, sampler_type=linear)
    wire(uv, '', r, 'UVs')
    prop(r, 'R', unreal.MaterialProperty.MP_ROUGHNESS)
    o = node(mat, unreal.MaterialExpressionTextureSample, -1000, 550, texture=ao, sampler_type=linear)
    wire(uv, '', o, 'UVs')
    prop(o, 'R', unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    finish(mat, 'M_Fab1116_Asphalt')
    out.update(detail=detail.get_path_name(), lot=mat.get_path_name(), span_cm=span)


def lot(m):
    """FAB-WORLD-20261119 (Tom 19 Nov: «bruk fab asfalt så det blir likt over alt med fab»): the Caliche street lots are decals
    with a ragged edge (S47Lived's LivedLot_<Id>), so the scan they take is a decal copy of M_Fab1116_Asphalt: the same textures,
    the same 2 m world projection and second turned colour sample, Tint and NormalStrength; the lot's outline from the old lot
    picture's alpha (Shape, set by S47Fab1116::DressLot; white when unset) times Opacity. Uses the asphalt part's textures."""
    a = m['asphalt']
    span = float(a.get('span_m', 2.0)) * 100.
    out = REPORT['parts'].setdefault('lot', {})
    tex = {}
    for k in ('BaseColor', 'Normal', 'Roughness'):
        t = E.load_asset(DEST + '/Asphalt/T_Fab1116_Asphalt_' + k)
        require('lot uses T_Fab1116_Asphalt_' + k, isinstance(t, unreal.Texture2D))
        tex[k] = t
    white = unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture')
    require('white square texture', isinstance(white, unreal.Texture2D))
    mat = new_material('Asphalt', 'M_Fab1116_AsphaltLot')
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1600, 0)
    xy = node(mat, unreal.MaterialExpressionComponentMask, -1450, 0, r=True, g=True, b=False, a=False)
    wire(wp, '', xy, '')
    uv = node(mat, unreal.MaterialExpressionDivide, -1300, 0, const_b=span)
    wire(xy, '', uv, 'A')
    big = node(mat, unreal.MaterialExpressionCustom, -1300, 150)
    big.set_editor_property('code', 'return float2(UV.x * 0.28 - UV.y * 0.96, UV.x * 0.96 + UV.y * 0.28) * 0.31 + float2(0.37, 0.11);')
    big.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', 'UV')
    big.set_editor_property('inputs', [pin])
    wire(uv, '', big, 'UV')
    colour = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    c1 = node(mat, unreal.MaterialExpressionTextureSample, -1000, -200, texture=tex['BaseColor'], sampler_type=colour)
    wire(uv, '', c1, 'UVs')
    c2 = node(mat, unreal.MaterialExpressionTextureSample, -1000, -50, texture=tex['BaseColor'], sampler_type=colour)
    wire(big, '', c2, 'UVs')
    mix = node(mat, unreal.MaterialExpressionLinearInterpolate, -750, -150, const_alpha=.33)
    wire(c1, 'RGB', mix, 'A')
    wire(c2, 'RGB', mix, 'B')
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -750, -300, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    tinted = node(mat, unreal.MaterialExpressionMultiply, -550, -200)
    wire(mix, '', tinted, 'A')
    wire(tint, 'RGB', tinted, 'B')
    prop(tinted, '', unreal.MaterialProperty.MP_BASE_COLOR)
    n = node(mat, unreal.MaterialExpressionTextureSample, -1000, 100, texture=tex['Normal'], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(uv, '', n, 'UVs')
    flat = node(mat, unreal.MaterialExpressionConstant3Vector, -800, 250, constant=unreal.LinearColor(0, 0, 1, 0))
    strength = node(mat, unreal.MaterialExpressionScalarParameter, -800, 330, parameter_name='NormalStrength', default_value=.8)
    nl = node(mat, unreal.MaterialExpressionLinearInterpolate, -600, 150)
    wire(flat, '', nl, 'A')
    wire(n, 'RGB', nl, 'B')
    wire(strength, '', nl, 'Alpha')
    nn = node(mat, unreal.MaterialExpressionNormalize, -450, 150)
    wire(nl, '', nn, 'VectorInput')
    prop(nn, '', unreal.MaterialProperty.MP_NORMAL)
    r = node(mat, unreal.MaterialExpressionTextureSample, -1000, 400, texture=tex['Roughness'], sampler_type=linear)
    wire(uv, '', r, 'UVs')
    prop(r, 'R', unreal.MaterialProperty.MP_ROUGHNESS)
    # The outline: the decal's own UV on the shape picture's alpha.
    duv = node(mat, unreal.MaterialExpressionTextureCoordinate, -1300, 600)
    shape = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1000, 650, parameter_name='Shape', texture=white, sampler_type=colour)
    wire(duv, '', shape, 'UVs')
    k = node(mat, unreal.MaterialExpressionScalarParameter, -800, 800, parameter_name='Opacity', default_value=1.)
    am = node(mat, unreal.MaterialExpressionMultiply, -550, 700)
    wire(shape, 'A', am, 'A')
    wire(k, '', am, 'B')
    prop(am, '', unreal.MaterialProperty.MP_OPACITY)
    finish(mat, 'M_Fab1116_AsphaltLot')
    # The surface copy goes on the old asphalt of other meshes too (S47Fab1116::DressSurfaces), some of them instanced or Nanite:
    # the usages are set and saved here, as the packaged game cannot set them.
    surface = E.load_asset(DEST + '/Asphalt/M_Fab1116_Asphalt')
    require('M_Fab1116_Asphalt there', isinstance(surface, unreal.Material))
    for flag in ('used_with_instanced_static_meshes', 'used_with_nanite'):
        surface.set_editor_property(flag, True)
    finish(surface, 'M_Fab1116_Asphalt')
    out.update(lot_decal=mat.get_path_name(), span_cm=span, surface_usages=['instanced', 'nanite'])


# ---------------------------------------------------------------- decals

def decals(m):
    src = ROOT / 'prepared/decals'
    out = REPORT['parts'].setdefault('decals', {})
    for row in m['decals']:
        role, files = row['role'], row['files']
        tx = {'BaseColor': texture(src / files['BaseColor'], 'Decals', Path(files['BaseColor']).stem, True, TC.TC_DEFAULT),
              'Opacity': texture(src / files['Opacity'], 'Decals', Path(files['Opacity']).stem, False, TC.TC_DEFAULT)}
        if 'Normal' in files:
            tx['Normal'] = texture(src / files['Normal'], 'Decals', Path(files['Normal']).stem, False, TC.TC_NORMALMAP)
        if 'Roughness' in files:
            tx['Roughness'] = texture(src / files['Roughness'], 'Decals', Path(files['Roughness']).stem, False, TC.TC_DEFAULT)
        for t in tx.values():
            t.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
            t.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
            E.save_loaded_asset(t, only_if_is_dirty=False)
        name = 'M_Fab1116_Decal_' + role
        mat = new_material('Decals', name)
        mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
        mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
        linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
        c = node(mat, unreal.MaterialExpressionTextureSample, -800, -200, texture=tx['BaseColor'], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        prop(c, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
        a = node(mat, unreal.MaterialExpressionTextureSample, -800, 0, texture=tx['Opacity'], sampler_type=linear)
        k = node(mat, unreal.MaterialExpressionScalarParameter, -800, 150, parameter_name='Opacity', default_value=.92)
        am = node(mat, unreal.MaterialExpressionMultiply, -550, 50)
        wire(a, 'R', am, 'A')
        wire(k, '', am, 'B')
        prop(am, '', unreal.MaterialProperty.MP_OPACITY)
        if 'Normal' in tx:
            n = node(mat, unreal.MaterialExpressionTextureSample, -800, 250, texture=tx['Normal'], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            prop(n, 'RGB', unreal.MaterialProperty.MP_NORMAL)
        if 'Roughness' in tx:
            r = node(mat, unreal.MaterialExpressionTextureSample, -800, 450, texture=tx['Roughness'], sampler_type=linear)
            prop(r, 'R', unreal.MaterialProperty.MP_ROUGHNESS)
        finish(mat, name)
        out[role] = mat.get_path_name()


# ---------------------------------------------------------------- meshes

def meshes(m):
    R.check = require
    out = REPORT['parts'].setdefault('meshes', {})
    for row in m['meshes']:
        role = row['role']
        mesh = R.import_mesh(ROOT / 'prepared' / row['fbx'], DEST + '/Meshes')
        path = mesh.get_path_name().split('.')[0]
        try:
            material = R.material({'name': 'M_Fab1116_' + role, 'roughness': .8, 'metallic': 0., 'specular': .5, 'normal_strength': 1.,
                                   'textures': {k: str(ROOT / 'prepared' / v) for k, v in row['files'].items() if k in ('base_color', 'normal', 'roughness')}},
                                  DEST + '/Meshes/Materials', ROOT / 'prepared')
            # RouteNature draws these as instances; a material without the usage is refused there (and the kit stays).
            material.set_editor_property('used_with_instanced_static_meshes', True)
            finish(material, 'M_Fab1116_' + role)
            for i in range(len(mesh.get_editor_property('static_materials'))):
                mesh.set_material(i, material)
            mesh.set_editor_property('allow_cpu_access', False)
            R.S.remove_collisions(mesh)   # the game holds the walker with its own boxes (S47RouteNature Block)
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
            b = mesh.get_bounding_box()
            size = [b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z]
            want = [v * 100 for v in row['size_m']]
            # Megascans' length x width x height: height must be Unreal Z (else it lies on its side), the plan either way round.
            ok = len(want) == 3 and abs(size[2] - want[2]) <= .15 * want[2] + 2 and \
                abs(sorted(size[:2])[0] - sorted(want[:2])[0]) <= .15 * sorted(want[:2])[0] + 2 and abs(sorted(size[:2])[1] - sorted(want[:2])[1]) <= .15 * sorted(want[:2])[1] + 2
            require(role + ' size and up axis (cm)', ok, {'got': size, 'want': want})
            E.set_metadata_tag(mesh, 'S47Owner', OWNER)
            require(role + ' saved', E.save_loaded_asset(mesh, only_if_is_dirty=False))
            out[role] = {'mesh': mesh.get_path_name(), 'size_cm': size, 'lods': mesh.get_num_lods(),
                         'triangles': [mesh.get_num_triangles(i) for i in range(mesh.get_num_lods())]}
        except Exception as error:
            # A mesh that is not right is not left for the game to find: the kit's own rocks stay.
            E.delete_asset(path)
            out[role] = {'error': str(error)}
            REPORT.setdefault('failed', []).append(role)


def main():
    try:
        m = json.loads((ROOT / 'manifest.json').read_text())
        only = set(os.environ['S47_FAB_1116_ONLY'].split(',')) if os.environ.get('S47_FAB_1116_ONLY') else None
        for d in ('', '/Ground', '/Asphalt', '/Decals', '/Meshes', '/Meshes/Materials'):
            if not E.does_directory_exist(DEST + d):
                E.make_directory(DEST + d)
        for part, fn in (('asphalt', asphalt), ('lot', lot), ('decals', decals), ('meshes', meshes), ('ground', ground)):
            if only and part not in only:
                continue
            try:
                fn(m)
                REPORT['parts'].setdefault(part, {})['status'] = 'PASS'
            except Exception as error:
                REPORT['parts'].setdefault(part, {}).update(status='FAIL', error=str(error), trace=traceback.format_exc())
        failed = [p for p, v in REPORT['parts'].items() if v.get('status') != 'PASS'] + REPORT.get('failed', [])
        REPORT['status'] = 'PASS_FAB1116' if not failed else 'FAIL ' + ','.join(failed)
    except Exception as error:
        REPORT['status'] = 'FAIL'
        REPORT['error'] = str(error)
        REPORT['trace'] = traceback.format_exc()
    flush()
    unreal.log('FAB1116 IMPORT ' + REPORT['status'])


if __name__ == '__main__':
    main()
