"""Check an existing isolated SARO window run. Does not run UE or replace visual review.

Use -S47Freeform -S47Relaunched -S47AnchorShots=<tmp>/shots -S47AnchorShotsC=only
-S47SaroAnchorMoveTest -UserDir=<tmp> -abslog=<tmp>/game.log. Pass the directory
containing game.log and shots/ to this script, together with the source snapshot.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import re


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def verify(run, snapshot):
    shots = run / 'shots'
    log = (run / 'game.log').read_text(errors='replace')
    result = json.loads((shots / 'result.json').read_bytes())
    expected = Counter((a['Id'], a['Kind']) for a in json.loads(snapshot.read_bytes())['Anchors']
                       if a['Area'] == 'saro')
    require(len(expected) == sum(expected.values()) == 20 and
            {k for k, v in expected if v == 'seat'} == {k for k, v in expected if v == 'stage'} and
            all(v in ('seat', 'stage') for _, v in expected), 'expected ten SARO seat and stage pairs')
    require(log.count('Log file open,') == log.count('Log file closed,') == 1 and
            'S47: anchor shots done (27 steps passed, PASS)' in log and
            'S47 Freeform result PASS: anchor shots: every step held' in log, 'incomplete window run')
    for error in ('Error: S47', 'Fatal error:', 'Assertion failed:', 'Ensure condition failed:',
                  'keeping runtime geometry', 'S47: anchor shots: FAIL', 'S47: anchor shots: SKIP'):
        require(error not in log, error)
    parts = Counter(re.findall(r'LogS47Saro(?:V2|Rooms): Display: (?:S47: )?SARO (?:V2|room) bound S47SaroPart\.(\S+) as ', log))
    require(parts == Counter(('SaroControlRoomFinishes', 'SaroCorridorFinishes', 'saro:v2:exteriorArch',
                              'saro:v2:controlShell', 'saro:v2:heroConsoles', 'saro:v2:corridorDetail')),
            'wrong or duplicate level parts')
    evidence = result['evidence']
    require(result['status'] == 'PASS' and result['scope'] == 'anchor-shots-partial' and
            result['checks'] == len(evidence) == 28 and all(e['pass'] is True for e in evidence) and
            evidence[0]['check'] == 'explicit isolated temporary profile required', 'incomplete or wrong scope')
    steps = re.findall(r'LogTemp: Display: S47: anchor shots: PASS (.+)', log)
    require(steps == [e['check'] for e in evidence[1:] if e.get('verdict') == 'PASS'] and len(steps) == 27,
            'log and receipt disagree')
    moved = Counter()
    for line in steps[:20]:
        match = re.fullmatch(r'C move (saro:\w+) (seat|stage): UE delta cm .+, moved 1, gameplay 1, restored 1', line)
        require(match, line)
        moved[match.groups()] += 1
    require(moved == expected, 'missing or duplicate live points')
    for i, line in enumerate(steps[20:]):
        require(line.startswith(f'C{i} '), 'missing window step')
    for name in ('c1_away.png', 'c2_look.png'):
        with (shots / name).open('rb') as f:
            require(f.read(8) == b'\x89PNG\r\n\x1a\n', name)
            f.seek(-12, 2)
            require(f.read() == b'\0\0\0\0IEND\xaeB\x60\x82', 'truncated ' + name)
    return steps[21]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run', type=Path)
    parser.add_argument('snapshot', type=Path)
    args = parser.parse_args()
    print('PASS partial SARO window, six models, twenty moves and seven window checks.', verify(args.run, args.snapshot))
