#!/usr/bin/env python3
"""Pakkeinnhold: fanger innhold som lastes med stistreng men ikke ligger i pakken.

Bakgrunn (20. nov 2026): Alderete V2 ble levert ukokt i d149-d152 fordi `/Game/AldereteV2` ikke sto i
DirectoriesToAlwaysCook og ingen prøve merket det. En pakket kjøring logger `SkipPackage: /Game/...` for hver
pakke den ikke finner. Denne fila gjør to ting:

  package_check.py log LOGG [LOGG...] [--baseline FIL] [--content DIR]
      Teller unike `SkipPackage: /Game/` i den pakkede røykkjøringen. FEIL (exit 1) hvis noe står der som ikke
      står i baselinen; de nye navnene skrives ut (merket EKSISTERER hvis stien finnes i Content, altså ukokt).
      Færre enn baselinen er greit og meldes. `--write-baseline` skriver baselinen fra loggen.
  package_check.py static [--project unreal/Signal47]
      Leter etter "/Game/<mappe>/..."-stier i C++ og advarer for de som ikke dekkes av DirectoriesToAlwaysCook
      (prefiks på mappegrense). Bare advarsel (exit 0, `--strict` gir exit 1): en referanse fra et kokt kart
      kan dekke stien, og det kan ikke leses uten motoren.

Bare standardbibliotek.
"""
import argparse, re, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
DEFAULT_BASELINE = HERE / 'skippackage_baseline.txt'
SKIP_RE = re.compile(r'SkipPackage: (/Game/[^\s()]+)')
LITERAL_RE = re.compile(r'/Game/[A-Za-z0-9_][A-Za-z0-9_/\-]*')
COOK_RE = re.compile(r'^\+?DirectoriesTo(Always|Never)Cook=\(Path="([^"]+)"\)', re.M)


def skipped(paths):
    names = set()
    for p in paths:
        for line in Path(p).read_text(errors='replace').splitlines():
            m = SKIP_RE.search(line)
            if m:
                names.add(m.group(1))
    return names


def read_baseline(path):
    if not Path(path).is_file():
        return None
    return {l.strip() for l in Path(path).read_text().splitlines() if l.strip() and not l.startswith('#')}


def on_disk(name, content):
    if not content:
        return False
    rel = name[len('/Game/'):]
    return any(Path(str(content / rel) + ext).exists() for ext in ('.uasset', '.umap')) or (content / rel).exists()


def cmd_log(a):
    for l in a.logs:
        if not Path(l).is_file():
            print('FAIL: loggen finnes ikke: %s' % l); return 1
    names = skipped(a.logs)
    if a.write_baseline:
        Path(a.baseline).write_text('# Unike `SkipPackage: /Game/` fra pakket røykkjøring; generert av package_check.py log --write-baseline.\n'
                                    '# Listen skal bare krympe. Ny linje her krever at Tom/leveransen godtar at innholdet mangler i pakken.\n'
                                    + ''.join(n + '\n' for n in sorted(names)))
        print('baseline skrevet: %d unike navn -> %s' % (len(names), a.baseline)); return 0
    base = read_baseline(a.baseline)
    if base is None:
        print('FAIL: baselinefila mangler: %s' % a.baseline); return 1
    content = Path(a.content) if a.content else None
    new, gone = sorted(names - base), sorted(base - names)
    print('SkipPackage /Game/: %d unike i loggen, %d i baselinen, %d nye, %d borte' % (len(names), len(base), len(new), len(gone)))
    if gone:
        print('  borte fra loggen (baselinen kan strammes inn): %d, f.eks. %s' % (len(gone), ', '.join(gone[:3])))
    if new:
        for n in new:
            print('  NY: %s%s' % (n, '  [EKSISTERER i Content: ukokt mappe?]' if on_disk(n, content) else ''))
        print('FAIL: package content check: %d nye manglende pakker (se over). Legg mappen i DirectoriesToAlwaysCook i DefaultGame.ini.' % len(new))
        return 1
    print('PASS: package content check (%d unike, ingen over baseline)' % len(names)); return 0


def cook_dirs(project):
    ini = (project / 'Config/DefaultGame.ini').read_text(errors='replace')
    always = [p.rstrip('/') for k, p in COOK_RE.findall(ini) if k == 'Always']
    never = [p.rstrip('/') for k, p in COOK_RE.findall(ini) if k == 'Never']
    return always, never


def under(path, d):
    return path == d or path.startswith(d + '/')


def cmd_static(a):
    project = (REPO / a.project) if not Path(a.project).is_absolute() else Path(a.project)
    always, never = cook_dirs(project)
    lits = {}
    for f in sorted((project / 'Source').rglob('*')):
        if f.suffix not in ('.cpp', '.h', '.hpp', '.inl'):
            continue
        for i, line in enumerate(f.read_text(errors='replace').splitlines(), 1):
            for lit in LITERAL_RE.findall(line):
                lit = lit.rstrip('/')
                if lit.count('/') >= 2:
                    lits.setdefault(lit, '%s:%d' % (f.relative_to(project), i))
    content = project / 'Content'
    uncovered, nevercooked = {}, {}
    for lit, where in sorted(lits.items()):
        if any(under(lit, d) for d in never):
            nevercooked[lit] = where
        elif not any(under(lit, d) or under(d, lit) for d in always):
            uncovered[lit] = where
    by_top = {}
    for lit, where in uncovered.items():
        by_top.setdefault(lit.split('/')[2], []).append((lit, where))
    print('static: %d /Game-stier i C++, %d mapper i DirectoriesToAlwaysCook' % (len(lits), len(always)))
    for top, items in sorted(by_top.items()):
        exists = (content / top).exists()
        print('WARN: /Game/%s dekkes ikke av DirectoriesToAlwaysCook (%d stier%s), f.eks. %s (%s)'
              % (top, len(items), '' if exists else '; mappen finnes ikke i Content', items[0][0], items[0][1]))
    for lit, where in nevercooked.items():
        print('NOTE: %s ligger under DirectoriesToNeverCook (%s)' % (lit, where))
    print('%s: %d ukokte toppmapper-advarsler (kart-referanser kan dekke dem; kontroller manuelt)' % ('WARN' if by_top else 'OK', len(by_top)))
    return 1 if (by_top and a.strict) else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    l = sp.add_parser('log'); l.add_argument('logs', nargs='+')
    l.add_argument('--baseline', default=str(DEFAULT_BASELINE)); l.add_argument('--content', help='Content-mappe for EKSISTERER-merking')
    l.add_argument('--write-baseline', action='store_true'); l.set_defaults(fn=cmd_log)
    s = sp.add_parser('static'); s.add_argument('--project', default='unreal/Signal47')
    s.add_argument('--strict', action='store_true'); s.set_defaults(fn=cmd_static)
    a = ap.parse_args(); sys.exit(a.fn(a))


if __name__ == '__main__':
    main()
