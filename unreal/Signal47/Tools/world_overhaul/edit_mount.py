"""Select the archive bench or church arch in its own level and run in the editor.

Create one gameplay mount at its stock position or check the existing mount.
On the bench, the default is the camera. Use edit_mount(unreal, reserve_film=True)
for the film carton alone. In Details, move its relative Y from -235 to -250 cm.
Use edit_safelight.py on Photo lab - Utility fittings for the safelight switch.
Use edit_records_lamp.py on Records_workTable for the green lamp.
Use edit_s03.py on the SARO exterior arch for the S-03 assembly.
This script never moves an existing component, saves a package or runs a bake.
"""
import math


LAMP_HOST = 'S47SaroPart.records.workTable'
LAMP_ID = '01A270739A8A78EC82B520C6B16DAD7B'
LAMP_NAME = 'RecordsLampMount'
LAMP = 'S47Mount.RecordsLamp'
SAFE_HOST = 'S47SaroPart.photolab.SM_PhotoLab_UtilityDetail'
SAFE_ID = '01A26B4CE17C70648DD4B39D7553106D'
SAFE_NAME = 'SafelightMount'
SAFE = 'S47Mount.Safelight'
S03_HOST = 'S47SaroPart.saro:v2:exteriorArch'
S03_ID = '01A26AB18DBD7082910FB58334EE3C90'
S03_NAME = 'S03Assembly'
S03 = 'S47Mount.S03'
CAMERA = 'S47Pickup.fieldCamera'
FILM = 'S47Pickup.reserveFilm'
HINGE = 'S47Hinge.ChurchBack'
MOUNTS = {
    'SARO_Observatory': ('01A26B4CE1797241A398E56F702AE5AE', 'S47SaroPart.photolab.SM_PhotoLab_ArchiveDetail',
                         CAMERA, 'FieldCameraPickup', (1855., -190., 89.)),
    'Caliche_Town': ('01A26B6C340070749A551C22860C2E49', 'S47TownPart.convent.sacArch',
                     HINGE, 'ChurchBackHinge', (-135., 0., 0.)),
}


def require(ok, why):
    if not ok:
        raise RuntimeError('S47 mount: ' + why)


def xyz(v):
    return v.x, v.y, v.z


def aligned(t, pos, angle=0.):
    q = t.rotation
    desired = (0., 0., math.sin(angle / 2.), math.cos(angle / 2.))
    return (math.dist(xyz(t.translation), pos) < .0001
            and math.dist(xyz(t.scale3d), (1., 1., 1.)) < .00001
            and any(math.dist((q.x, q.y, q.z, q.w), [s*v for v in desired]) < .00001 for s in (-1, 1)))


def check_marker(a, c, role):
    require(c.get_owner() == a and c.get_attach_parent() == a.root_component
            and c.get_class().get_name() == 'SceneComponent'
            and list(map(str, c.get_editor_property('component_tags'))) == [role]
            and not any(c.get_editor_property(k) for k in
                        ('is_editor_only', 'absolute_location', 'absolute_rotation', 'absolute_scale')),
            'check the marker tag, type, parent and relative coordinates.')
    t = c.get_relative_transform()
    pos = x, y, z = xyz(t.translation)
    require(aligned(t, pos), 'leave rotation at zero and scale at one.')
    if role == S03:
        world = c.get_world_transform()
        require(c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and str(c.get_attach_socket_name()) == 'None'
                and -4200. <= y <= -4190. and math.dist(pos, (950., y, 0.)) < .00001
                and -4200. <= world.translation.y <= -4190.
                and math.dist(xyz(world.translation), (950., y, 0.)) < .00001
                and aligned(world, (950., y, 0.)),
                'S-03 marker requires relative X 950, Y -4200..-4190, Z 0 cm.')
    elif role == LAMP:
        world = c.get_world_transform()
        wx = world.translation.x
        require(c.get_name() == LAMP_NAME and c.get_editor_property('visible')
                and not c.get_editor_property('hidden_in_game') and str(c.get_attach_socket_name()) == 'None'
                and 58. <= x <= 68. and -307. <= wx <= -297.
                and math.dist(pos, (wx + 365., -25., 77.)) < .00001
                and math.dist(xyz(world.translation), (wx, 835., 77.)) < .00001
                and aligned(world, (wx, 835., 77.)),
                'RecordsLampMount needs relative X 58..68, Y -25, Z 77 cm, zero rotation and unit scale.')
    elif role == SAFE:
        world = c.get_world_transform()
        point = (1280., y, 135.)
        require(c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and str(c.get_attach_socket_name()) == 'None' and -215. <= y <= -205.
                and -215. <= world.translation.y <= -205. and math.dist(pos, point) < .00001
                and math.dist(xyz(world.translation), point) < .00001 and aligned(world, point),
                'safelight requires X 1280, Y -215..-205, Z 135 cm in both local and world space.')
    elif role in (CAMERA, FILM):
        world = c.get_world_transform()
        require(c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and str(c.get_attach_socket_name()) == 'None' and aligned(world, pos)
                and math.dist(xyz(world.translation), pos) < .00001,
                'restore archive pickup visibility, attachment and world transform.')
        for px, py, pz in (pos, xyz(world.translation)):
            if role == CAMERA:
                require(1845 <= px <= 1865 and -198 <= py <= -170 and abs(pz - 89) < .0001,
                        'camera must stay on the bench at X 1845..1865, Y -198..-170, Z 89 cm.')
            else:
                require(abs(px - 1855.) < .0001 and -250. <= py <= -235. and abs(pz - 98.) < .0001,
                        'film must stay on the bench at X 1855, Y -250..-235, Z 98 cm.')
    else:
        require(0 <= y <= 5 and aligned(t, (-135., round(y), 0.)),
                'use local (-135, Y, 0) cm, Y 0..5 in whole cm.')
    return pos


def audit_s03(u, actors):
    """Check the optional gameplay mount in a single level or a loaded County. Never write."""
    hits, owners = [], []
    for a in actors:
        labels = [str(v).casefold() for v in a.tags]
        require(S03.casefold() not in labels, 'put the S-03 tag on its component, not on an actor.')
        if S03_HOST.casefold() in labels:
            owners.append(a)
        for c in a.get_components_by_class(u.ActorComponent):
            if c.get_name().casefold() == S03_NAME.casefold() or any(
                    str(v).casefold() == S03.casefold() for v in c.get_editor_property('component_tags')):
                hits.append((a, c))
    if not hits:
        u.log('S47 mount: no S-03 assembly. Using the original array position.')
        return None
    require(len(hits) == 1, 'duplicate S-03 component name or tag.')
    a, c = hits[0]
    require(owners == [a] and list(map(str, a.tags)) == [S03_HOST]
            and a.get_level().get_outer().get_name() == 'SARO_Observatory'
            and a.get_editor_property('actor_guid').to_string().upper() == S03_ID
            and a.get_class().get_name() == 'StaticMeshActor'
            and not a.get_editor_property('is_editor_only_actor') and not a.get_attach_parent_actor(),
            'S-03 requires the original exterior arch in SARO_Observatory.')
    verify_s03_root(u, a)
    require(c.get_class().get_name() == 'SceneComponent' and c.get_name() == S03_NAME,
            'restore the S03Assembly scene component.')
    point = check_marker(a, c, S03)
    u.log(f'S47 mount: S-03 at {point} cm.')
    return point


def verify_s03_root(u, a, offset=(0., 0., 0.)):
    root = a.root_component
    require(isinstance(a, u.StaticMeshActor) and root and root == a.static_mesh_component
            and root.get_owner() == a and not root.get_attach_parent()
            and not root.get_editor_property('is_editor_only') and root.static_mesh
            and aligned(root.get_world_transform(), offset)
            and math.dist(xyz(root.get_world_transform().translation), offset) < .00001
            and root.static_mesh.get_path_name() == '/Game/Signal47/Art/Saro1986/V2/SM_SaroV2_ExteriorArch.SM_SaroV2_ExteriorArch',
            'unsupported S-03 host.')


def audit_archive(u, actors, *, creating=False):
    """Check both optional bench pickups together, without creating or moving anything."""
    guid, host, _, camera_name, _ = MOUNTS['SARO_Observatory']
    names = {CAMERA: camera_name, FILM: 'ReserveFilmPickup'}
    roles = {v.casefold() for v in names}
    reserved = {n.casefold() for n in names.values()}
    owners, hits = [], []
    for actor in actors:
        tags = {str(v).casefold() for v in actor.tags}
        require(not tags.intersection(roles), 'put archive pickup tags on components only.')
        bench = host.casefold() in tags
        if bench:
            owners.append(actor)
        for c in actor.get_components_by_class(u.ActorComponent):
            labels = {str(v).casefold() for v in c.get_editor_property('component_tags')}
            if (c.get_name().casefold() in reserved or roles.intersection(labels)
                    or (bench and isinstance(c, u.SceneComponent) and c != actor.root_component)):
                hits.append((actor, c))
    if not hits and not creating:
        return {}
    require(len(owners) == 1, 'missing or duplicate archive bench.')
    a = owners[0]
    require(isinstance(a, u.StaticMeshActor) and a.get_class().get_name() == 'StaticMeshActor'
            and list(map(str, a.tags)) == [host] and a.get_editor_property('actor_guid').to_string().upper() == guid
            and a.get_level().get_outer().get_path_name() == '/Game/Signal47/Maps/SARO_Observatory.SARO_Observatory'
            and not a.get_editor_property('is_editor_only_actor') and not a.get_attach_parent_actor(),
            'use the original archive bench in SARO_Observatory.')
    require(a.get_editor_property('hidden'), 'enable Actor Hidden In Game on the archive bench. SARO controls visibility.')
    root = a.root_component
    require(root and root == a.static_mesh_component and root.get_owner() == a and not root.get_attach_parent()
            and root.get_editor_property('visible') and not root.get_editor_property('hidden_in_game')
            and not root.get_editor_property('is_editor_only') and root.static_mesh
            and root.static_mesh.get_path_name() == '/Game/Signal47/Art/PhotoLab/SM_PhotoLab_ArchiveDetail.SM_PhotoLab_ArchiveDetail'
            and aligned(root.get_world_transform(), (0.,)*3)
            and math.dist(xyz(root.get_world_transform().translation), (0.,)*3) < .00001
            and a.get_actor_enable_collision() and root.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION,
            'invalid archive bench model, visibility, transform or collision.')
    result = {}
    for owner, c in hits:
        labels = list(map(str, c.get_editor_property('component_tags')))
        require(owner == a and c.get_class().get_name() == 'SceneComponent'
                and len(labels) == 1 and labels[0] in names and labels[0] not in result
                and c.get_name() == names[labels[0]], 'unexpected, untagged or duplicate archive pickup.')
        result[labels[0]] = check_marker(a, c, labels[0])
    return result


def audit_safelight(u, actors, *, creating=False):
    # Check the optional switch mount without changing the level.
    owners, hits = [], []
    for actor in actors:
        tags = [str(v).casefold() for v in actor.tags]
        require(SAFE.casefold() not in tags, 'use the safelight tag on a component only.')
        if SAFE_HOST.casefold() in tags:
            owners.append(actor)
        for c in actor.get_components_by_class(u.ActorComponent):
            if c.get_name().casefold() == SAFE_NAME.casefold() or any(
                    str(v).casefold() == SAFE.casefold() for v in c.get_editor_property('component_tags')):
                hits.append((actor, c))
    if not hits and not creating:
        return None
    require(len(owners) == 1 and len(hits) <= 1, 'missing or duplicate safelight owner or marker.')
    a = owners[0]
    require(isinstance(a, u.StaticMeshActor) and a.get_class().get_name() == 'StaticMeshActor'
            and list(map(str, a.tags)) == [SAFE_HOST] and a.get_editor_property('actor_guid').to_string().upper() == SAFE_ID
            and a.get_level().get_outer().get_path_name() == '/Game/Signal47/Maps/SARO_Observatory.SARO_Observatory'
            and not a.get_editor_property('is_editor_only_actor') and not a.get_attach_parent_actor(),
            'select the original Utility fittings in SARO_Observatory.')
    root = a.root_component
    require(root and root == a.static_mesh_component and root.get_owner() == a and not root.get_attach_parent()
            and root.get_editor_property('visible') and not root.get_editor_property('hidden_in_game')
            and not root.get_editor_property('is_editor_only') and root.static_mesh
            and root.static_mesh.get_path_name() == '/Game/Signal47/Art/PhotoLab/SM_PhotoLab_UtilityDetail.SM_PhotoLab_UtilityDetail'
            and aligned(root.get_world_transform(), (0.,)*3)
            and math.dist(xyz(root.get_world_transform().translation), (0.,)*3) < .00001,
            'unsupported Utility fittings model or transform.')
    # BindSaroPart requires both. A disabled owner masks the root's collision mode.
    require(a.get_actor_enable_collision() and root.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION,
            'Utility fittings need actor collision enabled and No Collision on the mesh.')
    if not hits:
        return None
    actor, c = hits[0]
    require(actor == a and c.get_name() == SAFE_NAME, 'unexpected safelight component or owner.')
    return check_marker(a, c, SAFE)


def audit_records_lamp(u, actors, *, creating=False):
    """Return the validated work table child, or None on a map without this marker."""
    owners, hits = [], []
    for a in actors:
        tags = [str(t).casefold() for t in a.tags]
        require(LAMP.casefold() not in tags, 'put the records lamp tag on the component only.')
        if LAMP_HOST.casefold() in tags:
            owners.append(a)
        for c in a.get_components_by_class(u.ActorComponent):
            if c.get_name().casefold() == LAMP_NAME.casefold() or any(
                    str(t).casefold() == LAMP.casefold() for t in c.get_editor_property('component_tags')):
                hits.append(c)
    if not hits and not creating:
        return None
    require(len(owners) == 1 and len(hits) <= 1, 'missing or duplicate work table or lamp mount.')
    a = owners[0]
    require(isinstance(a, u.StaticMeshActor) and a.get_class().get_name() == 'StaticMeshActor'
            and a.get_editor_property('actor_guid').to_string().upper() == LAMP_ID
            and list(map(str, a.tags)) == [LAMP_HOST] and not a.get_editor_property('is_editor_only_actor')
            and a.get_level().get_outer().get_path_name() == '/Game/Signal47/Maps/SARO_Observatory.SARO_Observatory'
            and a.get_editor_property('hidden') and not a.is_hidden_ed() and not a.get_attach_parent_actor(),
            'use the original Records_workTable in SARO_Observatory.')
    root = a.root_component
    require(root and root == a.static_mesh_component and root.get_owner() == a and not root.get_attach_parent()
            and not root.get_editor_property('is_editor_only') and root.get_editor_property('visible')
            and not root.get_editor_property('hidden_in_game') and root.static_mesh
            and root.static_mesh.get_path_name() == '/Game/RecordsRoom/SM_Rec_WorkTable.SM_Rec_WorkTable'
            and root.get_editor_property('mobility') == u.ComponentMobility.MOVABLE
            and a.get_actor_enable_collision() and root.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
            and aligned(root.get_world_transform(), (-365., 860., 0.))
            and math.dist(xyz(root.get_world_transform().translation), (-365., 860., 0.)) < .00001
            and list(root.get_children_components(True)) == hits
            and [s for s in a.get_components_by_class(u.SceneComponent) if s != root] == hits,
            'restore the original table, its transform and its only permitted child.')
    if hits:
        check_marker(a, hits[0], LAMP)
        return hits[0]
    return None


def edit_mount(u, *, reserve_film=False, s03=False, safelight=False, records_lamp=False):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(world and editor.get_game_world() is None, 'stop Play first.')
    level = world.get_name()
    require(level in MOUNTS and world.get_path_name() == f'/Game/Signal47/Maps/{level}.{level}',
            'open SARO_Observatory or Caliche_Town directly.')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel.')
    guid, tag, role, name, pos = MOUNTS[level]
    require(type(reserve_film) is bool and (not reserve_film or role == CAMERA),
            'reserve film needs the SARO archive bench.')
    require(type(s03) is bool and (not s03 or (role == CAMERA and not reserve_film)), 'select exactly one SARO mount.')
    require(type(safelight) is bool and (not safelight or (role == CAMERA and not reserve_film and not s03)),
            'select only the safelight mount in SARO.')
    require(type(records_lamp) is bool and (not records_lamp or
            (role == CAMERA and not reserve_film and not s03 and not safelight)), 'select only the records lamp in SARO.')
    if records_lamp:
        guid, tag, role, name, pos = LAMP_ID, LAMP_HOST, LAMP, LAMP_NAME, (58., -25., 77.)
    if safelight:
        guid, tag, role, name, pos = SAFE_ID, SAFE_HOST, SAFE, SAFE_NAME, (1280., -205., 135.)
    if s03:
        guid, tag, role, name, pos = S03_ID, S03_HOST, S03, S03_NAME, (950., -4200., 0.)
    if reserve_film:
        role, name, pos = FILM, 'ReserveFilmPickup', (1855., -235., 98.)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    selected = actors.get_selected_level_actors()
    require(len(selected) == 1, 'select only ' + tag)
    a = selected[0]
    require(a.get_editor_property('actor_guid').to_string().upper() == guid and list(map(str, a.tags)) == [tag]
            and a.get_level() == levels[0] and not a.get_attach_parent_actor() and not a.is_hidden_ed()
            and not a.get_editor_property('is_editor_only_actor'), 'wrong actor or attachment. Select ' + tag)
    owners = [b for b in actors.get_all_level_actors() if any(str(t).casefold() == tag.casefold() for t in b.tags)]
    require(owners == [a], 'duplicate or missing owner.')
    if role == SAFE:
        audit_safelight(u, actors.get_all_level_actors(), creating=True)
    root = a.root_component
    mesh = a.static_mesh_component
    require(root and not root.get_attach_parent() and mesh and mesh.static_mesh and mesh.get_owner() == a,
            'missing root or model.')
    if role == S03:
        import runpy
        from pathlib import Path
        arrays = runpy.run_path(str(Path(__file__).with_name('array_mounts.py')))
        added = arrays['add_missing'](u, actors, a, s03=True)
        u.log('S47 mount: added S03Assembly.' if added else 'S47 mount: kept S03Assembly.')
        return
    elif role in (CAMERA, FILM):
        audit_archive(u, actors.get_all_level_actors(), creating=True)
    elif role == LAMP:
        audit_records_lamp(u, actors.get_all_level_actors(), creating=True)
    elif role != SAFE:
        require(a.get_class().get_name() == 'S47ConventPart' and a.uses_mission_church()
                and mesh.get_attach_parent() == root and aligned(mesh.get_relative_transform(), (0.,)*3)
                and aligned(root.get_world_transform(), (803600., 209325., 631.5627861022949), -math.pi/2),
                'unsupported church arch or transform.')

    def extra():
        return [c for c in a.get_components_by_class(u.SceneComponent) if c not in (root, mesh)]

    def markers():
        allowed = (CAMERA, FILM) if role in (CAMERA, FILM) else (role,)
        result = {}
        for child in extra():
            tags = list(map(str, child.get_editor_property('component_tags')))
            require(len(tags) == 1 and tags[0] in allowed and tags[0] not in result,
                    'unexpected or duplicate component on the selected owner.')
            result[tags[0]] = (child, check_marker(a, child, tags[0]))
        for key in allowed:
            tagged = [c for c in a.get_components_by_class(u.ActorComponent)
                      if any(str(t).casefold() == key.casefold() for t in c.get_editor_property('component_tags'))]
            require(tagged == ([result[key][0]] if key in result else []),
                    'misplaced or duplicate role. Inspect component tags before editing.')
        return result

    current = markers()
    if role in current:
        child, loc = current[role]
        u.log(f'S47 mount: kept {child.get_name()} at {loc} cm. No changes.')
        return
    components = a.get_components_by_class(u.ActorComponent)
    require(not any(c.get_name().casefold() == name.casefold() for c in components),
            'conflicting component name.')
    subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_instance(a)
    require(handles, 'no instance handle.')
    params = u.AddNewSubobjectParams(parent_handle=handles[0], new_class=u.SceneComponent, blueprint_context=None)
    try:
        with u.ScopedEditorTransaction('Add ' + name):
            a.modify()
            handle, error = subsystem.add_new_subobject(params)
            require(not str(error), str(error))
            c, = [item for item in extra() if all(item != old for old, _ in current.values())]
            require(c.get_attach_parent() == root and subsystem.rename_subobject(handle, name),
                    'cannot attach or rename. Undo before saving.')
            c.modify()
            c.set_editor_property('component_tags', [u.Name(role)])
            c.set_editor_property('relative_location', u.Vector(*pos))
            require(markers() == {**current, role: (c, pos)}, 'unexpected mount change. Undo before saving.')
            if role in (CAMERA, FILM):
                require(audit_archive(u, actors.get_all_level_actors()).get(role) == pos, 'invalid archive pickup.')
            if role == LAMP:
                require(audit_records_lamp(u, actors.get_all_level_actors()) == c, 'invalid records lamp mount.')
            if role == SAFE:
                require(audit_safelight(u, actors.get_all_level_actors()) == pos, 'invalid safelight mount.')
    except Exception as exc:
        raise RuntimeError('S47 mount: creation failed. Check the selected actor, undo any partial addition '
                           'before saving. ' + str(exc)) from exc
    u.log(f'S47 mount: added {name}. Adjust its relative Location in Details. Run again to check before saving.')


if __name__ == '__main__':
    import unreal
    edit_mount(unreal)
