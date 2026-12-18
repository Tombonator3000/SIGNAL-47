"""Select the original Operations desk and nine props in SARO_Observatory.
Select the separate tabletop accessories when present. Never move the room or plug.
"""
import math

DALE = 'S47SaroPart.dale.'
WORLD = '/Game/Signal47/Maps/SARO_Observatory.SARO_Observatory'


def require(ok, message):
    if not ok:
        raise RuntimeError('S47 Operations: ' + message)


WORKTABLE = DALE + 'dale-worktable'
WORKTABLE_GUID = '01A273306EF378D881CF3D25156774DD'
WORKTABLE_MESH = ('/Game/Free/Office/retro_office_props/StaticMeshes/'
                  'retro_office_props_PI_TankerDesk.retro_office_props_PI_TankerDesk')
# SARO 630 world positions in cm. Only the nine contents follow the table.
TABLE_GROUP = {
    DALE + 'dale-desk-pending-folder': ('01A26BBED54C71C4AA53E242E42B5265', (31.0, 1003.7, 84.884)),
    DALE + 'dale-desk-pending-loose-sheet': ('01A26BBED54C79E8811941B6DBAB8DC5', (30.6, 1002.0, 92.56)),
    DALE + 'dale-desk-pending-notebook': ('01A26BBED54D7304ABEB886F4A00967F', (29.0, 1002.6, 91.68)),
    DALE + 'dale-desk-pending-overflow': ('01A26BBED54D7123BA6812BB3F894B11', (30.6, 1003.3, 85.02)),
    DALE + 'dale-desk-pending-paper-bundle': ('01A26BBED54D78DBBC557DB6E00B90C0', (31.0, 1003.7, 79.926)),
    DALE + 'dale-desk-telephone': ('01A26BBED54D7BED9D2D0DD4C04891BA', (58.0, 1001.5, 80.0)),
    DALE + 'dale-desk-typewriter': ('01A26BBED54E709EA3A150F089358878', (-2.0, 995.0, 80.0)),
    DALE + 'dale-desk-used-stapler': ('01A26BBED54E767AA799320FE9DDA86F', (107.8, 1005.3, 80.0)),
    DALE + 'dale-desk-working-pen': ('01A26BBED54E7ED3AD376FCD667FC224', (42.5, 978.0, 80.5)),
}


def inspect_group(unreal, parts, *, absent=()):
    # County alone supplies original soft placements after its missing-package checks.
    # Interactive selection always requires ten live models.
    require(set(absent) <= TABLE_GROUP.keys(), 'unexpected absent role')
    desk = parts.get(WORKTABLE)
    require(desk and desk.get_placement_mesh_path() == WORKTABLE_MESH, 'missing or replaced worktable')
    dy = desk.get_actor_transform().translation.y - 973.
    require(0. <= dy <= 2., 'desk world Y must be 973 to 975 cm')
    for key, (owner, xyz) in {WORKTABLE: (WORKTABLE_GUID, (37., 973., 1.)), **TABLE_GROUP}.items():
        part = parts.get(key)
        require(part and part.get_editor_property('actor_guid').to_string().upper() == owner
                and part.get_class() == unreal.S47OptionalMeshPart.static_class()
                and not part.get_editor_property('is_editor_only_actor') and not part.is_hidden_ed()
                and not part.get_attach_parent_actor() and not part.root_component.get_attach_parent(),
                'Dale worktable owner ' + key)
        c = part.static_mesh_component
        if key in absent:
            require(c is None and not part.get_components_by_class(unreal.StaticMeshComponent)
                    and list(map(str, part.tags)) == [key] and not part.get_attached_actors()
                    and not any(part.get_placement_material_path(i)
                                for i in range(len(part.get_editor_property('materials')))),
                    'invalid absent placement ' + key)
            t = part.get_actor_transform()
            p, q, s = t.translation, t.rotation, t.scale3d
            require(math.dist((p.x, p.y, p.z), (xyz[0], xyz[1]+dy, xyz[2])) <= .00001
                    and all(math.isfinite(v) and v > 0. for v in (s.x, s.y, s.z))
                    and abs(sum(v*v for v in (q.x, q.y, q.z, q.w))-1.) < .00001,
                    'invalid absent pose ' + key)
            continue
        require(c and c.static_mesh and c.get_owner() == part and c.get_attach_parent() == part.root_component
                and list(part.get_components_by_class(unreal.StaticMeshComponent)) == [c]
                and c.static_mesh.get_path_name() == part.get_placement_mesh_path()
                and list(map(str, part.tags)) == [key] and not part.get_attached_actors()
                and not c.get_editor_property('is_editor_only')
                and c.static_mesh.get_num_lods() > 0 and c.static_mesh.get_num_triangles(0) > 0
                and unreal.S47OptionalMeshPart.has_placement_responses(c, True), 'Dale component ' + key)
        for t in (part.get_actor_transform(), c.get_world_transform()):
            p = t.translation
            require(math.dist((p.x, p.y, p.z), (xyz[0], xyz[1]+dy, xyz[2])) <= .00001,
                    'Dale group displacement ' + key)
            if key == WORKTABLE:
                q = t.rotation
                require(all(abs(v) <= .000001 for v in (q.x, q.y, q.w, abs(q.z)-1.))
                        and all(abs(getattr(t.scale3d, axis)-1.) <= .000001 for axis in 'xyz'),
                        'Dale worktable orientation or scale')
        slots = c.get_num_materials()
        overrides = part.get_editor_property('materials')
        if key == WORKTABLE:
            require(slots == 1 and c.get_material(0) and len(overrides) <= 1, 'worktable material')
        for i in range(len(overrides)):
            ref = part.get_placement_material_path(i)
            if ref:
                require(i < slots and c.get_material(i) and c.get_material(i).get_path_name() == ref,
                        f'unresolved material {key} slot {i}')
    return dy


DRESSING_SCHEMA = 'S47Schema.DaleDressing1'
FIXED = DALE + 'dale-dressing-fixed'
ACCESSORIES = DALE + 'dale-desk-accessories'
CABLE = DALE + 'dale-desk-cable'
DECOR = {FIXED: 'DressingFixed', ACCESSORIES: 'DeskAccessories', CABLE: 'DeskCable'}
FOLDER = '/Game/Signal47/Art/Office/DeskParts/'
# Replace only from a verified cold read, prior to adopting the new level.
DECOR_IDS = {"S47SaroPart.dale.dale-desk-accessories": "01A273763B4070F6B881C8464959B480", "S47SaroPart.dale.dale-desk-cable": "01A273763B4179B895B3514BBADC6E58", "S47SaroPart.dale.dale-dressing-fixed": "01A273763B3D7C24A649D6396A3CC4CE"}


def decor_path(key, code):
    asset = 'SM_Office_' + DECOR[key]
    if key == CABLE and code:
        asset += f'_Y{code:04d}'
    return FOLDER + asset + '.' + asset


def check_decor(u, parts, ids, marker, dy, *, fitting=False):
    present = set(parts).intersection(DECOR)
    if not present and marker is None:
        return
    require(present == set(DECOR) == set(ids) and marker, 'missing dressing owner or marker')
    require(marker.get_class() == u.TargetPoint.static_class()
            and marker.get_editor_property('actor_guid').to_string().upper() == '01A26AB18DC07FFDA6C0BC82EFAA6526'
            and not marker.get_editor_property('is_editor_only_actor')
            and list(map(str, marker.tags)) == ['S47Baked.SARO_Observatory', 'S47Schema.DaleDesk1', DRESSING_SCHEMA],
            'unexpected dressing declaration')
    code = round(1000 * dy)
    require(abs(dy - code / 1000.) <= .00001 and (dy == 0 or 1 <= code <= 2000), 'use 0.001 cm desk increments')
    for key in DECOR:
        part = parts[key]
        require(part.get_class() == u.S47OptionalMeshPart.static_class()
                and part.get_editor_property('actor_guid').to_string().upper() == ids[key]
                and not part.get_editor_property('is_editor_only_actor') and not part.is_hidden_ed()
                and not part.get_attach_parent_actor() and not part.root_component.get_attach_parent()
                and not part.get_attached_actors() and list(map(str, part.tags)) == [key], 'unexpected owner ' + key)
        comp = part.static_mesh_component
        require(comp and comp.static_mesh and comp.get_owner() == part
                and comp.get_attach_parent() == part.root_component
                and list(part.get_components_by_class(u.StaticMeshComponent)) == [comp]
                and not comp.get_editor_property('is_editor_only')
                and u.S47OptionalMeshPart.has_placement_responses(comp, True)
                and comp.get_editor_property('cast_shadow') == part.get_editor_property('cast_shadow'),
                'invalid room component ' + key)
        current = part.get_placement_mesh_path()
        expected = _offset(current) if fitting and key == CABLE else code
        require(comp.static_mesh.get_path_name() == current == decor_path(key, expected),
                'fit the desk cable before saving' if key == CABLE else 'wrong dressing model ' + key)
        for t in (part.get_actor_transform(), comp.get_world_transform()):
            p, r, scale = t.translation, t.rotation, t.scale3d
            require(math.dist((p.x,p.y,p.z), (0., dy if key == ACCESSORIES else 0., 0.)) <= .00001
                    and all(abs(k) <= .000001 for k in (r.x,r.y,r.z,abs(r.w)-1.,scale.x-1.,scale.y-1.,scale.z-1.)),
                    'unexpected transform ' + key)
        count = comp.get_num_materials()
        overrides = len(part.get_editor_property('materials'))
        require(0 < count and overrides <= count, 'wrong material count ' + key)
        for i in range(count):
            ref = part.get_placement_material_path(i) if i < overrides else None
            mat = comp.get_material(i)
            require(mat and (not ref or ref == mat.get_path_name()), 'unresolved dressing material ' + key)


def select_dale(u):
    return _selection(u, fitting=False)


def _selection(u, *, fitting):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    require(editor.get_game_world() is None and world and world.get_path_name() == WORLD,
            'stop Play and open SARO_Observatory directly')
    levels = u.EditorLevelUtils.get_levels(world)
    require(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel')
    ed = u.get_editor_subsystem(u.EditorActorSubsystem)
    old = list(ed.get_selected_level_actors())
    roles = [WORKTABLE, *TABLE_GROUP]
    marker = dressing_marker = None
    decor_meshes, soft_decor, soft_desks = [], [], []
    by_name = {key.casefold(): key for key in [*roles, *DECOR]}
    parts, desks = {}, []
    for actor in ed.get_all_level_actors():
        for tag in map(str, actor.tags):
            if tag.casefold() == DRESSING_SCHEMA.casefold():
                require(dressing_marker is None, 'duplicate dressing marker')
                dressing_marker = actor
            if tag.casefold() == 's47schema.daledesk1':
                require(marker is None and actor.get_level() == levels[0], 'duplicate or misplaced dressing marker')
                marker = actor
            if tag.casefold() in by_name:
                require(tag == by_name[tag.casefold()], 'unexpected tag spelling ' + tag)
                require(tag not in parts and actor.get_level() == levels[0], 'duplicate or wrong level ' + tag)
                parts[tag] = actor
        if isinstance(actor, u.S47OptionalMeshPart):
            path = actor.get_placement_mesh_path().casefold()
            if path.startswith(FOLDER.casefold()):
                soft_decor.append(actor)
            if path == WORKTABLE_MESH.casefold():
                soft_desks.append(actor)
        for c in actor.get_components_by_class(u.StaticMeshComponent):
            if c.static_mesh and c.static_mesh.get_path_name() == WORKTABLE_MESH:
                desks.append(actor)
            if c.static_mesh and c.static_mesh.get_path_name().casefold().startswith(FOLDER.casefold()):
                decor_meshes.append(actor)
    require(marker and marker.get_class() == u.TargetPoint.static_class()
            and marker.get_editor_property('actor_guid').to_string().upper() == '01A26AB18DC07FFDA6C0BC82EFAA6526'
            and not marker.get_editor_property('is_editor_only_actor'), 'missing or replaced desk marker')
    stamps = list(map(str, marker.tags))
    base = ['S47Baked.SARO_Observatory', 'S47Schema.DaleDesk1']
    require(stamps == base+[DRESSING_SCHEMA], 'expected complete Dale desk and split dressing marker')
    split = len(stamps) > len(base)
    require(dressing_marker == (marker if split else None), 'misplaced dressing marker')
    if split or soft_decor or decor_meshes or set(parts).intersection(DECOR):
        require(split and soft_decor == decor_meshes and all(k in parts for k in DECOR) and len(decor_meshes) == 3
                and all(decor_meshes.count(parts[k]) == 1 for k in DECOR), 'incomplete or duplicate dressing')
        roles.append(ACCESSORIES)
    require(len(old) in (1, len(roles)), 'select one original member or the complete desk')
    require(all(k in parts for k in roles) and desks == soft_desks == [parts[WORKTABLE]], 'incomplete or duplicate worktable')
    group = [parts[key] for key in roles]
    require(all(a in group for a in old) and (len(old) == 1 or all(a in old for a in group)),
            'mixed selection')
    dy = inspect_group(u, parts)
    check_decor(u, parts, DECOR_IDS, marker if split else None, dy, fitting=fitting)
    require(all(u.S47WorldEditorTools.can_move_in_editor(a) for a in group), 'locked desk or prop')
    if fitting:
        require(split and len(old) == 11, 'select the entire desk and all ten contents first')
        require(u.S47WorldEditorTools.can_move_in_editor(parts[CABLE]), 'locked lamp cable')
        return group, dy, parts[CABLE]
    if len(old) == 1:
        try:
            ed.set_selected_level_actors(group)
            selected = list(ed.get_selected_level_actors())
            require(len(selected) == len(group) and all(a in selected for a in group), 'check groups and filters')
        except BaseException:
            ed.set_selected_level_actors(old)
            require(list(ed.get_selected_level_actors()) == old, 'verify selection manually')
            raise
    u.log(f'Operations: {len(group)} actors selected. World Y offset {dy:.6f} cm (0 to +2). Nothing moved or saved.')
    return group, dy


def _offset(path):
    import re
    if path == decor_path(CABLE, 0):
        return 0
    m = re.search(r'_Y([0-9]{4})$', path)
    require(m and 1 <= int(m[1]) <= 2000 and path == decor_path(CABLE, int(m[1])),
            'unrecognized lamp cable, refusing to replace it')
    return int(m[1])


def fit_dale_cable(u):
    """Apply only to a validated selection. Existing mesh packages are read-only."""
    import os
    from pathlib import Path
    group, dy, owner = _selection(u, fitting=True)
    code = round(1000 * dy)
    lib = u.EditorAssetLibrary
    source_path = decor_path(CABLE, 0)
    master = lib.load_asset(source_path.split('.')[0])
    require(master and master.get_path_name() == source_path, 'missing original cable')
    previous = owner.static_mesh_component.static_mesh
    old_code = _offset(previous.get_path_name())

    def validate(mesh, shift, create=False):
        require(mesh and mesh.get_path_name() == decor_path(CABLE, shift), 'redirected cable')
        if shift:
            status = u.S47SaroSeamTools.fit_desk_cable(master, mesh, shift, not create)
            require(status == 'OK', str(status))
        else:
            require(mesh == master, 'unexpected original')

    validate(previous, old_code)
    if old_code == code:
        dirty = {p.get_name() for p in u.EditorLoadingAndSavingUtils.get_dirty_content_packages()}
        package = previous.get_path_name().split('.')[0]
        if package in dirty:
            u.log('Operations cable already fits. Save ' + package + ' before the map.')
        else:
            u.log('Operations cable already fits. Nothing changed.')
        return previous
    target = master
    if code:
        path = decor_path(CABLE, code)
        package = path.split('.')[0]
        target = u.find_object(None, path)
        if not target and lib.does_asset_exist(package):
            target = lib.load_asset(package)
            require(target, 'could not load the existing cable')
        if not target:
            require(not u.SourceControl.is_enabled(), 'disable source control before creating a new cable')
            folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / FOLDER[6:]
            file = folder / (package.rsplit('/', 1)[-1] + '.uasset')
            require(folder.is_dir() and not any(p.stem.casefold() == file.stem.casefold() for p in folder.iterdir()),
                    'occupied cable package')
            try:
                target = lib.duplicate_asset(source_path.split('.')[0], package)
                require(not os.path.lexists(file), 'unexpected save during duplication')
                validate(target, code, create=True)
                validate(target, code)
            except BaseException:
                u.log_error('Cable creation failed. Inspect ' + package +
                            ' and discard any new unsaved copy before retrying. Do not save the map.')
                raise
        else:
            validate(target, code)
    else:
        validate(master, 0)
    # Asset creation is separate from the undoable level edit. Never delete or replace an asset on error.
    with u.ScopedEditorTransaction('Fit Operations lamp cable'):
        owner.modify()
        try:
            owner.set_editor_property('mesh', target)
            owner.refresh_part()
            require(owner.static_mesh_component.static_mesh == target, 'cable did not refresh')
            require(select_dale(u) == (group, dy), 'desk changed during fitting')
        except BaseException:
            owner.set_editor_property('mesh', previous)
            owner.refresh_part()
            require(owner.static_mesh_component.static_mesh == previous
                    and owner.get_placement_mesh_path() == previous.get_path_name(),
                    'restore the last saved map before continuing')
            raise
    u.log('Operations cable fitted. Save the cable asset before the map. No automatic save.')
    return target


if __name__ == '__main__':
    import unreal
    select_dale(unreal)
