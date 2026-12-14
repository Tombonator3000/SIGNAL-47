"""Project-local navigation for the editor overview. Map switching requires clean packages. Never write a map."""
from pathlib import Path
import runpy
import unreal as u

MAPS = {
    'Overview': ('Open County Overview', '/Game/Editor/CalicheCounty_Editor'),
    'Main': ('Open Gameplay Map for Play', '/Game/Signal47/Maps/CalicheCounty_Main'),
    'SARO': ('Edit SARO Source Level', '/Game/Signal47/Maps/SARO_Observatory'),
    'Town': ('Edit Caliche Source Level', '/Game/Signal47/Maps/Caliche_Town'),
}


def open_map(key):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    files = u.EditorLoadingAndSavingUtils
    if editor.get_game_world() or levels.is_in_play_in_editor():
        u.log_warning('Stop Play before switching maps.')
        return False
    if files.get_dirty_map_packages() or files.get_dirty_content_packages():
        u.log_warning('Save or review your changes before switching maps. No changes were discarded.')
        return False
    target = MAPS[key][1]
    if editor.get_editor_world().get_outermost().get_name() != target:
        if not levels.load_level(target):
            u.log_error('Could not open ' + target)
            return False
        if key == 'Main':
            # Request cleanup of the previous editing view before the first PIE frame.
            u.SystemLibrary.collect_garbage()
    if editor.get_editor_world().get_outermost().get_name() != target:
        return False
    if key in ('SARO','Town'):
        tools = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools/world_overhaul'
        if key == 'Town':
            runpy.run_path(str(tools/'select_station.py'))['select_station'](u)
            _, pos, pitch, yaw = VIEWS['Gas']
        else:
            mount = runpy.run_path(str(tools/'edit_mount.py'))
            actors = u.get_editor_subsystem(u.EditorActorSubsystem)
            try:
                host = s03_owner(editor.get_editor_world(), mount, actors.get_all_level_actors())
            except Exception as exc:
                u.log_warning(str(exc))
                return False
            actors.set_selected_level_actors([host])
            _, world_pos, pitch, yaw = VIEWS['SARO']
            pos = tuple(a-b for a,b in zip(world_pos,SARO_OFFSET))
        editor.set_level_viewport_camera_info(u.Vector(*pos),u.Rotator(pitch=pitch,yaw=yaw,roll=0))
    if key == 'Overview':
        return jump('SARO')
    return True


SARO_OFFSET = (802400, -30000, 0)  # Inverse of the S47HighwayLandscape SARO frame in cm
VIEWS = {
    'SARO': ('SARO Observatory', (797200,-21500,4200), -18,-65),
    'Array': ('Antenna Field', (807000,-30700,3400), -13,-117),
    'Gas': ('Gas Station', (800800,203500,1510), -16,129),
    'Road': ('Highway', (796500,59000,2600), -16,68),
}


def jump(site):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if editor.get_game_world() or not world or world.get_outermost().get_name() != MAPS['Overview'][1]:
        u.log_warning('Open CalicheCounty_Editor outside Play to use County Views.')
        return
    # The overview is a projection. Don't silently present a stale projection
    # as authoritative, and never overwrite manual edits to make it match.
    try:
        tools = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools/world_overhaul'
        runpy.run_path(str(tools/'county_view.py'))['verify']()
    except Exception as exc:
        reason = f'County overview could not be verified. Check source levels before using this view. No changes made.\n{exc}'
        u.log_warning(reason)
        if '-unattended' not in u.SystemLibrary.get_command_line().lower().split():
            u.EditorDialog.show_message('Check County Overview',reason,u.AppMsgType.OK)
        return False
    _, position, pitch, yaw = VIEWS[site]
    editor.set_level_viewport_camera_info(u.Vector(*position),u.Rotator(pitch=pitch,yaw=yaw,roll=0))
    return True


def s03_owner(world, mount, actors):
    levels = u.EditorLevelUtils.get_levels(world)
    tag = mount['S03_HOST']
    hosts = [a for a in actors if a.actor_has_tag(tag)]
    if len(levels) != 1 or levels[0].get_outer() != world or len(hosts) != 1:
        raise RuntimeError('Open the original SARO source level alone with one exterior arch.')
    host = hosts[0]
    if (host.get_class().get_name() != 'StaticMeshActor' or host.get_level() != levels[0]
            or host.get_editor_property('actor_guid').to_string().upper() != mount['S03_ID']
            or list(map(str,host.tags)) != [tag] or host.get_attach_parent_actor()
            or host.is_hidden_ed() or host.get_editor_property('is_editor_only_actor')):
        raise RuntimeError('Expected the original, visible SARO exterior arch.')
    mount['verify_s03_root'](u,host)
    return host


def source_action(action):
    """Validate the current source in place, including unsaved changes."""
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    try:
        if not world or editor.get_game_world() or u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor():
            raise RuntimeError('Stop Play first.')
        level = world.get_outermost().get_name()
        tools = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools/world_overhaul'
        if action == 'Preview':
            message = runpy.run_path(str(tools/'county_view.py'))['refresh_s03']()
        elif level == MAPS['Town'][1] and action == 'Lamps':
            added = runpy.run_path(str(tools/'select_station.py'))['add_lamps'](u)
            message = (f'18 station light mounts checked, {added} added. Select one tube or sign actor, then '
                       'StationLamp in Details. Move up to 50 cm from the source and adjust Brightness Scale.')
        elif level == MAPS['Town'][1] and action == 'Check':
            runpy.run_path(str(tools/'select_station.py'))['select_station'](u, check_tubes=True)
            message = 'Four station bindings and three indoor tube parameters checked. All four parts selected.'
        elif level == MAPS['SARO'][1] and action in ('Check','S03','Array'):
            mount = runpy.run_path(str(tools/'edit_mount.py'))
            actors = u.get_editor_subsystem(u.EditorActorSubsystem)
            all_actors = actors.get_all_level_actors()
            host = s03_owner(world, mount, all_actors)
            arrays = runpy.run_path(str(tools/'array_mounts.py'))
            added = 0
            if action == 'Array':
                added = arrays['add_missing'](u, actors, host)
            if action == 'S03':
                mount['edit_mount'](u,s03=True)
            points = arrays['audit_array'](u, actors.get_all_level_actors(), host)
            point = points.get('S-03')
            if action == 'S03' and point is None:
                raise RuntimeError('Missing S03Assembly.')
            message = ('S-03 uses the original array position. No mount.' if point is None else
                       f'S03Assembly checked. Relative Y = {point[1]:g} cm. Supported range: -4200 to -4190 cm.')
            count = len(points) - (point is not None)
            message += (f'\nOther mounts checked: {count}/26. Added: {added}.'
                        '\nMove each assembly up to 50 cm in X and Y from its original location. '
                        'Cabinets and concrete stay fixed.')
        else:
            raise RuntimeError('Use Edit SARO Source Level first.' if action in ('S03','Array') else
                               'Open the SARO or Caliche source level first.')
    except Exception as exc:
        message = f'Check failed. Review your changes before saving.\n{exc}'
        u.log_warning(message)
        ok = False
    else:
        u.log(message)
        ok = True
    if '-unattended' not in u.SystemLibrary.get_command_line().lower().split():
        u.EditorDialog.show_message('SIGNAL 47 - Source Bindings',message+'\nNothing was saved.',u.AppMsgType.OK)
    return ok


def register():
    menus = u.ToolMenus.get()
    if not menus:
        return
    tools = menus.extend_menu('LevelEditor.MainMenu.Tools')
    sub = tools.add_sub_menu('S47Views','S47Views','S47CountyViews','SIGNAL 47 - County Views',
                             'Move the editor camera in CalicheCounty_Editor')
    for key, (title, *_) in VIEWS.items():
        entry = u.ToolMenuEntry(name='S47View'+key,type=u.MultiBlockType.MENU_ENTRY)
        entry.set_label(title)
        entry.set_string_command(u.ToolMenuStringCommandType.PYTHON,'',
                                 f'import s47_county_views; s47_county_views.jump({key!r})')
        sub.add_menu_entry('County',entry)
    for key, (title, _) in MAPS.items():
        entry = u.ToolMenuEntry(name='S47Open'+key,type=u.MultiBlockType.MENU_ENTRY)
        entry.set_label(title)
        entry.set_string_command(u.ToolMenuStringCommandType.PYTHON,'',
                                 f'import s47_county_views; s47_county_views.open_map({key!r})')
        sub.add_menu_entry('Maps',entry)
    for key, title in [('Preview','Align All Dish Previews to Saved SARO'),
                       ('S03','Add or Check S-03 Mount on Selected SARO Owner'),
                       ('Array','Add or Check 26 Other Dish Mounts on Selected SARO Owner'),
                       ('Lamps','Add or Check 18 Gas Station Light Mounts'),
                       ('Check','Check Dish Mounts or Gas Station Before Saving')]:
        entry = u.ToolMenuEntry(name='S47Source'+key,type=u.MultiBlockType.MENU_ENTRY)
        entry.set_label(title)
        entry.set_string_command(u.ToolMenuStringCommandType.PYTHON,'',
                                 f'import s47_county_views; s47_county_views.source_action({key!r})')
        sub.add_menu_entry('Bindings',entry)
    menus.refresh_all_widgets()
