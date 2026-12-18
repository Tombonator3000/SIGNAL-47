"""Run via q.py and systemd-run from the repository root. Never writes the input variant."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

P = Path(__file__).resolve().parents[2]
ROOT = P.parents[1]
C = P / 'Content'
REPORT = P / 'Saved/UE59/AP1'
EDITOR = Path.home() / '.local/opt/UnrealEngine-5.9.0/Engine/Binaries/Linux/UnrealEditor'
SCRIPT = Path(__file__).with_name('county_landing.py')
sys.path.insert(0, str(P / 'Scripts'))
from production_lease import HeavyReservation
import unreal_guard as guard


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def files(folder):
    return {p.relative_to(folder).as_posix(): sha(p) for p in folder.rglob('*') if p.is_file()}


def write(path, value):
    with path.open('x') as stream:
        json.dump(value, stream, indent=1, sort_keys=True)


def protect():
    result = {}
    for line in (ROOT / 'Docs/Migrering-5.9/Original.sha256').read_text().splitlines():
        if line.endswith('.umap'):
            expected, key = line.split(maxsplit=1)
            assert sha(P / key) == expected
            result[key] = expected
    assert len(result) == 6
    for k in ['Content/Editor/CalicheCounty_Editor.umap', 'Signal47.uproject',
              'Config/DefaultEngine.ini', 'Binaries/Linux/libUnrealEditor-Signal47.so']:
        result[k] = sha(P / k)
    for folder in [P / 'Saved/SaveGames', Path.home() / 'Games/Signal47/Linux/Signal47/Saved/SaveGames']:
        result[str(folder)] = files(folder)
    for k in ['SM_CalicheLift_SignPole.uasset','Materials/M_SignDigitLit.uasset']:
        result[k] = sha(C / 'CalicheService/Lift/StationSigns' / k)
    return result


def main():
    if not __debug__ or not sys.flags.isolated or not sys.dont_write_bytecode:
        raise RuntimeError('Use python3 -IB, with assertions enabled')
    assert ROOT == Path.cwd() == Path.home() / 'SIGNAL-47'
    phase, = sys.argv[1:]
    assert phase in ('move', 'signs', 'reopen', 'capture', 'viewport', 'editor')
    dest = C / 'Signal47/Maps/Caliche6B'
    stage = C / 'Caliche6B'
    out = REPORT / phase
    assert (phase == "editor" or not out.exists()) and out.resolve() == out and dest.resolve() == dest
    assert not stage.exists() and not stage.is_symlink()
    assert (not dest.exists()) == (phase == 'move')
    assert not (Path.home() / 'scratch-bm/mergegate/DELIVERING').exists()
    assert subprocess.run(['pgrep', '-x', 'moonlight'], capture_output=True).returncode == 1
    assert shutil.disk_usage(P).free > 110_000_000_000
    group, = [s[3:] for s in Path('/proc/self/cgroup').read_text().splitlines() if s.startswith('0::/')]
    cg = Path('/sys/fs/cgroup') / group.lstrip('/')
    assert int((cg / 'memory.max').read_text()) == 13 * 1024**3 and int((cg / 'memory.swap.max').read_text()) == 0
    cache = Path.home() / '.cache/s47-night15-ue59/ddc'
    assert cache.is_dir() and cache.resolve() == cache
    with HeavyReservation('E6B-AP1 ' + phase) as lease:
        os.environ.update(lease.environment())
        assert guard.require_idle()['performance_status'] == 'UNCONTENDED' and guard.available_gib() > 15
        if phase == 'editor':
            # Interactive authoring only. No capture, migration, unattended saves or expiry.
            assert (dest / 'Caliche_E.umap').is_file()
            out.mkdir(mode=0o700, parents=True, exist_ok=True)
            subprocess.run([str(EDITOR), str(P / 'Signal47.uproject'), '/Game/Signal47/Maps/Caliche6B/Caliche_E',
                            '-vulkan', '-NoAutoReimport', '-NoRestoreOpenAssetTabs', '-NoLoadLayout',
                            '-LocalDataCachePath=' + str(cache), '-UserDir=' + str(out / 'profile') + '/',
                            '-ExecCmds=ShowFlag.Lighting 0,ShowFlag.EyeAdaptation 0,ShowFlag.PostProcessing 0',
                            '-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=14'],
                           cwd=P, check=True)
            return
        before = protect()
        out.mkdir(mode=0o700, parents=True)
        if phase == 'move':
            source = Path(os.environ['S47_E13_SOURCE']).resolve()
            manifest = source / 'native13/closure/e13.sha'
            assert sha(manifest) == '3aec68bffdab7fb7f071477e0528fec1a3e650c9e866f584d61738821296dd3c'
            originals = {}
            for row in manifest.read_text().splitlines():
                expected, name = row.split()
                assert sha(source / name) == expected
                originals[str(Path(name).relative_to('strataE13/Caliche6B'))] = expected
            assert len(originals) == 15
            stage.mkdir()
            for name in originals:
                src = source / 'strataE13/Caliche6B' / name
                dst = stage / name
                dst.parent.mkdir(parents=True, exist_ok=True)
                subprocess.run(['cp', '--reflink=always', '--update=none', src, dst], check=True)
                assert not src.samefile(dst)
            assert files(stage) == originals
        elif phase == 'signs':
            originals = json.loads((REPORT / 'move/output.json').read_bytes())
            assert files(dest) == files(REPORT / 'move/before-signs') == originals
            base = Path(os.environ['S47_E13_SOURCE']) / 'worldRoads'
            for name, digest in [
                    ('inkstage2/Materials/M_SignDigitLit.uasset','d70911ab50e5cc8eb6c6919da60ac99c6254010ddcb52fad13e62e9b4f584c5a'),
                    ('pole12/overlay/SM_CalicheLift_SignPole.uasset','e9714c3d3406c75e62995ad84c10446dccc3aedc1c651c9fdde31a67a90b45ac')]:
                src = base / name
                assert sha(src) == digest
                key = 'Service/' + src.name
                assert not (dest / key).exists()
                subprocess.run(['cp', '--reflink=always', '--update=none', src, dest / key], check=True)
                originals[key] = digest
            assert files(dest) == originals
        else:
            originals = json.loads((REPORT / 'signs/output.json').read_bytes())
            assert files(dest) == originals
        write(out / 'inputs.json', originals)
        log = out / 'ue.log'
        args = [str(EDITOR), str(P / 'Signal47.uproject'), '/Engine/Maps/Entry',
                '-ExecutePythonScript=' + str(SCRIPT), '-NoAutoSave', '-NoLoadLayout',
                '-NoAutoReimport', '-NoRestoreOpenAssetTabs', '-vulkan', '-RenderOffscreen',
                '-NoCrashDialog', '-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=14',
                '-asyncstaticmeshcompilation=0', '-NoAssetRegistryCache', '-NoSound',
                '-LocalDataCachePath=' + str(cache), '-nop4', '-UserDir=' + str(out / 'profile') + '/',
                '-NoSplash', '-unattended', '-abslog=' + str(log)]
        write(out / 'plan.json', dict(cmd=args, inputs=before, script=sha(SCRIPT), launcher=sha(Path(__file__)),
                                     head=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()))
        os.environ.update(S47_COUNTY_REPORT=str(out), MIMALLOC_PURGE_DELAY='0')
        status = guard.run_owned(args, out / 'console', timeout=600, cwd=P)
        write(out / 'status.json', status)
        assert before == protect(), 'protected files changed'
        assert not status['contention'] and not status['stop_reason'] and status['performance_status'] == 'UNCONTENDED'
        assert status['returncode'] == 0, status['returncode']
        text = log.read_text(errors='replace')
        assert '5.9.0-61469031' in text and 'Log file closed' in text
        for error in (': Error:', 'Ensure condition failed', 'Vulkan device lost', 'Assertion failed',
                      'Fatal error', 'Script Error', 'Failed to load package', 'Failed to find object'):
            assert error not in text, error
        assert 'S47 COUNTY CHECK ' + phase + ' 1435' in text
        after = files(dest)
        assert set(after) == set(originals)
        if phase == 'move' and stage.exists():
            # Do not rely on redirectors in the next editor. Only quarantine our new scratch files.
            assert set(files(stage)) <= set(originals)
            stage.rename(out / 'redirects')
        if phase == 'signs':
            assert {k for k in originals if after[k] != originals[k]} <= {
                'Fuel/Caliche_Town.umap','Service/M_SignDigitLit.uasset','Service/SM_CalicheLift_SignPole.uasset'}
            assert after['Fuel/Caliche_Town.umap'] != originals['Fuel/Caliche_Town.umap']
        if phase in ('reopen', 'capture', 'viewport'):
            assert after == originals
        if phase == 'viewport':
            assert json.loads((out / 'viewport.json').read_bytes())['count'] == 3
        write(out / 'output.json', after)
        print(phase, status['wall_seconds'], sha(log))


if __name__ == '__main__':
    main()
