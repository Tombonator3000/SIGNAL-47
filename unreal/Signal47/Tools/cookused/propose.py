#!/usr/bin/env python3
"""COOK-USED-20261122 (refactor slice 2), part 3 of 3: the cook rules that replace the whole-folder /Game/Licensed and /Game/Free.

  propose.py [--needed out/needed.json] [--roots out/roots.json]        the proposal (default subcommand)
             [--min-fraction 0.75] [--small-mb 8] [--cooked DIR] [--doc FILE | --no-doc]
      Reads needed.json (walk_deps.py, the editor's walk: authoritative) or, with --needed out/roots.json, the static
      pre-walk of code_roots.py (PREVIEW: an estimate, never for DefaultGame.ini). Picks folder rules:
        * every folder that holds a root (a package the game loads by a string, a folder or name prefix it loads from)
          gets a rule, since +DirectoriesToAlwaysCook is recursive the rule covers what lies below it;
        * a folder is kept whole when at least --min-fraction of it (cooked bytes) is needed, or what it would cook
          unneeded is at most --small-mb; else its subfolders are looked at one by one;
        * a needed package outside every rule is cooked as a reference of what needs it (the cooker follows hard and soft
          references), so it needs no rule of its own;
        * every /Game path the S47CookCoverage tables name (Config/Props/*.json, the patch tables, a trim's cut mesh) lies
          under a rule, on disk or not (the self-test fails otherwise; checked here before anything is written).
      Writes out/proposal.json, out/DefaultGame.block.ini (the lines to add), out/DefaultGame.proposed.ini (the whole file
      as it would be: Config/DefaultGame.ini is NOT edited), out/DefaultGame.ini.diff, and the generated part of
      Docs/Research/Refactor/COOK_USED_20261122.md (between the cookused:generated markers).
  propose.py check-cook [--cooked <main copy>/unreal/Signal47/Saved/Cooked/Linux/Signal47/Content] [--needed out/needed.json]
      After the cook with the new rules: every needed package and every root on disk is in the cooked output (FAIL
      otherwise), and what the cook left out, against the last full cook recorded in roots.json.
  propose.py compare-logs OLD.log NEW.log
      The packaged game's logs before and after (the candidate smoke, the self-test, the journey): SkipPackage, "Failed
      to load" and "Couldn't find file for package" under /Game/Licensed and /Game/Free (FAIL when the new log has one the
      old has not), and the S47 lines whose counts changed ("%d of the 8 ... in this build": a load-if-present asset that a
      DoesPackageExist guard now quietly misses).
Standard library only.
"""
import argparse
import difflib
import json
import os
import re
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parent.parent
REPO = PROJECT.parent.parent
DOC = REPO / 'Docs' / 'Research' / 'Refactor' / 'COOK_USED_20261122.md'
SPLIT = ('/Game/Licensed', '/Game/Free')
PKG_EXT = ('uasset', 'umap')
BEGIN, END = '<!-- cookused:generated:begin -->', '<!-- cookused:generated:end -->'
RULE_RE = re.compile(r'^\s*\+DirectoriesToAlwaysCook=\(Path="([^"]+)"\)\s*$')


def under(path, d):
    return path == d or path.startswith(d.rstrip('/') + '/')


def in_split(path):
    """Under /Game/Licensed or /Game/Free on a folder boundary (/Game/FreeformTerrain is not /Game/Free)."""
    return any(path == t or path.startswith(t + '/') for t in SPLIT)


def parent(p):
    return p.rsplit('/', 1)[0]


def mb(b):
    return b / 1e6


def gb(b):
    return b / 1e9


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


def default_cooked(roots):
    c = Path(os.path.expanduser(roots.get('content_dir', '')))
    return c.parent / 'Saved' / 'Cooked' / 'Linux' / 'Signal47' / 'Content' if c else None


# ---------------------------------------------------------------- inputs

class Pkgs:
    """Every /Game/Licensed and /Game/Free package: size on disk, cooked size (the last full cook), whether the cook needs it,
    whether it is a root, and what it references inside the two folders."""

    def __init__(self, inv, cooked, needed, roots, graph, mode, src, has_graph):
        self.inv, self.cooked, self.needed, self.roots, self.graph = inv, cooked, needed, roots, graph
        self.mode, self.src, self.has_graph = mode, src, has_graph
        self.has_cooked = any(cooked.values())
        self.w = cooked if self.has_cooked else inv           # the weight a choice is made by
        self._closure = {}

    def closure(self, pkgs):
        """pkgs and everything they reference inside the two folders (what cooking them cooks)."""
        out, todo = set(pkgs), list(pkgs)
        while todo:
            for q in self.graph.get(todo.pop(), ()):
                if q not in out:
                    out.add(q)
                    todo.append(q)
        return out

    def sums(self, pkgs):
        return [len(pkgs), sum(self.inv.get(p, 0) for p in pkgs), sum(self.cooked.get(p, 0) for p in pkgs)]


def load_inputs(needed_path, roots, cooked_dir):
    j = json.loads(Path(needed_path).read_text())
    content = Path(os.path.expanduser(roots.get('content_dir', '')))
    cooked = {}
    if cooked_dir and cooked_dir.is_dir():
        for top in SPLIT:
            cooked.update(package_sizes(cooked_dir, top[len('/Game/'):]))
    if 'needed' in j and 'inventory' in j:
        if j.get('status') != 'PASS':
            raise SystemExit('FAIL: %s is not a PASS walk (status %r)' % (needed_path, j.get('status')))
        needed = set(j['needed'])
        root_pkgs = {p for p, r in j['needed'].items() if r.get('root')}
        graph = j.get('graph') or {}
        return Pkgs(dict(j['inventory']), cooked, needed, root_pkgs, graph, 'engine', j, bool(graph))
    if 'scale' in j and 'roots' in j:
        # PREVIEW: the same walk on the package headers (code_roots.py's static pre-walk), done here per package
        sys.path.insert(0, str(HERE))
        import code_roots as cr
        inv = {}
        for top in SPLIT:
            inv.update(cr.package_sizes(content, top[len('/Game/'):]))
        by_dir = {}
        for p in inv:
            by_dir.setdefault(parent(p), set()).add(p.rsplit('/', 1)[1])
        root_pkgs = set()
        for r in j['roots']:
            if not r.get('editor_only') and in_split(r['path']):
                root_pkgs |= cr.match_root(r, by_dir, inv)
        graph = {}
        for p in inv:
            ds = sorted(q for q in cr.header_refs(content, p) if q in inv and q != p)
            if ds:
                graph[p] = ds
        pk = Pkgs(inv, cooked, set(), root_pkgs, graph, 'preview', j, True)
        pk.needed = pk.closure(root_pkgs)
        return pk
    raise SystemExit('FAIL: %s is neither needed.json (walk_deps.py) nor roots.json (code_roots.py)' % needed_path)


def requirements(roots):
    """{folder: [root, ...]} that must lie under a rule, and the roots that need none (not on disk, no table names them)."""
    req, skipped = {}, []
    for r in roots['roots']:
        if r.get('editor_only') or not in_split(r['path']):
            continue
        if not r.get('exists') and not r.get('cook_coverage_named'):
            skipped.append(r)
            continue
        d = parent(r['path']) if r['kind'] == 'package' else r['path'].rstrip('/')
        req.setdefault(d, []).append(r)
    return req, skipped


# ---------------------------------------------------------------- the choice

class Tree:
    """The folders under the two tops, each with the packages that lie directly in it."""

    def __init__(self, pk):
        self.pk = pk
        self.direct, self.children, self.nodes = {}, {}, set()
        for p in pk.inv:
            self.direct.setdefault(parent(p), set()).add(p)
        for d in list(self.direct):
            self.add(d)
        self._all, self._cost = {}, {}

    def add(self, d):
        while d not in self.nodes and in_split(d):
            self.nodes.add(d)
            if d in SPLIT:
                break
            self.children.setdefault(parent(d), set()).add(d)
            d = parent(d)

    def packages(self, d):
        """Every package under d."""
        if d not in self._all:
            s = set(self.direct.get(d, ()))
            for c in self.children.get(d, ()):
                s |= self.packages(c)
            self._all[d] = s
        return self._all[d]

    def cost(self, d):
        """(weight of what a rule on d cooks, references included; the part of it the cook needs anyway)."""
        if d not in self._cost:
            c = self.pk.closure(self.packages(d))
            self._cost[d] = (sum(self.pk.w.get(p, 0) for p in c), sum(self.pk.w.get(p, 0) for p in c & self.pk.needed))
        return self._cost[d]


def choose(tree, req, min_fraction, small):
    has_req = {}

    def needs(d):
        if d not in has_req:
            has_req[d] = d in req or any(needs(c) for c in tree.children.get(d, ()))
        return has_req[d]

    def pick(d, top):
        if not needs(d):
            return []
        if d in req and not top:
            return [(d, 'holds a root')]
        w, nw = tree.cost(d)
        # the top (/Game/Licensed, /Game/Free) is never kept whole: that is the rule this slice replaces
        if not top and (w == 0 or nw / w >= min_fraction):
            return [(d, 'kept whole: %.0f%% of what it cooks is needed' % (100.0 * nw / w if w else 100))]
        if not top and w - nw <= small:
            return [(d, 'kept whole: it cooks only %.1f MB more than needed' % mb(w - nw))]
        out = []
        for c in sorted(tree.children.get(d, ())):
            out += pick(c, False)
        if d in req:                        # a root right in the top folder: only the whole top covers it
            return [(d, 'holds a root')]
        return out

    rules = []
    for top in SPLIT:
        tree.add(top)
        rules += pick(top, True)
    return rules


# ---------------------------------------------------------------- the ini

def ini_edit(ini_text, roots, block_lines):
    """The proposed DefaultGame.ini: the first replaced rule (/Game/Licensed) becomes the block, the other replaced rules
    and the comment lines right above them go. Returns (text, removed line numbers)."""
    replaced = set(roots['cook_rules'].get('replaced', []))
    removed, inserted, keep = [], False, []
    for n, line in enumerate(ini_text.splitlines(keepends=True), 1):
        m = RULE_RE.match(line)
        if m and m.group(1) in replaced:
            while keep and keep[-1][0] and keep[-1][1].lstrip().startswith(';'):
                removed.append(keep.pop()[0])       # the comment lines that describe this rule
            removed.append(n)
            if not inserted:
                keep.append((0, ''.join(block_lines)))
                inserted = True
            continue
        keep.append((n, line))
    return ''.join(t for _n, t in keep), sorted(removed)


def block(rules, tree, pk):
    label = 'cooked' if pk.has_cooked else 'on disk'
    head = ['; COOK-USED-20261122 (refactor slice 2, Tools/cookused): /Game/Licensed and /Game/Free are no longer cooked whole. These\n',
            '; are the folders the game loads from by a path string (code_roots.py: Source, Config and the data files it reads);\n',
            '; what their assets reference elsewhere in the two folders is cooked as a reference (walk_deps.py: the editor walk).\n',
            '; A new folder named by code or a data file needs a line here (python3 Tools/cookused/code_roots.py, walk_deps.py,\n',
            '; propose.py); S47CookCoverage fails for a table path without one.\n']
    body = []
    for d, why in rules:
        ps = tree.packages(d)
        w, nw = tree.cost(d)
        body.append('; %s: %d of %d packages needed; cooks %.0f MB %s with references, %.0f MB of it not needed; %s\n'
                    % (d, len(ps & pk.needed), len(ps), mb(w), label, mb(w - nw), why))
        body.append('+DirectoriesToAlwaysCook=(Path="%s")\n' % d)
    return head + body


# ---------------------------------------------------------------- S47CookCoverage, as the C++ reads it

def cook_coverage(ini_text, roots):
    """S47CookCoverage::SelfTest's rule check on an ini text (S47CookCoverage.cpp): every /Game string value of
    Config/Props/*.json and of the four patch tables, the patch tables' unhidden meshes, and a prop trim's cut meshes that
    are here, lie under one of the +DirectoriesToAlwaysCook rules. Returns (named count, rules count, uncovered list)."""
    sys.path.insert(0, str(HERE))
    import code_roots as cr
    content = Path(os.path.expanduser(roots.get('content_dir', '')))
    repo = cr.Repo(PROJECT, content)
    disk = cr.Disk(content, repo.tracked)
    rules = []
    for line in ini_text.splitlines():
        m = RULE_RE.match(line.strip())
        if m and m.group(1) not in rules:
            rules.append(m.group(1))

    def pkg(path):
        return path.split('.', 1)[0] if '.' in path.rsplit('/', 1)[-1] else path

    def paths_of(v, out):
        if isinstance(v, str):
            if v.startswith('/Game/') and ' ' not in v:
                out.add(v)
        elif isinstance(v, list):
            for x in v:
                paths_of(x, out)
        elif isinstance(v, dict):
            for x in v.values():
                paths_of(x, out)
    named, trims = set(), []
    for f in sorted((PROJECT / 'Config' / 'Props').glob('*.json')):
        j = json.loads(f.read_text())
        paths_of(j, named)
        for prop in j.get('props', []) if isinstance(j.get('props'), list) else []:
            if isinstance(prop, dict) and prop.get('trim'):
                trims.append(prop['trim'])
    for table in ('Content/TownBuildings/town-patches.json', 'Content/TownBuildings/room-patches.json',
                  'Content/CalicheStreet/street-patches.json', 'Content/CalicheHomes/assembly.json'):
        data, _src = repo.read(table)
        if not data:
            continue
        j = json.loads(data.decode('utf-8', errors='replace'))
        paths_of(j, named)
        for row in (j.get('meshes') or {}).values() if isinstance(j.get('meshes'), dict) else []:
            if isinstance(row, dict) and not row.get('hidden') and row.get('asset'):
                named.add(row['asset'])
    data, _src = repo.read(cr.FREE_MANIFEST)
    if data and trims:
        free = json.loads(data.decode('utf-8', errors='replace'))
        for t in trims:
            for row in ((free.get('trims') or {}).get(t) or {}).get('meshes', {}).values():
                if isinstance(row, dict) and not row.get('hidden') and row.get('asset') and disk.is_package(pkg(row['asset'])):
                    named.add(row['asset'])
    uncovered = sorted(p for p in named if not any(pkg(p) == r or pkg(p).startswith(r + '/') for r in rules))
    return len(named), len(rules), uncovered


# ---------------------------------------------------------------- propose

def cmd_propose(a):
    roots = json.loads(Path(a.roots).read_text())
    cooked_dir = Path(a.cooked) if a.cooked else default_cooked(roots)
    pk = load_inputs(a.needed, roots, cooked_dir)
    tree = Tree(pk)
    req, skipped = requirements(roots)
    for d in req:
        tree.add(d)
    rules = choose(tree, req, a.min_fraction, a.small_mb * 1e6)
    rule_dirs = [d for d, _ in rules]

    def covered(path):
        return any(under(path, r) for r in rule_dirs)

    under_rules = {p for p in pk.inv if covered(parent(p))}
    after = pk.closure(pk.needed | under_rules)
    sets = {'before': set(pk.inv), 'after': after, 'saving': set(pk.inv) - after, 'waste': after - pk.needed,
            'by_reference': pk.needed - under_rules, 'needed': pk.needed}
    tot = {k: pk.sums(v) for k, v in sets.items()}
    per_top = {t: {k: pk.sums({p for p in v if under(p, t)}) for k, v in sets.items()} for t in SPLIT}
    packs = {}
    for p in pk.inv:
        top = next(t for t in SPLIT if under(p, t))
        packs.setdefault('%s/%s' % (top, p[len(top) + 1:].split('/', 1)[0]), set()).add(p)
    per_pack = {k: {s: pk.sums(ps & v) for s, v in sets.items()} for k, ps in sorted(packs.items())}

    # checks before anything is written
    problems = []
    for d, rs in sorted(req.items()):
        if not covered(d):
            problems.append('a folder with a root has no rule: %s (%s)' % (d, rs[0]['sources'][0]))
    for r in roots['roots']:
        if r.get('cook_coverage_named') and in_split(r['path']) and not r.get('editor_only'):
            if not covered(parent(r['path']) if r['kind'] == 'package' else r['path'].rstrip('/')):
                problems.append('S47CookCoverage would fail: %s (named by %s) has no rule' % (r['path'], r['sources'][0]))
    missing_roots = sorted(p for p in pk.roots if p not in after)
    if missing_roots:
        problems.append('%d root packages would not be cooked, e.g. %s' % (len(missing_roots), missing_roots[0]))
    if pk.mode == 'engine' and not pk.has_graph:
        problems.append('needed.json has no graph (an older walk_deps.py): what the rules cook beyond the needed set is not counted')

    ini_text = Path(a.ini).read_text()
    blines = block(rules, tree, pk)
    if pk.mode == 'preview':
        blines = ['; PREVIEW from the static header walk (code_roots.py), NOT for this file: run walk_deps.py and propose.py again.\n'] + blines
    proposed, removed = ini_edit(ini_text, roots, blines)
    new_rules = [m.group(1) for m in (RULE_RE.match(l) for l in proposed.splitlines()) if m]   # as S47CookCoverage reads them
    for p in SPLIT:
        if p in new_rules:
            problems.append('the proposed file still cooks %s whole' % p)
    n_named, n_rules, uncovered = cook_coverage(proposed, roots)
    coverage = 'S47CookCoverage on the proposed file: %d /Game paths named by the tables, %d rules, %d uncovered' % (
        n_named, n_rules, len(uncovered))
    if uncovered:
        problems.append('%s: %s' % (coverage, ', '.join(uncovered[:8])))
    n0, r0, u0 = cook_coverage(ini_text, roots)
    if u0:
        problems.append('S47CookCoverage fails on today\'s file already (%d uncovered: %s): mend that first' % (len(u0), ', '.join(u0[:4])))
    other_rules = [p for p in roots['cook_rules']['always_cook'] if p not in roots['cook_rules'].get('replaced', [])]
    lost = [p for p in other_rules if p not in new_rules]
    if lost:
        problems.append('the proposed file lost rules it should keep: %s' % ', '.join(lost))
    status = 'FAIL' if problems else 'PASS'

    out = Path(a.out_dir)
    out.mkdir(parents=True, exist_ok=True)
    (out / 'DefaultGame.block.ini').write_text(''.join(blines))
    (out / 'DefaultGame.proposed.ini').write_text(proposed)
    (out / 'DefaultGame.ini.diff').write_text(''.join(difflib.unified_diff(
        ini_text.splitlines(keepends=True), proposed.splitlines(keepends=True),
        'a/unreal/Signal47/Config/DefaultGame.ini', 'b/unreal/Signal47/Config/DefaultGame.ini')))
    i = 2 if pk.has_cooked else 1
    result = {
        '_doc': 'COOK-USED-20261122 part 3 (Tools/cookused/propose.py): the proposed cook rules for /Game/Licensed and /Game/Free. '
                'Sums are [packages, bytes on disk, cooked bytes in the last full cook]; after = what the rules cook whole plus '
                'the needed packages, with everything they reference.',
        'status': status, 'mode': pk.mode, 'generated_at': time.strftime('%Y-%m-%dT%H:%M:%S%z'),
        'inputs': {'needed': str(a.needed), 'roots': str(a.roots), 'roots_git': roots.get('git'),
                   'walk': {k: pk.src.get(k) for k in ('generated_at', 'engine', 'counts', 'options')} if pk.mode == 'engine' else None,
                   'cooked_dir': str(cooked_dir) if pk.has_cooked else None, 'weight': 'cooked' if pk.has_cooked else 'on disk'},
        'settings': {'min_fraction': a.min_fraction, 'small_mb': a.small_mb},
        'problems': problems,
        'cook_coverage': coverage,
        'cook_coverage_counts': [n_named, n_rules, len(uncovered)],
        'rules': [{'path': d, 'why': why, 'packages': len(tree.packages(d)), 'needed': len(tree.packages(d) & pk.needed),
                   'cooks_weight': tree.cost(d)[0], 'not_needed_weight': tree.cost(d)[0] - tree.cost(d)[1],
                   'roots': len(req.get(d, []))} for d, why in rules],
        'totals': tot, 'per_top': per_top, 'per_pack': per_pack,
        'removed_ini_lines': removed,
        'roots_without_rule': [{'path': r['path'], 'source': r['sources'][0]} for r in skipped],
    }
    (out / 'proposal.json').write_text(json.dumps(result, indent=1) + '\n')
    if not a.no_doc:
        write_doc(Path(a.doc), result, blines, i)
    print('propose: %s (%s): %d rules; %s: before %.2f GB, after %.2f GB, saving %.2f GB (%.0f%%); of the after, %.2f GB is '
          'not needed (cooked only because a rule covers it or what it references); %.2f GB is needed outside the rules '
          '(cooked as references)' % (status, pk.mode, len(rules), result['inputs']['weight'], gb(tot['before'][i]),
                                       gb(tot['after'][i]), gb(tot['saving'][i]), 100.0 * tot['saving'][i] / max(1, tot['before'][i]),
                                       gb(tot['waste'][i]), gb(tot['by_reference'][i])))
    print('  ' + coverage)
    for p in problems:
        print('  FAIL: ' + p)
    print('  wrote %s (proposal.json, DefaultGame.block.ini, DefaultGame.proposed.ini, DefaultGame.ini.diff)%s'
          % (out, '' if a.no_doc else ' and ' + str(a.doc)))
    return 0 if status == 'PASS' else 1


def write_doc(doc, res, blines, i):
    """The generated part of the proposal document (Norwegian, like the rest of Docs), between the cookused markers."""
    def gb(b):
        return ('%.2f' % (b / 1e9)).replace('.', ',')

    def mb(b):
        return '%.0f' % (b / 1e6)
    L = []
    mode = res['mode']
    no = {'cooked': 'kokte bytes (siste fulle koking, Saved/Cooked)', 'on disk': 'bytes på disk (kildepakkene i Content)'}
    L.append('### Generert %s av propose.py (%s)\n\n' % (res['generated_at'], 'FORHÅNDSVISNING: statisk hodegang, ikke '
                                                           'redigererens gang' if mode == 'preview' else 'fra redigererens gang, needed.json'))
    if mode == 'preview':
        L.append('Denne delen bygger på pakkehodene (/Game-navnene i hver Licensed/Free-pakke: harde, myke og editor-only-'
                 'referanser om hverandre), ikke på asset-registeret. Den viser omfanget, men er ikke beviset. Kjør walk_deps.py '
                 'i redigereren og propose.py på nytt; da skrives delen om fra needed.json.\n\n')
    g = res['inputs']['roots_git'] or {}
    L.append('Grunnlag: roots.json fra `%s` på `%s`; størrelser: %s. En mappe beholdes hel når minst %.0f %% av det den koker '
             '(med referanser) trengs, eller høyst %.0f MB av det ikke trengs. Status: **%s**.\n\n'
             % (g.get('branch'), (g.get('head') or '')[:9], no[res['inputs']['weight']], 100 * res['settings']['min_fraction'],
                res['settings']['small_mb'], res['status']))
    L.append('| | før (hele mapper) | etter (foreslåtte regler) | spart | etter, men ikke nødvendig | nødvendig utenfor reglene |\n')
    L.append('|---|---:|---:|---:|---:|---:|\n')
    for top in SPLIT:
        p = res['per_top'][top]
        L.append('| `%s` | %s GB | %s GB | %s GB | %s GB | %s GB |\n' % (
            top, gb(p['before'][i]), gb(p['after'][i]), gb(p['saving'][i]), gb(p['waste'][i]), gb(p['by_reference'][i])))
    t = res['totals']
    L.append('| **begge** | **%s GB** | **%s GB** | **%s GB** | %s GB | %s GB |\n\n' % (
        gb(t['before'][i]), gb(t['after'][i]), gb(t['saving'][i]), gb(t['waste'][i]), gb(t['by_reference'][i])))
    L.append('Pakker: %d før, %d etter (%d færre). «Etter, men ikke nødvendig» er det en mapperegel koker fordi den dekker hele '
             'mappa, med det dette refererer til. «Nødvendig utenfor reglene» kokes som referanser fra det som trenger det.\n\n'
             % (t['before'][0], t['after'][0], t['saving'][0]))
    L.append('Per pakke (MB, %s):\n\n| pakke | pakker før → etter | før | etter | spart |\n|---|---:|---:|---:|---:|\n'
             % ('kokt' if i == 2 else 'på disk'))
    for k, v in res['per_pack'].items():
        L.append('| `%s` | %d → %d | %s | %s | %s |\n' % (k, v['before'][0], v['after'][0], mb(v['before'][i]),
                                                              mb(v['after'][i]), mb(v['saving'][i])))
    cc = res['cook_coverage_counts']
    L.append('\nS47CookCoverage på den foreslåtte fila, slik S47CookCoverage.cpp leser den: %d /Game-stier navngitt av tabellene, '
             '%d regler, %d udekket.\n\n' % (cc[0], cc[1], cc[2]))
    if res['problems']:
        L.append('Problemer (blokka skal ikke brukes før de er borte):\n\n')
        for p in res['problems']:
            L.append('- %s\n' % p)
        L.append('\n')
    if res['roots_without_rule']:
        L.append('Røtter uten regel (ikke på denne maskinen og ikke navngitt av en S47CookCoverage-tabell; de fleste er '
                 'selvtest-fiksturer). Importeres en av dem senere, trenger mappa en regel:\n\n')
        for r in res['roots_without_rule']:
            L.append('- `%s` (%s)\n' % (r['path'], r['source']))
        L.append('\n')
    L.append('Blokka (%d regler) tar plassen til `+DirectoriesToAlwaysCook=(Path="/Game/Licensed")`; reglene for '
             '`/Game/Licensed/RouteNature` og `/Game/Free` og kommentarlinjene over dem går ut (linje %s i dagens fil). Hele fila '
             'slik den ville bli: `Tools/cookused/out/DefaultGame.proposed.ini`; diffen: `Tools/cookused/out/DefaultGame.ini.diff` '
             '(begge generert, ikke i Git).\n\n' % (len(res['rules']), ', '.join(str(n) for n in res['removed_ini_lines'])))
    L.append('```ini\n' + ''.join(blines) + '```\n')
    gen = ''.join(L)
    text = doc.read_text() if doc.is_file() else ''
    if BEGIN in text and END in text:
        text = text[:text.index(BEGIN) + len(BEGIN)] + '\n' + gen + text[text.index(END):]
    else:
        text = text + '\n' + BEGIN + '\n' + gen + END + '\n'
    doc.parent.mkdir(parents=True, exist_ok=True)
    doc.write_text(text)


# ---------------------------------------------------------------- check-cook

def cmd_check_cook(a):
    roots = json.loads(Path(a.roots).read_text())
    cooked_dir = Path(a.cooked) if a.cooked else default_cooked(roots)
    if not cooked_dir or not cooked_dir.is_dir():
        print('FAIL: no cooked Content at %s' % cooked_dir)
        return 1
    j = json.loads(Path(a.needed).read_text())
    if 'needed' not in j:
        print('FAIL: check-cook needs the editor walk (needed.json), not %s' % a.needed)
        return 1
    cooked = {}
    for top in SPLIT:
        cooked.update(package_sizes(cooked_dir, top[len('/Game/'):]))
    needed = j['needed']
    missing = sorted(p for p, r in needed.items() if r.get('on_disk', True) and p not in cooked)
    roots_missing = sorted(p for p, r in needed.items() if r.get('root') and r.get('on_disk', True) and p not in cooked)
    # files older than the walk are left from an earlier cook (a full cook rewrites the folder; an iterative one does not)
    t_walk = time.mktime(time.strptime(j['generated_at'][:19], '%Y-%m-%dT%H:%M:%S'))
    stale = 0
    for top in SPLIT:
        for dirpath, _d, files in os.walk(cooked_dir / top[len('/Game/'):]):
            stale += sum(1 for f in files if os.path.getmtime(os.path.join(dirpath, f)) < t_walk)
    before = sum(rec.get('cooked_bytes', 0) for rec in roots['scale']['tops'].values())
    after = sum(cooked.values())
    print('check-cook: %d Licensed/Free packages cooked (%.2f GB), the last full cook before had %.2f GB: %.2f GB less'
          % (len(cooked), gb(after), gb(before), gb(before - after)))
    if stale:
        print('  WARN: %d cooked files are older than the walk (%s): left from an earlier cook, so "cooked" may be too much; '
              'cook without -iterate (a full cook) and check again' % (stale, j['generated_at']))
    for p in missing[:40]:
        print('  MISSING: %s%s (via %s)' % (p, ' [root]' if p in roots_missing else '', needed[p].get('via')))
    if missing:
        print('FAIL: check-cook: %d needed packages (%d of them roots) are not in the cook' % (len(missing), len(roots_missing)))
        return 1
    print('PASS: check-cook: all %d needed packages are in the cook' % sum(1 for r in needed.values() if r.get('on_disk', True)))
    return 0


# ---------------------------------------------------------------- compare-logs

LOG_PREFIX = re.compile(r'^\[[^\]]*\]\[\s*\d+\]')
MISS_RES = {
    'SkipPackage': re.compile(r'SkipPackage: (/Game/[^\s()]+)'),
    'Failed to load': re.compile(r"Failed to load '?(/Game/[^\s'():]+)"),
    "Couldn't find file for package": re.compile(r"Couldn't find file for package (/Game/[^\s'()]+)"),
}
# a load-if-present asset that is not there says so in its own words, without a load warning
QUIET = re.compile(r'MISSING|not here|not in this build|absent|falls? back|keeps? (?:the|its|today)|stands? as before|'
                   r'(?:is|are) not (?:imported|there)|without (?:it|them|the)', re.I)
SELFTEST = re.compile(r'S47: self test OK \((\d+) checks\)')


def read_log(p):
    misses = {k: set() for k in MISS_RES}
    lines, checks = set(), None
    for raw in Path(p).read_text(errors='replace').splitlines():
        for k, rx in MISS_RES.items():
            for m in rx.finditer(raw):
                misses[k].add(m.group(1).split('.')[0])
        m = SELFTEST.search(raw)
        if m:
            checks = int(m.group(1))
        if 'S47:' in raw:
            s = LOG_PREFIX.sub('', raw).strip()
            s = re.sub(r'\d+\.\d+', '#', s)            # timings and positions: noise
            lines.add(s)
    return misses, lines, checks


def cmd_compare_logs(a):
    old_m, old_l, old_c = read_log(a.old)
    new_m, new_l, new_c = read_log(a.new)
    bad = 0
    for k in MISS_RES:
        o = {p for p in old_m[k] if in_split(p)}
        n = {p for p in new_m[k] if in_split(p)}
        fresh = sorted(n - o)
        print('%s under /Game/Licensed or /Game/Free: %d before, %d after, %d new' % (k, len(o), len(n), len(fresh)))
        for p in fresh[:60]:
            print('  NEW: %s' % p)
        bad += len(fresh)
    print('self test: %s checks before, %s after' % (old_c, new_c))
    quiet = sorted(s for s in new_l - old_l if QUIET.search(s))
    other = len(new_l - old_l) - len(quiet)
    print('S47 lines that say something is missing, only in the new log: %d (and %d other S47 lines differ: read them if a '
          'count looks smaller)' % (len(quiet), other))
    for s in quiet[:80]:
        print('  + %s' % s[:240])
    if bad:
        print('FAIL: compare-logs: %d new misses under /Game/Licensed or /Game/Free' % bad)
        return 1
    if quiet or (old_c and new_c and new_c < old_c):
        print('WARN: compare-logs: no new load misses, but %d new "missing" lines%s: a load-if-present asset may have been '
              'left out (DoesPackageExist logs nothing); compare them with the old log' % (
                  len(quiet), '' if not (old_c and new_c and new_c < old_c) else ' and fewer self-test checks'))
        return 2
    print('PASS: compare-logs: no new misses and no new "missing" lines')
    return 0


def main():
    argv = sys.argv[1:]
    sub = argv[0] if argv and argv[0] in ('propose', 'check-cook', 'compare-logs') else 'propose'
    if argv and argv[0] == sub:
        argv = argv[1:]
    ap = argparse.ArgumentParser(prog='propose.py ' + sub, description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--roots', default=str(HERE / 'out' / 'roots.json'))
    if sub == 'compare-logs':
        ap.add_argument('old')
        ap.add_argument('new')
        return cmd_compare_logs(ap.parse_args(argv))
    ap.add_argument('--needed', default=str(HERE / 'out' / 'needed.json'))
    ap.add_argument('--cooked', help='a cooked Content folder (default: the main copy\'s Saved/Cooked/Linux/Signal47/Content)')
    if sub == 'check-cook':
        return cmd_check_cook(ap.parse_args(argv))
    ap.add_argument('--min-fraction', type=float, default=0.75)
    ap.add_argument('--small-mb', type=float, default=8.0)
    ap.add_argument('--ini', default=str(PROJECT / 'Config' / 'DefaultGame.ini'), help='read only, never written')
    ap.add_argument('--out-dir', default=str(HERE / 'out'))
    ap.add_argument('--doc', default=str(DOC))
    ap.add_argument('--no-doc', action='store_true')
    return cmd_propose(ap.parse_args(argv))


if __name__ == '__main__':
    sys.exit(main())
