"""LAND-PLACES-MINE runde 4: the editor's half of the mountain and the mine inside it (Tools/landplaces/mine/cosmos_cave.py copies Tom's
Cosmos meshes and textures to /Game/Rocket/MineCave, git-ignored).

  run through the queue: python3 Tools/landplaces/mine/cave_run.py <stage>      (survey | materials)
survey:    every mesh's bounds, levels, triangles, slots and UV channels to the report; each mesh as FBX and each texture as TGA in
           S47_CAVE_WORK/export (our own layout and colour checks; never in Git, never to an AI tool).
materials: our own materials in /Game/Rocket/MineCave/S47 (the zips' instances are not copied: their masters would not resolve), each
           mesh given its own, no Nanite, traces against its own triangles; saved once in 5.8. Rock colour: the texture's own grain
           and light, its mean taken out and our desert ochre-grey put in (S47_CAVE_TINTS from the survey's TGAs).
"""
import json
import os
import traceback
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
ST = unreal.MaterialSamplerType
MP = unreal.MaterialProperty
STAGE = os.environ.get('S47_CAVE_STAGE', 'survey')
WORK = Path(os.environ.get('S47_CAVE_WORK', os.path.expanduser('~/scratch-bm/land-places-20261114/mine/cave'))).resolve()
ROOT = '/Game/Rocket/MineCave'
OWN = ROOT + '/S47'
REPORT = WORK / ('cave-%s.json' % STAGE)
report = {'stage': STAGE, 'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'meshes': {}, 'textures': {}, 'status': 'RUNNING'}

MESHES = {
 'MerlinsCave': ['SM_BasaltCliff01', 'SM_BasaltRock01', 'SM_BasaltPebbles01'],
 'AbandonedVillage': ['SM_Cliff_01', 'SM_Cliff_02', 'SM_Cliff_03', 'SM_Rock', 'SM_Wood_Planks_01_SetA', 'SM_Wood_Planks_01_SetB', 'SM_Shovel', 'SM_Lantern'],
 'SpanishCottage': ['SM_Beam_A', 'SM_Beam_B', 'SM_Beam_C', 'SM_Beam_D', 'SM_Beam_E', 'SM_Beam_F', 'SM_Beam_G', 'SM_Beam_H', 'SM_Beam_Round_A', 'SM_Beam_Round_B'],
}
TEXTURES = {
 'MerlinsCave': ['CliffLayered_baseColor', 'CliffLayered_normal', 'CliffLayered_ambientOcclusion', 'CliffLayered_roughness',
                 'T_LayeredRockWall_color', 'T_LayeredRockWall_normal', 'T_LayeredRockWall_mrao', 'T_Dirt01_color', 'T_Dirt01_normal', 'T_Dirt01_mrao'],
 'AbandonedVillage': ['T_Wood_Albedo', 'T_Wood_Normal', 'T_Wood_ORM', 'T_Shovel_01_BC', 'T_Shovel_01_N', 'T_Shovel_01_ROHM', 'T_Lantern_BC', 'T_Lantern_N', 'T_Lantern_ROHM'],
 'SpanishCottage': ['T_WoodTrim_BC', 'T_WoodTrim_N', 'T_WoodTrim_ORM'],
}


def save():
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=1, default=str) + '\n')


def check(name, condition, detail=None):
    report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    save()
    if not condition:
        raise AssertionError((name, detail))


def note(name, detail):
    report['checks'].append({'name': name, 'pass': True, 'detail': detail})
    save()


def expr(mat, cls, x=0, y=0, **values):
    node = M.create_material_expression(mat, cls, x, y)
    for key, value in values.items():
        node.set_editor_property(key, value)
    return node


def link(mat, a, out, b, inp, what):
    check('%s: %s' % (mat.get_name(), what), M.connect_material_expressions(a, out, b, inp))


def tex(pack, name):
    t = E.load_asset('%s/%s/%s' % (ROOT, pack, name))
    check('texture ' + name, isinstance(t, unreal.Texture2D), str(type(t)))
    return t


def kind_of(t):
    comp = t.get_editor_property('compression_settings')
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return ST.SAMPLERTYPE_NORMAL
    if comp == unreal.TextureCompressionSettings.TC_MASKS:
        # round 5: Masks, not Linear Color (round 4: M_MineCave_Timber/Planks/Rust/Shovel/Lantern would not compile in the game,
        # «Sampler type is Linear Color, should be Masks»: the engine's default checker on every plank, post and rail)
        return ST.SAMPLERTYPE_MASKS
    if not t.get_editor_property('srgb'):
        return ST.SAMPLERTYPE_LINEAR_COLOR
    return ST.SAMPLERTYPE_COLOR


def export(obj, path):
    task = unreal.AssetExportTask()
    task.object = obj
    task.filename = str(path)
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    return unreal.Exporter.run_asset_export_task(task)


def survey():
    out = WORK / 'export'
    out.mkdir(parents=True, exist_ok=True)
    for pack, names in MESHES.items():
        for n in names:
            mesh = E.load_asset('%s/%s/%s' % (ROOT, pack, n))
            check('mesh ' + n, isinstance(mesh, unreal.StaticMesh), str(type(mesh)))
            box = mesh.get_bounding_box()
            lods = S.get_lod_count(mesh)
            row = {'pack': pack, 'lods': lods, 'triangles': [mesh.get_num_triangles(l) for l in range(lods)],
                   'min_cm': [round(v, 1) for v in (box.min.x, box.min.y, box.min.z)], 'max_cm': [round(v, 1) for v in (box.max.x, box.max.y, box.max.z)],
                   'slots': [str(s.material_slot_name) for s in mesh.get_editor_property('static_materials')],
                   'uv_channels': S.get_num_uv_channels(mesh, 0), 'nanite': mesh.get_editor_property('nanite_settings').enabled}
            row['fbx'] = bool(export(mesh, out / (n + '.fbx')))
            report['meshes'][n] = row
            save()
    for pack, names in TEXTURES.items():
        for n in names:
            t = tex(pack, n)
            row = {'srgb': t.get_editor_property('srgb'), 'compression': str(t.get_editor_property('compression_settings')),
                   'size': [t.blueprint_get_size_x(), t.blueprint_get_size_y()]}
            if not n.lower().endswith(('normal', '_n')):
                row['tga'] = bool(export(t, out / (n + '.tga'))) or ('png', bool(export(t, out / (n + '.png'))))
            report['textures'][n] = row
            save()


# ---------------------------------------------------------------- materials (stage 2)
def fresh(name):
    path = OWN + '/' + name
    mat = E.load_asset(path) if E.does_asset_exist(path) else T.create_asset(name, OWN, unreal.Material, unreal.MaterialFactoryNew())
    for previous in list(M.get_material_expressions(mat)):
        M.delete_material_expression(mat, previous)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    return mat


def done(mat):
    errors = list(M.recompile_material(mat))
    check(mat.get_name() + ' compiles', not errors, errors)
    check(mat.get_name() + ' saved', E.save_loaded_asset(mat, False))
    return mat


def recolour(mat, colour, mean, target, keep, x=-600):
    """colour (RGB) -> lerp(desaturated grain carrying our target colour, the texture's own, keep): grain = lum / mean lum."""
    w = (0.2126, 0.7152, 0.0722)
    lum_mean = max(1e-3, sum(a * b for a, b in zip(w, mean)))
    dot = expr(mat, unreal.MaterialExpressionDotProduct, x, 0)
    wv = expr(mat, unreal.MaterialExpressionConstant3Vector, x - 200, 80, constant=unreal.LinearColor(*w, 1))
    link(mat, colour, '', dot, 'A', 'lum a')
    link(mat, wv, '', dot, 'B', 'lum b')
    g = expr(mat, unreal.MaterialExpressionMultiply, x + 150, 0, const_b=1.0 / lum_mean)
    link(mat, dot, '', g, 'A', 'grain')
    tint = expr(mat, unreal.MaterialExpressionVectorParameter, x + 150, 120, parameter_name='Tint', default_value=unreal.LinearColor(*target, 1))
    tinted = expr(mat, unreal.MaterialExpressionMultiply, x + 300, 0)
    link(mat, g, '', tinted, 'A', 'tint a')
    link(mat, tint, 'RGB', tinted, 'B', 'tint b')
    k = expr(mat, unreal.MaterialExpressionScalarParameter, x + 300, 160, parameter_name='KeepOwnColour', default_value=keep)
    lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, x + 450, 0)
    link(mat, tinted, '', lerp, 'A', 'keep a')
    link(mat, colour, '', lerp, 'B', 'keep b')
    link(mat, k, '', lerp, 'Alpha', 'keep k')
    return lerp


def triplanar(mat, t, size_cm, x, y, kind):
    """World-aligned box projection by plain nodes: three samples blended by the world normal (sharpened), so the rock is the same
    on every mesh and every scale (the cliffs' own UVs were made for a world-space master we do not have)."""
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, x - 900, y)
    sc = expr(mat, unreal.MaterialExpressionDivide, x - 750, y, const_b=size_cm)
    link(mat, wp, '', sc, 'A', 'world scale')
    samples = []
    for i, mask in enumerate(((False, True, True), (True, False, True), (True, True, False))):   # X face: YZ, Y face: XZ, Z face: XY
        cm = expr(mat, unreal.MaterialExpressionComponentMask, x - 600, y + i * 160, r=mask[0], g=mask[1], b=mask[2], a=False)
        link(mat, sc, '', cm, '', 'mask %d' % i)
        s = expr(mat, unreal.MaterialExpressionTextureSample, x - 400, y + i * 160, texture=t, sampler_type=kind)
        link(mat, cm, '', s, 'UVs', 'uv %d' % i)
        samples.append(s)
    vn = expr(mat, unreal.MaterialExpressionVertexNormalWS, x - 900, y + 500)
    ab = expr(mat, unreal.MaterialExpressionAbs, x - 750, y + 500)
    link(mat, vn, '', ab, '', 'abs n')
    pw = expr(mat, unreal.MaterialExpressionPower, x - 600, y + 500, const_exponent=6.0)
    link(mat, ab, '', pw, 'Base', 'sharpen')
    total = expr(mat, unreal.MaterialExpressionDotProduct, x - 450, y + 560)
    one3 = expr(mat, unreal.MaterialExpressionConstant3Vector, x - 600, y + 600, constant=unreal.LinearColor(1, 1, 1, 1))
    link(mat, pw, '', total, 'A', 'sum a')
    link(mat, one3, '', total, 'B', 'sum b')
    wts = expr(mat, unreal.MaterialExpressionDivide, x - 300, y + 500)
    link(mat, pw, '', wts, 'A', 'weights a')
    link(mat, total, '', wts, 'B', 'weights b')
    acc = None
    for i, s in enumerate(samples):
        wi = expr(mat, unreal.MaterialExpressionComponentMask, x - 150, y + 500 + i * 60, r=i == 0, g=i == 1, b=i == 2, a=False)
        link(mat, wts, '', wi, '', 'w %d' % i)
        mul = expr(mat, unreal.MaterialExpressionMultiply, x, y + i * 160)
        link(mat, s, 'RGB', mul, 'A', 'part a %d' % i)
        link(mat, wi, '', mul, 'B', 'part b %d' % i)
        if acc is None:
            acc = mul
        else:
            add = expr(mat, unreal.MaterialExpressionAdd, x + 150, y + i * 160)
            link(mat, acc, '', add, 'A', 'add a %d' % i)
            link(mat, mul, '', add, 'B', 'add b %d' % i)
            acc = add
    return acc


def triplanar_normal(mat, t, size_cm, x, y, strength=1.0):
    """The same box projection for the normal map, as a WORLD-space normal (the material's tangent_space_normal off): each face's
    tangent-space xy laid along that face's two world axes, weighted, added to the vertex normal and normalised (a UDN blend). Round 4
    had no normal on the rock at all: flat faces near to."""
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, x - 900, y)
    sc = expr(mat, unreal.MaterialExpressionDivide, x - 750, y, const_b=size_cm)
    link(mat, wp, '', sc, 'A', 'n world scale')
    vn = expr(mat, unreal.MaterialExpressionVertexNormalWS, x - 900, y + 500)
    ab = expr(mat, unreal.MaterialExpressionAbs, x - 750, y + 500)
    link(mat, vn, '', ab, '', 'n abs')
    pw = expr(mat, unreal.MaterialExpressionPower, x - 600, y + 500, const_exponent=6.0)
    link(mat, ab, '', pw, 'Base', 'n sharpen')
    total = expr(mat, unreal.MaterialExpressionDotProduct, x - 450, y + 560)
    one3 = expr(mat, unreal.MaterialExpressionConstant3Vector, x - 600, y + 600, constant=unreal.LinearColor(1, 1, 1, 1))
    link(mat, pw, '', total, 'A', 'n sum a')
    link(mat, one3, '', total, 'B', 'n sum b')
    wts = expr(mat, unreal.MaterialExpressionDivide, x - 300, y + 500)
    link(mat, pw, '', wts, 'A', 'n weights a')
    link(mat, total, '', wts, 'B', 'n weights b')
    zero = expr(mat, unreal.MaterialExpressionConstant, x - 400, y + 700, r=0.0)
    acc = vn
    for i, mask in enumerate(((False, True, True), (True, False, True), (True, True, False))):   # X face: YZ, Y face: XZ, Z face: XY
        cm = expr(mat, unreal.MaterialExpressionComponentMask, x - 600, y + i * 160, r=mask[0], g=mask[1], b=mask[2], a=False)
        link(mat, sc, '', cm, '', 'n mask %d' % i)
        smp = expr(mat, unreal.MaterialExpressionTextureSample, x - 400, y + i * 160, texture=t, sampler_type=ST.SAMPLERTYPE_NORMAL)
        link(mat, cm, '', smp, 'UVs', 'n uv %d' % i)
        if i == 0:      # (0, u, v)
            v3 = expr(mat, unreal.MaterialExpressionAppendVector, x - 200, y + i * 160)
            link(mat, zero, '', v3, 'A', 'n x0')
            rg = expr(mat, unreal.MaterialExpressionComponentMask, x - 300, y + i * 160, r=True, g=True, b=False, a=False)
            link(mat, smp, 'RGB', rg, '', 'n x rg')
            link(mat, rg, '', v3, 'B', 'n x1')
        elif i == 1:    # (u, 0, v)
            a2 = expr(mat, unreal.MaterialExpressionAppendVector, x - 250, y + i * 160)
            link(mat, smp, 'R', a2, 'A', 'n y0')
            link(mat, zero, '', a2, 'B', 'n y1')
            v3 = expr(mat, unreal.MaterialExpressionAppendVector, x - 150, y + i * 160)
            link(mat, a2, '', v3, 'A', 'n y2')
            link(mat, smp, 'G', v3, 'B', 'n y3')
        else:           # (u, v, 0)
            rg = expr(mat, unreal.MaterialExpressionComponentMask, x - 300, y + i * 160, r=True, g=True, b=False, a=False)
            link(mat, smp, 'RGB', rg, '', 'n z rg')
            v3 = expr(mat, unreal.MaterialExpressionAppendVector, x - 200, y + i * 160)
            link(mat, rg, '', v3, 'A', 'n z0')
            link(mat, zero, '', v3, 'B', 'n z1')
        wi = expr(mat, unreal.MaterialExpressionComponentMask, x - 150, y + 500 + i * 60, r=i == 0, g=i == 1, b=i == 2, a=False)
        link(mat, wts, '', wi, '', 'n w %d' % i)
        mul = expr(mat, unreal.MaterialExpressionMultiply, x, y + i * 160)
        link(mat, v3, '', mul, 'A', 'n part a %d' % i)
        link(mat, wi, '', mul, 'B', 'n part b %d' % i)
        st = expr(mat, unreal.MaterialExpressionMultiply, x + 80, y + i * 160, const_b=strength)
        link(mat, mul, '', st, 'A', 'n strength %d' % i)
        add = expr(mat, unreal.MaterialExpressionAdd, x + 150, y + i * 160)
        link(mat, acc, '', add, 'A', 'n add a %d' % i)
        link(mat, st, '', add, 'B', 'n add b %d' % i)
        acc = add
    nrm = expr(mat, unreal.MaterialExpressionNormalize, x + 300, y)
    link(mat, acc, '', nrm, '', 'n normalise')
    return nrm


def strata(mat, x, y, band_cm=310.0, low=0.84, high=1.06):
    """Bedding: the colour darker and lighter in bands up the face (world z, wavering slowly along x), the same near and far."""
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, x - 600, y)
    z = expr(mat, unreal.MaterialExpressionComponentMask, x - 450, y, r=False, g=False, b=True, a=False)
    link(mat, wp, '', z, '', 'strata z')
    xx = expr(mat, unreal.MaterialExpressionComponentMask, x - 450, y + 80, r=True, g=False, b=False, a=False)
    link(mat, wp, '', xx, '', 'strata x')
    xs = expr(mat, unreal.MaterialExpressionDivide, x - 300, y + 80, const_b=4000.0)
    link(mat, xx, '', xs, 'A', 'strata x scale')
    wav = expr(mat, unreal.MaterialExpressionSine, x - 150, y + 80)
    link(mat, xs, '', wav, '', 'strata waver')
    wav2 = expr(mat, unreal.MaterialExpressionMultiply, x, y + 80, const_b=0.35)
    link(mat, wav, '', wav2, 'A', 'strata waver k')
    zs = expr(mat, unreal.MaterialExpressionDivide, x - 300, y, const_b=band_cm)
    link(mat, z, '', zs, 'A', 'strata z scale')
    ph = expr(mat, unreal.MaterialExpressionAdd, x + 100, y)
    link(mat, zs, '', ph, 'A', 'strata phase a')
    link(mat, wav2, '', ph, 'B', 'strata phase b')
    sn = expr(mat, unreal.MaterialExpressionSine, x + 250, y)
    link(mat, ph, '', sn, '', 'strata sine')
    k = expr(mat, unreal.MaterialExpressionMultiply, x + 400, y, const_b=0.5)
    link(mat, sn, '', k, 'A', 'strata half')
    k2 = expr(mat, unreal.MaterialExpressionAdd, x + 550, y, const_b=0.5)
    link(mat, k, '', k2, 'A', 'strata 01')
    lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, x + 700, y, const_a=low, const_b=high)
    link(mat, k2, '', lerp, 'Alpha', 'strata lerp')
    return lerp


CLIPS = 3   # the mine's hollow: boxes (world cm, set per component by S47LandMine) inside which the mountain's rock is not drawn


def clip_mask(mat, x=-1400, y=2600):
    """Opacity mask: 0 inside any of the boxes ClipN_Min..ClipN_Max (world position, cm), 1 elsewhere. The defaults lie far off."""
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property('opacity_mask_clip_value', 0.5)
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, x, y)
    acc = None
    for k in range(CLIPS):
        far = -1.0e9
        lo = expr(mat, unreal.MaterialExpressionVectorParameter, x, y + 120 + k * 400, parameter_name='Clip%d_Min' % k, default_value=unreal.LinearColor(far, far, far, 0))
        hi = expr(mat, unreal.MaterialExpressionVectorParameter, x, y + 240 + k * 400, parameter_name='Clip%d_Max' % k, default_value=unreal.LinearColor(far + 1, far + 1, far + 1, 0))
        a = expr(mat, unreal.MaterialExpressionSubtract, x + 200, y + 120 + k * 400)
        link(mat, wp, '', a, 'A', 'clip %d a' % k)
        link(mat, lo, 'RGB', a, 'B', 'clip %d lo' % k)
        b = expr(mat, unreal.MaterialExpressionSubtract, x + 200, y + 240 + k * 400)
        link(mat, hi, 'RGB', b, 'A', 'clip %d hi' % k)
        link(mat, wp, '', b, 'B', 'clip %d b' % k)
        m = expr(mat, unreal.MaterialExpressionMin, x + 350, y + 180 + k * 400)
        link(mat, a, '', m, 'A', 'clip %d min' % k)
        link(mat, b, '', m, 'B', 'clip %d min b' % k)
        parts = []
        for i, ch in enumerate('RGB'):
            c = expr(mat, unreal.MaterialExpressionComponentMask, x + 500, y + 120 + k * 400 + i * 60, r=ch == 'R', g=ch == 'G', b=ch == 'B', a=False)
            link(mat, m, '', c, '', 'clip %d %s' % (k, ch))
            parts.append(c)
        m2 = expr(mat, unreal.MaterialExpressionMin, x + 650, y + 150 + k * 400)
        link(mat, parts[0], '', m2, 'A', 'clip %d rg a' % k)
        link(mat, parts[1], '', m2, 'B', 'clip %d rg b' % k)
        m3 = expr(mat, unreal.MaterialExpressionMin, x + 800, y + 180 + k * 400)
        link(mat, m2, '', m3, 'A', 'clip %d rgb a' % k)
        link(mat, parts[2], '', m3, 'B', 'clip %d rgb b' % k)
        inside = expr(mat, unreal.MaterialExpressionSaturate, x + 950, y + 180 + k * 400)
        link(mat, m3, '', inside, '', 'clip %d inside' % k)
        if acc is None:
            acc = inside
        else:
            mx = expr(mat, unreal.MaterialExpressionMax, x + 1100, y + 180 + k * 400)
            link(mat, acc, '', mx, 'A', 'clip %d any a' % k)
            link(mat, inside, '', mx, 'B', 'clip %d any b' % k)
            acc = mx
    out = expr(mat, unreal.MaterialExpressionOneMinus, x + 1250, y + 600)
    link(mat, acc, '', out, '', 'clip out')
    check(mat.get_name() + ' opacity mask', M.connect_material_property(out, '', MP.MP_OPACITY_MASK))


def hill_clip_material(name, mean, target, keep):
    """The round-3 hill's own maps (/Game/LandPlaces/Mine), as M_LP_MineHill draws them, with the clip: in the mountain's version its back
    slope stands across the drift (it fell to the land 7-8 m in), and is not drawn there."""
    mat = fresh(name)
    T_ = lambda n: E.load_asset('/Game/LandPlaces/Mine/Textures/' + n)
    bc, nm, orm = T_('T_LP_MineHill_BC'), T_('T_LP_MineHill_N'), T_('T_LP_MineHill_ORM')
    check(name + ' maps', all(isinstance(t, unreal.Texture2D) for t in (bc, nm, orm)))
    b = expr(mat, unreal.MaterialExpressionTextureSample, -900, 0, texture=bc, sampler_type=ST.SAMPLERTYPE_COLOR)
    n = expr(mat, unreal.MaterialExpressionTextureSample, -900, 300, texture=nm, sampler_type=ST.SAMPLERTYPE_NORMAL)
    o = expr(mat, unreal.MaterialExpressionTextureSample, -900, 600, texture=orm, sampler_type=ST.SAMPLERTYPE_MASKS)
    one = expr(mat, unreal.MaterialExpressionConstant, -700, 700, r=1.0)
    aoc = expr(mat, unreal.MaterialExpressionScalarParameter, -700, 800, parameter_name='OcclusionInColour', default_value=0.5)
    lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, -500, 700)
    link(mat, one, '', lerp, 'A', 'ao a')
    link(mat, o, 'R', lerp, 'B', 'ao b')
    link(mat, aoc, '', lerp, 'Alpha', 'ao k')
    # round 5: recoloured to the mountain's ochre (round 3's baked grey kept as grain and stones: the hill, the heaps and the rock one ground)
    col = recolour(mat, b, mean, target, keep, x=-700)
    m1 = expr(mat, unreal.MaterialExpressionMultiply, -300, 0)
    link(mat, col, '', m1, 'A', 'colour a')
    link(mat, lerp, '', m1, 'B', 'colour b')
    check(name + ' base colour', M.connect_material_property(m1, '', MP.MP_BASE_COLOR))
    check(name + ' normal', M.connect_material_property(n, 'RGB', MP.MP_NORMAL))
    check(name + ' occlusion', M.connect_material_property(o, 'R', MP.MP_AMBIENT_OCCLUSION))
    check(name + ' roughness', M.connect_material_property(o, 'G', MP.MP_ROUGHNESS))
    check(name + ' metallic', M.connect_material_property(o, 'B', MP.MP_METALLIC))
    clip_mask(mat)
    return done(mat)


def rock_material(name, mean, target, clip=False):
    """Cosmos layered cliff rock, world-projected, recoloured to the desert (grain and light of the texture, our ochre-grey)."""
    mat = fresh(name)
    if clip:
        clip_mask(mat)
    bc = triplanar(mat, tex('MerlinsCave', 'CliffLayered_baseColor'), 600.0, 0, 0, ST.SAMPLERTYPE_COLOR)
    ao = triplanar(mat, tex('MerlinsCave', 'CliffLayered_ambientOcclusion'), 600.0, 0, 900, kind_of(tex('MerlinsCave', 'CliffLayered_ambientOcclusion')))
    ro = triplanar(mat, tex('MerlinsCave', 'CliffLayered_roughness'), 600.0, 0, 1800, kind_of(tex('MerlinsCave', 'CliffLayered_roughness')))
    col = recolour(mat, bc, mean, target, 0.08, x=400)
    aor = expr(mat, unreal.MaterialExpressionComponentMask, 400, 900, r=True, g=False, b=False, a=False)
    link(mat, ao, '', aor, '', 'ao r')
    ror = expr(mat, unreal.MaterialExpressionComponentMask, 400, 1800, r=True, g=False, b=False, a=False)
    link(mat, ro, '', ror, '', 'rough r')
    banded = expr(mat, unreal.MaterialExpressionMultiply, 800, -200)
    link(mat, col, '', banded, 'A', 'strata a')
    link(mat, strata(mat, 0, -600), '', banded, 'B', 'strata b')
    shade = expr(mat, unreal.MaterialExpressionMultiply, 1100, 0)
    link(mat, banded, '', shade, 'A', 'ao in colour a')
    lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, 950, 900, const_a=1.0)
    link(mat, aor, '', lerp, 'B', 'ao lerp b')
    half = expr(mat, unreal.MaterialExpressionConstant, 800, 1000, r=0.6)
    link(mat, half, '', lerp, 'Alpha', 'ao lerp k')
    link(mat, lerp, '', shade, 'B', 'ao in colour b')
    check(name + ' base colour', M.connect_material_property(shade, '', MP.MP_BASE_COLOR))
    check(name + ' occlusion', M.connect_material_property(aor, '', MP.MP_AMBIENT_OCCLUSION))
    rough = expr(mat, unreal.MaterialExpressionMax, 1100, 1800, const_b=0.75)
    link(mat, ror, '', rough, 'A', 'rough floor')
    check(name + ' roughness', M.connect_material_property(rough, '', MP.MP_ROUGHNESS))
    spec = expr(mat, unreal.MaterialExpressionConstant, 1100, 2000, r=0.3)
    check(name + ' specular', M.connect_material_property(spec, '', MP.MP_SPECULAR))
    mat.set_editor_property('tangent_space_normal', False)
    nrm = triplanar_normal(mat, tex('MerlinsCave', 'CliffLayered_normal'), 600.0, 0, 2700, 1.2)
    check(name + ' normal', M.connect_material_property(nrm, '', MP.MP_NORMAL))
    return done(mat)


def uv_material(name, pack, bc, nm, masks, mean, target, keep, rough_ch, ao_ch, metal_ch, tiling=1.0):
    """A plain material on the mesh's own UVs from one set of the pack's maps; colour recoloured toward target (keep of its own)."""
    mat = fresh(name)
    uv = None
    if tiling != 1.0:
        uv = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 0, u_tiling=tiling, v_tiling=tiling)
    b = expr(mat, unreal.MaterialExpressionTextureSample, -900, 0, texture=tex(pack, bc), sampler_type=kind_of(tex(pack, bc)))
    n = expr(mat, unreal.MaterialExpressionTextureSample, -900, 300, texture=tex(pack, nm), sampler_type=ST.SAMPLERTYPE_NORMAL)
    o = expr(mat, unreal.MaterialExpressionTextureSample, -900, 600, texture=tex(pack, masks), sampler_type=kind_of(tex(pack, masks)))
    if uv:
        for s in (b, n, o):
            link(mat, uv, '', s, 'UVs', 'tiling')
    col = recolour(mat, b, mean, target, keep, x=-600) if target else b
    check(name + ' base colour', M.connect_material_property(col, '' if target else 'RGB', MP.MP_BASE_COLOR))
    check(name + ' normal', M.connect_material_property(n, 'RGB', MP.MP_NORMAL))
    if ao_ch:
        check(name + ' occlusion', M.connect_material_property(o, ao_ch, MP.MP_AMBIENT_OCCLUSION))
    check(name + ' roughness', M.connect_material_property(o, rough_ch, MP.MP_ROUGHNESS))
    if metal_ch:
        check(name + ' metallic', M.connect_material_property(o, metal_ch, MP.MP_METALLIC))
    return done(mat)


def floor_material(name, mean, target):
    """The drift's and the room's dirt floor on engine boxes: Merlin's Cave dirt projected from above (world XY, 2 m a tile)."""
    mat = fresh(name)
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, -1200, 0)
    cm = expr(mat, unreal.MaterialExpressionComponentMask, -1050, 0, r=True, g=True, b=False, a=False)
    link(mat, wp, '', cm, '', 'xy')
    sc = expr(mat, unreal.MaterialExpressionDivide, -900, 0, const_b=200.0)
    link(mat, cm, '', sc, 'A', 'tile')
    b = expr(mat, unreal.MaterialExpressionTextureSample, -700, 0, texture=tex('MerlinsCave', 'T_Dirt01_color'), sampler_type=kind_of(tex('MerlinsCave', 'T_Dirt01_color')))
    n = expr(mat, unreal.MaterialExpressionTextureSample, -700, 300, texture=tex('MerlinsCave', 'T_Dirt01_normal'), sampler_type=ST.SAMPLERTYPE_NORMAL)
    o = expr(mat, unreal.MaterialExpressionTextureSample, -700, 600, texture=tex('MerlinsCave', 'T_Dirt01_mrao'), sampler_type=kind_of(tex('MerlinsCave', 'T_Dirt01_mrao')))
    for s in (b, n, o):
        link(mat, sc, '', s, 'UVs', 'uv')
    col = recolour(mat, b, mean, target, 0.2, x=-400)
    check(name + ' base colour', M.connect_material_property(col, '', MP.MP_BASE_COLOR))
    check(name + ' normal', M.connect_material_property(n, 'RGB', MP.MP_NORMAL))
    check(name + ' roughness', M.connect_material_property(o, 'G', MP.MP_ROUGHNESS))
    check(name + ' occlusion', M.connect_material_property(o, 'B', MP.MP_AMBIENT_OCCLUSION))
    return done(mat)


def black_material(name):
    """The light-tight shell behind the rock and the winze's depth: unlit black (no lamp finds a bottom or a back)."""
    mat = fresh(name)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    c = expr(mat, unreal.MaterialExpressionConstant3Vector, -300, 0, constant=unreal.LinearColor(0, 0, 0, 1))
    check(name + ' emissive', M.connect_material_property(c, '', MP.MP_EMISSIVE_COLOR))
    return done(mat)


def settle(n, pack, mat, collision_lod=0):
    mesh = E.load_asset('%s/%s/%s' % (ROOT, pack, n))
    check('mesh ' + n, isinstance(mesh, unreal.StaticMesh))
    for i in range(len(mesh.get_editor_property('static_materials'))):
        mesh.set_material(i, mat)
    ns = mesh.get_editor_property('nanite_settings')
    ns.enabled = False
    mesh.set_editor_property('nanite_settings', ns)
    mesh.set_editor_property('lod_for_collision', min(collision_lod, S.get_lod_count(mesh) - 1))
    body = mesh.get_editor_property('body_setup')
    if body:
        body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    check(n + ' saved', E.save_loaded_asset(mesh, False))
    box = mesh.get_bounding_box()
    report['meshes'][n] = {'material': mat.get_name(), 'triangles': mesh.get_num_triangles(0), 'lods': S.get_lod_count(mesh),
                           'min_cm': [round(v, 1) for v in (box.min.x, box.min.y, box.min.z)], 'max_cm': [round(v, 1) for v in (box.max.x, box.max.y, box.max.z)]}


def materials():
    tints = json.loads(os.environ.get('S47_CAVE_TINTS', '{}'))
    m = lambda k, d: tuple(tints.get(k, d))
    # round 5 colours: Tom's desert stone #b49a78 in the game's sun. Round 4's (0.19, 0.14, 0.095) came out pale cream at 120 m (the sun
    # lifts BC some 2x in sRGB, measured in round 2/3): half of it, and redder (the ratio of #b49a78 in linear, 1 : 0.71 : 0.41)
    rock = rock_material('M_MineCave_Rock', m('CliffLayered_baseColor', (0.2, 0.2, 0.2)), m('rock_target', (0.105, 0.075, 0.044)), clip=True)
    hill = hill_clip_material('M_MineCave_HillClip', m('T_LP_MineHill_BC', (0.097, 0.093, 0.084)), m('hill_target', (0.112, 0.082, 0.050)), 0.2)
    rust = uv_material('M_MineCave_Rust', 'SpanishCottage', 'T_WoodTrim_BC', 'T_WoodTrim_N', 'T_WoodTrim_ORM', m('T_WoodTrim_BC', (0.2, 0.15, 0.1)),
                       m('rust_target', (0.075, 0.035, 0.018)), 0.0, 'G', 'R', None, tiling=4.0)
    rock_dark = rock_material('M_MineCave_RockIn', m('CliffLayered_baseColor', (0.2, 0.2, 0.2)), m('rock_in_target', (0.09, 0.065, 0.04)))
    floor = floor_material('M_MineCave_Floor', m('T_Dirt01_color', (0.2, 0.2, 0.2)), m('floor_target', (0.12, 0.10, 0.08)))
    black = black_material('M_MineCave_Black')
    timber = uv_material('M_MineCave_Timber', 'SpanishCottage', 'T_WoodTrim_BC', 'T_WoodTrim_N', 'T_WoodTrim_ORM', m('T_WoodTrim_BC', (0.2, 0.15, 0.1)),
                         m('timber_target', (0.09, 0.075, 0.06)), 0.35, 'G', 'R', None)
    planks = uv_material('M_MineCave_Planks', 'AbandonedVillage', 'T_Wood_Albedo', 'T_Wood_Normal', 'T_Wood_ORM', m('T_Wood_Albedo', (0.2, 0.15, 0.1)),
                         m('timber_target', (0.09, 0.075, 0.06)), 0.35, 'G', 'R', None)
    shovel = uv_material('M_MineCave_Shovel', 'AbandonedVillage', 'T_Shovel_01_BC', 'T_Shovel_01_N', 'T_Shovel_01_ROHM', None, None, 1.0, 'R', 'G', 'A')
    lantern = uv_material('M_MineCave_Lantern', 'AbandonedVillage', 'T_Lantern_BC', 'T_Lantern_N', 'T_Lantern_ROHM', None, None, 1.0, 'R', 'G', 'A')
    for n in ('SM_BasaltCliff01', 'SM_Cliff_01', 'SM_Cliff_02', 'SM_Cliff_03'):
        settle(n, 'MerlinsCave' if n.startswith('SM_Basalt') else 'AbandonedVillage', rock, 1)
    for n in ('SM_BasaltRock01', 'SM_BasaltPebbles01'):
        settle(n, 'MerlinsCave', rock_dark)
    settle('SM_Rock', 'AbandonedVillage', rock_dark)
    for n in MESHES['SpanishCottage']:
        settle(n, 'SpanishCottage', timber)
    for n in ('SM_Wood_Planks_01_SetA', 'SM_Wood_Planks_01_SetB'):
        settle(n, 'AbandonedVillage', planks)
    settle('SM_Shovel', 'AbandonedVillage', shovel)
    settle('SM_Lantern', 'AbandonedVillage', lantern)
    note('own materials', [x.get_name() for x in (rock, rock_dark, hill, rust, floor, black, timber, planks, shovel, lantern)])


try:
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([ROOT], True)
    save()
    survey() if STAGE == 'survey' else materials()
    report['status'] = 'PASS'
    unreal.log('S47: CAVE %s PASS' % STAGE)
except Exception as error:
    report['status'] = 'FAIL'
    report['error'] = traceback.format_exc()
    unreal.log_error('S47: CAVE FAIL ' + repr(error))
finally:
    save()
