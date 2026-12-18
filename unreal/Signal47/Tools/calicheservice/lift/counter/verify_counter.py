# Leser de eksporterte FBX-ene tilbake og maler: ytre mal, trekanter, materialspor og UV-overlapp.
#   blender -b --factory-startup -P verify_counter.py -- UTMAPPE
import bpy, json, os, sys
import numpy as np
OUT = os.path.abspath(sys.argv[sys.argv.index('--') + 1])
res = {}
for name in ('SM_CalicheLift_Counter', 'SM_CalicheLift_Counter_LOD1', 'SM_CalicheLift_CandyRack', 'SM_CalicheLift_CandyRack_LOD1'):
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'))
    bpy.context.view_layer.update()
    for ob in [o for o in bpy.data.objects if o.type == 'MESH']:
        me = ob.data
        me.calc_loop_triangles()
        pts = np.array([ob.matrix_world @ v.co for v in me.vertices])
        r = {'tris': len(me.loop_triangles), 'verts': len(me.vertices), 'min_m': pts.min(0).round(4).tolist(), 'max_m': pts.max(0).round(4).tolist(),
             'size_m': (pts.max(0) - pts.min(0)).round(4).tolist(), 'materials': [m.name for m in me.materials]}
        if me.uv_layers and not ob.name.startswith('UCX'):
            uv = np.empty(len(me.loops) * 2, np.float32)
            me.uv_layers[0].data.foreach_get('uv', uv)
            uv = uv.reshape(-1, 2)
            R = 2048
            overlap = {}
            for mi, mat in enumerate(me.materials):       # hvert materiale har sitt eget atlas
                cnt = np.zeros((R, R), np.uint8)
                for t in me.loop_triangles:
                    if t.material_index != mi:
                        continue
                    a, b, c = (uv[i] * R for i in t.loops)
                    x0, x1 = int(max(min(a[0], b[0], c[0]), 0)), int(min(max(a[0], b[0], c[0]) + 1, R))
                    y0, y1 = int(max(min(a[1], b[1], c[1]), 0)), int(min(max(a[1], b[1], c[1]) + 1, R))
                    if x1 <= x0 or y1 <= y0:
                        continue
                    yy, xx = np.mgrid[y0:y1, x0:x1] + 0.5
                    d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
                    if abs(d) < 1e-9:
                        continue
                    w0 = ((b[1] - c[1]) * (xx - c[0]) + (c[0] - b[0]) * (yy - c[1])) / d
                    w1 = ((c[1] - a[1]) * (xx - c[0]) + (a[0] - c[0]) * (yy - c[1])) / d
                    inside = (w0 > 1e-4) & (w1 > 1e-4) & (1 - w0 - w1 > 1e-4)
                    cnt[y0:y1, x0:x1] += inside
                overlap[mat.name] = {'covered_px': int((cnt > 0).sum()), 'overlap_px': int((cnt > 1).sum())}
            r['uv_overlap_at_2048'] = overlap
            r['uv_min'], r['uv_max'] = uv.min(0).round(4).tolist(), uv.max(0).round(4).tolist()
        res.setdefault(name, {})[ob.name] = r
json.dump(res, open(os.path.join(OUT, 'verify_report.json'), 'w'), indent=1)
print('@@VERIFY@@', json.dumps(res))
