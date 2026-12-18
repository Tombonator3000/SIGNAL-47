#!/usr/bin/env python3
"""COOK-USED-20261122 (refactor slice 2, "cook only what is used"), part 1 of 3: the /Game roots the game reaches by a string.

DefaultGame.ini cooks /Game/Licensed and /Game/Free whole (+DirectoriesToAlwaysCook). Nothing outside those two folders
references them as an asset (a byte grep of every other .uasset/.umap finds no "/Game/Licensed/" or "/Game/Free/"), so the
game reaches them only by a path string at run time: LoadObject, StaticLoadObject, TSoftObjectPtr, FSoftObjectPath,
ConstructorHelpers, DoesPackageExist, and the paths and model names in the data files it reads. An asset-registry walk alone
sees none of that. This script, without the engine, lists every such root and writes roots.json:

  * Source/**/*.cpp,h,inl: every string literal with /Game/ (comments and log sentences are kept apart as mentions; a
    literal in a StartsWith/Contains/== test is a check, not a load; a literal in #if WITH_EDITOR is editor-only).
    A path built from a string (TEXT("/Game/Licensed/X/") + Name, Printf("/Game/Licensed/X/%s"), a name prefix such as
    ".../A_PaleOne_") becomes a folder or name-prefix root, recursive when the rest may hold a "/".
  * Config/*.ini (and Config/**/*.ini): every /Game path; MapsToCook entries are roots; the cook rules are read apart.
  * the data files the game reads: Signal47.Build.cs RuntimeDependencies globs and DefaultGame.ini
    DirectoriesToAlwaysStageAsUFS/NonUFS folders (Config/Props, Config/TownRemodel, Content/Free/*.json, the patch tables,
    Director, WebData, ...). Every /Game string value is a root; every value that names a free model (a name or asset
    base name of Content/Free/free_models.json) is that model's root (AS47Props::MeshOf); a "trim" is its trim meshes.
    Tracked Content files are read from this branch's HEAD (the sparse worktree has no Content); ignored ones from the
    main copy's Content.
  * scale: the size of /Game/Licensed and /Game/Free on disk (and in the last cook, Saved/Cooked), what the roots touch,
    and a static pre-walk: the roots closed over the package names in each Licensed/Free package's header (hard, soft and
    editor-only references alike, so a superset). The pre-walk is an estimate only; the proof is walk_deps.py in the
    editor (part 2), and propose.py (part 3) writes the DefaultGame.ini block.

roots.json holds the roots (paths already in Git: code and data) and per-folder numbers; it lists no bought package that
no tracked file names. Standard library only.

  python3 Tools/cookused/code_roots.py [--project unreal/Signal47] [--content <main copy>/unreal/Signal47/Content]
                                       [--cooked <...>/Saved/Cooked/Linux/Signal47/Content] [--out Tools/cookused/out/roots.json]
                                       [--no-prewalk]
"""
import argparse
import fnmatch
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_PROJECT = HERE.parent.parent
SPLIT = ('/Game/Licensed', '/Game/Free')        # the two whole-folder rules this slice replaces
FREE_MANIFEST = 'Content/Free/free_models.json'
CODE_EXT = ('.cpp', '.h', '.hpp', '.inl', '.c')
DATA_EXT = ('.json',)
TEXT_EXT = ('.txt', '.csv', '.ini', '.xml')
# the keys AS47Props reads a free model's name from (Config/Props/*.json: "model", a scatter's "models"; a "trim" is read apart)
FREE_MODEL_KEYS = ('model', 'models')
# the tables S47CookCoverage reads for /Game paths that must lie under a cook rule (S47CookCoverage.cpp)
COVERAGE_TABLES = ('Config/Props/', 'Content/TownBuildings/town-patches.json', 'Content/TownBuildings/room-patches.json',
                   'Content/CalicheStreet/street-patches.json', 'Content/CalicheHomes/assembly.json')
PKG_EXT = ('uasset', 'umap')
# a package name ends at a character Unreal does not allow in one (FPackageName INVALID_LONGPACKAGE_CHARACTERS) or at '.'
PATH_RE = re.compile(r'/Game/[^\s"\'<>|:*?\\,.&!~@#()\[\]{};=+]*(?:\.[A-Za-z0-9_]+(?::[A-Za-z0-9_.]+)?)?')
BIN_PATH_RE = re.compile(rb'/Game/[^\x00-\x20"\'<>|:*?\\,.&!~@#()\[\]{};=+\x7f-\xff]+')
CHECK_BEFORE = re.compile(r'(?:\b(?:StartsWith|EndsWith|Contains|Equals|MatchesWildcard|Find|Strcmp|Stricmp|Strncmp|Compare)\s*\(\s*'
                          r'|[=!]=\s*(?:FString\s*\(\s*)?)(?:TEXT\s*\(\s*)?$')
CONCAT_AFTER = re.compile(r'^\s*(?:\)\s*){0,2}\+')
COOK_LINE = re.compile(r'^\s*([+-]?)(DirectoriesToAlwaysCook|DirectoriesToNeverCook|DirectoriesToAlwaysStageAsUFS|'
                       r'DirectoriesToAlwaysStageAsNonUFS|MapsToCook)=\((?:Path|FilePath)="([^"]+)"\)')
PRIMARY_ALWAYS = re.compile(r'Directories=\(([^)]*)\).*CookRule=AlwaysCook')


def rel_home(p):
    p = str(p)
    home = str(Path.home())
    return '~' + p[len(home):] if p == home or p.startswith(home + '/') else p


def under(path, d):
    return path == d or path.startswith(d.rstrip('/') + '/')


def in_split(path):
    """Under /Game/Licensed or /Game/Free on a folder boundary (/Game/FreeformTerrain is not /Game/Free)."""
    return any(path == t or path.startswith(t + '/') for t in SPLIT)


# ---------------------------------------------------------------- git and files

def git(args, cwd, binary=False):
    r = subprocess.run(['git', *args], cwd=cwd, capture_output=True)
    if r.returncode != 0:
        raise RuntimeError('git %s: %s' % (' '.join(args), r.stderr.decode(errors='replace').strip()))
    return r.stdout if binary else r.stdout.decode(errors='replace')


class Repo:
    """The project as this branch has it: Source and Config from the worktree, tracked Content files from HEAD
    (git cat-file), ignored Content files from the main copy's Content folder."""

    def __init__(self, project, content):
        self.project = project
        self.content = content
        try:
            self.prefix = git(['rev-parse', '--show-prefix'], project).strip()
            self.head = git(['rev-parse', 'HEAD'], project).strip()
            self.branch = git(['rev-parse', '--abbrev-ref', 'HEAD'], project).strip()
            out = git(['ls-tree', '-r', '-z', '--name-only', '--full-name', 'HEAD', '--', 'Content', 'Config'], project, binary=True)
            self.tracked = {p.decode()[len(self.prefix):] for p in out.split(b'\0') if p}
        except (RuntimeError, OSError):
            self.prefix, self.head, self.branch, self.tracked = '', '', '', set()
        self._blobs = {}
        self._listing = None

    def read_head(self, rels):
        """Contents of tracked files at HEAD, in one cat-file --batch."""
        want = [r for r in rels if r in self.tracked and r not in self._blobs]
        if want:
            spec = ''.join('HEAD:%s%s\n' % (self.prefix, r) for r in want).encode()
            r = subprocess.run(['git', 'cat-file', '--batch'], cwd=self.project, input=spec, capture_output=True, check=True)
            buf, pos = r.stdout, 0
            for rel in want:
                nl = buf.index(b'\n', pos)
                head = buf[pos:nl].split()
                pos = nl + 1
                if len(head) == 3 and head[1] == b'blob':
                    size = int(head[2])
                    self._blobs[rel] = buf[pos:pos + size]
                    pos += size + 1
                else:
                    self._blobs[rel] = None
        return {r: self._blobs.get(r) for r in rels}

    def read(self, rel):
        """(bytes, where) of a project-relative file: the worktree's own copy, else HEAD, else the main copy's Content."""
        local = self.project / rel
        if local.is_file():
            return local.read_bytes(), 'worktree'
        if rel in self.tracked:
            data = self.read_head([rel])[rel]
            if data is not None:
                return data, 'head'
        if rel.startswith('Content/') and self.content:
            p = self.content / rel[len('Content/'):]
            if p.is_file():
                return p.read_bytes(), 'main-copy'
        return None, None

    def content_files(self, rel_dir='Content'):
        """Every project-relative non-package file under rel_dir: tracked at HEAD, on disk here, or in the main copy's
        Content (one walk, cached; .uasset/.umap and their bulk files are left out)."""
        if self._listing is None:
            found = {r for r in self.tracked if r.startswith('Content/')}
            for base in (self.project / 'Content', self.content):
                if not base or not base.is_dir():
                    continue
                for dirpath, _dirnames, filenames in os.walk(base):
                    for f in filenames:
                        ext = f.partition('.')[2]
                        if ext in PKG_EXT or ext in ('uexp', 'ubulk', 'uptnl', 'm.ubulk'):
                            continue
                        found.add('Content/' + os.path.relpath(os.path.join(dirpath, f), base).replace(os.sep, '/'))
            self._listing = found
        if rel_dir == 'Content':
            return set(self._listing)
        return {r for r in self._listing if r.startswith(rel_dir.rstrip('/') + '/')}


# ---------------------------------------------------------------- package inventory and disk checks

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


class Disk:
    """What exists as a package or folder: the main copy's Content plus the packages tracked at HEAD."""

    def __init__(self, content, tracked):
        self.content = content
        self.tracked_pkgs, self.tracked_dirs = set(), set()
        for r in tracked:
            if not r.startswith('Content/'):
                continue
            stem, dot, ext = r.rpartition('/')[2].partition('.')
            parts = r[len('Content/'):].split('/')
            for i in range(1, len(parts)):
                self.tracked_dirs.add('/Game/' + '/'.join(parts[:i]))
            if dot and ext in PKG_EXT:
                self.tracked_pkgs.add('/Game/' + '/'.join(parts[:-1] + [stem]))
        self._listing = {}

    def _fs(self, pkg):
        return self.content / pkg[len('/Game/'):] if self.content else None

    def is_package(self, pkg):
        if pkg in self.tracked_pkgs:
            return True
        p = self._fs(pkg)
        return bool(p) and any(Path(str(p) + '.' + e).is_file() for e in PKG_EXT)

    def is_dir(self, path):
        if path.rstrip('/') in self.tracked_dirs or path.rstrip('/') == '/Game':
            return True
        p = self._fs(path.rstrip('/'))
        return bool(p) and p.is_dir()

    def names_in(self, d):
        """Package names directly in folder d."""
        d = d.rstrip('/')
        if d not in self._listing:
            names = {p.rsplit('/', 1)[1] for p in self.tracked_pkgs if p.rsplit('/', 1)[0] == d}
            p = self._fs(d)
            if p and p.is_dir():
                for f in os.listdir(p):
                    stem, dot, ext = f.partition('.')
                    if dot and ext in PKG_EXT:
                        names.add(stem)
            self._listing[d] = names
        return self._listing[d]


# ---------------------------------------------------------------- roots

class Roots:
    def __init__(self, disk):
        self.disk = disk
        self.roots = {}          # key -> record
        self.mentions = []       # (kind, path, where)
        self.free_hits = {}      # model name -> [where]

    def add(self, path, kind, where, via, recursive=False, name_prefix='', editor_only=False, exists=None):
        key = (path, kind, name_prefix, recursive)
        r = self.roots.get(key)
        if not r:
            r = self.roots[key] = {'path': path, 'kind': kind, 'recursive': recursive, 'name_prefix': name_prefix,
                                   'exists': exists, 'via': set(), 'sources': [], 'editor_only': True}
        r['via'].add(via)
        r['editor_only'] = r['editor_only'] and editor_only
        if where not in r['sources']:
            r['sources'].append(where)

    def mention(self, kind, path, where):
        self.mentions.append((kind, path, where))

    def classify(self, p, where, via, concat=None, editor_only=False):
        """A /Game path string as a root: package, folder (recursive) or name prefix in a folder. concat: 'flat' when
        code appends one name and then "." (Prefix + Name + TEXT(".") + Name: no '/' can follow), 'deep' otherwise."""
        p = p.strip()
        if not p.startswith('/Game/') or p.rstrip('/') == '/Game':
            return
        if '%' in p:
            head, tail = p[:p.index('%')], p[p.index('%'):]
            return self._prefix(head, '/' in tail, where, via, editor_only)
        if concat:
            return self._prefix(p, concat != 'flat', where, via, editor_only)
        if p.endswith('/'):
            return self._prefix(p, True, where, via, editor_only)
        last = p.rsplit('/', 1)[1]
        if '.' in last or ':' in last:
            pkg = p[:p.rindex('/') + 1] + re.split(r'[.:]', last, maxsplit=1)[0]
            return self.add(pkg, 'package', where, via, editor_only=editor_only, exists=self.disk.is_package(pkg))
        if self.disk.is_package(p):
            return self.add(p, 'package', where, via, editor_only=editor_only, exists=True)
        if self.disk.is_dir(p):
            return self.add(p, 'folder', where, via, recursive=True, editor_only=editor_only, exists=True)
        parent = p.rsplit('/', 1)[0]
        if any(n.startswith(last) for n in self.disk.names_in(parent)):
            return self.add(parent, 'prefix', where, via, name_prefix=last, editor_only=editor_only, exists=True)
        # not here: an optional asset not imported on this machine, or a fragment
        return self.add(p, 'package', where, via, editor_only=editor_only, exists=False)

    def _prefix(self, head, recursive, where, via, editor_only):
        d, name = head.rsplit('/', 1)
        if not d.startswith('/Game/'):
            return
        if not name and not recursive:
            return self.add(d, 'folder', where, via, recursive=False, editor_only=editor_only, exists=self.disk.is_dir(d))
        if not name:
            return self.add(d, 'folder', where, via, recursive=True, editor_only=editor_only, exists=self.disk.is_dir(d))
        return self.add(d, 'prefix', where, via, recursive=recursive, name_prefix=name, editor_only=editor_only,
                        exists=self.disk.is_dir(d))


# ---------------------------------------------------------------- C++

LEX_NEXT = re.compile(r'[/"\'R]')


def lex_cpp(text):
    """(kind, value, start, end) for string literals ('str', 'raw') and comments ('comment')."""
    out, i, n = [], 0, len(text)
    while i < n:
        m = LEX_NEXT.search(text, i)
        if not m:
            break
        i = m.start()
        c = text[i]
        if c == '/' and i + 1 < n and text[i + 1] in '/*':
            if text[i + 1] == '/':
                j = text.find('\n', i)
                j = n if j < 0 else j
            else:
                j = text.find('*/', i + 2)
                j = n if j < 0 else j + 2
            out.append(('comment', text[i:j], i, j))
            i = j
            continue
        if c == 'R' and text.startswith('R"', i) and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == '_')
                                                     or text[i - 1] in 'LuU8'):
            k = text.find('(', i + 2)
            if 0 <= k - (i + 2) <= 16:
                delim = text[i + 2:k]
                end = text.find(')' + delim + '"', k + 1)
                if end >= 0:
                    out.append(('raw', text[k + 1:end], i, end + len(delim) + 2))
                    i = end + len(delim) + 2
                    continue
        if c == '"':
            j, buf = i + 1, []
            while j < n and text[j] != '"' and text[j] != '\n':
                if text[j] == '\\' and j + 1 < n:
                    buf.append(text[j + 1] if text[j + 1] in '"\\/' else text[j:j + 2])
                    j += 2
                    continue
                buf.append(text[j])
                j += 1
            out.append(('str', ''.join(buf), i, j + 1))
            i = j + 1
            continue
        if c == "'":
            if i > 0 and (text[i - 1].isalnum() or text[i - 1] == '_'):     # 1'000 digit separator
                i += 1
                continue
            j = i + 1
            while j < n and text[j] != "'" and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            i = j + 1
            continue
        i += 1
    return out


def editor_lines(text):
    """Per line (1-based index), whether it lies in #if WITH_EDITOR / WITH_EDITORONLY_DATA (and not its #else)."""
    flags, stack = [False], []
    for line in text.split('\n'):
        s = line.strip()
        m = re.match(r'#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)', s)
        if m:
            d, cond = m.group(1), m.group(2)
            if d in ('if', 'ifdef', 'ifndef'):
                ed = re.search(r'\bWITH_EDITOR(ONLY_DATA)?\b', cond)
                neg = d == 'ifndef' or (ed and re.search(r'!\s*(defined\s*\(\s*)?WITH_EDITOR', cond))
                stack.append(('ed', not neg) if ed and '||' not in cond else ('other', False))
            elif d == 'elif' and stack:
                stack[-1] = ('other', False)
            elif d == 'else' and stack and stack[-1][0] == 'ed':
                stack[-1] = ('ed', not stack[-1][1])
            elif d == 'endif' and stack:
                stack.pop()
        flags.append(any(k == 'ed' and on for k, on in stack))
    return flags


# `const TCHAR* Root = TEXT("/Game/...")`, `static constexpr const TCHAR* Folder=TEXT(`, `const FString AssetRoot(TEXT(`
DECL_BEFORE = re.compile(r'(?:\bTCHAR\s*\*\s*(?:const\s+)?|\bTCHAR\s+|\bFString\s+|\bFName\s+|\bFStringView\s+|\bauto\s+)'
                         r'(\w+)\s*(?:\[\s*\]\s*)?(?:=\s*|\(\s*|\{\s*)(?:TEXT\s*\(\s*)?$')
USE_CHECK_BEFORE = re.compile(r'(?:\b(?:StartsWith|EndsWith|Contains|Equals|MatchesWildcard|Strcmp|Stricmp|Strncmp|Compare)\s*\(\s*'
                              r'|[=!]=\s*)(?:FString\s*\(\s*)?$')
# Prefix + Name + TEXT(".") + Name: one name, then its object name; no '/' can follow the prefix
FLAT_TAIL = re.compile(r'^\s*(?:\)\s*){0,2}\+\s*\*?[\w:.\->\[\]]+\s*\+\s*(?:TEXT\s*\(\s*)?"\."')


def blank(text, tokens):
    """The text with comments and string contents replaced by spaces (positions kept), for identifier searches."""
    out = list(text)
    for kind, _v, s, e in tokens:
        for i in range(s, e):
            if out[i] != '\n':
                out[i] = ' '
    return ''.join(out)


def scan_code(project, roots, free_names, stats):
    src = project / 'Source'
    files = {}
    for f in sorted(src.rglob('*')):
        if f.suffix not in CODE_EXT or not f.is_file():
            continue
        text = f.read_text(errors='replace')
        rel = f.relative_to(project).as_posix()
        toks = lex_cpp(text)
        files[rel] = (text, toks)
        stats['code_files'] += 1
    blanks = {}

    def blanked(rel):
        if rel not in blanks:
            blanks[rel] = blank(*files[rel])
        return blanks[rel]

    def const_only_checked(rel, name, decl_at):
        """A constant holding a path that every use only compares (StartsWith(Root), == Root): a check, not a load.
        Uses are searched in its own file and, for a header's constant, in every file. No use found: not proven."""
        where = [rel] + ([r for r in files if r != rel and name in files[r][0]] if rel.endswith(('.h', '.hpp', '.inl')) else [])
        uses = 0
        for r in where:
            b = blanked(r)
            for m in re.finditer(r'\b%s\b' % re.escape(name), b):
                if r == rel and abs(m.start() - decl_at) < len(name) + 90 and m.start() < decl_at:
                    continue                      # the declaration itself
                q = m.start()
                while q > 0 and (b[q - 1].isalnum() or b[q - 1] in '_:'):
                    q -= 1                        # a namespace qualifier: SSD::Root
                uses += 1
                if not USE_CHECK_BEFORE.search(b[max(0, q - 90):q]):
                    return False
        return uses > 0

    for rel, (text, toks) in files.items():
        if '/Game' not in text and not free_names:
            continue
        line_of = _line_index(text)
        ed = editor_lines(text) if 'WITH_EDITOR' in text else None
        for kind, val, s, e in toks:
            line = line_of(s)
            where = '%s:%d' % (rel, line)
            editor_only = bool(ed and ed[line])
            if kind == 'comment':
                for p in PATH_RE.findall(val):
                    roots.mention('comment', p, where)
                continue
            if kind == 'str' and free_names and val in free_names:
                roots.free_hits.setdefault(val, []).append(where + ' (C++ literal: a name, not a load)')
            if '/Game/' not in val:
                continue
            stats['code_literals'] += 1
            if kind == 'raw':                       # embedded JSON (event script defaults): data
                for p in PATH_RE.findall(val):
                    roots.classify(p, where, 'code-raw', editor_only=editor_only)
                continue
            if not val.startswith('/Game/') or re.search(r'\s', val):
                for p in PATH_RE.findall(val):
                    roots.mention('message', p, where)
                continue
            pre, post = text[max(0, s - 90):s], text[e:e + 120]
            if CHECK_BEFORE.search(pre):
                roots.mention('check', val, where)
                continue
            if val.rstrip('/') in SPLIT or val.rstrip('/') == '/Game':
                roots.mention('top-level', val, where)
                continue
            d = DECL_BEFORE.search(pre)
            if d and in_split(val) and const_only_checked(rel, d.group(1), s):
                roots.mention('check', val, where + ' (constant %s, only compared)' % d.group(1))
                stats['constants_only_checked'] += 1
                continue
            concat = None
            if CONCAT_AFTER.match(post) and '.' not in val.rsplit('/', 1)[-1]:
                concat = 'flat' if FLAT_TAIL.match(post) else 'deep'
            roots.classify(val, where, 'code', concat=concat, editor_only=editor_only)


def _line_index(text):
    starts = [0]
    for m in re.finditer('\n', text):
        starts.append(m.end())

    def line_of(pos):
        lo, hi = 0, len(starts) - 1
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if starts[mid] <= pos:
                lo = mid
            else:
                hi = mid - 1
        return lo + 1
    return line_of


# ---------------------------------------------------------------- Config/*.ini

def scan_ini(project, roots, rules):
    for f in sorted((project / 'Config').rglob('*.ini')):
        rel = f.relative_to(project).as_posix()
        section = ''
        for i, raw in enumerate(f.read_text(errors='replace').splitlines(), 1):
            line = raw.strip()
            where = '%s:%d' % (rel, i)
            if line.startswith('['):
                section = line
                continue
            if line.startswith(';') or line.startswith('#'):
                for p in PATH_RE.findall(line):
                    roots.mention('comment', p, where)
                continue
            m = COOK_LINE.match(line)
            if m and 'ProjectPackagingSettings' in section:
                sign, key, path = m.groups()
                rules.setdefault(key, [])
                if sign == '-':
                    rules[key] = [r for r in rules[key] if r['path'] != path]
                else:
                    rules[key].append({'path': path, 'where': where})
                if key == 'MapsToCook':
                    roots.classify(path, where, 'ini')
                continue
            m = PRIMARY_ALWAYS.search(line)
            if m:
                for path in re.findall(r'Path="([^"]+)"', m.group(1)):
                    rules.setdefault('PrimaryAssetAlwaysCook', []).append({'path': path, 'where': where})
                continue
            for p in PATH_RE.findall(line):
                if p.rstrip('/') in SPLIT:
                    roots.mention('top-level', p, where)
                else:
                    roots.classify(p, where, 'ini')


# ---------------------------------------------------------------- data files

def runtime_globs(project):
    """Project-relative globs of the files staged beside the package: Build.cs RuntimeDependencies."""
    globs = []
    for cs in sorted((project / 'Source').rglob('*.Build.cs')):
        for m in re.finditer(r'RuntimeDependencies\.Add\(\s*"\$\(ProjectDir\)/([^"]+)"', cs.read_text(errors='replace')):
            globs.append((m.group(1), cs.relative_to(project).as_posix()))
    return globs


def data_files(repo, rules):
    """{project-relative file: why it is read} for the runtime data files."""
    files = {}
    allc = None
    for g, why in runtime_globs(repo.project):
        if g.startswith('Config/'):
            for f in sorted(repo.project.glob(g)):
                files[f.relative_to(repo.project).as_posix()] = why
        elif g.startswith('Content/'):
            allc = allc if allc is not None else repo.content_files()
            for r in allc:
                if fnmatch.fnmatchcase(r, g) and '/' not in r[len(g.rsplit('/', 1)[0]) + 1:]:
                    files[r] = why
    for key in ('DirectoriesToAlwaysStageAsUFS', 'DirectoriesToAlwaysStageAsNonUFS'):
        for rule in rules.get(key, []):
            d = 'Content/' + rule['path'].strip('/')
            for r in repo.content_files(d):
                if r.endswith(DATA_EXT + TEXT_EXT):
                    files[r] = 'DefaultGame.ini %s (%s)' % (key, rule['where'])
    for f in sorted((repo.project / 'Config').rglob('*.json')):
        files.setdefault(f.relative_to(repo.project).as_posix(), 'Config/ (staged with the config)')
    return files


def walk_json(v, keypath=''):
    if isinstance(v, dict):
        for k, x in v.items():
            yield keypath + '/' + k, k, True
            yield from walk_json(x, keypath + '/' + k)
    elif isinstance(v, list):
        for i, x in enumerate(v):
            yield from walk_json(x, '%s[%d]' % (keypath, i))
    elif isinstance(v, str):
        yield keypath, v, False


def free_manifest(repo):
    data, where = repo.read(FREE_MANIFEST)
    if not data:
        return None, {}, {}
    j = json.loads(data.decode('utf-8', errors='replace'))
    names = {}                      # a model's name or its asset's base name -> every asset it may mean
    for m in j.get('models', []):
        asset = m.get('asset', '')
        base = asset.rsplit('/', 1)[-1].split('.')[0]
        for key in (base, m.get('name')):
            if key and asset:
                names.setdefault(key, set()).add(asset)
    return j, names, j.get('trims', {})


def scan_data(repo, files, roots, free_names, trims, stats, report):
    trims_wanted = {}
    for rel in sorted(files):
        if rel == FREE_MANIFEST:
            report.append({'file': rel, 'why': files[rel], 'from': 'main-copy', 'note': 'the free models manifest: only the'
                           ' models and trims other files name are roots'})
            continue
        data, src = repo.read(rel)
        if data is None:
            report.append({'file': rel, 'why': files[rel], 'from': None, 'note': 'not readable'})
            continue
        n_before = len(roots.roots)
        hits = 0
        if rel.endswith(DATA_EXT):
            try:
                j = json.loads(data.decode('utf-8', errors='replace'))
            except ValueError:
                j = None
            if j is not None:
                for keypath, s, is_key in walk_json(j):
                    where = '%s:%s' % (rel, keypath or '/')
                    if not is_key and s.startswith('/Game/') and not re.search(r'\s', s):
                        hits += 1
                        if s.rstrip('/') in SPLIT:
                            roots.mention('top-level', s, where)
                        else:
                            roots.classify(s, where, 'data')
                    elif not is_key and '/Game/' in s:
                        for p in PATH_RE.findall(s):
                            roots.mention('message', p, where)
                    if s in free_names:
                        key = re.sub(r'\[\d+\]$', '', (keypath or '/').rsplit('/', 1)[-1])
                        if not is_key and key in FREE_MODEL_KEYS:
                            roots.free_hits.setdefault(s, []).append(where)
                            for asset in sorted(free_names[s]):
                                roots.classify(asset, where + ' (free model %s)' % s, 'free-model')
                        else:
                            roots.free_hits.setdefault(s, []).append(where + ' (not a model key: a name, not a load)')
                    if not is_key and keypath.endswith('/trim'):
                        trims_wanted.setdefault(s, []).append(where)
            else:
                for p in PATH_RE.findall(data.decode('utf-8', errors='replace')):
                    roots.classify(p, rel, 'data')
        else:
            for p in PATH_RE.findall(data.decode('utf-8', errors='replace')):
                roots.classify(p, rel, 'data')
        stats['data_files'] += 1
        report.append({'file': rel, 'why': files[rel], 'from': src, 'game_paths': hits,
                       'new_roots': len(roots.roots) - n_before})
    for t, wheres in sorted(trims_wanted.items()):
        meshes = (trims.get(t) or {}).get('meshes', {})
        for key, row in meshes.items():
            if isinstance(row, dict) and not row.get('hidden') and row.get('asset'):
                roots.classify(row['asset'], '%s:/trims/%s/meshes/%s (asked for by %s)' % (FREE_MANIFEST, t, key, wheres[0]), 'trim')


def scan_unstaged(repo, staged, roots):
    """Content data files that are not staged: their Licensed/Free paths are listed for a human look, not as roots."""
    out = []
    for rel in sorted(repo.content_files()):
        if rel in staged or not rel.endswith(DATA_EXT) or rel == FREE_MANIFEST:
            continue
        if rel.startswith(('Content/Licensed/', 'Content/Free/')):
            continue
        data, _src = repo.read(rel)
        if not data or (b'/Game/Licensed' not in data and b'/Game/Free' not in data):
            continue
        paths = sorted(set(p for p in PATH_RE.findall(data.decode('utf-8', errors='replace')) if in_split(p)))
        out.append({'file': rel, 'paths': paths[:20], 'count': len(paths)})
    return out


# ---------------------------------------------------------------- scale and the static pre-walk

def match_root(r, pkgs_by_dir, all_pkgs):
    """Packages (of all_pkgs) a root names."""
    if r['kind'] == 'package':
        return {r['path']} if r['path'] in all_pkgs else set()
    d = r['path'].rstrip('/')
    out = set()
    if r['recursive']:
        for dd, names in pkgs_by_dir.items():
            if under(dd, d):
                rest = dd[len(d) + 1:] if dd != d else ''
                for n in names:
                    relp = (rest + '/' + n) if rest else n
                    if relp.startswith(r['name_prefix']):
                        out.add(dd + '/' + n)
    else:
        for n in pkgs_by_dir.get(d, ()):
            if n.startswith(r['name_prefix']):
                out.add(d + '/' + n)
    return out


def header_refs(content, pkg, cap=4 << 20):
    """The /Game package names in a package file's first bytes (its name map: imports, soft paths, editor-only too)."""
    base = content / pkg[len('/Game/'):]
    for ext in PKG_EXT:
        f = Path(str(base) + '.' + ext)
        if f.is_file():
            with open(f, 'rb') as h:
                data = h.read(cap)
            return {m.decode('utf-8', errors='replace').rstrip('/') for m in BIN_PATH_RE.findall(data)}
    return set()


def outside_refs(content):
    """Packages outside /Game/Licensed and /Game/Free whose bytes name a path in them (a whole-file byte search, like
    `LC_ALL=C grep -rla`): if there are none, only the string roots can reach the two folders. None when grep is missing."""
    if not shutil.which('grep'):
        return None
    r = subprocess.run(['grep', '-rlaE', '--include=*.uasset', '--include=*.umap', '/Game/(Licensed|Free)/', '.'],
                       cwd=content, capture_output=True, env=dict(os.environ, LC_ALL='C'))
    hits = []
    for line in r.stdout.decode(errors='replace').splitlines():
        rel = line[2:] if line.startswith('./') else line
        pkg = '/Game/' + rel.rsplit('.', 1)[0]
        if not in_split(pkg):
            hits.append(pkg)
    return sorted(hits)


def scale(roots, content, cooked, prewalk):
    inv = {}
    for top in SPLIT:
        inv.update(package_sizes(content, top[len('/Game/'):]))
    cooked_inv = {}
    if cooked and cooked.is_dir():
        for top in SPLIT:
            cooked_inv.update(package_sizes(cooked, top[len('/Game/'):]))
    by_dir = {}
    for p in inv:
        d, n = p.rsplit('/', 1)
        by_dir.setdefault(d, set()).add(n)
    active = [r for r in roots.roots.values() if not r['editor_only'] and in_split(r['path'])]
    root_pkgs = set()
    for r in active:
        hit = match_root(r, by_dir, inv)
        r['matches'] = len(hit)
        root_pkgs |= hit
    # the minimal directory rules: the folder of each root (a folder root: the folder itself)
    rule_dirs = set()
    for r in active:
        rule_dirs.add(r['path'].rsplit('/', 1)[0] if r['kind'] == 'package' else r['path'].rstrip('/'))
    rule_dirs = {d for d in rule_dirs if not any(o != d and under(d, o) for o in rule_dirs)}
    floor = {p for p in inv if any(under(p.rsplit('/', 1)[0], d) for d in rule_dirs)}
    reached, edges_read = set(root_pkgs), 0
    if prewalk:
        todo = list(root_pkgs)
        while todo:
            p = todo.pop()
            edges_read += 1
            for q in header_refs(content, p):
                if q in inv and q not in reached:
                    reached.add(q)
                    todo.append(q)
    cooked_total = sum(cooked_inv.values())
    outside = outside_refs(content)

    def agg(pkgs, sizes):
        return sum(sizes.get(p, 0) for p in pkgs)

    out = {'_doc': 'bytes: source packages in the main copy\'s Content (.uasset/.umap with their .uexp/.ubulk); cooked_bytes: the '
                   'same packages in the last cook (Saved/Cooked/Linux/Signal47/Content; 0 when it is not there). root_*: the '
                   'packages the roots name themselves; rule_floor_*: every package under the folders that hold a root (the '
                   'least a folder rule list must cook, before references); prewalk_*: the roots closed over the package '
                   'names in each package\'s header (static estimate of what the cook needs; the editor walk is the proof).',
           'content_dir': rel_home(content), 'cooked_dir': rel_home(cooked) if cooked_inv else None,
           'prewalk': bool(prewalk), 'prewalk_packages_read': edges_read,
           'outside_packages_naming_split': None if outside is None else len(outside),
           'outside_examples': (outside or [])[:20], 'tops': {}, 'dirs': {}}
    for top in SPLIT:
        t_inv = {p for p in inv if under(p, top)}
        packs = {}
        for p in sorted(t_inv):
            packs.setdefault(p[len(top) + 1:].split('/', 1)[0], set()).add(p)
        rec = {'packages': len(t_inv), 'bytes': agg(t_inv, inv), 'cooked_bytes': agg(t_inv, cooked_inv),
               'root_packages': len(t_inv & root_pkgs), 'root_bytes': agg(t_inv & root_pkgs, inv),
               'rule_floor_packages': len(t_inv & floor), 'rule_floor_bytes': agg(t_inv & floor, inv),
               'rule_floor_cooked_bytes': agg(t_inv & floor, cooked_inv),
               'prewalk_packages': len(t_inv & reached), 'prewalk_bytes': agg(t_inv & reached, inv),
               'prewalk_cooked_bytes': agg(t_inv & reached, cooked_inv),
               'packs': {}}
        for name, ps in sorted(packs.items()):
            rec['packs'][name] = {'packages': len(ps), 'bytes': agg(ps, inv), 'cooked_bytes': agg(ps, cooked_inv),
                                  'root_packages': len(ps & root_pkgs), 'rule_floor_bytes': agg(ps & floor, inv),
                                  'prewalk_packages': len(ps & reached), 'prewalk_bytes': agg(ps & reached, inv),
                                  'prewalk_cooked_bytes': agg(ps & reached, cooked_inv)}
        out['tops'][top] = rec
    # per folder, direct packages only (propose.py sums the subtrees): what a folder holds and what the pre-walk needs of it
    for d, names in sorted(by_dir.items()):
        ps = {d + '/' + n for n in names}
        out['dirs'][d] = {'packages': len(ps), 'bytes': agg(ps, inv), 'cooked_bytes': agg(ps, cooked_inv),
                          'needed': len(ps & reached), 'needed_bytes': agg(ps & reached, inv),
                          'needed_cooked_bytes': agg(ps & reached, cooked_inv), 'roots': len(ps & root_pkgs)}
    out['cooked_total_bytes_all_content'] = cooked_total
    return out


# ---------------------------------------------------------------- main

def main_copy_content(project):
    """<main worktree>/<prefix>/Content: the first entry of git worktree list is the main copy."""
    try:
        prefix = git(['rev-parse', '--show-prefix'], project).strip()
        first = git(['worktree', 'list', '--porcelain'], project).split('\n', 1)[0]
        if first.startswith('worktree '):
            return Path(first[len('worktree '):]) / prefix / 'Content'
    except (RuntimeError, OSError):
        pass
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--project', default=str(DEFAULT_PROJECT), help='the Unreal project folder (Source, Config)')
    ap.add_argument('--content', help='Content with the real assets (default: this project\'s, else the main copy\'s)')
    ap.add_argument('--cooked', help='the last cook\'s Content (default: <content>/../Saved/Cooked/Linux/Signal47/Content)')
    ap.add_argument('--out', default=str(HERE / 'out' / 'roots.json'))
    ap.add_argument('--no-prewalk', action='store_true', help='skip the static header walk (faster; no estimate of references)')
    a = ap.parse_args()
    t0 = time.time()
    project = Path(a.project).resolve()
    if a.content:
        content = Path(a.content).resolve()
    elif (project / 'Content' / 'Licensed').is_dir():
        content = project / 'Content'
    else:
        content = main_copy_content(project)
    if not content or not content.is_dir():
        print('FAIL: no Content with the assets (pass --content <main copy>/unreal/Signal47/Content)')
        return 1
    cooked = Path(a.cooked) if a.cooked else content.parent / 'Saved' / 'Cooked' / 'Linux' / 'Signal47' / 'Content'
    repo = Repo(project, content)
    disk = Disk(content, repo.tracked)
    roots = Roots(disk)
    stats = {'code_files': 0, 'code_literals': 0, 'data_files': 0, 'constants_only_checked': 0}
    rules = {}
    scan_ini(project, roots, rules)
    manifest, free_names, trims = free_manifest(repo)
    scan_code(project, roots, set(free_names), stats)
    files = data_files(repo, rules)
    report = []
    scan_data(repo, files, roots, free_names, trims, stats, report)
    unstaged = scan_unstaged(repo, set(files), roots)
    sc = scale(roots, content, cooked, not a.no_prewalk)

    always = [r['path'] for r in rules.get('DirectoriesToAlwaysCook', [])]
    replaced = [p for p in always if in_split(p)]
    root_list = []
    for r in sorted(roots.roots.values(), key=lambda r: (r['path'], r['kind'], r['name_prefix'])):
        rr = dict(r)
        rr['via'] = sorted(r['via'])
        rr['covered_by_old_rules'] = any(under(r['path'], d) for d in always)
        rr['under_split'] = in_split(r['path'])
        rr['sources_count'] = len(r['sources'])
        # S47CookCoverage::SelfTest wants every /Game path these tables name under a +DirectoriesToAlwaysCook rule, on disk or
        # not (and a trim's cut mesh when it is here): such a root needs a folder rule even when nothing is there to cook
        rr['cook_coverage_named'] = any(s.startswith(COVERAGE_TABLES) for s in r['sources']) or \
            (r['exists'] and any('/trims/' in s for s in r['sources']))
        rr['sources'] = r['sources'][:6]
        root_list.append(rr)
    split_roots = [r for r in root_list if r['under_split'] and not r['editor_only']]
    mentions = {}
    for kind, p, where in roots.mentions:
        if in_split(p):
            mentions.setdefault(kind, {}).setdefault(p, []).append(where)
    used_free = sorted(n for n, w in roots.free_hits.items() if any('not a load' not in x for x in w))
    out = {
        '_doc': 'COOK-USED-20261122 part 1 (Tools/cookused/code_roots.py): the /Game roots the game reaches by a string, '
                'without the engine. walk_deps.py (editor) walks their references; propose.py writes the cook rules.',
        'generated_at': time.strftime('%Y-%m-%dT%H:%M:%S%z'),
        'git': {'head': repo.head, 'branch': repo.branch},
        'project': rel_home(project), 'content_dir': rel_home(content),
        'split': list(SPLIT),
        'cook_rules': {
            'always_cook': always,
            'replaced': replaced,
            'never_cook': [r['path'] for r in rules.get('DirectoriesToNeverCook', [])],
            'maps_to_cook': [r['path'] for r in rules.get('MapsToCook', [])],
            'primary_asset_always_cook': [r['path'] for r in rules.get('PrimaryAssetAlwaysCook', [])],
            'stage_ufs': [r['path'] for r in rules.get('DirectoriesToAlwaysStageAsUFS', [])],
        },
        'counts': {
            **stats,
            'roots': len(root_list),
            'roots_under_split': len(split_roots),
            'roots_under_split_missing': sum(1 for r in split_roots if not r['exists']),
            'roots_editor_only': sum(1 for r in root_list if r['editor_only']),
            'free_models_in_manifest': len((manifest or {}).get('models', [])),
            'free_models_named_by_data': len(used_free),
            'seconds': round(time.time() - t0, 1),
        },
        'roots': root_list,
        'free_models': {
            'manifest': FREE_MANIFEST,
            'named_by_data': used_free,
            'named_but_not_loaded': {n: w[:3] for n, w in sorted(roots.free_hits.items()) if all('not a load' in x for x in w)},
            '_doc': 'AS47Props::MeshOf resolves a "model" (or a scatter\'s "models") by name through the manifest; C++ never '
                    'loads a free model by name (its literals that equal a model name are comparisons or labels) and other keys '
                    'that happen to equal a name (a voice line\'s "channel": "walkie") are not read as models, so only those '
                    'two keys are roots; the rest are listed under named_but_not_loaded.',
        },
        'data_files': report,
        'unstaged_data_mentions': unstaged,
        'mentions': {k: {p: w[:4] for p, w in sorted(v.items())} for k, v in sorted(mentions.items())},
        'scale': sc,
    }
    outp = Path(a.out)
    outp.parent.mkdir(parents=True, exist_ok=True)
    tmp = outp.with_suffix('.tmp')
    tmp.write_text(json.dumps(out, indent=1, sort_keys=False) + '\n')
    tmp.replace(outp)
    gb = lambda b: b / 1e9
    print('code_roots: %d roots (%d under /Game/Licensed or /Game/Free, %d of those not on disk, %d editor-only), '
          '%d code files, %d data files, %.1f s -> %s' % (len(root_list), len(split_roots), out['counts']['roots_under_split_missing'],
                                                     out['counts']['roots_editor_only'], stats['code_files'], stats['data_files'],
                                                     time.time() - t0, outp))
    print('  packages outside the two folders that name a path in them: %s' % sc['outside_packages_naming_split'])
    for top, rec in sc['tops'].items():
        print('  %s: %d packages %.2f GB (cooked %.2f GB); roots name %d (%.2f GB); folders holding a root %.2f GB '
              '(cooked %.2f GB); static pre-walk %d packages %.2f GB (cooked %.2f GB)'
              % (top, rec['packages'], gb(rec['bytes']), gb(rec['cooked_bytes']), rec['root_packages'], gb(rec['root_bytes']),
                 gb(rec['rule_floor_bytes']), gb(rec['rule_floor_cooked_bytes']), rec['prewalk_packages'], gb(rec['prewalk_bytes']),
                 gb(rec['prewalk_cooked_bytes'])))
    return 0


if __name__ == '__main__':
    sys.exit(main())
