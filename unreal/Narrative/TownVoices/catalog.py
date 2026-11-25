#!/usr/bin/env python3
"""The townsfolk's designed takes as the "townvoices" voice bank (VOICE-DESIGNED-20261123).

FS47NpcDialogue (FS47RadioVoice, kind ensemble) reads Content/Audio/Raw/voices.json["townvoices"] and finds a line by its
role (the voice, FS47NpcDialogue::CharacterSpeakers' key, the person's id in FS47Caliche) and exact text. The bank holds every
role's lines of manifest.json with status voice, each with a take that is there and agrees with that role's takes.json
(verify.py: hash, length, speech start and end). An alias needs no clip of its own (same voice and text). A line without
one stays text in the game, and a reply with one such line is text as a whole. The committed catalog.json holds no audio.

  python3 catalog.py                      # catalog.json from the roles' takes.json and the synced WAVs
  python3 catalog.py --check              # fail if catalog.json is out of date
  python3 catalog.py --import-raw <Signal47>/Content/Audio/Raw
                                          # copy the WAVs to Raw/voice/townvoices, publish voices.json["townvoices"]
  python3 catalog.py --self-test          # made-up takes in a temporary folder; nothing else touched

Takes are read from <Signal47>/Content/Audio/TownVoices/<role> (generate.py --sync), else the cache. Other banks in
voices.json are kept. Never a retired clone's name (stack, stanton, lynch) as a voice.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import sys
import tempfile
import wave

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from paths import game_root, ROLES, BANK, FOLDER, SYNC, CACHE  # noqa: E402

RATE = 48000
RETIRED = {'bacall', 'price', 'lynch', 'kinski', 'stack', 'stanton', 'serling', 'serling-intro', 'ensemble'}


def clean(text):
    return ' '.join(text.split())


def read_json(path, default=None):
    return json.loads(path.read_text(encoding='utf-8')) if path.exists() else default


def wavs_for(role):
    synced = game_root() / 'Content/Audio' / SYNC / role
    if synced.is_dir() and any(synced.glob('*.wav')):
        return synced
    return CACHE / role / role / 'takes'


def catalog(manifest, takes_by_role, wavs_by_role):
    lines = [l for l in manifest['lines'] if l['status'] == 'voice']
    clips, skipped, lookup = [], {}, {}
    for line in lines:
        role, line_id = line['role'], line['id']
        if role in RETIRED or role not in ROLES:
            raise ValueError(f'{line_id}: role {role!r} is not a designed voice')
        key = (role, clean(line['text']))
        if key in lookup:
            raise ValueError(f'Text lookup collision: {line_id} and {lookup[key]}')
        lookup[key] = line_id
        meta = (takes_by_role.get(role) or {}).get('takes', {}).get(line_id)
        path = Path(wavs_by_role[role]) / f'{line_id}.wav'
        if not meta:
            skipped[line_id] = 'no take in takes.json'
            continue
        if not path.is_file():
            skipped[line_id] = 'no WAV'
            continue
        try:
            with wave.open(str(path), 'rb') as wav:
                if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getcomptype()) != (1, 2, RATE, 'NONE'):
                    skipped[line_id] = 'not 48 kHz PCM16 mono'
                    continue
                frames = wav.getnframes()
                if len(wav.readframes(frames)) != frames * 2:
                    skipped[line_id] = 'truncated'
                    continue
        except (wave.Error, EOFError) as exc:
            skipped[line_id] = f'unreadable: {exc}'
            continue
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        duration = frames / RATE
        if digest != meta.get('sha256') or abs(float(meta.get('duration_seconds', -1)) - duration) > 1 / RATE:
            skipped[line_id] = 'stale: WAV differs from takes.json'
            continue
        start, end = meta.get('speech_start_seconds'), meta.get('speech_end_seconds')
        if not (isinstance(start, (int, float)) and isinstance(end, (int, float)) and 0 <= start < end <= duration):
            skipped[line_id] = 'no valid speech window'
            continue
        clips.append({'id': line_id, 'text': line['text'], 'voice': role, 'speaker': line['speaker'], 'channel': line['channel'],
                      'file': f'{line_id}.wav', 'asset': f'v_{line_id}', 'raw': f'voice/{BANK}/{line_id}.wav',
                      'duration': duration, 'frames': frames, 'sha256': digest,
                      'speech_start_seconds': start, 'speech_end_seconds': end,
                      'kind': line.get('kind'), 'source': line.get('source'), 'reuse_of': None,
                      '_from': str(path)})
    per_role = {r: sum(c['voice'] == r for c in clips) for r in ROLES}
    return {BANK: {'folder': FOLDER,
                   'catalog': {'version': 1, 'voice': 'The townsfolk of Caliche, original designed synthetic voices (TownVoices)', 'clips': clips},
                   'validation': {'pack_id': 'signal47_town_voices', 'roles': per_role, 'line_count': len(lines),
                                  'clip_count': len(clips), 'skipped': skipped,
                                  'sample_rate_hz': RATE, 'sample_format': 'PCM16', 'channels': 1, 'human_listened': False,
                                  'scope': 'The Caliche townsfolk\'s lines in their conversations (S47Caliche.cpp, People()): the deputy, '
                                           'the attendant, the woman at the laundromat and the souvenir man. Aliases share a clip by text.'}}}


def strip(entry):
    """The entry as published: without the local source path of each take."""
    out = json.loads(json.dumps(entry))
    for clip in out[BANK]['catalog']['clips']:
        clip.pop('_from', None)
    return out


def build(wavs=None, takes=None):
    manifest = read_json(HERE / 'manifest.json')
    takes = takes or {r: read_json(HERE / r / 'takes.json', {'takes': {}}) for r in ROLES}
    wavs = wavs or {r: wavs_for(r) for r in ROLES}
    return catalog(manifest, takes, wavs)


def import_raw(entry, target):
    """Copy the takes into target/voice/townvoices and publish voices.json["townvoices"]; every other bank stays as it was."""
    target = Path(target)
    index = target / 'voices.json'
    before = read_json(index, {})
    folder = target / 'voice' / BANK
    folder.mkdir(parents=True, exist_ok=True)
    keep = set()
    for clip in entry[BANK]['catalog']['clips']:
        destination = target / clip['raw']
        shutil.copyfile(clip['_from'], destination)
        if hashlib.sha256(destination.read_bytes()).hexdigest() != clip['sha256']:
            raise ValueError(f'Imported recording hash mismatch: {clip["id"]}')
        keep.add(destination.name)
    for old in folder.glob('*.wav'):
        if old.name not in keep:
            old.unlink()
    after = {**before, **strip(entry)}
    with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', dir=target, prefix=f'.voices-{BANK}-', delete=False) as stream:
        json.dump(after, stream, ensure_ascii=False, indent=1, allow_nan=False)
        stream.write('\n')
        temporary = Path(stream.name)
    os.replace(temporary, index)
    actual = read_json(index)
    if any(actual.get(k) != v for k, v in before.items() if k != BANK):
        raise ValueError('Unrelated voice bank changed')
    return len(entry[BANK]['catalog']['clips'])


def lookup(entry, voice, text):
    """The clip FS47RadioVoice (kind ensemble) would find: by voice and exact text."""
    return next((c for c in entry[BANK]['catalog']['clips'] if c['voice'] == voice and clean(c['text']) == clean(text)), None)


def self_test():
    ok = True

    def check(cond, what):
        nonlocal ok
        print(('ok' if cond else 'FAIL') + ' townvoices catalog: ' + what)
        ok &= bool(cond)

    manifest = read_json(HERE / 'manifest.json')
    line = next(l for l in manifest['lines'] if l['role'] == 'deputy' and l['status'] == 'voice')
    alias = next((l for l in manifest['lines'] if l['status'] == 'alias'), None)
    with tempfile.TemporaryDirectory(prefix='s47-townvoices-catalog-') as tmp:
        tmp = Path(tmp)
        wavs = {r: tmp / r for r in ROLES}
        for p in wavs.values():
            p.mkdir()
        raw = tmp / 'Raw'
        raw.mkdir()
        empty = catalog(manifest, {}, wavs)
        check(empty[BANK]['catalog']['clips'] == [] and empty[BANK]['folder'] == FOLDER, 'no takes: an empty bank')
        path = wavs['deputy'] / f"{line['id']}.wav"
        with wave.open(str(path), 'wb') as wav:
            wav.setnchannels(1); wav.setsampwidth(2); wav.setframerate(RATE); wav.writeframes(b'\0\0' * RATE)
        takes = {'deputy': {'takes': {line['id']: {'sha256': hashlib.sha256(path.read_bytes()).hexdigest(), 'duration_seconds': 1.0,
                                                   'speech_start_seconds': 0.08, 'speech_end_seconds': 0.8}}}}
        one = catalog(manifest, takes, wavs)
        clip = lookup(one, 'deputy', '  ' + line['text'])
        check(clip is not None and clip['raw'] == f"voice/{BANK}/{line['id']}.wav" and clip['speaker'] == 'THE DEPUTY',
              'one take: found by voice and text, with its raw path')
        check(lookup(one, 'attendant', line['text']) is None, 'another role with the same words finds nothing')
        if alias:
            check(not any(c['id'] == alias['id'] for c in one[BANK]['catalog']['clips']), 'an alias has no clip of its own')
        stale = json.loads(json.dumps(takes))
        stale['deputy']['takes'][line['id']]['sha256'] = '0' * 64
        check(catalog(manifest, stale, wavs)[BANK]['validation']['skipped'][line['id']].startswith('stale'), 'a stale take is left out and named')
        (raw / 'voices.json').write_text(json.dumps({'dale': {'folder': '/Game/Audio/Voice/Dale', 'catalog': {'clips': []}}}))
        (raw / 'voice' / BANK).mkdir(parents=True)
        (raw / 'voice' / BANK / 'OLD.wav').write_bytes(b'old')
        check(import_raw(one, raw) == 1, 'imported the take')
        after = json.loads((raw / 'voices.json').read_text())
        check(after['dale'] == {'folder': '/Game/Audio/Voice/Dale', 'catalog': {'clips': []}} and len(after[BANK]['catalog']['clips']) == 1
              and '_from' not in after[BANK]['catalog']['clips'][0], 'voices.json: the other banks as they were, the bank without local paths')
        check([p.name for p in (raw / 'voice' / BANK).iterdir()] == [f"{line['id']}.wav"], 'Raw/voice/townvoices: no take left over from before')
        check(BANK not in RETIRED and not (set(ROLES) & RETIRED), 'no role or bank has a retired clone\'s name')
    return ok


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--check', action='store_true')
    p.add_argument('--import-raw', type=Path)
    p.add_argument('--self-test', action='store_true')
    a = p.parse_args()
    if a.self_test:
        raise SystemExit(0 if self_test() else 1)
    entry = build()
    text = json.dumps(strip(entry), ensure_ascii=False, indent=2, allow_nan=False) + '\n'
    output = HERE / 'catalog.json'
    if a.check:
        if not output.exists() or output.read_text(encoding='utf-8') != text:
            raise SystemExit('Catalog differs from the takes and the manifest: run catalog.py')
    else:
        output.write_text(text, encoding='utf-8')
    if a.import_raw and (CACHE / 'HOLD_CONTENT').exists():
        raise SystemExit(f"{CACHE / 'HOLD_CONTENT'} exists: a delivery is packaging, so nothing is imported under Content/ now")
    if a.import_raw:
        print('Imported recordings:', import_raw(entry, a.import_raw))
    v = entry[BANK]['validation']
    print(f'{"PASS" if v["clip_count"] else "EMPTY"}: {v["clip_count"]} of {v["line_count"]} town clips with a take ({BANK}, {v["roles"]}); '
          f'{len(v["skipped"])} as text')
