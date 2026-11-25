#!/usr/bin/env python3
"""Collect every line the townsfolk of Caliche speak to the player into manifest.json (VOICE-DESIGNED-20261123).

Source, read as text (nothing is compiled or run): unreal/Signal47/Source/Signal47/Private/S47Caliche.cpp, People().
For each role in paths.ROLES (the person's id), every { TEXT("<speaker>"), TEXT("...") } line in that person's block:
the first greeting (P.First), the later one (P.Again), the one after a lost hour (P.Back) and each topic (T.Id), in order.
The narration lines (speaker "") and the player's (YOU) are not in it.

Each entry: id (<prefix>_<part>[_<n>]), role, text, source (repo path:line), channel room, kind and status:
  voice   fixed text: generate.py makes one take for it.
  alias   the same words as an earlier line of the same role: the game finds that take by its text (voice + text).

  python3 build_manifest.py           # write manifest.json and print the statistics
  python3 build_manifest.py --check   # fail if manifest.json is out of date
"""
from pathlib import Path
import argparse
import collections
import json
import re
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from paths import ROLES  # noqa: E402

REPO = HERE.parent.parent.parent
SOURCE = REPO / 'unreal/Signal47/Source/Signal47/Private/S47Caliche.cpp'
LIT = r'"((?:[^"\\]|\\.)*)"'


def unescape(text):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), text)


def clean(text):
    """As FS47RadioVoice::Clean keeps a text: whitespace made single."""
    return ' '.join(text.split())


def build():
    rows = list(enumerate(SOURCE.read_text(encoding='utf-8').splitlines(), 1))
    rel = str(SOURCE.relative_to(REPO))
    lines = []
    for role, spec in ROLES.items():
        start = next(n for n, l in rows if f'P.Id = TEXT("{role}")' in l)
        end = next(n for n, l in rows if n > start and 'Out.Add(MoveTemp(P));' in l)
        said_re = re.compile(r'\{ TEXT\("' + re.escape(spec['speaker']) + r'"\), TEXT\(' + LIT + r'\) \}')
        seen = {}
        for number, line in rows[start - 1:end]:
            topic = re.search(r'T\.Id = TEXT\("(\w+)"\)', line)
            part = topic.group(1) if topic else 'first' if 'P.First' in line else 'again' if 'P.Again' in line else 'back' if 'P.Back' in line else None
            said = [unescape(m.group(1)) for m in said_re.finditer(line)]
            if said and part is None:
                raise SystemExit(f'{rel}:{number}: a {spec["speaker"]} line outside a greeting or topic')
            for k, text in enumerate(said, 1):
                line_id = f'{spec["prefix"]}_{part}' + (f'_{k}' if len(said) > 1 else '')
                entry = {'id': line_id, 'role': role, 'speaker': spec['speaker'], 'text': text, 'source': f'{rel}:{number}',
                         'channel': 'room', 'kind': 'town_' + part, 'status': 'voice'}
                if clean(text) in seen:
                    entry.update(status='alias', alias_of=seen[clean(text)])
                else:
                    seen[clean(text)] = line_id
                lines.append(entry)
        if not seen:
            raise SystemExit(f'{rel}: no {spec["speaker"]} line for the person {role}')
    ids = [l['id'] for l in lines]
    if len(set(ids)) != len(ids):
        raise SystemExit('duplicate line ids: ' + ', '.join(i for i, c in collections.Counter(ids).items() if c > 1))
    stats = {role: dict(sorted(collections.Counter(l['status'] for l in lines if l['role'] == role).items())) for role in ROLES}
    return {'version': 1,
            'note_nb': 'Alle replikkene byfolket i Caliche sier til spilleren (S47Caliche.cpp, People()), per rolle. Laget av build_manifest.py; ikke rediger for hånd.',
            'source': rel, 'statistics': stats, 'lines': lines}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    manifest = build()
    text = json.dumps(manifest, ensure_ascii=False, indent=1) + '\n'
    path = HERE / 'manifest.json'
    if args.check:
        if not path.exists() or path.read_text(encoding='utf-8') != text:
            raise SystemExit('manifest.json is out of date: run build_manifest.py')
    else:
        path.write_text(text, encoding='utf-8')
    print(json.dumps(manifest['statistics']))


if __name__ == '__main__':
    main()
