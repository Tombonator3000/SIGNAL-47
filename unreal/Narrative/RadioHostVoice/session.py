#!/usr/bin/env python3
"""One GPU session for the 1420 host's takes, entirely inside the heavy production reservation (as DaleVoice/session.py).

VoiceStudio holds about 5 GB of VRAM while it runs, which is enough to make Unreal run out
of video memory (14:26, 9 November). So the server runs only while this script holds the
HeavyReservation (Signal47/Scripts/production_lease.py): take the lock, start VoiceStudio
headless, generate the missing takes, check every take with ASR, retake the ones that
differ (--until-asr), check again, sync the takes for the game, then stop the server and
its children. Only after that is the lock released. The raw bank is imported last, on the CPU.

  q.py python3 session.py --audition     # create the design candidates, 4 sample lines each, ASR them
  q.py python3 session.py                # every line with the pinned profile radiohost (--attempts 3: two retakes)
  q.py python3 session.py --set town     # EARL-TOWN-20261118: Earl in town, the same profile, bank radiohost-town

(q.py is ~/.claude/skills/signal47-nattskift/scripts/q.py.)

While another job holds the lock, or the game or an Unreal editor runs, it prints
ReservationBusy and exits 75, so q.py tries again later. It refuses to use or stop a
VoiceStudio that is already listening on the port: that one is not ours to stop.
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
from paths import game_root, SETS, SET_ENV  # noqa: E402
GAME = game_root()
sys.path.insert(0, str(GAME / 'Scripts'))
import production_lease  # noqa: E402

BACKEND = Path.home() / '.config/VoiceStudio/runtime/project/backend'
PYTHON = BACKEND.parent / '.venv/bin/python'
ENDPOINT = 'http://127.0.0.1:3900'
LOG = Path.home() / '.cache/signal47-radiohost-voice/voicestudio-session.log'
# The audition: the same four lines for every candidate (calm, warm, urgent, the sign-off).
SAMPLE = ['NL_e01', 'NL_e15', 'NL_f01_host', 'RA_sign_off_seq_2']


def say(**value):
    print(json.dumps(value, ensure_ascii=False), flush=True)


def listening():
    try:
        urllib.request.urlopen(ENDPOINT + '/profiles', timeout=3).read()
        return True
    except OSError:
        return False


def busy_process():
    sys.argv = [sys.argv[0]]
    import generate  # noqa: E402  (RadioHostVoice/generate.py: the game or a live Unreal process)
    return generate.busy_process()


def run(env, *args, check=True):
    say(step=' '.join(args))
    result = subprocess.run([sys.executable, '-B', *args], cwd=HERE, env=env, text=True, capture_output=True)
    tail = (result.stdout + result.stderr).strip().splitlines()[-4:]
    say(returncode=result.returncode, tail=tail)
    if check and result.returncode:
        raise RuntimeError(f'{args[0]} failed ({result.returncode})')
    return result


def asr_failures(meta=HERE):
    report = json.loads((meta / 'verification.json').read_text())
    return report, [k for k in report['failures'] if any(p.startswith('ASR differs') for p in report['takes'][k]['problems'])]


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
    used = subprocess.run(['nvidia-smi', '--query-gpu=memory.used', '--format=csv,noheader'],
                          capture_output=True, text=True).stdout.strip()
    say(server='stopped', listening=listening(), vram_used=used)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--attempts', type=int, default=3, help='ASR checks per mismatching line (3: at most two retakes)')
    parser.add_argument('--audition', action='store_true', help='create the candidates and render the sample lines only')
    parser.add_argument('--more', type=int, default=0, help='with --retry: this many retakes a line beyond the usual two (on the word of the coordinator or Tom)')
    parser.add_argument('--retry', nargs='*', default=[], help='only these lines: ASR retakes (at most two a line in all), verify, sync, catalog')
    parser.add_argument('--set', dest='which', choices=sorted(SETS), default='radio', help='radio (1420 AM) or town (Earl in Caliche)')
    args = parser.parse_args()
    if args.audition and args.which != 'radio':
        raise SystemExit('--audition is for the 1420 candidates only')
    spec = SETS[args.which]
    meta = HERE / spec['meta']
    reservation = production_lease.HeavyReservation(f'1420 host voice ({args.which}): VoiceStudio session (RadioHostVoice/session.py)')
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
        env.pop('SIGNAL47_RADIOHOST_VOICE', None)
        env[SET_ENV] = args.which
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
            for name in json.loads((HERE / 'profiles.json').read_text())['profiles']:
                # One retry: VoiceStudio can report a passing out-of-memory between the TTS and ASR models (17 November).
                if run(env, 'generate.py', '--voice', name, '--only', *SAMPLE, check=False).returncode:
                    run(env, 'generate.py', '--voice', name, '--only', *SAMPLE, check=False)
                run(env, 'verify.py', '--voice', name, '--only', *SAMPLE, check=False)
        else:
            # resumable: a passing out-of-memory only costs the take it hit. RADIOHOST-WEATHERED-20261118: a seed that renders a
            # short word (a time part) as silence ("No meaningful speech energy") moves that line to the next seed, at most
            # three times a line, and the run goes on.
            bumps, attempt = {}, 0
            while not args.retry:
                result = run(env, 'generate.py', check=False)
                if not result.returncode:
                    break
                silent = re.search(r'No meaningful speech energy: (\w+?)\.[0-9a-f]+\.wav', result.stdout + result.stderr)
                if silent and bumps.get(silent.group(1), 0) < 3:
                    line = silent.group(1)
                    bumps[line] = bumps.get(line, 0) + 1
                    run(env, 'generate.py', '--retake', line, '--only', line, '--reason',
                        'No meaningful speech energy (a silent take)', check=False)
                    continue
                attempt += 1
                if attempt == 3:
                    raise RuntimeError(f'generate.py failed ({result.returncode})')
            say(silent_retakes=bumps)
            if args.retry:
                failing = list(args.retry)
            else:
                run(env, 'verify.py', check=False)
                report, failing = asr_failures(meta)
            if failing:
                # One line at a time, so that a retake that fails (a silent take) does not stop the others; never more than
                # two retakes a line in all (retakes.json), whatever earlier sessions already did.
                retakes = json.loads((meta / 'retakes.json').read_text()).get('cues', {}) if (meta / 'retakes.json').exists() else {}
                problems = json.loads((meta / 'verification.json').read_text())['takes']
                for line in failing:
                    left = max(0, args.attempts - 1 + args.more - len(retakes.get(line, {}).get('history', [])))
                    level = [p for p in problems.get(line, {}).get('problems', []) if not p.startswith('ASR differs')]
                    if level and left:  # a level or edge fault: ASR alone would keep the take, so the next seed first
                        run(env, 'generate.py', '--retake', line, '--only', line, '--reason', '; '.join(level)[:200], check=False)
                        left -= 1
                    run(env, 'generate.py', '--only', line, '--until-asr', line, '--attempts', str(left + 1), check=False)
                run(env, 'verify.py', *(['--only', *failing] if args.retry else []), check=False)
                report, failing = asr_failures(meta)
            report = json.loads((meta / 'verification.json').read_text())
            say(status=report['status'], present=report['present_takes'], missing=report['missing'],
                failures=report['failures'], asr=report['asr_summary'])
            run(env, 'generate.py', '--sync', str(GAME / 'Content/Audio' / spec['sync']))
    finally:
        if server is not None:
            stop(server)
        reservation.release()
        say(reservation='released')
    # CPU only, after the GPU is free again.
    if not args.audition:
        run(os.environ, 'catalog.py', '--set', args.which)
        run(os.environ, 'catalog.py', '--set', args.which, '--import-raw', str(GAME / 'Content/Audio/Raw'))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
