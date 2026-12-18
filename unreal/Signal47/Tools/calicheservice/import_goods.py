"""Import the own Caliche sale meshes and their shared print and surface materials."""
import importlib.util
import os
from pathlib import Path
import subprocess

import unreal as ue

HERE = Path(__file__).resolve().parent
FOLDER = "/Game/CalicheService/Goods"
E = ue.EditorAssetLibrary
M = ue.MaterialEditingLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
directory = Path(os.environ["S47_CALICHE_GOODS_FBX"]).resolve()


def material(name, colour=None, roughness=.63, metallic=0., opacity=None):
    asset_name = "M_CalicheGoods_" + name
    path = FOLDER + "/" + asset_name
    mat = E.load_asset(path) if E.does_asset_exist(path) else TOOLS.create_asset(
        asset_name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    assert isinstance(mat, ue.Material), path
    M.delete_all_material_expressions(mat)
    if colour is not None:
        node = M.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -360, 0)
        node.set_editor_property("constant", ue.LinearColor(*colour, 1.))
        assert M.connect_material_property(node, "", ue.MaterialProperty.MP_BASE_COLOR)
    for key, value, y in ((ue.MaterialProperty.MP_ROUGHNESS, roughness, 170),
                          (ue.MaterialProperty.MP_METALLIC, metallic, 250)):
        node = M.create_material_expression(mat, ue.MaterialExpressionConstant, -360, y)
        node.set_editor_property("r", value)
        assert M.connect_material_property(node, "", key)
    if opacity is not None:
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("translucency_lighting_mode",
                                ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        node = M.create_material_expression(mat, ue.MaterialExpressionConstant, -360, 330)
        node.set_editor_property("r", opacity)
        assert M.connect_material_property(node, "", ue.MaterialProperty.MP_OPACITY)
    return mat


def save_material(mat):
    errors = M.recompile_material(mat)
    assert not errors, errors
    assert E.save_loaded_asset(mat, only_if_is_dirty=False)


def print_atlas():
    texture_name = "T_CalicheGoods_Print"
    path = directory / (texture_name + ".png")
    env = {k:v for k,v in os.environ.items() if k not in ("PYTHONHOME","PYTHONPATH")}
    subprocess.run(["python3", str(HERE.parent/"fx"/"paint_packages.py"),
                    str(HERE.parents[1]/"Content"/"Fonts"), str(path)],
                   env=env, check=True)
    task = ue.AssetImportTask()
    task.filename = str(path)
    task.destination_path = FOLDER
    task.destination_name = texture_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    TOOLS.import_asset_tasks([task])
    texture = E.load_asset(FOLDER+"/"+texture_name)
    assert isinstance(texture, ue.Texture2D)
    # Custom atlas UVs hide the texel scale from texture streaming on small props.
    texture.set_editor_property("never_stream", True)
    assert E.save_loaded_asset(texture, only_if_is_dirty=False)
    return texture


def print_material(atlas):
    mat = material("Print", roughness=.56)
    uv = M.create_material_expression(mat, ue.MaterialExpressionCustom, -270, -90)
    uv.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT2)
    inputs = []
    for name in ("Pattern", "StockLine"):
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    uv.set_editor_property("inputs", inputs)
    uv.set_editor_property("code", """
int sku = clamp((int)round(StockLine), 1, 19);
float v = 1.0 - Pattern.y;
bool reverse = v > 1.002;
float localV = reverse ? v-1.0 : v;
float2 tile = float2(sku % 8, sku / 8 + (reverse ? 4 : 0));
float2 pos = lerp(0.009, 0.991, saturate(float2(Pattern.x, 1.0-localV)));
return (tile + pos) / float2(8,8);
""")
    sku = M.create_material_expression(mat, ue.MaterialExpressionScalarParameter, -540, 25)
    sku.set_editor_property("parameter_name", "StockLine")
    sku.set_editor_property("default_value", 1.0)
    coords = M.create_material_expression(mat, ue.MaterialExpressionTextureCoordinate, -540, -110)
    assert M.connect_material_expressions(coords,"",uv,"Pattern")
    assert M.connect_material_expressions(sku,"",uv,"StockLine")
    sample = M.create_material_expression(mat, ue.MaterialExpressionTextureSample, 5, -50)
    sample.set_editor_property("texture", atlas)
    assert M.connect_material_expressions(uv,"",sample,"UVs")
    assert M.connect_material_property(sample,"RGB",ue.MaterialProperty.MP_BASE_COLOR)
    return mat


def import_goods():
    recipe = HERE.parent / "fieldintegration" / "import_recipe.py"
    spec = importlib.util.spec_from_file_location("s47_goods_mesh_recipe", recipe)
    R = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(R)
    switch = "Interchange.FeatureFlags.Import.FBX"
    previous = ue.SystemLibrary.get_console_variable_int_value(switch)
    ue.SystemLibrary.execute_console_command(None, switch+" 0")
    try:
        surfaces = (
            ("Card", (.29,.177,.09), .79, 0, None),
            ("Paper", (.56,.47,.31), .83, 0, None),
            ("Aluminium", (.61,.62,.64), .28, .78, None),
            ("Recess", (.083,.078,.065), .46, .42, None),
            ("Brass", (.58,.37,.15), .29, .75, None),
            ("CellRed", (.46,.06,.032), .44, .02, None),
            ("Blister", (.84,.90,.95), .20, 0, .20),
            ("Canvas", (.32,.20,.096), .81, 0, None),
            ("Stitch", (.61,.42,.24), .77, 0, None),
            ("Rubber", (.036,.040,.037), .72, 0, None),
        )
        mesh_only = os.environ.get("S47_CALICHE_GOODS_MESH_ONLY") == "1"
        paths = sorted(directory.glob("SM_CalicheGoods_*.fbx"))
        if mesh_only:
            materials = {name: E.load_asset(FOLDER+"/M_CalicheGoods_"+name)
                         for name in ["Print", *(row[0] for row in surfaces)]}
            assert all(materials.values()) and paths
            assert all(E.does_asset_exist(FOLDER+"/"+path.stem) for path in paths)
        else:
            materials = {"Print": print_material(print_atlas())}
            for name, colour, roughness, metal, opacity in surfaces:
                materials[name] = material(name, colour, roughness, metal, opacity)
            for mat in materials.values():
                save_material(mat)
            assert len(paths) == 19, paths
        for path in paths:
            mesh = R.import_mesh(path, FOLDER)
            has_print = False
            for i, slot in enumerate(mesh.get_editor_property("static_materials")):
                name = str(slot.material_slot_name)
                mesh.set_material(i, materials[name])
                has_print |= name == "Print"
            bounds = mesh.get_bounds()
            assert has_print and abs(bounds.origin.z-bounds.box_extent.z) < .1, path
            assert 0.5 < max(bounds.box_extent.x, bounds.box_extent.y, bounds.box_extent.z)*2 < 30., path
            assert E.save_loaded_asset(mesh, only_if_is_dirty=False)
            ue.log(f"CALICHE GOODS imported {path.stem}, {bounds}")
    finally:
        ue.SystemLibrary.execute_console_command(None, switch+" "+str(previous))


import_goods()
