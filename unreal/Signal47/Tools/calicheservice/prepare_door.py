"""Cut the south shop opening in an independent export of the station's authored mesh."""
from pathlib import Path
import sys
import json

import bpy
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree

source, output = (Path(arg).resolve() for arg in sys.argv[sys.argv.index('--') + 1:])
assert source.is_file() and output.suffix == '.fbx'
bpy.ops.wm.open_mainfile(filepath=str(source))
obj = bpy.data.objects['Station']
pivot = json.loads((source.parent / 'placement.json').read_text())['three_world']
def local(x, height, z):
    return obj.matrix_world.inverted() @ Vector((x-pivot[0], pivot[2]-z, height-pivot[1]))
lo = local(7979.32,5.446-.015,2066.48)
hi = local(7980.82,5.446+2.25,2065.58)
assert all(lo[i] < hi[i] for i in range(3))
bm = bmesh.new()
bm.from_mesh(obj.data)
start_faces = len(bm.faces)

def near(face):
    return all(max(v.co[i] for v in face.verts) >= lo[i]-.001 and min(v.co[i] for v in face.verts) <= hi[i]+.001 for i in range(3))

def samples(mesh, x):
    tree=BVHTree.FromBMesh(mesh)
    for dy in (.08,.60,1.24,1.70,2.05):
        a,b=local(x,5.446+dy,2065.57),local(x,5.446+dy,2066.49)
        hit=tree.ray_cast(a,(b-a).normalized(),(b-a).length)
        yield hit[0] is not None

for x in (7979.55,7980.07,7980.59):
    assert all(samples(bm,x)), 'Expected original wall at '+str(x)

for i in range(3):
    normal=Vector((0,0,0)); normal[i]=1
    for coord in (lo[i],hi[i]):
        point=Vector((0,0,0)); point[i]=coord
        faces=[p for p in bm.faces if near(p)]
        geom=set(faces)
        for face in faces:
            geom.update(face.verts); geom.update(face.edges)
        bmesh.ops.bisect_plane(bm,geom=list(geom),dist=.00001,plane_co=point,plane_no=normal)
inside=[f for f in bm.faces if all(lo[i]-.00001<=f.calc_center_median()[i]<=hi[i]+.00001 for i in range(3))]
assert inside
bmesh.ops.delete(bm,geom=inside,context='FACES')
for x in (7979.37,7979.8,7980.40,7980.77):
    assert not any(samples(bm,x)), 'Remaining polygon across shop opening: '+str(x)
for x in (7979.24,7980.9):
    assert all(samples(bm,x)), 'Door jamb lost: '+str(x)
print('Caliche sale-floor opening: removed',len(inside),'polygons; retained jambs and 1.50 x 2.25 m clear aperture;',start_faces,'original faces',flush=True)
# Triangulate the faces touched by the cut before FBX tangent export.
bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4])
bm.to_mesh(obj.data); bm.free()
obj.name='SM_CalicheSouthDoor'
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True); bpy.context.view_layer.objects.active=obj
bpy.ops.export_scene.fbx(filepath=str(output),use_selection=True,object_types={'MESH'},apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',bake_anim=False,
    mesh_smooth_type='FACE',use_tspace=True,path_mode='AUTO',embed_textures=False)

# A restored Freeform scene may already carry its separate REGULAR pump; keep it separate.
bm=bmesh.new(); bm.from_mesh(obj.data)
p0,p1=local(7989.15,4.48,2053.01),local(7990.35,6.76,2051.79)
pump_faces=[f for f in bm.faces if not obj.data.materials[f.material_index].name.startswith(('M_Concrete','M_CurbYellow')) and
            all(all(p0[i]<=v.co[i]<=p1[i] for i in range(3)) for v in f.verts)]
assert len(pump_faces)>250
bmesh.ops.delete(bm,geom=pump_faces,context='FACES'); bm.to_mesh(obj.data); bm.free()
obj.name='SM_CalicheSouthDoor_NoRegularPump'
bpy.ops.export_scene.fbx(filepath=str(output.with_name(obj.name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',bake_anim=False,
    mesh_smooth_type='FACE',use_tspace=True,path_mode='AUTO',embed_textures=False)
