"""UnrealEditor-Cmd Python: SM_S47_Mesas and M_S47_Mesa in /Game/Mesas (MESAS-20261201, S47Mesas.h).

S47_MESA_ROOT = the folder with SM_S47_Mesas.glb (build_mesas.py); S47_MESA_REPORT = the JSON to write; S47_MESA_MATERIAL_ONLY=1 for the
material alone. Same import path as the range (import_range.py: a GLB by AssetImportTask), Nanite with a small fallback, no collision,
no distance field, no ray tracing. Touches nothing outside /Game/Mesas. Run by run_import_mesas.py under the production lease.

The material reads only what is already ours (Tools/freeformterrain, CC0 scans and made maps):
- the apron (vertex colour A) is the range's own far soil, by the range's own maps at the range's own UVs (UV0 is the range's map:
  T_FF_Range_C, T_FF_Range_M), with its tint, shrubs, patches and haze, so where the apron goes under the range there is one land.
- the rock is painted by its height over the foot (UV1.x, 0 at the foot, 1 at the top) in beds: for the sandstone mesas (UV1.y 0) red
  beds below, buff sandstone in the cliffs, a pale cap; for the basalt-capped ones (UV1.y 1) grey-tan slopes, a pale cliff and the dark
  basalt cap (vertex colour G). The beds of T_FF_Range_B go through it by absolute height, thin, so a band is never one flat colour.
  The cliff scan (T_FF_RangeCliff_D) from the sides, the basalt's from above, as on the range; desert varnish: dark streaks down the
  cliffs from the rim, longer under the cap.
- talus (B): the rock of the beds above, broken: darker, with boulders as a dark speckle (basalt boulders on the basalt mesas' slopes).
- the colours are ratios to the soil's mean (as the range's beds), so the day's and the night's tint carry them as they carry the land.
  Haze as the range's (HazeStartM, HazeScaleM, HazeMost, HazeColor), copied from the range's MID by S47Mesas.
- no specular, as the range (a low sun drew white stripes); the normal is the mesh's, levelled off with the haze.
"""
import json
import os
from pathlib import Path
import sys
import traceback

import unreal

HERE = Path(__file__).resolve().parent
for p in (HERE.parent / 'freeformterrain', Path(os.environ.get('S47_FF_TOOLS', '/nonexistent'))):
    if p.is_dir():
        sys.path.insert(0, str(p))
import import_ground_relief as G

DEST = '/Game/Mesas'
NAME = 'M_S47_Mesa'
MESH = 'SM_S47_Mesas'
OWNER = 'S47Mesas_v1'
FF = '/Game/FreeformTerrain'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
FALLBACK_SHARE = .06
MEAN_MIP = 9
BED_SECTION_M = 512.
ROCK_SPAN = (23., 97., 19.)


def owned_or_new(path):
    if E.does_asset_exist(path):
        if E.get_metadata_tag(E.load_asset(path), 'S47Owner') != OWNER:
            raise RuntimeError('not owned: ' + path)
        if not E.delete_asset(path):
            raise RuntimeError('could not replace ' + path)


def need(path):
    a = E.load_asset(path)
    if a is None:
        raise RuntimeError('missing ' + path)
    return a


def build_material(mat, out):
    node, wire, custom, sample, world_uv = G.node, G.wire, G.custom, G.sample, G.world_uv
    F1, F2, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT2, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    gray_linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    color = dict(r=True, g=True, b=False, a=False)
    rock = json.loads(Path(os.environ['S47_MESA_ROCK_JSON']).read_text())['means_linear'] if os.environ.get('S47_MESA_ROCK_JSON') else {'Cliff': (.3, .2, .14), 'Basalt': (.1, .1, .1)}
    col_map, mask_map = need(FF + '/T_FF_Range_C'), need(FF + '/T_FF_Range_M')
    cliff, basalt, beds_map, noise = need(FF + '/T_FF_RangeCliff_D'), need(FF + '/T_FF_RangeBasalt_D'), need(FF + '/T_FF_Range_B'), need(FF + '/T_FF_Noise')
    sand, gravel = need('/Game/Backdrop/Textures/T_GroundSand_D'), need('/Game/Backdrop/Textures/T_GroundGravel_D')
    macro = need('/Game/Web/Tex/T4.T4')

    wp = node(mat, unreal.MaterialExpressionWorldPosition, -3600, -1800)
    cam = node(mat, unreal.MaterialExpressionCameraPositionWS, -3600, -1720)
    obj = node(mat, unreal.MaterialExpressionObjectPositionWS, -3600, -1640)
    uv0 = node(mat, unreal.MaterialExpressionTextureCoordinate, -3600, -1560, coordinate_index=0)
    uv1 = node(mat, unreal.MaterialExpressionTextureCoordinate, -3600, -1480, coordinate_index=1)
    vcol = node(mat, unreal.MaterialExpressionVertexColor, -3600, -1400)
    vnorm = node(mat, unreal.MaterialExpressionVertexNormalWS, -3600, -1320)

    def map_sample(tex, x, y):
        s = node(mat, unreal.MaterialExpressionTextureSample, x, y)
        s.set_editor_property('texture', tex)
        s.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_MASKS if tex is mask_map else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        s.set_editor_property('sampler_source', unreal.SamplerSourceMode.SSM_CLAMP_WORLD_GROUP_SETTINGS)
        wire(uv0, '', s, 'UVs')
        return s
    c_map, m_map = map_sample(col_map, -3200, -1100), map_sample(mask_map, -3200, -1300)

    def turned(metres, degrees, x, y):
        code = 'float a = %f; float2 p = World.xy * 0.01; return float2(p.x * cos(a) - p.y * sin(a), p.x * sin(a) + p.y * cos(a)) / %f;' % (degrees * .0174533, metres)
        return custom(mat, code, dict(World=wp), F2, x, y)

    def mean_of(texture, x, y):
        s = sample(mat, texture, world_uv(mat, wp, color, 2.4, x - 300, y), x, y)
        s.set_editor_property('mip_value_mode', unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
        s.set_editor_property('const_mip_value', MEAN_MIP)
        return s
    mean_sand, mean_gravel = mean_of(sand, -2200, -160), mean_of(gravel, -2200, -80)
    p1 = sample(mat, macro, turned(613., 23., -2500, -400), -2200, -400)
    p2 = sample(mat, macro, turned(1717., -37., -2500, -320), -2200, -320)
    p3 = sample(mat, macro, turned(211., 61., -2500, -240), -2200, -240)
    d1 = sample(mat, noise, turned(97., 17., -2500, -60), -2200, 20, gray_linear)
    d2 = sample(mat, noise, turned(131., -52., -2500, 20), -2200, 100, gray_linear)
    boulders = sample(mat, noise, turned(29., 71., -2500, 120), -2200, 180, gray_linear)

    haze_start = node(mat, unreal.MaterialExpressionScalarParameter, -3000, -1900, parameter_name='HazeStartM', default_value=1500.)
    haze_scale = node(mat, unreal.MaterialExpressionScalarParameter, -3000, -1820, parameter_name='HazeScaleM', default_value=3800.)
    haze_most = node(mat, unreal.MaterialExpressionScalarParameter, -3000, -1740, parameter_name='HazeMost', default_value=.76)
    haze = custom(mat, 'float d = length(Camera - World) * 0.01; return Most * (1.0 - exp(-max(d - Start, 0.0) / Scale)) * lerp(1.0, 0.2, M.a * VA * (1.0 - smoothstep(3000.0, 8000.0, d)));',
                  dict(Camera=cam, World=wp, Start=haze_start, Scale=haze_scale, Most=haze_most, M=(m_map, 'RGBA'), VA=(vcol, 'A')), F1, -2700, -1850)

    # the rock scans from the sides (x and y faces), the basalt's from above, as the range's (each a pattern of mean 1)
    sides = dict(x=dict(r=False, g=True, b=True, a=False), y=dict(r=True, g=False, b=True, a=False), z=color)
    uv_near = {k: world_uv(mat, wp, c, ROCK_SPAN[0], -2500, i * 100) for i, (k, c) in enumerate(sides.items())}
    uv_far = {k: world_uv(mat, wp, c, ROCK_SPAN[1], -2500, 300 + i * 100) for i, (k, c) in enumerate(sides.items())}
    cliff_n = {k: sample(mat, cliff, uv_near[k], -2200, i * 100) for i, k in enumerate(sides)}
    cliff_f = {k: sample(mat, cliff, uv_far[k], -2200, 300 + i * 100) for i, k in enumerate(sides)}
    bas_z = sample(mat, basalt, uv_near['z'], -2200, 600)
    # desert varnish: streaks down the faces, long and thin (the noise stretched 25 times down the cliff), seen from either side
    streak = custom(mat, 'float w = sin(World.z * 0.01 / 23.0 + World.x * 0.01 / 61.0) * 0.35 + sin(World.y * 0.01 / 97.0) * 0.5; float2 a = float2(World.y * 0.01 / 41.0 + w, World.z * 0.01 / 520.0); float2 b = float2(World.x * 0.01 / 37.0 + w, World.z * 0.01 / 520.0); return float2(0,0) + (abs(N.x) > abs(N.y) ? a : b);',
                    dict(World=wp, N=vnorm), F2, -2500, 760)
    varnish = sample(mat, noise, streak, -2200, 760, gray_linear)
    beds_uv = custom(mat, 'float h = (World.z - Obj.z) * 0.01; return float2(h / %f + UV1.y * 0.37, 0.5);' % BED_SECTION_M, dict(World=wp, Obj=obj, UV1=uv1), F2, -2500, 280)
    beds = node(mat, unreal.MaterialExpressionTextureSample, -2200, 280)
    beds.set_editor_property('texture', beds_map)
    beds.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    G.shared(beds)
    wire(beds_uv, '', beds, 'UVs')

    cm, bm = rock['Cliff'], rock['Basalt']
    stone = custom(mat, """
float dist = length(Camera - World) * 0.01;
float3 n = normalize(N);
float3 w = pow(abs(n), 5.0); w /= max(w.x + w.y + w.z, 0.0001);
float3 cm = float3(%f, %f, %f);
float bm = dot(float3(%f, %f, %f), float3(0.3, 0.59, 0.11));
float tz = dot(BZ.rgb, float3(0.3, 0.59, 0.11)) / bm;
float3 a = (X * w.x + Y * w.y) / cm + float3(tz, tz, tz) * w.z;
float3 b = (FX * w.x + FY * w.y) / cm + float3(1, 1, 1) * w.z;
float kNear = 1.0 - smoothstep(1500.0, 3500.0, dist);
float3 r = lerp(float3(1, 1, 1), clamp(a, 0.4, 1.8), kNear) * clamp(lerp(1.0, b, 0.5 * (1.0 - 0.5 * smoothstep(3000.0, 9000.0, dist))), 0.6, 1.5);
float l = dot(r, float3(0.3, 0.59, 0.11));
return lerp(float3(l, l, l), r, 0.25);
""" % (cm[0], cm[1], cm[2], bm[0], bm[1], bm[2]), dict(X=cliff_n['x'], Y=cliff_n['y'], BZ=bas_z, FX=cliff_f['x'], FY=cliff_f['y'], N=vnorm, Camera=cam, World=wp), F3, -1800, 0)

    tint = node(mat, unreal.MaterialExpressionVectorParameter, -950, -650, parameter_name='GroundTint', default_value=G.DEFAULT_TINT)
    vc_tint = node(mat, unreal.MaterialExpressionVectorParameter, -950, -560, parameter_name='FootVertexColor', default_value=unreal.LinearColor(.82, .80, .76, 1))
    rock_tint = node(mat, unreal.MaterialExpressionVectorParameter, -950, -470, parameter_name='RockTint', default_value=unreal.LinearColor(1., 1., 1., 1))
    scrub = node(mat, unreal.MaterialExpressionVectorParameter, -950, -380, parameter_name='ShrubColor', default_value=unreal.LinearColor(.050, .055, .030, 1))
    haze_col = node(mat, unreal.MaterialExpressionVectorParameter, -950, -290, parameter_name='HazeColor', default_value=unreal.LinearColor(.17, .20, .26, 1))
    # the beds, as ratios to the soil's mean (linear). Retune here or on the MID from a picture.
    p = lambda name, v, y: node(mat, unreal.MaterialExpressionVectorParameter, -950, y, parameter_name=name, default_value=unreal.LinearColor(v[0], v[1], v[2], 1))
    red = p('BedRed', (1.30, .66, .50), -200)
    buff = p('BedBuff', (1.62, 1.08, .74), -110)
    pale = p('BedPale', (1.85, 1.55, 1.22), -20)
    grey = p('BedGrey', (1.24, 1.0, .84), 70)
    cap_dark = p('BasaltCap', (.34, .33, .34), 160)
    rock_mul = node(mat, unreal.MaterialExpressionScalarParameter, -950, 250, parameter_name='MesaRock', default_value=1.)
    land = custom(mat, """
float dist = length(Camera - World) * 0.01;
float3 mean = lerp(MeanSand, MeanGravel, 0.55) * Tint * Vc;
float up = 1.0 - VA;
// the range's own far soil here (its map at its UVs), its patches and its shrubs: the apron is that land
float3 soil = mean * Col.rgb * 2.5;
soil *= lerp(1.0, 0.90 + 0.20 * saturate((P3 - 0.22) / 0.33), 1.0 - saturate(Haze * 3.0));
// the beds by height over the foot: sandstone mesas red below, buff in the cliffs, pale under the cap; basalt ones grey-tan and pale
float hn = UV1.x;
float bas = UV1.y;
float3 sandBeds = lerp(Red, lerp(Red, Buff, 0.55), smoothstep(0.18, 0.34, hn));
sandBeds = lerp(sandBeds, Buff, smoothstep(0.40, 0.50, hn));
sandBeds = lerp(sandBeds, Pale, smoothstep(0.66, 0.80, hn));
float3 basBeds = lerp(Grey, Buff * 0.92, smoothstep(0.30, 0.45, hn));
basBeds = lerp(basBeds, Pale * 0.95, smoothstep(0.62, 0.75, hn));
float3 ratio = lerp(sandBeds, basBeds, bas);
// thin beds through every band, from the range's bed map by absolute height
float3 thin = Bed.rgb * 2.5 / float3(0.92, 0.76, 0.66);
ratio *= lerp(float3(1, 1, 1), thin, 0.45);
ratio *= lerp(0.88, 1.12, saturate((P1 - 0.22) / 0.33));
float3 rockC = mean * RockTint * ratio * Stone * Mul;
// desert varnish: darker streaks hanging from the rim, most on the upper cliff
float vstreak = smoothstep(0.45, 0.75, Var) * (0.35 + 0.65 * smoothstep(0.35, 0.95, hn));
rockC *= 1.0 - 0.28 * vstreak * V.r * (0.5 + P1);
// the cap: dark basalt on the basalt mesas, the pale sandstone's own on the others
float3 capC = lerp(mean * RockTint * Pale * 1.04 * Stone, mean * RockTint * Cap * Stone, bas);
rockC = lerp(rockC, capC, V.g * (1.0 - 0.15 * bas * (1.0 - V.r)));
// talus: the beds above it, broken and darker, boulders as a speckle (dark basalt blocks on the basalt mesas)
float3 talus = mean * RockTint * lerp(ratio, Pale, 0.25) * 0.78 * Mul;
float rocks = smoothstep(0.62, 0.78, Boulder);
talus = lerp(talus, lerp(talus * 0.62, mean * Cap * 0.9, bas), rocks * 0.8);
talus = lerp(talus, soil, 0.25);
// the top: thin soil and grass over the cap, the cap showing through
float3 topC = lerp(soil * 0.95, capC, 0.45);
float3 c = soil;
c = lerp(c, talus, saturate(V.b) * up);
c = lerp(c, rockC, saturate(V.r) * up);
c = lerp(c, topC, V.g * (1.0 - V.r) * up);
// shrubs on the soil and the talus: juniper and creosote, as on the range
float near = saturate((dist - 120.0) / 200.0);
float dotsAt = D1 * 0.55 + D2 * 0.45;
float want = lerp(0.62, 0.52, saturate(V.b * 0.6 + VA * 0.4));
float shrub = smoothstep(want, want + 0.07, dotsAt) * (1.0 - saturate(V.r * 1.5));
c = lerp(c, Shrub, shrub * near * lerp(0.70, 0.35, saturate(Haze * 2.0)));
return c;
""", dict(Camera=cam, World=wp, MeanSand=(mean_sand, 'RGB'), MeanGravel=(mean_gravel, 'RGB'), Tint=tint, Vc=vc_tint, V=(vcol, ''), VA=(vcol, 'A'),
          Col=(c_map, 'RGBA'), P1=(p1, 'R'), P3=(p3, 'R'), Haze=haze, UV1=uv1, Red=red, Buff=buff, Pale=pale, Grey=grey, Cap=cap_dark,
          Bed=(beds, 'RGBA'), RockTint=rock_tint, Stone=stone, Mul=rock_mul, Var=(varnish, 'R'), Boulder=(boulders, 'R'),
          D1=(d1, 'A'), D2=(d2, 'B'), Shrub=scrub), F3, -600, -700)
    base = G.lerp(mat, land, haze_col, haze, -300, -700)
    normal = custom(mat, """
float3 n = normalize(N);
float3 toEye = normalize(Camera - World);
float3 flat_ = normalize(float3(0, 0, 1) * 0.7 + toEye * 0.7);
return normalize(lerp(n, flat_, saturate(Haze * 0.38)));
""", dict(N=vnorm, Camera=cam, World=wp, Haze=haze), F3, -300, -300)
    L.connect_material_property(base, '', unreal.MaterialProperty.MP_BASE_COLOR)
    L.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -300, -150, r=.92), '', unreal.MaterialProperty.MP_ROUGHNESS)
    L.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -300, -60, r=0.), '', unreal.MaterialProperty.MP_SPECULAR)
    L.connect_material_property(normal, '', unreal.MaterialProperty.MP_NORMAL)
    mat.set_editor_property('tangent_space_normal', False)
    mat.set_editor_property('used_with_nanite', True)
    out['emissive_connected'] = False


def make_material(report):
    out = report.setdefault('material', {'status': 'RUNNING'})
    path = DEST + '/' + NAME
    mat = E.load_asset(path) if E.does_asset_exist(path) else None
    if mat is not None and E.get_metadata_tag(mat, 'S47Owner') != OWNER:
        raise RuntimeError('not owned: ' + path)
    if mat is None:
        mat = T.create_asset(NAME, DEST, unreal.Material, unreal.MaterialFactoryNew())
    else:
        L.delete_all_material_expressions(mat)
    build_material(mat, out)
    errors = [str(e) for e in L.recompile_material(mat)]
    out['compile_errors'] = errors
    if errors:
        raise RuntimeError('mesa material failed: ' + '; '.join(errors))
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mat):
        raise RuntimeError('mesa material save failed')
    out['path'] = mat.get_path_name()
    out['status'] = 'PASS'
    return mat


def import_mesh(root, mat, out):
    path = DEST + '/' + MESH
    owned_or_new(path)
    work = DEST + '/_import_' + MESH
    if E.does_directory_exist(work):
        E.delete_directory(work)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(root / (MESH + '.glb')))
    task.set_editor_property('destination_path', work)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    T.import_asset_tasks([task])
    source = None
    for a in E.list_assets(work, recursive=True):
        if isinstance(E.load_asset(a), unreal.StaticMesh):
            source = a.split('.')[0]
    if source is None:
        raise RuntimeError('No static mesh imported')
    mesh = E.load_asset(source)
    mesh.set_material(0, mat)
    if not E.rename_asset(source, path):
        raise RuntimeError('could not move mesh to ' + path)
    mesh = E.load_asset(path)
    E.delete_directory(work)
    b = S.get_lod_build_settings(mesh, 0)
    b.set_editor_property('generate_lightmap_u_vs', False)
    b.set_editor_property('use_full_precision_u_vs', True)
    b.set_editor_property('remove_degenerates', False)
    b.set_editor_property('recompute_normals', False)
    b.set_editor_property('distance_field_resolution_scale', 0.)
    S.set_lod_build_settings(mesh, 0, b)
    mesh.set_editor_property('light_map_coordinate_index', 0)
    n = mesh.get_editor_property('nanite_settings')
    n.set_editor_property('enabled', True)
    n.set_editor_property('generate_fallback', unreal.NaniteGenerateFallback.ENABLED)
    n.set_editor_property('fallback_target', unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    n.set_editor_property('fallback_percent_triangles', FALLBACK_SHARE)
    n.set_editor_property('fallback_relative_error', 0.)
    mesh.set_editor_property('nanite_settings', n)
    mesh.set_editor_property('support_ray_tracing', False)
    setup = mesh.get_editor_property('body_setup')
    if setup:
        setup.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        S.remove_collisions(mesh)
    E.set_metadata_tag(mesh, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mesh):
        raise RuntimeError('could not save ' + path)
    box = mesh.get_bounding_box()
    desc = mesh.get_static_mesh_description(0)
    out.update(source_triangles=desc.get_triangle_count(), source_vertices=desc.get_vertex_count(), fallback_triangles=mesh.get_num_triangles(0),
               bounds_cm={'min': [box.min.x, box.min.y, box.min.z], 'max': [box.max.x, box.max.y, box.max.z]})
    v = desc.get_vertex_position(unreal.VertexID(0))
    out['first_vertex_cm'] = [v.x, v.y, v.z]
    rng = E.load_asset(FF + '/SM_FF_Range')
    if rng is not None:
        rb = rng.get_bounding_box()
        out['range_bounds_cm'] = {'min': [rb.min.x, rb.min.y, rb.min.z], 'max': [rb.max.x, rb.max.y, rb.max.z]}


def main():
    root = Path(os.environ['S47_MESA_ROOT'])
    path = Path(os.environ['S47_MESA_REPORT'])
    report = {'status': 'RUNNING'}
    try:
        if not E.does_directory_exist(DEST):
            E.make_directory(DEST)
        mat = make_material(report)
        report['mesh'] = {}
        if os.environ.get('S47_MESA_MATERIAL_ONLY') != '1':
            import_mesh(root, mat, report['mesh'])
        report['status'] = 'PASS_MESAS'
    except Exception:
        report['status'] = 'FAIL'
        report['error'] = traceback.format_exc()
    path.write_text(json.dumps(report, indent=1, default=str) + '\n')


if os.environ.get('S47_MESA_APPLY') == '1':
    main()
