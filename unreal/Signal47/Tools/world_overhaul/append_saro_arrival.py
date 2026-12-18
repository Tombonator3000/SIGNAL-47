"""One-shot SARO arrival pass. Separate dry-run, append and fresh verify commandlets."""
import argparse
import json
import math
import os
from pathlib import Path
import re
import sys
import unreal as ue

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve().parent
sys.path.insert(0, str(PROJECT / 'Tools/world_overhaul'))
import append_saro_dale as dale
from append_saro_dale import records, wear, require

ORIGINAL = '40edb7e37725b979340f090874d81143f381d950634c4c045c4e275d02e44290'
REPORT = '2484a40bae6dd1df7cdb664f71852aaa7605b15491bd645b1c8fa383437b3b22'
BASE = '/Game/Signal47/Look/M_SaroHero_GroundDecal.M_SaroHero_GroundDecal'
ASSET = wear.CONTENT / 'Signal47/Look/M_SaroHero_GroundDecal.uasset'
MATERIAL = '6913afa7e6b15c35d6f05629c165fb7792133a1651873d57c8d41ef86f2196fa'
PREFIX = 'S47SaroDecal.Arrival'
KEYS = {f'{PREFIX}{group}_{i:03}' for group,n in [('Pale',37),('Ledge',2)] for i in range(n)}


def sources(snapshot):
    # Component numbers identify this exact export only. C++ names independent of other decals.
    require(wear.digest(snapshot) == wear.INVENTORY, 'wrong SARO export')
    rows = {}
    for r in json.loads(snapshot.read_bytes())['Decals']:
        d = r['DecalSize']
        if not (d['x'] == 7 or (d['x'] == 18 and round(r['Location']['z']) in (315,355,295,361))):
            continue
        pale = d['x'] == 18
        group = 'Pale' if pale else 'Ledge'
        index = int(r['ComponentName'].removeprefix('DecalComponent_')) - (718 if pale else 755)
        key = f'{PREFIX}{group}_{index:03}'
        require(key in KEYS and key not in rows and r['Area'] == 'SARO' and r['Category'] == 'Arrival'
                and r['SourceOwner'] == 'S47Web_0:S47SaroV2' and r['DecalMaterial'] == BASE
                and r['Rotation']['pitch'] == (0 if pale else -90) and r['bVisible']
                and all(v == 1 for v in r['Scale3D'].values()) and min(d.values()) > 0, key)
        rows[key] = dict(r, SourceComponent=r['ComponentName'], ComponentName=key.split('.')[-1],
                         folder='Baked/SARO/Decals/Arrival'+group, fade=.002)
    require(rows.keys() == KEYS, 'wrong arrival set')
    return rows


def prior(snapshot, old):
    previous = old['actors']
    control, office = dale.control_sources(snapshot), dale.sources(snapshot)
    require(len(previous) == 562 and old['manifest'] == control, 'control report mismatch')
    base = {k:v for k,v in previous.items() if k not in control}
    early = {k:v for k,v in base.items() if k not in office}
    older = dale.prior(snapshot, early)
    dale.assets(office)
    dale.assets(control, 3)
    def inspect_dale(subset):
        return dale.inspect(subset, early, office, older)
    return lambda editor: dale.inspect(editor, base, control, inspect_dale, dale.CONTROL)


def check(a, key):
    require(key in KEYS and isinstance(a, ue.DecalActor) and a.root_component == a.decal
            and a.get_editor_property('hidden') and not a.get_editor_property('is_editor_only_actor')
            and a.get_attach_parent_actor() is None and list(map(str, a.tags)) == [key], key)
    c = a.decal
    size = c.get_editor_property('decal_size')
    require(c.get_owner() == a and len(a.get_components_by_class(ue.DecalComponent)) == 1
            and c.get_editor_property('mobility') == ue.ComponentMobility.MOVABLE
            and not c.get_editor_property('is_editor_only') and not c.get_editor_property('hidden_in_game')
            and c.get_editor_property('visible') and c.get_decal_material()
            and c.get_decal_material().get_path_name() == BASE
            and abs(c.get_editor_property('fade_screen_size')-.002) < 1e-7
            and c.get_editor_property('sort_order') == 0, 'arrival binding ' + key)
    t = c.get_world_transform()
    require(all(math.isfinite(v) for v in wear.pose(a))
            and all(math.isfinite(v) and v > 0 for vec in (size,t.scale3d)
                    for v in (vec.x,vec.y,vec.z)), 'arrival transform ' + key)


def inspect(editor, previous, rows, inspect_old):
    prior_actors, subset = records.ExistingActors(), records.ExistingActors()
    for a in editor.get_all_level_actors():
        tags = list(map(str, a.tags))
        if any(t.casefold().startswith(PREFIX.casefold()) for t in tags):
            key, = tags
            check(a, key)
            subset.original.append(a)
        else:
            prior_actors.original.append(a)
            # Reuse the original 27-actor pass for strict source pose/size/rotation checks.
            if any(t == wear.SENTINEL or t.startswith('S47Anchor.saro.') or
                   (t.startswith('S47SaroPart.') and t.count('.') == 1) for t in tags):
                subset.original.append(a)
    require(inspect_old(prior_actors) == previous, 'old actor changed')
    actual = wear.inspect(subset, rows)
    state = {**previous, **{k:actual[k] for k in rows}}
    require(len({row['guid'] for row in state.values()}) == len(state) == 562+len(rows), 'GUID mismatch')
    return state


def main(args):
    require(args.mode in ('dry-run','append','verify') and PROJECT/'Content' == wear.CONTENT
            and re.search(r'(?i)(?:^|\s)-run=pythonscript(?:\s|$)', ue.SystemLibrary.get_command_line())
            and wear.MAP == '/Game/Signal47/Maps/SARO_Observatory', 'SARO commandlet required')
    target = wear.TARGET
    if args.production:
        require(not args.folder, 'unexpected production folder')
    else:
        require(args.folder and re.fullmatch(r'S47Arrival_[a-f0-9]{16}', args.folder), 'isolated folder required')
        target = wear.CONTENT/'Developers'/args.folder/target.name
        wear.MAP = '/Game/Developers/' + args.folder + '/SARO_Observatory'
    report, verify = args.report, args.mode == 'verify'
    require(report.suffix == '.json' and report.parent.is_dir() and report.resolve() == report
            and not report.is_relative_to(wear.CONTENT)
            and (report.is_file() and report.stat().st_nlink == 1 if verify else not os.path.lexists(report)),
            'unsafe report')
    rows = sources(args.snapshot)
    meta = dict(previous=REPORT, snapshot=wear.INVENTORY, backup=ORIGINAL, manifest=rows,
                level=wear.MAP, material=MATERIAL)
    expected = ORIGINAL
    if verify:
        saved = json.loads(report.read_bytes())
        require(saved['mode'] == 'append' and saved['saved'] != ORIGINAL
                and all(saved[k] == v for k,v in meta.items()), 'wrong append report')
        expected = saved['saved']

    def guard():
        require(all(p.resolve() == p and p.is_file() and p.stat().st_nlink == 1
                    for p in (target, wear.TARGET, args.backup))
                and not args.backup.is_relative_to(wear.CONTENT)
                and not args.backup.samefile(target) and not args.backup.samefile(wear.TARGET)
                and (args.production or (not target.samefile(wear.TARGET) and wear.digest(wear.TARGET) == ORIGINAL))
                and wear.digest(args.backup) == ORIGINAL and wear.digest(target) == expected
                and wear.digest(args.previous_report) == REPORT and wear.digest(args.snapshot) == wear.INVENTORY
                and wear.digest(ASSET) == MATERIAL and wear.digest(dale.CONFIG) == dale.PLAN
                and wear.digest(dale.FREE) == dale.MODELS, 'changed map, backup or inputs')

    guard()
    old = json.loads(args.previous_report.read_bytes())
    require(old['mode'] == 'append' and old['saved'] == ORIGINAL and old['snapshot'] == wear.INVENTORY,
            'wrong control report')
    previous = old['actors']
    inspect_old = prior(args.snapshot, old)
    material = ue.load_asset(BASE)
    require(isinstance(material, ue.Material) and material.get_path_name() == BASE, 'missing original decal')
    editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    dirty = ue.EditorLoadingAndSavingUtils.get_dirty_map_packages
    guard()
    require(not dirty() and levels.load_level('/Engine/Maps/Entry') and not dirty()
            and levels.load_level(wear.MAP) and not dirty(), 'dirty or unloadable level')
    hard = set(old['prior_hard'])
    require(len(hard) == 110 and BASE.split('.')[0] not in hard, 'unexpected hard dependency baseline')
    if verify:
        hard.add(BASE.split('.')[0])
    dale.check_dependencies(old['manifest'], sorted(hard))
    dale.check_dependencies(dale.sources(args.snapshot))
    if not verify:
        inspect(editor, previous, {}, inspect_old)
        for key,row in sorted(rows.items()):
            wear.add(editor, key, row, material)
    actors = inspect(editor, previous, rows, inspect_old)
    guard()
    if verify:
        require(actors == saved['actors'] and not dirty(), 'changed on reopening')
    else:
        with report.open('x', encoding='utf-8') as out:
            if args.mode == 'append':
                guard()
                require([p.get_name() for p in dirty()] == [wear.MAP]
                        and levels.save_current_level() and not dirty(), 'arrival save failed')
                expected = wear.digest(target)
                require(expected != ORIGINAL, 'unchanged level')
                guard()
            json.dump(dict(meta, mode=args.mode, saved=expected, actors=actors), out, allow_nan=False)
    ue.log(f'S47 SARO Arrival {args.mode} PASS {len(actors)} actors, {len(previous)} preserved, {len(rows)} decals')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=('dry-run','append','verify'))
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument('--folder')
    target.add_argument('--production', action='store_true')
    for arg in ('snapshot','backup','previous-report','report'):
        parser.add_argument('--'+arg, required=True, type=Path)
    main(parser.parse_args())
