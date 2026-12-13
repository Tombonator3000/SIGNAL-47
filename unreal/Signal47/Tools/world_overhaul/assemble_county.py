"""UE 5.8.4 PythonScript commandlet only. Inspect or create the persistent world once. Never save a sublevel."""
from collections import Counter
from pathlib import Path
import hashlib
import json
import math
import os
import re
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import append_saro_shell as shell
import append_saro_props as props
import append_saro_photolab as lab
import append_saro_toilet as toilet

CONTENT = Path(__file__).resolve().parents[2] / 'Content'
ROOT = '/Game/Signal47/Maps/'
MAPS = CONTENT / ROOT.removeprefix('/Game/')
# None = AlwaysLoaded. The two booleans are game startup visibility, not editor visibility.
LAYERS = {'CalicheWorld_Art': None, 'Caliche_Town': None, 'SARO_Observatory': None,
          'Caliche_TerrainRoads': False, 'Caliche_Outposts': True}


def require(ok, message):
    if not ok:
        raise RuntimeError('S47 main preview: ' + message)


def fingerprints():
    return {p.name: (p.stat().st_mtime_ns, hashlib.sha256(p.read_bytes()).hexdigest())
            for p in MAPS.glob('*.umap')}


def identity(stream):
    t = stream.get_editor_property('level_transform')
    pos, rot, scale = t.translation, t.rotation, t.scale3d
    return all(abs(v) <= .0001 for v in (pos.x, pos.y, pos.z, rot.x, rot.y, rot.z, abs(rot.w) - 1,
                                       scale.x - 1, scale.y - 1, scale.z - 1))


def check_entry(actor, tag, channels):
    # The door hardware and collision rails stay on the original animated rig.
    require(tag in ENTRY_MODELS and isinstance(actor, unreal.StaticMeshActor), 'unexpected entry part ' + tag)
    c = actor.static_mesh_component
    model = 'SM_Arrival_' + ENTRY_MODELS[tag]
    require(c and actor.root_component == c and not actor.get_attach_parent_actor()
            and not c.get_attach_parent() and not c.get_children_components(False)
            and len(actor.get_components_by_class(unreal.PrimitiveComponent)) == 1
            and not actor.is_hidden_ed() and actor.get_editor_property('hidden') and actor.get_actor_enable_collision()
            and not actor.get_editor_property('is_editor_only_actor') and not c.get_editor_property('is_editor_only')
            and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and not c.get_editor_property('can_ever_affect_navigation') and not c.get_editor_property('generate_overlap_events')
            and c.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION
            and all(c.get_collision_response_to_channel(ch) == unreal.CollisionResponseType.ECR_IGNORE for ch in channels)
            and c.static_mesh and c.static_mesh.get_path_name() == '/Game/Signal47/Art/ArrivalEntrance/' + model + '.' + model
            and c.get_num_materials() > 0 and all(c.get_material(i) for i in range(c.get_num_materials())),
            'invalid entry model, materials or collision ' + tag)
    t = c.get_world_transform()
    require(all(getattr(t.scale3d, axis) > 0 for axis in 'xyz'), 'invalid entry scale ' + tag)
    if tag == ENTRY + 'rampEntrance':
        require(all(abs(getattr(t.translation, k) - v) < .0001 and abs(getattr(t.scale3d, k) - 1.) < .0001
                    and abs(getattr(t.rotation, k)) < .0001 for k, v in zip('xyz', (-627, 522, 0))),
                'entry canopy outside the fixed ramp and door')
    else:
        require(unreal.SystemLibrary.get_component_bounds(c)[1].x < 30., 'visitor sign too wide ' + tag)


def check_wing(actor, tag, expected, channels):
    require(tag in expected and len(actor.tags) == 1, 'unexpected EastWing key ' + tag)
    c = actor.static_mesh_component
    native = tag.startswith(shell.PREFIX)
    query = tag in (shell.PREFIX + 'Shell', shell.PREFIX + 'Ceiling')
    mode = unreal.CollisionEnabled.QUERY_ONLY if query else unreal.CollisionEnabled.NO_COLLISION
    response = unreal.CollisionResponseType.ECR_BLOCK if native else unreal.CollisionResponseType.ECR_IGNORE
    lighting = c.get_editor_property('lighting_channels')
    # The actor mask keeps the native shell inert until BuildDetailed. Check the underlying body.
    require(c == actor.root_component and c.static_mesh.get_path_name() == expected[tag]
            and actor.get_editor_property('hidden') and actor.get_actor_enable_collision() == (not native)
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
            and c.get_editor_property('generate_overlap_events') == native
            and c.get_editor_property('can_ever_affect_navigation') == native
            and not c.get_editor_property('use_default_collision')
            and c.get_editor_property('body_instance').get_editor_property('collision_enabled') == mode
            and all(c.get_collision_response_to_channel(ch) == response for ch in channels)
            and c.get_editor_property('cast_shadow') == (tag != shell.PREFIX + 'WindowGlass')
            and [lighting.get_editor_property('channel' + str(i)) for i in range(3)] == [True, False, False],
            'EastWing flags or mesh ' + tag)
    if native:
        require(c.get_collision_object_type() == unreal.CollisionChannel.ECC_WORLD_DYNAMIC
                and shell.wear.pose(actor) == [0.] * 6 + [1.] * 3, 'shell alignment ' + tag)


PRE_STATION = 'f0ce1c5eaead5402375e06ddab0d907529d962ab29c1c7e24d203ecabc0a8161'
STATION = 'S47SaroPart.station.'
STATION_MODELS = {
    'S47SaroPart.station.cbMic': '/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Microphone_34.office_assets_radio_Microphone_34',
    'S47SaroPart.station.recordsPhone': '/Game/Free/Office/office_phone/StaticMeshes/office_phone.office_phone',
}
PRE_ENTRY = '2b0d364a23882972c791b3d67a9997090cff8c09815170f13badb1f432f57e1f'
ENTRY = 'S47SaroPart.arrival.'
ENTRY_MODELS = {ENTRY + 'visitorWest': 'VisitorSign', ENTRY + 'visitorEast': 'VisitorSign',
                ENTRY + 'rampEntrance': 'Entrance'}
DESK = 'S47SaroPart.desk.'
PRE_DESK = '0e73cde7ae4bc67de0347bc16269ec4033332223a8c29c8bc53194da110bc8c7'
DALE = 'S47SaroPart.dale.'
PRE_DALE = 'a7c4f90cd2435c51f51cde7359be9de0616d3a35023dbde4e6717e6493bdfb4a'


# These two exact maps may omit the next migration. Never infer a legacy map from missing actors.
PRE_ARCHIVE = '71ee772e5675a04d6c2b7506a13245166129a7897f221909cb0892793a30bc22'
PRE_DETAIL = 'f8d377e64458421837d93f3b3469d7d5db2e28a5977e275507bbd3aad2bd3ba8'
WORK = 'S47SaroPart.records.'
DETAIL = 'S47SaroPart.entryDetail.'
WORK_MODELS = {WORK + tag: '/Game/RecordsRoom/SM_Rec_' + model for tag, model in (
    ('workTable', 'WorkTable'), ('tablePapers', 'Papers'), ('tableFolders', 'Folders'),
    ('typewriter', 'Typewriter'), ('fittings', 'Fittings'))}
DETAIL_MODELS = {DETAIL + tag: '/Engine/BasicShapes/Cube' for tag in ('serviceStopLine', 'receptionPlaqueBoard')}


def additions(saro, older):
    if saro in (*older, PRE_ENTRY, PRE_STATION):
        return {}, {}, {}
    require(all(re.fullmatch('[a-f0-9]{64}', h) for h in (PRE_ARCHIVE, PRE_DETAIL))
            and len({PRE_ARCHIVE, PRE_DETAIL} - {PRE_STATION, PRE_ENTRY, *older}) == 2,
            'unsealed or duplicate SARO checkpoints')
    if saro == PRE_ARCHIVE:
        return STATION_MODELS, {}, {}
    return STATION_MODELS, WORK_MODELS, {} if saro == PRE_DETAIL else DETAIL_MODELS


def check_groups(keys, station, work, detail):
    for prefix, expected in ((STATION, station), (DETAIL, detail)):
        require({k for k in keys if k.startswith(prefix.casefold())} == {k.casefold() for k in expected}, prefix + ' key set')
    records = {k for k in keys if k.startswith(WORK.casefold())}
    extra = {k.casefold() for k in work}
    # The previous 96 record keys stay intact even if one new key is renamed.
    require(extra <= records and hashlib.sha256('\n'.join(sorted(records - extra)).encode()).hexdigest() ==
            'c3dc2b53cfe950a9af65885420b5fee22468e44a308444b16731a469b04d1cf7', 'archive key set')


PRE_LIVED = 'c4139f44dafddaf0aeb1a13a72e86e448b9d4790ee8be78646547b6bf621debd'
LIVED = 'S47SaroPart.lived.LivedSaroShell'
LIVED_MODEL = '/Game/Lived/Shell/SM_Lived_SaroShell.SM_Lived_SaroShell'
LIVED_GUID = '01A270AAD2E275168CCE23A39822D5A3'


def lived_models(saro, detail):
    if not detail or saro == PRE_LIVED:
        return {}
    require(re.fullmatch('[0-9A-F]{32}', LIVED_GUID) and LIVED_GUID != '0'*32,
            'unsealed SARO shell or changed 628 map')
    return {LIVED: LIVED_MODEL}


def check_lived_keys(keys, guids, lived):
    require({k for k in keys if k.startswith('s47saropart.lived.')} == {k.casefold() for k in lived},
            'SARO shell key set')
    if lived:
        old = {g.upper() for g in guids} - {LIVED_GUID}
        require(len(guids) == 629 and len(old) == 628 and hashlib.sha256('\n'.join(sorted(old)).encode()).hexdigest()
                == '7b0c12f2eaf7f446358f3bafca75db5e95d42346f508445a0968a336800a513a', 'changed SARO identities')


def check_new_part(a, key, models, channels, hard, soft):
    station = key.startswith(STATION)
    roof = key == LIVED
    cls = unreal.S47OptionalMeshPart if station or roof else unreal.StaticMeshActor
    require(key in models and a.get_class() == cls.static_class() and list(map(str, a.tags)) == [key]
            and not a.get_attach_parent_actor() and not a.is_hidden_ed() and a.get_editor_property('hidden')
            and not a.get_editor_property('is_editor_only_actor'), 'invalid SARO placement ' + key)
    t = a.get_actor_transform()
    require(all(math.isfinite(getattr(v, f)) for v in (t.translation, t.scale3d, t.rotation) for f in 'xyz')
            and math.isfinite(t.rotation.w) and min(t.scale3d.x, t.scale3d.y, t.scale3d.z) > 0, 'transform ' + key)
    c = a.static_mesh_component
    if station or roof:
        present = check_optional_saro(a, key, models, channels, trace=station)
        if roof:
            require(present and a.get_placement_mesh_path() == LIVED_MODEL
                    and a.get_editor_property('actor_guid').to_string().upper() == LIVED_GUID
                    and c.static_mesh.get_num_lods() > 0 and c.static_mesh.get_num_triangles(0) > 0
                    and c.get_num_materials() == 8 and not c.get_editor_property('generate_overlap_events')
                    and not c.get_editor_property('can_ever_affect_navigation')
                    and c.get_editor_property('cast_shadow') == a.get_editor_property('cast_shadow'),
                    'invalid SARO shell binding')
            # Door registration is fixed. Authored finishes and shadows may change.
            for pose in (t, c.get_world_transform()):
                require(all(abs(getattr(pose.translation, f)) <= .0001 and abs(getattr(pose.rotation, f)) <= .0001
                            and abs(getattr(pose.scale3d, f)-1.) <= .0001 for f in 'xyz')
                        and abs(abs(pose.rotation.w)-1.) <= .0001, 'SARO shell outside door frame')
        mesh = a.get_placement_mesh_path().split('.')[0]
        require(mesh in soft and mesh not in hard, 'station soft reference ' + key)
        require(all(not a.get_placement_material_path(i) or a.get_placement_material_path(i).split('.')[0] in soft
                    for i in range(len(a.get_editor_property('materials')))), 'missing soft material ' + key)
        if not present:
            return False
        require(unreal.S47OptionalMeshPart.has_placement_responses(c, station), 'station or shell trace mask ' + key)
        relative = c.get_relative_transform()
        require(all(abs(getattr(relative.translation, f)) < .0001 and abs(getattr(relative.rotation, f)) < .0001
                    and abs(getattr(relative.scale3d, f) - 1.) < .0001 for f in 'xyz')
                and abs(abs(relative.rotation.w)-1.) < .0001, 'station child transform ' + key)
        for i in range(len(a.get_editor_property('materials'))):
            path = a.get_placement_material_path(i)
            require(not path or (i < c.get_num_materials()
                    and c.get_material(i) and c.get_material(i).get_path_name() == path), 'station material ' + key)
    else:
        mesh = models[key]
        require(c and a.root_component == c and a.get_actor_enable_collision() and not c.get_attach_parent()
                and not c.get_children_components(False) and mesh in hard and c.static_mesh
                and c.static_mesh.get_path_name() == mesh+'.'+mesh.split('/')[-1]
                and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
                and not c.get_editor_property('generate_overlap_events') and not c.get_editor_property('can_ever_affect_navigation')
                and c.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION
                and all(c.get_collision_response_to_channel(ch) == unreal.CollisionResponseType.ECR_IGNORE for ch in channels),
                'invalid SARO mesh ' + key)
        require(unreal.S47OptionalMeshPart.has_placement_responses(c, False), 'passive trace mask ' + key)
        overrides = c.get_editor_property('override_materials')
        if key.startswith(DETAIL):
            require(len(overrides) == 1 and overrides[0] == c.get_material(0), 'missing paint ' + key)
        else:
            require(max(t.scale3d.x, t.scale3d.y, t.scale3d.z)-min(t.scale3d.x, t.scale3d.y, t.scale3d.z) <= .0001,
                    'archive scale ' + key)
            # The desk has separate hunt collision. Fittings belong to the room shell.
            if key in (WORK+'workTable', WORK+'fittings'):
                xyz = (-365, 860, 0) if key.endswith('workTable') else (0, 0, 0)
                require(all(abs(getattr(t.translation, f)-x) <= .001 and abs(getattr(t.rotation, f)) <= .001
                            and abs(getattr(t.scale3d, f)-1) <= .001 for f, x in zip('xyz', xyz))
                        and abs(abs(t.rotation.w)-1.) <= .001, 'fixed archive pose ' + key)
        require(c.get_num_materials() == 1 and all(m and m.get_path_name().split('.')[0] in hard for m in overrides),
                'missing hard override ' + key)
    require(len(a.get_components_by_class(unreal.PrimitiveComponent)) == 1 and not c.get_editor_property('is_editor_only')
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_num_materials() > 0 and all(c.get_material(i) for i in range(c.get_num_materials())),
            'missing or hidden SARO component ' + key)
    return True


def office_paths(*, desk=False):
    # A missing Free manifest must not drop the expected keys or allow empty soft paths.
    name = 'control-detail.json' if desk else 'dale-office.json'
    data = json.loads((CONTENT.parent / 'Config/Props' / name).read_bytes())
    retained = {'control-detail-cabinet-retained-' + suffix for suffix in ('file', 'pages', 'notebook')}
    result = {}
    for prop in data['props']:
        if desk and prop['id'] in retained:
            continue
        model = prop['model']
        path = model
        if not model.startswith('/Game/'):
            group = 'Radio' if model == 'cassette_tcd5' else 'Office'
            pack = next((p for p in ('office_assets_radio', 'retro_office_props') if model.startswith(p+'_')), model)
            path = f'/Game/Free/{group}/{pack}/StaticMeshes/{model}.{model}'
        result[(DESK if desk else DALE) + prop['id']] = path
    # Sorted tag=soft-path pairs verified independently against the SARO snapshot.
    pairs = '\n'.join(sorted(k+'='+v for k, v in result.items()))
    if desk:
        require(len(data['props']) == 15 and len(result) == 12 and retained <= {p['id'] for p in data['props']}
                and data['area'] == 'saro' and data['parent'] == 'room.group'
                and hashlib.sha256(pairs.encode()).hexdigest() ==
                '5f0f70d78caf1d576c4f055311e79c9f40955a6addb3da524c2e69037fbc654a', 'Desk manifest changed')
        return result
    require(len(result) == len(data['props']) == 72 and hashlib.sha256(pairs.encode()).hexdigest() ==
            'c0eb2fd93263b55dab2bb08227a8cd0d9f24db3d6e1d38879432ff9393ff7b34', 'Dale manifest changed')
    return result


CONTROL = 'S47SaroPart.control.'
PRE_CONTROL = '4cfc25933f177a91c1fd56100a14fb40fa51a7129a3fd3a802cc0fc816d207a6'
CONTROL_NAMES = {'LivedControlFloor', 'Saro1986_RX3Detail', 'Saro1986_ConsoleTrim'}


def check_control(a, c, key):
    # Match the room driver's role test in mesh-local space. Do not freeze editor transforms.
    mesh = c.static_mesh
    require(mesh.get_num_lods() > 0 and mesh.get_num_triangles(0) > 0, 'empty control mesh ' + key)
    box = mesh.get_bounding_box()
    x, y, height = [getattr(box.max, f) - getattr(box.min, f) for f in 'xyz']
    width, depth = max(x, y), min(x, y)
    roles = {'LivedControlFloor': height < depth and width <= 2 * depth,
             'Saro1986_RX3Detail': height > width,
             'Saro1986_ConsoleTrim': 0 < height < width and width > 2 * depth}
    require(box.get_editor_property('is_valid') and all(map(math.isfinite, (x, y, height)))
            and depth > 0 and height >= 0 and roles[key.removeprefix(CONTROL)], 'control mesh proportions ' + key)
    for t in (a.get_actor_transform(), c.get_world_transform()):
        require(all(math.isfinite(getattr(v, f)) for v in (t.translation, t.scale3d, t.rotation) for f in 'xyz')
                and math.isfinite(t.rotation.w) and min(t.scale3d.x, t.scale3d.y, t.scale3d.z) > 0,
                'invalid control transform ' + key)
    t = c.get_relative_transform()
    require(all(abs(getattr(t.translation, f)) <= .0001 and abs(getattr(t.rotation, f)) <= .0001
                and abs(getattr(t.scale3d, f)-1.) <= .0001 for f in 'xyz') and abs(abs(t.rotation.w)-1.) <= .0001
            and not a.get_editor_property('is_editor_only_actor')
            and not c.get_editor_property('generate_overlap_events') and not c.get_editor_property('can_ever_affect_navigation')
            and c.get_editor_property('cast_shadow') == a.get_editor_property('cast_shadow'),
            'control flags or attachment ' + key)
    materials = c.get_materials()
    require(len(materials) > 0 and all(materials), 'missing control material ' + key)
    # A broken TSoftObjectPtr also reads as None in Python. Check its serialized path.
    for i in range(len(a.get_editor_property('materials'))):
        path = a.get_placement_material_path(i)
        require(not path or (i < len(materials) and materials[i].get_path_name() == path),
                f'unresolved control material {key} slot {i}')


def check_optional_saro(a, key, expected, channels, *, trace):
    require(key in expected and isinstance(a, unreal.S47OptionalMeshPart) and len(a.tags) == 1
            and a.get_actor_enable_collision() is False
            and a.get_editor_property('hidden') and a.get_editor_property('block_visibility') == trace
            and a.root_component and a.root_component.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE,
            'invalid optional SARO placement ' + key)
    pieces = a.get_components_by_class(unreal.StaticMeshComponent)
    c = a.static_mesh_component
    # Initial parity is checked on append. A replacement must resolve to the
    # saved mesh, and only a known optional package can legitimately be absent.
    saved = a.get_placement_mesh_path()
    require(saved and saved.startswith('/') and '.' in saved, 'missing optional SARO mesh path ' + key)
    if key.startswith(CONTROL):
        # Unlike the optional Dale packs, all three original control assets are tracked.
        require(c, 'missing control model ' + key)
        channels = [getattr(unreal.CollisionChannel, n) for n in dir(unreal.CollisionChannel) if n.isupper()]
        channels = [ch for ch in channels if 0 <= getattr(ch, 'value', -1) < 32]
        require(unreal.CollisionChannel.ECC_VISIBILITY in channels and shell.baker._use_channel() in channels,
                'control channels unavailable')
    if not c:
        package = expected[key].split('.')[0]
        require(saved == expected[key] and not pieces and
                not (CONTENT / (package.removeprefix('/Game/') + '.uasset')).is_file(),
                'unavailable replacement or failed optional SARO registration ' + key)
        return False
    require(c and len(pieces) == 1 and c == pieces[0] and c.get_owner() == a and c.get_attach_parent() == a.root_component
            and c.static_mesh and c.static_mesh.get_path_name() == saved
            and c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
            and c.get_collision_object_type() == unreal.CollisionChannel.ECC_WORLD_DYNAMIC
            and c.get_editor_property('body_instance').get_editor_property('collision_enabled') == (unreal.CollisionEnabled.QUERY_ONLY if trace else unreal.CollisionEnabled.NO_COLLISION)
            and all(c.get_collision_response_to_channel(ch) == (unreal.CollisionResponseType.ECR_BLOCK
                    if trace and ch == unreal.CollisionChannel.ECC_VISIBILITY else unreal.CollisionResponseType.ECR_IGNORE)
                    for ch in channels), 'invalid optional SARO model ' + key)
    if key.startswith(CONTROL):
        check_control(a, c, key)
    return True


MESA = 'S47TownPart.diner.SM_MesaV2_'
PRE_MESA = 'cb426456fc82c7ab95f4e0b41665cd5df397d6f794a76867211bf646f61aa013'
MESA_KEYS = {MESA + part for part in ('Shell', 'Walls', 'Floor', 'Counter', 'Booths', 'Kitchen', 'Glass')}


def check_mesa(a, key, channels):
    # The walking plan fixes the frame. Initial model, shadow and material parity
    # belong to append. ClaimMesa checks replacement geometry against the plan.
    solid = key != MESA + 'Glass'
    require(key in MESA_KEYS and isinstance(a, unreal.S47OptionalMeshPart) and len(a.tags) == 1
            and a.get_editor_property('hidden') and not a.get_actor_enable_collision()
            and a.get_editor_property('block_visibility') == solid and a.root_component
            and a.root_component.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
            and not a.get_attach_parent_actor(), 'invalid Mesa placement ' + key)
    saved = a.get_placement_mesh_path()
    require(saved and saved.startswith('/') and '.' in saved, 'missing Mesa mesh path ' + key)
    c = a.static_mesh_component
    # Same unparented site frame used by S47MesaDinerV2::RootOrigin.
    for t in [a.get_actor_transform()] + ([c.get_world_transform()] if c else []):
        require(all(abs(getattr(t.translation, f)-v) < .001 and abs(getattr(t.scale3d, f)-1.) < .001
                    and abs(getattr(t.rotation, f)) < .001 for f, v in zip('xyz', (797995., 199995., 430.900639)))
                and abs(abs(t.rotation.w)-1.) < .001, 'misaligned Mesa frame ' + key)
    pieces = a.get_components_by_class(unreal.StaticMeshComponent)
    if not c:
        model = key.split('.')[-1]
        package = 'Licensed/Tripo20261115/Diner/' + model
        require(not pieces and saved == '/Game/' + package + '.' + model
                and not (CONTENT / (package+'.uasset')).is_file(), 'unavailable Mesa replacement or registration ' + key)
        return False
    mode = unreal.CollisionEnabled.QUERY_ONLY if solid else unreal.CollisionEnabled.NO_COLLISION
    require(len(pieces) == 1 and c == pieces[0] and c.get_owner() == a and c.get_attach_parent() == a.root_component
            and c.static_mesh and c.static_mesh.get_path_name() == saved
            and c.get_editor_property('cast_shadow') == a.get_editor_property('cast_shadow')
            and c.get_editor_property('receives_decals') and c.get_editor_property('visible')
            and not c.get_editor_property('hidden_in_game') and all(c.get_materials())
            and c.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
            and c.get_collision_object_type() == unreal.CollisionChannel.ECC_WORLD_DYNAMIC
            and c.get_editor_property('body_instance').get_editor_property('collision_enabled') == mode
            and all(c.get_collision_response_to_channel(ch) == (unreal.CollisionResponseType.ECR_BLOCK
                    if solid and ch == unreal.CollisionChannel.ECC_VISIBILITY else unreal.CollisionResponseType.ECR_IGNORE)
                    for ch in channels), 'invalid Mesa component ' + key)
    return True


# The old layers may omit a whole batch only at their exact pre-append hashes.
# Anchor positions and yaw are authored in the editor, never inferred from the ticker.
OUTPOSTS, OBSERVATORY = 'Caliche_Outposts', 'SARO_Observatory'
PRE_FIELD_OUTPOSTS = '1d398a3242a11b4b97cc480060ba9d9f8c84b6d247903662aca11f1ca431dee1'
PRE_FIELD_SARO = '204a432baff695d81206f712e1b42e10fc92da1aa343b5880ffa1e6c8a9836cc'
ROADS = 'Caliche_TerrainRoads'
PRE_FIELD_ROADS = 'cb5cc7f4ddc10be65f182e647381fe70ecfe667a9a2d7a2160b1d360dd1df493'
TOWN = 'Caliche_Town'
PRE_FIELD_TOWN = '7eb3c7eaa84c0a5eadb09461d8c97fc937e3fb0e125251df1172d75d31a6d485'
PRE_ARROYO = '9513a8fa4e54ac8e4b777d613a14ba88ded0e19468a4f0c76f0221e7c71c0e05'
PRE_APRON = '9691c3fa771c88483a1ced1287b840e189956f6874884f4dae619165aa0a53f7'
FIELD_POINTS = {
    'S47Anchor.land.lure.arroyo_bend': (OUTPOSTS, 'OpenLand'),
    'S47Anchor.saro.lure.array_apron': (OBSERVATORY, 'array'),
    'S47Anchor.town.lure.caliche_edge': (TOWN, 'roadside'),
    'S47Anchor.town.stage.caliche_pole': (TOWN, 'roadside'),
    'S47Anchor.road.lure.culvert_east': (ROADS, 'roadside'),
    'S47Anchor.road.lure.mile_post_7': (ROADS, 'roadside'),
    'S47Anchor.road.lure.substation_fence': (ROADS, 'roadside'),
    'S47Anchor.farm.stage.barn_yard': (OUTPOSTS, 'Farm'),
    'S47Anchor.land.stage.east_ridge': (OUTPOSTS, 'OpenLand'),
    'S47Anchor.farm.lure.windmill_pad': (OUTPOSTS, 'Farm'),
    'S47Anchor.saro.lure.gate_west': (OBSERVATORY, 'fence'),
    'S47Anchor.saro.stage.saro_north': (OBSERVATORY, 'fence'),
}


def check_anchor(actor, level, expected, seen):
    tags = list(map(str, actor.tags))
    anchor_tags = [s for s in tags if s.casefold().startswith('s47anchor.')]
    if not anchor_tags:
        return
    # Group, LookAt and Radius are metadata. A group can span many actors,
    # but a single actor may not carry two groups or two primary keys.
    primary = [s for s in anchor_tags if s.split('.')[1].casefold() not in ('group', 'lookat', 'radius')]
    groups = [s for s in anchor_tags if s.casefold().startswith('s47anchor.group.')]
    require(len(primary) == len(groups) == 1 and groups[0].split('.')[2].strip(),
            'invalid anchor tags ' + str(tags))
    tag = primary[0]
    key = tag.casefold()
    parts = key.split('.')
    owners = {'farm': OUTPOSTS, 'land': OUTPOSTS, 'saro': OBSERVATORY,
              'town': 'Caliche_Town', 'road': 'Caliche_TerrainRoads'}
    require(len(parts) == 4 and owners.get(parts[1]) == level and parts[2] in ('lure', 'seat', 'stage')
            and parts[3] and not any(c.isspace() for c in tag) and key not in seen
            and isinstance(actor, unreal.TargetPoint), 'invalid anchor or duplicate ' + tag)
    seen.add(key)
    if key not in expected:
        return
    exact = expected[key]
    owner, group = FIELD_POINTS[exact]
    c = actor.root_component
    require(level == owner and sorted(tags) == sorted([exact, 'S47Anchor.Group.' + group])
            and not actor.get_attach_parent_actor() and not actor.get_editor_property('is_editor_only_actor')
            and actor.get_editor_property('hidden') and not actor.is_hidden_ed()
            and c and c.get_owner() == actor and c.get_class().get_name() == 'SceneComponent'
            and not c.get_editor_property('is_editor_only') and not list(c.get_editor_property('component_tags'))
            and not actor.get_components_by_class(unreal.StaticMeshComponent), 'invalid field point ' + tag)
    for t in (actor.get_actor_transform(), c.get_world_transform()):
        require(all(math.isfinite(getattr(v, f)) for v in (t.translation, t.scale3d, t.rotation) for f in 'xyz')
                and math.isfinite(t.rotation.w) and min(t.scale3d.x, t.scale3d.y, t.scale3d.z) > 0,
                'invalid field transform ' + tag)


def assemble(mode):
    files, levels = unreal.EditorLoadingAndSavingUtils, unreal.EditorLevelUtils
    require(not files.get_dirty_map_packages(), 'dirty maps before preview')
    for name in LAYERS:
        require((MAPS / (name + '.umap')).is_file() and unreal.EditorAssetLibrary.does_asset_exist(ROOT + name),
                'missing map ' + name)
    if mode == 'verify':
        world = files.load_map(ROOT + MAIN)
        require(world and world.get_path_name() == ROOT + MAIN + '.' + MAIN, 'persistent map load')
        persistent = next(l for l in levels.get_levels(world) if l.get_outer() == world)
        streams = {name: unreal.GameplayStatics.get_streaming_level(world, ROOT + name) for name in LAYERS}
        for name, visible in LAYERS.items():
            cls = unreal.LevelStreamingAlwaysLoaded if visible is None else unreal.LevelStreamingDynamic
            require(streams[name] and streams[name].get_class() == cls.static_class(), 'stream class ' + name)
    else:
        world = files.new_blank_map(False)
        require(world and world.get_name() == 'Untitled' and not world.get_path_name().startswith('/Game/'),
                'expected a disposable editor world')
        persistent, = levels.get_levels(world)
        require(persistent.get_outer() == world, 'persistent owner')
        streams = {}
        for name, visible in LAYERS.items():
            cls = unreal.LevelStreamingAlwaysLoaded if visible is None else unreal.LevelStreamingDynamic
            stream = levels.add_level_to_world(world, ROOT + name, cls)
            require(stream and stream.get_class() == cls.static_class(), 'stream class ' + name)
            if visible is not None:
                stream.set_editor_property('initially_loaded', True)
                stream.set_editor_property('initially_visible', visible)
            streams[name] = stream
    # Check every reference again after the last refresh, including its owning outer and source package.
    owners = {persistent.get_path_name(): 'Persistent'}
    for name, stream in streams.items():
        package = ROOT + name
        require(stream.get_outer() == world and unreal.GameplayStatics.get_streaming_level(world, package) == stream,
                'stream ownership or lookup ' + package)
        require(identity(stream) and stream.is_level_loaded() and stream.is_level_visible(), 'editor load ' + package)
        level = stream.get_loaded_level()
        ref = stream.get_editor_property('world_asset')
        require(level and ref and level.get_outer() == ref and ref.get_path_name() == package + '.' + name,
                'world asset reference ' + package)
        require(level.get_path_name() not in owners, 'shared level ' + package)
        owners[level.get_path_name()] = name
        if LAYERS[name] is not None:
            require(stream.get_editor_property('initially_loaded')
                    and stream.get_editor_property('initially_visible') == LAYERS[name], 'startup flags ' + package)
        unreal.log(f'S47 preview {package} {stream.get_class().get_name()} editor_visible=true '
                   f'game_visible={LAYERS[name] is not False} identity=true owner={world.get_path_name()}')
    paths = [level.get_path_name() for level in levels.get_levels(world)]
    require(len(paths) == 6 and set(paths) == owners.keys(), 'extra, missing or duplicate levels')

    expected_wing = {shell.wing.PREFIX + f'EastWingProp_{i:02d}_SM_EW_{kind}':
                     f'/Game/EastWing/Props/Extras/SM_EW_{kind}.SM_EW_{kind}' for i, kind in shell.wing.EXPECTED.items()}
    expected_wing.update({tag: f'/Game/EastWing/Props/{props.group(i)}/SM_EW_{props.EXPECTED[i]}.SM_EW_{props.EXPECTED[i]}'
                          for tag, i in props.KEYS.items()})
    expected_wing.update({shell.PREFIX + k: f'/Game/EastWing/Shell/SM_EW_{k}.SM_EW_{k}' for k in shell.SLOTS})
    channels = [unreal.CollisionChannel.ECC_VISIBILITY, shell.baker._use_channel(), unreal.CollisionChannel.ECC_PAWN,
                unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionChannel.ECC_WORLD_STATIC, unreal.CollisionChannel.ECC_WORLD_DYNAMIC]
    restroom = toilet.manifest()
    # Only the byte-identical last pre-Dale map can omit all 72 placements.
    saro = hashlib.sha256((MAPS / 'SARO_Observatory.umap').read_bytes()).hexdigest()
    import append_saro_arrival as arrival
    arrival_keys = set() if saro in (PRE_DALE, PRE_CONTROL, arrival.ORIGINAL) else arrival.KEYS
    legacy = saro == PRE_DALE
    control = {}
    if saro not in (PRE_DALE, PRE_CONTROL):
        from append_saro_dale import CONTROL_MODELS
        require(set(CONTROL_MODELS) == CONTROL_NAMES, 'unexpected control manifest')
        control = {CONTROL + name: model+'.'+model.split('/')[-1] for name, (model, _, _) in CONTROL_MODELS.items()}
    control_present = 0
    dale, present, saro_guids = {} if legacy else office_paths(), 0, set()
    old_saro = (PRE_DALE, PRE_CONTROL, arrival.ORIGINAL, PRE_FIELD_SARO, PRE_APRON, PRE_DESK)
    entry = {} if saro in (*old_saro, PRE_ENTRY) else ENTRY_MODELS
    station, work, detail = additions(saro, old_saro)
    lived = lived_models(saro, detail)
    station_present = 0
    if station:
        from append_saro_dale import dependencies
        hard, soft = dependencies()
        extra_channels = [getattr(unreal.CollisionChannel, n) for n in dir(unreal.CollisionChannel) if n.isupper()]
        extra_channels = [ch for ch in extra_channels if 0 <= getattr(ch, 'value', -1) < 64]
        require(not any('/developers/' in dep.lower() for dep in hard | soft), 'developer dependency')
        # Hidden game trace channels are checked by the native full-mask comparison below.
        missing = sorted(({*range(8), 14}) - {ch.value for ch in extra_channels})
        require(not missing and all(ch in extra_channels for ch in channels),
                'incomplete SARO collision channels ' + str(missing))
    desk, desk_present = {} if saro in old_saro else office_paths(desk=True), 0
    town_sha = hashlib.sha256((MAPS / 'Caliche_Town.umap').read_bytes()).hexdigest()
    mesa = set() if town_sha == PRE_MESA else MESA_KEYS
    box_prefix = 'S47TownPart.convent.box.'
    boxes = {}
    if town_sha not in (PRE_MESA, 'f1927d623f64f04bbd32541759dd8d0c876deab8bfcc2f675f3b647ccf9b2e53'):
        import append_town_church as mission
        plan = json.loads((CONTENT.parent / 'Config/Props/church_convent.json').read_bytes())
        boxes = {box_prefix + b['id']: b for b in plan['boxes'] if not b.get('land')}
        require(len(boxes) == 33 and len(plan['boxes']) == 36, 'unexpected mission church plan')
    import append_town_school as school
    yard = set(school.KEYS) if boxes and town_sha != school.ORIGINAL else set()
    church_present = 0
    mesa_present, town_guids = 0, set()
    outposts = hashlib.sha256((MAPS / 'Caliche_Outposts.umap').read_bytes()).hexdigest()
    roads = hashlib.sha256((MAPS / 'Caliche_TerrainRoads.umap').read_bytes()).hexdigest()
    previous = {TOWN: town_sha in (PRE_MESA, 'f1927d623f64f04bbd32541759dd8d0c876deab8bfcc2f675f3b647ccf9b2e53',
                                      school.ORIGINAL, PRE_FIELD_TOWN),
                ROADS: roads == PRE_FIELD_ROADS, OUTPOSTS: outposts == PRE_FIELD_OUTPOSTS,
                OBSERVATORY: saro in (PRE_DALE, PRE_CONTROL, arrival.ORIGINAL, PRE_FIELD_SARO)}
    # Keep the two preceding migration checkpoints readable as well as editor saves.
    pending = set()
    if outposts == PRE_ARROYO:
        pending.add('S47Anchor.land.lure.arroyo_bend')
    if saro == PRE_APRON:
        pending.add('S47Anchor.saro.lure.array_apron')
    expected_points = {k.casefold(): k for k, (owner, _) in FIELD_POINTS.items()
                       if not previous[owner] and k not in pending}
    added = Counter(FIELD_POINTS[k][0] for k in expected_points.values())
    new_names = {k.casefold(): k for k in (*STATION_MODELS, *WORK_MODELS, *DETAIL_MODELS, LIVED)}
    anchors = set()
    counts, markers, keys = Counter(), Counter(), set()
    for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        level = actor.get_level()
        name = owners[level.get_path_name()]
        require(actor.get_outer() == level, 'unexpected actor owner ' + actor.get_path_name())
        require(actor.get_class().get_name() not in ('S47Web', 'S47Story'), 'GameMode owns Web and Story')
        require(name != 'Persistent', 'unexpected persistent actor ' + actor.get_path_name())
        if name == 'SARO_Observatory':
            guid = actor.get_editor_property('actor_guid').to_string()
            require(guid not in saro_guids, 'duplicate SARO GUID ' + guid)
            saro_guids.add(guid)
        if name == 'Caliche_Town':
            guid = actor.get_editor_property('actor_guid').to_string()
            require(guid not in town_guids, 'duplicate Town GUID ' + guid)
            town_guids.add(guid)
        if detail and LIVED not in map(str, actor.tags):
            require(not any(c.static_mesh and c.static_mesh.get_path_name() == LIVED_MODEL
                            for c in actor.get_components_by_class(unreal.StaticMeshComponent)),
                    'unbound SARO shell ' + actor.get_path_name())
        check_anchor(actor, name, expected_points, anchors)
        counts[name] += 1
        role = None
        for tag in map(str, actor.tags):
            if tag.casefold() in new_names:
                require(tag == new_names[tag.casefold()], 'SARO placement spelling ' + tag)
            if tag.startswith('S47Baked.'):
                require(tag == 'S47Baked.' + name and isinstance(actor, unreal.TargetPoint), 'wrong sentinel ' + tag)
                markers[name] += 1
            for prefix, owner in (('S47SaroPart.', 'SARO_Observatory'), ('S47SaroDecal.', 'SARO_Observatory'), ('S47Anchor.saro.', 'SARO_Observatory'),
                                  ('S47Anchor.town.', 'Caliche_Town'), ('S47TownPart.', 'Caliche_Town'),
                                  ('S47TownDecal.', 'Caliche_Town'), ('S47TownLight_', 'Caliche_Town')):
                if tag.startswith(prefix):
                    require(role is None, f'multiple roles {role} and {tag} on {actor.get_path_name()}')
                    role = tag
                    require(name == owner and tag.casefold() not in keys, 'wrong owner or duplicate ' + tag)
                    if prefix in ('S47SaroPart.', 'S47TownPart.'):
                        if tag.startswith(ENTRY):
                            check_entry(actor, tag, channels)
                        elif tag.startswith(DALE):
                            present += int(check_optional_saro(actor, tag, dale, channels, trace=True))
                        elif tag.startswith((STATION, DETAIL)) or tag in WORK_MODELS:
                            require(station, 'new part on a pre-station map')
                            models = station if tag.startswith(STATION) else detail if tag.startswith(DETAIL) else work
                            if check_new_part(actor, tag, models, extra_channels, hard, soft) and tag.startswith(STATION):
                                station_present += 1
                        elif tag == LIVED:
                            require(lived and check_new_part(actor, tag, lived, extra_channels, hard, soft),
                                    'unexpected SARO shell')
                        elif tag.startswith(DESK):
                            desk_present += int(check_optional_saro(actor, tag, desk, channels, trace=True))
                        elif tag.startswith(CONTROL):
                            control_present += int(check_optional_saro(actor, tag, control, channels, trace=False))
                        elif tag.startswith(MESA):
                            mesa_present += int(check_mesa(actor, tag, channels))
                        elif tag.startswith(school.PREFIX):
                            require(tag in yard, 'unexpected school part ' + tag)
                            school.check_plan(actor, tag)
                        elif tag.startswith(box_prefix):
                            require(tag in boxes and isinstance(actor, unreal.S47ConventPart), 'invalid church box ' + tag)
                            enabled = actor.uses_mission_church()
                            mission.check_box(actor, tag, not enabled)
                            church_present += int(enabled)
                            # Fixed by the walk plan. Color, material, and shadow remain editable.
                            x, y, z = boxes[tag]['at']
                            w, h, d = boxes[tag]['size']
                            xyz = [802100 + 100*x, 209550 + 100*z, 631.5627861022949 + 100*y]
                            frames = [('actor', actor.get_actor_transform())]
                            if enabled:
                                frames.append(('mesh', actor.static_mesh_component.get_world_transform()))
                            for role, t in frames:
                                error = f'{tag} {role} outside church Access plan'
                                require(math.hypot(t.translation.x-xyz[0], t.translation.y-xyz[1]) <= 1.
                                        and abs(t.translation.z-xyz[2]) <= 1., f'{error}: {t.translation} expected {xyz}')
                                require(abs(abs(t.rotation.w)-1.) <= .00001
                                        and all(abs(getattr(t.rotation, f)) <= .00001 for f in 'xyz'),
                                        f'{error}: {t.rotation} expected identity')
                                require(all(abs(getattr(t.scale3d, f)-v) <= .001 for f,v in zip('xyz', (w, d, h))),
                                        f'{error}: scale {t.scale3d} expected {(w, d, h)}')
                        elif tag.startswith('S47TownPart.convent.'):
                            require(isinstance(actor, unreal.S47ConventPart), 'invalid convent actor ' + tag)
                            pieces = actor.get_components_by_class(unreal.StaticMeshComponent)
                            if actor.uses_mission_church():
                                c = actor.static_mesh_component
                                require(len(pieces) == 1 and c and c == pieces[0] and c.static_mesh
                                        and c.get_attach_parent() == actor.root_component,
                                        'invalid convent model ' + tag)
                            else:
                                require(not pieces, 'mission church active with white church ' + tag)
                        else:
                            require(isinstance(actor, unreal.StaticMeshActor) and actor.static_mesh_component.static_mesh,
                                    'invalid mesh actor ' + tag)
                    if tag.casefold().startswith(toilet.PREFIX.casefold()):
                        toilet.check(actor, tag, restroom)
                    if tag.casefold().startswith(shell.wing.PREFIX.casefold()):
                        check_wing(actor, tag, expected_wing, channels)
                    if prefix == 'S47TownLight_':
                        lamp = actor.root_component
                        require(isinstance(lamp, unreal.LocalLightComponent) and
                                [str(t) for t in lamp.component_tags if str(t).startswith(prefix)] == [tag],
                                'invalid town light ' + tag)
                    if prefix in ('S47TownDecal.', 'S47SaroDecal.'):
                        require(isinstance(actor.root_component, unreal.DecalComponent), 'invalid decal ' + tag)
                    if tag.casefold().startswith(arrival.PREFIX.casefold()):
                        require(tag in arrival_keys, 'unexpected arrival role ' + tag)
                        arrival.check(actor, tag)
                    keys.add(tag.casefold())
    require(anchors.intersection(k.casefold() for k in FIELD_POINTS) == expected_points.keys()
            and len(anchors) == 70 + len(expected_points), 'missing or unexpected field anchors')
    require(counts[ROADS] == 504 + added[ROADS], 'TerrainRoads actor count')
    require(counts[OUTPOSTS] == 586 + added[OUTPOSTS], 'Outposts actor count')
    require(all(counts[name] > 0 for name in LAYERS), 'empty layer')
    require(markers == Counter({k: 1 for k in LAYERS if k != 'CalicheWorld_Art'}), f'sentinels {markers}')
    fixed = {'s47saropart.' + key for key in (
        'sarocontrolroomfinishes', 'sarocorridorfinishes', 'saro:v2:controlshell',
        'saro:v2:exteriorarch', 'saro:v2:corridordetail', 'saro:v2:heroconsoles')}
    require(fixed <= keys, 'missing SARO shell or finishes')
    required_lab = {(lab.PREFIX + 'SM_PhotoLab_' + part).casefold() for part in lab.PARTS}
    require(required_lab <= keys, 'missing fixed photolab details')
    require({k.casefold() for k in restroom} <= keys, 'missing restroom meshes')
    require({k for k in keys if k.startswith(DALE.casefold())} == {k.casefold() for k in dale}, 'Dale key set')
    require({k for k in keys if k.startswith(DESK.casefold())} == {k.casefold() for k in desk}, 'Desk key set')
    check_groups(keys, station, work, detail)
    check_lived_keys(keys, saro_guids, lived)
    unreal.log(f'S47 StationProps: {len(station)} placements, {station_present} present, {len(station)-station_present} without local model')
    unreal.log(f'S47 Desk: {len(desk)} placements, {desk_present} present, {len(desk)-desk_present} without local model')
    unreal.log(f'S47 Dale: {len(dale)} placements, {present} present, {len(dale)-present} placements without local model')
    require({k for k in keys if k.startswith(box_prefix.casefold())} == {k.casefold() for k in boxes}
            and church_present in (0, len(boxes)), 'missing or mixed church boxes')
    unreal.log(f'S47 Church: {len(boxes)} fixed placements, {church_present} present')
    require({k for k in keys if k.startswith(school.PREFIX.casefold())} == {k.casefold() for k in yard},
            'wrong schoolyard keys')
    unreal.log(f'S47 School: {len(yard)} fixed yard parts')
    require(counts[TOWN] == 1028 + added[TOWN] + len(mesa) + len(boxes) + len(yard)
            and {k for k in keys if k.startswith(MESA.casefold())} == {k.casefold() for k in mesa}, 'Town count or Mesa keys')
    unreal.log(f'S47 Mesa: {len(mesa)} placements, {mesa_present} present, {len(mesa)-mesa_present} without local model')
    require(control_present == len(control) and {k for k in keys if k.startswith(CONTROL.casefold())} == {k.casefold() for k in control}, 'Control key set')
    unreal.log(f'S47 Control: {len(control)} placements, {control_present} present')
    require({k for k in keys if k.startswith(arrival.PREFIX.casefold())} == {k.casefold() for k in arrival_keys},
            'arrival key set')
    require({k for k in keys if k.startswith(ENTRY.casefold())} == {k.casefold() for k in entry}, 'entry key set')
    require(counts['SARO_Observatory'] - len(lived) - len(work) - len(detail) - len(station) - len(entry) - len(dale) - len(desk) - len(control) - len(arrival_keys) == 487 + added[OBSERVATORY] and {k.casefold() for k in expected_wing} <= keys, 'SARO count or EastWing keys')
    for prefix, expected in [('s47saropart.', 177 + len(lived) + len(work) + len(detail) + len(station) + len(entry) + len(dale) + len(desk) + len(control)), (toilet.PREFIX.casefold(), 6), (lab.PREFIX.casefold(), 10), ('s47saropart.records.', 96 + len(work)), ('s47saropart.eastwing.', 59),
                             ('s47saropart.eastwing.eastwingprop_', 54), (shell.PREFIX.casefold(), 5),
                             ('s47sarodecal.', 289 + len(arrival_keys)), ('s47townpart.', 729 + len(mesa) + len(boxes) + len(yard)), ('s47townpart.convent.', 105 + len(boxes)),
                             ('s47towndecal.', 148), ('s47townlight_', 138), ('s47anchor.saro.', 20 + added[OBSERVATORY]), ('s47anchor.town.', 12 + added[TOWN])]:
        require(sum(k.startswith(prefix) for k in keys) == expected, 'reference count ' + prefix)
    unreal.log(f'S47 preview actors {dict(counts)} markers {dict(markers)}')

    return world


MAIN = 'CalicheCounty_Main'


def run(mode='preview'):
    require(mode in ('preview', 'create', 'verify'), 'unknown mode')
    require(re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', unreal.SystemLibrary.get_command_line()),
            'launch in a separate PythonScript process')
    require(Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())).resolve() == CONTENT,
            'unexpected project')
    target = MAPS / (MAIN + '.umap')

    def vacant():
        return not os.path.lexists(target) and not unreal.EditorAssetLibrary.does_asset_exist(ROOT + MAIN)

    if mode == 'create':
        require(vacant(), 'refusing to replace an existing main world')
    before = fingerprints()
    try:
        world = assemble(mode)
        require(fingerprints() == before, 'a map changed during setup')
        if mode == 'create':
            require(vacant(), 'a main world was created during setup')
            require(unreal.EditorLoadingAndSavingUtils.save_map(world, ROOT + MAIN), 'could not save main world')
            require(target.is_file(), 'main world file missing')
    finally:
        after = fingerprints()
        if mode == 'create':
            after.pop(target.name, None)
        require(after == before, 'map files changed')
    unreal.log(f'S47 main {mode} PASS 5 identity layers and no changes to sublevels')


if __name__ == '__main__':
    run()
