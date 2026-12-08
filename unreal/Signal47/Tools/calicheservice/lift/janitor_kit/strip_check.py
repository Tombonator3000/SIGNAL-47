"""Kontroll av strip-boksene til janitor_kit mot eierens stasjonskilde (leser bare, skriver bare strip_check.json).
Bruk (gjennom køen): q.py blender -b --factory-startup -P strip_check.py -- <s47_gas_station.blend> <ut.json>
Samme regel som lift_strip() i prepare_backyard.py: en flate tas når alle hjørner og midtpunktet ligger i boksen
og materialet står i lista."""
import bpy, bmesh, json, sys, os
from pathlib import Path
from mathutils import Vector
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import jk_place as P
src, out = sys.argv[sys.argv.index('--') + 1:][:2]
bpy.ops.wm.open_mainfile(filepath=src)
obj = bpy.data.objects['Station']
pivot = json.loads((Path(src).parent / 'placement.json').read_text())['three_world']
inv = obj.matrix_world.inverted()
def local(x, h, z): return inv @ Vector((x - pivot[0], pivot[2] - z, h - pivot[1]))
names = [(m.name.split('.')[0] if m else '') for m in obj.data.materials]
bm = bmesh.new(); bm.from_mesh(obj.data)
tol = .001
res = {'pivot': pivot, 'rows': []}
for row in P.STRIP:
    b = row['box_three_world_m']
    a, c = local(b['x'][0], b['y'][0], b['z'][0]), local(b['x'][1], b['y'][1], b['z'][1])
    lo = [min(a[i], c[i]) for i in range(3)]; hi = [max(a[i], c[i]) for i in range(3)]
    def inside(co, g=0.0): return all(lo[i] - tol - g <= co[i] <= hi[i] + tol + g for i in range(3))
    taken, straddle, other, near = {}, {}, {}, {}
    tb = [[1e9] * 3, [-1e9] * 3]
    for f in bm.faces:
        m = names[f.material_index]
        cs = [inside(v.co) for v in f.verts]
        if all(cs) and inside(f.calc_center_median()):
            if m in row['materials']:
                taken[m] = taken.get(m, 0) + 1
                for v in f.verts:
                    w = obj.matrix_world @ v.co
                    t = (w.x + pivot[0], w.z + pivot[1], pivot[2] - w.y)
                    for i in range(3):
                        tb[0][i] = min(tb[0][i], t[i]); tb[1][i] = max(tb[1][i], t[i])
            else:
                other[m] = other.get(m, 0) + 1
        elif any(cs):
            straddle[m] = straddle.get(m, 0) + 1
        elif m in row['materials'] and all(inside(v.co, 0.15) for v in f.verts):
            near[m] = near.get(m, 0) + 1
    res['rows'].append(dict(what=row['what'], box=b, taken=taken, taken_total=sum(taken.values()), taken_bounds_three_world=[[round(v, 4) for v in tb[0]], [round(v, 4) for v in tb[1]]],
                            straddle=straddle, other_materials_fully_inside=other, listed_materials_within_15cm_outside=near))
    print('@@STRIP', row['what'], 'taken', taken, 'straddle', straddle, 'other', other, 'near', near, 'bounds', tb)
json.dump(res, open(out, 'w'), indent=1)
print('@@STRIP done')
