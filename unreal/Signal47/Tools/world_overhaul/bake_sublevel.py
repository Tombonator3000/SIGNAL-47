#!/usr/bin/env python3
"""UE Editor Python baker & standalone JSON validator for Etappe 1B world snapshots.

Reads deterministic JSON snapshots produced by -S47DumpWorldSnapshot=<outdir>
and creates /Game/Signal47/Maps/<Sublevel>.umap:
  - Refuses to regenerate existing maps. Use a scoped migration for authored levels.
  - Places baked meshes/decals in Baked/<Area>/<Category>, lights in Lights/<Area>,
    anchors & sentinel in Anchors/<Area>.
  - Sets ComponentMobility.STATIC on static meshes/decals/lights (or STATIONARY/MOVABLE
    when DynamicRoleTag is present).
  - Enforces AS47Walker safety rules: NoCollision + ECC_Visibility=ECR_Ignore by default;
    only entries with VisibilityResponse == "Block" (and non-NoCollision) get QueryOnly + ECR_Block.
  - Verifies (and in bake mode sets) bUsedWithInstancedStaticMeshes on HISM materials.
  - Spawns ATargetPoint actors for all anchors with exact canonical S47Anchor.* tags,
    plus one sentinel ATargetPoint tagged S47Baked.<Sublevel>.

Supports --dry-run both outside UE (plain python3 schema/count validation) and inside
UE Editor Python (also validates asset paths & HISM material usage without writing .umap).
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import sys

try:
    import unreal  # type: ignore
    HAS_UNREAL = True
except ImportError:
    unreal = None
    HAS_UNREAL = False


CANONICAL_SUBLEVELS = [
    'Caliche_TerrainRoads',
    'Caliche_Outposts',
    'Caliche_Town',
    'SARO_Observatory',
]

MANAGED_TOP_FOLDERS = {'Baked', 'Lights', 'Anchors'}
FOLIAGE_CATEGORIES = {'Nature', 'Flora', 'SlopePlants'}


def _parse_args(argv):
    parser = argparse.ArgumentParser(
        description='Bake SIGNAL/47 world snapshot JSON into /Game/Signal47/Maps/<Sublevel>.umap'
    )
    parser.add_argument(
        '--input',
        default=os.environ.get('S47_BAKE_INPUT', ''),
        help='Path to a single sublevel snapshot JSON file.',
    )
    parser.add_argument(
        '--sublevel',
        default=os.environ.get('S47_BAKE_SUBLEVEL', ''),
        help='Target sublevel name (e.g. Caliche_Town). Defaults to JSON Sublevel field or filename.',
    )
    parser.add_argument(
        '--all',
        dest='all_dir',
        default=os.environ.get('S47_BAKE_ALL', ''),
        help='Directory containing the 4 canonical snapshot JSON files.',
    )
    parser.add_argument(
        '--dry-run',
        action='store_true',
        default=os.environ.get('S47_BAKE_DRY_RUN', '').lower() in ('1', 'true', 'yes'),
        help='Validate JSON schema, counts, and (in UE) Content Browser assets without saving .umap.',
    )
    parser.add_argument(
        '--report',
        default=os.environ.get('S47_BAKE_REPORT', ''),
        help='New .json report outside Content. Existing reports are preserved.',
    )
    args, _unknown = parser.parse_known_args(argv)
    return args


def _is_vec_dict(v):
    return isinstance(v, dict) and all(k in v and isinstance(v[k], (int, float)) for k in ('x', 'y', 'z'))


def _is_rot_dict(v):
    return isinstance(v, dict) and all(k in v and isinstance(v[k], (int, float)) for k in ('pitch', 'yaw', 'roll'))


def _is_color_dict(v):
    return isinstance(v, dict) and all(k in v and isinstance(v[k], (int, float)) for k in ('r', 'g', 'b', 'a'))


def validate_snapshot_schema(data, source_path):
    """Validate snapshot JSON structure and return summary stats + list of errors."""
    errors = []
    if not isinstance(data, dict):
        return {}, [f'{source_path}: top-level JSON must be an object']

    for key in ('Sublevel', 'Area', 'StaticMeshes', 'Lights', 'Decals', 'Anchors'):
        if key not in data:
            errors.append(f'{source_path}: missing required top-level key "{key}"')

    meshes = data.get('StaticMeshes', [])
    lights = data.get('Lights', [])
    decals = data.get('Decals', [])
    anchors = data.get('Anchors', [])

    if not isinstance(meshes, list):
        errors.append(f'{source_path}: StaticMeshes must be a list')
        meshes = []
    if not isinstance(lights, list):
        errors.append(f'{source_path}: Lights must be a list')
        lights = []
    if not isinstance(decals, list):
        errors.append(f'{source_path}: Decals must be a list')
        decals = []
    if not isinstance(anchors, list):
        errors.append(f'{source_path}: Anchors must be a list')
        anchors = []

    hism_count = 0
    hism_instances = 0
    transient_meshes = 0
    transient_with_fallback = 0
    transient_without_fallback = 0
    baked_from_transient = 0
    blocking_vis = 0
    warnings = []
    unique_mesh_assets = set()
    unique_mat_assets = set()
    hism_mat_assets = set()

    for idx, m in enumerate(meshes):
        if not isinstance(m, dict):
            errors.append(f'{source_path}: StaticMeshes[{idx}] is not an object')
            continue
        for req in ('Location', 'Rotation', 'Scale3D', 'StaticMesh', 'Area', 'Category'):
            if req not in m:
                errors.append(f'{source_path}: StaticMeshes[{idx}] missing "{req}"')
        if 'Location' in m and not _is_vec_dict(m['Location']):
            errors.append(f'{source_path}: StaticMeshes[{idx}].Location invalid')
        if 'Rotation' in m and not _is_rot_dict(m['Rotation']):
            errors.append(f'{source_path}: StaticMeshes[{idx}].Rotation invalid')
        if 'Scale3D' in m and not _is_vec_dict(m['Scale3D']):
            errors.append(f'{source_path}: StaticMeshes[{idx}].Scale3D invalid')

        is_trans = bool(m.get('bTransientMesh', False))
        mesh_path = m.get('StaticMesh', '')
        fallback_path = m.get('FallbackStaticMesh', '')
        if m.get('bBakedFromTransient', False):
            baked_from_transient += 1
        if is_trans:
            transient_meshes += 1
            if fallback_path:
                transient_with_fallback += 1
                unique_mesh_assets.add(fallback_path)
                warnings.append(
                    f"{source_path}: StaticMeshes[{idx}] ({m.get('ComponentName', '')}) has bTransientMesh=true; "
                    f"will fall back to {fallback_path}"
                )
            else:
                transient_without_fallback += 1
                warnings.append(
                    f"{source_path}: StaticMeshes[{idx}] ({m.get('ComponentName', '')}, {mesh_path}) has bTransientMesh=true "
                    f"and no FallbackStaticMesh"
                )
        elif mesh_path:
            unique_mesh_assets.add(mesh_path)

        is_hism = bool(m.get('IsHISM', False))
        if is_hism:
            hism_count += 1
            num_custom = m.get('NumCustomDataFloats', 0)
            if not isinstance(num_custom, int) or isinstance(num_custom, bool) or num_custom < 0:
                errors.append(f'{source_path}: StaticMeshes[{idx}].NumCustomDataFloats must be a non-negative integer')
                num_custom = 0
            insts = m.get('Instances', [])
            if not isinstance(insts, list):
                errors.append(f'{source_path}: StaticMeshes[{idx}].Instances must be a list')
            else:
                hism_instances += len(insts)
                for j, inst in enumerate(insts):
                    if not isinstance(inst, dict) or not _is_vec_dict(inst.get('Location')) or not _is_rot_dict(inst.get('Rotation')) or not _is_vec_dict(inst.get('Scale3D')):
                        errors.append(f'{source_path}: StaticMeshes[{idx}].Instances[{j}] invalid transform')
                        break
                    if 'CustomData' in inst:
                        cd = inst['CustomData']
                        if not isinstance(cd, list) or not all(isinstance(v, (int, float)) and not isinstance(v, bool) for v in cd):
                            errors.append(f'{source_path}: StaticMeshes[{idx}].Instances[{j}].CustomData must be a list of numbers')
                            break
                        if num_custom > 0 and len(cd) != num_custom:
                            errors.append(
                                f'{source_path}: StaticMeshes[{idx}].Instances[{j}].CustomData length {len(cd)} != NumCustomDataFloats {num_custom}'
                            )
                            break

        for mat_slot in m.get('MaterialOverrides', []):
            if not isinstance(mat_slot, dict) or 'SlotIndex' not in mat_slot or 'MaterialPath' not in mat_slot:
                errors.append(f'{source_path}: StaticMeshes[{idx}].MaterialOverrides entry invalid')
                break
            mp = mat_slot.get('MaterialPath', '')
            if mp:
                unique_mat_assets.add(mp)
                if is_hism:
                    hism_mat_assets.add(mp)

        if m.get('VisibilityResponse') == 'Block' and m.get('CollisionEnabled') != 'NoCollision':
            blocking_vis += 1

    for idx, lt in enumerate(lights):
        if not isinstance(lt, dict):
            errors.append(f'{source_path}: Lights[{idx}] is not an object')
            continue
        if not _is_vec_dict(lt.get('Location')) or not _is_rot_dict(lt.get('Rotation')) or not _is_color_dict(lt.get('LightColor')):
            errors.append(f'{source_path}: Lights[{idx}] invalid transform/color')
        if lt.get('LightType') not in ('Point', 'Spot', 'Rect', 'Directional'):
            errors.append(f'{source_path}: Lights[{idx}].LightType invalid: {lt.get("LightType")}')

    for idx, dc in enumerate(decals):
        if not isinstance(dc, dict):
            errors.append(f'{source_path}: Decals[{idx}] is not an object')
            continue
        if not _is_vec_dict(dc.get('Location')) or not _is_rot_dict(dc.get('Rotation')) or not _is_vec_dict(dc.get('DecalSize')):
            errors.append(f'{source_path}: Decals[{idx}] invalid transform/size')
        dm = dc.get('DecalMaterial', '')
        if not dm:
            errors.append(f'{source_path}: Decals[{idx}] missing DecalMaterial')
        else:
            unique_mat_assets.add(dm)

    anchor_tags = 0
    for idx, anc in enumerate(anchors):
        if not isinstance(anc, dict):
            errors.append(f'{source_path}: Anchors[{idx}] is not an object')
            continue
        if not _is_vec_dict(anc.get('Location')) or not _is_rot_dict(anc.get('Rotation')):
            errors.append(f'{source_path}: Anchors[{idx}] invalid transform')
        tags = anc.get('Tags', [])
        if not isinstance(tags, list) or not any(isinstance(t, str) and t.startswith('S47Anchor.') for t in tags):
            errors.append(f'{source_path}: Anchors[{idx}] missing canonical S47Anchor.* tag')
        else:
            anchor_tags += len(tags)

    stats = {
        'sublevel': data.get('Sublevel', ''),
        'area': data.get('Area', ''),
        'static_meshes': len(meshes),
        'hism_components': hism_count,
        'hism_instances': hism_instances,
        'baked_from_transient': baked_from_transient,
        'transient_meshes': transient_meshes,
        'transient_with_fallback': transient_with_fallback,
        'transient_without_fallback': transient_without_fallback,
        'warnings': warnings,
        'visibility_blockers': blocking_vis,
        'lights': len(lights),
        'decals': len(decals),
        'anchors': len(anchors),
        'anchor_tags': anchor_tags,
        'unique_mesh_assets': len(unique_mesh_assets),
        'unique_material_assets': len(unique_mat_assets),
        'hism_material_assets': len(hism_mat_assets),
        '_mesh_paths': sorted(unique_mesh_assets),
        '_material_paths': sorted(unique_mat_assets),
        '_hism_material_paths': sorted(hism_mat_assets),
    }
    return stats, errors


def _ue_vec(v):
    return unreal.Vector(float(v['x']), float(v['y']), float(v['z']))


def _ue_rot(r):
    # UE5 Python Rotator positional args are (roll, pitch, yaw); always pass by keyword.
    return unreal.Rotator(roll=float(r['roll']), pitch=float(r['pitch']), yaw=float(r['yaw']))


def _ue_color(c):
    return unreal.LinearColor(float(c['r']), float(c['g']), float(c['b']), float(c['a']))


def _ue_mobility(entry, is_light=False):
    tag = entry.get('DynamicRoleTag', '')
    if tag:
        if tag.startswith('S47Mesh.dynamic'):
            return unreal.ComponentMobility.MOVABLE
        return unreal.ComponentMobility.STATIONARY if is_light else unreal.ComponentMobility.MOVABLE
    return unreal.ComponentMobility.STATIC


def _ue_light_units(units_str):
    mapping = {
        'Unitless': unreal.LightUnits.UNITLESS,
        'Candelas': unreal.LightUnits.CANDELAS,
        'Lumens': unreal.LightUnits.LUMENS,
        'EV': unreal.LightUnits.EV,
        'Nits': unreal.LightUnits.NITS,
    }
    return mapping.get(units_str, unreal.LightUnits.UNITLESS)


TOWN_USE_MODELS = {'S47TownPart.school.Model', 'S47TownPart.grange.Model'}


def _use_channel():
    # CollisionProfile renames GameTraceChannel1 to S47Use for reflection.
    for name in dir(unreal.CollisionChannel):
        if name.replace('_', '').upper() in ('ECCS47USE', 'ECCGAMETRACECHANNEL1'):
            channel = getattr(unreal.CollisionChannel, name)
            if channel.value == 14:
                return channel
    raise RuntimeError('S47Use channel missing from the project collision profile')


def _apply_walker_collision(comp, entry):
    """Enforce AS47Walker safety: NoCollision + ECC_Visibility=ECR_Ignore by default."""
    category = entry.get('Category', '')
    is_foliage = category in FOLIAGE_CATEGORIES
    wants_block = (
        not is_foliage
        and entry.get('VisibilityResponse') == 'Block'
        and entry.get('CollisionEnabled') != 'NoCollision'
    )
    # UStaticMeshComponent uses its mesh profile again on load unless
    # SetCollisionProfileName explicitly opts out of default collision.
    comp.set_collision_profile_name('BlockAll' if wants_block else 'NoCollision')
    if wants_block:
        comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
        comp.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
        comp.set_collision_response_to_channel(
            unreal.CollisionChannel.ECC_VISIBILITY,
            unreal.CollisionResponseType.ECR_BLOCK,
        )
        if entry.get('DynamicRoleTag') in TOWN_USE_MODELS:
            comp.set_collision_response_to_channel(_use_channel(), unreal.CollisionResponseType.ECR_BLOCK)
    else:
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        comp.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)


def _resolve_base_material(mat_obj):
    cur = mat_obj
    for _ in range(16):
        if cur is None:
            return None
        if isinstance(cur, unreal.Material):
            return cur
        if hasattr(cur, 'get_editor_property'):
            try:
                cur = cur.get_editor_property('parent')
                continue
            except Exception:
                break
        break
    return None


def _check_or_fix_hism_materials(eal, mat_paths, dry_run):
    """Verify (and in bake mode enable) bUsedWithInstancedStaticMeshes on /Game/ materials used by HISMs."""
    checked = 0
    missing_flag = []
    updated = []
    skipped_engine_materials = []
    seen_base = set()
    for path in mat_paths:
        if not eal.does_asset_exist(path):
            continue
        mat_obj = unreal.load_asset(path)
        base_mat = _resolve_base_material(mat_obj)
        if base_mat is None:
            continue
        base_path = base_mat.get_path_name()
        if base_path in seen_base:
            continue
        seen_base.add(base_path)
        if not base_path.startswith('/Game/'):
            skipped_engine_materials.append(base_path)
            continue
        checked += 1
        try:
            used_ism = bool(base_mat.get_editor_property('used_with_instanced_static_meshes'))
        except Exception:
            used_ism = True
        if not used_ism:
            missing_flag.append(base_path)
            if dry_run:
                unreal.log_warning(f'S47 bake dry-run: HISM material lacks bUsedWithInstancedStaticMeshes: {base_path}')
            else:
                base_mat.set_editor_property('used_with_instanced_static_meshes', True)
                eal.save_loaded_asset(base_mat, only_if_is_dirty=False)
                updated.append(base_path)
                unreal.log(f'S47 bake: enabled bUsedWithInstancedStaticMeshes on {base_path}')
    return {
        'checked_base_materials': checked,
        'missing_flag': missing_flag,
        'updated': updated,
        'skipped_engine_materials': skipped_engine_materials,
    }


def _is_user_edited(actor):
    folder = str(actor.get_folder_path()).replace('\\', '/').strip('/')
    if not folder:
        return False
    parts = folder.split('/')
    return 'UserEdited' in parts


def _is_managed_actor(actor):
    folder = str(actor.get_folder_path()).replace('\\', '/').strip('/')
    top = folder.split('/')[0] if folder else ''
    if top in MANAGED_TOP_FOLDERS:
        return True
    for t in actor.tags:
        ts = str(t)
        if ts.startswith('S47Baked.') or ts.startswith('S47Anchor.'):
            return True
    return False


def _add_actor_tags(actor, tag_list):
    if not tag_list:
        return
    existing = list(actor.tags)
    for t in tag_list:
        existing.append(unreal.Name(t))
    actor.set_editor_property('tags', existing)


def _scope_tags(sublevel, item):
    if sublevel == 'Caliche_TerrainRoads':
        if (
            item.get('SourceOwner') != 'S47Web_0:HighwayLandscapeRoot'
            or item.get('ComponentName') == 'N1242'
            or 'SM_FF_Ground_Road' in item.get('StaticMesh', '')
        ):
            return ['S47Scope.RoadOnly']
        return ['S47Scope.SharedLandscape']
    if sublevel == 'Caliche_Outposts':
        cat = item.get('Category', '')
        cname = item.get('ComponentName', '')
        source_owner = item.get('SourceOwner', '')
        area = item.get('Area', '')
        dyn_tag = item.get('DynamicRoleTag', '')
        if cname.startswith('S47Place_trough_') or source_owner.endswith(':FS47Places') or cat == 'LandPlaces':
            return ['S47Scope.LandRoad']
        if cat == 'Farm' or dyn_tag.startswith('S47Light.farm.'):
            return ['S47Scope.FarmRoad']
        if cat == 'Motel' or dyn_tag.startswith('S47Light.motel.') or area == 'saro':
            return ['S47Scope.MotelSaro']
        if cname == 'Station01_SeamApron':
            return ['S47Scope.Station01', 'S47Site.StationSeam']
        if cat == 'Station01' or dyn_tag.startswith('S47Light.station01.') or area == 'station01':
            return ['S47Scope.Station01']
        if dyn_tag.startswith('S47Light.land.'):
            return ['S47Scope.LandRoad']
    return []


def _merged_tags(*groups):
    out = []
    for g in groups:
        if not g:
            continue
        if isinstance(g, str):
            items = [g]
        else:
            items = g
        for t in items:
            if t and t not in out:
                out.append(t)
    return out


def _unique_label(base, used_labels):
    clean = base.replace(':', '_')
    if clean not in used_labels:
        used_labels.add(clean)
        return clean
    n = 2
    while f'{clean}_{n}' in used_labels:
        n += 1
    lbl = f'{clean}_{n}'
    used_labels.add(lbl)
    return lbl


def _check_saro_initial(data, exists):
    # The inventory also includes interactive screens, dishes, door leaves, active CRTs and effects.
    # They have their own drivers. Never write those over an authored observatory.
    if exists:
        raise ValueError('Refusing to replace an existing SARO_Observatory map')
    expected = {'SaroControlRoomFinishes', 'SaroCorridorFinishes', 'saro:v2:exteriorArch',
                'saro:v2:controlShell', 'saro:v2:heroConsoles', 'saro:v2:corridorDetail'}
    models = data.get('StaticMeshes', [])
    if (len(models) != len(expected) or {m['ComponentName'] for m in models} != expected
            or data.get('Lights') or data.get('Decals')):
        raise ValueError('Expected only the six reviewed SARO meshes')
    for m in models:
        if (m.get('DynamicRoleTag') != 'S47SaroPart.' + m['ComponentName'] or m['IsHISM']
                or m['CollisionEnabled'] != 'NoCollision' or not m['bVisible'] or m['bTransientMesh'] or not m['CastShadow']
                or any(abs(x) > .00001 for key in ('Location', 'Rotation') for x in m[key].values())
                or any(abs(x - 1) > .00001 for x in m['Scale3D'].values())):
            raise ValueError('Invalid room identity, transform or flags')
    pairs = {'seat': set(), 'stage': set()}
    for anchor in data['Anchors']:
        kind = anchor['Kind']
        ident = anchor['Id'].removeprefix('saro:')
        if (not ident or anchor['Area'] != 'saro' or kind not in pairs or ident.casefold() in pairs[kind]
                or f'S47Anchor.saro.{kind}.{ident}' not in anchor['Tags']):
            raise ValueError('Invalid or duplicate SARO anchor')
        pairs[kind].add(ident.casefold())
    if len(pairs['seat']) != 10 or pairs['seat'] != pairs['stage']:
        raise ValueError('Expected ten matched SARO seat/stage pairs')
    # Six surfaces, 38 material slots and twenty anchor definitions from the reviewed initial selection.
    encoded = json.dumps(data, sort_keys=True, separators=(',', ':'), allow_nan=False).encode()
    if hashlib.sha256(encoded).hexdigest() != '902cf709849adba60e2a8cc2edd38306acc192c26c8645a00dd6567225b3ef12':
        raise ValueError('Unreviewed first SARO selection')


def _fresh_target(name):
    # UserEdited alone cannot protect a material override or a moved actor still under Baked.
    if name not in CANONICAL_SUBLEVELS:
        raise ValueError('Expected a canonical sublevel')
    files = unreal.EditorLoadingAndSavingUtils
    if files.get_dirty_map_packages() or files.get_dirty_content_packages():
        raise ValueError('Refusing to bake with unsaved editor changes')
    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    target = content / 'Signal47' / 'Maps' / (name + '.umap')
    if (target.resolve() != target or os.path.lexists(target)
            or unreal.EditorAssetLibrary.does_asset_exist('/Game/Signal47/Maps/' + name)):
        raise ValueError(f'Refusing to replace protected {name}. Use a scoped migration.')
    return target


def _check_new_level(package, actors):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    levels = unreal.EditorLevelUtils.get_levels(world)
    if (world.get_path_name() != package + '.' + package.rsplit('/', 1)[1] or len(levels) != 1
            or levels[0].get_outer() != world or any(a.get_level() != levels[0] for a in actors)):
        raise RuntimeError(f'Unexpected world or actor owner for {package}')


def _new_report(filename):
    path = Path(filename).absolute()
    if (path.suffix.casefold() != '.json' or path.resolve() != path or os.path.lexists(path)
            or any(part.casefold() == 'content' for part in path.parts)):
        raise ValueError(f'Expected a new JSON report outside Content: {path}')
    return path


def _run_unreal_bake_or_dry_run(data, sublevel, stats, dry_run):
    if not dry_run:
        _fresh_target(sublevel)
    eal = unreal.EditorAssetLibrary

    if sublevel == 'SARO_Observatory' and not dry_run:
        _check_saro_initial(data, eal.does_asset_exist('/Game/Signal47/Maps/SARO_Observatory'))

    if sublevel == 'Caliche_Town' and not dry_run:
        # Inventory snapshots contain live doors, vehicles and switches.
        # Reject them before touching assets or the current editor world.
        if eal.does_asset_exist('/Game/Signal47/Maps/Caliche_Town'):
            raise ValueError('Refusing to replace an existing Caliche_Town map')
        keys = [m.get('DynamicRoleTag', '') for m in data.get('StaticMeshes', [])]
        if (not keys or any(not k.startswith('S47TownPart.') for k in keys)
                or len({k.casefold() for k in keys}) != len(keys)
                or data.get('Lights') or data.get('Decals')):
            raise ValueError('Caliche_Town requires a unique bound-part export')

        pairs = set()
        for anchor in data['Anchors']:
            kind = anchor['Kind']
            ident = anchor['Id'].removeprefix('town:')
            tag = f'S47Anchor.town.{kind}.{ident}'
            if (not ident or anchor.get('Area') != 'town' or kind not in ('seat', 'stage')
                    or tag not in anchor['Tags'] or (kind, ident.casefold()) in pairs):
                raise ValueError(f'Invalid or duplicate town anchor {tag}')
            pairs.add((kind, ident.casefold()))
        if len(pairs) != 12 or {i for k, i in pairs if k == 'seat'} != {i for k, i in pairs if k == 'stage'}:
            raise ValueError('Expected six complete town seat/stage pairs')

    # Validate assets in Content Browser
    missing_assets = []
    loaded_meshes = {}
    loaded_mats = {}

    for mp in stats['_mesh_paths']:
        if not eal.does_asset_exist(mp):
            missing_assets.append(mp)
        else:
            obj = unreal.load_asset(mp)
            if obj is None:
                missing_assets.append(mp)
            else:
                loaded_meshes[mp] = obj

    for mt in stats['_material_paths']:
        if not eal.does_asset_exist(mt):
            missing_assets.append(mt)
        else:
            obj = unreal.load_asset(mt)
            if obj is None:
                missing_assets.append(mt)
            else:
                loaded_mats[mt] = obj

    for w in stats.get('warnings', []):
        unreal.log_warning(f'S47 bake: {w}')

    if not dry_run and (missing_assets or stats.get('transient_without_fallback', 0)):
        raise ValueError(f'Incomplete snapshot for {sublevel}, refusing to modify level or materials: {missing_assets}')

    # Also check HISM materials from mesh default slots when no MaterialOverrides exist
    extra_hism_mats = set(stats['_hism_material_paths'])
    for m in data.get('StaticMeshes', []):
        if not m.get('IsHISM', False):
            continue
        mp = m.get('FallbackStaticMesh', '') if m.get('bTransientMesh', False) else m.get('StaticMesh', '')
        mesh_obj = loaded_meshes.get(mp)
        if mesh_obj is not None and hasattr(mesh_obj, 'get_editor_property'):
            try:
                static_mats = mesh_obj.get_editor_property('static_materials') or []
            except Exception:
                static_mats = []
            for slot_idx in range(len(static_mats)):
                mat_i = mesh_obj.get_material(slot_idx)
                if mat_i is not None:
                    extra_hism_mats.add(mat_i.get_path_name())

    hism_mat_report = _check_or_fix_hism_materials(eal, sorted(extra_hism_mats), dry_run=dry_run)

    if dry_run:
        has_issues = bool(missing_assets) or stats.get('transient_without_fallback', 0) > 0
        return {
            'status': 'PASS' if not has_issues else 'WARN',
            'mode': 'ue_dry_run',
            'sublevel': sublevel,
            'map_package': f'/Game/Signal47/Maps/{sublevel}',
            'missing_assets': missing_assets,
            'hism_materials': hism_mat_report,
        }

    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    map_pkg = f'/Game/Signal47/Maps/{sublevel}'

    path = _fresh_target(sublevel)
    if not les.new_level(map_pkg):
        raise RuntimeError(f'Failed to create {map_pkg}')
    # UE 5.8 writes the initial package immediately. Never save over a later disk edit.
    if path.resolve() != path or not path.is_file() or path.stat().st_nlink != 1:
        raise RuntimeError(f'Unexpected new package {path}')
    created = hashlib.sha256(path.read_bytes()).digest()
    actors = list(eas.get_all_level_actors())
    _check_new_level(map_pkg, actors)
    if any(_is_managed_actor(a) or _is_user_edited(a) for a in actors):
        raise RuntimeError('New level unexpectedly contains authored actors')
    used_labels = {a.get_actor_label() for a in actors}

    area_name = data.get('Area', sublevel)
    spawned = {
        'meshes': 0,
        'hisms': 0,
        'instances': 0,
        'lights': 0,
        'decals': 0,
        'anchors': 0,
        'fallback_transient': 0,
        'skipped_transient': 0,
        'skipped_missing': 0,
    }

    # 1. Static meshes & HISMs
    for m in data.get('StaticMeshes', []):
        if m.get('bTransientMesh', False):
            fallback_path = m.get('FallbackStaticMesh', '')
            fallback_obj = loaded_meshes.get(fallback_path) if fallback_path else None
            if fallback_obj is not None:
                unreal.log_warning(
                    f"S47 bake: transient mesh {m.get('ComponentName', '')} ({m.get('StaticMesh', '')}) "
                    f"falling back to {fallback_path}"
                )
                mesh_path = fallback_path
                mesh_obj = fallback_obj
                spawned['fallback_transient'] += 1
            else:
                unreal.log_warning(
                    f"S47 bake: skipping unresolved transient mesh {m.get('ComponentName', '')} "
                    f"({m.get('StaticMesh', '')}) from {m.get('SourceOwner', '')} (no FallbackStaticMesh)"
                )
                spawned['skipped_transient'] += 1
                continue
        else:
            mesh_path = m.get('StaticMesh', '')
            mesh_obj = loaded_meshes.get(mesh_path)
            if mesh_obj is None:
                unreal.log_warning(
                    f"S47 bake: skipping missing mesh {mesh_path} for {m.get('ComponentName', '')}"
                )
                spawned['skipped_missing'] += 1
                continue

        loc = _ue_vec(m['Location'])
        rot = _ue_rot(m['Rotation'])
        scale = _ue_vec(m['Scale3D'])
        folder = f"Baked/{m.get('Area', area_name)}/{m.get('Category', 'Misc')}"
        base_lbl = m.get('ComponentName') or m.get('ActorLabel') or 'BakedMesh'
        dyn_tag = m.get('DynamicRoleTag', '')
        if sublevel == 'Caliche_Town' and dyn_tag.startswith('S47TownPart.'):
            _, building, base_lbl = dyn_tag.split('.', 2)
            folder = f'Baked/Town/{building}'
        label = _unique_label(base_lbl, used_labels)

        if m.get('IsHISM', False):
            mobility = _ue_mobility(m, is_light=False)
            actor = eas.spawn_actor_from_class(unreal.TargetPoint, loc, rot)
            assert actor is not None, f'Failed to spawn HISM actor {label}'
            # ATargetPoint is hidden in game by default: the HISM it carries must draw.
            actor.set_actor_hidden_in_game(False)
            if actor.root_component is not None:
                actor.root_component.set_mobility(mobility)
            handles = sds.k2_gather_subobject_data_for_instance(actor)
            assert handles and len(handles) > 0, f'No subobject handles for HISM actor {label}'
            params = unreal.AddNewSubobjectParams(
                parent_handle=handles[0],
                new_class=unreal.HierarchicalInstancedStaticMeshComponent,
                blueprint_context=None,
            )
            _new_handle, fail_reason = sds.add_new_subobject(params)
            assert str(fail_reason) == '', f'add_new_subobject failed for {label}: {fail_reason}'
            hisms = actor.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
            assert hisms and len(hisms) > 0, f'HISM component missing after add_new_subobject for {label}'
            hism = hisms[-1]
            hism.set_mobility(mobility)
            hism.set_static_mesh(mesh_obj)
            for ms in m.get('MaterialOverrides', []):
                mat_obj = loaded_mats.get(ms.get('MaterialPath', ''))
                if mat_obj is not None:
                    hism.set_material(int(ms['SlotIndex']), mat_obj)
            hism.set_cast_shadow(bool(m.get('CastShadow', False)))
            if 'ReceivesDecals' in m:
                hism.set_receives_decals(bool(m['ReceivesDecals']))
            cull_min = int(m.get('CullStartDistance', 0))
            cull_max = int(m.get('CullEndDistance', 0))
            if cull_max > 0:
                hism.set_cull_distances(cull_min, cull_max)
            _apply_walker_collision(hism, m)
            num_custom = int(m.get('NumCustomDataFloats', 0) or 0)
            if num_custom > 0:
                hism.set_num_custom_data_floats(num_custom)
            kept_instances = list(m.get('Instances', []))
            transforms = [
                unreal.Transform(
                    location=_ue_vec(inst['Location']),
                    rotation=_ue_rot(inst['Rotation']),
                    scale=_ue_vec(inst['Scale3D']),
                )
                for inst in kept_instances
            ]
            if transforms:
                hism.add_instances(transforms, False, True)
                spawned['instances'] += len(transforms)
                if num_custom > 0:
                    for idx, inst in enumerate(kept_instances):
                        cd = inst.get('CustomData')
                        if cd:
                            for c_idx, val in enumerate(cd):
                                is_last = (idx == len(kept_instances) - 1 and c_idx == len(cd) - 1)
                                hism.set_custom_data_value(idx, c_idx, float(val), is_last)
            actor_tags = _merged_tags(dyn_tag, _scope_tags(sublevel, m))
            if actor_tags:
                _add_actor_tags(actor, actor_tags)
            actor.set_actor_label(label)
            actor.set_folder_path(folder)
            spawned['hisms'] += 1
        else:
            actor = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot)
            assert actor is not None, f'Failed to spawn StaticMeshActor {label}'
            smc = actor.static_mesh_component
            smc.set_mobility(_ue_mobility(m, is_light=False))
            smc.set_static_mesh(mesh_obj)
            # Only the original seam asset was exported with downward-facing triangles.
            # New exports reverse the indices in S47StationSeam and have a new mesh hash.
            if (sublevel == 'Caliche_Outposts' and m['ComponentName'] == 'Station01_SeamApron'
                    and mesh_obj.get_name() == 'SM_Baked_Caliche_Outposts_e088f29f'):
                smc.set_reverse_culling(True)
            if sublevel == 'SARO_Observatory' and dyn_tag.startswith('S47SaroPart.'):
                # Keep the component visible. The room driver claims the actor at runtime.
                actor.set_actor_hidden_in_game(True)
                smc.set_editor_property('generate_overlap_events', False)
                group = {'saro:v2:exteriorArch': 'Exterior', 'SaroCorridorFinishes': 'Corridor',
                         'saro:v2:corridorDetail': 'Corridor'}.get(base_lbl, 'ControlRoom')
                folder = 'Baked/SARO/' + group
            for ms in m.get('MaterialOverrides', []):
                mat_obj = loaded_mats.get(ms.get('MaterialPath', ''))
                if mat_obj is not None:
                    smc.set_material(int(ms['SlotIndex']), mat_obj)
            smc.set_cast_shadow(bool(m.get('CastShadow', False)))
            if 'ReceivesDecals' in m:
                smc.set_receives_decals(bool(m['ReceivesDecals']))
            if not bool(m.get('bVisible', True)):
                smc.set_visibility(False)
            _apply_walker_collision(smc, m)
            actor.set_actor_scale3d(scale)
            actor_tags = _merged_tags(dyn_tag, _scope_tags(sublevel, m))
            if sublevel == 'Caliche_Outposts' and m.get('Category') == 'LandPlaces':
                key = m['ComponentName']
                actor_tags.append('S47LandPart.' + key)
                if key.startswith('S47LandShack_'):
                    actor_tags.append('S47Site.Shack')
                elif key.startswith('S47LandMineCave_'):
                    actor_tags.append('S47Site.MineCave')
            if actor_tags:
                _add_actor_tags(actor, actor_tags)
            actor.set_actor_label(label)
            actor.set_folder_path(folder)
            spawned['meshes'] += 1

    # 2. Lights
    light_class_map = {
        'Point': unreal.PointLight,
        'Spot': unreal.SpotLight,
        'Rect': unreal.RectLight,
        'Directional': unreal.DirectionalLight,
    }
    for lt in data.get('Lights', []):
        ltype = lt.get('LightType', 'Point')
        cls = light_class_map.get(ltype, unreal.PointLight)
        loc = _ue_vec(lt['Location'])
        rot = _ue_rot(lt['Rotation'])
        actor = eas.spawn_actor_from_class(cls, loc, rot)
        assert actor is not None, f'Failed to spawn light {lt.get("ComponentName", "")}'
        lc = actor.get_component_by_class(unreal.LightComponent)
        lc.set_mobility(_ue_mobility(lt, is_light=True))
        lc.set_intensity(float(lt.get('Intensity', 0.0)))
        if hasattr(lc, 'set_intensity_units'):
            lc.set_intensity_units(_ue_light_units(lt.get('IntensityUnits', 'Unitless')))
        lc.set_light_color(_ue_color(lt['LightColor']))
        lc.set_cast_shadows(bool(lt.get('CastShadows', False)))
        if hasattr(lc, 'set_attenuation_radius') and 'AttenuationRadius' in lt:
            lc.set_attenuation_radius(float(lt['AttenuationRadius']))
        if ltype == 'Spot':
            if hasattr(lc, 'set_inner_cone_angle'):
                lc.set_inner_cone_angle(float(lt.get('InnerConeAngle', 0.0)))
            if hasattr(lc, 'set_outer_cone_angle'):
                lc.set_outer_cone_angle(float(lt.get('OuterConeAngle', 44.0)))
            if hasattr(lc, 'set_source_radius'):
                lc.set_source_radius(float(lt.get('SourceRadius', 0.0)))
        elif ltype == 'Point':
            if hasattr(lc, 'set_source_radius'):
                lc.set_source_radius(float(lt.get('SourceRadius', 0.0)))
        elif ltype == 'Rect':
            if hasattr(lc, 'set_source_width'):
                lc.set_source_width(float(lt.get('SourceWidth', 64.0)))
            if hasattr(lc, 'set_source_height'):
                lc.set_source_height(float(lt.get('SourceHeight', 64.0)))
        lc.set_visibility(bool(lt.get('bVisible', True)))
        dyn_tag = lt.get('DynamicRoleTag', '')
        light_tags = _merged_tags(dyn_tag, _scope_tags(sublevel, lt))
        if light_tags:
            _add_actor_tags(actor, light_tags)
        if dyn_tag:
            ctags = list(lc.component_tags)
            dname = unreal.Name(dyn_tag)
            if dname not in ctags:
                ctags.append(dname)
                lc.set_editor_property('component_tags', ctags)
        label = _unique_label(lt.get('ComponentName') or 'BakedLight', used_labels)
        actor.set_actor_label(label)
        actor.set_folder_path(f"Lights/{lt.get('Area', area_name)}")
        spawned['lights'] += 1

    # 3. Decals
    for dc in data.get('Decals', []):
        mat_path = dc.get('DecalMaterial', '')
        mat_obj = loaded_mats.get(mat_path)
        if mat_obj is None:
            spawned['skipped_missing'] += 1
            continue
        loc = _ue_vec(dc['Location'])
        rot = _ue_rot(dc['Rotation'])
        actor = eas.spawn_actor_from_class(unreal.DecalActor, loc, rot)
        assert actor is not None, f'Failed to spawn decal {dc.get("ComponentName", "")}'
        comp = actor.decal
        comp.set_mobility(_ue_mobility(dc, is_light=False))
        comp.set_decal_material(mat_obj)
        comp.set_editor_property('decal_size', _ue_vec(dc['DecalSize']))
        if not bool(dc.get('bVisible', True)):
            comp.set_visibility(False)
        actor.set_actor_scale3d(_ue_vec(dc['Scale3D']))
        decal_tags = _merged_tags(dc.get('DynamicRoleTag', ''), _scope_tags(sublevel, dc))
        if decal_tags:
            _add_actor_tags(actor, decal_tags)
        label = _unique_label(dc.get('ComponentName') or 'BakedDecal', used_labels)
        actor.set_actor_label(label)
        actor.set_folder_path(f"Baked/{dc.get('Area', area_name)}/{dc.get('Category', 'Decals')}")
        spawned['decals'] += 1

    # 4. Anchors (ATargetPoint)
    for anc in data.get('Anchors', []):
        loc = _ue_vec(anc['Location'])
        rot = _ue_rot(anc['Rotation'])
        actor = eas.spawn_actor_from_class(unreal.TargetPoint, loc, rot)
        assert actor is not None, f'Failed to spawn anchor {anc.get("Id", "")}'
        _add_actor_tags(actor, anc.get('Tags', []))
        anc_area = anc.get('Area', area_name)
        slug = anc.get('Id', 'anchor').replace(':', '_')
        label = _unique_label(f"Anchor_{slug}_{anc.get('Kind', 'point')}", used_labels)
        actor.set_actor_label(label)
        actor.set_folder_path(f'Anchors/{anc_area}')
        spawned['anchors'] += 1

    # 5. Sentinel ATargetPoint with tag S47Baked.<Sublevel>
    sentinel_tag = f'S47Baked.{sublevel}'
    sentinel = eas.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    assert sentinel is not None, f'Failed to spawn sentinel {sentinel_tag}'
    _add_actor_tags(sentinel, [sentinel_tag])
    sentinel.set_actor_label(_unique_label(f'S47Baked_{sublevel}', used_labels))
    sentinel.set_folder_path(f'Anchors/{area_name}')

    _check_new_level(map_pkg, eas.get_all_level_actors())
    if (path.resolve() != path or path.stat().st_nlink != 1
            or hashlib.sha256(path.read_bytes()).digest() != created):
        raise RuntimeError(f'New package changed before save: {path}')
    if not les.save_current_level():
        raise RuntimeError(f'Failed to save {map_pkg}')

    return {
        'status': 'PASS',
        'mode': 'ue_bake',
        'sublevel': sublevel,
        'map_package': map_pkg,
        'sentinel_tag': sentinel_tag,
        'preserved_user_edited': 0,
        'removed_previous_managed': 0,
        'spawned': spawned,
        'missing_assets': missing_assets,
        'hism_materials': hism_mat_report,
    }


def _process_one(json_path, sublevel_override, dry_run):
    if not os.path.isfile(json_path):
        raise FileNotFoundError(f'Snapshot JSON not found: {json_path}')
    with open(json_path, 'r', encoding='utf-8') as f:
        data = json.load(f)

    stats, errors = validate_snapshot_schema(data, json_path)
    sublevel = sublevel_override or stats.get('sublevel')
    if sublevel not in CANONICAL_SUBLEVELS or sublevel != stats.get('sublevel'):
        errors.append(f'{json_path}: target must match the canonical Sublevel in the snapshot')
    if errors:
        return {
            'status': 'FAIL',
            'sublevel': sublevel,
            'input': json_path,
            'errors': errors,
            'stats': {k: v for k, v in stats.items() if not k.startswith('_')},
        }

    clean_stats = {k: v for k, v in stats.items() if not k.startswith('_')}
    if HAS_UNREAL:
        ue_res = _run_unreal_bake_or_dry_run(data, sublevel, stats, dry_run=dry_run)
        ue_res['input'] = json_path
        ue_res['stats'] = clean_stats
        return ue_res

    if not dry_run:
        raise RuntimeError('unreal module unavailable outside UE Editor; pass --dry-run for standalone validation')

    for w in stats.get('warnings', []):
        print(f'WARNING: {w}', file=sys.stderr)

    return {
        'status': 'PASS' if stats.get('transient_without_fallback', 0) == 0 else 'WARN',
        'mode': 'python_dry_run',
        'sublevel': sublevel,
        'map_package': f'/Game/Signal47/Maps/{sublevel}',
        'input': json_path,
        'stats': clean_stats,
    }


def main(argv=None):
    args = _parse_args(sys.argv[1:] if argv is None else argv)
    targets = []
    if args.all_dir:
        for name in CANONICAL_SUBLEVELS:
            cand = os.path.join(args.all_dir, f'{name}.json')
            if os.path.isfile(cand):
                targets.append((cand, name))
        if not targets:
            raise SystemExit(f'No canonical snapshot JSON files found in --all directory: {args.all_dir}')
    elif args.input:
        targets.append((args.input, args.sublevel))
    else:
        raise SystemExit('Specify --input <json> or --all <dir> (see --help)')

    if args.report:
        _new_report(args.report)
    if HAS_UNREAL and not args.dry_run and args.all_dir:
        for _, name in targets:
            _fresh_target(name)
    results = []
    any_fail = False
    for json_path, sublevel in targets:
        res = _process_one(json_path, sublevel, dry_run=args.dry_run)
        results.append(res)
        if res.get('status') == 'FAIL':
            any_fail = True

    summary = {
        'status': 'FAIL' if any_fail else 'PASS',
        'dry_run': bool(args.dry_run),
        'has_unreal': HAS_UNREAL,
        'results': results,
    }

    if args.report:
        os.makedirs(os.path.dirname(os.path.abspath(args.report)), exist_ok=True)
        with _new_report(args.report).open('x', encoding='utf-8') as f:
            json.dump(summary, f, indent=2)

    print('S47_BAKE_SUBLEVEL_RESULT', json.dumps(summary, indent=2))
    if any_fail:
        sys.exit(1)


if __name__ == '__main__':
    main()
