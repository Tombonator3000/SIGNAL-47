"""Blender (headless) for prepare.py's list B: what Unreal's measured FBX recipe cannot take as it comes, and the views the fronts were
read from. Run by prepare.py, never by hand needed:

    blender -b -noaudio --factory-startup -P blender_b.py -- <job> <in> <out> [<texture>]

jobs
  layout  <pack.fbx> <out.fbx>     a Megascans pack whose pieces all lie at the origin, on top of one another (the hand tools pack:
                                    seven tools): the pieces side by side along Blender's Y, 3 cm apart, longest first, their feet on
                                    z 0, joined into one mesh, written as FBX
  glb     <in.glb> <out.fbx>        a glTF binary (the mailbox, sold only as .glb): its mesh written as FBX
  views   <in.fbx> <out dir> [tex]  six orthographic pictures (the faces looking along Unreal's +X, -X, +Y, -Y, from above, and a
                                    corner), in workbench with the base colour: how each mesh's front was read (prepare.py FRONTS)

Every FBX written has a Megascans FBX's own axes (Y up, front +Z, X across, 1 cm units: checked by fbxread.py in prepare.py), so the
import takes it through fieldintegration/import_recipe.py the measured way: Blender's (x, y, z) are fbxread's, Unreal's (x, -y, z).
Prints one line 'BLENDER_B <json>' with the bounds written (metres, Blender's axes). Licensed sources: nothing is written beside them.
"""
import json
import math
import os
import sys

import bpy
from mathutils import Vector


def meshes():
    return [o for o in bpy.context.scene.objects if o.type == 'MESH']


def bounds(objs):
    lo, hi = Vector((1e9,) * 3), Vector((-1e9,) * 3)
    for o in objs:
        for v in o.bound_box:
            w = o.matrix_world @ Vector(v)
            lo = Vector(map(min, lo, w))
            hi = Vector(map(max, hi, w))
    return lo, hi


def export(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in meshes():
        o.select_set(True)
    # (axis_forward -Z, axis_up Y: GlobalSettings up Y+, front Z+, coord X+, as Megascans write them; measured 23 Nov)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH'}, axis_forward='-Z', axis_up='Y',
                             apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', global_scale=1.0, mesh_smooth_type='FACE',
                             use_tspace=True, use_triangles=True, add_leaf_bones=False, bake_anim=False, path_mode='STRIP',
                             embed_textures=False)


def layout(src, out):
    bpy.ops.import_scene.fbx(filepath=src)
    objs = meshes()
    for o in objs:   # each piece's transform into its vertices, so its bounds are its own
        bpy.context.view_layer.objects.active = o
        o.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    pieces = []
    for o in objs:
        lo, hi = bounds([o])
        pieces.append((hi.x - lo.x, o, lo, hi))
    pieces.sort(key=lambda p: (-p[0], p[1].name))
    y = 0.
    for _, o, lo, hi in pieces:
        o.location = Vector((-(lo.x + hi.x) / 2, y - lo.y, -lo.z))
        y += (hi.y - lo.y) + .03
    bpy.context.view_layer.update()   # (matrix_world follows the new locations only after this)
    lo, hi = bounds(objs)
    for o in objs:
        o.location.y -= (lo.y + hi.y) / 2
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    if len(objs) > 1:
        bpy.ops.object.join()
    export(out)
    lo, hi = bounds(meshes())
    return {'pieces': len(pieces), 'min_m': list(lo), 'max_m': list(hi)}


def glb(src, out):
    bpy.ops.import_scene.gltf(filepath=src)
    objs = meshes()
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    if len(objs) > 1:
        bpy.ops.object.join()
    # the glTF's own empties (Sketchfab_model, RootNode) are left out of the FBX (object_types MESH)
    export(out)
    lo, hi = bounds(meshes())
    return {'pieces': len(objs), 'min_m': list(lo), 'max_m': list(hi)}


def views(src, out, tex=None):
    bpy.ops.import_scene.fbx(filepath=src)
    objs = meshes()
    mat = bpy.data.materials.new('S47Views')
    mat.use_nodes = True
    if tex and os.path.isfile(tex):
        n = mat.node_tree.nodes.new('ShaderNodeTexImage')
        n.image = bpy.data.images.load(tex)
        mat.node_tree.links.new(n.outputs[0], mat.node_tree.nodes['Principled BSDF'].inputs[0])
    for o in objs:
        o.data.materials.clear()
        o.data.materials.append(mat)
    lo, hi = bounds(objs)
    c, size = (lo + hi) / 2, max(hi - lo)
    sc = bpy.context.scene
    sc.render.engine = 'BLENDER_WORKBENCH'
    sc.display.shading.light = 'STUDIO'
    sc.display.shading.color_type = 'TEXTURE'
    sc.render.resolution_x = sc.render.resolution_y = 384
    cam = bpy.data.objects.new('S47ViewsCam', bpy.data.cameras.new('S47ViewsCam'))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = size * 1.15
    cam.data.clip_end = size * 10
    # (Unreal's +Y is Blender's -Y: the camera stands on the side the face looks to)
    for name, d in (('face_ue_+X', (1, 0, 0)), ('face_ue_-X', (-1, 0, 0)), ('face_ue_+Y', (0, -1, 0)), ('face_ue_-Y', (0, 1, 0)),
                    ('above', (0, 0, 1)), ('corner', (.7, -.7, .5))):
        d = Vector(d).normalized()
        cam.location = c + d * size * 3
        # (the camera's own Y as near world Z as it goes: the side views upright; from above it is whatever it comes out)
        cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(out, name + '.png')
        bpy.ops.render.render(write_still=True)
    return {'min_m': list(lo), 'max_m': list(hi)}


def main():
    argv = sys.argv[sys.argv.index('--') + 1:]
    job, src, out = argv[0], argv[1], argv[2]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    got = {'layout': lambda: layout(src, out), 'glb': lambda: glb(src, out),
           'views': lambda: views(src, out, argv[3] if len(argv) > 3 else None)}[job]()
    got['job'] = job
    print('BLENDER_B ' + json.dumps(got))


if __name__ == '__main__':
    main()
