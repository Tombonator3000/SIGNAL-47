#!/usr/bin/env python3
"""Import the slope plants (import_slopeplants.py) under the shared production lease and idle guard. Never stops anything.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run_import_slopeplants.py --root <build_plants.py --out> \
        --project <unreal/Signal47> [--data <bake_slopeplants.py --out>] --apply

--data copies slope_plants.bin and slope_plants.json into <project>/Content/FreeformTerrain first (no engine needed for that part;
they are committed through Git LFS like relief.bin). Without --apply it only prints what it would run.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import sys
import time

HERE = Path(__file__).resolve().parent


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, required=True)
    ap.add_argument('--project', type=Path, default=HERE.parent.parent)
    ap.add_argument('--data', type=Path, default=None)
    ap.add_argument('--apply', action='store_true')
    args = ap.parse_args()
    project = args.project.resolve()
    root = args.root.resolve()
    output = root / 'report' / ('ue-slopeplants-%s' % time.strftime('%Y%m%d-%H%M%S'))
    engine = Path(os.environ.get('UE_ROOT', str(Path.home() / '.local/opt/UnrealEngine-5.8.4')))
    editor = engine / 'Engine/Binaries/Linux/UnrealEditor-Cmd'
    # (the legacy FBX importer: authored LODs and vertex colours as Tools/desertplants and Tools/calichenature import them)
    command = [str(editor), str(project / 'Signal47.uproject'), '-run=pythonscript', '-script=' + str(HERE / 'import_slopeplants.py'),
               '-unattended', '-nop4', '-nosplash', '-NullRHI', '-NoSound', '-UserDir=' + str(output / 'profile'),
               '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0']
    print(json.dumps({'command': command, 'report': str(output / 'import.json'), 'data': str(args.data) if args.data else None, 'apply': args.apply}, indent=1))
    if not args.apply:
        return 0
    if args.data:
        dest = project / 'Content' / 'FreeformTerrain'
        for name in ('slope_plants.bin', 'slope_plants.json'):
            shutil.copy2(args.data / name, dest / name)
            print('copied', dest / name)
    if shutil.disk_usage(project).free < 102_000_000_000:
        raise RuntimeError('The import must leave the 100 GB disk reserve')
    sys.path.insert(0, str(project / 'Scripts'))
    from production_lease import HeavyReservation
    from unreal_guard import run_owned
    report = output / 'import.json'
    with HeavyReservation('SLOPEPLANTS import') as lease:
        output.mkdir(parents=True)
        env = os.environ.copy()
        env.pop('S47_INSTALLED_GAME_GRACE', None)
        env.update(lease.environment())
        os.environ.update(lease.environment())
        env.update(S47_SP_APPLY='1', S47_SP_ROOT=str(root), S47_SP_REPORT=str(report))
        result = run_owned(command, output / 'editor.log', timeout=3600, env=env, cwd=project)
        (output / 'process.json').write_text(json.dumps(result, indent=1) + '\n')
        data = json.loads(report.read_text()) if report.exists() else {}
    print(json.dumps({'returncode': result.get('returncode'), 'stop_reason': result.get('stop_reason'), 'status': data.get('status'), 'error': data.get('error'),
                      'meshes': {k: v.get('triangles') for k, v in data.get('meshes', {}).items()}}, indent=1))
    return 0 if result['returncode'] == 0 and not result['stop_reason'] and data.get('status') == 'PASS_SLOPEPLANTS' else 1


if __name__ == '__main__':
    sys.exit(main())
