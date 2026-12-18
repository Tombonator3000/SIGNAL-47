"""Import the SARO restroom V2 (build_toilet.py's FBX and baked maps) into /Game/SaroToiletV2.

UnrealEditor-Cmd <Signal47.uproject> -run=pythonscript -script=<this> -unattended -nullrhi -nosplash -NoSound
 '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
env S47_TOILETV2_SRC: build_toilet.py's out dir (model_contract.json, fbx/, textures/); S47_TOILETV2_REPORT: the JSON report.
The FBX recipe (axes, yaw 90, normals and tangents) is the substation's (Tools/substation/import_assets.py), so Blender (x,y,z)
lands at UE (100x, -100y, 100z) = S47Three::ToUE(three) and every mesh is placed with an identity transform.
Writes only /Game/SaroToiletV2; no licensed or shared asset is touched.
"""
import json
import os
import traceback
from pathlib import Path

import unreal

SRC = Path(os.environ['S47_TOILETV2_SRC'])
REPORT = Path(os.environ['S47_TOILETV2_REPORT'])
DEST = '/Game/SaroToiletV2'
E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
ML = unreal.MaterialEditingLibrary
report = {'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'meshes': [], 'created': []}


def check(name, cond, detail=None):
    report['checks'].append({'name': name, 'pass': bool(cond), 'detail': detail})
    REPORT.write_text(json.dumps(report, indent=2) + '\n')
    assert cond, (name, detail)


def expr(mat, cls, x=0, y=0, **values):
    n = ML.create_material_expression(mat, cls, x, y)
    for k, v in values.items():
        n.set_editor_property(k, v)
    return n


def texture(path, role):
    name = Path(path).stem
    dest = DEST + '/Textures'
    task = unreal.AssetImportTask()
    task.filename, task.destination_path, task.destination_name = str(path), dest, name
    task.replace_existing, task.automated, task.save = True, True, True
    T.import_asset_tasks([task])
    tex = E.load_asset(dest + '/' + name)
    check(name + ' texture', isinstance(tex, unreal.Texture2D), str(path))
    tex.set_editor_property('srgb', role == 'BC')
    if role == 'N':
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('flip_green_channel', True)     # Blender bakes OpenGL (+Y) tangent normals; UE wants DirectX
    elif role in ('R', 'M'):
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
    E.save_loaded_asset(tex)
    report['created'].append(dest + '/' + name)
    return tex


def material(slot, textures, emissive=False):
    dest = DEST + '/Materials'
    path = dest + '/' + slot
    mat = E.load_asset(path) if E.does_asset_exist(path) else T.create_asset(slot, dest, unreal.Material, unreal.MaterialFactoryNew())
    for old in list(ML.get_material_expressions(mat)):
        ML.delete_material_expression(mat, old)
    check(slot + ' graph cleared', ML.get_num_material_expressions(mat) == 0)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    samplers = {
        'BC': unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,
        'R': unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,
        'M': unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,
        'N': unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
    }
    nodes = {}
    for i, role in enumerate(('BC', 'R', 'M', 'N')):
        tex = texture(textures[role], role)
        nodes[role] = expr(mat, unreal.MaterialExpressionTextureSample, -600, i * 260, texture=tex, sampler_type=samplers[role])
    ML.connect_material_property(nodes['BC'], 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
    if slot == 'M_SaroToiletV2_Mirror':
        # Round 2: the glass as a mirror for Lumen. The bake gives the clean silver .03 and its smudges up to .14 (BC1's 5 bits and the
        # mips lift that); below GlassRoughFrom the roughness is scaled by GlassRoughScale, blending back to the bake by GlassRoughTo, so
        # the clean glass traces sharp (Lumen traces up to .35, S47Lighting) while the stainless frame (.26 up) and the desilvered edges
        # and foot (.55, metallic .05, near black) are the bake's own and stay matte.
        scale = expr(mat, unreal.MaterialExpressionScalarParameter, -600, 1100, parameter_name='GlassRoughScale', default_value=0.35)
        lo = expr(mat, unreal.MaterialExpressionMultiply, -380, 1100)
        check(slot + ' glass rough A', ML.connect_material_expressions(nodes['R'], 'R', lo, 'A'))
        check(slot + ' glass rough B', ML.connect_material_expressions(scale, '', lo, 'B'))
        sub = expr(mat, unreal.MaterialExpressionSubtract, -380, 1250, const_b=0.08)
        check(slot + ' glass from', ML.connect_material_expressions(nodes['R'], 'R', sub, 'A'))
        mul = expr(mat, unreal.MaterialExpressionMultiply, -260, 1250, const_b=1.0 / (0.20 - 0.08))
        check(slot + ' glass span', ML.connect_material_expressions(sub, '', mul, 'A'))
        sat = expr(mat, unreal.MaterialExpressionSaturate, -150, 1250)
        check(slot + ' glass sat', ML.connect_material_expressions(mul, '', sat, ''))
        lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, -60, 1100)
        check(slot + ' glass lerp A', ML.connect_material_expressions(lo, '', lerp, 'A'))
        check(slot + ' glass lerp B', ML.connect_material_expressions(nodes['R'], 'R', lerp, 'B'))
        check(slot + ' glass lerp alpha', ML.connect_material_expressions(sat, '', lerp, 'Alpha'))
        ML.connect_material_property(lerp, '', unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        ML.connect_material_property(nodes['R'], 'R', unreal.MaterialProperty.MP_ROUGHNESS)
    ML.connect_material_property(nodes['M'], 'R', unreal.MaterialProperty.MP_METALLIC)
    ML.connect_material_property(nodes['N'], 'RGB', unreal.MaterialProperty.MP_NORMAL)
    if emissive:
        # S47SaroToilet drives the lens as it drove the old diffuser's Flat MID: "Emissive" (colour) x "EmissivePower"
        col = expr(mat, unreal.MaterialExpressionVectorParameter, -600, 1100, parameter_name='Emissive', default_value=unreal.LinearColor(0, 0, 0, 1))
        pw = expr(mat, unreal.MaterialExpressionScalarParameter, -600, 1300, parameter_name='EmissivePower', default_value=0.0)
        m1 = expr(mat, unreal.MaterialExpressionMultiply, -300, 1100)
        check(slot + ' emissive A', ML.connect_material_expressions(nodes['BC'], 'RGB', m1, 'A'))
        check(slot + ' emissive B', ML.connect_material_expressions(col, '', m1, 'B'))
        m2 = expr(mat, unreal.MaterialExpressionMultiply, -150, 1200)
        check(slot + ' emissive C', ML.connect_material_expressions(m1, '', m2, 'A'))
        check(slot + ' emissive D', ML.connect_material_expressions(pw, '', m2, 'B'))
        ML.connect_material_property(m2, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    errors = list(ML.recompile_material(mat) or [])
    check(slot + ' compiles', not errors, errors)
    E.save_loaded_asset(mat)
    report['created'].append(path)
    return mat


def import_mesh(path):
    asset = DEST + '/Meshes/' + path.stem
    if E.does_asset_exist(asset):
        check(path.stem + ' old mesh removed', E.delete_asset(asset))
    o = unreal.FbxImportUI()
    o.automated_import_should_detect_type = False
    o.import_as_skeletal = False
    o.import_mesh = True
    o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    o.import_materials = False
    o.import_textures = False
    d = o.static_mesh_import_data
    d.combine_meshes = True
    d.auto_generate_collision = False
    d.generate_lightmap_u_vs = True
    d.convert_scene = True
    d.convert_scene_unit = True
    d.force_front_x_axis = True
    d.set_editor_property('coordinate_system_policy', unreal.CoordinateSystemPolicy.MATCH_UP_FORWARD_AXES)
    d.import_rotation = unreal.Rotator(pitch=0, yaw=90, roll=0)
    d.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
    task = unreal.AssetImportTask()
    task.filename, task.destination_path, task.destination_name = str(path), DEST + '/Meshes', path.stem
    task.replace_existing = task.replace_existing_settings = task.automated = task.save = True
    task.options, task.factory = o, unreal.FbxFactory()
    T.import_asset_tasks([task])
    mesh = E.load_asset(asset)
    check(path.stem + ' imported', isinstance(mesh, unreal.StaticMesh))
    report['created'].append(asset)
    return mesh


try:
    contract = json.loads((SRC / 'model_contract.json').read_text())
    # the axis probe first: Blender centre (2,4,6) m must land at (200,-400,600) cm
    probe = import_mesh(SRC / 'fbx' / 'axis_probe.fbx')
    bb = probe.get_bounding_box()
    c = [(bb.min.x + bb.max.x) / 2, (bb.min.y + bb.max.y) / 2, (bb.min.z + bb.max.z) / 2]
    check('axis probe centre', all(abs(a - b) < 1.0 for a, b in zip(c, contract['axis_probe_expected_UE_center_cm'])), c)
    E.delete_asset(DEST + '/Meshes/axis_probe')
    report['created'].remove(DEST + '/Meshes/axis_probe')
    for name, row in contract['parts'].items():
        mesh = import_mesh(Path(row['fbx']))
        mats = [material(s['slot'], s['textures'], s.get('emissive', False)) for s in row['slots']]
        n = len(mesh.static_materials)
        check(name + ' slot count', n == len(mats), [n, len(mats)])
        for i, m in enumerate(mats):
            mesh.set_material(i, m)
        mesh.set_editor_property('light_map_resolution', 128 if name.endswith('Shell') else 64)
        E.save_loaded_asset(mesh)
        bb = mesh.get_bounding_box()
        lo3, hi3 = row['bounds_three_m']
        # S47Three::ToUE(three) = (100x, 100z, 100y): the import must agree with the contract's three bounds
        want_min = [lo3[0] * 100, lo3[2] * 100, lo3[1] * 100]
        got_min = [bb.min.x, bb.min.y, bb.min.z]
        check(name + ' placement', all(abs(a - b) < 1.0 for a, b in zip(want_min, got_min)), {'want_min_cm': want_min, 'got_min_cm': got_min})
        report['meshes'].append({'name': name, 'triangles': row['triangles'], 'slots': [s['slot'] for s in row['slots']]})
    report['status'] = 'PASS'
except Exception:
    report['status'] = 'FAIL'
    report['error'] = traceback.format_exc()
    unreal.log_error(report['error'])
REPORT.write_text(json.dumps(report, indent=2) + '\n')
