"""UnrealEditor-Cmd Python: the Freeform ground meshes and their material, /Game/FreeformTerrain.

S47_FF_ROOT = the folder with mesh/*.glb; S47_FF_REPORT = the JSON to write. Same import path as the
exported web geometry (a GLB by AssetImportTask), so the frame and pivot are those of g873 and g4.
Stages a private candidate only. Run by run_import.py under the production lease.
"""
import json
import os
from pathlib import Path
import sys
import traceback

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import import_ground_relief as MAT
import run_import as guard

DEST = '/Game/FreeformTerrain'
E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
MESHES = {'SM_FF_Ground_Road': '/Game/Web/Geo/geo_007/StaticMeshes/g873.g873', 'SM_FF_Ground_Saro': '/Game/MotelV2/Trim/g4.g4'}
COLLISION = {'SM_FF_Ground_Road': 'SM_FF_Ground_Road_Col', 'SM_FF_Ground_Saro': 'SM_FF_Ground_Saro_Col'}
FALLBACK_SHARE = .04
SAMPLES = 2000


def bounds(mesh):
    b = mesh.get_bounding_box()
    return {'min': [b.min.x, b.min.y, b.min.z], 'max': [b.max.x, b.max.y, b.max.z]}


def import_one(root, name, mat, out):
    path = DEST + '/' + name
    work = DEST + '/_import_' + name
    if E.does_asset_exist(path) or E.does_directory_exist(work):
        raise RuntimeError('Occupied import destination: ' + path)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(root / 'mesh' / (name + '.glb')))
    task.set_editor_property('destination_path', work)
    task.set_editor_property('replace_existing', False)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    T.import_asset_tasks([task])
    made = list(task.get_objects())
    out['imported_assets'] = [a.get_path_name() for a in made]
    if not made or any(not p.startswith(work + '/') for p in out['imported_assets']):
        raise RuntimeError('Unexpected import path: ' + name)
    source, = [a for a in made if isinstance(a, unreal.StaticMesh)]
    if source.get_name() != name or E.does_asset_exist(path):
        raise RuntimeError('Unexpected mesh or occupied destination: ' + path)
    source.set_material(0, mat)
    mesh = T.duplicate_asset(name, DEST, source)
    if not mesh or mesh == source or mesh.get_path_name() != path + '.' + name or mesh.get_material(0) != mat:
        raise RuntimeError('Invalid terrain duplicate: ' + name)
    return mesh


def configure_collision(mesh, out):
    """A plain mesh for traces only: never drawn, no Nanite, no ray tracing, no distance field."""
    b = S.get_lod_build_settings(mesh, 0)
    b.set_editor_property('generate_lightmap_u_vs', False)
    b.set_editor_property('remove_degenerates', False)
    b.set_editor_property('recompute_normals', False)
    b.set_editor_property('distance_field_resolution_scale', 0.)
    S.set_lod_build_settings(mesh, 0, b)
    mesh.set_editor_property('support_ray_tracing', False)
    n = mesh.get_editor_property('nanite_settings')
    n.set_editor_property('enabled', False)
    mesh.set_editor_property('nanite_settings', n)
    setup = mesh.get_editor_property('body_setup')
    if setup:
        setup.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    E.set_metadata_tag(mesh, 'S47Owner', MAT.OWNER)
    if not E.save_loaded_asset(mesh):
        raise RuntimeError('could not save ' + mesh.get_path_name())
    out['triangles_lod0'] = mesh.get_num_triangles(0)
    out['bounds_cm'] = bounds(mesh)


def configure(mesh, out, collision_mesh):
    # UV1 carries the sediment and stone: no generated lightmap UV may write over it
    b = S.get_lod_build_settings(mesh, 0)
    b.set_editor_property('generate_lightmap_u_vs', False)
    b.set_editor_property('use_full_precision_u_vs', True)
    b.set_editor_property('remove_degenerates', False)
    b.set_editor_property('recompute_normals', False)
    b.set_editor_property('distance_field_resolution_scale', .25)
    S.set_lod_build_settings(mesh, 0, b)
    mesh.set_editor_property('light_map_coordinate_index', 0)
    # Nanite, with a fallback of 4 %: ray tracing and complex collision use it (not 100 % as the old grounds)
    n = S.get_nanite_settings(mesh) if hasattr(S, 'get_nanite_settings') else mesh.get_editor_property('nanite_settings')
    n.set_editor_property('enabled', True)
    n.set_editor_property('generate_fallback', unreal.NaniteGenerateFallback.ENABLED)
    n.set_editor_property('fallback_target', unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    n.set_editor_property('fallback_percent_triangles', FALLBACK_SHARE)
    n.set_editor_property('fallback_relative_error', 0.)
    mesh.set_editor_property('nanite_settings', n)
    mesh.set_editor_property('support_ray_tracing', True)
    # traces go to the plain mesh beside it: the 4 % fallback is metres out over 38 km2
    mesh.set_editor_property('complex_collision_mesh', collision_mesh)
    setup = mesh.get_editor_property('body_setup')
    if setup:
        setup.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    E.set_metadata_tag(mesh, 'S47Owner', MAT.OWNER)
    if not E.save_loaded_asset(mesh):
        raise RuntimeError('could not save ' + mesh.get_path_name())
    if mesh.get_editor_property('complex_collision_mesh') != collision_mesh:
        raise RuntimeError('complex collision mesh did not hold: ' + mesh.get_path_name())
    out['complex_collision_mesh'] = collision_mesh.get_path_name()
    actual = mesh.get_editor_property('nanite_settings')
    out['nanite'] = actual.enabled
    out['fallback_percent_triangles'] = actual.fallback_percent_triangles


def readback(mesh, out):
    collision = mesh.get_editor_property('complex_collision_mesh')
    setup = mesh.get_editor_property('body_setup')
    out['path'] = mesh.get_path_name()
    out['collision_mesh'] = collision.get_path_name() if collision else None
    out['complex'] = bool(setup and setup.get_editor_property('collision_trace_flag') ==
                          unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    out['nanite'] = mesh.get_editor_property('nanite_settings').enabled
    out['uv_channels'] = S.get_num_uv_channels(mesh, 0) if hasattr(S, 'get_num_uv_channels') else None
    out['bounds_cm'] = bounds(mesh)
    out['slots'] = [str(s.get_editor_property('material_interface').get_path_name()) if s.get_editor_property('material_interface') else None for s in mesh.get_editor_property('static_materials')]
    out['lod_count'] = S.get_lod_count(mesh)
    out['fallback_triangles_lod0'] = mesh.get_num_triangles(0)
    b = mesh.get_lod_build_settings(0) if hasattr(mesh, 'get_lod_build_settings') else S.get_lod_build_settings(mesh, 0)
    out['generate_lightmap_uvs'] = b.get_editor_property('generate_lightmap_u_vs')
    desc = mesh.get_static_mesh_description(0)
    n = desc.get_vertex_count()
    t = desc.get_triangle_count()
    out['source_vertices'] = n
    out['source_triangles'] = t
    rows = []
    step = max(1, n // SAMPLES)
    for i in range(0, n, step):
        vid = unreal.VertexID(i)
        p = desc.get_vertex_position(vid)
        row = [p.x, p.y, p.z]
        try:
            instances = desc.get_vertex_vertex_instances(vid)
            if instances:
                row.append(list((desc.get_vertex_instance_uv(instances[0], 0).x, desc.get_vertex_instance_uv(instances[0], 0).y)))
                row.append(list((desc.get_vertex_instance_uv(instances[0], 1).x, desc.get_vertex_instance_uv(instances[0], 1).y)))
        except Exception as error:
            out['uv_read_error'] = str(error)
        rows.append(row)
    out['vertex_samples'] = rows
    out['has_vertex_colors'] = S.has_vertex_colors(mesh) if hasattr(S, 'has_vertex_colors') else None
    try:
        # the colours as the build holds them, by GeometryScript from the source model
        options = unreal.GeometryScriptCopyMeshFromAssetOptions()
        options.set_editor_property('apply_build_settings', False)
        options.set_editor_property('request_tangents', False)
        lod = unreal.GeometryScriptMeshReadLOD()
        lod.set_editor_property('lod_type', unreal.GeometryScriptLODType.SOURCE_MODEL)
        lod.set_editor_property('lod_index', 0)
        dynamic = unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh, unreal.DynamicMesh(), options, lod)[0]
        got = unreal.GeometryScript_VertexColors.get_mesh_per_vertex_colors(dynamic)
        colors = next(g for g in got if isinstance(g, unreal.GeometryScriptColorList))
        values = unreal.GeometryScript_List.convert_color_list_to_array(colors)
        step = max(1, len(values) // 1000)
        pick = [values[i] for i in range(0, len(values), step)]
        out['vertex_color_stats'] = {'n': len(values), 'mean': [sum(getattr(c, k) for c in pick) / len(pick) for k in 'rgb'], 'min': [min(getattr(c, k) for c in pick) for k in 'rgb'], 'max': [max(getattr(c, k) for c in pick) for k in 'rgb']}
    except Exception as error:
        out['vertex_color_read_error'] = str(error)


def main():
    root = Path(os.environ['S47_FF_ROOT'])
    path = Path(os.environ['S47_FF_REPORT'])
    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    dest = content / 'FreeformTerrain'
    if (path.name != 'import.json' or path.resolve() != path or os.path.lexists(path)
            or path.is_relative_to(content.parent) or dest.resolve() != dest):
        raise RuntimeError('Unsafe report or terrain path')
    here = Path(__file__).resolve().parent
    if (Path(guard.__file__).resolve() != here / 'run_import.py'
            or Path(MAT.__file__).resolve() != here / 'import_ground_relief.py'
            or '-run=pythonscript' not in unreal.SystemLibrary.get_command_line().lower().split()):
        raise RuntimeError('Use run_import.py in a fresh commandlet')
    only = os.environ['S47_FF_ONLY']
    if (root.resolve() != root or path.parent.parent != root / 'report'
            or MAT.DEST != DEST or MAT.NAME + '.uasset' != guard.MATERIAL
            or tuple(name for name, _ in MAT.GROUND_TEXTURES) != guard.TEXTURES):
        raise RuntimeError('Unexpected terrain input or texture list')
    guard.check_mounts(content, path.parent, only)
    report = {'status': 'RUNNING'}
    try:
        selected = [n for n in MESHES if not only or n == 'SM_FF_Ground_' + only]
        expected = {name + '.uasset' for n in selected for name in (n, COLLISION[n])}
        if expected != {n for n in guard.candidates(only) if n.startswith('SM_')}:
            raise RuntimeError('Incorrect terrain selection')
        for visual in selected:
            for name in (visual, COLLISION[visual]):
                if (not (root / 'mesh' / (name + '.glb')).is_file() or E.does_asset_exist(DEST + '/' + name)
                        or E.does_directory_exist(DEST + '/_import_' + name) or os.path.lexists(dest / ('_import_' + name))
                        or any(dest.glob(name + '.*'))):
                    raise RuntimeError('Missing source or occupied destination: ' + name)
        if not only and E.list_assets(DEST, recursive=True):
            raise RuntimeError('Existing terrain assets protected')
        mat = E.load_asset(MAT.DEST + '/' + MAT.NAME) if only else MAT.main(report)
        if not mat or mat.get_path_name() != MAT.DEST + '/' + MAT.NAME + '.' + MAT.NAME:
            raise RuntimeError('Missing ground material')
        report['meshes'] = {}
        for name, old in MESHES.items():
            if name not in selected:
                continue
            out = report['meshes'].setdefault(name, {})
            col_out = report['meshes'].setdefault(COLLISION[name], {})
            collision_mesh = import_one(root, COLLISION[name], mat, col_out)
            configure_collision(collision_mesh, col_out)
            mesh = import_one(root, name, mat, out)
            configure(mesh, out, collision_mesh)
            readback(mesh, out)
            readback(collision_mesh, col_out)
            guard.validate_pair(name, report['meshes'])
            ref = E.load_asset(old)
            if ref is not None:
                out['old_mesh'] = old
                out['old_bounds_cm'] = bounds(ref)
                out['old_triangles_lod0'] = ref.get_num_triangles(0)
        report['assets'] = [str(a) for a in E.list_assets(DEST, recursive=True)]
        guard.export_candidate(root, path.parent, dest, only)
        report['status'] = 'STAGED'
    except Exception:
        report['status'] = 'FAIL'
        report['error'] = traceback.format_exc()
    with path.open('x') as out:
        json.dump(report, out, indent=1, default=str, allow_nan=False)


if os.environ.get('S47_FF_APPLY') == '1':
    main()
