"""Leser de eksporterte FBX-ene inn igjen og måler: ytre mål, trekanter, materialspor, UCX og UV-overlapp.

  blender -b --factory-startup -P verify_cooler.py -- UTMAPPE

UV-overlapp telles ved å tegne hver trekant (krympet 2 %) i et 2048-rutenett; ruter truffet av mer enn én
trekant er overlapp. Skriver verify.json i UTMAPPE.
"""
import json, sys
from pathlib import Path

import bpy
import numpy as np

OUT = Path(sys.argv[sys.argv.index('--') + 1]).resolve()
N = 2048
res = {}
for fbx in sorted(OUT.glob('SM_CalicheLift_Cooler*.fbx')):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(fbx))
    for ob in bpy.data.objects:
        if ob.type != 'MESH':
            continue
        me = ob.data
        me.calc_loop_triangles()
        mw = ob.matrix_world
        co = [mw @ v.co for v in me.vertices]
        d = {'file': fbx.name, 'tris': len(me.loop_triangles), 'min_m': [round(min(c[i] for c in co), 4) for i in range(3)],
             'max_m': [round(max(c[i] for c in co), 4) for i in range(3)], 'slots': [s.name for s in ob.material_slots]}
        d['size_m'] = [round(b - a, 4) for a, b in zip(d['min_m'], d['max_m'])]
        if not ob.name.startswith('UCX_') and me.uv_layers:
            uv = np.array([l.uv[:] for l in me.uv_layers[0].data])
            tri = np.array([t.loops[:] for t in me.loop_triangles])
            grid = np.zeros((N, N), np.uint8)
            area = 0.0
            for a, b, c in uv[tri]:
                area += abs((b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])) / 2
                m = (a + b + c) / 3
                a, b, c = (m + (p - m) * 0.98 for p in (a, b, c))
                x0, x1 = int(min(a[0], b[0], c[0]) * N), int(max(a[0], b[0], c[0]) * N) + 1
                y0, y1 = int(min(a[1], b[1], c[1]) * N), int(max(a[1], b[1], c[1]) * N) + 1
                if x1 <= x0 or y1 <= y0:
                    continue
                X, Y = np.meshgrid((np.arange(x0, x1) + 0.5) / N, (np.arange(y0, y1) + 0.5) / N)
                den = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
                if abs(den) < 1e-14:
                    continue
                w0 = ((b[1] - c[1]) * (X - c[0]) + (c[0] - b[0]) * (Y - c[1])) / den
                w1 = ((c[1] - a[1]) * (X - c[0]) + (a[0] - c[0]) * (Y - c[1])) / den
                inside = (w0 > 0) & (w1 > 0) & (w0 + w1 < 1)
                grid[y0:y1, x0:x1] += inside.astype(np.uint8)
            d['uv_overlap_cells'] = int((grid > 1).sum())
            d['uv_cells_used'] = int((grid > 0).sum())
            d['uv_area'] = round(area, 4)
            d['uv_range'] = [[round(float(uv[:, i].min()), 4), round(float(uv[:, i].max()), 4)] for i in range(2)]
            world = sum(t.area for t in me.loop_triangles)
            d['px_per_m_mean'] = round((area / world) ** 0.5 * 4096, 1) if world else 0
        res[ob.name] = d
        print(ob.name, d, flush=True)
(OUT / 'verify.json').write_text(json.dumps(res, indent=1))
