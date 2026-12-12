"""Compare the same -S47TownLightAudit capture before and after binding Caliche_Town.

Use two closed game logs from -S47TownRemodel=all and an isolated profile per run.
The original must use the runtime builder. The candidate must use the map for every
light. This checks the initial lighting contract only. Inspect the matched frames
and run the normal gameplay tests separately.
"""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import re


COUNTS = dict(cinema=48, radio=35, feed=25, sheriff=30)


def read(path, bound):
    log = path.read_text(errors='replace')
    if (log.count('S47_TOWN_LIGHT_PASS unique=138 mode=1') != 1
            or log.count('Log file closed') != 1
            or 'S47: town remodel views PASS ' not in log and 'S47: town remodel test PASS ' not in log
            or re.search(r'S47_TOWN_LIGHT_(FAIL|INVALID)|Fatal error:|Assertion failed:|Error: S47|keeping runtime', log)):
        raise ValueError(f'{path} requires one complete, successful lighting audit and tour or remodel test')
    groups = re.findall(r'S47 Town lights: (\w+) bound (\d+)/(\d+) mode=(\d+)', log)
    expected = [(k, str(n if bound else 0), str(n), '1') for k, n in COUNTS.items()]
    if sorted(groups) != sorted(expected):
        raise ValueError(f'{path} unexpected bindings {groups}')
    rows = {}
    for record in re.findall(r'S47_TOWN_LIGHT (\{.*\})\s*$', log, re.MULTILINE):
        row = json.loads(record)
        key = row['key']
        if key.casefold() in rows or key != f"S47TownLight_{row['building']}_{row['id']}":
            raise ValueError(f'{path} bad or duplicate key {key}')
        rows[key.casefold()] = row
    if Counter(row['building'] for row in rows.values()) != COUNTS:
        raise ValueError(f'{path} incomplete fixture list')
    return rows


def compare(original, candidate):
    before, after = read(original, False), read(candidate, True)
    if before.keys() != after.keys():
        raise ValueError(f'Changed lights {before.keys() ^ after.keys()}')
    for key, row in before.items():
        other = after[key]
        if row.keys() != other.keys():
            raise ValueError(f'{key} changed fields')
        for field, value in row.items():
            new = other[field]
            # Rotators cross the Python/UE float boundary during import.
            if field == 'pyrDeg' and len(value) == len(new) == 3 and all(
                    abs(math.remainder(a - b, 360.)) <= .0001 for a, b in zip(value, new)):
                continue
            if value != new:
                raise ValueError(f'{key}.{field} changed from {value} to {new}')
    print(f'Focused lighting check PASS ({len(before)} fixtures bound, original properties retained)')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('original', type=Path)
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    compare(args.original, args.candidate)
