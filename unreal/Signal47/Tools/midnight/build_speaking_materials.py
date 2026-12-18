"""Give each Caliche shopper's existing face a lower-lip deformation while the shopper speaks."""
import unreal

E=unreal.EditorAssetLibrary
M=unreal.MaterialEditingLibrary
P=unreal.MaterialProperty
BASE='/Game/Licensed/TripoNPC/Rigged/Materials'
DEST='/Game/CalicheStreet/NightShift'
# Closed lip seam, cm, in each rig's own pre-skinned coordinates. Fourth component is half mouth width.
MOUTHS={
    'attendant':(-1.89,9.65,157.21,2.70), 'deputy':(-.27,15.42,163.31,2.88),
    'earl':(-.99,10.66,155.67,2.70), 'nora':(-.63,12.18,148.41,2.70),
    'patron':(-.63,14.42,160.75,3.06), 'radio_woman':(-.63,11.97,146.55,2.70),
    'souvenir_man':(-.63,11.30,158.57,3.24), 'waitress':(.09,12.25,148.01,2.52)}
DARKEN='''
float lateral = (P.x-C.x) / C.w;
float face = saturate(1-abs(P.y-C.y)/3.1);
float h = .15 + .47*A;
float2 oval = float2(lateral, (P.z-C.z + .20*A) / h);
float opening = (1 - smoothstep(.70, 1.04, length(oval))) * A * face;
return lerp(Albedo, float3(.031,.009,.012)+.04*Albedo, opening*.88);
'''
MOVE='''
float lateral = abs(P.x-C.x) / (1.45*C.w);
float front = saturate(1-abs(P.y-C.y)/4);
float below = C.z-P.z;
float weight = (1-smoothstep(.35,1,lateral))*smoothstep(-.06,.6,below)*(1-smoothstep(1.7,4.3,below))*front;
return float3(0,0,-.92 * A * weight);
'''

def node(mat,typ,x,y):
    return M.create_material_expression(mat,typ,x,y)

def custom(mat,code,pins,y):
    exp=node(mat,unreal.MaterialExpressionCustom,-420,y)
    exp.set_editor_property('code',code)
    exp.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs=[]
    for name in pins:
        ent=unreal.CustomInput();ent.set_editor_property('input_name',name);inputs.append(ent)
    exp.set_editor_property('inputs',inputs)
    for name,(src,pin) in pins.items():
        assert M.connect_material_expressions(src,pin,exp,name),name
    return exp

for role,center in MOUTHS.items():
    orig=E.load_asset(f'{BASE}/M_Tripo_{role}_Rigged')
    assert isinstance(orig,unreal.Material),role
    path=f'{DEST}/M_CalicheSpeaking_{role}'
    # The material is ours. Do not alter the shared Tripo material or rig.
    if E.does_asset_exist(path):
        mat=E.load_asset(path)
        assert M.get_material_property_input_node(mat,P.MP_WORLD_POSITION_OFFSET),path
        continue
    mat=E.duplicate_asset(orig.get_path_name(),path)
    assert mat,role
    albedo=M.get_material_property_input_node(mat,P.MP_BASE_COLOR)
    albedo_pin=M.get_material_property_input_node_output_name(mat,P.MP_BASE_COLOR)
    assert albedo and M.get_material_property_input_node(mat,P.MP_WORLD_POSITION_OFFSET) is None,role
    source=node(mat,unreal.MaterialExpressionPreSkinnedPosition,-1200,675)
    interp=node(mat,unreal.MaterialExpressionVertexInterpolator,-900,525)
    assert M.connect_material_expressions(source,'',interp,'VS')
    c=node(mat,unreal.MaterialExpressionConstant4Vector,-1200,800)
    c.set_editor_property('constant',unreal.LinearColor(*center))
    a=node(mat,unreal.MaterialExpressionScalarParameter,-1200,940)
    a.set_editor_property('parameter_name','ClerkSpeechOpen');a.set_editor_property('default_value',0.)
    base=custom(mat,DARKEN,{'Albedo':(albedo,albedo_pin),'C':(c,'RGBA'),'P':(interp,''),'A':(a,'')},620)
    offset=custom(mat,MOVE,{'C':(c,'RGBA'),'P':(source,''),'A':(a,'')},870)
    assert M.connect_material_property(base,'',P.MP_BASE_COLOR)
    assert M.connect_material_property(offset,'',P.MP_WORLD_POSITION_OFFSET)
    M.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    M.recompile_material(mat); assert E.save_loaded_asset(mat,False),path
    unreal.log('Caliche speaking face ready '+role)
