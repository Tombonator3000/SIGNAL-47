"""Open Caliche_Outposts alone. Select one yard lamp part and Execute Python Script.
Run again with all three selected to check their common slide. No transforms or saves.
"""
import math

WORLD = '/Game/Signal47/Maps/Caliche_Outposts.Caliche_Outposts'
SCOPE = 'S47Scope.FarmRoad'
LIGHT = 'S47Light.farm.exterior'
PARTS = {
    '01A26998ADCD74F78A3907CF8412B36F': ('Arm', (814192.3894276333, 17485.57570576406, 333.6204380943298)),
    '01A26998ADCE764B9044BF8787CCC15F': ('Head', (814206.754892508, 17604.712742066524, 333.6204380943298)),
    '01A26998AE407EF5B38654E1B373D892': ('Light', (814211.7828052142, 17646.41070477239, 306.3204380943298)),
}
MESHES = {role: '/Game/Signal47/Art/StreetLamps/' + name + '.' + name
          for role, name in [('Arm', 'SM_StreetLamp_WoodArm'), ('Head', 'SM_StreetLamp_Head')]}
AXIS = (math.cos(.12), -math.sin(.12), 0.)


def require(ok, why):
    if not ok:
        raise RuntimeError('Alderete yard lamp: ' + why)


def pose(u, actor, role, origin, level):
    spot = role == 'Light'
    c = actor.root_component
    require(actor.get_level() == level and actor.get_class().get_name() == ('SpotLight' if spot else 'StaticMeshActor')
            and actor.get_actor_label() == 'S47FarmLightYard' + role + '_0'
            and sorted(map(str, actor.tags)) == ([LIGHT, SCOPE] if spot else [SCOPE])
            and not actor.is_hidden_ed() and not actor.get_editor_property('is_editor_only_actor')
            and not actor.get_editor_property('hidden') and not actor.get_attach_parent_actor()
            and not actor.get_attached_actors() and c and c.get_owner() == actor and not c.get_attach_parent(),
            role + ' has unexpected identity, visibility or attachments.')
    if spot:
        require(c.get_class().get_name() == 'SpotLightComponent'
                and list(actor.get_components_by_class(u.LightComponent)) == [c]
                and list(map(str, c.get_editor_property('component_tags'))) == [LIGHT],
                'expected the original exterior spotlight.')
    else:
        require(c == actor.static_mesh_component and list(actor.get_components_by_class(u.MeshComponent)) == [c]
                and c.static_mesh and c.static_mesh.get_path_name() == MESHES[role]
                and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION,
                role + ' needs the original visible, non-colliding model.')
    require(u.S47WorldEditorTools.can_move_in_editor(actor),
            role + ' cannot move. Check actor, level and selection locks in the editor.')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    r = q.rotator()
    angles = (r.pitch, r.yaw, r.roll)
    expected = (-23.315773906843564 if spot else 0., 83.12450645842966, 0.)
    require(math.dist(angles, expected) <= .01 and math.dist((s.x, s.y, s.z), (1., 1., 1.)) <= 1.e-6,
            'keep the original rotation and unit scale on ' + role + '.')
    return tuple(v - b for v, b in zip((p.x, p.y, p.z), origin))


def select_yard(u):
    ed = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = ed.get_editor_world()
    require(ed.get_game_world() is None and world and world.get_path_name() == WORLD,
            'stop Play and open Caliche_Outposts directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(actors.get_selected_level_actors())
    found = {}
    for a in actors.get_all_level_actors():
        gid = a.get_editor_property('actor_guid').to_string().upper()
        c = a.root_component
        if (gid in PARTS or a.get_actor_label().casefold().startswith('s47farmlightyard')
                or (a.get_class().get_name() == 'SpotLight' and LIGHT in map(str, a.tags))
                or (isinstance(c, u.StaticMeshComponent) and c.static_mesh
                    and c.static_mesh.get_path_name() in MESHES.values())):
            require(gid in PARTS and gid not in found, 'duplicate or unrecognized lamp part.')
            found[gid] = a
    require(found.keys() == PARTS.keys(), 'missing arm, head or spot.')
    group = [found[k] for k in PARTS]
    require((len(old) == 1 and old[0] in group) or (len(old) == 3 and all(a in old for a in group)),
            'select one lamp part or exactly the three parts.')
    offsets = [pose(u, found[k], role, origin, levels[0]) for k, (role, origin) in PARTS.items()]
    slides = [sum(v * a for v, a in zip(d, AXIS)) for d in offsets]
    slide = slides[0]
    require(all(-15. - 1.e-8 <= x <= 10. + 1.e-8 for x in slides)
            and all(math.dist(d, tuple(slide * a for a in AXIS)) <= .02 for d in offsets)
            and all(math.dist(d, f) <= .02 for d in offsets for f in offsets),
            'move all three together along the gable only (-15 to +10 cm).')
    if len(old) == 1:
        try:
            actors.set_selected_level_actors(group)
            now = list(actors.get_selected_level_actors())
            require(len(now) == 3 and all(a in now for a in group), 'check selection locks or filters.')
        except Exception:
            actors.set_selected_level_actors(old)
            require(list(actors.get_selected_level_actors()) == old, 'check selection manually.')
            raise
    u.log(f'Alderete yard lamp selected at {slide:+.6f} cm. For each +1 cm along the gable use '
          'world delta X +0.99280864, Y -0.11971221, Z 0. Range -15 to +10 cm. Run again before saving.')
    return group


if __name__ == '__main__':
    import unreal
    select_yard(unreal)
