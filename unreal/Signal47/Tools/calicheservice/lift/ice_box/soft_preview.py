"""Forhaandsvisning og kontroll uten Blender:  <venv>/bin/python soft_preview.py SPEC UTMAPPE BILDEMAPPE [visning ...]
SPEC er navnet paa spesifikasjonsmodulen (soda_spec eller ice_spec). Skriver soft-<visning>.png og soft_report.json."""
import importlib
import json
import os
import sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import liftkit as K
import liftsoft as R

S = importlib.import_module(sys.argv[1])
OUT, DEST = os.path.abspath(sys.argv[2]), os.path.abspath(sys.argv[3])
ONLY = sys.argv[4:]
os.makedirs(DEST, exist_ok=True)
k0, k1 = S.kits(os.path.join(OUT, 'layout.json'))
rep = dict(px_per_m=round(k0.D, 1), atlas_fill=round(k0.fill, 3), meshes={})
tex, raw = R.load_maps(OUT, S.TSET)
data = {}
for M in S.MESHES:
    V, N, UV, F, SL = k0.data(M['mesh'], M['slots'])
    V1, N1, UV1, F1, SL1 = k1.data(M['mesh'], M['slots'])
    ov, cov = K.uv_overlap(UV, F)
    ov1, _ = K.uv_overlap(UV1, F1)
    o = np.array(M['origin'])
    rep['meshes'][M['mesh']] = dict(tris=[len(F), len(F1)], verts=[len(V), len(V1)], uv_overlap_px=[ov, ov1],
                                    uv_min=UV.min(0).round(4).tolist(), uv_max=UV.max(0).round(4).tolist(),
                                    bounds_local=[V.min(0).round(4).tolist(), V.max(0).round(4).tolist()],
                                    bounds_object=[(V.min(0) + o).round(4).tolist(), (V.max(0) + o).round(4).tolist()],
                                    slot_tris=[int((SL == i).sum()) for i in range(len(M['slots']))])
    rep['meshes'][M['mesh']]['coplanar_pairs'] = K.coplanar_pairs(k0, M['mesh'])
    rep['meshes'][M['mesh']]['shared_uv'] = bool(M.get('shared_uv'))
    data[M['mesh']] = (V, N, UV, F, SL, o, M)
both = [np.concatenate([d[2][d[3]].reshape(-1, 2) for d in data.values() if not d[6].get('shared_uv')])]
allF = np.arange(len(both[0])).reshape(-1, 3)
rep['uv_overlap_all_px'] = K.uv_overlap(both[0], allF, 2048)[0]
rep['tris_total'] = [sum(m['tris'][0] for m in rep['meshes'].values()), sum(m['tris'][1] for m in rep['meshes'].values())]
json.dump(rep, open(os.path.join(OUT, 'soft_report.json'), 'w'), indent=1)
print(json.dumps(rep, indent=1))
ENV = getattr(S, 'SOFT_ENV', [])
for (name, eye, look, fov, pose) in S.VIEWS:
    if ONLY and name not in ONLY:
        continue
    objs = [] if name in getattr(S, 'NO_ENV', ()) else [R.quad_obj(q, c) for (q, c) in ENV]
    for mesh, (V, N, UV, F, SL, o, M) in data.items():
        if pose.get(mesh) == 'hide':
            continue
        Rm = K.rot_axis(*pose[mesh]) if mesh in pose else np.eye(3)
        emis = np.array([M['slots'][i] != M['slots'][0] and 'Panel' in M['slots'][i] for i in SL])
        objs.append(dict(V=V @ Rm.T + o, N=N @ Rm.T, UV=UV, F=F, tex=tex, emis=emis))
    night = name == 'natt'
    im = R.render(objs, eye, look, fov, amb=0.10 if night else 0.42, sun_i=0.12 if night else 0.75, bg=(0.02, 0.02, 0.04) if night else (0.50, 0.56, 0.66))
    im.save(os.path.join(DEST, 'soft-%s.png' % name))
    print('soft', name)
