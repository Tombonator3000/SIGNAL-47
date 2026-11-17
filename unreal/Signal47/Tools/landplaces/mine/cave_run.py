# cave_run.py survey|materials   the editor's python (cave_import.py) on the project that holds Content/Rocket/MineCave, behind the
# machine's reservation (as Tools/landplaces/run.py import). Through the queue:
#   python3 ~/.claude/skills/signal47-nattskift/scripts/q.py python3 Tools/landplaces/mine/cave_run.py survey
# S47_CAVE_PROJECT: the project (default the main checkout, where the Cosmos files lie, git-ignored); S47_CAVE_WORK: the report.
import json, os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
P = HERE.parent.parent.parent
sys.path.insert(0, str(P / 'Scripts'))
from production_lease import HeavyReservation
from unreal_guard import run_owned
stage = sys.argv[1] if len(sys.argv) > 1 else 'survey'
PROJECT = Path(os.environ.get('S47_CAVE_PROJECT', '/home/tom/SIGNAL-47/unreal/Signal47'))
WORK = Path(os.path.expanduser(os.environ.get('S47_CAVE_WORK', '~/scratch-bm/land-places-20261114/mine/cave'))).resolve()
WORK.mkdir(parents=True, exist_ok=True)
ue = Path.home() / '.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd'
log = WORK / ('cave-%s.log' % stage)
# round 5: the materials stage takes the textures' measured means itself (cave_means.py on the survey's export) unless S47_CAVE_TINTS is
# given; the target colours are cave_import.py's own (a *_target key in S47_CAVE_TINTS would override them: said out loud)
if stage == 'materials' and not os.environ.get('S47_CAVE_TINTS'):
    import subprocess
    out = subprocess.run([sys.executable, '-I', str(HERE / 'cave_means.py'), str(WORK / 'export')], capture_output=True, text=True, check=True).stdout
    os.environ['S47_CAVE_TINTS'] = out.strip().splitlines()[-1]
if stage == 'materials':
    t = json.loads(os.environ['S47_CAVE_TINTS'])
    print('tints: means of', sorted(k for k in t if not k.endswith('_target')), '; targets overridden:', sorted(k for k in t if k.endswith('_target')) or 'none')
with HeavyReservation('Mine cave ' + stage) as l:
    env = os.environ.copy(); env.update(l.environment()); env['S47_CAVE_STAGE'] = stage; env['S47_CAVE_WORK'] = str(WORK); os.environ.update(env)
    r = run_owned([str(ue), str(PROJECT / 'Signal47.uproject'), '-run=pythonscript', '-script=' + str(HERE / 'cave_import.py'), '-unattended', '-nullrhi', '-nosplash', '-NoSound'],
                  log, timeout=2400, env=env, cwd=PROJECT)
print('cave', stage, 'RC', r.get('returncode'), round(r.get('wall_seconds', 0)))
rep = WORK / ('cave-%s.json' % stage)
d = json.loads(rep.read_text()) if rep.exists() else {'status': 'NO REPORT'}
print(d['status'], len(d.get('checks', [])), 'checks', len(d.get('meshes', {})), 'meshes')
if d.get('error'):
    print(d['error'][-2000:])
sys.exit(0 if d['status'] == 'PASS' else 1)
