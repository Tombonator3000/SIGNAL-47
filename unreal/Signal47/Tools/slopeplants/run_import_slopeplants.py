#!/usr/bin/env python3
"""Import the slope plants (import_slopeplants.py) under the shared production lease and idle guard. Never stops anything.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run_import_slopeplants.py --root <build_plants.py --out> \
        --project <unreal/Signal47> [--data <bake_slopeplants.py --out>] --apply

--data copies slope_plants.bin and slope_plants.json into <project>/Content/FreeformTerrain only after success (no engine needed for that part;
they are committed through Git LFS like relief.bin). Without --apply it only prints what it would run.
"""
import argparse
import hashlib
import tempfile
import json
import os
from pathlib import Path
import shutil
import sys
import time

HERE = Path(__file__).resolve().parent


def digest(path):
    if not path.is_file() or path.is_symlink():
        raise RuntimeError('missing or unsafe data: ' + str(path))
    return hashlib.sha256(path.read_bytes()).hexdigest()


def data_plan(project, source):
    if not source:
        return {}
    dest = project / 'Content' / 'FreeformTerrain'
    if dest.resolve() != dest:
        raise RuntimeError('unexpected data destination')
    plan = {}
    for name in ('slope_plants.bin', 'slope_plants.json'):
        src, dst = source / name, dest / name
        want = digest(src)
        exists = os.path.lexists(dst)
        if exists and digest(dst) != want:
            raise RuntimeError('refusing to replace ' + str(dst))
        plan[dst] = (src, want, exists)
    return plan


def publish_data(project, source, plan):
    if not plan:
        return
    if data_plan(project, source) != plan:
        raise RuntimeError('data changed during import')
    # Stage and verify the complete pair, then link only absent names without replacement.
    # Keep the staging inodes until both final hashes match, for identity-safe rollback.
    with tempfile.TemporaryDirectory(dir=next(iter(plan)).parent, prefix='.s47-') as temp:
        stage = Path(temp)
        for dst, (src, _, _) in plan.items():
            shutil.copyfile(src, stage / dst.name)
        for dst, (_, want, _) in plan.items():
            if digest(stage / dst.name) != want:
                raise RuntimeError('bad copy: ' + dst.name)
        if data_plan(project, source) != plan:
            raise RuntimeError('data changed while staging')
        created = []
        try:
            for dst, (_, _, exists) in plan.items():
                if not exists:
                    created.append(dst)
                    os.link(stage / dst.name, dst)
            for dst, (src, want, _) in plan.items():
                if digest(dst) != want or digest(src) != want:
                    raise RuntimeError('data changed during publish: ' + dst.name)
        except BaseException:
            for dst in reversed(created):
                if (not dst.is_symlink() and dst.is_file() and dst.samefile(stage / dst.name)
                        and digest(dst) == plan[dst][1]):
                    dst.unlink()
            raise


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
    if shutil.disk_usage(project).free < 102_000_000_000:
        raise RuntimeError('The import must leave the 100 GB disk reserve')
    sys.path.insert(0, str(project / 'Scripts'))
    from production_lease import HeavyReservation
    from unreal_guard import run_owned
    report = output / 'import.json'
    with HeavyReservation('SLOPEPLANTS import') as lease:
        plan = data_plan(project, args.data)
        print("data SHA256", {dst.name: entry[1] for dst, entry in plan.items()}, flush=True)
        output.mkdir(parents=True)
        env = os.environ.copy()
        env.pop('S47_INSTALLED_GAME_GRACE', None)
        env.update(lease.environment())
        os.environ.update(lease.environment())
        env.update(S47_SP_APPLY='1', S47_SP_ROOT=str(root), S47_SP_REPORT=str(report))
        result = run_owned(command, output / 'editor.log', timeout=3600, env=env, cwd=project)
        (output / 'process.json').write_text(json.dumps(result, indent=1) + '\n')
        data = json.loads(report.read_text()) if report.exists() else {}
        if result['returncode'] == 0 and not result['stop_reason'] and data.get('status') == 'PASS_SLOPEPLANTS':
            publish_data(project, args.data, plan)
    print(json.dumps({'returncode': result.get('returncode'), 'stop_reason': result.get('stop_reason'), 'status': data.get('status'), 'error': data.get('error'),
                      'meshes': {k: v.get('triangles') for k, v in data.get('meshes', {}).items()}}, indent=1))
    return 0 if result['returncode'] == 0 and not result['stop_reason'] and data.get('status') == 'PASS_SLOPEPLANTS' else 1


if __name__ == '__main__':
    sys.exit(main())
