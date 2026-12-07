"""Importer gondolmodulene og de tre løpene til /Game/CalicheService/Lift/Gondola.

Kjøres av integrasjonsagenten, én motorjobb om gangen under låsen (mønster: ~/scratch-bm/caliche-d308/import.py):
  S47_LIFT_OUT=~/scratch-bm/night-20261207/lift (felles regel, lift/import_lift.py; kilden er <S47_LIFT_OUT>/gondola/out)
  UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=.../import_gondola.py -unattended -NullRHI
Ikke kjørt av modellagenten (ingen motor i natt); kontrollene under er de som må stå etter første import.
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
DEST = '/Game/CalicheService/Lift/Gondola'
SRC = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / 'gondola' / 'out').resolve()
CFG = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/gondola.json').read_text())


def main():
    R.check('gondola source directory', SRC.is_dir(), str(SRC))
    rows = json.loads((HERE / 'materials.json').read_text())
    R.REPORT = SRC / 'native-import.json'
    R.report = {'status': 'RUNNING', 'checks': [], 'meshes': []}
    mats = {row['name']: R.material(row, DEST + '/Materials', SRC) for row in rows}
    mat = mats['M_CalicheLift_Gondola']
    names = dict(CFG['modules'])
    names.update({run['mesh']: dict(lod1=run['lod1'], tris=run['tris'], tris_lod1=run['tris_lod1'], size_m=run['size_m']) for run in CFG['runs'].values()})
    for name, row in sorted(names.items()):
        path = SRC / (name + '.fbx')
        R.check(name + ' FBX', path.is_file(), str(path))
        mesh = R.import_mesh(path, DEST)
        mesh.set_material(0, mat)
        R.import_lod_same_frame(mesh, 1, SRC / (row['lod1'] + '.fbx'), DEST)
        R.check_lod_frames(mesh, name)
        # mål: Blender (x, y, z) i meter -> Unreal (x, -y, z) i cm
        box = mesh.get_bounding_box()
        size = [(box.max.x - box.min.x) / 100, (box.max.y - box.min.y) / 100, (box.max.z - box.min.z) / 100]
        R.check(name + ' metric size', max(abs(a - b) for a, b in zip(size, row['size_m'])) < 0.004, {'unreal_m': size, 'source_m': row['size_m']})
        tris = [mesh.get_num_triangles(lod) for lod in range(mesh.get_num_lods())]
        R.check(name + ' triangle counts', tris[:2] == [row['tris'], row['tris_lod1']], tris)
        if 'Run' in name:
            body = mesh.get_editor_property('body_setup')
            R.check(name + ' one UCX box', len(body.get_editor_property('agg_geom').get_editor_property('convex_elems')) == 1)
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        R.check(name + ' saved', E.save_loaded_asset(mesh))
    # gavlen er usymmetrisk: kortholderen skal ligge på Unreal -Y (Blender +Y) i modulens eget rom
    cap = E.load_asset(DEST + '/SM_CalicheLift_GondolaEndCap_B')
    box = cap.get_bounding_box()
    R.check('end cap faces Blender +Y (Unreal -Y)', abs(box.min.y + 33.0) < 0.5 and abs(box.max.y) < 0.5, [box.min.y, box.max.y])
    R.report['status'] = 'PASS'
    R.flush()


main()
