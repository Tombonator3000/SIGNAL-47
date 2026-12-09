#!/usr/bin/env python3
"""Build unit-span SM_S47_PowerWireSpan.fbx in Blender (zero PIL).
Mesh spans Z in [-0.5, +0.5] m (-50..+50 cm in UE), radius 0.018 m, 16 segments x 6 sides.
Vertex Color 'Col':
  R = sin(pi * u)       -> WPO wind sway mask (0 locked at insulators, 1 mid-span)
  G = 4 * u * (1 - u)   -> WPO parabolic catenary sag mask (0 at ends, 1 mid-span)
  B = 0.0, A = 1.0
"""
import math
import os
import sys

import bmesh
import bpy

OUT_FBX = sys.argv[-1] if len(sys.argv) > 1 and sys.argv[-1].endswith('.fbx') else '/home/tom/scratch-bm/world-overhaul/power_wire/SM_S47_PowerWireSpan.fbx'
os.makedirs(os.path.dirname(OUT_FBX), exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)

SEGMENTS = 16
SIDES = 6
RADIUS = 0.018
HALF_LEN = 0.5

mesh = bpy.data.meshes.new('SM_S47_PowerWireSpan')
obj = bpy.data.objects.new('SM_S47_PowerWireSpan', mesh)
bpy.context.collection.objects.link(obj)

bm = bmesh.new()
rings = []
for i in range(SEGMENTS + 1):
    u = i / float(SEGMENTS)
    z = -HALF_LEN + u * (2.0 * HALF_LEN)
    ring = []
    for s in range(SIDES):
        ang = (2.0 * math.pi * s) / float(SIDES)
        v = bm.verts.new((RADIUS * math.cos(ang), RADIUS * math.sin(ang), z))
        ring.append(v)
    rings.append((u, ring))

bm.verts.ensure_lookup_table()
uv_layer = bm.loops.layers.uv.new('UVMap')
col_layer = bm.loops.layers.color.new('Col')

for i in range(SEGMENTS):
    u0, r0 = rings[i]
    u1, r1 = rings[i + 1]
    for s in range(SIDES):
        s_next = (s + 1) % SIDES
        v00 = r0[s]
        v01 = r0[s_next]
        v11 = r1[s_next]
        v10 = r1[s]
        f = bm.faces.new((v00, v01, v11, v10))
        f.smooth = True
        us = (u0, u0, u1, u1)
        vs = (s / float(SIDES), (s + 1) / float(SIDES), (s + 1) / float(SIDES), s / float(SIDES))
        for loop, u_val, v_val in zip(f.loops, us, vs):
            loop[uv_layer].uv = (u_val, v_val)
            sway_w = math.sin(math.pi * u_val)
            sag_w = 4.0 * u_val * (1.0 - u_val)
            loop[col_layer] = (sway_w, sag_w, 0.0, 1.0)

bm.to_mesh(mesh)
bm.free()

# Single material slot named M_S47_PowerWireWind
mat = bpy.data.materials.new('M_S47_PowerWireWind')
mat.use_nodes = True
mesh.materials.append(mat)

bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active = obj

bpy.ops.export_scene.fbx(
    filepath=OUT_FBX,
    use_selection=True,
    object_types={'MESH'},
    axis_forward='-Z',
    axis_up='Y',
    apply_scale_options='FBX_SCALE_ALL',
    mesh_smooth_type='FACE',
    colors_type='SRGB',
)
print('EXPORTED_POWER_WIRE', OUT_FBX)
