#!/usr/bin/env python3
"""Import SM_S47_PowerWireSpan.fbx and build /Game/Signal47/Materials/M_S47_PowerWireWind in UE 5.8."""
import json
import os
import sys
import unreal

FBX_PATH = '/home/tom/scratch-bm/world-overhaul/power_wire/SM_S47_PowerWireSpan.fbx'
MESH_PKG = '/Game/Signal47/Meshes'
MESH_NAME = 'SM_S47_PowerWireSpan'
MAT_PKG = '/Game/Signal47/Materials'
MAT_NAME = 'M_S47_PowerWireWind'
MPC_PATH = '/Game/Web/Base/MPC_Web.MPC_Web'
OUT_REPORT = '/home/tom/scratch-bm/world-overhaul/power_wire/native-import-wire.json'


def build_wire_material():
    eal = unreal.EditorAssetLibrary
    mel = unreal.MaterialEditingLibrary
    mat_path = f'{MAT_PKG}/{MAT_NAME}'
    if eal.does_asset_exist(mat_path):
        eal.delete_asset(mat_path)

    factory = unreal.MaterialFactoryNew()
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(MAT_NAME, MAT_PKG, unreal.Material, factory)
    assert mat is not None, 'Failed to create M_S47_PowerWireWind'

    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_SURFACE)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property('used_with_instanced_static_meshes', True)

    def node(cls, x, y):
        return mel.create_material_expression(mat, cls, x, y)

    base = node(unreal.MaterialExpressionConstant3Vector, -350, -250)
    base.set_editor_property('constant', unreal.LinearColor(0.042, 0.043, 0.046, 1.0))
    mel.connect_material_property(base, '', unreal.MaterialProperty.MP_BASE_COLOR)

    rough = node(unreal.MaterialExpressionConstant, -350, -100)
    rough.set_editor_property('r', 0.62)
    mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)

    metal = node(unreal.MaterialExpressionConstant, -350, 0)
    metal.set_editor_property('r', 0.25)
    mel.connect_material_property(metal, '', unreal.MaterialProperty.MP_METALLIC)

    mpc = unreal.load_asset(MPC_PATH)
    assert mpc is not None, f'Missing {MPC_PATH}'

    w_time = node(unreal.MaterialExpressionCollectionParameter, -900, 120)
    w_time.set_editor_property('collection', mpc)
    w_time.set_editor_property('parameter_name', 'WindTime')

    w_amp = node(unreal.MaterialExpressionCollectionParameter, -900, 240)
    w_amp.set_editor_property('collection', mpc)
    w_amp.set_editor_property('parameter_name', 'WindAmp')

    uv_coord = node(unreal.MaterialExpressionTextureCoordinate, -900, 360)
    uv_coord.set_editor_property('coordinate_index', 0)

    sag_cm = node(unreal.MaterialExpressionPerInstanceCustomData, -900, 500)
    sag_cm.set_editor_property('data_index', 0)
    sag_cm.set_editor_property('const_default_value', 85.0)

    phase_seed = node(unreal.MaterialExpressionPerInstanceCustomData, -900, 620)
    phase_seed.set_editor_property('data_index', 1)
    phase_seed.set_editor_property('const_default_value', 0.0)

    hlsl = """
float u = saturate(UV.x);
float swayW = sin(3.14159265 * u);
float sagW = 4.0 * u * (1.0 - u);
float sagZ = -SagCm * 2.2 * sagW;
float gust = 0.65 + 0.35 * sin(WindTime * 0.41 + PhaseSeed * 6.28318);
float windOn = step(0.0, PhaseSeed);
float swayAmp = max(WindAmp, 0.15) * 10.5 * swayW * gust * windOn;
float swayX = sin(WindTime * 2.15 + PhaseSeed * 19.37) * swayAmp;
float swayY = cos(WindTime * 1.43 + PhaseSeed * 11.71) * swayAmp * 0.45;
return float3(swayX, swayY, sagZ);
"""
    wpo = node(unreal.MaterialExpressionCustom, -450, 320)
    wpo.set_editor_property('code', hlsl)
    wpo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)

    inputs = []
    for pname in ('WindTime', 'WindAmp', 'UV', 'SagCm', 'PhaseSeed'):
        ci = unreal.CustomInput()
        ci.set_editor_property('input_name', pname)
        inputs.append(ci)
    wpo.set_editor_property('inputs', inputs)

    mel.connect_material_expressions(w_time, '', wpo, 'WindTime')
    mel.connect_material_expressions(w_amp, '', wpo, 'WindAmp')
    mel.connect_material_expressions(uv_coord, '', wpo, 'UV')
    mel.connect_material_expressions(sag_cm, '', wpo, 'SagCm')
    mel.connect_material_expressions(phase_seed, '', wpo, 'PhaseSeed')
    mel.connect_material_property(wpo, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    mel.recompile_material(mat)
    eal.save_asset(mat_path, only_if_is_dirty=False)
    return mat


def import_wire_mesh(mat):
    eal = unreal.EditorAssetLibrary
    mesh_path = f'{MESH_PKG}/{MESH_NAME}'
    if eal.does_asset_exist(mesh_path):
        eal.delete_asset(mesh_path)

    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_textures = False
    opts.import_materials = False
    opts.import_as_skeletal = False
    opts.static_mesh_import_data.combine_meshes = True
    opts.static_mesh_import_data.auto_generate_collision = False
    opts.static_mesh_import_data.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE

    task = unreal.AssetImportTask()
    task.filename = FBX_PATH
    task.destination_path = MESH_PKG
    task.destination_name = MESH_NAME
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = opts

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(f'{mesh_path}.{MESH_NAME}')
    assert mesh is not None, 'Failed to import SM_S47_PowerWireSpan'

    mesh.set_material(0, mat)
    mesh.set_editor_property('positive_bounds_extension', unreal.Vector(120.0, 120.0, 250.0))
    mesh.set_editor_property('negative_bounds_extension', unreal.Vector(120.0, 120.0, 250.0))
    eal.save_asset(mesh_path, only_if_is_dirty=False)
    return mesh


def main():
    mat = build_wire_material()
    mesh = import_wire_mesh(mat)
    b = mesh.get_bounding_box()
    report = {
        'status': 'PASS',
        'material': mat.get_path_name(),
        'mesh': mesh.get_path_name(),
        'num_triangles': mesh.get_num_triangles(0),
        'num_materials': len(mesh.static_materials),
        'bounds_min': [round(b.min.x, 3), round(b.min.y, 3), round(b.min.z, 3)],
        'bounds_max': [round(b.max.x, 3), round(b.max.y, 3), round(b.max.z, 3)],
    }
    os.makedirs(os.path.dirname(OUT_REPORT), exist_ok=True)
    with open(OUT_REPORT, 'w') as f:
        json.dump(report, f, indent=2)
    print('POWER_WIRE_IMPORT_PASS', json.dumps(report))


if __name__ == '__main__':
    main()
