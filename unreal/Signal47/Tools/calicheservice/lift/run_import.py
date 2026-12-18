#!/usr/bin/env python3
"""MODEL-LIFT-20261207: the lift import in the editor, under the engine lock (pattern: ~/scratch-bm/caliche-d308/import.py).

  python3 run_import.py --project <unreal/Signal47 with Content> [--backyard DIR] [--only a,b] [--dry-run]

Runs import_lift.py (beside this file) in UnrealEditor -run=pythonscript, headless (-NullRHI), with Interchange's FBX path off.
The scripts and configs come from this file's tree; the uassets land in --project's Content (the checkout they are committed from).
--backyard is the folder prepare_backyard.py --lift wrote (default <out>/backyard). Log: <out>/import-unreal.log; summary:
<out>/import-summary.json. --dry-run prints the command and the environment and starts nothing.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
UE = Path('/home/tom/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor')

ap = argparse.ArgumentParser()
ap.add_argument('--project', required=True, help='the unreal/Signal47 folder whose Content receives the uassets')
ap.add_argument('--out', default=str(Path.home() / 'scratch-bm/night-20261207/lift'))
ap.add_argument('--backyard', default=None)
ap.add_argument('--only', default='')
ap.add_argument('--dry-run', action='store_true')
a = ap.parse_args()
project = Path(a.project).expanduser().resolve()
out = Path(a.out).expanduser().resolve()
backyard = Path(a.backyard).expanduser().resolve() if a.backyard else out / 'backyard'
assert (project / 'Signal47.uproject').is_file(), project
assert (project / 'Content').is_dir(), 'no Content in ' + str(project)
cmd = [str(UE), str(project / 'Signal47.uproject'), '-run=pythonscript', '-script=' + str(HERE / 'import_lift.py'),
       '-unattended', '-NullRHI', '-NoSound', '-nosplash', '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0',
       '-abslog=' + str(out / 'import-unreal.log'), '-UserDir=' + str(out / 'import-profile')]
extra = {'S47_LIFT_OUT': str(out), 'S47_LIFT_ONLY': a.only, 'S47_LIFT_SUMMARY': str(out / 'import-summary.json')}
if (backyard / 'SM_CalicheBackyard_Lift.fbx').is_file():
    extra['S47_CALICHE_DOOR_FBX'] = str(backyard)
else:
    print('run_import: no ' + str(backyard / 'SM_CalicheBackyard_Lift.fbx') + ': the stripped station is not imported', flush=True)
if a.dry_run:
    print(' '.join(cmd)); print(extra); sys.exit(0)
sys.path.insert(0, str(Path.home() / 'scratch-bm/dead-air-300'))
from release import r  # noqa: E402
with r.motor('Caliche model lift import') as env:
    env.update(extra)
    subprocess.run(cmd, env=env, cwd=project, check=True)
print(Path(out / 'import-summary.json').read_text())
