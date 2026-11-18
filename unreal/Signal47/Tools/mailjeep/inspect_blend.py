# Lister objekter, trekanter, materialer og bildeteksturer i kilde-.blend (headless, kun lesing).
# blender -b --factory-startup SOURCE.blend -P inspect_blend.py
import bpy
from mathutils import Vector
tot = 0
for o in sorted(bpy.data.objects, key=lambda o: o.name):
    line = '%-32s %-8s parent=%s' % (o.name, o.type, o.parent.name if o.parent else '-')
    if o.type == 'MESH':
        me = o.data
        tris = sum(len(p.vertices) - 2 for p in me.polygons)
        tot += tris
        bb = [o.matrix_world @ Vector(c) for c in o.bound_box]
        mn = [min(v[i] for v in bb) for i in range(3)]; mx = [max(v[i] for v in bb) for i in range(3)]
        line += ' tris=%d mats=%s mods=%s min=(%.2f %.2f %.2f) max=(%.2f %.2f %.2f) loc=%s scale=%s rot=%s' % (
            tris, [s.material.name if s.material else None for s in o.material_slots], [m.type for m in o.modifiers],
            *mn, *mx, tuple(round(x, 2) for x in o.location), tuple(round(x, 3) for x in o.scale), tuple(round(x, 2) for x in o.rotation_euler))
    print(line)
print('TOTAL tris', tot)
for m in bpy.data.materials:
    imgs = []
    if m.use_nodes:
        for n in m.node_tree.nodes:
            if n.type == 'TEX_IMAGE' and n.image:
                imgs.append(n.image.name)
    print('MAT', m.name, m.users, imgs)
for i in bpy.data.images:
    print('IMG', i.name, i.filepath, tuple(i.size), i.packed_file is not None)
