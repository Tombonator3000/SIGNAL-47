"""Add reviewed parts to Caliche_Town. Keep separate dry-run and append reports.
For the store and homes, provide the previous append report, the same diner
diagnostic, Config/Props/town.json and Content/CalicheHomes/assembly.json.
For access, add --access-assembly Content/CalicheAccess/assembly.json and use the homes append report.
For the full street, add --frontkit-log and --decal-log from unbound audits.
For lamps, pass the earlier audits plus --light-log, followed by the street report and its verified map backup.
Run verify in a fresh UE Python commandlet with the append report and original backup.
"""
from collections import Counter
import argparse
import hashlib
import json
import math
import re
from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bake_sublevel as baker

MAP = '/Game/Signal47/Maps/Caliche_Town'
SENTINEL = 'S47Baked.Caliche_Town'
# Bound to the reviewed 12 December exports, never another inventory or plan.
BASE = '19c23b1fa4d6649905237fded5e70fc6b6106cdf7423acf3abecd42e9c42fd48'
INVENTORY = 'a887c8701058876a0864f1756569450d0bc8bf85f0328f8047469a00eef948e5'


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sources(args):
    require(digest(args.baseline) == BASE and digest(args.inventory) == INVENTORY, 'Wrong source exports')
    base = json.loads(args.baseline.read_bytes())
    parts = {m['DynamicRoleTag']: m for m in base['StaticMeshes']}
    anchors = {a['Tags'][0]: sorted(a['Tags']) for a in base['Anchors']}
    require(len(parts) == 71 and len(anchors) == 12, 'Invalid baseline')
    inventory = json.loads(args.inventory.read_bytes())['StaticMeshes']
    sites = {}
    for site in ('school', 'grange'):
        entry, = [m for m in inventory if m['ComponentName'] == f'S47Site_{site}_Model']
        key = f'S47TownPart.{site}.Model'
        sites[key] = dict(entry, DynamicRoleTag=key)
    if args.diner_log:
        sites.update(diner_parts(args.diner_log, inventory))
    if args.store_config:
        require(args.diner_log is not None and args.previous_report is not None, 'Require reviewed Town migration')
        parts.update(sites)
        sites = store_parts(args.store_config, inventory)
    if args.homes_assembly:
        require(args.store_config, 'Expected the original store plan')
        sites.update(home_parts(args.homes_assembly, inventory))
    if getattr(args, 'access_assembly', None):
        require(args.homes_assembly, 'Expected the complete homes and store migration')
        parts.update(sites)
        sites = access_parts(args.access_assembly, inventory)
    if getattr(args, 'frontkit_log', None):
        require(args.homes_assembly and args.access_assembly, 'Expected access and front walk together')
        walk = frontkit_parts(args.frontkit_log, inventory)
        require(not (set(walk) & (parts.keys() | sites.keys())), 'Duplicate walk key')
        sites.update(walk)
    if getattr(args, 'decal_log', None):
        require(args.frontkit_log, 'Expected a verified front walk plan')
        sites.update(town_decals(args.decal_log, json.loads(args.inventory.read_bytes())['Decals']))
    if getattr(args, 'light_log', None):
        require(args.decal_log and args.frontkit_log, 'Require the full street')
        parts.update(sites)
        sites = read_lights(args.light_log)
    return parts, anchors, sites


def access_parts(assembly, inventory):
    require(digest(assembly) == '3d8ae87d7779f45b85b0944e201c6333f13fefe42fec1f67cae1ed654d3435df',
            'Unexpected Caliche Access assembly')
    plan = json.loads(assembly.read_bytes())
    # Ground-seated heights (UE cm) for this inventory only. Runtime checks the live terrain again.
    seats = {'H05': 660.754528, 'H06': 930.837879, 'H07': 1057.031336}
    families = {'Laundry', 'Souvenir', 'H01', 'H02', 'H03', 'H04', *seats}
    require({b['id'] for b in plan['buildings'] if b.get('ground_seat')} == set(seats), 'Changed seating')
    result = {}
    for name, part in plan['parts'].items():
        if part['role'] != 'static' or part['family'] not in families:
            continue
        x, up, z = part['root']
        target = [x * 100, z * 100, seats.get(part['family'], up * 100)]
        entry, = [m for m in inventory if m['SourceOwner'] == 'S47Web_0:S47CalicheHomes'
                  and m['StaticMesh'] == part['asset']
                  and math.dist([m['Location'][k] for k in 'xyz'], target) < .001]
        glass = name.endswith('_Glass')
        require(entry['bVisible'] and entry['ReceivesDecals'] and entry['CastShadow'] == (not glass)
                and not entry['IsHISM'] and not entry['bTransientMesh']
                and all(abs(v) < .00001 for v in entry['Rotation'].values())
                and all(abs(v-1) < .00001 for v in entry['Scale3D'].values()), f'Pose or flags {name}')
        require(entry['CollisionEnabled'] == ('NoCollision' if glass else 'QueryOnly')
                and entry['VisibilityResponse'] == ('Ignore' if glass else 'Block'), f'Collision {name}')
        slots = {s['SlotIndex']: s['MaterialPath'] for s in entry['MaterialOverrides']}
        require(set(slots) == set(range(len(part['materials']))), f'Material slots {name}')
        for label, path in part.get('material_overrides', {}).items():
            require(slots[part['materials'].index(label)] == path, f'Colour variant {name} {label}')
        if name == 'SM_Access_Laundry_Fixtures':
            require(slots[10] == '/Game/TownBuildings/Materials/M_Town_WarmGlow.M_Town_WarmGlow',
                    'Wrong exterior daylight base')
        key = 'S47TownPart.access.' + name
        result[key] = dict(entry, ComponentName=name, DynamicRoleTag=key)
    require(len(result) == len({m['ComponentName'] for m in result.values()}) == 23, 'Wrong access group')
    return result


def read_lights(log):
    lines = log.read_text(errors='replace').splitlines()
    require(sum('S47_TOWN_LIGHT_PASS unique=138 mode=1' in l for l in lines) == 1
         and not any('S47_TOWN_LIGHT_FAIL' in l or 'S47_TOWN_LIGHT_INVALID' in l for l in lines)
         and any('Log file closed' in l for l in lines), 'Require one complete mode 1 light audit')
    lights = {}
    seen = set()
    for line in lines:
        if 'S47_TOWN_LIGHT {' not in line:
            continue
        row = json.loads(line.split('S47_TOWN_LIGHT ', 1)[1])
        key = row['key']
        require(key == f"S47TownLight_{row['building']}_{row['id']}" and key.casefold() not in seen, f'Bad key {key}')
        seen.add(key.casefold())
        require(row['scale'] == [1, 1, 1] and row['planLumens'] >= 0 and row['attenuationCm'] > 0, f'Bad lamp {key}')
        require(all(len(row[k]) == 3 and all(math.isfinite(v) for v in row[k])
                 for k in ('xyzCm', 'pyrDeg', 'linearRGB')), f'Bad vectors {key}')
        for value in properties(row).values():
            require(math.isfinite(value), f'Non-finite value {key}')
        lights[key] = row
    require(Counter(v['building'] for v in lights.values()) == dict(cinema=48, radio=35, feed=25, sheriff=30),
         'Changed contract count')
    require(Counter(v['componentClass'] for v in lights.values()) ==
         dict(PointLightComponent=78, SpotLightComponent=31, RectLightComponent=29), 'Changed shape counts')
    return lights


def properties(v):
    values = dict(intensity=v['planLumens'], attenuation_radius=v['attenuationCm'],
                  volumetric_scattering_intensity=v['volumetric'], max_draw_distance=v['maxDrawCm'],
                  max_distance_fade_range=v['fadeCm'])
    if v['componentClass'] == 'RectLightComponent':
        values.update(source_width=v['rectCm'][0], source_height=v['rectCm'][1],
                      barn_door_angle=v['barnDeg'], barn_door_length=v['barnCm'])
    else:
        values.update(source_radius=v['radiusCm'], soft_source_radius=v['softRadiusCm'], source_length=v['lengthCm'])
        if v['componentClass'] == 'SpotLightComponent':
            values.update(outer_cone_angle=v['coneDeg'][1], inner_cone_angle=v['coneDeg'][0])
    return values


def actor_class(v):
    return dict(PointLightComponent=unreal.PointLight, SpotLightComponent=unreal.SpotLight,
                RectLightComponent=unreal.RectLight)[v['componentClass']]


def add_light(editor, key, row):
    pitch, yaw, roll = row['pyrDeg']
    a = editor.spawn_actor_from_class(actor_class(row), unreal.Vector(*row['xyzCm']),
                                      unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll))
    a.set_actor_hidden_in_game(True)
    comp = a.get_component_by_class(unreal.LightComponent)
    comp.set_mobility(unreal.ComponentMobility.MOVABLE)
    comp.set_editor_property('intensity_units', unreal.LightUnits.LUMENS)
    for name, value in properties(row).items():
        comp.set_editor_property(name, float(value))
    comp.set_light_color(unreal.LinearColor(*row['linearRGB'], 1.0))
    comp.set_cast_shadows(row['shadowEligible'])
    comp.set_editor_property('component_tags', [unreal.Name(key)])
    a.set_editor_property('tags', [unreal.Name(key)])
    a.set_actor_label(key)
    a.set_folder_path(f"Baked/Town/{row['building']}/Lights")


def inspect_light(a, key, row, state):
    require(isinstance(a, actor_class(row)) and state['folder'] == f"Baked/Town/{row['building']}/Lights"
         and state['label'] == key and a.get_editor_property('hidden'), f'Actor {key}')
    c = a.get_component_by_class(unreal.LightComponent)
    get = c.get_editor_property
    require(c.get_class().get_name() == row['componentClass'] and c == a.root_component
         and list(map(str, get('component_tags'))) == [key]
         and get('intensity_units') == unreal.LightUnits.LUMENS
         and get('mobility') == unreal.ComponentMobility.MOVABLE
         and get('cast_shadows') == row['shadowEligible']
         and get('visible') and not get('hidden_in_game') and get('affects_world'), f'Component {key}')
    p = state['pose']
    require(math.dist(p[:3], row['xyzCm']) < .001 and p[6:] == row['scale'], f'Transform {key}')
    pitch, yaw, roll = row['pyrDeg']
    if abs(abs(pitch) - 90) < .0001:
        sign = 1 if pitch < 0 else -1
        require(abs(p[3] - pitch) < .001 and abs(math.remainder(p[4]-yaw + sign*(p[5]-roll), 360.)) < .001,
             f'Pole rotation {key}')
        p[3:6] = [round(pitch, 4), round((yaw + sign*roll) % 360, 4), 0.]
    else:
        require(all(abs(math.remainder(v-w, 360.)) < .001 for v,w in zip(p[3:6], row['pyrDeg'])), f'Rotation {key}')
    state['values'] = {k: get(k) for k in properties(row)}
    for k, expected in properties(row).items():
        require(math.isclose(state['values'][k], expected, abs_tol=.0001, rel_tol=.000001), f'{key} {k}')
    rgb = c.get_light_color()
    state['rgb'] = [rgb.r, rgb.g, rgb.b]
    require(math.dist(state['rgb'], row['linearRGB']) < .0001, f'Light color {key}')


def same_down_angle(rot, actual):
    # At pitch -90, yaw and roll are not unique. Their sum is.
    return (abs(actual[0] + 90.) < .001 and abs(rot['pitch'] + 90.) < .001
            and abs(math.remainder(actual[1] + actual[2] - rot['yaw'] - rot['roll'], 360.)) < .001)


def town_decals(log, inventory, bound=False):
    records = {}
    for line in log.read_text(errors='replace').splitlines():
        if 'S47 TownDecal key=' not in line:
            continue
        fields = dict(token.split('=', 1) for token in line.split('S47 TownDecal ', 1)[1].split())
        key = fields['key']
        require(key not in records and fields['bound'] == str(int(bound)), f'Duplicate or wrong binding {key}')
        records[key] = fields
    result = {}
    for dc in inventory:
        name = dc['ComponentName']
        m = re.fullmatch(r'TownRemodel(Footing|Front)_(cinema|radio|feed|sheriff)_[0-9]{3}', name)
        if not m:
            continue
        key = 'S47TownDecal.' + name
        fields = records.pop(key)
        material = dc['DecalMaterial']
        require(material == fields['material'] and material.rsplit('.', 1)[-1] in ('M_Farm_GroundBand', 'M_Farm_WornField')
                and dc['SourceOwner'] == 'S47Web_0:S47TownRemodel' and dc['bVisible']
                and all(v == 1 for v in dc['Scale3D'].values()), f'Decal source {key}')
        sort = 2 if material.endswith('.M_Farm_GroundBand') else 1
        require(int(fields['sort']) == sort and float(fields['fade']) == 0 and fields['mid'] == '1' and fields['ready'] == '1',
                f'Decal tint or ordering {key}')
        for src, dst in [('xyz', 'Location'), ('size', 'DecalSize')]:
            require(math.dist([dc[dst][c] for c in 'xyz'], list(map(float, fields[src].split(',')))) < .001,
                    f'Changed {dst} {key}')
        require(same_down_angle(dc['Rotation'], list(map(float, fields['rot'].split(',')))), f'Angle {key}')
        result[key] = dict(dc, Sort=sort, Folder=f'Baked/Town/{m[2]}/Decals')
    require(len(result) == 148 and not records, 'Expected exactly 148 reviewed decals')
    return result


def inspect_decal(actor, key, entry, state):
    comp = actor.decal
    size = comp.get_editor_property('decal_size')
    pose_now = state['pose']
    state.update(size=[round(getattr(size, c), 5) for c in 'xyz'],
                 material=comp.get_decal_material().get_path_name(),
                 sort=comp.get_editor_property('sort_order'), fade=comp.get_editor_property('fade_screen_size'))
    require(state['folder'] == entry['Folder'] and state['label'] == entry['ComponentName']
            and state['sort'] == entry['Sort'] and state['fade'] == 0 and state['material'] == entry['DecalMaterial']
            and comp.get_editor_property('visible') and not comp.get_editor_property('hidden_in_game'),
            f'Decal properties {key}')
    for actual, name in ((pose_now[:3], 'Location'), (state['size'], 'DecalSize'), (pose_now[6:], 'Scale3D')):
        require(math.dist(actual, [entry[name][c] for c in 'xyz']) < .001, f'Decal {name} {key}')
    require(same_down_angle(entry['Rotation'], pose_now[3:6]), f'Decal rotation {key}')
    # Compare the effective down-facing rotation across reloads, including ±180 degrees.
    pose_now[3:6] = [-90., round((pose_now[4] + pose_now[5]) % 360., 4) % 360., 0.]


def append_decal(editor, key, entry):
    actor = editor.spawn_actor_from_class(unreal.DecalActor, baker._ue_vec(entry['Location']),
                                          baker._ue_rot(entry['Rotation']))
    comp = actor.decal
    comp.set_decal_material(unreal.load_asset(entry['DecalMaterial']))
    comp.set_editor_property('decal_size', baker._ue_vec(entry['DecalSize']))
    comp.set_editor_property('sort_order', entry['Sort'])
    comp.set_editor_property('fade_screen_size', 0.)
    baker._add_actor_tags(actor, [key])
    actor.set_actor_label(entry['ComponentName'])
    actor.set_folder_path(entry['Folder'])


def frontkit_parts(log, inventory):
    # Component numbers only identify records in the SHA-locked inventory.
    # A new run verifies each pairing by plan key, pose and material before any write.
    records = {}
    for line in log.read_text(errors='replace').splitlines():
        if 'S47 FrontWalk key=' not in line:
            continue
        fields = dict(token.split('=', 1) for token in line.split('S47 FrontWalk ', 1)[1].split())
        key = fields['key']
        require(key not in records and fields['bound'] == '0', f'Duplicate or already bound {key}')
        records[key] = fields
    candidates = [m for m in inventory if m['SourceOwner'] == 'S47Web_0:S47TownRemodel'
                  and m['StaticMesh'] == '/Engine/BasicShapes/Cube.Cube']
    cubes = {m['ComponentName']: m for m in candidates}
    require(len(candidates) == len(cubes) == 163, 'Unexpected remodel cubes')
    result = {}
    # FrontKit emits slab + kerb in descending world Y, then joints. Feed has a single flush strip.
    for building, first, count in [('cinema', 302, 8), ('radio', 389, 6), ('feed', 464, 7), ('sheriff', 527, 7)]:
        kinds = [('Slab', 'Kerb'), ('SlabJoint',) if building == 'feed' else ('SlabJoint', 'KerbJoint')]
        number = first
        for group, names in enumerate(kinds):
            for index in range(count-group):
                for name in names:
                    key = f'S47TownPart.{building}.Front_{name}_{index:02d}'
                    fields = records.pop(key)
                    m = cubes.pop(f'StaticMeshComponent_{number}')
                    number += 1
                    mode = 'NoCollision' if group else 'QueryOnly'
                    require(m['CollisionEnabled'] == mode and m['VisibilityResponse'] == 'Block'
                            and m['bVisible'] and m['CastShadow'] and not m['ReceivesDecals']
                            and not m['bTransientMesh'] and not m['IsHISM'], f'Flags {key}')
                    require(m['MaterialOverrides'] == [{'SlotIndex': 0, 'MaterialPath': fields['material']}],
                            f'Material {key}')
                    for src, dst in [('xyz', 'Location'), ('scale', 'Scale3D')]:
                        require(math.dist([m[dst][c] for c in 'xyz'], list(map(float, fields[src].split(',')))) < .0001,
                                f'Changed {dst} {key}')
                    require(abs(m['Rotation']['roll'] - float(fields['roll'])) < .0001
                            and not m['Rotation']['pitch'] and not m['Rotation']['yaw'], f'Rotation {key}')
                    result[key] = dict(m, DynamicRoleTag=key, ComponentName=key.split('.', 1)[1].replace('.', '_'))
    require(not records and len(result) == 98, 'Unexpected FrontKit scope')
    return result


def home_parts(assembly, inventory):
    require(digest(assembly) == '681e7336ef15729360fa218adafe31cce5151c5b9216a0b4198e04aa949e3e18',
            'Unexpected Caliche Homes assembly')
    plan = json.loads(assembly.read_bytes())
    require(len(plan['parts']) == 12 and len(plan['signs']) == 2, 'Wrong homes plan')
    result = {}
    # H05-H07 reuse the same meshes, and share the same source owner.
    for name, spec in {**plan['parts'], **plan['signs']}.items():
        x, up, z = spec['site_world_three_m']
        target = [x * 100, z * 100, up * 100]
        entry, = [m for m in inventory if m['SourceOwner'] == 'S47Web_0:S47CalicheHomes'
                  and m['StaticMesh'] == spec['asset']
                  and math.dist([m['Location'][k] for k in 'xyz'], target) < .001]
        require(all(abs(v) < .00001 for v in entry['Rotation'].values())
                and all(abs(v-1) < .00001 for v in entry['Scale3D'].values()), f'Pose {name}')
        require(entry['bVisible'] and entry['CastShadow'] and entry['ReceivesDecals']
                and not entry['bTransientMesh'] and not entry['IsHISM']
                and entry['CollisionEnabled'] == 'QueryOnly' and entry['VisibilityResponse'] == 'Block',
                f'Flags {name}')
        if name in plan['signs']:
            slots = {s['SlotIndex']: s['MaterialPath'].split('.')[-1] for s in entry['MaterialOverrides']}
            require(slots == {0: 'MI_W638', 1: 'MI_W641', 2: 'MI_W642'}, f'Sign materials {name}')
        key = 'S47TownPart.homes.' + name
        result[key] = dict(entry, ComponentName=name, DynamicRoleTag=key)
    require(len(result) == 14, 'Duplicate house identity')
    return result


# Reconstruct the four authored props, before the mode-specific Lift mesh and light MIDs.
def store_parts(config, inventory):
    require(digest(config) == '27f32595516bcf5ebdd68e4843444e617ba403fd4e475bfebfb1a4fd3880c6e1', 'Different store plan')
    data = json.loads(config.read_bytes())['props']
    entries = {}
    for ident in ('gasStation', 'gasSignFaces', 'gasCanopyTubes', 'gasInsideTubes'):
        m, = [v for v in inventory if v['ComponentName'].startswith('Prop_' + ident + '_')]
        p, = [v for v in data if v.get('id') == ident]
        require(p['parent'] == 'world.town.group' and not p['trace'] and not p['ground']
                and not p.get('local'), f'Parent or placement policy {ident}')
        x, up, z = p['at']
        require(math.dist([m['Location'][v] for v in 'xyz'], [x*100, z*100, up*100]) < .001,
                f'Location {ident}')
        require(all(abs(r) < .00001 for r in m['Rotation'].values())
                and all(i == 1 for i in m['Scale3D'].values()), f'Rotation or scale {ident}')
        require(m['CollisionEnabled'] == 'QueryOnly' and m['VisibilityResponse'] == 'Block',
                f'Collision {ident}')
        require(m['CastShadow'] and m['ReceivesDecals'] and not m['IsHISM'], f'Flags {ident}')
        model = p['model']
        original = model if model.startswith('/Game/') else f'/Game/Free/Town/gas_station/StaticMeshes/{model}.{model}'
        if ident != 'gasStation':
            require(m['StaticMesh'] == original, f'Unexpected store plan or inventory for {ident}')
        else:
            require(original.endswith('/gas_station_Station.gas_station_Station'),
                    f'Expected the original station mesh for {ident}')
        key = 'S47TownPart.store.' + ident
        entries[key] = dict(m, ComponentName='Store_' + ident, StaticMesh=original, DynamicRoleTag=key, MaterialOverrides=[])
    return entries


# SHA-256 of the reviewed index-to-plan-id pairs in the diagnostic run.
DINER_KEYS = 'f44bc440fd753527b2ea2710816e79714c91c5464b6e99bfe84e7d13b9677df5'


def diner_parts(log, inventory):
    # Pair by the builder's index only after checking shape, placement, size and material.
    meshes = [m for m in inventory if m['ComponentName'].startswith('MesaDinerV2_Dress')]
    lookup = {m['ComponentName']: m for m in meshes}
    require(len(lookup) == len(meshes) == 366, 'Wrong diner inventory')
    result = {}
    pairs = []
    seen = set()
    for line in log.read_text(errors='replace').splitlines():
        if 'LogS47MesaDinerV2: Display: S47_DINER_DRESS ' not in line:
            continue
        fields = dict(x.split('=', 1) for x in line.split('S47_DINER_DRESS ', 1)[1].split())
        key = fields['key']
        require(re.fullmatch(r'S47TownPart[.]diner[.][a-zA-Z0-9_:.+-]+', key) and key.casefold() not in seen,
                f'Invalid or duplicate key {key}')
        seen.add(key.casefold())
        pairs.append((int(fields['index']), key))
        name = f"MesaDinerV2_Dress{int(fields['index']):03d}_0"
        m = lookup.pop(name)
        require(fields['claimed'] == '0' and m['StaticMesh'] == fields['mesh']
                and m['MaterialOverrides'] == [{'SlotIndex': 0, 'MaterialPath': fields['material']}]
                and m['CollisionEnabled'] == 'NoCollision' and m['bVisible'] and not m['IsHISM']
                and not m['bTransientMesh'] and 'Glow' not in fields['material'], f'Not passive {name}')
        for field, vector in [('xyz', 'Location'), ('scale', 'Scale3D')]:
            require(math.dist([m[vector][axis] for axis in 'xyz'], list(map(float, fields[field].split(',')))) < .00001,
                    f'{key} {vector} changed')
        require(all(abs(v) < .001 for v in m['Rotation'].values()), f'Unexpected rotation {key}')
        result[key] = dict(m, DynamicRoleTag=key, ComponentName='Diner_' + key.split('.', 2)[2].replace(':', '_'))
    require(len(result) == 207, f'Expected 207 fixed diner parts, found {len(result)}')
    actual = hashlib.sha256(json.dumps(sorted(pairs)).encode()).hexdigest()
    require(actual == DINER_KEYS, f'Unreviewed diner keys {actual}')
    return result


def pose(actor):
    return [round(getattr(value, field), 5)
            for value, fields in ((actor.get_actor_location(), 'xyz'),
                                  (actor.get_actor_rotation(), ('pitch', 'yaw', 'roll')),
                                  (actor.get_actor_scale3d(), 'xyz'))
            for field in fields]


def inspect_level(editor, parts, anchors, sites):
    use = baker._use_channel()
    channels = [unreal.CollisionChannel.ECC_VISIBILITY, use, unreal.CollisionChannel.ECC_PAWN,
                unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionChannel.ECC_WORLD_STATIC,
                unreal.CollisionChannel.ECC_WORLD_DYNAMIC]
    expected = set(parts) | set(anchors) | {SENTINEL}
    states = {}
    for actor in editor.get_all_level_actors():
        tags = sorted(map(str, actor.tags))
        keys = [t for t in tags if t.startswith(('S47TownPart.', 'S47TownDecal.', 'S47TownLight_', 'S47Anchor.town.', 'S47Baked.'))]
        if not keys:
            require(not isinstance(actor, (unreal.StaticMeshActor, unreal.DecalActor, unreal.Light))
                    and not any(t.startswith('S47Anchor.') for t in tags), f'Unbound {actor.get_name()}')
            continue
        key, = keys
        require(key in expected and key not in states, f'Unexpected or duplicate {key}')
        guid = actor.get_editor_property('actor_guid').to_string()
        state = dict(guid=guid, tags=tags, pose=pose(actor), folder=str(actor.get_folder_path()),
                     label=actor.get_actor_label())
        states[key] = state
        if key in anchors:
            require(tags == anchors[key], f'Anchor metadata changed {key}')
        if key not in parts:
            continue
        entry = parts[key]
        if key.startswith('S47TownLight_'):
            inspect_light(actor, key, entry, state)
            continue
        if key.startswith('S47TownDecal.'):
            inspect_decal(actor, key, entry, state)
            continue
        comp = actor.static_mesh_component
        require(comp.static_mesh and comp.static_mesh.get_path_name() == entry['StaticMesh'], f'Mesh {key}')
        materials = [m.get_path_name() if m else None for m in comp.get_materials()]
        responses = [comp.get_collision_response_to_channel(c).value for c in channels]
        state.update(materials=materials, mode=comp.get_collision_enabled().value, responses=responses)
        if key in sites:
            target = [entry[k][f] for k, fields in (('Location', 'xyz'), ('Rotation', ('pitch', 'yaw', 'roll')),
                                                    ('Scale3D', 'xyz')) for f in fields]
            require(all(abs(a - b) < .001 for a, b in zip(state['pose'], target)), f'Transform {key}')
            require(state['folder'] == 'Baked/Town/' + key.split('.')[1], f'Folder {key}')
            require(all(materials[m['SlotIndex']] == m['MaterialPath'] for m in entry['MaterialOverrides']),
                    f'Materials {key}')
            joint = re.fullmatch(r'S47TownPart\.[^.]+\.Front_(Slab|Kerb)Joint_[0-9]{2}', key)
            passive = key.startswith('S47TownPart.diner.') or joint or key in (
                'S47TownPart.access.SM_Access_Laundry_Glass', 'S47TownPart.access.SM_Access_Souvenir_Glass')
            mode = unreal.CollisionEnabled.NO_COLLISION if passive else unreal.CollisionEnabled.QUERY_ONLY
            wanted = [unreal.CollisionResponseType.ECR_IGNORE.value] * 6
            if not passive:
                store = key.startswith('S47TownPart.store.')
                count = 2 if key in baker.TOWN_USE_MODELS else 1
                wanted[:count] = [unreal.CollisionResponseType.ECR_BLOCK.value] * count
                if store:
                    require(comp.get_editor_property('mobility') == unreal.ComponentMobility.MOVABLE
                            and not comp.get_editor_property('override_materials'), f'Store variant base {key}')
            require(comp.get_collision_enabled() == mode and responses == wanted, f'Collision {key}')
            require(comp.get_editor_property('visible') and not comp.get_editor_property('hidden_in_game')
                    and comp.get_editor_property('cast_shadow') == entry['CastShadow']
                    and comp.get_editor_property('receives_decals') == entry['ReceivesDecals'], f'Flags {key}')
    require(states.keys() == expected, f'Missing actors {expected - states.keys()}')
    require(len({s['guid'] for s in states.values()}) == len(states), 'Duplicate GUID')
    return states


def append_site(editor, key, entry):
    if key.startswith('S47TownLight_'):
        return add_light(editor, key, entry)
    if key.startswith('S47TownDecal.'):
        return append_decal(editor, key, entry)
    actor = editor.spawn_actor_from_class(unreal.StaticMeshActor, baker._ue_vec(entry['Location']),
                                          baker._ue_rot(entry['Rotation']))
    comp = actor.static_mesh_component
    movable = key.startswith('S47TownPart.store.')
    comp.set_mobility(unreal.ComponentMobility.MOVABLE if movable else unreal.ComponentMobility.STATIC)
    comp.set_static_mesh(unreal.load_asset(entry['StaticMesh']))
    for slot in entry['MaterialOverrides']:
        comp.set_material(slot['SlotIndex'], unreal.load_asset(slot['MaterialPath']))
    comp.set_cast_shadow(entry['CastShadow'])
    comp.set_receives_decals(entry['ReceivesDecals'])
    baker._apply_walker_collision(comp, entry)
    actor.set_actor_scale3d(baker._ue_vec(entry['Scale3D']))
    baker._add_actor_tags(actor, [key])
    actor.set_actor_label(entry['ComponentName'])
    actor.set_folder_path('Baked/Town/' + key.split('.')[1])


def main(args):
    parts, anchors, sites = sources(args)
    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    package = content / 'Signal47/Maps/Caliche_Town.umap'
    require(not package.is_symlink() and not args.backup.samefile(package), 'Require independent backup')
    before = digest(args.backup)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    require(levels.load_level('/Engine/Maps/Entry') and levels.load_level(MAP), 'Cannot reopen Town')
    if args.mode == 'verify':
        report = json.loads(args.report.read_bytes())
        require(report['mode'] == 'append' and report['backup'] == before, 'Wrong append report')
        current = inspect_level(editor, {**parts, **sites}, anchors, sites)
        require(current == report['actors'], 'Actor state changed after reload')
    else:
        require(before == digest(package), 'Backup does not match the current map')
        require(not args.report.exists(), 'Use a new report path')
        current = inspect_level(editor, parts, anchors, sites)
        if args.store_config:
            previous = json.loads(args.previous_report.read_bytes())
            require(previous['mode'] == 'append' and current == previous['actors'], 'Town differs from reviewed report')
        for entry in sites.values():
            if 'componentClass' in entry:
                actor_class(entry)
                continue
            paths = ([entry['DecalMaterial']] if 'DecalMaterial' in entry else
                     [entry['StaticMesh']] + [m['MaterialPath'] for m in entry['MaterialOverrides']])
            for path in paths:
                require(unreal.load_asset(path) is not None, f'Missing {path}')
        if args.mode == 'append':
            for key, entry in sites.items():
                append_site(editor, key, entry)
            updated = inspect_level(editor, {**parts, **sites}, anchors, sites)
            require(all(updated[k] == v for k, v in current.items()), 'Existing actors changed')
            current = updated
        with args.report.open('x', encoding='utf-8') as output:
            json.dump(dict(mode=args.mode, backup=before, actors=current), output, allow_nan=False)
        if args.mode == 'append':
            require(digest(package) == digest(args.backup) == before, 'Concurrent map or backup edit')
            require(levels.save_current_level(), 'Town save failed')
    unreal.log(f'S47 Town sites {args.mode} PASS {len(current)} actors including 12 anchors and one sentinel')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('inventory', 'baseline', 'backup', 'report'):
        parser.add_argument('--' + arg, required=True, type=Path)
    parser.add_argument('--diner-log', type=Path)
    parser.add_argument('--store-config', type=Path)
    parser.add_argument('--homes-assembly', type=Path)
    parser.add_argument('--access-assembly', type=Path)
    parser.add_argument('--frontkit-log', type=Path)
    parser.add_argument('--decal-log', type=Path)
    parser.add_argument('--light-log', type=Path)
    parser.add_argument('--previous-report', type=Path)
    parser.add_argument('--mode', required=True, choices=('dry-run', 'append', 'verify'))
    main(parser.parse_args())
