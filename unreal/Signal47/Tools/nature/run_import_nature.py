#!/usr/bin/env python3
"""Import /Game/Nature (import_nature.py) under the shared production lease and idle guard. Never stops anything.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run_import_nature.py --root <bake_height.py --out> \
        --rock-json <freeformterrain>/range/range_rock.json [--ff-tools <Tools/freeformterrain>] [--mesa-tools <Tools/mesas>] --apply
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
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', type=Path, required=True)
    ap.add_argument('--project', type=Path, default=HERE.parent.parent)
    ap.add_argument('--rock-json', type=Path, required=True)
    ap.add_argument('--ff-tools', type=Path, default=None, help='Tools/freeformterrain, if not beside this folder')
    ap.add_argument('--mesa-tools', type=Path, default=None, help='Tools/mesas, if not beside this folder')
    ap.add_argument('--range-root', type=Path, default=None, help='sharpen_range.py out as mesh/ and range/ (the sharpened range); else none')
    ap.add_argument('--materials-only', action='store_true', help='the two materials (and the creosote atlas) on what /Game/Nature has already')
    ap.add_argument('--apply', action='store_true')
    args = ap.parse_args()
    project = args.project.resolve()
    sys.path.insert(0, str(project / 'Scripts'))
    from production_lease import HeavyReservation
    from unreal_guard import run_owned
    root = args.root.resolve()
    output = root / 'report' / ('ue-nature-%s' % time.strftime('%Y%m%d-%H%M%S'))
    engine = Path(os.environ.get('UE_ROOT', str(Path.home() / '.local/opt/UnrealEngine-5.8.4')))
    editor = engine / 'Engine/Binaries/Linux/UnrealEditor-Cmd'
    command = [str(editor), str(project / 'Signal47.uproject'), '-run=pythonscript', '-script=' + str(HERE / 'import_nature.py'),
               '-unattended', '-nop4', '-nosplash', '-NullRHI', '-NoSound', '-UserDir=' + str(output / 'profile')]
    print(json.dumps({'command': command, 'report': str(output / 'import.json'), 'apply': args.apply}, indent=1))
    if not args.apply:
        return 0
    if shutil.disk_usage(project).free < 102_000_000_000:
        raise RuntimeError('The import must leave the 100 GB disk reserve')
    report = output / 'import.json'
    with HeavyReservation('NATURE import') as lease:
        output.mkdir(parents=True)
        env = os.environ.copy()
        env.pop('S47_INSTALLED_GAME_GRACE', None)
        env.update(lease.environment())
        os.environ.update(lease.environment())
        env.update(S47_NATURE_APPLY='1', S47_NATURE_ROOT=str(root), S47_NATURE_REPORT=str(report), S47_MESA_ROCK_JSON=str(args.rock_json),
                   PYTHONDONTWRITEBYTECODE='1')
        if args.ff_tools:
            env['S47_FF_TOOLS'] = str(args.ff_tools)
        if args.range_root:
            env['S47_NATURE_RANGE'] = str(args.range_root.resolve())
        if args.materials_only:
            env['S47_NATURE_MATONLY'] = '1'
        if args.mesa_tools:
            env['S47_MESA_TOOLS'] = str(args.mesa_tools)
        result = run_owned(command, output / 'editor.log', timeout=3600, env=env, cwd=project)
        (output / 'process.json').write_text(json.dumps(result, indent=1) + '\n')
        data = json.loads(report.read_text()) if report.exists() else {}
    print(json.dumps({'returncode': result.get('returncode'), 'stop_reason': result.get('stop_reason'), 'status': data.get('status'), 'error': data.get('error')}, indent=1))
    return 0 if result['returncode'] == 0 and not result['stop_reason'] and data.get('status') == 'PASS_NATURE' else 1


if __name__ == '__main__':
    sys.exit(main())
