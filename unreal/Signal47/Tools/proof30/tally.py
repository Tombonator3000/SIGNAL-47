#!/usr/bin/env python3
"""Per-place tally of a natural run (M1 gap 10): which events started and which were noticed where the player was, per night, and the
dead nights. Based on Tools/director/nights.py (same log lines); adds the player's place from the harness's own lines:
  S47: F10 natural area night <n> <hh:mm>: area <saro|road|diner|...>, place <label>, indoors <0|1>, driving <0|1>     (every 15 game minutes)
  S47: far sign <id> starts night <n> <hh:mm>: ...        S47: far sign <id> kept night <n> <hh:mm> ...                 (M1 far signs)
Run the game with -S47NaturalNight=60 -S47NaturalHold=0 -S47NaturalStand=town|road|tour|house|land (or none: the control room).
  python3 tally.py Saved/Logs/Signal47.log [--quiet] [--json]
A place is "<area>/<label>", e.g. diner/street, diner/shop, road/truck-idle, road/truck-short-drive, saro/control room.
Per night: minutes there (15 per sample), events started and noticed while the player was there. Dead night: nothing noticed all night
(started alone does not count, as nights.py). The total gives events per hour spent in each place and the nights with a place and no notice.
"""
import argparse, collections, json, re, sys
from pathlib import Path

START = re.compile(r'S47: happening start (?P<id>\w+)(?: \((?P<var>\w+)\))? day (?P<day>\d+) (?P<hm>\d\d:\d\d) in (?P<area>\w+) at (?P<at>.*?)(?:, (?:no distance|(?P<m>\d+) m from the player))?(?P<f10>, F10)?$')
NOTICED = re.compile(r'S47: happening (\w+) noticed day (\d+) (\d\d:\d\d) (at the player|far off|at (\d+) m) by (.*?)(, F10)?$')
UNEASE = re.compile(r'S47: unease (\d+) (\w+) day (\d+) (\d\d:\d\d) in (\w+)(, F10)?, \d+ tonight')
AREA = re.compile(r'S47: F10 natural area night (\d+) (\d\d:\d\d): area (\w+), place (.*?), indoors (\d), driving (\d)')
FAR_START = re.compile(r'S47: far sign (\w+) starts night (\d+) (\d\d:\d\d): the player in (\w+),')
FAR_KEPT = re.compile(r'S47: far sign (\w+) kept night (\d+) (\d\d:\d\d)')

def hour_of_night(hm):
    h, m = map(int, hm.split(':'))
    x = h + m / 60.
    return x + 24 if x < 8 else x

def new_night():
    return {'minutes': collections.Counter(), 'started': collections.defaultdict(list), 'noticed': collections.defaultdict(list), 'far': []}

def main():
    a = argparse.ArgumentParser()
    a.add_argument('log'); a.add_argument('--quiet', action='store_true'); a.add_argument('--json', action='store_true')
    o = a.parse_args()
    nights = collections.defaultdict(new_night)
    here = {}                      # night -> last place seen "<area>/<label>"
    day = 0
    for line in Path(o.log).read_text(errors='replace').splitlines():
        if m := AREA.search(line):
            n = int(m.group(1)); pl = f'{m.group(3)}/{m.group(4)}'; here[n] = pl; day = n
            nights[n]['minutes'][pl] += 15
            continue
        if m := UNEASE.search(line):
            # An unease the player heard or saw where they sit counts as noticed (M1-UNEASENOTICED-20261122). Builds that count it log a
            # "happening <id> noticed" line just before; older logs did not, so add it here unless that line is already there.
            if m.group(6): continue
            n = int(m.group(3)); day = n; place = here.get(n) or f'{m.group(5)}/?'
            if not any(x[1] == m.group(2) and x[0] == m.group(4) for x in nights[n]['noticed'][place]):
                nights[n]['noticed'][place].append((m.group(4), m.group(2)))
            continue
        if m := FAR_START.search(line):
            n = int(m.group(2)); day = n
            place = here.get(n) or f'{m.group(4)}/?'
            nights[n]['far'].append((m.group(3), m.group(1), 'started', place))
            nights[n]['started'][place].append((m.group(3), 'farsign:' + m.group(1)))
            continue
        if m := FAR_KEPT.search(line):
            n = int(m.group(2)); day = n
            place = here.get(n, f'{m.group(1)}/?')
            nights[n]['far'].append((m.group(3), m.group(1), 'kept', place))
            nights[n]['noticed'][place].append((m.group(3), 'farsign:' + m.group(1)))
            continue
        if m := START.search(line):
            if m.group('f10'): continue
            day = int(m.group('day'))
            place = here.get(day) or f"{m.group('area')}/?"
            nights[day]['started'][place].append((m.group('hm'), m.group('id')))
            continue
        if m := NOTICED.search(line):
            if m.group(7): continue
            day = int(m.group(2))
            place = here.get(day) or '?/?'
            nights[day]['noticed'][place].append((m.group(3), m.group(1)))
            continue
    if not nights:
        print('no night events in this log'); return 1
    out = {}
    total = collections.defaultdict(lambda: {'minutes': 0, 'started': 0, 'noticed': 0, 'nights': 0, 'quiet_nights': 0})
    dead = []; nostart = []
    for n in sorted(k for k in nights if k > 0):
        N = nights[n]
        places = sorted(set(N['minutes']) | set(N['started']) | set(N['noticed']))
        nn = sum(len(v) for v in N['noticed'].values()); ns = sum(len(v) for v in N['started'].values())
        if nn == 0: dead.append(n)
        if ns == 0: nostart.append(n)
        rows = []
        for p in places:
            mins = N['minutes'].get(p, 0); st = N['started'].get(p, []); no = N['noticed'].get(p, [])
            rows.append({'place': p, 'minutes': mins, 'started': len(st), 'noticed': len(no),
                         'started_ids': [x[1] for x in st], 'noticed_ids': [x[1] for x in no]})
            t = total[p]; t['minutes'] += mins; t['started'] += len(st); t['noticed'] += len(no)
            if mins:
                t['nights'] += 1; t['quiet_nights'] += 1 if not no else 0
        out[n] = {'started': ns, 'noticed': nn, 'dead': nn == 0, 'places': rows, 'far_signs': N['far']}
        if o.quiet or o.json: continue
        print(f'\n=== night {n}: {ns} started, {nn} noticed{"  DEAD NIGHT (nothing noticed)" if nn == 0 else ""}{"  (nothing started)" if ns == 0 else ""}')
        for r in rows:
            print(f"  {r['place']:28s} {r['minutes']:4d} min  started {r['started']:2d}  noticed {r['noticed']:2d}  "
                  f"{','.join(r['noticed_ids']) or '-'}")
        for hm, i, what, p in N['far']: print(f'    far sign {i} {what} {hm} ({p})')
    summary = {p: dict(v, per_hour_noticed=round(v['noticed'] / (v['minutes'] / 60.), 2) if v['minutes'] else None) for p, v in total.items()}
    if o.json:
        print(json.dumps({'nights': out, 'places': summary, 'dead_nights': dead, 'nights_nothing_started': nostart}, indent=1)); return 0
    print('\n--- per place, whole run (minutes counted from the 15-minute area lines) ---')
    for p, v in sorted(summary.items(), key=lambda kv: -kv[1]['minutes']):
        ph = '-' if v['per_hour_noticed'] is None else f"{v['per_hour_noticed']:.2f}/h"
        print(f"  {p:28s} {v['minutes']:5d} min  started {v['started']:3d}  noticed {v['noticed']:3d}  {ph}  nights there {v['nights']}, of them with nothing noticed there {v['quiet_nights']}")
    print(f'\nnights: {len(out)}; dead nights (nothing noticed anywhere): {dead or "none"}; nights with nothing started: {nostart or "none"}')
    return 0

if __name__ == '__main__':
    sys.exit(main())
