"""COOK-USED-20261122 (refactor slice 2), part 2 of 3: the editor's asset-registry walk from the string roots.

An editor Python script for the pythonscript commandlet. It runs in the MAIN COPY's project (its Content holds the bought and
free assets; the sparse worktree has none), reads nothing but the asset registry and the files on disk, and saves no package.

Run it (Claude; the engine must be free: q.py waits for it):

  W=<worktree>/unreal/Signal47/Tools/cookused     # e.g. ~/scratch-bm/wt-ai/unreal/Signal47/Tools/cookused
  S47_COOKUSED_ROOTS=$W/out/roots.json S47_COOKUSED_OUT=$W/out/needed.json \\
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py \\
    ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd ~/SIGNAL-47/unreal/Signal47/Signal47.uproject \\
      -run=pythonscript -script=$W/walk_deps.py -abslog=$W/out/walk_deps.log -unattended -nullrhi -nosplash -NoSound
  grep -E 'S47COOKUSED' $W/out/walk_deps.log     # ends in "S47COOKUSED PASS walk_deps: ..." (or FAIL with a Traceback)

What it does:
  1. the asset registry, scanned in full (search_all_assets(True), wait_for_completion);
  2. the seeds: every root of roots.json (code_roots.py: packages, folders, name prefixes; editor-only roots left out) plus
     every package in the other always-cook folders, MapsToCook and the primary-asset AlwaysCook folders (not the
     /Game/Licensed and /Game/Free rules this slice replaces; DirectoriesToNeverCook left out);
  3. a walk over their hard and soft package dependencies, game ones only (the cooker does not cook editor-only ones;
     S47_COOKUSED_EDITOR_ONLY=1 follows those too), recursively, stopping at /Script and the never-cook folders;
  4. needed.json: every /Game/Licensed and /Game/Free package (registry and disk), its size on disk (the main copy's
     Content), whether the walk reaches it, as a root or through which package, grouped by folder, and the references
     among all of them (the graph propose.py uses to count what a folder rule cooks beyond the needed set).

needed.json names bought packages one by one: it stays out of Git (out/.gitignore). propose.py (part 3) reads it.
Env: S47_COOKUSED_ROOTS, S47_COOKUSED_OUT, S47_COOKUSED_EDITOR_ONLY=1, S47_COOKUSED_CONTENT (sizes; default the project's).
"""
import json
import os
import sys
import time
import traceback
from pathlib import Path

import unreal

SPLIT = ('/Game/Licensed', '/Game/Free')
PKG_EXT = ('uasset', 'umap')
TAG = 'S47COOKUSED'


def here():
    if os.environ.get('S47_COOKUSED_DIR'):
        return Path(os.environ['S47_COOKUSED_DIR'])
    f = globals().get('__file__') or (sys.argv[0] if sys.argv and sys.argv[0] else '')
    return Path(f).resolve().parent if f else Path.cwd()


def say(msg):
    unreal.log('%s %s' % (TAG, msg))
    print('%s %s' % (TAG, msg))


def under(path, d):
    return path == d or path.startswith(d.rstrip('/') + '/')


def in_split(path):
    """Under /Game/Licensed or /Game/Free on a folder boundary (/Game/FreeformTerrain is not /Game/Free)."""
    return any(path == t or path.startswith(t + '/') for t in SPLIT)


def package_sizes(content, top):
    """{package: bytes} for every .uasset/.umap under content/<top> (with its .uexp/.ubulk/... siblings)."""
    sizes = {}
    base = content / top
    if not base.is_dir():
        return sizes
    for dirpath, _dirnames, filenames in os.walk(base):
        groups = {}
        for f in filenames:
            stem, dot, ext = f.partition('.')
            if dot:
                groups.setdefault(stem, []).append((ext, f))
        for stem, items in groups.items():
            if not any(e in PKG_EXT for e, _ in items):
                continue
            total = 0
            for _e, f in items:
                try:
                    total += os.path.getsize(os.path.join(dirpath, f))
                except OSError:
                    pass
            rel = os.path.relpath(os.path.join(dirpath, stem), content).replace(os.sep, '/')
            sizes['/Game/' + rel] = total
    return sizes


def options(editor_only):
    o = unreal.AssetRegistryDependencyOptions()
    want = {'include_soft_package_references': True, 'include_hard_package_references': True,
            'include_game_package_references': True, 'include_editor_only_package_references': bool(editor_only),
            'include_searchable_names': False, 'include_soft_management_references': False,
            'include_hard_management_references': False}
    for k, v in want.items():
        try:
            setattr(o, k, v)
        except Exception:
            o.set_editor_property(k, v)
    return o


class Registry:
    def __init__(self):
        self.ar = unreal.AssetRegistryHelpers.get_asset_registry()
        t = time.time()
        self.ar.search_all_assets(True)
        self.ar.wait_for_completion()
        say('asset registry scanned in %.1f s' % (time.time() - t))

    def packages_in(self, path, recursive=True):
        found = self.ar.get_assets_by_path(path.rstrip('/'), recursive=recursive) or []
        return {str(a.package_name) for a in found}

    def has(self, pkg):
        return bool(self.ar.get_assets_by_package_name(pkg) or [])

    def deps(self, pkg, opts):
        return [str(d) for d in (self.ar.get_dependencies(pkg, opts) or [])]


def main():
    t0 = time.time()
    base = here()
    roots_file = Path(os.environ.get('S47_COOKUSED_ROOTS') or base / 'out' / 'roots.json')
    out_file = Path(os.environ.get('S47_COOKUSED_OUT') or base / 'out' / 'needed.json')
    editor_only = os.environ.get('S47_COOKUSED_EDITOR_ONLY') == '1'
    content = Path(os.environ.get('S47_COOKUSED_CONTENT') or
                   unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    say('roots %s -> %s; content %s; editor-only references %s' % (roots_file, out_file, content, 'followed' if editor_only else 'not followed'))
    roots = json.loads(roots_file.read_text())
    rules = roots['cook_rules']
    never = [p.rstrip('/') for p in rules.get('never_cook', [])]
    replaced = set(rules.get('replaced', []))
    reg = Registry()
    opts = options(editor_only)

    # every Licensed/Free package: the registry's and the disk's
    inv_disk = {}
    for top in SPLIT:
        inv_disk.update(package_sizes(content, top[len('/Game/'):]))
    inv_reg = set()
    for top in SPLIT:
        inv_reg |= reg.packages_in(top, True)
    inventory = set(inv_disk) | inv_reg
    by_dir = {}
    for p in inventory:
        d, n = p.rsplit('/', 1)
        by_dir.setdefault(d, set()).add(n)

    def match(r):
        """The packages a root of roots.json names (as code_roots.match_root, the registry's listing outside the split)."""
        path = r['path'].rstrip('/')
        if r['kind'] == 'package':
            return {path} if (path in inventory or reg.has(path)) else set()
        if in_split(path):
            pool = {dd + '/' + n for dd, ns in by_dir.items() if (under(dd, path) if r['recursive'] else dd == path) for n in ns}
        else:
            pool = reg.packages_in(path, r['recursive'])
        out = set()
        for p in pool:
            rel = p[len(path) + 1:]
            if (r['recursive'] or '/' not in rel) and rel.startswith(r.get('name_prefix') or ''):
                out.add(p)
        return out

    seeds, seed_of, unresolved, editor_skipped = set(), {}, [], 0
    for r in roots['roots']:
        if r.get('editor_only'):
            editor_skipped += 1
            continue
        hit = match(r)
        if not hit:
            unresolved.append({'path': r['path'], 'kind': r['kind'], 'name_prefix': r.get('name_prefix', ''),
                               'sources': r.get('sources', [])[:3]})
        for p in hit:
            seeds.add(p)
            seed_of.setdefault(p, 'root:' + r['path'] + (('*' + r['name_prefix']) if r.get('name_prefix') else ''))
    n_root_seeds = len(seeds)
    rule_seeds = 0
    for key in ('always_cook', 'primary_asset_always_cook'):
        for d in rules.get(key, []):
            if d in replaced or in_split(d) or d.startswith('/Engine'):
                continue
            for p in reg.packages_in(d, True):
                if not any(under(p, n) for n in never) and p not in seeds:
                    seeds.add(p)
                    seed_of[p] = 'rule:' + d
                    rule_seeds += 1
    for m in rules.get('maps_to_cook', []):
        pkg = m.split('.')[0]
        if not pkg.startswith('/Engine') and pkg not in seeds:
            seeds.add(pkg)
            seed_of[pkg] = 'map:' + m
            rule_seeds += 1
    say('%d seeds: %d from %d roots (%d roots name nothing here, %d editor-only left out), %d from the other cook rules'
        % (len(seeds), n_root_seeds, len(roots['roots']), len(unresolved), editor_skipped, rule_seeds))

    # the walk
    parent = {p: None for p in seeds}
    todo = sorted(seeds)
    visited = 0
    t = time.time()
    while todo:
        p = todo.pop()
        visited += 1
        for d in reg.deps(p, opts):
            if d.startswith('/Script/') or d in parent or any(under(d, n) for n in never):
                continue
            parent[d] = p
            todo.append(d)
        if visited % 2000 == 0:
            say('walked %d packages, %d reached, %.0f s' % (visited, len(parent), time.time() - t))
    reached = set(parent)
    say('walk done: %d packages visited in %.1f s' % (visited, time.time() - t))

    # the references among the Licensed/Free packages themselves, for every one of them (needed or not): propose.py counts
    # what a folder rule cooks beyond the needed set, references included
    graph = {}
    for p in sorted(inventory):
        ds = sorted({d for d in reg.deps(p, opts) if in_split(d) and d != p})
        if ds:
            graph[p] = ds
    say('graph: %d of %d Licensed/Free packages reference others in the two folders' % (len(graph), len(inventory)))

    def seed_root(p):
        q, hops = p, 0
        while parent.get(q) is not None and hops < 64:
            q, hops = parent[q], hops + 1
        return seed_of.get(q, q)

    sizes = {p: inv_disk.get(p, 0) for p in inventory}
    needed = {}
    for p in sorted(reached):
        if in_split(p):
            needed[p] = {'root': p in seeds and seed_of.get(p, '').startswith('root:'), 'via': parent[p],
                         'seed': seed_root(p), 'bytes': sizes.get(p, 0), 'on_disk': p in inv_disk,
                         'in_registry': p in inv_reg}
    dirs = {}
    for p in sorted(inventory):
        d = p.rsplit('/', 1)[0]
        rec = dirs.setdefault(d, {'packages': 0, 'bytes': 0, 'needed': 0, 'needed_bytes': 0, 'roots': 0})
        rec['packages'] += 1
        rec['bytes'] += sizes.get(p, 0)
        if p in needed:
            rec['needed'] += 1
            rec['needed_bytes'] += sizes.get(p, 0)
            rec['roots'] += 1 if needed[p]['root'] else 0
    tops = {}
    for top in SPLIT:
        ps = [p for p in inventory if under(p, top)]
        ns = [p for p in ps if p in needed]
        packs = {}
        for p in ps:
            k = p[len(top) + 1:].split('/', 1)[0]
            rec = packs.setdefault(k, {'packages': 0, 'bytes': 0, 'needed': 0, 'needed_bytes': 0})
            rec['packages'] += 1
            rec['bytes'] += sizes.get(p, 0)
            if p in needed:
                rec['needed'] += 1
                rec['needed_bytes'] += sizes.get(p, 0)
        tops[top] = {'packages': len(ps), 'bytes': sum(sizes.get(p, 0) for p in ps), 'needed': len(ns),
                     'needed_bytes': sum(sizes.get(p, 0) for p in ns), 'packs': dict(sorted(packs.items()))}
    out = {
        '_doc': 'COOK-USED-20261122 part 2 (Tools/cookused/walk_deps.py, editor): the /Game/Licensed and /Game/Free packages '
                'the cook needs: reached from the string roots (roots.json) and the other cook rules over hard and soft game '
                'dependencies. Names bought packages: never commit this file. propose.py reads it.',
        'status': 'PASS',
        'generated_at': time.strftime('%Y-%m-%dT%H:%M:%S%z'),
        'engine': unreal.SystemLibrary.get_engine_version(),
        'project': unreal.Paths.convert_relative_path_to_full(unreal.Paths.get_project_file_path()),
        'content_dir': str(content),
        'roots_file': str(roots_file),
        'roots_git': roots.get('git', {}),
        'options': {'editor_only': editor_only, 'soft': True, 'hard': True},
        'counts': {'seeds': len(seeds), 'root_seeds': n_root_seeds, 'rule_seeds': rule_seeds, 'visited': visited,
                   'reached': len(reached), 'inventory': len(inventory), 'needed': len(needed),
                   'unresolved_roots': len(unresolved), 'on_disk_not_in_registry': len(set(inv_disk) - inv_reg),
                   'in_registry_not_on_disk': len(inv_reg - set(inv_disk)), 'seconds': round(time.time() - t0, 1)},
        'unresolved_roots': unresolved,
        'on_disk_not_in_registry': sorted(set(inv_disk) - inv_reg)[:200],
        'tops': tops,
        'dirs': dirs,
        'inventory': {p: sizes.get(p, 0) for p in sorted(inventory)},
        'needed': needed,
        'graph': graph,
    }
    out_file.parent.mkdir(parents=True, exist_ok=True)
    tmp = out_file.with_suffix('.tmp')
    tmp.write_text(json.dumps(out, indent=1) + '\n')
    tmp.replace(out_file)
    for top, rec in tops.items():
        say('%s: %d of %d packages needed, %.2f of %.2f GB on disk' % (top, rec['needed'], rec['packages'],
                                                                     rec['needed_bytes'] / 1e9, rec['bytes'] / 1e9))
    say('PASS walk_deps: %d needed of %d Licensed/Free packages, %d unresolved roots, %.0f s -> %s'
        % (len(needed), len(inventory), len(unresolved), time.time() - t0, out_file))


try:
    main()
except Exception:
    for line in traceback.format_exc().splitlines():
        unreal.log_error('%s %s' % (TAG, line))
        print('%s %s' % (TAG, line))
    say('FAIL walk_deps (see the Traceback above); needed.json not written')
    raise
