"""Import the Caliche tube fixture family (model lift E) with the project's measured FBX/PBR recipe.

NOT RUN YET (7 Dec 2026): written by the modelling agent, who may not start Unreal. Run it under the engine lock
(r.motor), UnrealEditor-Cmd -run=pythonscript -script=<this file> -unattended -NullRHI.

Writes only /Game/CalicheService/Lift/TubeFixture. The lamps' glass slots (M_InTube, M_InTubeDead, M_InTubeFlicker)
get no material here: they are the game's own tube materials, and the integration puts gasInsideTubes' instances
on them so StepExposure, UpdateLit and StepPhoto keep driving the glow.
"""
import json
import os
from pathlib import Path
import sys
import traceback

import unreal

HERE = Path(__file__).resolve().parent
SOURCE = (Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))) / 'tube_fixture' / 'out').resolve()  # felles regel for alle seks (lift/import_lift.py)
DEST = '/Game/CalicheService/Lift/TubeFixture'
# name: size in cm after import (X along the fixture, Y across, Z up), from measure.json
MESHES = {
    'SM_CalicheLift_TubeStrip': (124.3, 13.0, 8.75),
    'SM_CalicheLift_TubeWrap': (124.3, 16.0, 10.4),
    'SM_CalicheLift_TubeLamp': (114.4, 3.8, 3.8),
    'SM_CalicheLift_TubeLampDead': (114.4, 3.8, 3.8),
    'SM_CalicheLift_TubeLampFlicker': (114.4, 3.8, 3.8),
}
sys.path.insert(0, str(HERE.parents[2] / 'fieldintegration'))
import import_recipe as R

R.REPORT = SOURCE / 'native-import.json'
R.report = {'status': 'RUNNING', 'engine': unreal.SystemLibrary.get_engine_version(), 'source': str(SOURCE),
            'destination': DEST, 'checks': [], 'meshes': []}
E = R.E

try:
    R.flush()
    R.check('source directory', SOURCE.is_dir(), str(SOURCE))
    rows = json.loads((HERE / 'materials.json').read_text())
    mats = {}
    for row in rows:
        R.check(row['name'] + ' normal map is DirectX, as the recipe takes it', row.get('normal_convention') == 'DirectX')
        mats[row['name']] = R.material(row, DEST + '/Materials', SOURCE)
        R.check(row['name'] + ' saved', E.save_loaded_asset(mats[row['name']]))
    for name, size in MESHES.items():
        path = SOURCE / (name + '.fbx')
        R.check(name + ' source', path.is_file(), str(path))
        mesh = R.import_mesh(path, DEST)
        slots = [str(slot.get_editor_property('material_slot_name')) for slot in mesh.get_editor_property('static_materials')]
        for index, slot in enumerate(slots):
            if slot in mats:
                mesh.set_material(index, mats[slot])
        R.check(name + ' has its own slot', 'M_CalicheLift_Tube' in slots, slots)
        if 'Lamp' in name:
            R.check(name + ' glass slot first and named for the game', slots[0].startswith('M_InTube'), slots)
        lo, hi = R.lod_box(mesh, 0)
        got = [hi[k] - lo[k] for k in range(3)]
        R.check(name + ' size in cm', all(abs(got[k] - size[k]) < 0.5 for k in range(3)), {'got': got, 'want': size})
        if 'Lamp' not in name:
            R.check(name + ' hangs from its pivot (top at 0)', abs(hi[2]) < 0.2, hi)
        settings = mesh.get_editor_property('nanite_settings'); settings.enabled = False
        mesh.set_editor_property('nanite_settings', settings)
        R.check(name + ' saved', E.save_loaded_asset(mesh))
        R.report['meshes'].append({'name': name, 'slots': slots, 'size_cm': got, 'min_cm': lo, 'max_cm': hi})
    R.report['status'] = 'PASS'
    R.flush()
except Exception:
    R.report['status'] = 'FAIL'
    R.report['error'] = traceback.format_exc()
    R.flush()
    raise
