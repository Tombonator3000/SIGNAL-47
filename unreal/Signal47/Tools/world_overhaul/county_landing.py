"""Move checked copies once with AssetTools. Inspect an existing County E without saving."""
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import unreal as ue

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
CONTENT = PROJECT / 'Content'
OUT = Path(os.environ['S47_COUNTY_REPORT'])
OLD = '/Game/Caliche6B/'
NEW = '/Game/Signal47/Maps/Caliche6B/'
ENTRY = 'Caliche_E'
REGISTRY = ue.AssetRegistryHelpers.get_asset_registry()
EDITOR = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
LEVEL = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
ACTORS = ue.get_editor_subsystem(ue.EditorActorSubsystem)


def require(ok, message):
    if not ok:
        raise RuntimeError('County E: ' + str(message))


def record(name, value):
    with (OUT / name).open('x') as output:
        json.dump(value, output, sort_keys=True, indent=1)


def vec(v):
    return [round(n, 3) for n in (v.x, v.y, v.z)]


def canonical(path):
    return str(path).replace(OLD, NEW)


def inventory(prefix, *, reload=True, extra=0, filename='actors.json'):
    if reload:
        require(LEVEL.load_level(prefix + ENTRY), 'load ' + prefix)
    world = EDITOR.get_editor_world()
    require(world.get_outermost().get_name() == prefix + ENTRY and not EDITOR.get_game_world(), 'unexpected world')
    rows = {}
    for a in ACTORS.get_all_level_actors():
        owner = a.get_level().get_outermost().get_name()
        require(owner.startswith(prefix), owner)
        guid = a.get_editor_property('actor_guid').to_string().upper()
        require(guid not in rows and len(guid) == 32 and int(guid, 16), 'duplicate or invalid GUID ' + guid)
        t = a.get_actor_transform()
        q = t.rotation
        meshes = []
        for m in a.get_components_by_class(ue.StaticMeshComponent):
            meshes.append([m.get_name(), canonical(m.static_mesh.get_path_name()) if m.static_mesh else '',
                           [canonical(x.get_path_name()) if x else '' for x in m.get_materials()],
                           str(m.get_collision_enabled()), str(m.get_collision_profile_name())])
        rows[guid] = dict(owner=owner[len(prefix):], name=a.get_actor_label(), kind=a.get_class().get_name(),
                          tags=sorted(map(str, a.tags)), position=vec(t.translation), scale=vec(t.scale3d),
                          rotation=[round(n, 6) for n in (q.x,q.y,q.z,q.w)], meshes=sorted(meshes),
                          collision=a.get_actor_enable_collision())
    counts = Counter(x['owner'] for x in rows.values())
    record('source.json' if prefix == OLD else filename, rows)
    require(counts == {ENTRY:323+extra, 'SARO/SARO_Observatory':634, 'SaroArt/CalicheWorld_Art':48,
                       'Fuel/Caliche_Town':326, 'AM1420/Caliche_Town':104}, counts)
    return rows


def relocate(packages):
    require(not (CONTENT / NEW[6:]).exists(), 'destination exists')
    before = inventory(OLD)
    require(LEVEL.load_level('/Engine/Maps/Entry'), 'unload source')
    ue.SystemLibrary.collect_garbage()
    REGISTRY.scan_paths_synchronous([OLD.rstrip('/')], True)
    REGISTRY.wait_for_completion()
    moves = []
    for source in sorted(packages, key=lambda k: k == OLD + ENTRY):
        refs = REGISTRY.get_referencers(source, ue.AssetRegistryDependencyOptions())
        require(refs is not None and set(map(str, refs)) <= set(packages), (source, refs))
        data, = REGISTRY.get_assets_by_package_name(source)
        asset = data.get_asset()
        require(asset and asset.get_outermost().get_name() == source, source)
        dest, name = canonical(source).rsplit('/', 1)
        moves.append(ue.AssetRenameData(asset=asset, new_package_path=dest, new_name=name))
    require(ue.AssetToolsHelpers.get_asset_tools().rename_assets(moves), 'rename failed')
    for move in moves:
        asset = move.get_editor_property('asset')
        require(asset.get_outermost().get_name() in set(map(canonical, packages)), asset.get_path_name())
    after = inventory(NEW)
    require(before == after, 'actor mismatch after move')
    require(LEVEL.save_current_level(), 'could not save County E')
    return after



SIGNS = '/Game/CalicheService/Lift/StationSigns/'
DIGITS = 'M_SignDigitLit'
POLE = 'SM_CalicheLift_SignPole'


def service(name):
    return NEW + 'Service/' + name + '.' + name


def check_signs():
    pole = ue.load_asset(service(POLE))
    ink = ue.load_asset(service(DIGITS))
    require(pole and ink and pole.get_path_name() == service(POLE) and ink.get_path_name() == service(DIGITS), 'sign paths')
    require([pole.get_num_triangles(i) for i in range(3)] == [7030, 1804, 400], 'sign geometry')
    lib = ue.MaterialEditingLibrary
    masks = [m for m in lib.get_material_expressions(ink) if isinstance(m, ue.MaterialExpressionSmoothStep)]
    require(len(masks) == 1 and abs(masks[0].get_editor_property('const_min') - .31) < .0001 and
            abs(masks[0].get_editor_property('const_max') - .51) < .0001, 'digit mask')
    return pole, ink


def bind_signs():
    path = NEW + 'Fuel/Caliche_Town'
    require(LEVEL.load_level(path) and EDITOR.get_editor_world().get_outermost().get_name() == path, path)
    pole, ink = check_signs()
    count = Counter()
    for a in ACTORS.get_all_level_actors():
        for m in a.get_components_by_class(ue.StaticMeshComponent):
            if m.static_mesh and m.static_mesh.get_path_name() == SIGNS + POLE + '.' + POLE:
                require(a.get_level().get_outermost().get_name() == path, 'unexpected sign owner')
                m.modify()
                require(m.set_static_mesh(pole), 'pole switch')
                count[POLE] += 1
            for i, mat in enumerate(m.get_materials()):
                if mat and mat.get_path_name() == SIGNS + 'Materials/' + DIGITS + '.' + DIGITS:
                    require(a.get_level().get_outermost().get_name() == path, 'unexpected digit owner')
                    m.modify()
                    m.set_material(i, ink)
                    count[DIGITS] += 1
    require(count == {POLE:1, DIGITS:18}, count)
    for a in (pole, ink):
        require(ue.EditorAssetLibrary.save_loaded_asset(a, only_if_is_dirty=False), a.get_path_name())
    require(LEVEL.save_current_level(), 'save Fuel')
    return inventory(NEW)


def snapshot(rows):
    baseline = json.loads((OUT.parent / 'move' / 'source.json').read_text())
    count = Counter()
    for row in baseline.values():
        if row['owner'] != 'Fuel/Caliche_Town':
            continue
        for mesh in row['meshes']:
            if mesh[1] == SIGNS + POLE + '.' + POLE:
                mesh[1] = service(POLE)
                count[POLE] += 1
            for i, mat in enumerate(mesh[2]):
                if mat == SIGNS + 'Materials/' + DIGITS + '.' + DIGITS:
                    mesh[2][i] = service(DIGITS)
                    count[DIGITS] += 1
    require(count == {POLE:1, DIGITS:18} and rows == baseline, 'unexpected actor or component change')


def pictures():
    # Temporary base-color inspection views, not gameplay or a lighting approval.
    world = EDITOR.get_editor_world()
    ue.AutomationLibrary.finish_loading_before_screenshot()
    for name, pos, aim in [('MESA', (20800,112100,2060), (18550,115200,1010)),
                           ('SARO', (69700,-114000,13100), (64800,-121000,9700)),
                           ('AM1420', (123300,49400,4260), (122300,51800,3400))]:
        v = ue.Vector(*pos)
        rot = ue.MathLibrary.find_look_at_rotation(v, ue.Vector(*aim))
        rig = ACTORS.spawn_actor_from_class(ue.SceneCapture2D, v, rot, transient=True)
        require(rig, name)
        try:
            cap = rig.capture_component2d
            target = ue.RenderingLibrary.create_render_target2d(world, 1280, 720, ue.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            cap.set_editor_property('capture_every_frame', False)
            cap.set_editor_property('capture_source', ue.SceneCaptureSource.SCS_BASE_COLOR)
            cap.set_editor_property('texture_target', target)
            cap.set_editor_property('fov_angle', 70.0)
            EDITOR.set_level_viewport_camera_info(v, rot)
            cap.capture_scene()
            ue.AutomationLibrary.finish_loading_before_screenshot()
            for _ in range(3):
                cap.capture_scene()
            ue.RenderingLibrary.export_render_target(world, target, str(OUT), name + '.png')
            require((OUT / (name + '.png')).stat().st_size > 4096, name)
        finally:
            ACTORS.destroy_actor(rig)


def verify(packages):
    require(not (CONTENT / OLD[6:]).exists(), 'old root must be absent')
    rows = inventory(NEW)
    snapshot(rows)
    check_signs()
    REGISTRY.scan_paths_synchronous([NEW.rstrip('/')], True)
    REGISTRY.wait_for_completion()
    expected = set(map(canonical, packages))
    graph = {}
    pending = [NEW + ENTRY]
    options = ue.AssetRegistryDependencyOptions()
    for key, value in dict(include_hard_package_references=True, include_soft_package_references=True,
                           include_game_package_references=True, include_editor_only_package_references=False,
                           include_searchable_names=False, include_soft_management_references=False,
                           include_hard_management_references=False).items():
        options.set_editor_property(key, value)
    while pending:
        pkg = pending.pop()
        if pkg in graph:
            continue
        require(REGISTRY.get_assets_by_package_name(pkg), 'unresolved ' + pkg)
        refs = REGISTRY.get_dependencies(pkg, options)
        require(refs is not None, 'no dependency data for ' + pkg)
        graph[pkg] = sorted(str(r) for r in refs if str(r).casefold().startswith('/game/'))
        pending.extend(r for r in graph[pkg] if r not in graph)
    record('references.json', graph)
    require(expected == {p for p in graph if p.startswith(NEW)}, 'incomplete County packages')
    require(not any(p.startswith(OLD) or (p.startswith('/Game/Signal47/Maps/') and p not in expected)
                    for p in graph), 'legacy map or redirector')
    return rows


def viewport():
    # A scene capture respects bHiddenInGame, unlike the working editor viewport.
    world = EDITOR.get_editor_world()
    parts = [a for a in ACTORS.get_all_level_actors()
             if any(str(tag).startswith('S47SaroPart.') for tag in a.tags)]
    require(len(parts) == 282 and len(set(a.get_path_name() for a in parts)) == 282, len(parts))
    record('visibility.json', {a.get_path_name(): [a.get_editor_property('hidden'), a.is_hidden_ed()] for a in parts})
    require(not any(a.is_hidden_ed() for a in parts), 'hidden SARO editor actors')
    LEVEL.editor_set_game_view(False)
    for flag in ('Lighting', 'EyeAdaptation', 'PostProcessing'):
        ue.SystemLibrary.execute_console_command(world, 'ShowFlag.' + flag + ' 0')
    views = [('SARO', (69700,-114000,13100), (64800,-121000,9700)),
             ('MESA', (20800,112100,2060), (18550,115200,1010)),
             ('AM1420', (123300,55100,4310), (122300,52000,3400))]
    state = {'task': None, 'tick': 0}

    def finish():
        ue.unregister_slate_post_tick_callback(state['callback'])
        ue.EditorPythonScripting.set_keep_python_script_alive(False)

    def tick(_dt):
        try:
            state['tick'] += 1
            require(state['tick'] < 3000, 'screenshot timeout')
            if state['task'] is not None:
                if not state['task'].is_task_done():
                    return
                require(state['path'].stat().st_size > 4096, state['path'])
                state['task'] = None
            if not views:
                record('viewport.json', {'count': 3, 'ticks': state['tick']})
                finish()
                return
            name, pos, aim = views.pop(0)
            v = ue.Vector(*pos)
            EDITOR.set_level_viewport_camera_info(v, ue.MathLibrary.find_look_at_rotation(v, ue.Vector(*aim)))
            state['path'] = OUT / (name + '.png')
            state['task'] = ue.AutomationLibrary.take_high_res_screenshot(
                1280, 720, str(state['path']), delay=1.0, force_game_view=False)
        except Exception as error:
            ue.log_error('County viewport: ' + repr(error))
            finish()
    state['callback'] = ue.register_slate_post_tick_callback(tick)
    ue.EditorPythonScripting.set_keep_python_script_alive(True)


def block_pass(mode):
    """One additive migration from the signed AP1 map. Verification never saves."""
    import array
    import sys
    sys.path.insert(0, str(PROJECT / 'Tools/world_overhaul'))
    import county_blocks as blocks

    require(mode in ('append', 'inspect') and OUT.parent == PROJECT / 'Saved/UE59/AP2', mode)
    base = PROJECT / 'Saved/UE59/AP1/reopen'
    source = json.loads((base/'actors.json').read_bytes())
    pre = json.loads((base/'output.json').read_bytes())
    folder = CONTENT / 'Signal47/Maps/Caliche6B'
    target = ENTRY + '.umap'
    files = {str(f.relative_to(folder)): hashlib.sha256(f.read_bytes()).hexdigest()
             for f in folder.rglob('*') if f.is_file()}
    writing = mode == 'append'
    require(files.keys() == pre.keys() and all(files[k] == pre[k] for k in pre if writing or k != target),
            'unexpected input, keep all edits')
    if writing:
        require(hashlib.sha256((OUT/'before.umap').read_bytes()).hexdigest() == pre[target],
                'no verified backup')
    groups = dict(Town=blocks.town_parts, Farm=blocks.farm_parts, Motel=blocks.motel_parts,
                  Ranch=blocks.ranch_parts, TrailerPark=blocks.trailer_park_parts)
    parts = {site: list(make()) for site, make in groups.items()}
    parts.update({k: list(blocks.field_parts(k)) for k in blocks.FIELD_SITES})
    expected = {'S47County.' + k + '.' + part.key: part for k, items in parts.items() for part in items}
    expected.update({'S47County.' + k + '.Anchor': None for k in blocks.FIELD_SITES})
    world = EDITOR.get_editor_world()
    require(world and world.get_outermost().get_name() == blocks.MAP and not EDITOR.get_game_world(), 'wrong map')
    registry = ue.get_editor_subsystem(ue.LandscapeEditorSubsystem)
    land, = [a for a in ACTORS.get_all_level_actors() if isinstance(a,ue.Landscape)]
    require(land.get_level() == LEVEL.get_current_level(), 'select persistent level')
    original = array.array('f')
    original.frombytes((OUT.parent/'land-vulkan/land.bin').read_bytes())
    require(len(original) == 1009**2, 'terrain grid')
    changes = blocks.site_grades(original)
    if writing:
        before = inventory(NEW, reload=False)
        require(before == source, 'unrecognized actors')
        require(all(abs(x-y) < .01 for x,y in zip(registry.get_heightmap_data(land,'None'),original,strict=True)),
                'unexpected terrain')
        values = [7500.] * len(original)
        for i, cm in changes.items():
            values[i] += cm
        land.modify()
        require(land.create_edit_layer('CountySites'), 'already graded')
        registry.set_heightmap_data(land,'CountySites',values)
        land.force_layers_full_update()
        for key, items in parts.items():
            blocks._append(ue, key, items, anchor=blocks.FIELD_SITES.get(key))
        ACTORS.set_selected_level_actors([])
    merged = registry.get_heightmap_data(land,'None')
    require(len(merged)==len(original) and all(abs(v-original[i]-changes.get(i,0.)) < .26
            for i,v in enumerate(merged)), 'unexpected merged heights')
    rows = inventory(NEW, reload=False, extra=len(expected), filename='placed.json')
    require(all(rows.get(k) == v for k,v in source.items()), 'existing actors changed')
    added = {k:row for k,row in rows.items() if k not in source}
    require({r['name'] for r in added.values()} == set(expected), 'missing or extra parts')
    for row in added.values():
        key = row['name']
        part = expected[key]
        require(row['owner'] == ENTRY and row['tags'] == [key], key)
        center = part.center if part else blocks.FIELD_SITES[key.split('.')[1]]
        require(max(abs(x-100*y) for x,y in zip(row['position'],center)) < .1, 'position '+key)
        if part:
            mesh, = row['meshes']
            kind = 'NO_COLLISION' if part.shape == 'Plane' else 'QUERY_ONLY'
            require(kind in mesh[3] and mesh[1].endswith('.'+part.shape) and row['collision'], 'body '+key)
            require(max(abs(x-y) for x,y in zip(row['scale'],part.size)) < .001, 'size '+key)
    if writing:
        require(LEVEL.save_current_level(), 'save failed')
    else:
        placed = json.loads((Path(os.environ['S47_COUNTY_WRITTEN'])/'placed.json').read_bytes())
        require(rows == placed, 'identity, material, transform or collision changed on disk')
    record('result.json', dict(counts={k:len(v) for k,v in parts.items()}, added=len(added),
                               preserved=len(source), terrain=len(changes)))
    ue.log('S47 COUNTY BLOCKS ' + mode + ' ' + str(len(added)))


GLASS = '/Game/Licensed/TripoFleet/jeep2/Materials/M_Jeep2_Glass'
LETTERS, READER = 'M_SignLetterLit', 'M_SignReaderLit'


def survey_finish():
    lib = ue.MaterialEditingLibrary
    report = {}
    for path in (GLASS, SIGNS + 'Materials/' + LETTERS, SIGNS + 'Materials/' + READER, service(DIGITS)):
        m = ue.load_asset(path)
        require(m, path)
        graph = {}
        for node in lib.get_material_expressions(m):
            row = {}
            if isinstance(node, ue.MaterialExpressionVectorParameter):
                row.update(key=str(node.get_editor_property('parameter_name')), value=str(node.get_editor_property('default_value')))
            if isinstance(node, ue.MaterialExpressionTextureSample):
                row['texture'] = str(node.get_editor_property('texture'))
            graph[node.get_name()] = row
        for key in ('MP_BASE_COLOR', 'MP_EMISSIVE_COLOR', 'MP_SPECULAR'):
            prop = getattr(ue.MaterialProperty, key)
            n = lib.get_material_property_input_node(m, prop)
            graph[key] = [n.get_name(), lib.get_material_property_input_node_output_name(m, prop)] if n else []
        graph['mode'] = str(m.get_editor_property('translucency_lighting_mode'))
        report[path] = graph
    actors = ACTORS.get_all_level_actors()
    land, = [a for a in actors if isinstance(a, ue.Landscape)]
    report['land'] = [land.get_editor_property('landscape_material').get_path_name(), str(land.get_actor_bounds(False))]
    report['range'] = str(ue.load_asset('/Game/FreeformTerrain/SM_FF_Range').get_bounding_box())
    for actor in actors:
        if actor.get_actor_label() not in ('6B_Road_gate','6B_Road_ravine'):
            continue
        for m in actor.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent):
            report[actor.get_actor_label() + '.' + m.get_name()] = [
                m.get_instance_count(), m.get_editor_property('cast_shadow'),
                [str(m.get_instance_transform(i, world_space=True)) for i in range(min(4, m.get_instance_count()))]]
    record('result.json', report)


def ensure_backup(rel, digest):
    for f in (CONTENT / rel, OUT / 'recovery' / rel):
        require(f.is_file() and hashlib.sha256(f.read_bytes()).hexdigest() == digest, f)


def sign_material(name):
    """Copy the board into the County package. Keep the runtime power parameter."""
    lib = ue.MaterialEditingLibrary
    mat = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(
        name, NEW + 'Service', ue.load_asset(SIGNS + 'Materials/' + name))
    require(mat and mat.get_path_name() == service(name), name)
    nodes = lib.get_material_expressions(mat)
    factor, = [n for n in nodes if isinstance(n, ue.MaterialExpressionVectorParameter)
               and str(n.get_editor_property('parameter_name')) == 'EmissiveFactor']
    color = factor.get_editor_property('default_value')
    require(abs(color.r - 1.9) < .001, 'unexpected sign brightness')
    ratio = .45 / color.r
    factor.set_editor_property('default_value', ue.LinearColor(.45, color.g * ratio, color.b * ratio, color.a))
    if name == LETTERS:
        sample, = [n for n in nodes if isinstance(n, ue.MaterialExpressionTextureSample)
                   and n.get_editor_property('texture').get_name() == 'T_M_SignLetterLit_base_color']
        mask = lib.create_material_expression(mat, ue.MaterialExpressionSmoothStep, -850, -500)
        mask.set_editor_property('const_min', .35)
        mask.set_editor_property('const_max', .60)
        blend = lib.create_material_expression(mat, ue.MaterialExpressionLinearInterpolate, -590, -500)
        blend.set_editor_property('const_a', .015)
        blend.set_editor_property('const_b', 1.)
        link = lib.connect_material_expressions
        require(link(sample, 'G', mask, 'Value') and link(mask, '', blend, 'Alpha'), 'sign ink')
        for i, key in enumerate(('MP_BASE_COLOR', 'MP_EMISSIVE_COLOR', 'MP_SPECULAR')):
            prop = getattr(ue.MaterialProperty, key)
            prev = lib.get_material_property_input_node(mat, prop)
            pin = lib.get_material_property_input_node_output_name(mat, prop)
            mul = lib.create_material_expression(mat, ue.MaterialExpressionMultiply, -225, -420 + i * 185)
            require(prev and link(prev, pin, mul, 'A') and link(blend, '', mul, 'B')
                    and lib.connect_material_property(mul, '', prop), key)
    errors = list(lib.recompile_material(mat))
    require(not errors, errors)
    return mat


def optical_pass(write):
    import runpy
    fuel = NEW + 'Fuel/Caliche_Town'
    path = GLASS[6:] + '.uasset'
    if write:
        ensure_backup(path, 'c2008842db6b044141df07b1e6e22982804cafce38a82132fa513b4cffc7592e')
        ensure_backup(fuel[6:] + '.umap', '25549e052eea0c5fc4f483d848746aa6cc31f3112a3c6695e5e472e841dfceaf')
        for name in (LETTERS, READER):
            require(not ue.EditorAssetLibrary.does_asset_exist(service(name)) and
                    not (CONTENT / NEW[6:] / 'Service' / (name + '.uasset')).exists(), name)
        glass = runpy.run_path(str(PROJECT / 'Tools/tripofleet/import_assets.py'))['fix_jeep2_glass']()
        signs = {name: sign_material(name) for name in (LETTERS, READER)}
    else:
        glass = ue.load_asset(GLASS)
        signs = {name: ue.load_asset(service(name)) for name in (LETTERS, READER)}
    require(glass.get_editor_property('translucency_lighting_mode') ==
            ue.TranslucencyLightingMode.TLM_VOLUMETRIC_PER_VERTEX_NON_DIRECTIONAL, 'glass mode')
    for name, mat in signs.items():
        require(mat and mat.get_path_name() == service(name), name)
        nodes = ue.MaterialEditingLibrary.get_material_expressions(mat)
        glow, = [n for n in nodes if isinstance(n, ue.MaterialExpressionVectorParameter)
                 and str(n.get_editor_property('parameter_name')) == 'EmissiveFactor']
        require(abs(glow.get_editor_property('default_value').r - .45) < .001, name)
        if name == LETTERS:
            mask, = [n for n in nodes if isinstance(n, ue.MaterialExpressionSmoothStep)]
            require(abs(mask.get_editor_property('const_min')-.35) < .001 and
                    abs(mask.get_editor_property('const_max')-.60) < .001, 'ink thresholds')
    source = json.loads((PROJECT / 'Saved/UE59/AP2/sites-reopen/placed.json').read_bytes())
    changes = {SIGNS + 'Materials/' + k + '.' + k: v for k, v in signs.items()}
    for row in source.values():
        if row['owner'] == 'Fuel/Caliche_Town':
            for mesh in row['meshes']:
                mesh[2] = [changes[s].get_path_name() if s in changes else s for s in mesh[2]]
    counts = Counter()
    for a in ACTORS.get_all_level_actors():
        if a.get_level().get_outermost().get_name() != fuel:
            continue
        for m in a.get_components_by_class(ue.StaticMeshComponent):
            for i, mat in enumerate(m.get_materials()):
                if mat and write and mat.get_path_name() in changes:
                    m.modify()
                    m.set_material(i, changes[mat.get_path_name()])
                    mat = m.get_material(i)
                if mat and mat.get_name() in signs:
                    require(mat == signs[mat.get_name()], 'wrong sign binding')
                    counts[mat.get_name()] += 1
    require(counts == {LETTERS:90, READER:1}, counts)
    checked = inventory(NEW, reload=False, extra=937)
    require(checked == source, 'unexpected change in optical pass')
    if write:
        for asset in (glass, *signs.values()):
            require(ue.EditorAssetLibrary.save_loaded_asset(asset, False), asset.get_name())
        level, = {a.get_level() for a in ACTORS.get_all_level_actors() if a.get_level().get_outermost().get_name() == fuel}
        require(ue.EditorLoadingAndSavingUtils.save_packages([level.get_outermost()], False), 'save Fuel only')
    record('result.json', dict(bindings=counts, actors=len(checked),
                               glass=str(glass.get_editor_property('translucency_lighting_mode'))))


def surface_pass(write):
    """Keep all road geometry (also used for tyres) and Landscape height samples intact."""
    import array
    import runpy
    import struct
    land, = [a for a in ACTORS.get_all_level_actors() if isinstance(a, ue.Landscape)]
    require(land.get_level() == LEVEL.get_current_level(), 'expected persistent landscape')
    layer = ue.get_editor_subsystem(ue.LandscapeEditorSubsystem)
    folder = NEW + 'Finish'
    target = folder + '/M_S47_CountyLandscape'
    edge = folder + '/M_S47_CountyVerge'
    expected = json.loads((OUT.parent / 'reopen-optics/actors.json').read_bytes())
    if write:
        ensure_backup(NEW[6:] + ENTRY + '.umap', 'a9e75cdc17ad3be62b77ff52e3454a2368cf6b1fe2745332e32c257a8e61f7d0')
        require(land.get_editor_property('landscape_material').get_outermost().get_name() ==
                folder + '/MI_CountyGround', 'unexpected ground')
        require(inventory(NEW, reload=False, extra=937, filename='before.json') == expected, 'unexpected actor')
        for package in (target, edge):
            require(not (CONTENT / (package[6:] + '.uasset')).exists(), package)
        build = runpy.run_path(str(PROJECT / 'Tools/freeformterrain/import_ground_relief.py'))['build_county_materials']
        ground, verge = build(folder)
    else:
        ground, verge = ue.load_asset(target), ue.load_asset(edge)
    require(ground and verge and ground.get_outermost().get_name() == target
            and verge.get_outermost().get_name() == edge, 'wrong finish packages')
    shoulders = {}
    for actor in ACTORS.get_all_level_actors():
        for comp in actor.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent):
            if comp.get_name() != 'CountyBandShoulder':
                continue
            name = actor.get_actor_label()
            require(name.startswith('6B_Road_') and actor.get_level() == land.get_level() and name not in shoulders, name)
            row = expected[actor.get_editor_property('actor_guid').to_string().upper()]
            mesh, = [m for m in row['meshes'] if m[0] == 'CountyBandShoulder']
            require(mesh[1] == '/Engine/BasicShapes/Plane.Plane' and len(mesh[2]) == 1 and
                    mesh[2][0].split('.')[-1] in ('MI_CountyGravel', 'MI_CountyVerge'), mesh)
            mesh[2][0] = verge.get_path_name()
            shoulders[name] = comp
    require(len(shoulders) == 13 and shoulders['6B_Road_ravine'].get_instance_count() == 2092, 'missing shoulder')

    def fingerprint():
        heights = array.array('f', layer.get_heightmap_data(land, 'None'))
        require(len(heights) == 1009**2, 'heightmap')
        instances = {}
        for name, c in shoulders.items():
            digest = hashlib.sha256()
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, world_space=True)
                q = t.rotation
                digest.update(struct.pack('<10d', *vec(t.translation), *vec(t.scale3d),
                                          *(round(x, 6) for x in (q.x,q.y,q.z,q.w))))
            instances[name] = [c.get_instance_count(), digest.hexdigest()]
        return dict(height=hashlib.sha256(heights).hexdigest(), shoulders=instances)

    if write:
        before = fingerprint()
        land.modify()
        land.set_editor_property('landscape_material', ground)
        for comp in shoulders.values():
            comp.modify()
            comp.set_material(0, verge)
            comp.set_cast_shadow(False)
    else:
        before = json.loads((OUT.parent / 'surface/result.json').read_bytes())
    require(land.get_editor_property('landscape_material') == ground and all(
        comp.get_material(0) == verge and not comp.get_editor_property('cast_shadow')
        for comp in shoulders.values()), 'surface binding')
    require(inventory(NEW, reload=False, extra=937) == expected, 'actor or collision drift')
    proof = fingerprint()
    require(proof == before, 'height or shoulder drift')
    if write:
        for asset in (ground, verge):
            require(ue.EditorAssetLibrary.save_loaded_asset(asset, False), asset.get_name())
        require(LEVEL.save_current_level(), 'save landscape')
    record('result.json', proof)


COVER = 'S47CountyCover.'
# Imported meshes already present in the main project. Each group stays editable.
BRUSH = {
    'creosote': ('DesertPlants/SM_DP_Creosote_', ('A','B','C'), 390, True),
    'yucca': ('DesertPlants/SM_DP_Yucca_', ('A','B','DryStalk'), 260, True),
    'grass': ('CalicheStreet/NatureVegetation/SM_CN_Grass_', ('A','B'), 115, False),
    'juniper': ('FreeformTerrain/SlopePlants/SM_SP_Juniper_', ('A','B'), 1200, False),
    'talus': ('Licensed/Fab20261116/Meshes/SM_Fab1116_', ('PileRock',), 460, True),
    'pebble': ('Licensed/RouteNature/Meshes/SM_RN_Pebble_', ('A','B'), 85, False),
}


def cover_masks(actors):
    """Road instance bounds, plot markers, structures, previous planting and clear views, in metres."""
    boxes = []
    roads = 0

    def mask(x, y, dx, dy):
        boxes.append((x-dx, y-dy, x+dx, y+dy))

    for a in actors:
        if a.get_level() != LEVEL.get_current_level():
            continue
        tags = list(map(str, a.tags))
        p = a.get_actor_location()
        for tag in tags:
            if tag.startswith('Caliche6B.Plot_'):
                radius = dict(saro=133, gasStation=68, radio=59).get(tag.split('_',1)[1], 32)
                mask(p.x*.01, p.y*.01, radius, radius)
            elif tag.startswith('Caliche6B.Array.'):
                mask(p.x*.01, p.y*.01, 14, 14)
            elif tag.startswith(('S47County.', 'Caliche6B.SARO_GarageApproach', 'Pilot.Junction.', 'Pilot.Directions.')):
                center, span = a.get_actor_bounds(False)
                mask(center.x*.01, center.y*.01, span.x*.01+4., span.y*.01+4.)
        for c in a.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent):
            lane = c.get_name() == 'PilotPavement'
            if not lane and c.get_name() != 'Scrub':
                continue
            if lane:
                roads += 1
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                x, y = t.translation.x*.01, t.translation.y*.01
                if lane:
                    # half-diagonal with margin covers both shoulders, irrespective of yaw.
                    w = .5 * (t.scale3d.x**2+t.scale3d.y**2)**.5 + 2.6
                    mask(x, y, w, w)
                else:
                    mask(x, y, 2., 2.)
    require(roads == 21, ('missing drive bands', roads))
    # Retain narrow lines of sight at SARO, both highway approaches and 1420 AM.
    for box in ((602,-1095,653,-958), (198,941,240,1098), (164,1098,226,1140), (1157,489,1225,537)):
        boxes.append(box)
    return boxes


def new_brush(key, mesh, distance, shadows):
    a = ACTORS.spawn_actor_from_class(ue.TargetPoint, ue.Vector(), ue.Rotator())
    require(a and a.get_level() == LEVEL.get_current_level(), key)
    a.set_actor_label(key)
    a.set_editor_property('tags', [ue.Name(key)])
    a.set_folder_path('Caliche6B/Desert/' + key.split('.')[1])
    a.set_actor_hidden_in_game(False)
    a.root_component.set_mobility(ue.ComponentMobility.STATIC)
    sds = ue.get_engine_subsystem(ue.SubobjectDataSubsystem)
    parent = sds.k2_gather_subobject_data_for_instance(a)[0]
    handle, reason = sds.add_new_subobject(ue.AddNewSubobjectParams(
        parent_handle=parent, new_class=ue.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
    require(not str(reason), (key, str(reason)))
    comp, = a.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent)
    comp.set_mobility(ue.ComponentMobility.STATIC)
    require(comp.set_static_mesh(mesh), key)
    comp.set_cast_shadow(shadows)
    comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
    comp.set_cull_distances(distance*80, distance*100)
    return comp


def plant_pass(mode):
    import array
    import runpy
    import struct
    lib = runpy.run_path(str(PROJECT / 'Tools/world_overhaul/county_blocks.py'))
    actors = ACTORS.get_all_level_actors()
    land, = [a for a in actors if isinstance(a, ue.Landscape)]
    require(land.get_level() == LEVEL.get_current_level(), 'not on E')
    heights = array.array('f', ue.get_editor_subsystem(ue.LandscapeEditorSubsystem).get_heightmap_data(land, 'None'))
    boxes = cover_masks(actors)
    additional = 937 + sum('Caliche6B.DistantRim' in map(str,a.tags) for a in actors)
    context = EDITOR.get_editor_world()
    groups = {}
    for a in actors:
        tags = [str(t) for t in a.tags if str(t).startswith(COVER)]
        if tags:
            key, = tags
            require(key not in groups and a.get_level() == land.get_level(), key)
            comp, = a.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent)
            groups[key] = comp
    write = mode in ('plant','refresh')
    if mode == 'plant':
        ensure_backup(NEW[6:] + ENTRY + '.umap', '7980ae47992eea57da2eacb1d18b55482982a3ba1ae94b093eb467b598a36001')
        require(not groups, 'existing cover')
    else:
        prior = Path(os.environ['S47_COUNTY_PREVIOUS']).resolve()
        require(prior.parent == OUT.parent and prior != OUT and groups, 'missing previous planting')
        previous = json.loads((prior / 'result.json').read_bytes())

    def signature(c):
        digest = hashlib.sha256()
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            q = t.rotation
            digest.update(struct.pack('<10i', *(round(x*10) for x in vec(t.translation)),
                *(round(x*10000) for x in vec(t.scale3d)), *(round(x*10000) for x in (q.x,q.y,q.z,q.w))))
        return [c.get_instance_count(), digest.hexdigest(), c.get_owner().get_editor_property('actor_guid').to_string(),
                c.static_mesh.get_path_name(), [m.get_path_name() if m else '' for m in c.get_materials()]]

    if groups:
        require({k:signature(v) for k,v in groups.items()} == previous['groups'], 'manual change, refusing refresh')
    if mode == 'refresh':
        # Only re-seed still-owned, unedited groups. Preserve all other actors.
        original_rows = json.loads((prior/'actors.json').read_bytes())
        actual_rows = inventory(NEW, reload=False, extra=additional+len(groups), filename='guards.json')
        for comp in groups.values():
            guid = comp.get_owner().get_editor_property('actor_guid').to_string().upper()
            require(original_rows.get(guid)==actual_rows[guid], 'manual group change')
        ensure_backup(NEW[6:] + ENTRY + '.umap', os.environ['S47_COUNTY_EXPECTED_SHA'])
    if write:
        original = inventory(NEW, reload=False, extra=additional+len(groups), filename='before.json')
        if not groups:
            require(original == json.loads((OUT.parent/'reopen-surface/actors.json').read_bytes()), 'unexpected edit')
        plans, meshes, sizes, traces = {}, {}, {}, {}
        for kind, (prefix, variants, distance, shadows) in BRUSH.items():
            for variant in variants:
                key = COVER + kind + '.' + variant
                mesh = ue.load_asset('/Game/' + prefix + variant)
                require(mesh, key)
                bounds = mesh.get_bounding_box()
                sizes[key] = [vec(bounds.min), vec(bounds.max)]
                meshes[key] = mesh
                plans[key] = []
        record('bounds.json', sizes)
        require(not groups or groups.keys() == plans.keys(), 'unexpected groups')
        for kind,x,y,z,yaw,scale in lib['desert_cover'](heights, boxes):
            variants = BRUSH[kind][1]
            key = COVER + kind + '.' + variants[int(yaw*100) % len(variants)]
            if len(plans[key]) % 173 == 0:
                actual = lib['_cover_surface'](heights,x,y)[0]*100.
                hit = ue.SystemLibrary.line_trace_single(context, ue.Vector(x*100,y*100,actual+100),
                    ue.Vector(x*100,y*100,actual-100), ue.TraceTypeQuery.ECC_VISIBILITY, True, [],
                    ue.DrawDebugTrace.NONE, False)
                t = hit.to_tuple() if hit else []
                require(t and t[0] and not t[1] and t[9] == land,
                        ('unexpected surface at root', key, x, y, str(t[9]) if t else 'miss'))
                traces.setdefault(key, []).append(abs(t[5].z-actual))
            # Flora has authored roots below the origin. Only stone piles use the
            # lower bound. Small RouteNature pebbles are centimetres, not boulders.
            rotation = ue.Rotator(yaw=yaw)
            if kind in ('pebble', 'talus'):
                from math import atan, sin, cos, radians, degrees
                surface = lib['_cover_surface']
                height = surface(heights,x,y)[0]
                if kind == 'pebble':
                    scale *= 6.
                lo, hi = sizes[key]
                burial = min((height-z)*100., (hi[2]-lo[2])*scale*.32)
                z = height - (lo[2]*scale+burial)*.01
                # Tilt the broad faces with the grade. A level rock on a steep
                # hillside can be rooted at its centre yet float on one side.
                c, s = cos(radians(yaw)), sin(radians(yaw))
                def angle(u, v):
                    rise = surface(heights,x+.25*u,y+.25*v)[0]-surface(heights,x-.25*u,y-.25*v)[0]
                    return degrees(atan(2.*rise))
                rotation = ue.Rotator(pitch=angle(c,s), yaw=yaw, roll=-angle(-s,c))
            plans[key].append(ue.Transform(location=ue.Vector(x*100,y*100,z*100),
                rotation=rotation, scale=ue.Vector(scale,scale,scale)))
        record('contact.json', traces)
        require(traces.keys()==plans.keys() and max(max(t) for t in traces.values())<1., 'terrain trace mismatch')
        require(all(plans.values()), 'missing species')
        with ue.ScopedEditorTransaction('Populate County desert'):
            for key, batch in plans.items():
                if key in groups:
                    c = groups[key]
                    c.modify()
                    c.clear_instances()
                else:
                    c = new_brush(key, meshes[key], *BRUSH[key.split('.')[1]][2:])
                    groups[key] = c
                c.add_instances(batch,False,True,False)
                require(c.get_instance_count()==len(batch), key)
            ACTORS.set_selected_level_actors([])
    rows = inventory(NEW, reload=False, extra=additional+len(groups))
    result = dict(groups={k:signature(c) for k,c in groups.items()}, masks=len(boxes),
                  heights=hashlib.sha256(heights).hexdigest())
    for key,c in groups.items():
        require(c.get_collision_enabled()==ue.CollisionEnabled.NO_COLLISION and
                c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
                and not c.get_owner().get_editor_property('hidden'), key)
    if write:
        require(all(rows.get(k)==v for k,v in original.items()), 'non-cover change')
        require(LEVEL.save_current_level(), 'save cover')
    else:
        require(rows == json.loads((prior/'actors.json').read_bytes()) and result == previous, 'persistence failure')
    record('result.json', result)


def rim_geometry(heights):
    """Extend only beyond the four Landscape boundaries. Model a basin with broken distant ridges."""
    from math import sin, cos, atan2
    require(len(heights) == 1009**2, 'unexpected landscape resolution')
    border = [(i,0) for i in range(1008)] + [(1008,i) for i in range(1008)]
    border += [(1008-i,1008) for i in range(1008)] + [(0,1008-i) for i in range(1008)]
    n = len(border)
    vertices, triangles = [], []
    # Distance beyond edge in m, fraction following edge elevation, height and relief.
    rings = ((0,1.,0,0), (22,.98,1,2), (110,.8,10,8), (275,.64,36,34),
             (460,.44,81,67), (540,.4,89,85), (730,.38,67,60), (965,.28,112,77),
             (1250,.22,168,120), (1570,.15,128,82), (2020,.11,222,141),
             (2350,.05,257,175), (2700,0,145,88), (3600,0,300,194), (5100,0,90,34))
    for j,(d,w,z,relief) in enumerate(rings):
        for i,(u,v) in enumerate(border):
            x,y = (u-504)*4, (v-504)*4
            angle = atan2(y,x)
            phase = .00078*d
            bench = sin(5*angle + phase) + .37*cos(11*angle-2*phase)
            rib = .26*sin(39*angle+phase) + .14*cos(87*angle+3*phase)+.06*sin(223*angle-phase)
            lift = min(1., max(-1., .74*bench + rib))
            height = heights[1009*v+u]*w + 100.*(z + relief*lift)
            radius = 1. + d*(1.+.09*cos(11*angle)+.047*sin(39*angle))/2016.
            vertices.append((100*x*radius,100*y*radius,height))
            if j:
                a = (j-1)*n+i
                b = (j-1)*n+(i+1)%n
                triangles.extend(((a,b+n,a+n),(a,b,b+n)))  # UE normals use Edge2 cross Edge1
    return vertices, triangles


RANGE = NEW + 'Scenery/SM_CountyBasinRim'


def rim_pass(write):
    land, = [a for a in ACTORS.get_all_level_actors() if isinstance(a, ue.Landscape)]
    require(land.get_level()==LEVEL.get_current_level(), 'select persistent landscape')
    rows = json.loads((OUT.parent/'reopen-contact/actors.json').read_bytes())
    tag = 'Caliche6B.DistantRim'
    material = land.get_editor_property('landscape_material')
    if write:
        ensure_backup(NEW[6:] + ENTRY + '.umap', 'ae662c19618e4b67b7098f6dc597f76019fe744e75d786c56ed967ca9614080c')
        require(not ue.EditorAssetLibrary.does_asset_exist(RANGE) and
                not (CONTENT / (RANGE[6:] + '.uasset')).exists(), 'existing rim')
        require(inventory(NEW, reload=False, extra=950, filename='before.json')==rows, 'unexpected actor')
        require(not any(tag in map(str,a.tags) for a in ACTORS.get_all_level_actors()), 'duplicate rim')
        heights = ue.get_editor_subsystem(ue.LandscapeEditorSubsystem).get_heightmap_data(land, 'None')
        vertices, triangles = rim_geometry(heights)
        buffers = ue.GeometryScriptSimpleMeshBuffers()
        buffers.set_editor_property('vertices', [ue.Vector(*point) for point in vertices])
        buffers.set_editor_property('uv0', [ue.Vector2D((x+900000)/1800000,(y+900000)/1800000) for x,y,_ in vertices])
        buffers.set_editor_property('triangles', [ue.IntVector(*face) for face in triangles])
        dyn = ue.DynamicMesh()
        ue.GeometryScript_MeshEdits.append_buffers_to_mesh(dyn,buffers)
        opts = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.set_editor_property('enable_collision',False)
        opts.set_editor_property('enable_recompute_normals',True)
        opts.set_editor_property('enable_recompute_tangents',True)
        mesh, ok = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dyn,RANGE,opts)
        require(mesh and ok==ue.GeometryScriptOutcomePins.SUCCESS and mesh.get_outermost().get_name()==RANGE, RANGE)
        mesh.set_material(0,material)
        a = ACTORS.spawn_actor_from_class(ue.StaticMeshActor,ue.Vector(),ue.Rotator())
        require(a and a.get_level()==land.get_level(), 'wrong level')
        a.set_actor_label('Caliche Basin | Distant ridges')
        a.set_folder_path('Caliche6B/Desert/Backdrop')
        a.set_editor_property('tags',[ue.Name(tag)])
        c = a.static_mesh_component
        c.set_mobility(ue.ComponentMobility.STATIC)
        c.set_static_mesh(mesh)
        c.set_cast_shadow(False)
        c.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
        a.set_actor_enable_collision(False)
        ACTORS.set_selected_level_actors([])
    a, = [a for a in ACTORS.get_all_level_actors() if tag in map(str,a.tags)]
    c = a.static_mesh_component
    mesh = c.static_mesh
    require(mesh and mesh.get_outermost().get_name()==RANGE and mesh.get_num_triangles(0)==112896 and
            c.get_material(0)==material and not c.get_editor_property('cast_shadow') and
            not a.get_actor_enable_collision() and c.get_collision_enabled()==ue.CollisionEnabled.NO_COLLISION
            and vec(a.get_actor_location())==[0.,0.,0.], 'rim geometry or binding')
    verified = inventory(NEW, reload=False, extra=951)
    require(all(verified.get(k)==v for k,v in rows.items()), 'changed existing actors')
    if write:
        require(ue.EditorAssetLibrary.save_loaded_asset(mesh, False), 'save rim mesh')
        require(LEVEL.save_current_level(), 'save rim')
    record('result.json', dict(mesh=RANGE, triangles=mesh.get_num_triangles(0), actors=len(verified)))


def flared_edges(widths, lengths):
    """Offsets at the two local ends in cm. Adjacent strips share a mean half-width."""
    require(len(widths) == len(lengths) and len(lengths)>2, 'invalid taper')
    offsets = []
    for i,w in enumerate(widths):
        # Rectangles overlap by 45 cm. Extrapolate the chord to the edge of the extra strip.
        left = 25.*(widths[i-1]-w) if i else 0.
        right = 25.*(widths[i+1]-w) if i+1<len(widths) else 0.
        require(lengths[i] > .45, 'segment shorter than overlap')
        overhang = (right-left)*.225/(lengths[i]-.45)
        offsets.extend((left-overhang, right+overhang))
    return offsets


def taper_material():
    lib = ue.MaterialEditingLibrary
    folder = NEW+'Finish'
    instance = ue.load_asset(folder+'/MI_CountyGravel')
    source = instance.get_editor_property('parent')
    require(source.get_outermost().get_name() == '/Game/Licensed/Fab20261123/Surfaces/M_Fab1123_WorldSurface',
            'unexpected gravel parent')
    wpo = ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
    require(not lib.get_material_property_input_node(source,wpo), 'existing deformation')
    tools = ue.AssetToolsHelpers.get_asset_tools()
    master = tools.duplicate_asset('M_CountyTaper',folder,source)
    layer = tools.duplicate_asset('MI_CountyTaper',folder,instance)
    require(master and layer, 'gravel copies')
    # Instance-local axes keep the taper attached when the road actor is moved.
    def node(cls,x,y,**props):
        n = lib.create_material_expression(master,cls,x,y)
        for k,v in props.items():
            n.set_editor_property(k,v)
        return n
    local = node(ue.MaterialExpressionLocalPosition,-1400,1250)
    half_widths = [node(ue.MaterialExpressionPerInstanceCustomData,-1400,1400+i*175,data_index=i,
                        const_default_value=0.) for i in range(2)]
    direction = node(ue.MaterialExpressionConstant3Vector,-1610,1740,constant=ue.LinearColor(0,1,0,1))
    axis = node(ue.MaterialExpressionTransform,-1350,1740,
                transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
                transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    require(lib.connect_material_expressions(direction,'',axis,''), 'road axis')
    import runpy
    recipe = runpy.run_path(str(PROJECT/'Tools/freeformterrain/import_ground_relief.py'))
    offset = recipe['custom'](master,
        'return normalize(Axis)*clamp(Pos.y*.02,-1.,1.)*lerp(Start,End,saturate(Pos.x*.01+.5));',
        dict(Axis=axis, Pos=local, Start=half_widths[0], End=half_widths[1]),
        ue.CustomMaterialOutputType.CMOT_FLOAT3,-860,1440)
    require(lib.connect_material_property(offset,'',wpo), 'taper output')
    errors = list(lib.recompile_material(master))
    require(not errors,errors)
    lib.set_material_instance_parent(layer,master)
    require(layer.get_editor_property('parent')==master,'road parent')
    return master, layer


def apron_pass(write):
    actors = ACTORS.get_all_level_actors()
    gate, = [a for a in actors if 'Caliche6B.Road_gate' in map(str,a.tags)]
    rim, = [a for a in actors if 'Caliche6B.DistantRim' in map(str,a.tags)]
    lane, = [c for c in gate.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent)
             if c.get_name()=='PilotPavement']
    require(lane.get_instance_count()==83 and rim.get_level()==gate.get_level()==LEVEL.get_current_level(), 'gate')
    before = json.loads((OUT.parent/'reopen-rim/actors.json').read_bytes())
    folder = NEW+'Finish/'
    slot = folder+'MI_CountyTaper'
    master = folder+'M_CountyTaper'
    geometry = []
    for i in range(lane.get_instance_count()):
        t = lane.get_instance_transform(i,True)
        geometry.append([vec(t.translation),vec(t.scale3d),list(map(float,(t.rotation.x,t.rotation.y,t.rotation.z,t.rotation.w)))])
    widths = [v[1][1] for v in geometry]
    offsets = flared_edges(widths,[v[1][0] for v in geometry])
    require(0 < max(map(abs,offsets)) < 24., 'unexpected lane offset')
    if write:
        ensure_backup(NEW[6:]+ENTRY+'.umap','24296d56623a35dc6a318577249934e055f91498ee93c9f55560552489891790')
        require(inventory(NEW,reload=False,extra=951,filename='before.json')==before,'unrecognized input')
        require(lane.get_editor_property('num_custom_data_floats')==0, 'occupied custom channels')
        for name in (slot,master):
            require(not ue.EditorAssetLibrary.does_asset_exist(name) and
                    not (CONTENT/(name[6:]+'.uasset')).exists(),name)
        base,material = taper_material()
        lane.modify()
        lane.set_num_custom_data_floats(2)
        for i,val in enumerate(offsets):
            require(lane.set_custom_data_value(i//2,i%2,val,i==len(offsets)-1),'custom width')
        lane.set_material(0,material)
        c = rim.static_mesh_component
        c.modify()
        c.set_collision_profile_name('NoCollision')
        c.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
    else:
        base, material = ue.load_asset(master), ue.load_asset(slot)
    require(lane.get_material(0)==material and material.get_editor_property('parent')==base and
            ue.MaterialEditingLibrary.get_material_property_input_node(base,ue.MaterialProperty.MP_WORLD_POSITION_OFFSET),
            'taper binding')
    data = lane.get_editor_property('per_instance_sm_custom_data')
    require(len(data)==len(offsets) and max(abs(x-y) for x,y in zip(data,offsets))<.001, 'width mismatch')
    row = before[gate.get_editor_property('actor_guid').to_string().upper()]
    strip, = [m for m in row['meshes'] if m[0]=='PilotPavement']
    strip[2][0] = material.get_path_name()
    ridge = before[rim.get_editor_property('actor_guid').to_string().upper()]
    ridge['meshes'][0][4] = 'NoCollision'
    require(inventory(NEW,reload=False,extra=951)==before,'unexpected actor or collision drift')
    if write:
        for mat in (base,material):
            require(ue.EditorAssetLibrary.save_loaded_asset(mat, False),mat.get_name())
        require(LEVEL.save_current_level(), 'save apron')
    record('result.json',dict(lane=geometry, widths=offsets, max_cm=max(map(abs,offsets))))


def feather_pass(write):
    """Patch only the approved County packages. Compare all physical bands before/after and on cold load."""
    import array
    import runpy
    import struct
    recipe = runpy.run_path(str(PROJECT/'Tools/freeformterrain/import_ground_relief.py'))
    folder = NEW+'Finish/'
    lib = ue.MaterialEditingLibrary
    taper = ue.load_asset(folder+'M_CountyTaper')
    verge = ue.load_asset(folder+'M_S47_CountyVerge')
    gravel = ue.load_asset(folder+'MI_CountyTaper')
    asphalt = ue.load_asset('/Game/Licensed/Fab20261116/Asphalt/M_Fab1116_Asphalt')
    key = 'M_CountyAsphalt'
    tag = 'Caliche6B.Surface.Asphalt'
    paved = {'6B_Road_'+n for n in ('approach','bypass','valley','pump_in','pump_out')}
    require(asphalt and gravel.get_editor_property('parent')==taper, 'unexpected road source')
    expected = json.loads((OUT.parent/'reopen-apron/actors.json').read_bytes())
    actors = ACTORS.get_all_level_actors()
    land, = [a for a in actors if isinstance(a,ue.Landscape)]
    roads = {a.get_actor_label():a for a in actors if a.get_actor_label().startswith('6B_Road_')}
    require(len(roads)==21 and paved <= roads.keys(), 'County road names')
    bands = {(name,c.get_name()):c for name,a in roads.items()
             for c in a.get_components_by_class(ue.HierarchicalInstancedStaticMeshComponent)}
    def fingerprint():
        layer = ue.get_editor_subsystem(ue.LandscapeEditorSubsystem)
        heights = array.array('f',layer.get_heightmap_data(land,'None'))
        digest = hashlib.sha256(heights).hexdigest()
        require(digest==json.loads((OUT.parent/'reopen-surface/result.json').read_bytes())['height'],'land drift')
        proof = {}
        for (name,kind),c in bands.items():
            h = hashlib.sha256()
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i,True)
                q = t.rotation
                h.update(struct.pack('<10d',*vec(t.translation),*vec(t.scale3d),
                                     *(round(x,6) for x in (q.x,q.y,q.z,q.w))))
            proof[name+'.'+kind] = [c.get_instance_count(),h.hexdigest()]
        return dict(height=digest,bands=proof)
    before = fingerprint()
    if write:
        for rel,digest in [('Caliche_E.umap','7f0f1c9b80e2638368776b9ea82e510e89212996e617042b34a53ea842c5860b'),
                           ('Finish/M_CountyTaper.uasset','5a2d8a0fd481c62ca462f81978ef44405aa420819204cba85cced9a9f980da0d'),
                           ('Finish/M_S47_CountyVerge.uasset','10f6c00b57f2e87cd5674c194809ae0b728117ec3b81836351d6011dfd916f3f')]:
            ensure_backup(NEW[6:]+rel,digest)
        require(inventory(NEW,reload=False,extra=951,filename='before.json')==expected,'unrecognized map')
        require(not ue.EditorAssetLibrary.does_asset_exist(folder+key) and
                not (CONTENT/(folder[6:]+key+'.uasset')).exists(),key)
        road = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(key,folder.rstrip('/'),asphalt)
        require(road and road.get_name()==key,'County asphalt copy')
        recipe['feather_county_lane'](road,.115)
        recipe['feather_county_lane'](taper,.18)
        colour = lib.get_material_property_input_node(verge,ue.MaterialProperty.MP_BASE_COLOR)
        require(colour.get_editor_property('code')=='return lerp(Soil.rgb,lerp(Road.rgb,Soil.rgb,.30),K);','edited verge')
        verge.modify()
        colour.modify()
        colour.set_editor_property('code',recipe['COUNTY_VERGE_COLOUR'])
        for mat in (road,taper,verge):
            errors = list(lib.recompile_material(mat))
            require(not errors,errors)
    else:
        road = ue.load_asset(folder+key)
    for name in sorted(paved):
        c = bands[name,'PilotPavement']
        if write:
            require(c.get_material(0)==asphalt and tag not in map(str,c.get_editor_property('component_tags')),name)
            c.modify()
            c.set_editor_property('component_tags',list(c.get_editor_property('component_tags'))+[ue.Name(tag)])
            c.set_material(0,road)
        require(c.get_material(0)==road and list(map(str,c.get_editor_property('component_tags'))).count(tag)==1,name)
        row = expected[roads[name].get_editor_property('actor_guid').to_string().upper()]
        lane, = [m for m in row['meshes'] if m[0]=='PilotPavement']
        lane[2][0] = road.get_path_name()
    for mat in (road,taper,verge):
        require(mat.get_editor_property('blend_mode')==ue.BlendMode.BLEND_MASKED and
                lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_OPACITY_MASK),mat.get_name())
    require(lib.get_material_property_input_node(verge,ue.MaterialProperty.MP_BASE_COLOR).get_editor_property('code')
            ==recipe['COUNTY_VERGE_COLOUR'],'verge colour')
    require(lib.get_material_property_input_node(taper,ue.MaterialProperty.MP_WORLD_POSITION_OFFSET)
            and bands['6B_Road_gate','PilotPavement'].get_material(0)==gravel,'taper lost')
    data = bands['6B_Road_gate','PilotPavement'].get_editor_property('per_instance_sm_custom_data')
    offsets = json.loads((OUT.parent/'reopen-apron/result.json').read_bytes())['widths']
    require(len(data)==len(offsets)==166 and max(abs(x-y) for x,y in zip(data,offsets))<.001,'gate widths')
    shoulders = [c for (_,kind),c in bands.items() if kind=='CountyBandShoulder']
    require(len(shoulders)==13 and all(c.get_material(0)==verge and not c.get_editor_property('cast_shadow')
                                       for c in shoulders),'shoulders')
    require(inventory(NEW,reload=False,extra=951)==expected and before==fingerprint(),'road or map drift')
    if write:
        for mat in (road,taper,verge):
            require(ue.EditorAssetLibrary.save_loaded_asset(mat,False),mat.get_name())
        require(LEVEL.save_current_level(),'save road bindings')
    record('result.json',dict(geometry=before,asphalt=sorted(paved),shoulders=len(shoulders)))


BLEND_FOLDER = NEW+'Finish/Contact'
BLEND_TAG = 'S47.County.GroundBlend'
BLEND_ROCK = {'SM_County_ClusterRock': 'M_Fab1116_ClusterRock', 'SM_County_CliffXL14': 'M_Fab1123_CliffXL14',
              'SM_County_Formation': 'M_Fab1116_Formation'}
BLEND_FUEL = {'Service StationSigns 001 pole': ('M_CalicheLift_StationSignPole',),
              'Store_gasStation': ('M_Stucco','M_ConcreteClean','M_Block')}
BLEND_STATION = {'SM_TR_Radio_Shell': ('M_TR_Radio_Concrete',),
                 'EastWingNative_SM_EW_Shell': ('EW_Shell_Plinth','EW_Shell_Concrete')}


def trim_contact():
    """Narrow the two shallow feet without touching the shared cliff graph or levels."""
    lib = ue.MaterialEditingLibrary
    previous = OUT.parent/'check-ground'
    signed = json.loads((previous/'inputs.json').read_bytes())['protected']
    expected = json.loads((previous/'actors.json').read_bytes())
    require(inventory(NEW,reload=False,extra=951)==expected,'changed levels')
    tuned = {}
    for name, old, new in (('GB_M_Fab1116_ClusterRock',1.,20.),('GB_M_CalicheLift_StationSignPole',2.4,9.)):
        path = BLEND_FOLDER+'/'+name
        rel = path[6:]+'.uasset'
        ensure_backup(rel,signed[str(CONTENT/rel)])
        mat = ue.load_asset(path)
        code = 'return pow(saturate(K),%.6f);'
        expr, = [n for n in lib.get_material_expressions(mat) if isinstance(n,ue.MaterialExpressionCustom)
                 and n.get_editor_property('code')==code%old]
        mat.modify()
        expr.modify()
        expr.set_editor_property('code',code%new)
        require(not list(lib.recompile_material(mat)),name)
        tuned[name]=mat
    for name,mat in tuned.items():
        require(ue.EditorAssetLibrary.save_loaded_asset(mat,False),name)
    record('result.json',dict(mode='trim-contact',materials=list(tuned)))


def ground_contact(mode):
    """Stage the MESA/ravine proof before touching either station. Fail on any unknown edits."""
    import array
    import runpy
    lib = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    api = runpy.run_path(str(PROJECT/'Tools/freeformterrain/import_ground_relief.py'))
    second = mode in ('preview-stations','blend-stations','check-stations')
    verify = mode.startswith('check-')
    write = mode in ('blend-ground','blend-stations')
    original = OUT.parent/'read-contact'
    survey = json.loads((original/'result.json').read_bytes())
    require(all(not v or v[1]==0. for k,v in survey['layers'].items() if k!='Height'), 'painted targets require weight capture')
    expected = json.loads((OUT.parent/('blend-ground' if second else 'reopen-feather')/'actors.json').read_bytes())
    if not verify:
        require(inventory(NEW,reload=False,extra=951,filename='before.json')==expected,'unrecognized map edits')
    levels = ('AM1420/Caliche_Town','SARO/SARO_Observatory') if second else (ENTRY,'Fuel/Caliche_Town')
    if write:
        signed = json.loads((OUT.parent/('check-ground' if second else 'read-contact')/'inputs.json').read_bytes())
        for package in levels:
            rel = NEW[6:]+package+'.umap'
            ensure_backup(rel,signed['protected'][str(CONTENT/rel)])
    actors = ACTORS.get_all_level_actors()
    land, = [a for a in actors if isinstance(a,ue.Landscape)]
    require(land.get_editor_property('landscape_material').get_outermost().get_name()==NEW+'Finish/M_S47_CountyLandscape','ground')
    layer = ue.get_editor_subsystem(ue.LandscapeEditorSubsystem)
    samples = array.array('f',layer.get_heightmap_data(land,'None'))
    require(hashlib.sha256(samples).hexdigest()==survey['layers']['Height'][2],'changed heightmap')
    require(vec(land.get_actor_location())==[-201600.,-201600.,7500.] and vec(land.get_actor_transform().scale3d)==[400.,400.,64.],'grid')
    created = {}
    if second:
        for name, power in (('GB_M_Fab1116_ClusterRock',20.),('GB_M_CalicheLift_StationSignPole',9.)):
            mat = ue.load_asset(BLEND_FOLDER+'/'+name)
            require(sum(isinstance(n,ue.MaterialExpressionCustom) and
                        n.get_editor_property('code')=='return pow(saturate(K),%.6f);'%power
                        for n in lib.get_material_expressions(mat))==1,'foot width '+name)
    if not second and not verify:
        require(not any((CONTENT/BLEND_FOLDER[6:]).glob('*')),'existing contact assets')
        tex = api['county_elevation_texture'](BLEND_FOLDER,samples,OUT/'T_S47_CountyHeights.tga')
        created[tex.get_name()] = tex
        fn = api['county_blend_function'](BLEND_FOLDER,tex)
        created[fn.get_name()] = fn
    else:
        fn = ue.load_asset(BLEND_FOLDER+'/MF_S47_GroundBlend')
    require(fn and len(lib.get_material_function_outputs(fn))==4,'ground function')
    def duplicate(src,name):
        require(not ue.EditorAssetLibrary.does_asset_exist(BLEND_FOLDER+'/'+name),name)
        asset = tools.duplicate_asset(name,BLEND_FOLDER,src)
        require(asset and asset.get_name()==name,name)
        created[name]=asset
        return asset

    def bind(name):
        source = survey['materials'][name]
        key = 'GB_'+name
        if verify:
            return ue.load_asset(BLEND_FOLDER+'/'+key)
        if key in created:
            return created[key]
        material = ue.load_asset(source['path'])
        base = material.get_base_material()
        require(base.get_path_name()==source['base'] and source['space'] and 'BLEND_OPAQUE' in source['mode'], name)
        master = 'GB_'+base.get_name()
        if master not in created:
            clone = duplicate(base,master)
            api['add_ground_contact'](clone,fn,24 if name in BLEND_ROCK.values() else 10)
        if material!=base:
            parent = material.get_editor_property('parent')
            inherited = created[master]
            if parent!=base:
                # Preserve the glTF intermediary's double-sided static switches.
                require(parent.get_outermost().get_name()=='/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque_DS'
                        and parent.get_editor_property('parent')==base, 'unknown parent chain '+name)
                middle = 'GB_'+parent.get_name()
                if middle not in created:
                    bridge = duplicate(parent,middle)
                    lib.set_material_instance_parent(bridge,inherited)
                    lib.update_material_instance(bridge)
                inherited = created[middle]
            instance = duplicate(material,key)
            lib.set_material_instance_parent(instance,inherited)
            lib.update_material_instance(instance)
        return created[key]

    sets = BLEND_STATION if second else BLEND_FUEL
    counts, touched, muted = Counter(), {}, set()
    for actor in actors:
        owner = actor.get_level().get_outermost().get_name()[len(NEW):]
        if owner not in levels:
            continue
        name = actor.get_actor_label()
        if second and owner=='AM1420/Caliche_Town' and name.startswith(('TownRemodelFront_radio_', 'TownRemodelFooting_radio_')):
            # The old two 14 m access bands no longer terminate at a road.
            # Footing 0..13 is the old shell edge and its four corner burns.
            # Preserve platform skirting, door wear and every authored actor.
            if name.startswith('TownRemodelFront_radio_') or int(name.rsplit('_',1)[1])<14:
                require('S47TownDecal.'+name in list(map(str,actor.tags)),name)
                decal, = actor.get_components_by_class(ue.DecalComponent)
                if not verify:
                    require(decal.get_editor_property('visible'),name)
                    actor.modify()
                    decal.modify()
                    decal.set_visibility(False)
                require(not decal.get_editor_property('visible'),name)
                muted.add(name)
        for comp in actor.get_components_by_class(ue.StaticMeshComponent):
            if not comp.static_mesh:
                continue
            mesh = comp.static_mesh.get_name()
            targets = (BLEND_ROCK[mesh],) if not second and mesh in BLEND_ROCK else sets.get(name)
            if not targets:
                continue
            row = expected[actor.get_editor_property('actor_guid').to_string().upper()]
            obj, = [m for m in row['meshes'] if m[0]==comp.get_name()]
            for target in targets:
                slot, = [j for j,v in enumerate(obj[2]) if v==survey['materials'][target]['path']]
                mat = bind(target)
                require(mat,target)
                obj[2][slot] = mat.get_path_name()
                if not verify:
                    actor.modify()
                    comp.modify()
                    comp.set_material(slot,mat)
                require(comp.get_material(slot)==mat,'binding '+target)
                counts[target]+=1
            tags = list(comp.get_editor_property('component_tags'))
            if not verify:
                require(BLEND_TAG not in list(map(str,tags)),name)
                comp.set_editor_property('component_tags',tags+[ue.Name(BLEND_TAG)])
            require(BLEND_TAG in list(map(str,comp.get_editor_property('component_tags'))),name)
            require(comp.get_custom_primitive_data_index_for_vector_parameter('CountySurveyOriginCm')==24,'data slot '+name)
            touched[owner]=actor.get_level().get_outermost()
    need = {key:1 for names in sets.values() for key in names}
    if not second:
        need.update(M_Fab1116_ClusterRock=135,M_Fab1123_CliffXL14=22,M_Fab1116_Formation=2)
    require(counts==need and set(touched)==set(levels),str(counts))
    if second:
        require(muted=={'TownRemodel%s_radio_%03d'%(kind,i) for kind,n in (('Front',8),('Footing',14)) for i in range(n)},
                'unexpected strip tags')
    require(inventory(NEW,reload=False,extra=951)==expected,'actor, material or collision drift')
    if write:
        for asset in created.values():
            require(ue.EditorAssetLibrary.save_loaded_asset(asset,False),asset.get_name())
        require(ue.EditorLoadingAndSavingUtils.save_packages(list(touched.values()),False),'save County levels')
    record('result.json',dict(mode=mode,counts=counts,created=list(created),levels=levels,muted=sorted(muted),height=survey['layers']['Height'][2]))


def ground_blend_survey():
    '''Extract the live merged landscape, plus the actual geometry/material bindings. Never save a level here.'''
    import array
    actors = ACTORS.get_all_level_actors()
    land, = [a for a in actors if isinstance(a, ue.Landscape)]
    require(land.get_editor_property('landscape_material').get_outermost().get_name() ==
            NEW + 'Finish/M_S47_CountyLandscape', 'unexpected landscape material')
    subsystem = ue.get_editor_subsystem(ue.LandscapeEditorSubsystem)
    data = {'materials': {}, 'layers': {}, 'bounds': {}}
    # Unbound paint layers use the graph's zero preview. UE 5.9 marks
    # GetTargetLayerNames ScriptNoExport on some builds. Only tolerate absent targets.
    for key in ('Height', 'Sand', 'Arroyo', 'Gravel', 'Cliff', 'RoadClear'):
        try:
            values = array.array('f', subsystem.get_heightmap_data(land, 'None') if key=='Height'
                                 else subsystem.get_weightmap_data(land, 'None', key))
        except RuntimeError as ex:
            if key == 'Height' or ("has no target layer named '%s'" % key) not in str(ex):
                raise
            data['layers'][key] = None
            continue
        require(len(values)==1009**2, key)
        data['layers'][key] = [min(values), max(values), hashlib.sha256(values).hexdigest()]
        with (OUT/(key+'.bin')).open('xb') as f:
            values.tofile(f)
    record('layers.json',data['layers'])
    lib = ue.MaterialEditingLibrary
    for a in actors:
        label = a.get_actor_label()
        for c in a.get_components_by_class(ue.StaticMeshComponent):
            if not c.static_mesh or not (c.static_mesh.get_name().startswith(('SM_County_Cliff','SM_County_Formation','SM_County_ClusterRock'))
                    or label in ('Store_gasStation','Service StationSigns 001 pole','SM_TR_Radio_Shell',
                                 'EastWingNative_SM_EW_Shell','SARO - Station Roof and Frames','saro_v2_exteriorArch')):
                continue
            data['bounds'][label] = [str(a.get_actor_bounds(False)),str(c.static_mesh.get_bounding_box())]
            for m in c.get_materials():
                if not m or m.get_name() in data['materials']:
                    continue
                base = m.get_base_material()
                report = dict(path=m.get_path_name(),base=base.get_path_name(),space=base.get_editor_property('tangent_space_normal'),
                              mode=str(base.get_editor_property('blend_mode')))
                for field in ('MP_BASE_COLOR','MP_NORMAL','MP_ROUGHNESS','MP_METALLIC','MP_MATERIAL_ATTRIBUTES'):
                    prop = getattr(ue.MaterialProperty,field)
                    n = lib.get_material_property_input_node(base,prop)
                    report[field] = [n.get_name(),lib.get_material_property_input_node_output_name(base,prop)] if n else []
                data['materials'][m.get_name()] = report
    record('result.json',data)


def main():
    require(PROJECT == Path.home() / 'SIGNAL-47/unreal/Signal47', PROJECT)
    if os.environ.get('S47_COUNTY_FINISH'):
        require(OUT.parent == PROJECT / 'Saved/UE59/AP3' and OUT.resolve() == OUT and
                ue.SystemLibrary.is_unattended() and not EDITOR.get_game_world() and
                EDITOR.get_editor_world().get_outermost().get_name() == NEW + ENTRY, 'wrong finish context')
        mode = os.environ['S47_COUNTY_FINISH']
        if mode in ('blend-preview','blend-ground','check-ground','preview-stations','blend-stations','check-stations'):
            return ground_contact(mode)
        if mode == 'trim-contact':
            return trim_contact()
        if mode == 'contact-survey':
            return ground_blend_survey()
        if mode in ('feather', 'check-feather'):
            return feather_pass(mode=='feather')
        if mode in ('apron', 'check-apron'):
            return apron_pass(mode=='apron')
        if mode in ('rim', 'check-rim'):
            return rim_pass(mode=='rim')
        if mode in ('plant', 'refresh', 'check-plant'):
            return plant_pass(mode)
        if mode in ('surface', 'check-surface'):
            return surface_pass(mode == 'surface')
        if mode in ('optics', 'check-optics'):
            return optical_pass(mode == 'optics')
        require(mode == 'survey', 'unsupported finish mode')
        return survey_finish()
    if os.environ.get('S47_COUNTY_BLOCKS'):
        require(OUT.resolve() == OUT and ue.SystemLibrary.is_unattended(), 'unattended editor only')
        return block_pass(os.environ['S47_COUNTY_BLOCKS'])
    require(OUT.parent == PROJECT / 'Saved/UE59/AP1' and OUT.resolve() == OUT, OUT)
    require(not EDITOR.get_game_world() and OUT.name in ('move','signs','reopen','capture','viewport'), 'invalid phase')
    files = json.loads((OUT / 'inputs.json').read_text())
    require(len(files) == (15 if OUT.name == 'move' else 17), 'wrong package count')
    packages = {OLD + str(Path(k).with_suffix('')) for k in files}
    root = CONTENT / (OLD if OUT.name == 'move' else NEW)[6:]
    found = {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
             for p in root.rglob('*') if p.is_file()}
    require(found == files, 'staged files differ from manifest')
    if OUT.name == 'move':
        rows = relocate(packages)
    elif OUT.name == 'signs':
        rows = bind_signs()
        snapshot(rows)
    else:
        rows = verify(packages)
        if OUT.name == 'viewport':
            viewport()
        else:
            pictures()
    record('result.json', dict(packages=len(packages), actors=len(rows), world=NEW + ENTRY))
    ue.log('S47 COUNTY CHECK ' + OUT.name + ' ' + str(len(rows)))


main()
