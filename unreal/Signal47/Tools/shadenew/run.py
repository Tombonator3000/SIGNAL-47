#!/usr/bin/env python3
"""SHADE-NEW-20261203: Tom's V2 Shadow Man, under the shared reservation and idle guard (as Tools/triponew/run.py). Never stops anything.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run.py prepare [-- extra prepare.py args, e.g. --uv keep]
    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run.py preview      # grey Workbench shots into previews/
    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run.py import

prepare: Blender, CPU, no render (prepare.py) into S47_SHADE_DIR (default ~/scratch-bm/shade-new-20261203).
import:  UnrealEditor-Cmd -run=pythonscript import_shade.py against the main project (S47_PROJECT; /Game/Licensed lies outside
         Git and only in the main copy, as for every TripoNPC figure), legacy FBX; the importer's own checks decide PASS.
"""
import json
import os
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / 'Scripts'))
from production_lease import HeavyReservation  # noqa: E402
from unreal_guard import run_owned  # noqa: E402

ROOT = Path(os.environ.get('S47_SHADE_DIR', Path.home() / 'scratch-bm/shade-new-20261203'))
PROJECT = Path(os.environ.get('S47_PROJECT', Path.home() / 'SIGNAL-47/unreal/Signal47'))


def main():
    job = sys.argv[1] if len(sys.argv) > 1 else ''
    rest = sys.argv[2:]
    if rest[:1] == ['--']:
        rest = rest[1:]
    logs = ROOT / 'logs'
    logs.mkdir(parents=True, exist_ok=True)
    env_extra = {'S47_SHADE_DIR': str(ROOT)}
    if job == 'prepare':
        command = ['blender', '-b', '-t', '4', '--python-exit-code', '1', '--python', str(HERE / 'prepare.py'), '--',
                   '--out', str(ROOT), *rest]
        timeout = 3600
    elif job == 'preview':
        command = ['blender', '-b', '-t', '4', '--python-exit-code', '1', '--python', str(HERE / 'preview.py'), '--', '--dir', str(ROOT), *rest]
        timeout = 900
    elif job == 'import':
        engine = Path(os.environ.get('UE_ROOT', str(Path.home() / '.local/opt/UnrealEngine-5.8.4')))
        command = [str(engine / 'Engine/Binaries/Linux/UnrealEditor-Cmd'), str(PROJECT / 'Signal47.uproject'), '-run=pythonscript',
                   '-script=' + str(HERE / 'import_shade.py'), '-unattended', '-nop4', '-nosplash', '-NullRHI', '-NoSound',
                   '-UserDir=' + str(logs / 'ue-profile'), '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0']
        env_extra['S47_FIELD_REPORT'] = str(logs / 'import-report.json')
        timeout = 3600
    else:
        raise SystemExit('usage: run.py prepare|preview|import')
    with HeavyReservation('ShadeNew: ' + job) as lease:
        os.environ.update(lease.environment())
        env = dict(os.environ, OMP_NUM_THREADS='4', OPENBLAS_NUM_THREADS='4', PYTHONDONTWRITEBYTECODE='1', **env_extra)
        env.pop('S47_INSTALLED_GAME_GRACE', None)
        log = logs / (job + '-' + time.strftime('%H%M%S') + '.log')
        result = run_owned(command, log, timeout=timeout, cwd=str(HERE), env=env)
    print(json.dumps({'job': job, 'returncode': result['returncode'], 'seconds': round(result['wall_seconds']),
                      'stop_reason': result['stop_reason'], 'log': str(log)}))
    return 0 if result['returncode'] == 0 and not result['stop_reason'] else 1


if __name__ == '__main__':
    sys.exit(main())
