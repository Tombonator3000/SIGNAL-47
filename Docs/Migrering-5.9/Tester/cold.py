"""Run in a new editor process after roundtrip.py."""
import json
from pathlib import Path
import unreal as u

name = 'SARO_Observatory'
world = u.EditorLoadingAndSavingUtils.load_map('/Game/Signal47/Maps/' + name)
if not world or world.get_name() != name:
    raise RuntimeError(name)
rows = []
for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    pos = actor.get_actor_location()
    rows.append([actor.get_name(), actor.get_editor_property('actor_guid').to_string(),
                 [pos.x, pos.y, pos.z]])
prior = json.loads(Path(__file__).with_name('roundtrip.json').read_text())
if len(rows) != 634 or sorted(rows) != prior:
    raise RuntimeError('Actor mismatch')
u.log('COLD_REOPEN_59_OK ' + str(len(rows)))
