"""Write only to the isolated UE59/Signal47 test project."""
import json
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parent
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
name = 'SARO_Observatory'
asset = project / 'Content/Signal47/Maps' / (name + '.umap')
if (root.name != 'UE59' or project != root / 'Signal47'
        or asset.resolve() != asset or asset.stat().st_nlink != 1
        or not u.SystemLibrary.get_engine_version().startswith('5.9.')):
    raise RuntimeError('Use an independent UE59/Signal47 copy in 5.9 only')
path = '/Game/Signal47/Maps/' + name
actors = u.get_editor_subsystem(u.EditorActorSubsystem)


def snapshot():
    world = u.EditorLoadingAndSavingUtils.load_map(path)
    if not world or world.get_name() != name:
        raise RuntimeError(path)
    rows = []
    for actor in actors.get_all_level_actors():
        pos = actor.get_actor_location()
        rows.append([actor.get_name(), actor.get_editor_property('actor_guid').to_string(),
                     [pos.x, pos.y, pos.z]])
    return sorted(rows)


before = snapshot()
if len(before) != 634:
    raise RuntimeError('Check the baseline before saving')
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
if not u.EditorLoadingAndSavingUtils.save_map(world, path):
    raise RuntimeError('Save failed')
if not u.EditorLoadingAndSavingUtils.load_map('/Engine/Maps/Entry'):
    raise RuntimeError('Unload failed')
after = snapshot()
if before != after:
    raise RuntimeError('Actor mismatch')
(root / 'roundtrip.json').write_text(json.dumps(after))
u.log('TRIAL_SARO_59 ' + str((len(before), len(after), True)))
