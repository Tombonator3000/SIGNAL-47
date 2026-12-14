"""Open Caliche_Town directly, select one confessional part, then run this file.
Selection only. The game accepts a common whole-centimetre world Y offset of
-50..0 cm from the original position. Keep rotation, scale and world X/Z fixed.
"""
TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
PREFIX = 'S47TownPart.convent.'
# Existing level identities, independent of labels, folders and current pose.
PARTS = {
    'box.confBack': '01A26BF3FE1470B4B0FB2892CEC0E254',
    'box.confDivBack': '01A26BF3FE167DBAA27D146080705E54',
    'box.confDivFront': '01A26BF3FE177E37B7D1E6F0EA08838C',
    'box.confDivLow': '01A26BF3FE167E6880B85C6E9750717E',
    'box.confDivTop': '01A26BF3FE187B8288A047EBD0A788DF',
    'box.confGrilleH0': '01A26BF3FE1A7274AD20972DB4E262B8',
    'box.confGrilleH1': '01A26BF3FE1B713782323B0609873AFD',
    'box.confGrilleV0': '01A26BF3FE18780CA8A07D149A6DDF9F',
    'box.confGrilleV1': '01A26BF3FE197D2E8C2712B0D4C36877',
    'box.confGrilleV2': '01A26BF3FE1A73108B7200E594C8C7E8',
    'box.confHeader': '01A26BF3FE1E768287A1541FDFF6EDD2',
    'box.confKneeler': '01A26BF3FE1F7ADDB2825E1B9937FEE8',
    'box.confPostM': '01A26BF3FE1C787FA47243D41F459F05',
    'box.confPostN': '01A26BF3FE1C7E24BA4926E08C5764DD',
    'box.confPostS': '01A26BF3FE1D7CE89E4F3DD87662D544',
    'box.confRoof': '01A26BF3FE1E727D8338170F3B474BA6',
    'box.confShelf': '01A26BF3FE1F7784B1248C79C6A351EF',
    'box.confWallN': '01A26BF3FE157DFEAA1C5FEEFF2EEF6C',
    'box.confWallS': '01A26BF3FE1577DCA94B6AA7FC4741EB',
    'confChair': '01A26B6C341B7313A093411C4C53C759',
    'confCross': '01A26B6C341E71179FCB2F233969615F',
    'confCurtainNE': '01A26B6C341C7CB1A858395CF926C40B',
    'confCurtainNW': '01A26B6C341C7F04B9821CA3CE6E03B8',
    'confCurtainSE': '01A26B6C341D76DAA6E300484132BFB2',
    'confCurtainSW': '01A26B6C341E773F8C98F341D7439FFF',
}


def require(ok, why):
    if not ok:
        raise RuntimeError('San Isidro: ' + why)


def identity(a):
    return a.get_editor_property('actor_guid').to_string().upper()


def select_booth(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    require(editor.get_game_world() is None, 'stop Play before selecting.')
    world = editor.get_editor_world()
    require(world and world.get_path_name() == TOWN, 'open Caliche_Town directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(actors.get_selected_level_actors())
    require(len(old) == 1, 'select one confessional part, for example San Isidro - confChair.')
    found = {}
    expected = set(PARTS.values())
    for a in actors.get_all_level_actors():
        tags = list(map(str, a.tags))
        guid = identity(a)
        if guid not in expected and not any(t.casefold().startswith(
                ('s47townpart.convent.conf', 's47townpart.convent.box.conf')) for t in tags):
            continue
        key = tags[0].removeprefix(PREFIX) if tags else ''
        require(tags == [PREFIX + key] and PARTS.get(key) == guid and key not in found,
                'unexpected or duplicate part: ' + str(tags))
        require(a.get_level() == levels[0] and a.get_class().get_name() == 'S47ConventPart'
                and not a.is_hidden_ed() and not a.get_editor_property('is_editor_only_actor')
                and not a.get_attach_parent_actor() and a.uses_mission_church(),
                'wrong level, variant, visibility or owner: ' + key)
        c = a.static_mesh_component
        require(c and c.static_mesh and c.get_owner() == a and c.get_attach_parent() == a.root_component
                and not a.root_component.get_attach_parent(), 'missing or detached mesh: ' + key)
        found[key] = a
    require(len(expected) == len(found) == 25, 'incomplete booth: ' + str(sorted(PARTS.keys() - found.keys())))
    require(old[0] in found.values(), 'the selected actor is not a confessional part.')
    for part in found.values():
        if not u.S47WorldEditorTools.can_move_in_editor(part):
            raise RuntimeError(f'Cannot move {part.get_actor_label()}. Check movement and selection locks, visibility and the current level.')
    try:
        actors.set_selected_level_actors(list(found.values()))
        current = list(actors.get_selected_level_actors())
        require(len(current) == 25 and all(a in current for a in found.values()),
                'selection incomplete. Check editor locks, filters or groups.')
    except Exception:
        actors.set_selected_level_actors(old)
        require(list(actors.get_selected_level_actors()) == old, 'check selection manually after editor rejection.')
        raise
    u.log('San Isidro: selected all 25 confessional parts. Only slide along world Y, total offset -50 to 0 cm.')


if __name__ == '__main__':
    import unreal
    select_booth(unreal)
