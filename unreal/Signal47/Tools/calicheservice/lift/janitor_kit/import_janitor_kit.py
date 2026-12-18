"""Importer renholdssettet til /Game/CalicheService/Lift/JanitorKit.

Kjøres av integrasjonsagenten, én motorjobb om gangen under låsen (lift/import_lift.py kaller den når 'janitor_kit' legges i ORDER):
  S47_LIFT_OUT=~/scratch-bm/night-20261207/lift  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_lift.py -unattended -NullRHI
IKKE kjørt av modellagenten (ingen motor): første kjøring er også prøven av dette skriptet. Skrevet etter goods/import_goods.py.
"""
import json
import os
import sys
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R

E = unreal.EditorAssetLibrary
DEST = '/Game/CalicheService/Lift/JanitorKit'
ROOT = Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))).resolve()
SRC = Path(os.path.expanduser(os.environ.get('S47_CALICHE_LIFT_JANITOR_KIT', str(ROOT / 'janitor_kit' / 'out')))).resolve()
CFG = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/janitor_kit.json').read_text())


def main():
    R.REPORT = SRC / 'native-import.json'
    R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
    R.check('janitor_kit source directory', SRC.is_dir(), str(SRC))
    rows = json.loads((HERE / 'materials.json').read_text())
    mats = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}
    for part in CFG['parts']:
        name = part['mesh']
        path = SRC / part['file']
        R.check(name + ' FBX', path.is_file(), str(path))
        mesh = R.import_mesh(path, DEST)
        slots = mesh.get_editor_property('static_materials')
        R.check(name + ' one material slot', len(slots) == 1, [str(x.material_slot_name) for x in slots])
        mesh.set_material(0, mats[part['material']])
        if part.get('lod1_file'):
            R.import_lod_same_frame(mesh, 1, SRC / part['lod1_file'], DEST)
            R.check_lod_frames(mesh, name)
        # mål: Blender (x, y, z) i meter -> Unreal (x, -y, z) i cm
        lo, hi = part['bounds_local_m']
        box = mesh.get_bounding_box()
        got = [box.min.x / 100, -box.max.y / 100, box.min.z / 100, box.max.x / 100, -box.min.y / 100, box.max.z / 100]
        R.check(name + ' bounds in the pivot frame', max(abs(a - b) for a, b in zip(got, lo + hi)) < 0.004, {'unreal_m': got, 'source_m': lo + hi})
        tris = [mesh.get_num_triangles(lod) for lod in range(mesh.get_num_lods())]
        R.check(name + ' triangle counts', tris[:len(part['lod_triangles'])] == part['lod_triangles'], {'unreal': tris, 'source': part['lod_triangles']})
        if part.get('collision'):
            body = mesh.get_editor_property('body_setup')
            geom = body.get_editor_property('agg_geom') if body else None
            hulls = len(geom.get_editor_property('convex_elems')) + len(geom.get_editor_property('box_elems')) if geom else 0
            R.check(name + ' UCX collision', hulls >= 1, {'actual': hulls, 'expected': len(part['collision'])})
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        R.check(name + ' saved', E.save_loaded_asset(mesh))
        R.report['meshes'].append({'name': name, 'bounds_m': got, 'triangles': tris})
    R.report['materials'] = sorted(mats)
    R.report['status'] = 'PASS'
    R.flush()


try:
    main()
except Exception:
    import traceback
    R.report['status'] = 'FAIL'
    R.report['error'] = traceback.format_exc()
    R.flush()
    raise
