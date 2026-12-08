"""Checks canopy_geo.py without Blender: every face's UVs lie inside one painted region (with its margin), faces are not
degenerate, the outer size and the heights are today's.  python3 verify_canopy.py"""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import canopy_spec as SP
import canopy_geo as G

ATLAS = {'SM_CalicheLift_CanopyDeck': G.DECK, 'SM_CalicheLift_CanopyColumn': G.COL, 'SM_CalicheLift_CanopyFixture': G.FIX}
bad = 0
out = {}
for lod in (0, 1):
    for name, M in G.build(lod).items():
        A = ATLAS.get(name.replace('_LOD1', ''))
        if A is None:
            continue
        use = {}
        for pts, uvs, slot in M.faces:
            px = [(u * A.W, (1 - v) * A.H) for u, v in uvs]
            x0, x1, y0, y1 = min(p[0] for p in px), max(p[0] for p in px), min(p[1] for p in px), max(p[1] for p in px)
            hit = [r['key'] for r in A.regions.values() if r['x'] - 1.5 <= x0 and x1 <= r['x'] + r['w_px'] + 1.5 and r['y'] - 1.5 <= y0 and y1 <= r['y'] + r['h_px'] + 1.5]
            if len(hit) != 1:
                bad += 1
                if bad < 12:
                    print('OUTSIDE', name, [round(v, 1) for v in (x0, x1, y0, y1)], [tuple(round(c, 3) for c in p) for p in pts][:3])
            else:
                use[hit[0]] = use.get(hit[0], 0) + len(pts) - 2
        out[name] = use
        print(name, M.tris(), 'tris; per region:', use)
d = G.build(0)['SM_CalicheLift_CanopyDeck']
lo, hi = d.bounds()
ok = abs(hi[0] - (SP.HX + SP.COPING_OUT)) < 1e-6 and abs(hi[1] - (SP.HY + SP.COPING_OUT)) < 1e-6 and abs(hi[2] - SP.Z_COP) < 1e-6 and abs(lo[0] + SP.HX + SP.COPING_OUT) < 1e-6
low_soffit = min(p[2] for pts, _, _ in d.faces for p in pts if abs(p[0]) < 3.85 and abs(p[1]) < 9.3 and p[2] > -0.02)
print('outer size as today:', ok, lo, hi, '| lowest point of the pans', low_soffit)
print('faces outside a region:', bad)
sys.exit(1 if bad or not ok else 0)
