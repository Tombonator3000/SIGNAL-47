#!/usr/bin/env python3
"""Flettemanus for SIGNAL / 47: flett en gren lokalt, prøv, behold bare hvis alt består.
Se README.md. Ingen avhengigheter utover Python 3. Penger/tokens måles ikke her."""
import argparse, datetime, glob, json, os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
HOME = os.path.expanduser('~')
OUT = os.environ.get('MERGEGATE_DIR', os.path.join(HOME, 'scratch-bm', 'mergegate'))
BUDGETS = os.path.join(OUT, 'budgets.json')
FREEZE_GLOB = os.path.join(HOME, 'scratch-bm', 'Signal47-day-20261106', 'd*', 'freeze.json')
Q = os.path.join(HOME, '.claude/skills/signal47-nattskift/scripts/q.py')
DEFAULT_INTO = 'claude/freeform-20261112'
ORDER = ['build', 'self', 'rx', 'evidence', 'regress']
QUICK_ORDER = ['build', 'self']
FIRST_FAIL_LINES = 5


# ---------- loggtolkning (ren funksjon, testes) ----------
def judge(rule, text, rc=0):
    """PASS/FAIL for en prøve ut fra reglene i checks.json."""
    lines = text.splitlines()
    fails = [l.strip()[:300] for l in lines if any(re.search(p, l) for p in rule.get('fail', []))]
    passes = sum(1 for l in lines if any(re.search(p, l) for p in rule.get('require', [])))
    why = []
    if rc != 0:
        why.append('rc=%s (ventet 0)' % rc)
    if fails:
        why.append('%d FAIL-linjer' % len(fails))
    need = rule.get('min_matches', 1)
    if passes < need:
        why.append('bare %d bestått-linjer (krever %d)' % (passes, need))
    return {'verdict': 'FAIL' if why else 'PASS', 'pass_count': passes,
            'fail_count': len(fails), 'fail_lines': fails[:FIRST_FAIL_LINES], 'why': why, 'rc': rc}


def load_checks(path=None):
    with open(path or os.path.join(HERE, 'checks.json')) as f:
        return json.load(f)


# ---------- freeze-sperre ----------
def delivery_running():
    """Kjører en pakking/leveranse nå? Prosessnavn, aldri kommandolinje."""
    return subprocess.run(['pgrep', '-x', 'AutomationTool'], capture_output=True).returncode == 0


def frozen_deliveries(pattern=FREEZE_GLOB, now=None, running=None, max_age_h=6):
    """Bare NYESTE leveransemappe (høyeste d<N> etter tall, uten 'failed') kan sperre:
    freeze.json uten installed.json OG (leveranse kjører eller freeze yngre enn max_age_h)."""
    dirs = []
    for fz in glob.glob(pattern):
        d = os.path.dirname(fz)
        m = re.match(r'd(\d+)', os.path.basename(d))
        if m and 'failed' not in os.path.basename(d):
            dirs.append((int(m.group(1)), d, fz))
    if not dirs:
        return []
    _, d, fz = max(dirs)
    if os.path.exists(os.path.join(d, 'installed.json')):
        return []
    fresh = ((now or time.time()) - os.path.getmtime(fz)) < max_age_h * 3600
    if running is None:
        running = delivery_running()
    return [d] if (fresh or running) else []


# ---------- budsjett ----------
def _load_budgets(path=None):
    try:
        with open(path or BUDGETS) as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def _save_budgets(b, path=None):
    path = path or BUDGETS
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w') as f:
        json.dump(b, f, indent=2, ensure_ascii=False)


def budget_start(task, hours, rounds, path=None, now=None):
    b = _load_budgets(path)
    b[task] = {'start': now or time.time(), 'max_hours': hours, 'max_rounds': rounds,
               'rounds_used': 0, 'estimated_cost': None,
               'note': 'estimated_cost fylles av hovedøkten; penger/tokens måles ikke av gate.py'}
    _save_budgets(b, path)
    return b[task]


def budget_state(task, path=None, now=None):
    e = _load_budgets(path).get(task)
    if not e:
        return None
    el = ((now or time.time()) - e['start']) / 3600.0
    e = dict(e, elapsed_hours=round(el, 2))
    e['over_time'] = el >= e['max_hours']
    e['over_rounds'] = e['rounds_used'] >= e['max_rounds']
    e['exhausted'] = e['over_time'] or e['over_rounds']
    return e


def budget_tick(task, path=None):
    b = _load_budgets(path)
    if task not in b:
        raise KeyError(task)
    b[task]['rounds_used'] += 1
    _save_budgets(b, path)
    return b[task]


def budget_check(task, path=None, now=None):
    """None hvis OK (eller intet budsjett satt), ellers nektelsestekst."""
    s = budget_state(task, path, now)
    if s and s['exhausted']:
        return ('budsjett brukt for %s (%.1f/%s t, %d/%d runder). Noter restfeil i TODO og be om nytt budsjett.'
                % (task, s['elapsed_hours'], s['max_hours'], s['rounds_used'], s['max_rounds']))
    return None


# ---------- git / kjøring ----------
def git(repo, *a, check=True):
    r = subprocess.run(['git', '-C', repo] + list(a), capture_output=True, text=True)
    if check and r.returncode:
        raise RuntimeError('git %s: %s' % (' '.join(a), r.stderr.strip()))
    return r.stdout.strip()


def probe_command(rule, repo, userdir, extra_args=None):
    pd = os.path.join(repo, 'unreal', 'Signal47')
    if rule['kind'] == 'build':
        return ['python3', Q, 'bash', os.path.join(pd, 'Scripts', 'build-editor.sh')]
    ue = (os.environ.get('UE_ROOT') or os.path.join(HOME, '.local/opt/UnrealEngine-5.9.0')) + '/Engine/Binaries/Linux/UnrealEditor'
    args = (extra_args if extra_args is not None else rule['args']).split()
    return (['python3', Q, 'timeout', str(int(rule['timeout_min']) * 60), ue, os.path.join(pd, 'Signal47.uproject'),
             '-game', '-UserDir=' + userdir] + args +
            ['-unattended', '-windowed', '-ResX=1600', '-ResY=900', '-log'])


def build_plan(checks, extras, quick=False):
    order = QUICK_ORDER if quick else ORDER
    plan = [(n, checks[n], None) for n in order]
    for e in extras:
        parts = e.split(':', 2)
        if len(parts) != 3:
            raise SystemExit('--extra vil ha navn:args:pass-regex, fikk %r' % e)
        n, a, rx = parts
        rule = dict(checks['self'], args=a, require=[rx], min_matches=1)
        plan.append((n, rule, a))
    return plan


def report_error(name, text, report):
    """Sammenlign bare spillets egne kontrollinjer med resultatet for denne kjøringen."""
    prefix = r'^(?:\[[0-9.:-]+\]\[ *[0-9]+\])?LogTemp: Display: '
    if not isinstance(report, dict) or report.get('status') != 'PASS':
        return 'mangler bestått sluttrapport'
    rows = report.get('evidence')
    if not isinstance(rows, list) or not all(isinstance(row, dict) for row in rows):
        return 'ugyldig bevisliste'
    evidence = name == 'evidence'
    checks = [r for r in rows if not (evidence and 'crossPoint' in r and 'check' not in r)]
    if not checks or report.get('checks') != len(checks) or any(
            r.get('pass') is not True or not isinstance(r.get('check'), str)
            or type(r.get('stage')) is not int for r in checks):
        return 'mangler kontroll eller har feil i resultatfilen'
    if checks[0]['stage'] != 0:
        return 'første kontroll mangler'
    if evidence:
        points = [r['crossPoint'] for r in rows if 'crossPoint' in r]
        if report.get('crossPointsObserved') != 5 or points != list(range(5)):
            return 'ufullstendig kryssmåling'
        if checks[-1]['stage'] != 77 or report.get('stage') != 78 or report.get('ordinaryContinues', 0) != 1:
            return 'ufullstendig bevisreise'
        if len(re.findall(prefix + r'S47 Evidence PASS stage', text, re.M)) != 1:
            return 'mangler entydig sluttrapport for bevisreisen'
        finish = r'S47 Evidence PASS stage78 checks' + str(len(checks)) + r' walked'
        body = r'S47 Evidence PASS: (.*)$'
        expected = [r['check'] for r in checks]
    else:
        scope, last = {'rx': ('internal-control-native', 84), 'regress': ('full', 31)}[name]
        if report.get('scope') != scope or checks[-1]['stage'] != last:
            return 'forkortet prøve eller feil sluttsteg'
        finish = r'S47 Freeform result PASS:'
        body = r'S47 Freeform PASS stage(\d+): (.*)$'
        expected = [(str(r['stage']), r['check']) for r in checks]
    end = list(re.finditer(prefix + finish, text, re.M))
    lines = list(re.finditer(prefix + body, text, re.M))
    if len(end) != 1 or not lines or lines[-1].end() >= end[0].start():
        return 'mangler entydig sluttlinje etter siste kontroll'
    direct = [m.group(1) if evidence else m.groups() for m in lines]
    if direct != expected:
        return 'resultatfil og direkte kontrollinjer er ulike'


def run_probe(name, rule, repo, extra_args, logdir, stamp):
    log = os.path.join(logdir, name + '.log')
    userdir = '/tmp/s47-mergegate-%s-%s' % (name, stamp)
    cmd = probe_command(rule, repo, userdir, extra_args)
    folder = 'FreeformEvidenceTest' if name == 'evidence' else 'FreeformTest'
    report = os.path.join(userdir, 'Saved', folder, 'result.json')
    existing = os.path.lexists(report)
    t0 = time.time()
    with open(log, 'w') as f:
        rc = 0
        if rule['kind'] != 'build':
            pd = os.path.join(repo, 'unreal', 'Signal47')
            validator = os.path.join(pd, 'Scripts', 'check_engine.py')
            root = os.environ.get('UE_ROOT') or os.path.join(HOME, '.local/opt/UnrealEngine-5.9.0')
            # Guard output cannot count as gameplay evidence.
            with open(os.devnull, "w") as quiet:
                rc = subprocess.run([sys.executable, '-IB', validator, os.path.join(pd, 'Signal47.uproject'), root],
                                    stdout=quiet, stderr=f).returncode
        if not rc:
            rc = subprocess.run(cmd, stdout=f, stderr=subprocess.STDOUT).returncode
    with open(log, errors='replace') as f:
        text = f.read()
    res = judge(rule, text, rc)
    if name in ('rx', 'regress', 'evidence') and res['verdict'] == 'PASS':
        try:
            if existing or os.path.islink(report):
                raise ValueError('gammel resultatfil eller lenke')
            with open(report, encoding='utf-8-sig') as f:
                reason = report_error(name, text, json.load(f))
        except (ValueError, OSError) as exc:
            reason = str(exc)
        if reason:
            res['verdict'] = 'FAIL'
            res['why'].append(reason)
    res.update(name=name, seconds=round(time.time() - t0, 1), log=log)
    return res


# ---------- merge ----------
def write_report(d, rep):
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, 'report.json'), 'w') as f:
        json.dump(rep, f, indent=2, ensure_ascii=False)
    L = ['# Flettegate: %s -> %s' % (rep['branch'], rep['into']), '',
         '**Resultat: %s** %s' % (rep['result'], rep.get('reason', '')), '',
         'Dato: %s, HEAD før: %s, flettecommit: %s, tilbakestilt: %s, pushet: %s' % (
             rep['date'], rep.get('head_before'), rep.get('merge_commit'), rep.get('reset'), rep.get('pushed')), '',
         'PASS: %d, FAIL: %d' % (rep['pass'], rep['fail']), '',
         '| prøve | resultat | tid s | bestått | FAIL-linjer | logg |', '|---|---|---|---|---|---|']
    for p in rep['probes']:
        L.append('| %s | %s | %s | %s | %s | %s |' % (p['name'], p['verdict'], p['seconds'], p['pass_count'],
                                                      p['fail_count'], p['log']))
    for p in rep['probes']:
        if p['verdict'] == 'FAIL':
            L += ['', '## %s: %s' % (p['name'], '; '.join(p['why']))] + ['    ' + x for x in p['fail_lines']]
    with open(os.path.join(d, 'report.md'), 'w') as f:
        f.write('\n'.join(L) + '\n')


def cmd_merge(a):
    repo = os.path.abspath(a.repo)
    today = datetime.date.today().isoformat()
    stamp = time.strftime('%H%M%S')
    d = os.path.join(OUT, '%s-%s' % (today, a.branch.replace('/', '_')))
    plan = build_plan(load_checks(), a.extra or [], quick=getattr(a, 'quick', False))
    rep = {'branch': a.branch, 'into': a.into, 'date': today, 'result': 'NEKTET', 'reason': '', 'probes': [],
           'pass': 0, 'fail': 0, 'head_before': None, 'merge_commit': None, 'reset': False, 'pushed': False}

    def refuse(why):
        rep['reason'] = why
        print('NEKTET: ' + why)
        if not a.dry:
            write_report(d, rep)
        return 2

    task = a.task or a.branch
    bmsg = budget_check(task)
    if bmsg:
        return refuse(bmsg)
    frozen = frozen_deliveries(a.freeze_glob)
    if frozen:
        return refuse('låst leveranse (freeze.json uten installed.json): ' + ', '.join(frozen))
    try:
        if git(repo, 'status', '--porcelain', '--untracked-files=no'):
            return refuse('hovedkopien er ikke ren')
        cur = git(repo, 'rev-parse', '--abbrev-ref', 'HEAD')
        if cur != a.into:
            return refuse('hovedkopien står på %s, ikke %s' % (cur, a.into))
        git(repo, 'rev-parse', '--verify', a.branch + '^{commit}')
        head = git(repo, 'rev-parse', 'HEAD')
    except RuntimeError as e:
        return refuse(str(e))
    rep['head_before'] = head
    if a.dry:
        print('PLAN (--dry): git -C %s merge --no-ff %s  (HEAD %s)' % (repo, a.branch, head[:10]))
        for n, rule, ea in plan:
            print('  %-9s %s' % (n, ' '.join(probe_command(rule, repo, '<fersk>', ea))))
        print('  budsjett %s: %s' % (task, budget_state(task) or 'ikke satt'))
        print('  ved FAIL: reset --hard %s ; rapport i %s ; push: %s' % (head[:10], d, a.push))
        return 0
    r = subprocess.run(['git', '-C', repo, 'merge', '--no-ff', '-m', 'Flett %s (flettegate)' % a.branch, a.branch],
                       capture_output=True, text=True)
    if r.returncode:
        subprocess.run(['git', '-C', repo, 'merge', '--abort'], capture_output=True)
        return refuse('flettekonflikt: ' + (r.stdout + r.stderr).strip()[:300])
    merge_commit = git(repo, 'rev-parse', 'HEAD')
    if budget_state(task):
        budget_tick(task)  # a round is a real build and test run, not a refusal
    rep['merge_commit'] = merge_commit
    os.makedirs(os.path.join(d, 'logs'), exist_ok=True)
    stop = time.time() + a.budget_min * 60 if a.budget_min else None
    # Kjør kompilatorsyntaks og lint før det fulle bygget.
    pre = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'syntaxcheck.sh')
    if os.path.exists(pre) and not getattr(a, 'no_syntax', False):
        t0 = time.time()
        print('syntax   starter (%s)' % time.strftime('%H:%M:%S'), flush=True)
        sr = subprocess.run(['bash', pre, repo, head], capture_output=True, text=True)
        verdict = {0: 'PASS', 2: 'SKIP'}.get(sr.returncode, 'FAIL')
        print('syntax   %s (%ds)' % (verdict, time.time() - t0), flush=True)
        if verdict == 'SKIP':
            print(sr.stdout.strip(), flush=True)
        if verdict == 'FAIL':
            lines = [l for l in sr.stdout.splitlines() if 'error' in l or l.startswith('FAIL')][:12]
            print('\n'.join(lines), flush=True)
            for n2, _r, _e in plan:
                rep['probes'].append({'name': n2, 'verdict': 'FAIL', 'pass_count': 0, 'fail_count': len(lines), 'fail_lines': lines,
                                      'why': ['syntakssjekken feilet før bygget' if n2 == 'build' else 'ikke kjørt: syntakssjekken feilet'],
                                      'rc': 1, 'seconds': 0, 'log': ''})
            plan = []
    for n, rule, ea in plan:
        print('%-9s starter (%s)' % (n, time.strftime('%H:%M:%S')), flush=True)
        if stop and time.time() > stop:
            rep['probes'].append({'name': n, 'verdict': 'FAIL', 'pass_count': 0, 'fail_count': 0, 'fail_lines': [],
                                  'why': ['--budget-min brukt, ikke kjørt'], 'rc': None, 'seconds': 0, 'log': ''})
            break
        res = run_probe(n, rule, repo, ea, os.path.join(d, 'logs'), stamp)
        rep['probes'].append(res)
        print('%-9s %s (%ss)' % (n, res['verdict'], res['seconds']), flush=True)
        if res['verdict'] == 'FAIL' and (n == 'build' or not getattr(a, 'keep_going', False)):
            # Fail fast (Tom 15 November: faster jobs): the rest would only spend motor time on a merge that is reset anyway.
            for n2, _r, _e in plan[len(rep['probes']):]:
                rep['probes'].append({'name': n2, 'verdict': 'FAIL', 'pass_count': 0, 'fail_count': 0, 'fail_lines': [],
                                      'why': ['ikke kjørt: %s feilet først (--keep-going kjører alt)' % n], 'rc': None, 'seconds': 0, 'log': ''})
            break
    rep['pass'] = sum(p['verdict'] == 'PASS' for p in rep['probes'])
    rep['fail'] = len(rep['probes']) - rep['pass']
    if rep['fail'] == 0 and len(rep['probes']) == len(plan):
        rep['result'] = 'PASS'
        if a.push:
            git(repo, 'push', 'origin', a.into)
            rep['pushed'] = True
    else:
        rep['result'] = 'FAIL'
        rep['reason'] = '(%d prøver feilet eller ble ikke kjørt)' % max(rep['fail'], 1)
        if git(repo, 'rev-parse', 'HEAD') == merge_commit:  # bare det vi selv flettet
            git(repo, 'reset', '--hard', head)
            rep['reset'] = True
        else:
            rep['reason'] += ' HEAD er ikke lenger flettecommiten; IKKE tilbakestilt, sjekk manuelt'
    write_report(d, rep)
    print('%s, rapport: %s' % (rep['result'], os.path.join(d, 'report.md')))
    return 0 if rep['result'] == 'PASS' else 1


def cmd_budget(a):
    if a.action == 'start':
        print(json.dumps(budget_start(a.task, a.hours, a.rounds), indent=2))
    elif a.action == 'tick':
        try:
            print(json.dumps(budget_tick(a.task), indent=2))
        except KeyError:
            print('ukjent oppgave')
            return 2
    else:
        for t in ([a.task] if a.task else list(_load_budgets())):
            s = budget_state(t)
            print(t, json.dumps(s) if s else 'ikke satt')
    return 0


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest='cmd', required=True)
    m = sub.add_parser('merge')
    m.add_argument('branch')
    m.add_argument('--no-syntax', action='store_true', help='hopp over Clang-syntaks og lint før bygget')
    m.add_argument('-q', '--quick', action='store_true', help='rask gate: bare syntaks, build og self (standard for vanlig utvikling)')
    m.add_argument('--into', default=DEFAULT_INTO)
    m.add_argument('--repo', default=os.path.join(HOME, 'SIGNAL-47'))
    m.add_argument('--extra', action='append', help='navn:args:pass-regex')
    m.add_argument('--budget-min', type=int, help='maks minutter for alle prøver')
    m.add_argument('--keep-going', action='store_true', help='kjør alle prøver selv om en feiler')
    m.add_argument('--task', help='budsjettnavn (standard: grenens navn)')
    m.add_argument('--freeze-glob', default=FREEZE_GLOB)
    m.add_argument('--push', action='store_true')
    m.add_argument('--dry', action='store_true')
    b = sub.add_parser('budget')
    b.add_argument('action', choices=['start', 'tick', 'status'])
    b.add_argument('task', nargs='?')
    b.add_argument('--hours', type=float, default=2)
    b.add_argument('--rounds', type=int, default=5)
    a = p.parse_args(argv)
    if a.cmd == 'budget' and a.action != 'status' and not a.task:
        p.error('oppgave kreves')
    return cmd_merge(a) if a.cmd == 'merge' else cmd_budget(a)


if __name__ == '__main__':
    sys.exit(main())
