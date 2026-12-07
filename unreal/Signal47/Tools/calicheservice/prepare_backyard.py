"""Prepare the existing station mesh for the back rooms and working checkout."""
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

def move_roadside_sign():
    # The sign's shell and pole are baked into Station. The neon faces and
    # lamps are placed together by town.json, which supplies the same offset.
    config = Path(__file__).resolve().parents[2] / 'Config/Props/town.json'
    sign = next(prop for prop in json.loads(config.read_text())['props'] if prop['id'] == 'gasSignFaces')
    offset = sign['at'][0] - round(pivot[0], 4)
    low = local(7982.95, 4.10, 2042.31)
    high = local(7986.65, 11.80, 2041.69)
    mesh = bmesh.new()
    mesh.from_mesh(obj.data)
    faces = [face for face in mesh.faces if all(
        all(low[i] <= vertex.co[i] <= high[i] for i in range(3)) for vertex in face.verts)]
    assert faces, 'Original sign geometry missing'
    vertices = {vertex for face in faces for vertex in face.verts}
    # A partially selected bezel would stretch from the new position to the old one.
    assert {face for vertex in vertices for face in vertex.link_faces} == set(faces)
    assert min(vertex.co.z for vertex in vertices) < local(7984.80, 4.20, 2042.0).z
    assert max(vertex.co.z for vertex in vertices) > local(7984.80, 11.70, 2042.0).z
    shift = local(7984.80+offset, 4.209, 2042.0) - local(7984.80, 4.209, 2042.0)
    bmesh.ops.translate(mesh, vec=shift, verts=list(vertices))
    mesh.to_mesh(obj.data)
    mesh.free()
    print(f'Moved {len(faces)} roadside sign faces {offset:.2f} m towards the road', flush=True)

def remove_volume(west, east, south, north, bottom, top, materials=None):
    corners=(local(west,bottom,north),local(east,top,south))
    lo,hi=corners
    assert all(lo[i]<hi[i] for i in range(3))
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    def eligible(face):
        return materials is None or obj.data.materials[face.material_index].name.split('.')[0] in materials

    def intersects(face):
        return all(max(v.co[i] for v in face.verts)>=lo[i]-.001
                   and min(v.co[i] for v in face.verts)<=hi[i]+.001 for i in range(3))
    for i in range(3):
        normal=Vector((0,0,0))
        normal[i]=1
        for coord in (lo[i],hi[i]):
            plane=Vector((0,0,0))
            plane[i]=coord
            faces=[face for face in bm.faces if eligible(face) and intersects(face)]
            geometry=set(faces)
            for face in faces:
                geometry.update(face.verts)
                geometry.update(face.edges)
            bmesh.ops.bisect_plane(bm,geom=list(geometry),dist=.00001,plane_co=plane,plane_no=normal)
    inside=[face for face in bm.faces
            if eligible(face) and all(lo[i]-.00001<=face.calc_center_median()[i]<=hi[i]+.00001 for i in range(3))]
    assert inside,(south,north)
    bmesh.ops.delete(bm,geom=inside,context='FACES')
    bmesh.ops.triangulate(bm,faces=[face for face in bm.faces if len(face.verts)>4])
    bm.to_mesh(obj.data)
    bm.free()
    print(f"Removed {len(inside)} faces from {south:.3f}–{north:.3f}",flush=True)

def cut(west,east,south,north,floor,height):
    remove_volume(west,east,south,north,floor-.008,floor+height)
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    tree=BVHTree.FromBMesh(bm)
    try:
        for z in (south+.07,(south+north)*.5,north-.07):
            for dy in (.13,.6,1.4,1.97):
                a,b=local(west-.01,floor+dy,z),local(east+.01,floor+dy,z)
                hit=tree.ray_cast(a,(b-a).normalized(),(b-a).length)
                assert hit[0] is None,(z,dy,hit)
    finally:
        bm.free()

move_roadside_sign()

# Recess the former west-wall shop rack from the door, including the cut-off
# products and placard. Keep the structural wall outside the original portal cut.
remove_volume(7973.197,7973.91,2074.90,2076.72,5.435,8.31,{
    'M_ShelfCream','M_Channel','M_Pegboard','M_Goods','M_PackWhite','M_PackGold',
    'M_BagOrange','M_CanTop','M_Cardboard','M_PackRed','M_PackGreen','M_Paper',
})
cut(7972.84,7973.40,2066.98,2067.98,5.446,2.18)
cut(7972.84,7973.72,2075.135,2076.485,5.446,2.18)
cut(7972.84,7973.72,2083.855,2085.105,6.158,2.18)

# The working belt occupies the counter return. Keep its countertop and clear
# the baked jar, bell, lighter display and ticket spike from the working area.
remove_volume(7979.59,7980.90,2069.82,2070.45,6.394,6.74,{
    'M_BagBrown','M_BagYellow','M_Chrome','M_GlassClear','M_Goods',
    'M_PackGold','M_PaintRed','M_Paper','M_SteelDark',
})

# Clear the former decorative phone and the original third gondola's east
# endcap stock. Its decks, back panel and edge channels stay in the mesh.
remove_volume(7982.35,7982.68,2073.745,2074.006,6.184,6.355,{'M_Black','M_Chrome'})
remove_volume(7977.439,7977.79,2072.499,2073.401,5.564,6.48,{'M_Goods','M_CanTop'})
# The flat advert on the end panel and the holder for the little oil card.
remove_volume(7977.439,7977.447,2072.52,2073.38,6.542,6.789,{'M_Goods','M_Paper'})
remove_volume(7977.69,7977.75,2072.79,2073.11,6.81,7.14,{'M_Goods','M_Paper'})
remove_volume(7977.689,7977.711,2072.849,2073.051,6.794,6.847,{'M_ShelfCream'})

# Check the approach volume beyond the hinge for old shelf fronts and the
# entire former placard, including its unprinted backing.
with_clear_faces=bmesh.new()
with_clear_faces.from_mesh(obj.data)
tree=BVHTree.FromBMesh(with_clear_faces)
for z in (2074.95,2075.20,2075.65,2076.56):
    for y in (5.70,6.455,7.25,7.51,7.60):
        a,b=local(7973.92,y,z),local(7973.31,y,z)
        assert tree.ray_cast(a,(b-a).normalized(),(b-a).length)[0] is None,(y,z)
with_clear_faces.free()

obj.name='SM_CalicheBackyard'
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
obj.name='SM_CalicheBackyard_NoRegularPump'
bpy.ops.export_scene.fbx(filepath=str(output.with_name(obj.name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',bake_anim=False,
    mesh_smooth_type='FACE',use_tspace=True,path_mode='AUTO',embed_textures=False)
