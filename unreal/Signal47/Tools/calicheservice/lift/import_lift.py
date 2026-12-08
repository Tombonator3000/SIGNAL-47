"""MODEL-LIFT-20261207: one import for the modelled objects (wave 1: six; wave 2, 8 Dec: goods, doors, canopy, pump_island) and the
stripped station (runs inside the editor).

  UnrealEditor <project>/Signal47.uproject -run=pythonscript -script=<this file> -unattended -NullRHI -NoSound -nosplash
      "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0"
  (run_import.py beside this file does that under the engine lock; nobody runs it by hand.)

Environment:
  S47_LIFT_OUT          the agents' output root (default ~/scratch-bm/night-20261207/lift): <root>/<name>/out holds each object's
                        FBX and textures
  S47_CALICHE_DOOR_FBX  the folder prepare_backyard.py --lift wrote to (SM_CalicheBackyard_Lift.fbx, ..._NoRegularPump_Lift.fbx,
                        SM_CalicheOld_<Part>.fbx); unset: the stripped station is not imported (the baked four stay inactive)
  S47_LIFT_ONLY         comma-separated names to import (checkout_kit,counter,gondola,cooler_wall,tube_fixture,yard_bin,goods,doors,
                        canopy,pump_island,car_lift,lockers,exit_light,time_clock,soda_machine,ice_box,janitor_kit,bay_kit,neon_signs,
                        storefront,station_signs,backyard);
                        empty: all
  S47_LIFT_SUMMARY      where the summary goes (default <root>/import-summary.json)

One convention for all six (reconciled from the agents' READMEs 7-8 Dec): materials.json is a list of import_recipe.material() rows;
textures are T_CalicheLift_<Set>_BC/_N_DX/_R/_M.png in the object's out folder; the normal map is the DirectX one (_N_DX: the recipe
sets flip_green_channel False and says DirectX; _N.png is the OpenGL copy for Blender), normal_strength 1.0; meshes go to
/Game/CalicheService/Lift/<Folder>, their materials and textures to <Folder>/Materials; Nanite off; LOD1 through the recipe's
import_lod_same_frame; each object writes <out>/native-import.json. Each object runs on its own: one failing is reported and the
others still import. Interchange's FBX path is switched off while it runs (as import_backyard.py does), so the recipe's FbxFactory
options and its measured +90 degree rotation apply.
"""
import json
import os
import runpy
import time
import traceback
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
ROOT = Path(os.path.expanduser(os.environ.get('S47_LIFT_OUT', '~/scratch-bm/night-20261207/lift'))).resolve()
ORDER = ('checkout_kit', 'counter', 'gondola', 'cooler_wall', 'tube_fixture', 'yard_bin', 'goods', 'doors', 'canopy', 'pump_island',
         # wave 5 (8 Dec, MODELS5): the car lift, lockers, exit lights, time clock, soda machine, ice box and janitor kit
         'car_lift', 'lockers', 'exit_light', 'time_clock', 'soda_machine', 'ice_box', 'janitor_kit', 'bay_kit',
         # wave 6 (8 Dec, SIGNS): the neon signs, the shop front, the station's signs (their old parts come with backyard's strip pass)
         'neon_signs', 'storefront', 'station_signs', 'backyard')
ONLY = [n for n in os.environ.get('S47_LIFT_ONLY', '').split(',') if n]
SUMMARY = Path(os.environ.get('S47_LIFT_SUMMARY', str(ROOT / 'import-summary.json')))

summary = {'started': time.strftime('%Y-%m-%dT%H:%M:%S'), 'root': str(ROOT), 'results': {}}


def write():
    SUMMARY.parent.mkdir(parents=True, exist_ok=True)
    SUMMARY.write_text(json.dumps(summary, indent=1) + '\n')


switch = 'Interchange.FeatureFlags.Import.FBX'
previous = unreal.SystemLibrary.get_console_variable_int_value(switch)
try:
    unreal.SystemLibrary.execute_console_command(None, switch + ' 0')
    for name in ORDER:
        if ONLY and name not in ONLY:
            continue
        began = time.time()
        try:
            if name == 'backyard':
                door = os.environ.get('S47_CALICHE_DOOR_FBX')
                if not door:
                    summary['results'][name] = {'status': 'SKIPPED', 'why': 'S47_CALICHE_DOOR_FBX not set'}
                    unreal.log('S47 LIFT IMPORT backyard: SKIPPED (no S47_CALICHE_DOOR_FBX)')
                    continue
                os.environ['S47_CALICHE_LIFT'] = '1'
                runpy.run_path(str(HERE.parent / 'import_backyard.py'), run_name='__main__')
            else:
                runpy.run_path(str(HERE / name / ('import_' + name + '.py')), run_name='__main__')
            summary['results'][name] = {'status': 'PASS', 'seconds': round(time.time() - began, 1)}
            unreal.log('S47 LIFT IMPORT %s: PASS (%.0f s)' % (name, time.time() - began))
        except BaseException:  # an assertion or a failed recipe check: report and go on with the next object
            summary['results'][name] = {'status': 'FAIL', 'seconds': round(time.time() - began, 1), 'error': traceback.format_exc()}
            unreal.log_error('S47 LIFT IMPORT %s: FAIL\n%s' % (name, traceback.format_exc()))
        write()
finally:
    unreal.SystemLibrary.execute_console_command(None, switch + ' ' + str(previous))
    summary['finished'] = time.strftime('%Y-%m-%dT%H:%M:%S')
    failed = [n for n, r in summary['results'].items() if r['status'] == 'FAIL']
    summary['status'] = 'FAIL' if failed else 'PASS'
    write()
    unreal.log('S47 LIFT IMPORT DONE: %s%s; summary %s' % (summary['status'], (' (' + ', '.join(failed) + ')') if failed else '', SUMMARY))
