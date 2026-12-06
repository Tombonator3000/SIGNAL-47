"""Build the Caliche clerk's depth-tested highlight from the project's own material graph."""
import unreal

ASSETS = unreal.EditorAssetLibrary
GRAPH = unreal.MaterialEditingLibrary
FOLDER = "/Game/Signal47/FX"
NAME = "M_CalicheTillFocus"
PATH = f"{FOLDER}/{NAME}"

# Only paint visible pixels of the selected mesh. The cash register in front of
# someone's torso must stay unmarked even though they still write custom depth.
EDGE = """
if (abs(Mark.r - 247.0) > 0.25 || abs(MeshDepth.r - WorldDepth.r) > max(0.18, WorldDepth.r * 0.00025))
    return Picture.rgb;
float2 here = GetDefaultSceneTextureUV(Parameters, PPI_CustomStencil);
float2 pixel = GetSceneTextureBufferSize(PPI_CustomStencil).zw;
static const float2 steps[8] = {float2(1,0),float2(-1,0),float2(0,1),float2(0,-1),
    float2(1,1),float2(1,-1),float2(-1,1),float2(-1,-1)};
float edge = 0.0;
[unroll] for (uint i=0; i<8; ++i)
{
    float2 uv = ClampSceneTextureUV(here + steps[i]*pixel*1.35, PPI_CustomStencil);
    float mark = SceneTextureLookup(uv, PPI_CustomStencil, false).r;
    float depth = SceneTextureLookup(uv, PPI_SceneDepth, false).r;
    float mesh = SceneTextureLookup(uv, PPI_CustomDepth, false).r;
    if (abs(mark-247.0)>0.25 || abs(mesh-depth)>max(0.18,depth*0.00025))
        edge = max(edge, i<4 ? 0.96 : 0.68);
}
return lerp(Picture.rgb, float3(0.99,0.98,0.94), edge);
"""


def build():
    if not ASSETS.does_directory_exist(FOLDER):
        ASSETS.make_directory(FOLDER)
    material = ASSETS.load_asset(PATH) if ASSETS.does_asset_exist(PATH) else None
    if not material:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError(f"Could not create {PATH}")
    GRAPH.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    material.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    material.set_editor_property("blendable_priority", 105)
    textures = [
        ("Picture", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0),
        ("Mark", unreal.SceneTextureId.PPI_CUSTOM_STENCIL),
        ("MeshDepth", unreal.SceneTextureId.PPI_CUSTOM_DEPTH),
        ("WorldDepth", unreal.SceneTextureId.PPI_SCENE_DEPTH),
    ]
    edge = GRAPH.create_material_expression(material, unreal.MaterialExpressionCustom, -240, 0)
    edge.set_editor_property("description", "Caliche visible focus edge")
    edge.set_editor_property("code", EDGE)
    edge.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name, _ in textures:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    edge.set_editor_property("inputs", pins)
    for index, (name, texture) in enumerate(textures):
        sample = GRAPH.create_material_expression(material, unreal.MaterialExpressionSceneTexture, -650, index*130)
        sample.set_editor_property("scene_texture_id", texture)
        if not GRAPH.connect_material_expressions(sample, "Color", edge, name):
            raise RuntimeError(f"Could not connect {name}")
    if not GRAPH.connect_material_property(edge, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Could not connect outline")
    GRAPH.recompile_material(material)
    if not ASSETS.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {PATH}")
    unreal.log(f"Caliche focus material saved: {PATH}")


build()
