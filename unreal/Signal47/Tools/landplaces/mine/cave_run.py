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
