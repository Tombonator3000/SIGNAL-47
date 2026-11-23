#!/usr/bin/env python3
"""PROOF-1 / M7 report for a natural multi-night run (proof30.sh). Reads S47Play-*.log and Signal47.log style logs (a file, several files
or a directory) and prints per night: felt events by place, dead nights, the cash balance, dangerous meetings, abductions and whether each
went through FS47Taken::Gate, then PASS/FAIL lines.
  python3 proof30_report.py [--nights 30] [--json] [--quiet] LOG|DIR ...
Log lines used (all from the game):
  S47: F10 natural area night N hh:mm: area A, place P, ...     where the player is (every 15 game minutes)   [tally.py]
  S47: happening ID noticed day D hh:mm ... by HOW              an event the player noticed (F10-forced ones skipped)
  S47: unease N ID day D hh:mm in AREA, K tonight               an unease heard where the player sits (counted if no noticed line is there)
  S47: far sign ID kept night N hh:mm                           a far sign that was seen
  S47: happenings night N: other noticed, KIND (KEY)            a visit / taking / other felt thing
  S47: natural night N summary: cash $X (+d), ..., taken T (+d), dead no|yes
  S47: happenings night N summary: ..., K dangers met, ...
  S47: taken: gate open | gate bypassed | not tonight ...  S47: taken away for M minutes, WHERE      the gate and the takings
  S47: predecessor: assessment day D: ...  /  assessment read   Ward's assessment
Rules (PASS/FAIL): no dead nights (a night with nothing felt); nobody died; cash never below 0 and the cash change per week (7, 14, 21, 28) within
$0-150; dangerous meetings none on nights 1-4, at most 1 a night, 2 from night 22; every taking asked at the gate (a 'gate open' line before it, none bypassed);
Ward's assessment reached on day 30; the run reached the last night.
Exit status 0 on PASS, 1 on FAIL.
"""
import argparse, collections, glob, json, os, re, sys

P_AREA = re.compile(r'S47: F10 natural area night (\d+) (\d\d:\d\d): area (\w+), place (.*?), indoors (\d), driving (\d)')
P_NOTICED = re.compile(r'S47: happening (\w+) noticed day (\d+) (\d\d:\d\d) (at the player|far off|at (\d+) m) by (.*?)(, F10)?$')
P_UNEASE = re.compile(r'S47: unease (\d+) (\w+) day (\d+) (\d\d:\d\d) in (\w+)(, F10)?, \d+ tonight')
P_FAR_KEPT = re.compile(r'S47: far sign (\w+) kept night (\d+) (\d\d:\d\d)')
P_OTHER = re.compile(r'S47: happenings night (\d+): other noticed, (\w*) \((.*)\)$')
P_SUM = re.compile(r'S47: natural night (\d+) summary: cash \$(-?\d+) \(([+-]\d+)\), loan \$(-?\d+), attention ([\d.]+) \(tier (-?\d+)\), taken (\d+) \(([+-]\d+)\), dead (yes|no)')
P_DEAD = re.compile(r'S47: natural night (\d+): DEAD at day (\d+) (\S+)')
P_HSUM = re.compile(r'S47: happenings night (\d+) summary: (\d+) started, (\d+) noticed, .*?, (\d+) dangers met')
P_RHY = re.compile(r'S47: rhythm night (\d+): .*? danger (\d+),')
P_GATE_OPEN = re.compile(r'S47: taken: gate open \(night (\d+), ([\d.]+) h\)')
P_GATE_BYP = re.compile(r'S47: taken: gate bypassed')
P_GATE_NO = re.compile(r'S47: taken: not tonight')
P_BEGIN = re.compile(r'S47: taken begins, (.*)')
P_AWAY = re.compile(r'S47: taken away for (\d+) minutes(?: \([^)]*\))?, (.*)')   # LOOP-CURVE-20261123: since FIRSTHOUR-20261122 the line has '(night N, week W, S of the span)' before the place: 0.9.193's two takings were read as none
P_ASSESS = re.compile(r'S47: predecessor: assessment day (\d+): (.*?) \(filed')
P_ASSESS_READ = re.compile(r'S47: predecessor: assessment read: (.*)')
P_OPENS = re.compile(r'S47: predecessor: opens day (\d+), assessment day (\d+)')
P_COMPLETE = re.compile(r'S47: natural run COMPLETE: night (\d+)')

def read_lines(paths):
    files = []
    for p in paths:
        if os.path.isdir(p):
            fs = glob.glob(os.path.join(p, 'S47Play-*.log')) + glob.glob(os.path.join(p, 'Signal47*.log')) + glob.glob(os.path.join(p, 'run*.log'))
            files += sorted(set(fs), key=os.path.getmtime)
        else:
            files.append(p)
    for f in files:
        with open(f, errors='replace') as fh:
            for line in fh: yield f, line.rstrip('\n')

def blank():
    return {'felt': collections.defaultdict(list), 'minutes': collections.Counter(), 'cash': None, 'delta': None, 'taken_total': None, 'dead': False,
            'dangers': None, 'rhythm_danger': None, 'started': None, 'takings': [], 'refused': 0}

def parse(paths):
    N = collections.defaultdict(blank)
    here = {}; cur = 1
    gate_open = None      # (night, hour) of the last 'gate open' not yet used by a taking
    gate_bypassed = False
    info = {'assess': [], 'assess_read': [], 'opens': None, 'complete': None, 'files': [], 'unease_extra': 0}
    last_file = None
    for f, line in read_lines(paths):
        if f != last_file: info['files'].append(f); last_file = f
        if m := P_AREA.search(line):
            n = int(m.group(1)); cur = n; here[n] = f'{m.group(3)}/{m.group(4)}'; N[n]['minutes'][here[n]] += 15; continue
        if m := P_SUM.search(line):
            n = int(m.group(1)); d = N[n]
            d.update(cash=int(m.group(2)), delta=int(m.group(3)), loan=int(m.group(4)), attention=float(m.group(5)), taken_total=int(m.group(7)), taken_delta=int(m.group(8)))
            d['dead'] = d['dead'] or m.group(9) == 'yes'; d['run'] = len(info['files']); cur = n + 1; continue
        if m := P_DEAD.search(line):
            N[int(m.group(1))]['dead'] = True; continue
        if m := P_HSUM.search(line):
            d = N[int(m.group(1))]; d['started'] = int(m.group(2)); d['dangers'] = int(m.group(4)); continue
        if m := P_RHY.search(line):
            N[int(m.group(1))]['rhythm_danger'] = int(m.group(2)); continue
        if m := P_NOTICED.search(line):
            if m.group(7): continue          # F10-forced
            n = int(m.group(2)); N[n]['felt'][here.get(n, '?/?')].append((m.group(3), m.group(1))); continue
        if m := P_UNEASE.search(line):
            if m.group(6): continue
            n = int(m.group(3)); pl = here.get(n, f'{m.group(5)}/?')
            if not any(x[0] == m.group(4) and x[1] == m.group(2) for x in N[n]['felt'][pl]):
                N[n]['felt'][pl].append((m.group(4), m.group(2))); info['unease_extra'] += 1
            continue
        if m := P_FAR_KEPT.search(line):
            n = int(m.group(2)); N[n]['felt'][here.get(n, '?/?')].append((m.group(3), 'farsign:' + m.group(1))); continue
        if m := P_OTHER.search(line):
            n = int(m.group(1)); N[n]['felt'][here.get(n, '?/?')].append(('--:--', 'other:' + (m.group(2) or '?'))); continue
        if P_GATE_NO.search(line): N[cur]['refused'] += 1; continue
        if m := P_GATE_OPEN.search(line): gate_open = (int(m.group(1)), float(m.group(2))); continue
        if P_GATE_BYP.search(line): gate_bypassed = True; continue
        if m := P_AWAY.search(line):
            N[cur]['takings'].append({'minutes': int(m.group(1)), 'where': m.group(2), 'gate': 'open' if gate_open else ('bypassed' if gate_bypassed else 'NONE'),
                                      'gate_at': gate_open})
            gate_open = None; gate_bypassed = False; continue
        if m := P_ASSESS.search(line): info['assess'].append((int(m.group(1)), m.group(2))); continue
        if m := P_ASSESS_READ.search(line): info['assess_read'].append(m.group(1)); continue
        if m := P_OPENS.search(line): info['opens'] = (int(m.group(1)), int(m.group(2))); continue
        if m := P_COMPLETE.search(line): info['complete'] = int(m.group(1)); continue
    return N, info

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('logs', nargs='+'); ap.add_argument('--nights', type=int, default=30)
    ap.add_argument('--json', action='store_true'); ap.add_argument('--quiet', action='store_true')
    o = ap.parse_args()
    N, info = parse(o.logs)
    seen = sorted(n for n in N if n > 0 and (N[n]['cash'] is not None or N[n]['felt'] or N[n]['minutes']))
    full = [n for n in range(1, o.nights + 1)]
    summarised = [n for n in full if N[n]['cash'] is not None]
    if not seen:
        print('no night lines in these logs'); return 2
    results = []   # (ok, text)
    def rule(ok, text): results.append((ok, text))
    out = {'nights': {}}
    if not o.json: print(f'logs: {", ".join(os.path.basename(x) for x in info["files"])}; nights summarised {len(summarised)} of {o.nights}\n')
    dead_nights = []; deaths = []; bad_danger = []; ungated = []; neg = []; week_bad = []; week_chg = []; week_skip = []
    for n in full:
        d = N[n]
        felt_n = sum(len(v) for v in d['felt'].values())
        have = n in seen
        dangers = d['dangers'] if d['dangers'] is not None else d['rhythm_danger']
        limit = 0 if n < 5 else (1 if n < 22 else 2)   # DECISIONS: dangerous from night 5; nights 1-4 say no
        if have and felt_n == 0: dead_nights.append(n)
        if d['dead']: deaths.append(n)
        if dangers is not None and dangers > limit: bad_danger.append((n, dangers, limit))
        if d['cash'] is not None:
            if d['cash'] < 0: neg.append((n, d['cash']))
            # the 0-150 target is the change per week (ECON-TUNE21: cash accumulates), not the balance
            if n % 7 == 0:
                if n == 7: before = (N[1]['cash'] - N[1]['delta']) if N[1]['cash'] is not None and N[1]['delta'] is not None else None; same_run = d.get('run') == N[1].get('run')
                else: before = N[n - 7]['cash']; same_run = N[n - 7].get('run') == d.get('run')
                if before is not None and same_run:
                    wk = d['cash'] - before
                    week_chg.append((n, wk))
                    if not (0 <= wk <= 150): week_bad.append((n, wk))
                else: week_skip.append(n)
        for t in d['takings']:
            if t['gate'] != 'open': ungated.append((n, t))
        out['nights'][n] = {'felt': {p: [i for _, i in v] for p, v in d['felt'].items()}, 'felt_count': felt_n, 'dead_night': have and felt_n == 0,
                            'cash': d['cash'], 'delta': d['delta'], 'dangers': dangers, 'danger_limit': limit, 'takings': d['takings'], 'player_died': d['dead']}
        if o.json or o.quiet or not have: 
            if not have and not o.json: print(f'night {n:2d}: no log lines')
            continue
        cash = f"${d['cash']} ({d['delta']:+d})" if d['cash'] is not None else 'cash n/a'
        flag = ''
        if felt_n == 0: flag += '  DEAD NIGHT'
        if d['dead']: flag += '  PLAYER DIED'
        print(f'night {n:2d}: felt {felt_n:2d}  {cash:>14}  dangers {dangers if dangers is not None else "n/a"}/{limit}  takings {len(d["takings"])}  refused-by-gate {d["refused"]}{flag}')
        for p in sorted(d['felt'], key=lambda p: -len(d['felt'][p])):
            print(f'           {p:28s} {len(d["felt"][p]):2d}  {",".join(i for _, i in d["felt"][p])}')
        for t in d['takings']:
            print(f'           TAKEN {t["minutes"]} min, {t["where"]}: gate {t["gate"]}' + (f' (night {t["gate_at"][0]}, {t["gate_at"][1]:.2f} h)' if t['gate_at'] else ''))
    # cash curve
    if not o.json and summarised:
        print('\ncash by night: ' + ' '.join(f'{n}:{N[n]["cash"]}' for n in summarised))
    # rules
    last = max(summarised) if summarised else 0
    rule(info['complete'] == o.nights or last >= o.nights, f'run reached night {o.nights} (last summarised night {last}, COMPLETE line {info["complete"]})')
    rule(not dead_nights, f'no dead nights, nights 1-{o.nights}' + (f': dead {dead_nights}' if dead_nights else ''))
    rule(not deaths, 'player never died' + (f': died on nights {deaths}' if deaths else ''))
    rule(not neg, 'cash never below $0' + (f': {neg}' if neg else ''))
    rule(not week_bad, 'cash change per week (week ends 7, 14, 21, 28) within $0-150' + (f': outside {week_bad}' if week_bad else '') + (f' (not tested across a chunk restart or missing summary: {week_skip})' if week_skip else ''))
    rule(not bad_danger, 'dangerous meetings none on nights 1-4, at most 1 a night from night 5, 2 from night 22' + (f': over on {[(n, k, l) for n, k, l in bad_danger]} (night, met, limit)' if bad_danger else ''))
    n_tak = sum(len(N[n]['takings']) for n in full)
    rule(not ungated, f'every abduction asked FS47Taken::Gate ({n_tak} taking(s))' + (f': without an open gate line {[(n, t["where"], t["gate"]) for n, t in ungated]}' if ungated else ''))
    d30 = [a for a in info['assess'] if a[0] == 30]
    if o.nights >= 30: rule(bool(d30), "Ward's assessment reached on day 30" + (f': {d30[0][1]}' if d30 else f' (assessment lines: {info["assess"] or "none"}; read: {info["assess_read"] or "none"}; opens/assess day: {info["opens"]})'))
    if o.nights < 30: print(f"(note: a run of {o.nights} nights does not reach Ward's assessment on day 30; that rule is skipped)") if not o.json else None
    ok = all(r[0] for r in results)
    out['rules'] = [{'pass': r[0], 'text': r[1]} for r in results]; out['pass'] = ok; out['dead_nights'] = dead_nights
    if o.json:
        print(json.dumps(out, indent=1, default=str)); return 0 if ok else 1
    print()
    for r in results: print(('PASS ' if r[0] else 'FAIL ') + r[1])
    print('\nPROOF-1 ' + ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main())
