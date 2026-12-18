"""Export the original double-sided price board with glass tubes on its GAS/DIESEL cabinet."""
import json
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

source, output = (Path(arg).resolve() for arg in sys.argv[sys.argv.index('--')+1:])
assert source.is_file() and output.suffix == '.fbx'
bpy.ops.wm.open_mainfile(filepath=str(source))
sign = bpy.data.objects['SignFaces']
pivot = json.loads((source.parent / 'placement.json').read_text())['three_world']
sign_x, sign_z = 7984.80, 2042.0

def world(x, height, z):
    return Vector((x-pivot[0], pivot[2]-z, height-pivot[1]))

# Retain the independent lower price panel. The top cabinet's enamel backing
# belongs to Station, so the old backlit overlay can be removed completely.
top_materials = {'M_SignWhite','M_SignWhiteDim','M_SignRed','M_SignRedDim','M_SignBlue','M_SignBlueDim'}
mesh = bmesh.new()
mesh.from_mesh(sign.data)
old = [face for face in mesh.faces if sign.data.materials[face.material_index].name in top_materials]
assert old and len(old) < len(mesh.faces)
bmesh.ops.delete(mesh, geom=old, context='FACES')
mesh.to_mesh(sign.data)
mesh.free()

# Single-stroke lettering measured against both faces of the original 3.5 m
# cabinet. The separate paths end at sockets, like the bent glass in the reference.
glyphs = {
    'G': ((True, ((.96,.83),(.72,.98),(.32,.95),(.06,.69),(.07,.30),(.32,.05),
                  (.72,.06),(.94,.29),(.95,.46),(.58,.46))),),
    'A': ((False, ((.02,.02),(.50,.98),(.98,.02))), (False, ((.22,.40),(.78,.40)))),
    'S': ((True, ((.94,.85),(.72,.97),(.34,.95),(.11,.77),(.15,.60),(.51,.50),
                  (.86,.40),(.93,.23),(.75,.06),(.39,.04),(.08,.17))),),
    'D': ((False, ((.08,.03),(.08,.97))), (True, ((.08,.97),(.62,.91),(.91,.67),(.91,.33),(.62,.09),(.08,.03)))),
    'I': ((False, ((.5,.03),(.5,.97))),),
    'E': ((False, ((.90,.97),(.12,.97),(.12,.03),(.90,.03))), (False, ((.12,.50),(.74,.50)))),
    'L': ((False, ((.12,.97),(.12,.03),(.91,.03))),),
}

parts = [sign]
def add_tube(points, rounded, material, radius):
    curve = bpy.data.curves.new('BentGlass', 'CURVE')
    curve.dimensions = '3D'
    curve.resolution_u = 9
    curve.bevel_depth = radius
    curve.bevel_resolution = 3
    curve.use_fill_caps = True
    spline = curve.splines.new('BEZIER')
    spline.bezier_points.add(len(points)-1)
    for i, (bezier, point) in enumerate(zip(spline.bezier_points, points)):
        bezier.co = point
        handle = 'AUTO' if rounded and 0 < i < len(points)-1 else 'VECTOR'
        bezier.handle_left_type = handle
        bezier.handle_right_type = handle
    tube = bpy.data.objects.new('GlassTube', curve)
    bpy.context.collection.objects.link(tube)
    tube.data.materials.append(material)
    parts.append(tube)

def add_socket(point, facing, radius):
    bpy.ops.mesh.primitive_cylinder_add(vertices=10, radius=radius, depth=.075,
                                       location=point+Vector((0,facing*.028,0)),
                                       rotation=(1.57079632679,0,0))
    socket = bpy.context.object
    socket.data.materials.append(bpy.data.materials['M_SteelDark'])
    parts.append(socket)

for facing in (-1,1):
    for word, height, width, base, gap, slot, radius in (
        ('GAS', .87, .64, 10.57, .24, 'M_SignRed', .016),
        ('DIESEL', .30, .28, 10.00, .175, 'M_SignBlue', .017),
    ):
        row_left = -(len(word)*width+(len(word)-1)*gap)*.5
        for index, letter in enumerate(word):
            offset = row_left+index*(width+gap)
            for rounded, path in glyphs[letter]:
                points = [world(sign_x+facing*(offset+x*width),base+y*height,sign_z+facing*.309)
                          for x,y in path]
                add_tube(points, rounded, bpy.data.materials[slot], radius)
                for endpoint in (points[0],points[-1]):
                    add_socket(endpoint, facing, radius*1.6)

bpy.ops.object.select_all(action='DESELECT')
for part in parts:
    part.select_set(True)
bpy.context.view_layer.objects.active = sign
bpy.ops.object.convert(target='MESH')
bpy.ops.object.join()
sign = bpy.context.object
sign.name = output.stem
mesh = bmesh.new()
mesh.from_mesh(sign.data)
bmesh.ops.triangulate(mesh, faces=[face for face in mesh.faces if len(face.verts) > 4])
mesh.to_mesh(sign.data)
mesh.free()
bpy.ops.export_scene.fbx(filepath=str(output), use_selection=True, object_types={'MESH'},
    apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
    bake_anim=False, mesh_smooth_type='FACE', use_tspace=True, path_mode='AUTO', embed_textures=False)
