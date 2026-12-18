"""Single Town inventory. New decoration and one Mesa replacement share exactly 1100 original actors."""
import hashlib
import math
import re

MAP = '/Game/Signal47/Maps/Caliche_Town'
GUID = '01A26A53563C7C599AF9FF1FEE42ED2F'
ROLE = 'S47TownPart.diner.backPot105'
RETIRED = 'S47Retired.diner.backPot105.'
SHAPE = '/Engine/BasicShapes/Cylinder.Cylinder'
CHROME = '/Game/MesaDiner/Materials/M_Mesa_Chrome.M_Mesa_Chrome'
CERAMIC = '/Game/MesaDiner/Materials/M_Mesa_Ceramic.M_Mesa_Ceramic'
POS = (797230., 199845., 587.9006389843889)


def need(ok, why):
    if not ok:
        raise RuntimeError('Town inventory: ' + why)


TOWN = 'Caliche_Town'
PREFIX = 'S47TownDecor.'
# Sealed 630d inventory, including the north sign. No generic extra actor allowance.
BASE = 'c1ba9a5152386f6befabd59f55e97084ae1f1dbc1978472641a63d89ba1f4d21'


def guid(a):
    g = a.get_editor_property('actor_guid').to_string().upper()
    need(re.fullmatch('[0-9A-F]{32}', g) and int(g, 16), 'invalid GUID')
    return g


def tags(a):
    return list(map(str, a.tags))


def marked(a):
    return any(tag.casefold().startswith(PREFIX.casefold()) for tag in tags(a))


def decor_part(u, a, ready):
    need(a.get_class().get_name() == 'StaticMeshActor' and not a.get_editor_property('is_editor_only_actor')
         and not a.get_attach_parent_actor() and not a.get_attached_actors(), 'standalone StaticMeshActor required')
    c = a.static_mesh_component
    need(c and c == a.root_component and c.get_owner() == a and not c.get_attach_parent()
         and not c.get_editor_property('is_editor_only') and not c.get_editor_property('component_tags')
         and list(a.get_components_by_class(u.ActorComponent)) == [c], 'unexpected component or role')
    need(c.static_mesh and c.get_materials() and all(c.get_materials()) and c.get_editor_property('visible')
         and not c.get_editor_property('hidden_in_game') and not c.get_editor_property('body_instance').get_editor_property('simulate_physics'),
         'use a visible passive mesh with complete materials')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    need(all(map(math.isfinite, (p.x,p.y,p.z,q.x,q.y,q.z,q.w,s.x,s.y,s.z))) and min(s.x,s.y,s.z)>0,
         'finite pose and positive scale required')
    if ready:
        need(tags(a) == [PREFIX+guid(a)] and a.get_editor_property('hidden') and not a.get_actor_enable_collision()
             and not c.get_editor_property('generate_overlap_events') and not c.get_editor_property('can_ever_affect_navigation')
             and not c.get_editor_property('use_default_collision')
             and c.get_editor_property('body_instance').get_editor_property('collision_enabled') == u.CollisionEnabled.NO_COLLISION,
             'stale decoration tag, visibility or collision')
    return c


def check_part(u, a, retired, material, position=POS):
    need(a.get_class().get_name() == 'StaticMeshActor' and not a.get_editor_property('is_editor_only_actor')
         and not a.get_attach_parent_actor() and not a.get_attached_actors()
         and str(a.get_folder_path()) == 'Baked/Town/diner', 'wrong owner or attachment')
    c = a.static_mesh_component
    need(c and c == a.root_component and c.get_owner() == a and not c.get_attach_parent()
         and list(a.get_components_by_class(u.ActorComponent)) == [c] and not c.get_editor_property('component_tags')
         and c.get_editor_property('mobility') == u.ComponentMobility.STATIC
         and not c.get_editor_property('is_editor_only'), 'unexpected component')
    need(a.get_editor_property('hidden') == retired and a.get_actor_enable_collision() != retired
         and c.get_editor_property('visible') != retired and not c.get_editor_property('hidden_in_game')
         and c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
         and c.get_editor_property('body_instance').get_editor_property('collision_enabled') == u.CollisionEnabled.NO_COLLISION, 'visibility or collision mismatch')
    need(c.static_mesh and c.static_mesh.get_path_name() == SHAPE
         and [m.get_path_name() if m else None for m in c.get_materials()] == [material], 'unexpected model or material')
    t = c.get_world_transform()
    p, q, s = t.translation, t.rotation, t.scale3d
    need(math.dist((p.x, p.y, p.z), position) < 1.e-5 and math.dist((q.x, q.y, q.z, abs(q.w)), (0., 0., 0., 1.)) < 1.e-6
         and math.dist((s.x, s.y, s.z), (.26, .26, .18)) < 1.e-6, 'unexpected shelf transform')
    return c


def _shelf_clear(u, actors, source, replacement=None, position=POS):
    for actor in actors:
        if actor == source or actor == replacement:
            continue
        for c in actor.get_components_by_class(u.StaticMeshComponent):
            p = c.get_world_transform().translation
            need(math.dist((p.x, p.y, p.z), position) > 1.e-5, 'another mesh occupies the shelf point')


def _active_shelf(u, town, replacement):
    """Only the active pot travels. Retired originals stay at their archived position."""
    # A tagged replacement can travel only in the measured fixed frame.
    from pathlib import Path
    import runpy
    mesa = runpy.run_path(str(Path(__file__).with_name('select_mesa.py')))
    parts, _, _ = mesa['roster'](town, replacement.get_level(), globals())
    shell, = [part for part in parts if mesa['PREFIX'] + 'SM_MesaV2_Shell' in tags(part)]
    dy = shell.get_actor_transform().translation.y - 199995.
    need(dy in (0., 10.), 'unverified Mesa shift')
    pivots = {
        'S47Anchor.town.seat.diner_window': (797955., 200460., 420.90063095092773),
        'S47Anchor.town.stage.diner_window': (799100., 200500., 680.9006389843893),
    }
    for part in parts:
        key = next(t for t in tags(part) if t in pivots or t.startswith(mesa['PREFIX']))
        if key in pivots or key.startswith(mesa['PREFIX'] + 'SM_MesaV2_'):
            x, y, z = pivots.get(key, (797995., 199995., 430.9006389843889))
            v = part.get_actor_transform().translation
            need(math.dist((v.x, v.y, v.z), (x, y + dy, z)) < 1.e-5, 'incomplete Mesa frame')
    return (POS[0], POS[1] + dy, POS[2])


def radio_board(u, actors, level):
    """Only this optional, validated child may be excluded from the sealed Town inventory."""
    role = 'S47Placement.RadioBoard'
    model = 'SM_TR_Radio_Interior_Reception'
    tag = 'S47TownPart.radio.' + model
    owner_id = '01A26A022AD4713F9EF876482D1C8CB0'
    mesh = '/Game/TownRemodel/Radio/' + model + '.' + model

    def pose(t, xyz):
        return (all(abs(getattr(t.translation, k)-v) <= .0001 for k, v in zip('xyz', xyz))
                and all(abs(getattr(t.rotation, k)) <= .000001 and abs(getattr(t.scale3d, k)-1.) <= .000001 for k in 'xyz')
                and abs(abs(t.rotation.w)-1.) <= .000001)

    actors = list(actors)
    boards, owners = [], []
    for a in actors:
        tags = list(map(str, a.tags))
        if any(t.casefold().startswith('s47placement.') and t != 'S47Placement.Room6Bed' for t in tags):
            need(tags == [role], 'RadioBoard spelling or extra role')
            boards.append(a)
        if any(t.casefold().startswith(tag.casefold()) for t in tags):
            need(tags == [tag], 'radio reception spelling or extra role')
            owners.append(a)
    need(len(boards) <= 1 and len(owners) == 1, 'multiple RadioBoard markers or missing/duplicate reception')
    need(all(a in boards for a in actors if a.get_class() == u.TargetPoint.static_class()
                and a.get_attach_parent_actor() == owners[0]), 'unmarked reception TargetPoint')
    if not boards:
        return None
    owner, a = owners[0], boards[0]
    need(all(obj.get_level() == level and obj.get_outer() == level and not obj.is_hidden_ed()
                and not obj.get_editor_property('is_editor_only_actor') for obj in (owner, a)),
            'RadioBoard and reception must be visible in the Town editor')
    gid = guid(a)
    need(sum(guid(v) == gid for v in actors) == 1,
            'RadioBoard invalid or duplicate GUID')
    need(guid(owner) == owner_id and owner.get_class() == u.StaticMeshActor.static_class()
            and not owner.get_attach_parent_actor() and not owner.get_editor_property('hidden')
            and owner.get_actor_enable_collision(), 'wrong RadioBoard host')
    root = owner.root_component
    need(root and root == owner.static_mesh_component and root.get_owner() == owner
            and not root.get_attach_parent() and root.static_mesh and root.static_mesh.get_path_name() == mesh
            and not root.get_editor_property('is_editor_only') and root.get_editor_property('visible')
            and not root.get_editor_property('hidden_in_game')
            and list(owner.get_components_by_class(u.PrimitiveComponent)) == [root],
            'invalid radio reception component')
    # UE 5.8 Actor.cpp GetComponentsBoundingBox only includes registered primitives.
    _, extent = owner.get_actor_bounds(False, False)
    origin = (802000., 203640., 444.2167)
    need(all(0 < getattr(extent, k) < math.inf for k in 'xyz')
            and pose(owner.get_actor_transform(), origin) and pose(root.get_world_transform(), origin),
            'unregistered, empty or transformed radio reception')
    c = a.root_component
    need(a.get_class() == u.TargetPoint.static_class() and a.get_attach_parent_actor() == owner
            and a.get_editor_property('hidden') and not a.get_actor_enable_collision()
            and not a.get_components_by_class(u.StaticMeshComponent)
            and c and c.get_class().get_name() == 'SceneComponent' and c.get_owner() == a
            and c.get_attach_parent() == root and str(c.get_attach_socket_name()) == 'None'
            and not c.get_editor_property('component_tags')
            and not any(c.get_editor_property(k) for k in ('is_editor_only', 'absolute_location',
                                                          'absolute_rotation', 'absolute_scale')),
            'RadioBoard needs a plain TargetPoint attached directly to the reception root')
    local = c.get_relative_transform()
    x = local.translation.x
    world = (origin[0]+x, origin[1]-667., origin[2]+150.)
    need(355. <= x <= 365. and pose(local, (x, -667., 150.))
            and pose(c.get_world_transform(), world) and pose(a.get_actor_transform(), world),
            'RadioBoard local X 355..365, Y -667, Z 150 cm with identity rotation and unit scale')
    return a


def audit(u, actors, candidate=None, *, mesa_trial=False):
    actors = list(actors)
    level = next((a.get_level() for a in actors if a.get_level().get_outer().get_name() == TOWN), None)
    need(level is not None, 'open Caliche_Town')
    return audit_level(u, actors, level, candidate, mesa_trial=mesa_trial)[:2]


def audit_level(u, actors, level, candidate=None, *, mesa_trial=False):
    actors = list(actors)
    board = radio_board(u, actors, level)
    if board is not None:
        need(candidate != board, 'a gameplay marker cannot become decoration')
        actors = [a for a in actors if a != board]
    pots, decor = _audit_inventory(u, actors, candidate, mesa_trial=mesa_trial)
    return pots, decor, board


def _audit_inventory(u, actors, candidate=None, *, mesa_trial=False):
    """Return (Mesa replacements, registered extras including a single pending decoration).
    The original shelf owner stays in BASE, even while retired.
    """
    actors = list(actors)
    town, base, decorations, sources, active, retired = [], [], {}, [], [], []
    seen = set()
    for a in actors:
        ident = guid(a)
        need(ident not in seen, 'duplicate GUID')
        seen.add(ident)
        labels = tags(a)
        is_active = any(t.casefold() == ROLE.casefold() for t in labels)
        is_old = any(t.casefold().startswith(RETIRED.casefold()) for t in labels)
        decor = marked(a)
        if a.get_level().get_outer().get_name() != TOWN:
            need(not (is_active or is_old or decor or ident == GUID or a == candidate), 'role outside Town')
            continue
        town.append(a)
        if ident == GUID:
            sources.append(a)
        if is_active:
            active.append(a)
        if is_old:
            retired.append(a)
        if decor or a == candidate:
            need(not (is_active or is_old or ident == GUID), 'mixed gameplay and decoration roles')
            decorations[ident] = decor_part(u, a, a != candidate)
        elif not is_active or ident == GUID:
            base.append(ident)
    need(len(base) == 1100 and hashlib.sha256('\n'.join(sorted(base)).encode()).hexdigest() == BASE,
         'base Town changed or another actor is unregistered')
    need(len(sources) == len(active) == 1 and len(retired) <= 1, 'missing or duplicate Mesa role')
    source, replacement = sources[0], active[0]
    need(tags(replacement) == [ROLE], 'duplicate or mixed active role')
    if retired:
        need(retired == sources and source != replacement and tags(source) == [RETIRED + guid(replacement)]
             and source.get_actor_label() == 'Diner_backPot105' and source.get_level() == replacement.get_level(),
             'retired actor must point to its active replacement')
        check_part(u, source, True, CHROME)
        position = _active_shelf(u, town, replacement) if mesa_trial else POS
        check_part(u, replacement, False, CERAMIC, position)
        if position != POS:
            _shelf_clear(u, actors, source, replacement, position)
        _shelf_clear(u, actors, source, replacement)
    else:
        need(source == replacement and source.get_class().get_name() == 'StaticMeshActor'
             and not source.get_editor_property('is_editor_only_actor') and not source.get_editor_property('hidden')
             and source.get_actor_enable_collision(), 'inactive or missing original')
        c = source.static_mesh_component
        need(c and c == source.root_component and c.get_owner() == source and c.static_mesh
             and not c.get_editor_property('is_editor_only') and not c.get_editor_property('hidden_in_game')
             and c.get_editor_property('visible') and c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION,
             'missing, hidden or colliding original mesh')
    if candidate is not None:
        need(candidate in town and guid(candidate) in decorations, 'unknown decoration')
        copied = tags(candidate)
        need(not copied or any(copied == [PREFIX + k] for k in decorations if k != guid(candidate)),
             'select an untagged new actor or a copy of registered decoration')
    for c in decorations.values():
        p = c.get_world_transform().translation
        for b in town:
            if b == c.get_owner():
                continue
            for d in b.get_components_by_class(u.StaticMeshComponent):
                v = d.get_world_transform().translation
                need(math.dist((v.x, v.y, v.z), (p.x, p.y, p.z)) > .01, 'move the object clear of occupied pivots')
    need(len(town) == len(base) + len(retired) + len(decorations), 'unaccounted Town actor')
    return len(retired), len(decorations)


def retired_count(u, actors):
    return audit(u, actors)[0]


def inventory(u, actors, candidate=None):
    return audit(u, actors, candidate)[1]


def replace_selected(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    need(world and editor.get_game_world() is None and world.get_path_name() == MAP+'.Caliche_Town'
         and len(u.EditorLevelUtils.get_levels(world)) == 1, 'stop Play and open Caliche_Town alone')
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    selected = list(ed.get_selected_level_actors())
    need(len(selected) == 1, 'select only Diner_backPot105')
    a = selected[0]
    actors = list(ed.get_all_level_actors())
    if retired_count(u, actors):
        need(guid(a) == GUID or tags(a) == [ROLE], 'select the original or its replacement')
        u.log('Mesa shelf: existing replacement verified. Nothing changed.')
        return
    need(guid(a) == GUID and a in actors and tags(a) == [ROLE] and a.get_actor_label() == 'Diner_backPot105'
         and not a.is_hidden_ed(), 'select the original chrome pot')
    c = check_part(u, a, False, CHROME)
    _shelf_clear(u, actors, a)
    paint = u.EditorAssetLibrary.load_asset(CERAMIC)
    need(paint and paint.get_path_name() == CERAMIC, 'missing ceramic')
    ids = {guid(x) for x in actors}
    need(len(ids) == len(actors), 'duplicate GUID')
    b = None
    with u.ScopedEditorTransaction('Replace Mesa shelf pot'):
        a.modify()
        c.modify()
        try:
            a.set_editor_property('tags', [])
            need(not tags(a), 'unable to release old role')
            b = ed.duplicate_actor(a, world, u.Vector(0, 0, 0))
            need(b and b != a and guid(b) not in ids and not tags(b), 'not a fresh copy')
            b.modify()
            d = check_part(u, b, False, CHROME)
            d.modify()
            # The editor clipboard rounds transform components to six decimals.
            # Both roots are unattached. Restore location from the selected actor,
            # then verify before transferring its role or disabling its collision.
            p = a.get_actor_location()
            d.set_editor_property('relative_location', p)
            v = b.get_actor_location()
            need((v.x, v.y, v.z) == (p.x, p.y, p.z), 'replacement pivot changed')
            d.set_material(0, paint)
            a.set_actor_hidden_in_game(True)
            a.set_actor_enable_collision(False)
            c.set_visibility(False, False)
            a.set_editor_property('tags', [u.Name(RETIRED + guid(b))])
            b.set_editor_property('tags', [u.Name(ROLE)])
            after = list(ed.get_all_level_actors())
            need(len(after) == len(actors)+1 and {guid(x) for x in after} == ids | {guid(b)}
                 and retired_count(u, after) == 1, 'unexpected actor change')
        except Exception as error:
            if b and b != a and guid(b) not in ids:
                b.set_editor_property('tags', [])
                b.set_actor_hidden_in_game(True)
                b.set_actor_enable_collision(False)
                b.root_component.set_visibility(False, False)
            a.set_actor_hidden_in_game(False)
            a.set_actor_enable_collision(True)
            c.set_visibility(True, False)
            a.set_editor_property('tags', [u.Name(ROLE)])
            raise RuntimeError('Mesa shelf: undo the transaction before saving. '+str(error)) from error
    u.log('Mesa shelf: active ceramic replacement '+guid(b)+'. Original inactive. Check before saving.')


def approve_selected(u):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    need(world and editor.get_game_world() is None and world.get_path_name() == MAP+'.Caliche_Town'
         and len(u.EditorLevelUtils.get_levels(world)) == 1, 'stop Play and open Caliche_Town directly')
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    selection = list(ed.get_selected_level_actors())
    actors = list(ed.get_all_level_actors())
    need(len(selection) == 1 and selection[0] in actors and not selection[0].is_hidden_ed(), 'select one visible actor')
    a = selection[0]
    key = PREFIX + guid(a)
    if tags(a) == [key]:
        inventory(u, actors)
        u.log('Verified existing decoration '+key)
        return
    count = inventory(u, actors, a)
    c = a.static_mesh_component
    with u.ScopedEditorTransaction('Register selected Town decoration'):
        a.modify()
        c.modify()
        c.set_collision_profile_name('NoCollision')
        c.set_editor_property('generate_overlap_events', False)
        c.set_editor_property('can_ever_affect_navigation', False)
        a.set_actor_enable_collision(False)
        a.set_actor_hidden_in_game(True)
        a.set_editor_property('tags', [u.Name(key)])
        need(inventory(u, list(ed.get_all_level_actors())) == count, 'undo before saving')
    u.log('Registered '+key+'. Check placement and save manually.')
