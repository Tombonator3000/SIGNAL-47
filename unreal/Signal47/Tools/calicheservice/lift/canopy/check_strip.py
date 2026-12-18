"""Reads Tom's station source (read only, nothing is saved) and applies canopy.json's strip boxes by lift_strip()'s rule:
what goes, what straddles a box edge, and what of the canopy's materials is left near it.
  blender -b --factory-startup -P check_strip.py -- ~/Assets/signal47-free/own/gas_station/s47_gas_station.blend OUT.json"""
import bpy, bmesh, json, sys, os
from mathutils import Vector
from pathlib import Path

src, out = sys.argv[sys.argv.index('--') + 1:][:2]
cfg = json.loads((Path(__file__).resolve().parents[4] / 'Config/Props/caliche_lift/canopy.json').read_text())
bpy.ops.wm.open_mainfile(filepath=src)
obj = bpy.data.objects['Station']
pivot = json.loads((Path(src).parent / 'placement.json').read_text())['three_world']
inv = obj.matrix_world.inverted()
local = lambda x, h, z: inv @ Vector((x - pivot[0], pivot[2] - z, h - pivot[1]))
rows = []
for r in cfg['strip']:
    a, b = local(*r['min_three_world']), local(*r['max_three_world'])
    rows.append((r['id'], Vector([min(a[i], b[i]) for i in range(3)]), Vector([max(a[i], b[i]) for i in range(3)]), set(r['materials'])))
names = [(m.name.split('.')[0] if m else '') for m in obj.data.materials]
bm = bmesh.new(); bm.from_mesh(obj.data)
tol = .001
inside = lambda co, lo, hi: all(lo[i] - tol <= co[i] <= hi[i] + tol for i in range(3))
taken, straddle, per = {}, {}, {r[0]: 0 for r in rows}
for f in bm.faces:
    mat = names[f.material_index]
    fit = [r for r in rows if mat in r[3]]
    if not fit:
        continue
    corners = [any(inside(v.co, r[1], r[2]) for r in fit) for v in f.verts]
    c = f.calc_center_median()
    if all(corners) and any(inside(c, r[1], r[2]) for r in fit):
        taken[mat] = taken.get(mat, 0) + len(f.verts) - 2
        for r in fit:
            if all(inside(v.co, r[1], r[2]) for v in f.verts):
                per[r[0]] += 1
                break
    elif any(corners):
        straddle[mat] = straddle.get(mat, 0) + 1
# every material that has any face wholly inside a box but is not on that box's list (something else lives there)
other = {}
for f in bm.faces:
    mat = names[f.material_index]
    for r in rows:
        if mat not in r[3] and all(inside(v.co, r[1], r[2]) for v in f.verts):
            other.setdefault(r[0], {})[mat] = other.setdefault(r[0], {}).get(mat, 0) + 1
rep = {'source': src, 'station_tris': sum(len(f.verts) - 2 for f in bm.faces), 'taken_tris_per_material': taken, 'taken_tris': sum(taken.values()),
       'faces_per_box': per, 'straddling_faces_per_material': straddle, 'other_materials_wholly_inside_a_box': other}
json.dump(rep, open(out, 'w'), indent=1)
print('STRIP', json.dumps(rep))
