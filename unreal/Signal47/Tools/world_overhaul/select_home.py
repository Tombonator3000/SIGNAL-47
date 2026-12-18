"""Editor selection only. Open Caliche_Town directly and select one original H01–04 part.
Run again with all four selected to inspect their shared translation. No gameplay approval.
"""
import math

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
ROLES = ('Shell', 'Roof', 'Fixtures', 'Interior')
# Original UE world centimetres and actor GUIDs in role order.
HOMES = {
    'H01': ((802850.0, 213300.0, 731.4197063446045), (
        '01A26A6C814572F7A66564DCE9337F30', '01A26A6C814571E0A65A3A5F2702B148',
        '01A26A6C81467101BD158C629123E0B0', '01A26A8AA02A7034BE5C08FE1B4C8097')),
    'H02': ((802825.0, 215650.0, 800.3066062927246), (
        '01A26A6C814671CA9A9779B4F3170F2C', '01A26A6C8146738B981796658B66082F',
        '01A26A6C81467B7BBFBCD40D79D505D5', '01A26A8AA02A7C40B27B76098704C9B6')),
    'H03': ((802950.0, 218500.0, 881.874942779541), (
        '01A26A6C81467C0CA0D1DE4580599B22', '01A26A6C814770618B78FA2F3422E21B',
        '01A26A6C814778138CBC89A8A4E313EE', '01A26A8AA02A7CB4965E9C67C7B72479')),
    'H04': ((797650.0, 224100.0, 1126.8553733825684), (
        '01A26A6C8147743EB0F110D4C091DC61', '01A26A6C814776D8B40F04460C194A23',
        '01A26A6C81477DB3A4ABC9665FBFB14D', '01A26A8AA02A779B8F3DF4DBACCD60A9')),
}


def require(ok, why):
    if not ok:
        raise RuntimeError('Caliche homes: ' + why)


def guid(actor):
    return actor.get_editor_property('actor_guid').to_string().upper()


def model(home, role):
    family = 'Access' if role == 'Interior' else 'Homes'
    name = f'SM_{family}_{home}_{role}'
    return f'S47TownPart.{family.lower()}.{name}', f'/Game/Caliche{family}/{name}.{name}'


def inspect_part(u, a, level, home, role, use, *, allow_height=False):
    tag, path = model(home, role)
    require(a.get_level() == level and a.get_class().get_name() == 'StaticMeshActor'
            and list(map(str, a.tags)) == [tag], tag + ' has the wrong level, class or role.')
    c = a.root_component
    require(c and c == a.static_mesh_component and c.get_owner() == a
            and list(a.get_components_by_class(u.MeshComponent)) == [c]
            and not c.get_attach_parent() and not c.get_children_components(False)
            and not a.get_attach_parent_actor() and not a.get_attached_actors()
            and c.static_mesh and c.static_mesh.get_path_name() == path, tag + ' needs its original unattached model.')
    require(not a.is_hidden_ed() and not a.get_editor_property('is_editor_only_actor')
            and not a.get_editor_property('hidden') and a.get_actor_enable_collision()
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == u.ComponentMobility.STATIC
            and c.get_editor_property('cast_shadow'), tag + ' has unexpected visibility, mobility or shadows.')
    ch = u.CollisionChannel
    require(c.get_collision_enabled() == u.CollisionEnabled.QUERY_ONLY
            and c.get_collision_response_to_channel(ch.ECC_VISIBILITY) == u.CollisionResponseType.ECR_BLOCK
            and all(c.get_collision_response_to_channel(k) == u.CollisionResponseType.ECR_IGNORE
                    for k in (use, ch.ECC_PAWN, ch.ECC_CAMERA, ch.ECC_WORLD_STATIC, ch.ECC_WORLD_DYNAMIC)),
            tag + ' has unexpected collision.')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    x, y, z = HOMES[home][0]
    height_ok = abs(p.z-z) < 1.e-6 or (allow_height and role != 'Interior' and math.isfinite(p.z))
    require(math.dist((q.x, q.y, q.z, abs(q.w)), (0., 0., 0., 1.)) < 1.e-6
            and math.dist((s.x, s.y, s.z), (1., 1., 1.)) < 1.e-6
            and abs(p.x-x) < 1.e-6 and height_ok and y-10. <= p.y <= y,
            f'{tag} needs original X/Z, rotation, scale and world Y {y-10:g}..{y:g} cm.')
    return p.y - y


def layout(u, actors, level, home, *, allow_height=False):
    base, ids = HOMES[home]
    prefixes = ('s47townpart.homes.sm_homes_' + home.lower() + '_',
                's47townpart.access.sm_access_' + home.lower() + '_')
    paths = {model(home, role)[1] for role in ROLES}
    found = {}
    for a in actors:
        require(a.get_class().get_name() != 'GroupActor', 'cannot verify grouped actors in this map.')
        gid = guid(a)
        if gid in ids or any(str(t).casefold().startswith(prefixes) for t in a.tags):
            require(gid in ids and gid not in found, 'duplicate or unexpected ' + home + ' owner.')
            found[gid] = a
        else:
            # H05–07 reuse three model families elsewhere. Only reject a second copy at this site.
            for c in a.get_components_by_class(u.StaticMeshComponent):
                if c.static_mesh and c.static_mesh.get_path_name() in paths:
                    p = c.get_world_transform().translation
                    require(math.dist((p.x, p.y, p.z), base) > 10.001, 'duplicate model at ' + home + '.')
    require(set(found) == set(ids), 'missing ' + home + ' part.')
    group = [found[g] for g in ids]
    use = next((getattr(u.CollisionChannel, k) for k in dir(u.CollisionChannel)
                if k.replace('_', '').upper() in ('ECCS47USE', 'ECCGAMETRACECHANNEL1')
                and getattr(u.CollisionChannel, k).value == 14), None)
    require(use is not None, 'S47Use channel unavailable.')
    offsets = [inspect_part(u, a, level, home, role, use, allow_height=allow_height) for a, role in zip(group, ROLES)]
    require(max(offsets) - min(offsets) < 1.e-6, home + ' has a partial move.')
    return group, offsets[0]


def audit_homes(u, actors, level):
    """Read the loaded actors, without selecting, saving or changing a transform."""
    town = [a for a in actors if a.get_level() == level]
    offsets = {}
    raised = []
    for home, (base, _) in HOMES.items():
        group, offsets[home] = layout(u, town, level, home, allow_height=True)
        for part in group[:3]:
            if abs(part.root_component.get_world_transform().translation.z - base[2]) >= 1.e-6:
                raised.append(part.get_actor_label())
    # The runtime validates all four footprints together whenever a lot moves.
    require(not any(offsets.values()) or not raised,
            'restore planned heights before translating homes: ' + ', '.join(raised))
    return offsets


def select_home(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == TOWN,
            'stop Play and open Caliche_Town directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(actors.get_selected_level_actors())
    require(len(old) in (1, 4), 'select one original part or all four parts of a single house.')
    chosen = [h for h, (_, ids) in HOMES.items() if guid(old[0]) in ids]
    require(len(chosen) == 1, 'select an original H01, H02, H03 or H04 part.')
    home = chosen[0]
    group, offset = layout(u, actors.get_all_level_actors(), levels[0], home)
    require(all(a in group for a in old) and (len(old) == 1 or all(a in old for a in group)),
            'mixed selection or duplicate actor.')
    for a in group:
        require(u.S47WorldEditorTools.can_move_in_editor(a),
                'Cannot move ' + a.get_actor_label() + '. Check selection, movement and level locks.')
    if len(old) == 1:
        try:
            actors.set_selected_level_actors(group)
            selected = list(actors.get_selected_level_actors())
            require(len(selected) == 4 and all(a in selected for a in group), 'check groups and filters.')
        except Exception:
            actors.set_selected_level_actors(old)
            require(list(actors.get_selected_level_actors()) == old, 'verify selection manually.')
            raise
    u.log(f'{home}: four original parts selected. World Y offset {offset:.6f} cm. '
          'Editor inspection only. Gameplay not verified. Nothing moved or saved.')
    return home, offset


if __name__ == '__main__':
    import unreal
    select_home(unreal)
