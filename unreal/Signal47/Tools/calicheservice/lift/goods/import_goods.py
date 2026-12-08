"""Importer vareenhetene og kartongene til /Game/CalicheService/Lift/Goods.

Kjøres av integrasjonsagenten, én motorjobb om gangen under låsen (lift/import_lift.py kaller den når 'goods' legges i ORDER):
  S47_LIFT_OUT=~/scratch-bm/night-20261207/lift  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_lift.py -unattended -NullRHI
Ikke kjørt av modellagenten (ingen motor). Kontrollene under er de som må stå etter første import.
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
DEST = '/Game/CalicheService/Lift/Goods'
ROOT = Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))).resolve()
SRC = Path(os.path.expanduser(os.environ.get('S47_CALICHE_LIFT_GOODS', str(ROOT / 'goods' / 'out')))).resolve()
CFG = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/goods.json').read_text())


def main():
    # (wave-2 integration, felles regel i lift/import_lift.py: rapport i out/native-import.json, materialer og kart under
    # <DEST>/Materials, Nanite av; LOD1 gjennom import_lod_same_frame. Målt i metrics.json: LOD1 avviker høyst 0,69 cm fra LOD0
    # (MotorOilCan), så standardtoleransen på 3 cm i check_lod_frames holder.)
    R.REPORT = SRC / 'native-import.json'
    R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
    R.check('goods source directory', SRC.is_dir(), str(SRC))
    rows = json.loads((HERE / 'materials.json').read_text())
    mat = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}['M_CalicheLift_Goods']
    # the units are drawn as instanced static meshes (S47CalicheLift FGoodsDrawer): without the usage flag a packaged game draws
    # the default material, and they stand black on the shelves (first pictures 8 Dec)
    base = mat.get_base_material() if hasattr(mat, 'get_base_material') else mat
    base.set_editor_property('used_with_instanced_static_meshes', True)
    unreal.MaterialEditingLibrary.recompile_material(base)
    R.check('goods material usable on instances', base.get_editor_property('used_with_instanced_static_meshes'))
    R.check('goods material saved', unreal.EditorAssetLibrary.save_loaded_asset(base))
    done = []
    for row in CFG['units'] + CFG['cartons']:
        name = row['mesh']
        path = SRC / row['fbx']
        R.check(name + ' FBX', path.is_file(), str(path))
        mesh = R.import_mesh(path, DEST)
        mesh.set_material(0, mat)
        if row.get('lod1_fbx'):
            R.import_lod_same_frame(mesh, 1, SRC / row['lod1_fbx'], DEST)
            R.check_lod_frames(mesh, name)
        # mål: Blender (x, y, z) i meter -> Unreal (x, -y, z) i cm
        box = mesh.get_bounding_box()
        size = [(box.max.x - box.min.x) / 100, (box.max.y - box.min.y) / 100, (box.max.z - box.min.z) / 100]
        R.check(name + ' metric size', max(abs(a - b) for a, b in zip(size, row['size_m'])) < 0.003, {'unreal_m': size, 'source_m': row['size_m']})
        R.check(name + ' stands on its pivot', abs(box.min.z) < 0.05, box.min.z)
        tris = [mesh.get_num_triangles(lod) for lod in range(mesh.get_num_lods())]
        want = [row['tris']] + ([row['tris_lod1']] if row.get('tris_lod1') else [])
        R.check(name + ' triangle counts', tris[:len(want)] == want, {'unreal': tris, 'source': want})
        R.check(name + ' one material slot', len(mesh.static_materials) == 1, len(mesh.static_materials))
        if 'Carton' in name:
            body = mesh.get_editor_property('body_setup')
            R.check(name + ' one UCX box', len(body.get_editor_property('agg_geom').get_editor_property('convex_elems')) == 1)
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        R.check(name + ' saved', E.save_loaded_asset(mesh))
        done.append(name)
        R.report['meshes'].append({'name': name, 'size_m': size, 'triangles': tris})
    R.report['material'] = 'M_CalicheLift_Goods'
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
