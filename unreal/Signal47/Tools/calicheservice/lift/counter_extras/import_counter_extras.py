"""Import D324 hero counter props & architectural shell trims to /Game/CalicheService/Lift/CounterExtras.

UnrealEditor-Cmd ... -run=pythonscript -script=import_counter_extras.py -unattended -NullRHI
Interchange.FeatureFlags.Import.FBX=0 must be set so FbxFactory + import_recipe +90 deg convention applies.
"""
import json
import os
import sys
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "fieldintegration"))
import import_recipe as recipe  # noqa: E402

DEST = "/Game/CalicheService/Lift/CounterExtras"
SRC = Path(os.path.expanduser(os.environ.get("S47_D324_EXTRAS_OUT", "~/scratch-bm/d330-codex/counter_extras/out"))).resolve()
ROWS = json.loads((HERE / "materials.json").read_text())
recipe.REPORT = SRC / "native-import.json"
recipe.report = {"status": "RUNNING", "checks": [], "meshes": []}

# (target UE size in cm (x,y,z) or None, single mat_idx or list of slot mat names/indices, enforce bottom-center pivot)
MESHES = {
    "SM_CalicheLift_PaperBag":          ((28.0, 18.0, 22.0),  [0], True),
    "SM_CalicheLift_WasteSack":         ((36.0, 34.0, 38.0),  [0], True),
    "SM_CalicheLift_CheckFuelNote":     ((34.0,  2.0, 26.0),  [0], True),
    "SM_CalicheLift_PrizeWheelStand":   ((110.0, 14.0, 122.0), [0], True),
    "SM_CalicheLift_PrizeWheelPointer": ((8.0,   4.0, 12.0),  [0], True),
    "SM_CalicheLift_TradeToken":        ((7.5,   7.5,  1.4),  [0], True),
    "SM_CalicheLift_CeilingTBars":      (None, [1], False),
    "SM_CalicheLift_ShopPlinth":        (None, [1], False),
    "SM_CalicheLift_CeilingVents":      (None, [1], False),
    "SM_CalicheLift_WallJunctionBox":   (None, [1], False),
    "SM_CalicheLift_JarPickledEggs":    ((20.0,  20.0, 32.0), [2, "jar_glass"], True),
    "SM_CalicheLift_JarMeatSticks":     ((20.0,  20.0, 32.0), [2, "jar_glass"], True),
    "SM_CalicheLift_JarGumballs":       ((20.0,  20.0, 32.0), [2, "jar_glass"], True),
    "SM_CalicheLift_SodaCrateStack":    ((48.0,  48.0, 86.0), [2], True),
    "SM_CalicheLift_WallCalendar86":    (None, [2], False),
    "SM_CalicheLift_DeskRadio":         (None, [3, 4], True),
    "SM_CalicheLift_UvNoteQuad":        (None, ["uv_note_decal"], False),
}


def build_jar_glass_material(dest_mat_dir):
    """Create crisp translucent Fresnel-boosted glass material for counter jars."""
    name = "M_CalicheLift_JarGlass"
    asset_path = dest_mat_dir + "/" + name
    E = unreal.EditorAssetLibrary
    T = unreal.AssetToolsHelpers.get_asset_tools()
    M = unreal.MaterialEditingLibrary
    mat = E.load_asset(asset_path) if E.does_asset_exist(asset_path) else T.create_asset(name, dest_mat_dir, unreal.Material, unreal.MaterialFactoryNew())
    for previous in list(M.get_material_expressions(mat)):
        M.delete_material_expression(mat, previous)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    mat.set_editor_property("two_sided", False)
    col = recipe.expression(mat, unreal.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=unreal.LinearColor(0.86, 0.92, 0.88, 1.0))
    M.connect_material_property(col, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = recipe.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name="Roughness", default_value=0.06)
    M.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    spec = recipe.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name="Specular", default_value=0.95)
    M.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    met = recipe.expression(mat, unreal.MaterialExpressionConstant, r=0.0)
    M.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    fresnel = recipe.expression(mat, unreal.MaterialExpressionFresnel, exponent=3.2, base_reflect_fraction=0.04)
    min_op = recipe.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name="BaseOpacity", default_value=0.14)
    max_op = recipe.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name="RimOpacity", default_value=0.48)
    lerp = recipe.expression(mat, unreal.MaterialExpressionLinearInterpolate)
    M.connect_material_expressions(min_op, "", lerp, "A")
    M.connect_material_expressions(max_op, "", lerp, "B")
    M.connect_material_expressions(fresnel, "", lerp, "Alpha")
    M.connect_material_property(lerp, "", unreal.MaterialProperty.MP_OPACITY)
    M.recompile_material(mat)
    E.save_loaded_asset(mat)
    recipe.check(name + " created", isinstance(mat, unreal.MaterialInterface))
    return mat


def build_uv_note_decal_material(dest_mat_dir, src_dir):
    """Create transparent Unlit Emissive UV phosphor decal material driven by NoteTex + Reveal (0..1)."""
    E = unreal.EditorAssetLibrary
    T = unreal.AssetToolsHelpers.get_asset_tools()
    M = unreal.MaterialEditingLibrary
    default_tex = None
    for idx in range(3):
        src_png = src_dir / f"T_CalicheUvNote_{idx}.png"
        recipe.check(f"UV note PNG {idx} exists", src_png.is_file(), str(src_png))
        task = unreal.AssetImportTask()
        task.filename = str(src_png)
        task.destination_path = dest_mat_dir + "/Textures"
        task.destination_name = f"T_CalicheUvNote_{idx}"
        task.replace_existing = True
        task.automated = True
        task.save = True
        T.import_asset_tasks([task])
        tex = E.load_asset(task.destination_path + "/" + task.destination_name)
        recipe.check(f"UV note texture {idx} imported", isinstance(tex, unreal.Texture2D))
        tex.set_editor_property("srgb", True)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        E.save_loaded_asset(tex)
        if idx == 0:
            default_tex = tex

    name = "M_CalicheLift_UvNoteDecal"
    asset_path = dest_mat_dir + "/" + name
    mat = E.load_asset(asset_path) if E.does_asset_exist(asset_path) else T.create_asset(name, dest_mat_dir, unreal.Material, unreal.MaterialFactoryNew())
    for previous in list(M.get_material_expressions(mat)):
        M.delete_material_expression(mat, previous)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    tex_param = recipe.expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, parameter_name="NoteTex", texture=default_tex,
                                  sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    reveal = recipe.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name="Reveal", default_value=0.0)
    glow = recipe.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name="GlowStrength", default_value=3.2)
    op_mul = recipe.expression(mat, unreal.MaterialExpressionMultiply)
    M.connect_material_expressions(tex_param, "A", op_mul, "A")
    M.connect_material_expressions(reveal, "", op_mul, "B")
    M.connect_material_property(op_mul, "", unreal.MaterialProperty.MP_OPACITY)
    em_gain = recipe.expression(mat, unreal.MaterialExpressionMultiply)
    M.connect_material_expressions(reveal, "", em_gain, "A")
    M.connect_material_expressions(glow, "", em_gain, "B")
    em_mul = recipe.expression(mat, unreal.MaterialExpressionMultiply)
    M.connect_material_expressions(tex_param, "RGB", em_mul, "A")
    M.connect_material_expressions(em_gain, "", em_mul, "B")
    M.connect_material_property(em_mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    M.recompile_material(mat)
    E.save_loaded_asset(mat)
    recipe.check(name + " created", isinstance(mat, unreal.MaterialInterface))
    return mat


mats = [recipe.material(row, DEST + "/Materials", SRC) for row in ROWS]
special_mats = {
    "jar_glass": build_jar_glass_material(DEST + "/Materials"),
    "uv_note_decal": build_uv_note_decal_material(DEST + "/Materials", SRC),
}
for name, (size, slot_spec, check_bottom_center) in MESHES.items():
    fbx_path = SRC / (name + ".fbx")
    mesh = recipe.import_mesh(fbx_path, DEST)
    num_slots = len(mesh.get_editor_property("static_materials"))
    recipe.check(f"{name} material slot count ({num_slots} == {len(slot_spec)})", num_slots == len(slot_spec))
    for slot_i, ref in enumerate(slot_spec):
        mat_obj = special_mats[ref] if isinstance(ref, str) else mats[ref]
        mesh.set_material(slot_i, mat_obj)
    box = mesh.get_bounding_box()
    got = (box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z)
    if size is not None:
        recipe.check(name + " size cm", all(abs(a - b) < 0.25 for a, b in zip(got, size)), got)
    if check_bottom_center:
        recipe.check(
            name + " bottom-center pivot",
            abs(box.min.z) < 0.05 and abs(box.min.x + box.max.x) < 0.10 and abs(box.min.y + box.max.y) < 0.10,
            [box.min.x, box.min.y, box.min.z],
        )
    lod_path = SRC / (name + "_LOD1.fbx")
    if lod_path.is_file():
        recipe.import_lod_same_frame(mesh, 1, lod_path, DEST)
        recipe.check_lod_frames(mesh, name, tolerance=4.0)
    settings = mesh.get_editor_property("nanite_settings")
    settings.enabled = False
    mesh.set_editor_property("nanite_settings", settings)
    recipe.check(name + " saved", unreal.EditorAssetLibrary.save_loaded_asset(mesh))
    recipe.report["meshes"].append({"name": name, "size_cm": [round(x, 3) for x in got], "lods": mesh.get_num_lods()})

recipe.report["status"] = "PASS"
recipe.flush()
