"""Open Caliche_TerrainRoads directly and select N1243 in the Level Editor.
Start with -nop4 -EnablePlugins=GeometryScripting -asyncstaticmeshcompilation=0.
The interactive choice moves the east pavement/shoulder seam at metre 384,
tapering to zero at metres 376 and 392. The outside gravel edge, lane markings
and analytic driving surface stay fixed. Cancel or unattended launch does nothing.
For scripted use call edit_road(unreal, 'wider') or edit_road(unreal, 'narrower').
'reference' separately reproduces the +10 cm interior-point experiment.
No saves. Inspect before saving the mesh, then the level. Undo only detaches
the profile. On any error close without saving the level or partial duplicate.
"""
import hashlib
import json
import math
import os
import struct
from pathlib import Path

LEVEL = '/Game/Signal47/Maps/Caliche_TerrainRoads'
GUID = '01A2674539677F0FA51F739553936455'
SOURCE = '/Game/Signal47/Baked/Caliche_TerrainRoads/SM_Baked_Caliche_TerrainRoads_b47b9676'
SOURCE_SHA = '1b44f37460a17b4d2a2ae4c9ff45d1520478d220a27fe32c43e986d52dd7f2e5'
OUTPUT = '/Game/Signal47/WorldEdits/Roads/SM_N1243_Profile'
# Measured render LOD0, then measured again after a complete editor restart.
ORIGINAL = '510e4916a999a0ad9f19b4880702ac5fddc6b745df24521de773b4a6b5ab2e93'
EDITED = '963e7be03423a5e848cb0c8d8ff29c5f22ae670948f755006eea8e14e2b2c8e6'
VERTEX = 1197
SEAM = 1192
CHOICES = {'wider': (SEAM, 2), 'narrower': (SEAM, -2), 'reference': (VERTEX, 10)}


def need(ok, why):
    if not ok:
        raise RuntimeError('N1243: ' + str(why))


def asset(package):
    return package + '.' + package.rsplit('/', 1)[1]


def file_path(u, package):
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    path = content / (package.removeprefix('/Game/') + '.uasset')
    need(path.resolve() == path, 'unexpected asset alias')
    return path


def clean(u):
    files = u.EditorLoadingAndSavingUtils
    need(not files.get_dirty_map_packages() and not files.get_dirty_content_packages(),
         'review pending changes before running')
    need(not u.SourceControl.is_enabled(), 'disable source control to avoid saving on duplication')


def selected(u, expected=SOURCE):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    need(editor.get_game_world() is None and world and world.get_path_name() == asset(LEVEL),
         'stop Play and open Caliche_TerrainRoads directly')
    levels = u.EditorLevelUtils.get_levels(world)
    need(len(levels) == 1 and levels[0].get_outer() == world, 'unexpected sublevel')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    selection = actors.get_selected_level_actors()
    need(len(selection) == 1, 'select N1243 only')
    actor = selection[0]

    def guid(a):
        return a.get_editor_property('actor_guid').to_string().upper()

    need(actor.get_class() == u.StaticMeshActor.static_class() and guid(actor) == GUID and actor.get_level() == levels[0]
         and actor.get_actor_label() == 'N1243' and list(map(str, actor.tags)) == ['S47Scope.RoadOnly']
         and not actor.is_hidden_ed() and not actor.get_editor_property('hidden')
         and not actor.get_editor_property('is_editor_only_actor'), 'wrong or hidden road actor')
    strip = actor.static_mesh_component
    need(strip and strip == actor.root_component and strip.get_owner() == actor and not strip.get_attach_parent()
         and not strip.get_editor_property('is_editor_only')
         and strip.static_mesh and strip.static_mesh.get_path_name() == asset(expected),
         'original unparented road required. Existing changes will not be replaced')
    owners = []
    for other in actors.get_all_level_actors():
        if other != actor:
            need(guid(other) != GUID and other.get_actor_label().casefold() != 'n1243', 'duplicate road')
        for part in other.get_components_by_class(u.StaticMeshComponent):
            if part.static_mesh and part.static_mesh.get_path_name() in (asset(SOURCE), asset(OUTPUT)):
                owners.append(part)
    need(owners == [strip], 'ambiguous road mesh')
    t = strip.get_world_transform()
    def xyz(v):
        return v.x, v.y, v.z
    need(xyz(t.translation) == (800000, 0, 0) and xyz(t.rotation) == (0, 0, 0)
         and abs(t.rotation.w) == 1 and xyz(t.scale3d) == (1, 1, 1), 'road transform changed')
    return strip


def check_strip(u, strip, mesh, mats):
    need(strip.static_mesh == mesh and list(strip.get_materials()) == mats
         and strip.get_owner().get_actor_enable_collision() and strip.get_editor_property('visible')
         and not strip.get_editor_property('hidden_in_game')
         and strip.get_collision_enabled() == u.CollisionEnabled.QUERY_ONLY
         and str(strip.get_collision_profile_name()) == 'Custom'
         and strip.get_collision_response_to_channel(u.CollisionChannel.ECC_VISIBILITY) == u.CollisionResponseType.ECR_BLOCK,
         'material, visibility or collision changed')


# S47RoadShape::HighwayTop on the motel plateau, local cm.
def base(x, z):
    return 1.1 * math.sin(x * 0.0061 + 0.7) * math.cos(z * 0.0047 + 0.3) + 0.7 * math.sin((x + z) * 0.0032 + 1.9) + 0.4 * math.sin(z * 0.011 - x * 0.004 + 0.4)


def height(x, y):
    need(abs(x) <= 600.01 and 36500 < y < 42000 and (math.hypot(x / 100 + 14.75, y / 100 - 386) < 44), 'outside straight flat section')
    ground = 100 * (base(-14.75, 386) - base(-1.8, 0))
    if abs(x) <= 480:
        return ground + 12 - 6 * (x / 480) ** 2
    return ground + max(0., (600 - abs(x)) * .05)


def geometry(u, mesh):
    lod = u.GeometryScriptMeshReadLOD()
    lod.set_editor_property('lod_type', u.GeometryScriptLODType.RENDER_DATA)
    lod.set_editor_property('lod_index', 0)
    dyn = u.DynamicMesh()
    m, ok = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh, dyn, u.GeometryScriptCopyMeshFromAssetOptions(), lod)
    need(m == dyn and ok == u.GeometryScriptOutcomePins.SUCCESS, 'render data')
    q = u.GeometryScript_MeshQueries
    _, vp, gap = q.get_all_vertex_positions(m, False)
    _, tr, gap2 = q.get_all_triangle_indices(m, False)
    need(not gap and (not gap2), 'ID gaps')

    def xyz(a):
        return [(p.x, p.y, p.z) for p in a]
    v = xyz(u.GeometryScript_List.convert_vector_list_to_array(vp))
    f = xyz(u.GeometryScript_List.convert_triangle_list_to_array(tr))
    need(len(v) == 4900 and len(f) == 8388, 'LOD0')

    def method(key):
        names = [k for k in dir(q) if k.replace('_', '') == key]
        need(len(names) == 1, key)
        return getattr(q, names[0])
    layers = method('getnumuvsets')(m)
    triangles_uv = method('gettriangleuvs')
    need(0 < layers <= 8, 'UV count')
    attrs = []
    for i in range(len(f)):
        corners = [[], [], []]
        for j in range(layers):
            a, b, c, ok = triangles_uv(m, j, i)
            need(ok, 'incomplete UV')
            for corner, t in zip(corners, (a, b, c)):
                corner.extend([t.x, t.y])
        attrs.append(corners)
    return (m, v, f, attrs)


def digest(v, f, attrs):
    # Preserve winding and every UV corner, allowing only triangle and cyclic ordering.
    rows = []
    for tri, data in zip(f, attrs, strict=True):
        corners = tuple((tuple(v[idx]) + tuple(uv) for idx, uv in zip(tri, data, strict=True)))
        rows.append(min(corners, corners[1:] + corners[:1], corners[2:] + corners[:2]))
    return hashlib.sha256(json.dumps(sorted(rows), allow_nan=False).encode()).hexdigest()


def samples(v, f, index):
    out = []
    for tri in f:
        if index not in tri:
            continue
        a, b = [v[i] for i in tri if i != index]
        t = v[index]
        out.append(tuple((0.78 * x + 0.11 * y + 0.11 * z for x, y, z in zip(t, a, b))))
    need(len(out) == 6, 'six contacts')
    return out


def trace(u, strip, refs):
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    out = []
    for x, y, z in refs:
        ideal = height(x, y)
        for flag in (False, True):
            hit = u.SystemLibrary.line_trace_single(world, u.Vector(800000 + x, y, z + 5), u.Vector(800000 + x, y, z - 5), u.TraceTypeQuery.ECC_VISIBILITY, flag, [], u.DrawDebugTrace.NONE, False)
            t = hit.to_tuple() if hit else []
            need(t and t[0] and (not t[1]) and t[7].z >= .95 and (t[9] == strip.get_owner()) and (t[10] == strip), ('trace', x, y, flag))
            actual = t[5].z
            need(abs(actual - z) < 0.012 and abs(ideal - actual) < 0.42, ('height cm', x, y, flag, z, actual, ideal))
            out.append([x, y, flag, z, actual, ideal])
    return out


def reference(v, f, uv):
    need(hashlib.sha256(json.dumps([v, f], allow_nan=False).encode()).hexdigest() == ORIGINAL,
         'unexpected source LOD')
    x, y, _ = v[VERTEX]
    p = x + 10., y, height(x + 10., y)
    after = list(v)
    after[VERTEX] = struct.unpack('<fff', struct.pack('<fff', *p))
    need(digest(after, f, uv) == EDITED, 'unexpected profile or source UVs')
    return after


def validate_fan(v, f, index, target):
    # ED116 area, slope and closed-ring checks. The analytic section is
    # piecewise quadratic in X; all extrema vs a planar face occur on an
    # edge, at an endpoint, at the shoulder seam or where slopes match.
    x, y, z = v[index]
    need(sum(math.dist(p, v[index]) < .01 for p in v) == 1, 'split control point')
    ring = {}
    for tri in f:
        if index not in tri:
            continue
        a, b = [v[tri[(tri.index(index) + k) % 3]] for k in (1, 2)]
        need(a not in ring, 'branched ring')
        ring[a] = b

        def area(p):
            return (a[0]-p[0])*(b[1]-p[1]) - (a[1]-p[1])*(b[0]-p[0])

        old = area(v[index])
        need(abs(old) > 1 and .94 < area(target) / old < 1.06, 'stretch or winding')
        slope = ((a[2]-z)*(b[1]-y) - (a[1]-y)*(b[2]-z)) / old
        need(abs(target[2]-z-(target[0]-x)*slope) < .15, 'surface delta')
        for first, last in ((target, a), (a, b), (b, target)):
            x0, y0, z0 = first
            dx, dy, dz = (r-l for l, r in zip(first, last))
            points = [0., 1.]
            if dx:
                points.extend([(480-x0)/dx, (-19200*dz/dx-x0)/dx])
            for t in points:
                if 0 <= t <= 1:
                    xx = x0 + dx*t
                    need(0 <= xx <= 600 and abs(height(xx, y0+dy*t) - z0 - dz*t) < .41, 'profile drift')
    need(len(ring) == 6 and set(ring) == set(ring.values()), 'fan boundary')
    p, visited = next(iter(ring)), set()
    while p not in visited:
        visited.add(p)
        p = ring[p]
    need(len(visited) == 6, 'disconnected fan')


def proposal(v, f, uv, choice):
    need(choice in CHOICES, 'explicit choice required')
    after = reference(v, f, uv)  # original pin and ED128 digest including every UV
    index, dx = CHOICES[choice]
    if index == SEAM:
        x, y, z = v[index]
        need(math.dist((x, y), (480, 38400)) < .001 and abs(z-height(x,y)) < .001, 'seam')
        after = list(v)
        # Keep the 6 cm break in the transverse profile, shared by both faces.
        after[index] = struct.unpack('<fff', struct.pack('<fff', x+dx, y, z))
    validate_fan(v, f, index, after[index])
    return after


def prepare(u, strip, source, choice):
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    path = file_path(u, OUTPUT)
    need(not any(os.path.lexists(path.with_suffix(suffix))
                 for suffix in ('.uasset', '.umap', '.uexp', '.ubulk', '.uptnl'))
         and not assets.does_asset_exist(OUTPUT)
         and not u.find_object(None, asset(OUTPUT)), 'copy exists. Inspect it in the Content Browser')
    need(hashlib.sha256(file_path(u, SOURCE).read_bytes()).hexdigest() == SOURCE_SHA,
         'source model changed on disk')
    dyn, v, f, uv = geometry(u, source)
    after = proposal(v, f, uv, choice)
    index = CHOICES[choice][0]
    wanted = digest(after, f, uv)
    trace(u, strip, samples(v, f, index))
    m, valid = u.GeometryScript_MeshEdits.set_vertex_position(dyn, index, u.Vector(*after[index]))
    need(m == dyn and valid, 'vertex edit failed')
    clean(u)
    copy = assets.duplicate_loaded_asset(source, OUTPUT)
    need(copy and copy != source and copy.get_path_name() == asset(OUTPUT), 'copy refused')
    m, ok = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
        dyn, copy, u.GeometryScriptCopyMeshToAssetOptions(), u.GeometryScriptMeshWriteLOD())
    need(m == dyn and ok == u.GeometryScriptOutcomePins.SUCCESS, 'copy update failed')
    need(copy.get_material(0) == source.get_material(0) and digest(*geometry(u, copy)[1:]) == wanted,
         'unexpected render mesh, winding, material or UVs')
    need(not os.path.lexists(path) and [p.get_name() for p in u.EditorLoadingAndSavingUtils.get_dirty_content_packages()] == [OUTPUT]
         and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'unexpected dirty packages')
    return copy, samples(after, f, index)


def edit_road(u, choice=None):
    if choice is not None:
        need(choice in CHOICES, 'unknown request. Use wider, narrower or reference')
    need(hasattr(u, 'GeometryScript_AssetUtils') and
         '-asyncstaticmeshcompilation=0' in u.SystemLibrary.get_command_line().lower().split(),
         'start with -EnablePlugins=GeometryScripting -asyncstaticmeshcompilation=0 -nop4')
    clean(u)
    strip = selected(u)
    source = strip.static_mesh
    overrides = list(strip.get_editor_property('override_materials'))
    mats = list(strip.get_materials())
    need(len(mats) == 1 and mats[0], 'single road material required')
    check_strip(u, strip, source, mats)
    if choice is None:
        u.log('N1243 selected. No changes. Use wider or narrower for the pavement seam, reference for the inner point.')
        return
    copy, refs = prepare(u, strip, source, choice)
    need(selected(u) == strip, 'selection changed. Leave the copy unsaved')
    with u.ScopedEditorTransaction('Assign N1243 road profile'):
        strip.get_owner().modify()
        strip.modify()
        try:
            strip.set_editor_property('static_mesh', copy)
            need(selected(u, OUTPUT) == strip, 'owner, scope or transform changed')
            check_strip(u, strip, copy, mats)
            need(list(strip.get_editor_property('override_materials')) == overrides, 'override changed')
            trace(u, strip, refs)
            files = u.EditorLoadingAndSavingUtils
            need([p.get_name() for p in files.get_dirty_map_packages()] == [LEVEL]
                 and [p.get_name() for p in files.get_dirty_content_packages()] == [OUTPUT], 'unexpected packages')
        except Exception:
            strip.set_editor_property('static_mesh', source)
            if list(strip.get_editor_property('override_materials')) != overrides:
                strip.set_editor_property('override_materials', overrides)
            check_strip(u, strip, source, mats)
            raise
    u.log('N1243: ' + choice + ' at road metre 384. Checked 12 contacts before and 12 after. Unsaved mesh: ' + OUTPUT
          + '. Inspect, then save the mesh before the map. Undo reverts the assignment only.')


def choose(u):
    edit_road(u)
    if '-unattended' in u.SystemLibrary.get_command_line().lower().split():
        return
    ret = u.AppReturnType
    answer = u.EditorDialog.show_message(
        'N1243 | Pavement edge at 384 m',
        'Yes: widen by 2 cm. No: narrow by 2 cm. Cancel: inspect only.\n'
        'Only the east pavement edge moves. The outer shoulder and driving line stay fixed.',
        u.AppMsgType.YES_NO_CANCEL, ret.CANCEL)
    if answer not in (ret.YES, ret.NO):
        return
    choice = 'wider' if answer == ret.YES else 'narrower'
    confirm = u.EditorDialog.show_message(
        'N1243 | Confirm local edit', 'Make the pavement 2 cm ' + choice +
        ' at 384 m? This creates an unsaved copy and assigns it to N1243.',
        u.AppMsgType.YES_NO, ret.NO)
    if confirm == ret.YES:
        edit_road(u, choice)


if __name__ == '__main__':
    import unreal
    try:
        choose(unreal)
    except Exception:
        unreal.log_warning('N1243: stop and inspect the actor and unsaved packages. Do not save partial changes.')
        raise
