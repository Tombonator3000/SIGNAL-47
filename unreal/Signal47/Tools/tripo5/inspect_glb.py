"""Read Tom's five Tripo GLBs of 18 November (AlienEncounterConcepts) and print what each holds: objects, triangles, materials,
textures and their sizes, raw bounds. Reads only; writes one JSON beside the prepared folder.

blender -b --factory-startup --python inspect_glb.py -- [--only pascagoula]
"""
from pathlib import Path
import json
import os
import sys

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tripo5_models as T  # noqa: E402


def main():
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    only = set(args[args.index('--only') + 1].split(',')) if '--only' in args else None
    out = {}
    for row in T.MODELS:
        if only and row['id'] not in only:
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.gltf(filepath=str(T.SRC / row['src']))
        objs = []
        allpts = []
        for o in bpy.context.scene.objects:
            info = {'name': o.name, 'type': o.type, 'loc': list(o.location), 'rot': list(o.rotation_euler), 'scale': list(o.scale),
                    'parent': o.parent.name if o.parent else None}
            if o.type == 'MESH':
                me = o.data
                me.calc_loop_triangles()
                co = np.empty(len(me.vertices) * 3)
                me.vertices.foreach_get('co', co)
                co = co.reshape(-1, 3)
                m = np.array(o.matrix_world)
                w = co @ m[:3, :3].T + m[:3, 3]
                allpts.append(w)
                info.update({'verts': len(me.vertices), 'tris': len(me.loop_triangles), 'uv_layers': [u.name for u in me.uv_layers],
                             'materials': [s.material.name if s.material else None for s in o.material_slots],
                             'colors': [c.name for c in me.color_attributes]})
            objs.append(info)
        lo = np.vstack(allpts).min(axis=0).tolist() if allpts else None
        hi = np.vstack(allpts).max(axis=0).tolist() if allpts else None
        mats = {}
        for mat in bpy.data.materials:
            if not mat.node_tree:
                continue
            links = []
            for l in mat.node_tree.links:
                links.append('%s.%s -> %s.%s' % (l.from_node.name, l.from_socket.name, l.to_node.name, l.to_socket.name))
            mats[mat.name] = {'nodes': [(n.type, n.name, n.image.name if n.type == 'TEX_IMAGE' and n.image else None) for n in mat.node_tree.nodes],
                              'links': links}
        imgs = {im.name: {'size': list(im.size), 'colorspace': im.colorspace_settings.name, 'channels': im.channels} for im in bpy.data.images}
        out[row['id']] = {'objects': objs, 'bounds_lo': lo, 'bounds_hi': hi, 'materials': mats, 'images': imgs,
                          'actions': [a.name for a in bpy.data.actions]}
        print('TRIPO5 INSPECT ' + row['id'] + ' ' + json.dumps({'objects': [(o['name'], o['type'], o.get('tris')) for o in objs], 'lo': lo, 'hi': hi,
                                                                 'images': imgs}), flush=True)
    T.OUT.mkdir(parents=True, exist_ok=True)
    (T.OUT / 'inspect.json').write_text(json.dumps(out, indent=1) + '\n')


if __name__ == '__main__':
    main()
