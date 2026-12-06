"""Build the lit, object-space print shared by physical groceries in the Caliche bonus."""
from pathlib import Path
import os
import subprocess
import unreal as ue

project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
folder="/Game/Signal47/FX"
texture_name="T_CalicheShopPackages"
material_name="M_CalicheShopPackages"
art=project/"Saved"/"CalicheRetail"/(texture_name+".png")
# Use the same system Pillow and project fonts as the art proof, outside the editor's embedded Python.
art_env={k:v for k,v in os.environ.items() if k not in ("PYTHONHOME","PYTHONPATH")}
subprocess.run([os.environ.get("S47_ART_PYTHON","python3"),str(project/"Tools"/"fx"/"paint_packages.py"),str(project/"Content"/"Fonts"),str(art)],env=art_env,check=True)
lib=ue.EditorAssetLibrary
asset_tools=ue.AssetToolsHelpers.get_asset_tools()
task=ue.AssetImportTask()
task.filename=str(art); task.destination_path=folder; task.destination_name=texture_name
atlas_path=folder+"/"+texture_name
task.automated=True; task.replace_existing=lib.does_asset_exist(atlas_path); task.save=True
asset_tools.import_asset_tasks([task])
if not lib.does_asset_exist(atlas_path):raise RuntimeError("Could not import the package print")
atlas=lib.load_asset(atlas_path)
if not isinstance(atlas,ue.Texture2D):raise RuntimeError("Imported package artwork is not a Texture2D")
path=folder+"/"+material_name
mat=lib.load_asset(path) if lib.does_asset_exist(path) else asset_tools.create_asset(material_name,folder,ue.Material,ue.MaterialFactoryNew())
if not isinstance(mat,ue.Material):raise RuntimeError("Could not create or open the Caliche goods material")
graph=ue.MaterialEditingLibrary
graph.delete_all_material_expressions(mat)
def node(kind,x,y):
    return graph.create_material_expression(mat,kind,x,y)
def wire(a,out,b,pin):
    if not graph.connect_material_expressions(a,out,b,pin):raise RuntimeError("Could not connect "+pin)
def output(a,out,pin):
    if not graph.connect_material_property(a,out,pin):raise RuntimeError("Could not connect "+str(pin))
uv=node(ue.MaterialExpressionCustom,-280,0)
uv.set_editor_property("output_type",ue.CustomMaterialOutputType.CMOT_FLOAT2)
inputs=[]
for name in ("Local","BoundsMin","BoundsSpan","StockLine"):
    pin=ue.CustomInput();pin.set_editor_property("input_name",name);inputs.append(pin)
uv.set_editor_property("inputs",inputs)
uv.set_editor_property("code","""
float3 p = saturate((Local - BoundsMin) / max(BoundsSpan, 0.001));
float3 n = abs(cross(ddx(p), ddy(p)));
int sku = clamp((int)round(StockLine),1,11);
float2 tile = float2(sku % 4, sku / 4);
float2 f;
bool can = sku == 5 || sku == 6;
bool flat = sku == 3 || sku == 4 || sku == 7 || sku == 8 || sku == 9 || sku == 11;
if (can && (p.z < 0.035 || p.z > 0.965 || n.z > 2.0 * max(n.x,n.y))) {
    tile = float2(1,3); f = p.xy;
} else if (can) {
    f = float2(frac(0.5 + atan2(p.x-0.5, p.y-0.5)/3.14159265), 1-p.z);
} else if (n.z >= max(n.y,n.x)) {
    f = p.xy; // Top faces are read from the clerk's side of the till.
    if (!flat || p.z < 0.5) tile = float2(0,3);
} else if ((sku == 3 || sku == 8) && n.z < max(n.y,n.x)) {
    tile = float2(2,3); f = float2(n.y >= n.x ? p.x : p.y, 1-p.z);
} else {
    f = float2(n.y >= n.x ? (p.y > 0.5 ? p.x : 1-p.x) : (p.x > 0.5 ? 1-p.y : p.y), 1-p.z);
}
// A narrow gutter keeps neighbouring wrappers off the edge of a small carton.
return (tile + lerp(0.009, 0.991, saturate(f))) / 4.0;
""")
wire(node(ue.MaterialExpressionLocalPosition,-850,-260),"",uv,"Local")
for i,(name,default) in enumerate([("BoundsMin",ue.LinearColor(0,0,0,0)),("BoundsSpan",ue.LinearColor(1,1,1,0))]):
    size=node(ue.MaterialExpressionVectorParameter,-850,-80+145*i)
    size.set_editor_property("parameter_name",name);size.set_editor_property("default_value",default)
    wire(size,"",uv,name)
sku=node(ue.MaterialExpressionScalarParameter,-850,230);sku.set_editor_property("parameter_name","StockLine");sku.set_editor_property("default_value",2.)
wire(sku,"",uv,"StockLine")
sample=node(ue.MaterialExpressionTextureSample,12,-45);sample.set_editor_property("texture",atlas)
wire(uv,"",sample,"UVs");output(sample,"RGB",ue.MaterialProperty.MP_BASE_COLOR)
rough=node(ue.MaterialExpressionConstant,24,172);rough.set_editor_property("r",.68);output(rough,"",ue.MaterialProperty.MP_ROUGHNESS)
graph.recompile_material(mat)
if not lib.save_loaded_asset(mat):raise RuntimeError("Failed to save the package print")
