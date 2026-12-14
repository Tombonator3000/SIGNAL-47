"""UnrealEditor-Cmd Python: the slope plants' meshes and materials in /Game/FreeformTerrain/SlopePlants (SLOPEPLANTS-20261201, S47SlopePlants.h).

S47_SP_ROOT = the folder build_plants.py wrote (FBX per LOD, plants.json); S47_SP_REPORT = the JSON to write. Touches nothing outside
/Game/FreeformTerrain/SlopePlants (cooked with /Game/FreeformTerrain: DefaultGame.ini). Run by run_import_slopeplants.py under the
production lease, with the legacy FBX importer (Interchange off for FBX, as Tools/desertplants).

- M_S47_SlopePlant (one-sided) and M_S47_SlopePlant2S (two-sided, the yucca's and the grama's blades): opaque, the colour from the
  vertices (stored as sqrt of linear albedo: VertexColorPower 2), times Tint; the range's haze (HazeColor, HazeStartM, HazeScaleM,
  HazeMost, the same formula as M_S47_FreeformRange, copied from the range's MID by S47SlopePlants), so a plant 6 km out is as hazed
  as the slope under it. FarGrow: past 1.5 km a plant swells by up to (1 + FarGrow) over the next 4 km (world position offset, in the
  instance's own frame), so a juniper 5 km out stays a dot of a pixel or two instead of flickering under one. No specular to speak of.
- Every mesh: the three authored LODs (no reduction), screen sizes from plants.json's LOD distances and the mesh's bounds, no Nanite,
  no collision, no lightmap UVs, no distance field, no ray tracing.
"""
import json
import math
import os
from pathlib import Path
import traceback

import unreal

DEST = '/Game/FreeformTerrain/SlopePlants'
OWNER = 'S47SlopePlants_v1'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
# UE's ComputeBoundsScreenSize at a 90-degree horizontal field of view on 16:9: 2 * max(.5 * 1, .5 * 16/9) * r / d
SCREEN_K = 16.0 / 9.0


def node(mat, cls, x, y, **p):
    n = L.create_material_expression(mat, cls, x, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    return n


def wire(a, out, b, pin):
    if not L.connect_material_expressions(a, out, b, pin):
        raise RuntimeError('No such pin: %s output %r to %s input %r' % (a.get_name(), out, b.get_name(), pin))


def custom(mat, code, inputs, output, x, y):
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
        wire(expression, out, n, name)
    return n


def require_vacant(name):
    # Even an S47Owner-tagged package may now contain hand edits.
    path = DEST + '/' + name
    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    folder = content / DEST.removeprefix('/Game/')
    if folder.resolve() != folder or (os.path.lexists(folder) and not folder.is_dir()):
        raise RuntimeError('unsafe destination: ' + str(folder))
    if (E.does_asset_exist(path) or unreal.find_object(None, path + '.' + name) is not None
            or (folder.exists() and any(p.name.partition('.')[0].casefold() == name.casefold() for p in folder.iterdir()))):
        raise RuntimeError('slope plant import requires a new target: ' + path)


def distinct(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise RuntimeError('duplicate key in plants.json')
    return result


def preflight(root, contract):
    # Match build_plants.py. No duplicate names, extra paths or missing LOD sources.
    meshes = {'SM_SP_' + stem for stem in ('Juniper_A', 'Juniper_B', 'Creosote_A', 'Creosote_B',
                                           'MormonTea_A', 'Yucca_A', 'Yucca_B', 'Grama_A')}
    if set(contract['meshes']) != meshes:
        raise RuntimeError('unexpected slope plant model set')
    for name in ['M_S47_SlopePlant', 'M_S47_SlopePlant2S', *sorted(meshes)]:
        require_vacant(name)
    for name, row in contract['meshes'].items():
        distances = row['lod_m']
        if (row['material'] not in ('M_S47_SlopePlant', 'M_S47_SlopePlant2S')
                or not isinstance(distances, list) or len(distances) != 2
                or not all(type(d) in (int, float) and math.isfinite(d) for d in distances)
                or not 0 < distances[0] < distances[1]):
            raise RuntimeError('invalid material or LOD distances: ' + name)
        if not isinstance(row['lods'], list) or len(row['lods']) != 3:
            raise RuntimeError('expected three LODs: ' + name)
        for level, suffix in zip(row['lods'], ('', '_LOD1', '_LOD2')):
            stem = name + suffix
            fbx = root / (stem + '.fbx')
            if (level.get('name') != stem or level.get('fbx') != fbx.name
                    or type(level.get('triangles')) is not int or level['triangles'] <= 0
                    or not fbx.is_file() or fbx.stat().st_size == 0):
                raise RuntimeError('invalid or missing LOD: ' + stem)


def build_material(mat, two_sided):
    vc = node(mat, unreal.MaterialExpressionVertexColor, -1400, -400)
    power = node(mat, unreal.MaterialExpressionScalarParameter, -1400, -300, parameter_name='VertexColorPower', default_value=2.0)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -1400, -220, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    haze_col = node(mat, unreal.MaterialExpressionVectorParameter, -1400, -120, parameter_name='HazeColor', default_value=unreal.LinearColor(.12, .19, .34, 1))
    start = node(mat, unreal.MaterialExpressionScalarParameter, -1400, -20, parameter_name='HazeStartM', default_value=900.)
    scale = node(mat, unreal.MaterialExpressionScalarParameter, -1400, 60, parameter_name='HazeScaleM', default_value=3800.)
    most = node(mat, unreal.MaterialExpressionScalarParameter, -1400, 140, parameter_name='HazeMost', default_value=.88)
    cam = node(mat, unreal.MaterialExpressionCameraPositionWS, -1400, 220)
    wp = node(mat, unreal.MaterialExpressionWorldPosition, -1400, 300)
    wp.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    # NATURE-20261201 (S47Nature, NAir 1 while s47.look.Nature is on): the air as the range's, the land dimmed and the air's own light added
    nair = node(mat, unreal.MaterialExpressionScalarParameter, -1400, 600, parameter_name='NAir', default_value=0.)
    absorb = node(mat, unreal.MaterialExpressionScalarParameter, -1400, 680, parameter_name='NHazeAbsorb', default_value=1.)
    light = node(mat, unreal.MaterialExpressionVectorParameter, -1400, 760, parameter_name='NHazeLight', default_value=unreal.LinearColor(0, 0, 0, 1))
    hz = custom(mat, """
float d = length(Camera - World) * 0.01;
return Most * (1.0 - exp(-max(d - Start, 0.0) / Scale));
""", dict(Start=start, Scale=scale, Most=most, Camera=cam, World=wp), F1, -900, -300)
    base = custom(mat, """
float3 albedo = pow(saturate(Vc.rgb), Power) * Tint;
return lerp(lerp(albedo, HazeColor, Haze), albedo * (1.0 - saturate(Haze * Absorb)), Air);
""", dict(Vc=(vc, ''), Power=power, Tint=(tint, 'RGB'), HazeColor=(haze_col, 'RGB'), Haze=hz, Absorb=absorb, Air=nair), F3, -900, -200)
    L.connect_material_property(base, '', unreal.MaterialProperty.MP_BASE_COLOR)
    air = custom(mat, 'return Light * Haze * Air;', dict(Light=(light, 'RGB'), Haze=hz, Air=nair), F3, -900, -100)
    L.connect_material_property(air, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    L.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -600, 0, r=.9), '', unreal.MaterialProperty.MP_ROUGHNESS)
    L.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -600, 80, r=.2), '', unreal.MaterialProperty.MP_SPECULAR)
    # the far swell: the vertex's offset from the instance's pivot, in world terms, times how much it grows here
    local = node(mat, unreal.MaterialExpressionPreSkinnedPosition, -1400, 420)
    to_world = node(mat, unreal.MaterialExpressionTransform, -1200, 420)
    to_world.set_editor_property('transform_source_type', unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    to_world.set_editor_property('transform_type', unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    wire(local, '', to_world, '')
    grow = node(mat, unreal.MaterialExpressionScalarParameter, -1400, 520, parameter_name='FarGrow', default_value=.5)
    wpo = custom(mat, """
float d = length(Camera - World) * 0.01;
return Offset * Grow * saturate((d - 1500.0) / 4000.0);
""", dict(Offset=to_world, Grow=grow, Camera=cam, World=wp), F3, -900, 420)
    L.connect_material_property(wpo, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    mat.set_editor_property('two_sided', bool(two_sided))
    mat.set_editor_property('used_with_instanced_static_meshes', True)
    mat.set_editor_property('used_with_nanite', False)


def make_material(name, two_sided, report):
    path = DEST + '/' + name
    require_vacant(name)
    mat = T.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    if not mat or mat.get_path_name() != path + '.' + name:
        raise RuntimeError('unexpected material: ' + path)
    build_material(mat, two_sided)
    errors = [str(e) for e in L.recompile_material(mat)]
    report.setdefault('materials', {})[name] = {'compile_errors': errors}
    if errors:
        raise RuntimeError(name + ' failed: ' + '; '.join(errors))
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mat):
        raise RuntimeError('could not save ' + path)
    return mat


def fbx_options():
    options = unreal.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_as_skeletal = False
    options.import_mesh = True
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    options.import_materials = False
    options.import_textures = False
    data = options.static_mesh_import_data
    data.combine_meshes = True
    data.auto_generate_collision = False
    data.generate_lightmap_u_vs = False
    data.convert_scene = True
    data.convert_scene_unit = True
    data.force_front_x_axis = True
    data.set_editor_property('coordinate_system_policy', unreal.CoordinateSystemPolicy.MATCH_UP_FORWARD_AXES)
    # (measured in Tools/townbuildings: FBX (x,y,z) lands as UE (-y,-x,z); +90 degrees gives (x,-y,z). A plant turns at random anyway.)
    data.import_rotation = unreal.Rotator(pitch=0, yaw=90, roll=0)
    data.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
    data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    return options


def import_mesh(root, name, row, mat, out):
    path = DEST + '/' + name
    require_vacant(name)
    task = unreal.AssetImportTask()
    task.filename = str(root / row['lods'][0]['fbx'])
    task.destination_path = DEST
    task.destination_name = name
    task.replace_existing = False
    task.replace_existing_settings = False
    task.automated = True
    task.save = False
    task.options = fbx_options()
    task.factory = unreal.FbxFactory()
    T.import_asset_tasks([task])
    mesh, = task.get_objects()
    if not isinstance(mesh, unreal.StaticMesh) or mesh.get_path_name() != path + '.' + name:
        raise RuntimeError('no static mesh: ' + path)
    for index, level in enumerate(row['lods'][1:], 1):
        got = S.import_lod(mesh, index, str(root / level['fbx']))
        if got != index:
            raise RuntimeError('%s LOD%d import gave %r' % (name, index, got))
    lods = S.get_lod_count(mesh)
    if lods != len(row['lods']):
        raise RuntimeError('%s has %d LODs, want %d' % (name, lods, len(row['lods'])))
    for index in range(lods):
        b = S.get_lod_build_settings(mesh, index)
        b.set_editor_property('generate_lightmap_u_vs', False)
        b.set_editor_property('recompute_normals', False)
        b.set_editor_property('recompute_tangents', True)
        b.set_editor_property('remove_degenerates', False)
        b.set_editor_property('distance_field_resolution_scale', 0.)
        S.set_lod_build_settings(mesh, index, b)
    for slot in range(len(mesh.get_editor_property('static_materials'))):
        mesh.set_material(slot, mat)
    n = mesh.get_editor_property('nanite_settings')
    n.set_editor_property('enabled', False)
    mesh.set_editor_property('nanite_settings', n)
    mesh.set_editor_property('support_ray_tracing', False)
    setup = mesh.get_editor_property('body_setup')
    if setup:
        S.remove_collisions(mesh)
        setup.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    radius_m = mesh.get_bounds().sphere_radius / 100.0
    d1, d2 = row['lod_m']
    screens = [1.0, min(.9, SCREEN_K * radius_m / d1), min(.5, SCREEN_K * radius_m / d2)]
    if not S.set_lod_screen_sizes(mesh, screens):
        raise RuntimeError(name + ': screen sizes refused')
    E.set_metadata_tag(mesh, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mesh):
        raise RuntimeError('could not save ' + path)
    box = mesh.get_bounding_box()
    out[name] = {'triangles': [mesh.get_num_triangles(i) for i in range(lods)], 'want_triangles': [l['triangles'] for l in row['lods']],
                 'screen_sizes': list(S.get_lod_screen_sizes(mesh)), 'radius_m': radius_m, 'material': mat.get_name(),
                 'bounds_cm': {'min': [box.min.x, box.min.y, box.min.z], 'max': [box.max.x, box.max.y, box.max.z]}}


def main():
    root = Path(os.environ['S47_SP_ROOT'])
    path = Path(os.environ['S47_SP_REPORT'])
    if path.suffix != '.json' or os.path.lexists(path):
        raise RuntimeError('expected new JSON report')
    report = {'status': 'RUNNING'}
    try:
        contract = json.loads((root / 'plants.json').read_text(), object_pairs_hook=distinct)
        preflight(root, contract)
        if not E.does_directory_exist(DEST):
            E.make_directory(DEST)
        mats = {False: make_material('M_S47_SlopePlant', False, report), True: make_material('M_S47_SlopePlant2S', True, report)}
        report['meshes'] = {}
        for name, row in contract['meshes'].items():
            import_mesh(root, name, row, mats[row['material'].endswith('2S')], report['meshes'])
        report['status'] = 'PASS_SLOPEPLANTS'
    except Exception:
        report['status'] = 'FAIL'
        report['error'] = traceback.format_exc()
    with path.open('x') as stream:
        stream.write(json.dumps(report, indent=1, default=str) + '\n')


if os.environ.get('S47_SP_APPLY') == '1':
    main()
