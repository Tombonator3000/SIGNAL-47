# run_import_logo.py [project dir] -- import_logo.py in the editor's python, behind the heavy reservation (as run_photo_tex_import.py).
# The project dir defaults to this checkout's unreal/Signal47. Log: Saved/logo-import.log, report Saved/logo-import.json.
import json,os,sys
from pathlib import Path
SP=Path(__file__).resolve().parent
P=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else SP.parents[2]/'Signal47'
sys.path.insert(0,str(P/'Scripts'))
from production_lease import HeavyReservation
from unreal_guard import run_owned
ue=Path.home()/'.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd'
if not ue.exists(): ue=ue.with_name('UnrealEditor')
log=P/'Saved'/'logo-import.log';rep=P/'Saved'/'logo-import.json'
log.parent.mkdir(parents=True,exist_ok=True)
if rep.exists():rep.unlink()
with HeavyReservation('Logo import') as l:
 env=os.environ.copy();env.update(l.environment());os.environ.update(env)
 r=run_owned([str(ue),str(P/'Signal47.uproject'),'-run=pythonscript','-script='+str(SP/'import_logo.py'),'-nullrhi','-unattended','-nosplash','-NoSound','-AllowCommandletRendering'],log,timeout=1200,env=env,cwd=P)
print('import RC',r.get('returncode'),round(r.get('wall_seconds',0)))
for line in log.read_text(errors='replace').splitlines():
 if 'S47 LOGO' in line or ('Error:' in line and 'LogPython' in line):print(line[-200:])
if rep.exists():
 d=json.loads(rep.read_text());print(d['status'],len(d['textures']),'textures')
 for t in d['textures']:
  if not t['pass']:print('FAIL',t)
 sys.exit(0 if d['status']=='PASS' else 1)
sys.exit(1)
