"""Make the monochrome video input used by the shop's three-position CCTV switch."""
import unreal as ue

name = "M_CalicheWatchPicture"
folder = "/Game/Signal47/FX"
library = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
material = library.load_asset(folder + "/" + name) if library.does_asset_exist(folder + "/" + name) else None
if not material:
    material = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
material.set_editor_property("material_domain", ue.MaterialDomain.MD_UI)
graph.delete_all_material_expressions(material)
feed = graph.create_material_expression(material, ue.MaterialExpressionTextureSampleParameter2D, -480, 0)
feed.set_editor_property("parameter_name", "Video")
feed.set_editor_property("texture", library.load_asset("/Engine/EngineResources/DefaultTexture"))
mono = graph.create_material_expression(material, ue.MaterialExpressionDesaturation, -260, 0)
if not graph.connect_material_expressions(feed, "RGB", mono, ""):
    raise RuntimeError("No camera signal connected")
gain = graph.create_material_expression(material, ue.MaterialExpressionMultiply, -90, 0)
gain.set_editor_property("const_b", 0.65)
if not graph.connect_material_expressions(mono, "", gain, "A") or not graph.connect_material_property(gain, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError("No picture output connected")
graph.recompile_material(material)
if not library.save_loaded_asset(material):
    raise RuntimeError("Could not save the CCTV screen material")
