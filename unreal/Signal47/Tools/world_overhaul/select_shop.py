"""Select one souvenir shop part in Caliche_Town and run to select all three.
Run again to check their common world Y. This tool never moves or saves anything.
"""
import math

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
PREFIX = 'S47TownPart.access.SM_Access_Souvenir_'
PARTS = {
    '01A26A8AA02B7CA19EB1CCC7546BE49A': 'Shell',
    '01A26A8AA02B7893846997CB601077F8': 'Interior',
    '01A26A8AA02B7D0DB807A86D5BD1ED3B': 'Glass',
}
BASE = (802500., 206400., 495.2807474136353)


def require(ok, why):
    if not ok:
        raise RuntimeError('Souvenir shop: ' + why)


def position(u, a, role, level, use):
    name = 'SM_Access_Souvenir_' + role
    require(a.get_level() == level and a.get_class().get_name() == 'StaticMeshActor'
            and list(map(str, a.tags)) == [PREFIX + role], name + ' has the wrong level, type or role.')
    c = a.root_component
    require(c and c == a.static_mesh_component and c.get_owner() == a
            and list(a.get_components_by_class(u.MeshComponent)) == [c]
            and not c.get_attach_parent() and not a.get_attach_parent_actor() and not a.get_attached_actors()
            and c.static_mesh and c.static_mesh.get_path_name() == '/Game/CalicheAccess/' + name + '.' + name,
            name + ' needs one original, unattached model.')
    glass = role == 'Glass'
    require(not a.is_hidden_ed() and not a.get_editor_property('is_editor_only_actor')
            and not a.get_editor_property('hidden') and a.get_actor_enable_collision()
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == u.ComponentMobility.STATIC
            and c.get_editor_property('cast_shadow') == (not glass), name + ' has unexpected visibility or mobility.')
    ignore = u.CollisionResponseType.ECR_IGNORE
    require(c.get_collision_enabled() == (u.CollisionEnabled.NO_COLLISION if glass else u.CollisionEnabled.QUERY_ONLY)
            and c.get_collision_response_to_channel(u.CollisionChannel.ECC_VISIBILITY)
            == (ignore if glass else u.CollisionResponseType.ECR_BLOCK)
            and c.get_collision_response_to_channel(use) == ignore, name + ' has unexpected collision.')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    require(math.dist((q.x, q.y, q.z, abs(q.w)), (0., 0., 0., 1.)) < 1.e-6
            and math.dist((s.x, s.y, s.z), (1., 1., 1.)) < 1.e-6,
            name + ' needs zero rotation and unit scale.')
    require(abs(p.x - BASE[0]) < 1.e-6 and abs(p.z - BASE[2]) < 1.e-6
            and BASE[1] <= p.y <= BASE[1] + 10., name + ' needs its original X/Z and world Y 206400..206410 cm.')
    return p.x, p.y, p.z


def select_shop(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == TOWN,
            'stop Play and open Caliche_Town directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(actors.get_selected_level_actors())
    found = {}
    for a in actors.get_all_level_actors():
        gid = a.get_editor_property('actor_guid').to_string().upper()
        if gid in PARTS or any(str(t).casefold().startswith(PREFIX.casefold()) for t in a.tags):
            require(gid in PARTS and gid not in found, 'duplicate or unexpected shop owner.')
            found[gid] = a
    require(found.keys() == PARTS.keys(), 'missing shell, interior or glass.')
    group = list(found.values())
    require((len(old) == 1 and old[0] in group) or (len(old) == 3 and all(a in old for a in group)),
            'select one shop part or exactly the three parts.')
    use = next((getattr(u.CollisionChannel, k) for k in dir(u.CollisionChannel)
                if k.replace('_', '').upper() in ('ECCS47USE', 'ECCGAMETRACECHANNEL1')
                and getattr(u.CollisionChannel, k).value == 14), None)
    require(use is not None, 'S47Use channel is unavailable.')
    points = [position(u, found[gid], role, levels[0], use) for gid, role in PARTS.items()]
    require(all(math.dist(p, points[0]) < 1.e-6 for p in points),
            'the three parts must coincide. Undo any partial move before saving.')
    for part in group:
        if not u.S47WorldEditorTools.can_move_in_editor(part):
            reason = f'Cannot move {part.get_actor_label()}. Check movement and selection locks, visibility and the current level.'
            if len(old) == 1:
                raise RuntimeError(reason)
            u.log_warning(reason + ' Placement checked only. Do not move the group.')
            return points[0][1] - BASE[1]
    if len(old) == 1:
        try:
            actors.set_selected_level_actors(group)
            selected = list(actors.get_selected_level_actors())
            require(len(selected) == 3 and all(a in selected for a in group), 'check locks, filters or groups.')
        except Exception:
            actors.set_selected_level_actors(old)
            require(list(actors.get_selected_level_actors()) == old, 'verify the selection manually.')
            raise
    y = points[0][1]
    u.log(f'Souvenir shop: three parts selected at world Y {y:.6f} cm (+{y-BASE[1]:.6f} cm). '
          'In Details > Transform > Location, set world Y to 206400..206410 cm for all three. '
          'Keep X/Z, rotation and scale. Run again before saving. Check ground and door in game. Nothing saved.')
    return y - BASE[1]


if __name__ == '__main__':
    import unreal
    select_shop(unreal)
