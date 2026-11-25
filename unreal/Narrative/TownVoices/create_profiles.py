#!/usr/bin/env python3
"""Create the townsfolk's voice candidates in the local VoiceStudio, and pin the chosen one per role (VOICE-DESIGNED-20261123).

The candidates are in casting.json here (profiles.<role>.candidates): pure OmniVoice voice designs (gender, age, pitch,
American accent), each with an identity sample read from an original script written for this project. No human
recording, no reference of any real person, nothing from the retired clones (stack, stanton, lynch). Creating a design
renders its identity sample (seed 42) on the GPU: run it through session.py (or q.py), never while Tom plays.

  python3 create_profiles.py                          # create every candidate not created yet
  python3 create_profiles.py --only deputy_flat
  python3 create_profiles.py --pin deputy deputy_flat # the choice -> casting.json profiles.deputy

profiles.json records what was created (profile id, name, kind, reference hash, transcript, tags). A copy of each identity
sample is kept outside Git in ~/.cache/signal47-town-voices/profiles. Nothing existing is changed or deleted in VoiceStudio.
"""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import sys
import urllib.request
import uuid

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from paths import ROLES, CACHE  # noqa: E402
CASTING = HERE / 'casting.json'


def form(fields):
    boundary = 'signal47-town-' + uuid.uuid4().hex
    body = b''
    for key, value in fields.items():
        body += f'--{boundary}\r\nContent-Disposition: form-data; name="{key}"\r\n\r\n{value}\r\n'.encode()
    return body + f'--{boundary}--\r\n'.encode(), 'multipart/form-data; boundary=' + boundary


def create(endpoint, name, spec):
    if spec['kind'] != 'design':
        raise SystemExit(f'{name}: only voice designs are allowed (no clones, no reference recordings)')
    fields = {'name': f'SIGNAL 47 town voice candidate {name} (synthetic design)', 'kind': 'design', 'language': spec['language'],
              'instruct': spec['instruct'], 'vd_states': json.dumps(spec['vd_states']), 'ref_text': spec['sample_script']}
    body, content_type = form(fields)
    request = urllib.request.Request(endpoint + '/profiles', data=body, headers={'Content-Type': content_type}, method='POST')
    record = json.load(urllib.request.urlopen(request, timeout=600))
    reference = urllib.request.urlopen(endpoint + f"/profiles/{record['id']}/audio", timeout=600).read()
    if len(reference) < 1000:
        raise SystemExit(f'{name}: no reference audio came back')
    record = json.load(urllib.request.urlopen(endpoint + f"/profiles/{record['id']}", timeout=60))
    keep = CACHE / 'profiles'
    keep.mkdir(parents=True, exist_ok=True)
    (keep / f'{name}.{record["id"]}.wav').write_bytes(reference)
    return {'profile_id': record['id'], 'profile_name': record['name'], 'kind': record['kind'],
            'reference_sha256': hashlib.sha256(reference).hexdigest(), 'reference_bytes': len(reference),
            'reference_text': record.get('ref_text', ''), 'instruct': record.get('instruct', ''),
            'language': record.get('language'), 'created_utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
            'human_listened': False}


def pin(role, name, registry, by):
    created = json.loads(registry.read_text())['profiles'] if registry.exists() else {}
    casting = json.loads(CASTING.read_text())
    if role not in casting['profiles'] or name not in casting['profiles'][role]['candidates']:
        raise SystemExit(f'{name} is not a candidate of {role}')
    if name not in created:
        raise SystemExit(f'{name} has not been created yet')
    chosen = created[name]
    casting['profiles'][role].update({'status': 'pinned', 'profile_id': chosen['profile_id'], 'profile_name': chosen['profile_name'],
                                      'kind': chosen['kind'], 'reference_sha256': chosen['reference_sha256'],
                                      'proposed_candidate': name, 'chosen_by_nb': by})
    CASTING.write_text(json.dumps(casting, ensure_ascii=False, indent=2) + '\n')
    print(json.dumps({'pinned': name, 'role': role, **{k: chosen[k] for k in ('profile_id', 'profile_name', 'kind', 'reference_sha256')}}))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--endpoint', default='http://127.0.0.1:3900')
    parser.add_argument('--only', nargs='*', default=[])
    parser.add_argument('--pin', nargs=2, metavar=('ROLE', 'CANDIDATE'))
    parser.add_argument('--by', default='Valgt av agenten etter ASR, uten lytting (UNVERIFIED); Tom velger etter lytting.')
    parser.add_argument('--registry', type=Path, default=HERE / 'profiles.json')
    args = parser.parse_args()
    if args.pin:
        pin(*args.pin, args.registry, args.by)
        return
    sys.argv = [sys.argv[0], '--role', next(iter(ROLES))]
    import generate  # noqa: E402  (the same busy guard and the base's profile list)
    generate.refuse_while_busy([])
    registry = json.loads(args.registry.read_text()) if args.registry.exists() else {
        'version': 1, 'note_nb': 'Laget av create_profiles.py. Kandidatprofiler for byfolkets egne designede stemmer; se casting.json profiles.<rolle>.candidates.',
        'profiles': {}}
    live = {p['id'] for p in generate.base.profile_list(args.endpoint)}
    for role, profile in json.loads(CASTING.read_text())['profiles'].items():
        for name, spec in profile['candidates'].items():
            if args.only and name not in args.only:
                continue
            if registry['profiles'].get(name, {}).get('profile_id') in live:
                print(json.dumps({'candidate': name, 'exists': registry['profiles'][name]['profile_id']}))
                continue
            registry['profiles'][name] = {**create(args.endpoint, name, spec), 'role': role}
            temporary = args.registry.with_suffix('.tmp')
            temporary.write_text(json.dumps(registry, ensure_ascii=False, indent=2) + '\n')
            temporary.replace(args.registry)
            print(json.dumps({'candidate': name, **registry['profiles'][name]}, ensure_ascii=False), flush=True)


if __name__ == '__main__':
    main()
