"""Put the clerk's live county register on the native 3278's curved glass."""
import unreal as ue

graph = ue.MaterialEditingLibrary
library = ue.EditorAssetLibrary
folder, name = "/Game/Signal47/FX", "M_CalicheTerminalLive"
path = folder + "/" + name
material = library.load_asset(path) if library.does_asset_exist(path) else None
if not material:
    material = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
if not material:
    raise RuntimeError("Could not create county monitor material")
graph.delete_all_material_expressions(material)
material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property("two_sided", True)
def node(cls,x,y): return graph.create_material_expression(material,cls,x,y)
def wire(a,p,b,q):
    if not graph.connect_material_expressions(a,p,b,q): raise RuntimeError(f"Cannot connect {p} to {q}")

# A ray from the viewpoint through each shaded point on the curved display meets the
# same reference plane used by the mouse. This keeps outer keys aligned during the lean.
uv = node(ue.MaterialExpressionCustom,-170,70)
uv.set_editor_property("code","""
float3 n = cross(AxisX, AxisY);
float3 ray = Surface - Eye;
float den = dot(ray,n);
float t = abs(den) > 0.00001 ? dot(Centre-Eye,n)/den : 1.0;
float3 p = Eye + ray*t - Centre;
return saturate(float2(0.5+dot(p,AxisX)/max(Width,1.0),0.5-dot(p,AxisY)/max(Height,1.0)));
""")
uv.set_editor_property("output_type",ue.CustomMaterialOutputType.CMOT_FLOAT2)
pins=[]
for label in ["Surface","Eye","Centre","AxisX","Width","AxisY","Height"]:
    pin=ue.CustomInput(); pin.set_editor_property("input_name",label); pins.append(pin)
uv.set_editor_property("inputs",pins)
wire(node(ue.MaterialExpressionWorldPosition,-830,-245),"",uv,"Surface")
wire(node(ue.MaterialExpressionCameraPositionWS,-830,-90),"",uv,"Eye")
for idx,(param,axis,length) in enumerate([("Centre","Centre",None),("Across","AxisX","Width"),("Up","AxisY","Height")]):
    source=node(ue.MaterialExpressionVectorParameter,-830,50+idx*165)
    source.set_editor_property("parameter_name",param)
    wire(source,"",uv,axis)
    if length: wire(source,"A",uv,length)
sample=node(ue.MaterialExpressionTextureSampleParameter2D,80,65)
sample.set_editor_property("parameter_name","Picture")
sample.set_editor_property("texture",library.load_asset("/Engine/EngineResources/DefaultTexture"))
wire(uv,"",sample,"UVs")
if not graph.connect_material_property(sample,"RGB",ue.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError("Cannot connect the display picture")
graph.recompile_material(material)
if not library.save_loaded_asset(material):raise RuntimeError("Failed to save display")
