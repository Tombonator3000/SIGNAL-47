#!/usr/bin/env python3
"""One GPU session for the townsfolk's takes, entirely inside the heavy production reservation (as RadioHostVoice/session.py).

VoiceStudio holds about 5 GB of VRAM while it runs, so it runs only while this script holds the HeavyReservation
(Signal47/Scripts/production_lease.py): take the lock, start VoiceStudio headless, do the work, check every take with ASR,
retake the ones that differ (at most two retakes a line), check again, sync the takes for the game, stop the server and
its children, and only then release the lock. The raw bank is imported last, on the CPU.

  q.py python3 session.py --audition          # create the candidates, three sample lines each, ASR them
  q.py python3 session.py                     # every role with a pinned profile: all lines, ASR, retakes, sync, catalog, Raw import
  q.py python3 session.py --role deputy       # one role
  q.py python3 session.py --role deputy --retry ID...   # only these lines (--more N for retakes beyond the usual two)
  q.py python3 session.py --verify            # ASR every take again (after asr-review.json), sync, catalog, Raw import

(q.py is ~/.claude/skills/signal47-nattskift/scripts/q.py.) While another job holds the lock, or the game or an Unreal
editor runs, it prints ReservationBusy and exits 75. It refuses to use or stop a VoiceStudio already listening on the port.
"""
from pathlib import Path
import argparse
import json
import os
import re
import signal
import subprocess
import sys
import time
import urllib.request

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from paths import game_root, ROLES, ROLE_ENV, SYNC, CACHE  # noqa: E402
GAME = game_root()
sys.path.insert(0, str(GAME / 'Scripts'))
import production_lease  # noqa: E402

BACKEND = Path.home() / '.config/VoiceStudio/runtime/project/backend'
PYTHON = BACKEND.parent / '.venv/bin/python'
ENDPOINT = 'http://127.0.0.1:3900'
LOG = CACHE / 'voicestudio-session.log'
SAMPLE = {'deputy': ['DP_first_2', 'DP_map_3', 'DP_green_2'], 'attendant': ['AT_first_1', 'AT_old_2', 'AT_phone_1'],
          'radio_woman': ['RW_first', 'RW_husband_2', 'RW_cattle_2'], 'souvenir_man': ['SM_first', 'SM_crash_2', 'SM_seen_4']}


def say(**value):
    print(json.dumps(value, ensure_ascii=False), flush=True)


def listening():
    try:
        urllib.request.urlopen(ENDPOINT + '/profiles', timeout=3).read()
        return True
    except OSError:
        return False


def busy_process():
    listing = subprocess.run(['ps', '-eo', 'stat=,comm='], capture_output=True, text=True).stdout
    for row in listing.splitlines():
        stat, _, comm = row.strip().partition(' ')
        if not stat.startswith('Z') and (comm.strip() == 'Signal47' or comm.strip().startswith('UnrealEditor')):
            return comm.strip()
    return None


def run(env, *args, check=True):
    say(step=' '.join(args))
    result = subprocess.run([sys.executable, '-B', *args], cwd=HERE, env=env, text=True, capture_output=True)
    tail = (result.stdout + result.stderr).strip().splitlines()[-4:]
    say(returncode=result.returncode, tail=tail)
    if check and result.returncode:
        raise RuntimeError(f'{args[0]} failed ({result.returncode})')
    return result


def stop(server):
    if server.poll() is None:
        os.killpg(server.pid, signal.SIGTERM)
        try:
            server.wait(timeout=40)
        except subprocess.TimeoutExpired:
            os.killpg(server.pid, signal.SIGKILL)
            server.wait(timeout=20)
    for _ in range(20):
        if not listening():
            break
        time.sleep(1)
    used = subprocess.run(['nvidia-smi', '--query-gpu=memory.used', '--format=csv,noheader'], capture_output=True, text=True).stdout.strip()
    say(server='stopped', listening=listening(), vram_used=used)


def role_session(env, role, args):
    meta = HERE / role
    env = {**env, ROLE_ENV: role}
    bumps, attempt = {}, 0
    while not args.retry and not args.verify:
        result = run(env, 'generate.py', '--role', role, check=False)
        if not result.returncode:
            break
        silent = re.search(r'No meaningful speech energy: (\w+?)\.[0-9a-f]+\.wav', result.stdout + result.stderr)
        if silent and bumps.get(silent.group(1), 0) < 3:
            line = silent.group(1)
            bumps[line] = bumps.get(line, 0) + 1
            run(env, 'generate.py', '--role', role, '--retake', line, '--only', line, '--reason', 'No meaningful speech energy (a silent take)', check=False)
            continue
        attempt += 1
        if attempt == 3:
            raise RuntimeError(f'generate.py --role {role} failed ({result.returncode})')
    if args.retry:
        failing = list(args.retry)
    elif args.verify:
        run(env, 'verify.py', '--role', role, check=False)
        failing = []
    else:
        run(env, 'verify.py', '--role', role, check=False)
        report = json.loads((meta / 'verification.json').read_text())
        failing = [k for k in report['failures'] if any(p.startswith('ASR differs') for p in report['takes'][k]['problems'])]
    if failing:
        retakes = json.loads((meta / 'retakes.json').read_text()).get('cues', {}) if (meta / 'retakes.json').exists() else {}
        problems = json.loads((meta / 'verification.json').read_text())['takes']
        for line in failing:
            left = max(0, args.attempts - 1 + args.more - len(retakes.get(line, {}).get('history', [])))
            level = [p for p in problems.get(line, {}).get('problems', []) if not p.startswith('ASR differs')]
            if level and left:
                run(env, 'generate.py', '--role', role, '--retake', line, '--only', line, '--reason', '; '.join(level)[:200], check=False)
                left -= 1
            run(env, 'generate.py', '--role', role, '--only', line, '--until-asr', line, '--attempts', str(left + 1), check=False)
        run(env, 'verify.py', '--role', role, check=False)  # every take: the role's report stays whole
    report = json.loads((meta / 'verification.json').read_text())
    say(role=role, status=report['status'], present=report['present_takes'], missing=report['missing'],
        failures=report['failures'], asr=report['asr_summary'])
    if not args.no_import:
        run(env, 'generate.py', '--role', role, '--sync', str(GAME / 'Content/Audio' / SYNC / role))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--attempts', type=int, default=3, help='ASR checks per mismatching line (3: at most two retakes)')
    parser.add_argument('--audition', action='store_true', help='create the candidates and render the sample lines only')
    parser.add_argument('--more', type=int, default=0)
    parser.add_argument('--retry', nargs='*', default=[])
    parser.add_argument('--verify', action='store_true', help='only ASR-check every take again (after asr-review.json changed), sync, catalog')
    parser.add_argument('--no-import', action='store_true', help='no sync to Content/Audio, no catalog and no Raw import: the takes stay in the cache')
    parser.add_argument('--role', choices=sorted(ROLES), action='append', default=[])
    args = parser.parse_args()
    if args.retry and len(args.role) != 1:
        raise SystemExit('--retry needs exactly one --role')
    casting = json.loads((HERE / 'casting.json').read_text())['profiles']
    roles = args.role or [r for r in ROLES if args.audition or casting[r].get('profile_id')]
    reservation = production_lease.HeavyReservation(f'town voices ({", ".join(roles)}): VoiceStudio session (TownVoices/session.py)')
    try:
        reservation.acquire()
    except production_lease.ReservationBusy as error:
        print(f'ReservationBusy: {error}', file=sys.stderr)
        return 75
    server = None
    try:
        name = busy_process()
        if name:
            print(f'ReservationBusy: {name} is running', file=sys.stderr)
            return 75
        if listening():
            raise SystemExit('A VoiceStudio is already listening on 3900; not ours to use or stop')
        env = {**os.environ, **reservation.environment()}
        env.pop('SIGNAL47_TOWNVOICE_VOICE', None)
        LOG.parent.mkdir(parents=True, exist_ok=True)
        server = subprocess.Popen([str(PYTHON), 'main.py'], cwd=BACKEND, env=env, stdout=LOG.open('ab'),
                                  stderr=subprocess.STDOUT, start_new_session=True)
        for _ in range(180):
            if listening():
                break
            if server.poll() is not None:
                raise RuntimeError('VoiceStudio exited during start; see ' + str(LOG))
            time.sleep(1)
        else:
            raise RuntimeError('VoiceStudio did not answer within 180 s')
        say(server='listening', pid=server.pid)
        if args.audition:
            run(env, 'create_profiles.py')
            for role in roles:
                for cand in casting[role]['candidates']:
                    e = {**env, ROLE_ENV: role}
                    if run(e, 'generate.py', '--role', role, '--voice', cand, '--only', *SAMPLE[role], check=False).returncode:
                        run(e, 'generate.py', '--role', role, '--voice', cand, '--only', *SAMPLE[role], check=False)
                    run(e, 'verify.py', '--role', role, '--voice', cand, '--only', *SAMPLE[role], check=False)
        else:
            for role in roles:
                role_session(env, role, args)
    finally:
        if server is not None:
            stop(server)
        reservation.release()
        say(reservation='released')
    if not args.audition and not args.no_import:
        run(os.environ, 'catalog.py')
        run(os.environ, 'catalog.py', '--import-raw', str(GAME / 'Content/Audio/Raw'))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
