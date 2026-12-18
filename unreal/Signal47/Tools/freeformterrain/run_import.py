#!/usr/bin/env python3
"""Stage Freeform terrain under the production lease. Never install into Content.

With --only Road or --only Saro, keep the existing material and stage one pair.
A full import requires an empty target. Review report/ue-*/Candidate, then reopen
in isolation and verify material, collision and matching site data before installation.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 run_import.py --root <freeformterrain> --only Road --apply
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sys
import time

HERE = Path(__file__).resolve().parent
MATERIAL = 'M_S47_FreeformGround.uasset'
TABLE = ('relief.bin', 'relief.json')
TEXTURES = tuple('T_FF_' + name for name in
                 'Stones_D Stones_N Patch_D Noise Field Gravel_D Gravel_N Crust_D Crust_N Grit'.split())


def candidates(only):
    if only not in ('', 'Road', 'Saro'):
        raise ValueError('Choose Road, Saro or a full staging run')
    if only:
        name = 'SM_FF_Ground_' + only
        return (name + '_Col.uasset', name + '.uasset')
    return (candidates('Road') + candidates('Saro') + (MATERIAL,)
            + tuple(t + '.uasset' for t in TEXTURES) + TABLE)


def regular(path):
    if path.resolve(strict=True) != path or not path.is_file() or not path.stat().st_size:
        raise ValueError('Unexpected file: ' + str(path))
    return path


def digest(path):
    with regular(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def site_record(folder):
    site = folder / 'site_ground.json'
    return {str(site): digest(site) if os.path.lexists(site) else 'absent'}


def live(terrain, only):
    if terrain.resolve() != terrain:
        raise ValueError('Unexpected terrain symlink')
    if not only:
        if os.path.lexists(terrain) and (not terrain.is_dir() or any(terrain.iterdir())):
            raise RuntimeError('Full staging requires an empty target. Stage a pair with --only.')
        return site_record(terrain)
    before = {str(terrain / n): digest(terrain / n) for n in (*candidates(only), MATERIAL)}
    return before | site_record(terrain)


def inputs(root, only):
    files = [root / 'mesh' / Path(n).with_suffix('.glb') for n in candidates(only) if n.startswith('SM_')]
    if not only:
        files.extend(root / 'textures/out' / (name + '.png') for name in TEXTURES)
        files.extend(root / name for name in TABLE)
    sources = {str(p): digest(p) for p in files}
    # The Road draft and live metadata are separate witnesses. Neither is installed or inferred.
    if only != 'Saro':
        sources.update(site_record(root))
    return sources


def children(folder):
    entries = sorted(folder.iterdir())
    for path in entries:
        if path.resolve(strict=True) != path or not (path.is_dir() or path.is_file()):
            raise ValueError('Unexpected Content entry: ' + str(path))
    return entries


def stage(command, project, output, only):
    content = project / 'Content'
    terrain = content / 'FreeformTerrain'
    files = candidates(only)
    if (output.resolve() != output or output.is_relative_to(project) or output.is_relative_to('/tmp')
            or output.is_relative_to(Path.home()/'.config/Epic/UnrealEngine') or os.path.lexists(output)):
        raise ValueError('Use fresh private output outside the project, engine settings and /tmp')
    before = live(terrain, only)
    # Preserve the real package names. The only persistent writable mount is new output.
    cmd = ['bwrap', '--die-with-parent', '--ro-bind', '/', '/', '--dev', '/dev', '--proc', '/proc',
           '--unshare-net', '--ro-bind', project, project, '--bind', output, output,
           '--ro-bind', content, output / 'OriginalContent']
    for path, mb in [('/tmp', 2200), (Path.home()/'.config/Epic/UnrealEngine', 32),
                     (project/'Intermediate', 384), (project/'Saved', 512), (project/'DerivedDataCache', 64),
                     (content, 2), (terrain, 768)]:
        cmd.extend(['--size', str(mb * 1048576), '--tmpfs', path])
        if path == content:
            for p in children(content):
                if p != terrain:
                    cmd.extend(['--ro-bind', p, p])
    if only:
        for p in children(terrain):
            if p.name not in files:
                cmd.extend(['--ro-bind', p, p])
    cmd.extend(['--chdir', project, '--', *command, '-NoAssetRegistryCache', '-asyncstaticmeshcompilation=0',
                '-DDC=(Local)', '-LocalDataCachePath=/tmp/ddc'])
    return list(map(str, cmd)), before


def check_mounts(content, output, only):
    # Called before any import or report write, also on a direct PythonScript invocation.
    mounts = {}
    for line in Path('/proc/self/mountinfo').read_text().splitlines():
        left, _, right = line.partition(' - ')
        path = re.sub(r'\\([0-7]{3})', lambda m: chr(int(m[1], 8)), left.split()[4])
        mounts[Path(path)] = right.split()[0]

    def check(path, readonly, private=False):
        if (path.resolve(strict=True) != path or path not in mounts
                or bool(os.statvfs(path).f_flag & os.ST_RDONLY) != readonly
                or (private and mounts[path] != 'tmpfs')):
            raise RuntimeError('Unprotected mount: ' + str(path))

    original = output / 'OriginalContent'
    terrain = content / 'FreeformTerrain'
    check(content.parent, True)
    check(output, False)
    check(original, True)
    for p in (Path('/tmp'), Path.home()/'.config/Epic/UnrealEngine', content, terrain):
        check(p, False, True)
    for old, new, masked in [(original, content, {terrain.name}),
                             (original / terrain.name, terrain, set(candidates(only)) if only else set())]:
        expected = {p.name for p in children(old)} - masked if old.exists() else set()
        actual = {p.name for p in children(new) if p != terrain}
        if actual != expected:
            raise RuntimeError('Unexpected staging contents: ' + str(new))
        for name in expected:
            check(new / name, True)
            if not (new / name).samefile(old / name):
                raise RuntimeError('Changed neighbour: ' + name)
    if not only and any(terrain.iterdir()):
        raise RuntimeError('Full staging requires an empty target')


def validate_pair(visual, meshes):
    """Check the two loaded objects together. Never treat a fallback LOD as the collision surface."""
    if visual not in ('SM_FF_Ground_Road', 'SM_FF_Ground_Saro'):
        raise ValueError('Unexpected ground pair ' + visual)

    def asset(name):
        return '/Game/FreeformTerrain/' + name + '.' + name

    for name in (visual, visual + '_Col'):
        record = meshes[name]
        drawn = name == visual
        if (record['path'] != asset(name) or record['slots'] != [asset(Path(MATERIAL).stem)]
                or record['collision_mesh'] != (asset(visual + '_Col') if drawn else None)
                or record['complex'] is not True or record['nanite'] is not drawn
                or record['uv_channels'] != 2 or record['generate_lightmap_uvs']
                or record['lod_count'] != 1 or record['source_vertices'] <= 0 or record['source_triangles'] <= 0
                or record['has_vertex_colors'] is not True or 'vertex_color_read_error' in record
                or record.get('vertex_color_stats', {}).get('n') != record['source_vertices']
                or 'uv_read_error' in record or not record['vertex_samples']
                or any(len(row) != 5 or len(row[3]) != 2 or len(row[4]) != 2 for row in record['vertex_samples'])):
            raise ValueError('Check terrain material, geometry and complex collision before export: ' + name)


def export_candidate(root, output, terrain, only):
    candidate = output / 'Candidate'
    candidate.mkdir()
    for name in candidates(only):
        src = regular((root if name in TABLE else terrain) / name)
        with src.open('rb') as old, (candidate / name).open('xb') as new:
            shutil.copyfileobj(old, new)


def hashes(output, only):
    candidate = output / 'Candidate'
    names = candidates(only)
    if candidate.resolve(strict=True) != candidate or {p.name for p in children(candidate)} != set(names):
        raise RuntimeError('Incorrect candidate file set')
    return {name: digest(candidate / name) for name in names}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', type=Path, required=True)
    ap.add_argument('--project', type=Path, default=Path.home() / 'SIGNAL-47/unreal/Signal47')
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--only', default='', choices=('Road', 'Saro'), help='stage a pair using the live material')
    args = ap.parse_args()
    project = args.project.absolute()
    root = args.root.absolute()
    if any(p.resolve(strict=True) != p for p in (project, root)):
        raise ValueError('Use canonical project and input paths')
    sys.path.insert(0, str(project / 'Scripts'))
    from production_lease import HeavyReservation
    from unreal_guard import run_owned
    output = root / 'report' / ('ue-%s' % time.strftime('%Y%m%d-%H%M%S'))
    engine = Path(os.environ.get('UE_ROOT', str(Path.home() / '.local/opt/UnrealEngine-5.8.4')))
    editor = engine / 'Engine/Binaries/Linux/UnrealEditor-Cmd'
    command = [str(editor), str(project / 'Signal47.uproject'), '-run=pythonscript', '-script=' + str(HERE / 'import_terrain.py'),
               '-unattended', '-nop4', '-nosplash', '-NullRHI', '-NoSound', '-UserDir=/tmp/' + output.name,
               '-EnablePlugins=GeometryScripting,ProceduralMeshComponent', '-abslog=' + str(output / 'engine.log')]
    dest = project / 'Content/FreeformTerrain'
    command, before = stage(command, project, output, args.only)
    sources = inputs(root, args.only)
    report = output / 'import.json'
    print(json.dumps({'command': command, 'report': str(report), 'apply': args.apply}, indent=1))
    if not args.apply:
        return 0
    with HeavyReservation('FREEFORM terrain import') as lease:
        if min(shutil.disk_usage(p).free for p in (project, root)) < 110_000_000_000:
            raise RuntimeError('The import must leave the 100 GB disk reserve')
        if output.resolve() != output:
            raise RuntimeError('Changed output')
        output.mkdir(mode=0o700, parents=True)
        if output.resolve(strict=True) != output:
            raise RuntimeError('Unsafe report directory')
        (output / 'OriginalContent').mkdir()
        env = os.environ.copy()
        env.pop('S47_INSTALLED_GAME_GRACE', None)
        env.update(lease.environment())
        os.environ.update(lease.environment())
        env.update(S47_FF_APPLY='1', S47_FF_ROOT=str(root), S47_FF_REPORT=str(report), S47_FF_ONLY=args.only,
                   TMPDIR='/tmp', PYTHONDONTWRITEBYTECODE='1')
        result = run_owned(command, output / 'editor.log', timeout=5400, env=env, cwd=project)
        with (output / 'process.json').open('x') as witness:
            json.dump(result, witness, indent=1)
        if live(dest, args.only) != before or inputs(root, args.only) != sources:
            raise RuntimeError('Live terrain or inputs changed during staging')
        data = json.loads(regular(report).read_text()) if report.exists() else {}
        if result['returncode'] or result['stop_reason'] or result['contention'] or data.get('status') != 'STAGED':
            print(data.get('error', 'Staging failed'), file=sys.stderr)
            return 1
        staged = hashes(output, args.only)
        if not args.only and any(staged[n] != sources[str(root/n)] for n in TABLE):
            raise RuntimeError('Changed relief table')
        with (output / 'staged.json').open('x') as witness:
            json.dump(dict(before=before, sources=sources, candidates=staged), witness, indent=2)
        print('STAGED ONLY', output / 'Candidate')
        return 0


if __name__ == '__main__':
    sys.exit(main())
