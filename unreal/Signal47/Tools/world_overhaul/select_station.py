"""Select the four Caliche service station owners or one part. Never save or move them."""
import json
import math
from pathlib import Path

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
PREFIX = 'S47TownPart.store.'
PARTS = {
    'gasStation': '01A26A6C814472EA98A21BA43BB48A8F',
    'gasSignFaces': '01A26A6C81447E49B2354A8D5C97C0A3',
    'gasCanopyTubes': '01A26A6C8145710282EE1409E6F0A498',
    'gasInsideTubes': '01A26A6C814574CB876E6C2425F6DA08',
}


def require(ok, why):
    if not ok:
        raise RuntimeError('Caliche service station: ' + why)


def plan(path):
    entries = {}
    for prop in json.loads(path.read_bytes())['props']:
        key = prop.get('id')
        if key not in PARTS:
            continue
        require(key not in entries and prop['parent'] == 'world.town.group'
                and not prop.get('local') and not prop['ground'] and not prop['trace'],
                key + ' has a duplicate or unsupported placement policy.')
        x, y, z = prop['at']
        name = prop['model']
        mesh = name if name.startswith('/Game/') else f'/Game/Free/Town/gas_station/StaticMeshes/{name}.{name}'
        entries[key] = (mesh, (100*x, 100*z, 100*y))
    require(entries.keys() == PARTS.keys(), 'incomplete town.json.')
    return entries


def owners(actors):
    found = {}
    for a in actors:
        guid = a.get_editor_property('actor_guid').to_string().upper()
        tags = list(map(str, a.tags))
        if guid not in PARTS.values() and not any(t.casefold().startswith(PREFIX.casefold()) for t in tags):
            continue
        key = next((k for k, g in PARTS.items() if g == guid), None)
        require(key and key not in found and tags == [PREFIX + key],
                f'{a.get_actor_label()} has a duplicate, missing or mismatched station identity.')
        found[key] = a
    require(found.keys() == PARTS.keys(), 'missing ' + ', '.join(PARTS.keys() - found.keys()))
    return found


def validate(u, a, level, key, model, at):
    require(a.get_level() == level and a.get_class().get_name() == 'StaticMeshActor'
            and not a.get_attach_parent_actor() and not a.get_editor_property('is_editor_only_actor'),
            key + ' must be a standalone runtime actor.')
    c = a.root_component
    require(c and c == a.static_mesh_component and c.get_owner() == a and not c.get_attach_parent()
            and list(a.get_components_by_class(u.MeshComponent)) == [c]
            and c.static_mesh and c.static_mesh.get_path_name() == model,
            key + ' requires its original mesh. A replacement would break the runtime binding.')
    require(not a.is_hidden_ed() and not a.get_editor_property('hidden') and c.get_editor_property('visible')
            and not c.get_editor_property('hidden_in_game') and not c.get_editor_property('is_editor_only')
            and c.get_editor_property('mobility') == u.ComponentMobility.MOVABLE,
            key + ' needs a visible movable root.')
    require(a.get_actor_enable_collision() and c.get_collision_enabled() == u.CollisionEnabled.QUERY_ONLY
            and c.get_collision_response_to_channel(u.CollisionChannel.ECC_VISIBILITY) == u.CollisionResponseType.ECR_BLOCK,
            key + ' needs query collision and visibility blocking.')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    require(math.dist((p.x, p.y, p.z), at) < .001 and math.dist((s.x, s.y, s.z), (1, 1, 1)) < .00001
            and math.dist((q.x, q.y, q.z, abs(q.w)), (0, 0, 0, 1)) < .00001,
            f'{key} has moved. Its current plan requires XYZ {at} cm, zero rotation and unit scale.')


def check_inside_tubes(u, component):
    # S47CalicheLift maps tube roles by slot name, even with a material override.
    slots = ('M_InTube', 'M_InTubeDead', 'M_InTubeFlicker')
    require(tuple(map(str, component.get_material_slot_names())) == slots,
            'gasInsideTubes needs its original three ceiling tube slots.')
    for index, slot in enumerate(slots):
        material = component.get_material(index)
        require(material and any(str(name).casefold() == 'emissivefactor'
                                 for name in u.MaterialEditingLibrary.get_vector_parameter_names(material)),
                f'gasInsideTubes slot {index} ({slot}) needs a material with the EmissiveFactor vector parameter.')


def select_station(u, part=None, *, check_tubes=False):
    require(part is None or part in PARTS, 'choose ' + ', '.join(PARTS))
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(not editor.get_game_world() and world and world.get_path_name() == TOWN,
            'stop Play and open Caliche_Town directly.')
    level_list = u.EditorLevelUtils.get_levels(world)
    require(len(level_list) == 1 and level_list[0].get_outer() == world, 'unexpected sublevel.')
    config = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_config_dir())) / 'Props/town.json'
    inventory = plan(config)
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(ed.get_selected_level_actors())
    found = owners(ed.get_all_level_actors())
    for key, actor in found.items():
        validate(u, actor, level_list[0], key, *inventory[key])
    if check_tubes:
        check_inside_tubes(u, found["gasInsideTubes"].static_mesh_component)
    wanted = [found[part]] if part else list(found.values())
    try:
        ed.set_selected_level_actors(wanted)
        actual = list(ed.get_selected_level_actors())
        require(len(actual) == len(wanted) and all(a in actual for a in wanted), 'check filters, groups and locks.')
    except Exception:
        ed.set_selected_level_actors(old)
        raise
    u.log('Caliche service station: four map bindings checked. Selected ' + (part or 'all four') +
          '. Preserve the meshes, transforms and functional material slots. No changes saved.')
    return wanted


if __name__ == '__main__':
    import unreal
    select_station(unreal)
