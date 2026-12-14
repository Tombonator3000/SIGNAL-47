"""In Caliche_Town select SM_Homes_SignSouth or Anchor_town_caliche_edge_lure.
Run to select the pair. Run again to check the 10 cm example. No edits or saves.
"""
import math

TOWN = '/Game/Signal47/Maps/Caliche_Town.Caliche_Town'
SIGN = '01A26A6C814870BCB185488504CEF808'
EDGE = '01A26CEA19DD72DBA048B70E86BCEB72'
PARTS = {
    SIGN: ('StaticMeshActor', ['S47TownPart.homes.SM_Homes_SignSouth']),
    EDGE: ('TargetPoint', ['S47Anchor.town.lure.caliche_edge', 'S47Anchor.Group.roadside']),
}
MESH = '/Game/CalicheHomes/SM_Homes_SignSouth.SM_Homes_SignSouth'
# Measured pair for the current terrain. Other offsets need a separate ground check.
START = (800860., 231500., 1274.7208479169467)
END = (800870., 231500., 1274.590387)


def require(ok, why):
    if not ok:
        raise RuntimeError('South sign: ' + why)


def xyz(v):
    return v.x, v.y, v.z


def position(u, a, gid, level):
    kind, tags = PARTS[gid]
    require(a.get_level() == level and a.get_class().get_name() == kind and list(map(str, a.tags)) == tags,
            'wrong level, actor type or tags.')
    c = a.root_component
    require(c and c.get_owner() == a and not c.get_attach_parent() and not a.get_attach_parent_actor()
            and not a.get_attached_actors() and not a.is_hidden_ed() and not a.get_editor_property('is_editor_only_actor'),
            'check visibility, attachments and owner.')
    if gid == SIGN:
        require(c == a.static_mesh_component and c.static_mesh and c.static_mesh.get_path_name() == MESH
                and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and a.get_actor_enable_collision() and c.get_collision_enabled() == u.CollisionEnabled.QUERY_ONLY
                and c.get_collision_response_to_channel(u.CollisionChannel.ECC_VISIBILITY) == u.CollisionResponseType.ECR_BLOCK,
                'expected the original sign with its visibility and collision.')
    t = c.get_world_transform()
    q = t.rotation
    require(math.dist((q.x, q.y, q.z, abs(q.w)), (0., 0., 0., 1.)) < 1.e-5
            and math.dist(xyz(t.scale3d), (1., 1., 1.)) < 1.e-5, 'keep zero rotation and unit scale.')
    return xyz(t.translation)


def select_south(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == TOWN,
            'stop Play and open Caliche_Town directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(actors.get_selected_level_actors())
    keys = {tags[0].casefold() for _, tags in PARTS.values()}
    pair = {}
    for a in actors.get_all_level_actors():
        gid = a.get_editor_property('actor_guid').to_string().upper()
        if gid in PARTS or any(str(t).casefold() in keys for t in a.tags):
            require(gid in PARTS and gid not in pair, 'duplicate or unexpected actor.')
            pair[gid] = a
    require(pair.keys() == PARTS.keys(), 'missing sign or caliche_edge.')
    require(len(old) in (1, 2) and all(a in pair.values() for a in old),
            'select SM_Homes_SignSouth or Anchor_town_caliche_edge_lure only.')
    sign, anchor = [position(u, pair[k], k, levels[0]) for k in (SIGN, EDGE)]
    require(math.dist(sign, anchor) < 1.e-6, f'sign {sign} and anchor {anchor} must coincide. Check both before saving.')
    original = math.dist(sign, START) < .0001
    require(original or (math.dist(sign, END) < 1.e-6 and math.dist(anchor, END) < 1.e-6),
            f'pair at {sign}. This example checks only the original and {END} cm. Check ground contact separately.')
    for part in pair.values():
        if not u.S47WorldEditorTools.can_move_in_editor(part):
            reason = f'Cannot move {part.get_actor_label()}. Check movement and selection locks, visibility and the current level.'
            if len(old) == 1:
                raise RuntimeError(reason)
            u.log_warning(reason + ' Placement checked only. Do not move the group.')
            return None
    if len(old) == 1:
        try:
            actors.set_selected_level_actors(list(pair.values()))
            selected = list(actors.get_selected_level_actors())
            require(len(selected) == 2 and all(a in selected for a in pair.values()),
                    'selection incomplete. Check locks, filters or groups.')
        except Exception:
            actors.set_selected_level_actors(old)
            require(list(actors.get_selected_level_actors()) == old, 'verify the selection manually.')
            raise
    if original:
        u.log('South sign and caliche_edge selected. In Details > Transform > Location (world cm), '
              'set X to 800870 (+10 cm) and Z to 1274.590387. Keep Y at 231500. Run again before saving.')
    else:
        u.log('South sign and caliche_edge match the +10 cm example at X 800870, Y 231500, Z 1274.590387 cm. '
              'Check both in the viewport. Nothing saved.')


if __name__ == '__main__':
    import unreal
    select_south(unreal)
