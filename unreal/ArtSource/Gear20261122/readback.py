"""GEAR-MODELS-20261115: measured read-back of the exported FBX (no rendering; may run outside the queue).

    /home/tom/.local/bin/blender -b --factory-startup -P readback.py

For every ~/Assets/gear-20261122/<Prop>/SM_*.fbx, twice:
  1. Blender's FBX importer into an empty scene: bounds in metres, triangles, material slots, UV sets, the UCX_ hulls.
  2. The file itself (io_scene_fbx.parse_fbx): GlobalSettings (UnitScaleFactor = centimetres per file unit, the axes) and
     each model's raw vertex extents times its Lcl Scaling, i.e. the size Unreal converts to centimetres (UE x = x,
     UE y = -y, UE z = z for this Z-up, -Y-forward file).
The two must agree (metres x 100 = centimetres within 0.01 cm). Writes ~/Assets/gear-20261122/readback.json.
"""
import glob
import json
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gearlib as L  # noqa: E402
from io_scene_fbx import parse_fbx  # noqa: E402


def props70(elem):
    out = {}
    for sub in elem.elems:
        if sub.id == b'Properties70':
            for p in sub.elems:
                name = p.props[0].decode('utf-8', 'replace')
                out[name] = list(p.props[4:])
    return out


def raw(path):
    root, version = parse_fbx.parse(path)
    gs = {}
    models, geoms, conns = {}, {}, []
    for e in root.elems:
        if e.id == b'GlobalSettings':
            gs = props70(e)
        elif e.id == b'Objects':
            for o in e.elems:
                if o.id == b'Model':
                    models[o.props[0]] = (o.props[1].split(b'\x00')[0].decode(), props70(o))
                elif o.id == b'Geometry':
                    for s in o.elems:
                        if s.id == b'Vertices':
                            geoms[o.props[0]] = list(s.props[0])
        elif e.id == b'Connections':
            for c in e.elems:
                conns.append((c.props[1], c.props[2]))
    unit = float(gs.get('UnitScaleFactor', [1.0])[0])
    out = {'fbx_version': version, 'UnitScaleFactor_cm_per_unit': unit,
           'axes': {k: gs[k][0] for k in ('UpAxis', 'UpAxisSign', 'FrontAxis', 'FrontAxisSign', 'CoordAxis', 'CoordAxisSign') if k in gs},
           'models': {}}
    for g, m in conns:
        if g in geoms and m in models:
            name, p = models[m]
            v = geoms[g]
            xs, ys, zs = v[0::3], v[1::3], v[2::3]
            sc = [float(x) for x in p.get('Lcl Scaling', [1.0, 1.0, 1.0])]
            rot = [float(x) for x in p.get('Lcl Rotation', [0.0, 0.0, 0.0])]
            ext = [max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)]
            out['models'][name] = {'raw_extent_units': [round(x, 5) for x in ext], 'lcl_scaling': sc, 'lcl_rotation_deg': rot,
                                   'unreal_size_cm': [round(ext[k] * sc[k] * unit, 3) for k in range(3)]}
    return out


def main():
    rep = {}
    ok = True
    for fbx in sorted(glob.glob(os.path.join(L.ASSETS, '*', 'SM_*.fbx'))):
        L.reset()
        bpy.ops.import_scene.fbx(filepath=fbx)
        row = {'objects': {}}
        for ob in bpy.context.scene.objects:
            if ob.type != 'MESH':
                continue
            m = L.measure(ob)
            row['objects'][ob.name] = {'size_m': m['size_m'], 'min_m': m['min'], 'max_m': m['max'], 'tris': m['tris'],
                                       'slots': [s.material.name if s.material else None for s in ob.material_slots],
                                       'uv_sets': [u.name for u in ob.data.uv_layers],
                                       'location': [round(x, 6) for x in ob.location], 'scale': [round(x, 6) for x in ob.scale]}
        row['file'] = raw(fbx)
        for name, o in row['objects'].items():
            f = row['file']['models'].get(name)
            if f:
                diff = max(abs(o['size_m'][k] * 100 - f['unreal_size_cm'][k]) for k in range(3))
                o['agrees_with_file_cm'] = diff < 0.01
                ok = ok and diff < 0.01
        rep[os.path.relpath(fbx, L.ASSETS)] = row
        main_obj = next((v for k, v in row['objects'].items() if not k.startswith('UCX_')), None)
        print('GEAR readback', os.path.basename(fbx), 'size m', main_obj and main_obj['size_m'], 'tris', main_obj and main_obj['tris'],
              'slots', main_obj and main_obj['slots'], 'ucx', sum(1 for k in row['objects'] if k.startswith('UCX_')),
              'unit', row['file']['UnitScaleFactor_cm_per_unit'], flush=True)
    rep['all_agree'] = ok
    with open(os.path.join(L.ASSETS, 'readback.json'), 'w') as f:
        json.dump(rep, f, indent=1)
    print('GEAR readback all agree:', ok, flush=True)


if __name__ == '__main__':
    main()
