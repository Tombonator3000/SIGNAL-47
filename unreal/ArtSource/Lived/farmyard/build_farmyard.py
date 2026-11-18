"""The Alderete farm's working dressing (FARM-AIR-20261106-13): builds every prop of yard_props.py, exports one FBX each and writes
the contract and material rows that import_lived.py reads (set `farmyard`, /Game/Lived/Farmyard).
  blender -b --python build_farmyard.py -- [sheet]
Out: $S47_YARD_ROOT (default ~/scratch-bm/farm-real-20261118, outside Git): Export/*.fbx, Preview/*.png with `sheet`, and the two
json files, which are also written next to the other Lived contracts. Textures come from yard_tex.py, run before this."""
import bpy,json,math,os,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE),str(HERE.parent)]
import geo as G
import yard_props as Y
Y.G=G.Geo
ROOT=Path(os.environ.get('S47_YARD_ROOT',str(Path.home()/'scratch-bm/farm-real-20261118')));EXPORT=ROOT/'Export';TEX=ROOT/'textures'
SHEET='sheet' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
T='textures/'
def tex(name,bc,rough=None,normal=None,tint=(1,1,1),r=.8,m=0.,spec=.3,ns=.7,two=False):
    t={'base_color':T+bc}
    if rough:t['roughness']=T+rough
    if normal:t['normal']=T+normal
    return {'name':name,'textures':t,'texture_tint_linear':list(tint),'roughness':r,'metallic':m,'specular':spec,'base_color_linear':[1,1,1,1],'normal_strength':ns,'normal_convention':'DirectX','two_sided':two}
def flat(name,col,r=.7,m=0.,spec=.35,two=False):return {'name':name,'base_color_linear':list(col)+[1],'roughness':r,'metallic':m,'specular':spec,'two_sided':two}
WP=('T_Yard_WornPaint_BC.png','T_Yard_WornPaint_R.png')
ROWS=[{'name':n,'reuse':'/Game/FarmBuildings/Materials/'+n} for n in(Y.WOOD,Y.BOARD,Y.TIN,Y.STEEL,Y.CONC,Y.GLASS)]+[
 {'name':'M_House_Rug','reuse':'/Game/Lived/Farm/Materials/M_House_Rug'},
 tex(Y.HAY,'T_Yard_Hay_BC.png','T_Yard_Hay_R.png','T_Yard_Hay_N.png',r=.9,spec=.2),
 tex(Y.RED,*WP,tint=(.42,.07,.05)),tex(Y.GREEN,*WP,tint=(.10,.26,.13)),tex(Y.WHITE,*WP,tint=(.78,.77,.72)),tex(Y.YELLOW,*WP,tint=(.62,.44,.08)),tex(Y.BLUE,*WP,tint=(.12,.22,.36)),
 tex(Y.RUST,'T_Yard_Rust_BC.png','T_Yard_Rust_R.png',m=.35),tex(Y.PRINT,'T_Yard_Print_BC.png',r=.75,spec=.25,two=True),tex(Y.BURLAP,'T_Yard_Burlap_BC.png',r=.95,spec=.15),
 flat(Y.RUBBER,(.018,.018,.017),.86),flat(Y.LEATHER,(.13,.065,.032),.58),flat(Y.CLOTH,(.56,.54,.48),.92,two=True),flat(Y.TWINE,(.55,.3,.08),.9),
 flat(Y.WIRE,(.11,.085,.07),.62,.6),flat(Y.BLACK,(.016,.015,.014),.7),flat(Y.SALT,(.72,.7,.66),.6),flat(Y.MINERAL,(.3,.1,.07),.85),flat(Y.GALV,(.42,.44,.45),.45,.8),
 flat(Y.TARP,(.3,.26,.18),.85,two=True),flat(Y.BLANKET,(.3,.07,.06),.95,two=True),flat(Y.ROPE,(.42,.34,.2),.9),flat(Y.ENAMEL,(.74,.71,.6),.3)]
PROXY={'M_House_Rug':(.3,.16,.12),Y.WOOD:(.2,.13,.08),Y.BOARD:(.3,.26,.22),Y.TIN:(.4,.38,.36),Y.STEEL:(.25,.25,.26),Y.CONC:(.45,.44,.42),Y.GLASS:(.1,.14,.16)}
def blender_material(row):
    m=bpy.data.materials.new(row['name']);m.use_nodes=True;m.use_backface_culling=not row.get('two_sided',False)
    b=m.node_tree.nodes.get('Principled BSDF')
    col=PROXY.get(row['name']) or row.get('texture_tint_linear') or row['base_color_linear'][:3]
    m.diffuse_color=(*col[:3],1);b.inputs['Base Color'].default_value=(*col[:3],1);b.inputs['Roughness'].default_value=row.get('roughness',.7)
    if row.get('textures'):
        n=m.node_tree.nodes.new('ShaderNodeTexImage');n.image=bpy.data.images.load(str(ROOT/row['textures']['base_color']))
        mix=m.node_tree.nodes.new('ShaderNodeMix');mix.data_type='RGBA';mix.blend_type='MULTIPLY';mix.inputs[0].default_value=1
        m.node_tree.links.new(n.outputs['Color'],mix.inputs[6]);mix.inputs[7].default_value=(*row['texture_tint_linear'],1)
        m.node_tree.links.new(mix.outputs[2],b.inputs['Base Color']);m.node_tree.nodes.active=n
for row in ROWS:blender_material(row)
def bounds(o):
    vs=[v.co for v in o.data.vertices];return [[min(v[k] for v in vs) for k in range(3)],[max(v[k] for v in vs) for k in range(3)]]
meshes={};objs=[];used=set()
EXPORT.mkdir(parents=True,exist_ok=True)
for short,fn in Y.PROPS.items():
    name='SM_Yard_'+short
    ob,_=G.build(fn(),name,uvscale=Y.UVSCALE)
    tris=G.export_fbx(ob,EXPORT/(name+'.fbx'))
    mats=[m.name for m in ob.data.materials];used|=set(mats)
    meshes[name]={'triangles':tris,'materials':mats,'bounds_local_m':bounds(ob)}
    if short in Y.COVER:meshes[name]['collision']='complex'
    objs.append(ob)
rows=[r for r in ROWS if r['name'] in used]
for d in(ROOT,HERE.parent):
    (d/'lived-farmyard-materials.json').write_text(json.dumps(rows,indent=1))
    (d/'lived-farmyard-contract.json').write_text(json.dumps({'export_dir':'Export','lods':True,'meshes':meshes},indent=1))
if SHEET:
    # A plain look at every prop from two sides, back faces culled so a face turned the wrong way shows as a hole.
    sc=bpy.context.scene;sc.render.engine='BLENDER_WORKBENCH';sh=sc.display.shading;sh.light='STUDIO';sh.color_type='TEXTURE';sh.show_backface_culling=True;sh.show_shadows=True;sh.show_cavity=True
    sc.render.resolution_x,sc.render.resolution_y=1500,1000;sc.render.film_transparent=False
    sc.world=bpy.data.worlds.new('w');sc.world.color=(.55,.56,.58)
    cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam'));sc.collection.objects.link(cam);sc.camera=cam;cam.data.type='ORTHO'
    (ROOT/'Preview').mkdir(exist_ok=True)
    for ob in objs:ob.hide_render=True
    from mathutils import Vector
    for ob in objs:
        ob.hide_render=False;lo,hi=bounds(ob);c=Vector([(a+b)/2 for a,b in zip(lo,hi)]);size=max(hi[k]-lo[k] for k in range(3))
        for tag,az in(('a',math.radians(35)),('b',math.radians(215))):
            d=Vector((math.sin(az)*math.cos(.45),-math.cos(az)*math.cos(.45),math.sin(.45)))
            cam.location=c+d*(size*3+5);cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler();cam.data.ortho_scale=size*1.35+.3;cam.data.clip_end=500
            sc.render.filepath=str(ROOT/'Preview'/f'{ob.name}_{tag}.png');bpy.ops.render.render(write_still=True)
        ob.hide_render=True
if 'qa' in sys.argv:
    # The barn's and the machine shed's own FBX (outside Git) with their sets and the tractor laid in, seen from inside and from above
    # under the roof: are things on the floor, against the walls, clear of the aisle. Skipped when the buildings' FBX are not there.
    FB=Path(os.environ.get('S47_FARM_SOURCE',str(Path.home()/'Documents/ChatGPT/Signal 47/modeller/farmbuildings-2026-11-07')))/'fbx'
    if (FB/'SM_FarmBarn.fbx').is_file():
        from mathutils import Vector
        sc=bpy.context.scene;sc.render.engine='BLENDER_WORKBENCH';sh=sc.display.shading;sh.light='STUDIO';sh.color_type='TEXTURE';sh.show_backface_culling=True;sh.show_cavity=True
        sc.render.resolution_x,sc.render.resolution_y=1500,1000
        if not sc.world:sc.world=bpy.data.worlds.new('w')
        sc.world.color=(.55,.56,.58)
        cam=bpy.data.objects.get('cam') or bpy.data.objects.new('cam',bpy.data.cameras.new('cam'))
        if cam.name not in sc.collection.objects:sc.collection.objects.link(cam)
        sc.camera=cam;(ROOT/'Preview').mkdir(exist_ok=True)
        by={o.name:o for o in objs}
        for o in objs:o.hide_render=True
        def load(name):
            before=set(bpy.data.objects);bpy.ops.import_scene.fbx(filepath=str(FB/(name+'.fbx')));new=[o for o in bpy.data.objects if o not in before]
            for o in new:o.hide_render=True
            return new
        def shot(tag,eye,at=None,ortho=0.,clip=.05):
            cam.data.type='ORTHO' if ortho else 'PERSP';cam.data.lens=18;cam.data.ortho_scale=ortho or 1;cam.data.clip_start=clip;cam.data.clip_end=200
            cam.location=eye;d=(Vector(at)-Vector(eye)) if at else Vector((0,0,-1))
            cam.rotation_euler=d.to_track_quat('-Z','Y').to_euler();sc.render.filepath=str(ROOT/'Preview'/f'qa_{tag}.png');bpy.ops.render.render(write_still=True)
        barn=load('SM_FarmBarn');show=barn+[by['SM_Yard_BarnDressing']]
        for o in show:o.hide_render=False
        shot('barn_door',(1.8,-9.5,1.7),(1.5,0,1.5));shot('barn_aisle_north',(1.8,-4.6,1.7),(0,4,1.8));shot('barn_west_bay',(3.6,-2.,1.7),(-3.2,2.5,1.0));shot('barn_tack',(2.2,1.,1.7),(7.2,3.6,1.1))
        shot('barn_bench',(1.,-1.5,1.7),(-3.2,-5.3,1.0));shot('barn_top',(0,0,3.85),None,17.5);shot('barn_loft',(1.8,-.6,4.3),(2.5,4.5,3.0))
        for o in show:o.hide_render=True
        shed=load('SM_FarmShedA');trac=by['SM_Yard_Tractor'];trac.location=(-3.08,-.1,.05);trac.rotation_euler=(0,0,math.radians(270));show=shed+[by['SM_Yard_ShedDressing'],trac]
        for o in show:o.hide_render=False
        shot('shed_front',(0,-9,1.7),(0,1,1.2));shot('shed_bench',(.2,-1.6,1.7),(3.,2.6,1.1));shot('shed_top',(0,0,2.3),None,10.5)
        for o in show:o.hide_render=True
        trac.location=(0,0,0);trac.rotation_euler=(0,0,0)
print('DONE',len(meshes),'meshes',sum(v['triangles'] for v in meshes.values()),'tris',sorted(used))
