"""Paint the clerk's shop walls using the station's original UV, wood and normal maps."""
import unreal as ue

graph = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
folder = "/Game/Signal47/FX"
name = "M_CalicheShopWalls"
texture_root = "/Game/Free/Town/gas_station/Textures/m_woodpanel_"

# The four panel faces in the station's own imported mesh space. Other triangles
# sharing this material slot are the cigarette rack, back cabinet and display ends.
shade = """
float alongX = min(abs(Position.x+1014.01),abs(Position.x+54.81));
float alongY = min(abs(Position.y-129.65),abs(Position.y-1286.85));
float wall = min(alongX,alongY) < 0.75 && Position.z >= 150.4 && Position.z <= 461.1 ? 1.0 : 0.0;
float height = smoothstep(270.1,271.0,Position.z);
float3 paint = lerp(float3(0.065,0.116,0.075),float3(0.52,0.53,0.42),height);
float grain = 0.92 + 0.42*dot(Wood.rgb,float3(0.23,0.64,0.13));
return float4(lerp(Wood.rgb, paint*grain,wall),lerp(Roughness,0.83,wall));
"""


def build():
    assets.make_directory(folder)
    path = folder + "/" + name
    material = assets.load_asset(path) if assets.does_asset_exist(path) else None
    if not material:
        material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
            name, folder, ue.Material, ue.MaterialFactoryNew())
    if not material:
        raise RuntimeError(f"Could not create {name}")
    material.set_editor_property("two_sided", True)
    graph.delete_all_material_expressions(material)

    def add(cls, x, y):
        return graph.create_material_expression(material, cls, x, y)

    def wire(src, output, dest, pin):
        if not graph.connect_material_expressions(src, output, dest, pin):
            raise RuntimeError(f"Could not connect {output} to {pin}")

    def output(src, pin, prop):
        if not graph.connect_material_property(src, pin, prop):
            raise RuntimeError(f"Could not connect {prop}")

    def sample(key, sampler_type, y):
        texture = assets.load_asset(texture_root + key)
        if not texture:
            raise RuntimeError(f"Missing the station's {key}")
        node = add(ue.MaterialExpressionTextureSample, -750, y)
        node.set_editor_property("texture", texture)
        node.set_editor_property("sampler_type", sampler_type)
        return node

    wood = sample("basecolor", ue.MaterialSamplerType.SAMPLERTYPE_COLOR, 150)
    packed = sample("metal_roughness", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, 400)
    normal = sample("normal", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL, 630)
    position = add(ue.MaterialExpressionLocalPosition, -750, -100)
    paint = add(ue.MaterialExpressionCustom, -390, 0)
    paint.set_editor_property("description", "Caliche shop panel paint at the existing chair rail")
    paint.set_editor_property("code", shade)
    paint.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT4)
    pins = []
    for label in ("Position", "Wood", "Roughness"):
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", label)
        pins.append(pin)
    paint.set_editor_property("inputs", pins)
    wire(position, "", paint, "Position")
    wire(wood, "RGB", paint, "Wood")
    wire(packed, "G", paint, "Roughness")
    roughness = add(ue.MaterialExpressionComponentMask, -130, 220)
    for ch in "rgb":
        roughness.set_editor_property(ch, False)
    roughness.set_editor_property("a", True)
    wire(paint, "", roughness, "")
    output(paint, "", ue.MaterialProperty.MP_BASE_COLOR)
    output(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)
    output(packed, "B", ue.MaterialProperty.MP_METALLIC)
    output(normal, "RGB", ue.MaterialProperty.MP_NORMAL)
    graph.recompile_material(material)
    if not assets.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {name}")
    ue.log("Caliche shop wall paint saved")


build()
