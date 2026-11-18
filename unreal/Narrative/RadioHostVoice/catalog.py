#!/usr/bin/env python3
"""The 1420 host's own designed takes as the "radiohost" voice bank (RADIOHOST-20261117).

FS47Radio's HostBank (FS47RadioVoice, kind host) reads Content/Audio/Raw/voices.json["radiohost"] and finds a
line of Earl's by its exact text; a station call with the time in it is put together from the time bank
(templates + timeBank, the same catalog shape the old bank had). The bank holds the Freeform lines of
manifest.json with status voice, time_part or time_frame, each with a take that is there and agrees with
takes.json (verify.py: hash, length, speech start and end). A line without one stays text in the game (with
the station's chatter), never the old artbell clone. No takes at all: an empty bank, which the game treats as
no bank. The committed catalog.json holds no audio.

  python3 catalog.py                       # catalog.json from takes.json and the synced WAVs
  python3 catalog.py --check               # fail if catalog.json is out of date
  python3 catalog.py --import-raw <Signal47>/Content/Audio/Raw
                                           # copy the WAVs to Raw/voice/radiohost, publish voices.json["radiohost"]
  python3 catalog.py --voice radiohost_low --import-raw <Signal47>/Content/Audio/Raw
                                           # an audition candidate's takes from the cache, for a listen
  python3 catalog.py --self-test           # made-up takes in a temporary folder; nothing else touched
  python3 catalog.py --set town ...        # EARL-TOWN-20261118: Earl in town as the bank "radiohost-town" (FS47EarlDialogue,
                                           # kind earl): the manifest's pack town, town/takes.json, Content/Audio/RadioHostTownVoice,
                                           # Raw/voice/radiohost-town. The same voice; no time bank. Never the artbell-town clone.

Takes are read from --wavs, else <Signal47>/Content/Audio/RadioHostVoice (generate.py --sync) for the voice
radiohost, else ~/.cache/signal47-radiohost-voice/<voice>/takes. <Signal47> is this checkout's, or the main
copy's when this is a sparse worktree without Content/Audio (paths.py). Other banks in voices.json are kept.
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
from paths import game_root, SETS  # noqa: E402

CACHE = Path.home() / '.cache/signal47-radiohost-voice'
BANK = 'radiohost'
FOLDER = '/Game/Audio/Voice/RadioHost'
RATE = 48000
SPOKEN = ('voice', 'time_part', 'time_frame')


def clean(text):
    """As FS47RadioVoice::Clean keeps a text: whitespace made single."""
    return ' '.join(text.split())


def meta_for(voice, which='radio'):
    return HERE / SETS[which]['meta'] if voice == BANK else CACHE / SETS[which]['cache'] / voice / 'meta'


def wavs_for(voice, which='radio'):
    if voice == BANK:
        synced = game_root() / 'Content/Audio' / SETS[which]['sync']
        if synced.is_dir() and any(synced.glob('*.wav')):
            return synced
    return CACHE / SETS[which]['cache'] / voice / 'takes'


def bank_of(entry):
    (name,) = entry.keys()
    return name


def read_json(path, default=None):
    return json.loads(path.read_text(encoding='utf-8')) if path.exists() else default


def catalog(manifest, takes, wav_dir, voice=BANK, which='radio'):
    """The "radiohost" bank entry (or, for the set town, "radiohost-town"). Takes missing, stale or of the wrong format
    are left out and named."""
    spec = SETS[which]
    bank = spec['bank']
    lines = [l for l in manifest['lines'] if l.get('pack') == spec['pack'] and l.get('status') in SPOKEN]
    ids = [l['id'] for l in lines]
    if len(set(ids)) != len(ids):
        raise ValueError(f'Duplicate {spec["pack"]} line ids in manifest.json')
    measured = (takes or {}).get('takes', {})
    clips, skipped, lookup = [], {}, {}
    for line in lines:
        line_id = line['id']
        key = clean(line['text'])
        if line['status'] != 'time_part':  # hours and minutes are found by id (ten, eleven and twelve are both)
            if key in lookup:
                raise ValueError(f'Text lookup collision: {line_id} and {lookup[key]}')
            lookup[key] = line_id
        meta = measured.get(line_id)
        path = Path(wav_dir) / f'{line_id}.wav'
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
        clips.append({'id': line_id, 'text': line['text'], 'voice': bank, 'channel': line['channel'],
                      'file': f'{line_id}.wav', 'asset': f'v_{line_id}', 'raw': f'voice/{bank}/{line_id}.wav',
                      'duration': duration, 'frames': frames, 'sha256': digest,
                      'speech_start_seconds': start, 'speech_end_seconds': end,
                      'kind': line.get('kind'), 'source': line.get('source'), 'reuse_of': None})
    have = {c['id'] for c in clips}
    by_id = {l['id']: l for l in lines}
    # FS47RadioVoice::Index: timeBank.hours/minutes {value, id, text}; templates {prefix, suffix, before, after, capitalize}.
    hours = [{'value': int(i[4:]), 'id': i, 'text': by_id[i]['text']} for i in sorted(have) if i.startswith('TB_h')]
    minutes = [{'value': int(i[4:]), 'id': i, 'text': by_id[i]['text']} for i in sorted(have) if i.startswith('TB_m')]
    templates, left_out = [], {}
    for t in manifest.get('time_templates', []) if spec['time_bank'] else []:
        need = [x for x in (t['before'], t['after']) if x]
        if all(x in have for x in need) and hours and minutes:
            templates.append({'id': t['id'], 'prefix': t['prefix'], 'suffix': t['suffix'], 'capitalize': t['capitalize'],
                              **({'before': t['before']} if t['before'] else {}), **({'after': t['after']} if t['after'] else {}),
                              'source': t['source']})
        else:
            left_out[t['id']] = 'frame or time bank without a take'
    cat = {'version': 1, 'voice': f'{spec["voice"]} ({voice})', 'clips': clips}
    if templates:
        cat['templates'] = templates
        cat['timeBank'] = {'hours': hours, 'minutes': minutes}
    return {bank: {'folder': spec['folder'], 'catalog': cat,
                   'validation': {'pack_id': spec['pack_id'], 'voice': voice, 'line_count': len(lines),
                                  'clip_count': len(clips), 'template_count': len(templates), 'skipped': skipped,
                                  'templates_left_out': left_out,
                                  'sample_rate_hz': RATE, 'sample_format': 'PCM16', 'channels': 1, 'human_listened': False,
                                  'scope': spec['scope']}}}


def build(voice=BANK, wav_dir=None, takes_path=None, which='radio'):
    manifest = read_json(HERE / 'manifest.json')
    takes = read_json(Path(takes_path) if takes_path else meta_for(voice, which) / 'takes.json', {'takes': {}})
    return catalog(manifest, takes, Path(wav_dir) if wav_dir else wavs_for(voice, which), voice, which)


def lookup(entry, text_or_id):
    """The clip the game would find: by id, else by exact text."""
    for clip in entry[bank_of(entry)]['catalog']['clips']:
        if clip['id'] == text_or_id or clean(clip['text']) == clean(text_or_id):
            return clip
    return None


def say_time(hour, minute):
    """S47Radio::SayTime."""
    ones = 'zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split()
    tens = ['', '', 'twenty', 'thirty', 'forty', 'fifty']
    h = hour % 12 or 12
    if minute == 0:
        return ones[h] + " o'clock"
    if minute < 10:
        return ones[h] + '-oh-' + ones[minute]
    return ones[h] + ' ' + (ones[minute] if minute < 20 else tens[minute // 10] + ('-' + ones[minute % 10] if minute % 10 else ''))


def resolve_time(entry, text, hour, minute):
    """FS47RadioVoice::Resolve for a station call: the clip ids it would play, or None (the line stays text)."""
    cat = entry[bank_of(entry)]['catalog']
    bank = cat.get('timeBank', {})
    h = next((p for p in bank.get('hours', []) if p['value'] == (hour % 12 or 12)), None)
    m = next((p for p in bank.get('minutes', []) if p['value'] == minute), None)
    if not h or not m:
        return None
    spoken = h['text'] + ('-' if 0 < minute < 10 else ' ') + m['text']
    for t in cat.get('templates', []):
        said = spoken[:1].upper() + spoken[1:] if t['capitalize'] else spoken
        if clean(t['prefix'] + said + t['suffix']) == clean(text):
            return [x for x in (t.get('before'), h['id'], m['id'], t.get('after')) if x]
    return None


def import_raw(entry, target, wav_dir=None, voice=BANK, which=None):
    """Copy the takes into target/voice/<bank> and publish voices.json[<bank>]; every other bank stays as it was."""
    bank = bank_of(entry)
    which = which or next(k for k, v in SETS.items() if v['bank'] == bank)
    target = Path(target)
    source = Path(wav_dir) if wav_dir else wavs_for(voice, which)
    index = target / 'voices.json'
    before = read_json(index, {})
    folder = target / 'voice' / bank
    folder.mkdir(parents=True, exist_ok=True)
    keep = set()
    for clip in entry[bank]['catalog']['clips']:
        destination = target / clip['raw']
        shutil.copyfile(source / clip['file'], destination)
        if hashlib.sha256(destination.read_bytes()).hexdigest() != clip['sha256']:
            raise ValueError(f'Imported recording hash mismatch: {clip["id"]}')
        keep.add(destination.name)
    for old in folder.glob('*.wav'):
        if old.name not in keep:
            old.unlink()
    after = {**before, **entry}
    with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', dir=target, prefix=f'.voices-{bank}-', delete=False) as stream:
        json.dump(after, stream, ensure_ascii=False, indent=1, allow_nan=False)
        stream.write('\n')
        temporary = Path(stream.name)
    os.replace(temporary, index)
    actual = read_json(index)
    if any(actual.get(k) != v for k, v in before.items() if k != bank):
        raise ValueError('Unrelated voice bank changed')
    return len(entry[bank]['catalog']['clips'])


def self_test():
    ok = True

    def check(cond, what):
        nonlocal ok
        print(('ok' if cond else 'FAIL') + ' radiohost catalog: ' + what)
        ok &= bool(cond)

    manifest = read_json(HERE / 'manifest.json')
    line = next(l for l in manifest['lines'] if l['id'] == 'NL_e01')

    def wav_file(path, seconds=1.0):
        with wave.open(str(path), 'wb') as wav:
            wav.setnchannels(1); wav.setsampwidth(2); wav.setframerate(RATE); wav.writeframes(b'\0\0' * int(RATE * seconds))
        return {'file': f'RadioHostVoice/{path.name}', 'sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                'duration_seconds': seconds, 'speech_start_seconds': 0.08, 'speech_end_seconds': seconds - 0.2}

    with tempfile.TemporaryDirectory(prefix='s47-radiohost-catalog-') as tmp:
        tmp = Path(tmp)
        wavs, raw = tmp / 'takes', tmp / 'Raw'
        wavs.mkdir()
        raw.mkdir()
        empty = catalog(manifest, {'takes': {}}, wavs)
        check(empty[BANK]['catalog']['clips'] == [] and empty[BANK]['folder'] == FOLDER and 'templates' not in empty[BANK]['catalog'],
              'no takes: an empty bank in the same pattern as the others')
        check(lookup(empty, line['text']) is None, 'no takes: nothing found, the line stays text')
        takes = {'takes': {'NL_e01': wav_file(wavs / 'NL_e01.wav')}}
        one = catalog(manifest, takes, wavs)
        clips = one[BANK]['catalog']['clips']
        check(len(clips) == 1 and clips[0]['id'] == 'NL_e01' and clips[0]['voice'] == BANK
              and clips[0]['raw'] == 'voice/radiohost/NL_e01.wav', 'one take: one clip with its id and raw path')
        check(lookup(one, 'NL_e01') is clips[0] and lookup(one, '  ' + line['text'].replace(' ', '  ')) is clips[0], 'found by id and by text')
        stale = json.loads(json.dumps(takes))
        stale['takes']['NL_e01']['sha256'] = '0' * 64
        check(catalog(manifest, stale, wavs)[BANK]['validation']['skipped'].get('NL_e01', '').startswith('stale'), 'a stale take is left out and named')
        # The time bank: "It's {time} on the Night Line, fourteen-twenty."
        for i in ('TB_h02', 'TB_m05', 'TB_m00', 'TB_h12', 'TF_calls1_before', 'TF_calls1_after'):
            takes['takes'][i] = wav_file(wavs / f'{i}.wav', 0.6)
        timed = catalog(manifest, takes, wavs)
        check(resolve_time(timed, "It's " + say_time(2, 5) + " on the Night Line, fourteen-twenty.", 2, 5)
              == ['TF_calls1_before', 'TB_h02', 'TB_m05', 'TF_calls1_after'], 'two-oh-five: a station call from the time bank, in order')
        check(resolve_time(timed, "It's " + say_time(0, 0) + " on the Night Line, fourteen-twenty.", 0, 0) is not None, "midnight: twelve o'clock")
        check(resolve_time(timed, "It's " + say_time(2, 6) + " on the Night Line, fourteen-twenty.", 2, 6) is None, 'a minute without a take stays text')
        check(resolve_time(timed, "Two-oh-five, Caliche. This is fourteen-twenty, and this is the Night Line.", 2, 5) is None,
              'a template whose frame has no take is left out')
        (raw / 'voices.json').write_text(json.dumps({'artbell': {'folder': '/Game/Audio/Voice/ArtBell', 'catalog': {'clips': []}}}))
        (raw / 'voice' / BANK).mkdir(parents=True)
        (raw / 'voice' / BANK / 'OLD.wav').write_bytes(b'old')
        check(import_raw(timed, raw, wavs) == 7, 'imported the takes')
        after = json.loads((raw / 'voices.json').read_text())
        check(after['artbell'] == {'folder': '/Game/Audio/Voice/ArtBell', 'catalog': {'clips': []}} and len(after[BANK]['catalog']['clips']) == 7,
              'voices.json: the other banks as they were, and the radiohost bank')
        check('OLD.wav' not in [p.name for p in (raw / 'voice' / BANK).iterdir()], 'Raw/voice/radiohost: no take left over from before')
        # EARL-TOWN-20261118: Earl in town is his own bank in the same voice, beside radiohost, never artbell-town.
        town_line = next(l for l in manifest['lines'] if l['pack'] == 'town')
        town_takes = {'takes': {town_line['id']: wav_file(wavs / f"{town_line['id']}.wav")}}
        town = catalog(manifest, town_takes, wavs, which='town')
        check(bank_of(town) == 'radiohost-town' and lookup(town, town_line['text'])['raw'] == f"voice/radiohost-town/{town_line['id']}.wav"
              and lookup(timed, town_line['text']) is None and 'timeBank' not in town['radiohost-town']['catalog'],
              'town: Earl at the door is the bank radiohost-town, not in the 1420 bank, no time bank')
        check(import_raw(town, raw, wavs) == 1 and set(json.loads((raw / 'voices.json').read_text())) == {'artbell', BANK, 'radiohost-town'},
              'town: imported beside radiohost, every other bank kept')
        check(not any(v['bank'].startswith('artbell') for v in SETS.values()), 'no set writes or reads an artbell bank (the clone)')
    return ok


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--voice', default=BANK)
    p.add_argument('--set', dest='which', choices=sorted(SETS), default=os.environ.get('SIGNAL47_RADIOHOST_SET', 'radio'))
    p.add_argument('--wavs', type=Path)
    p.add_argument('--takes', type=Path)
    p.add_argument('--output', type=Path)
    p.add_argument('--check', action='store_true')
    p.add_argument('--import-raw', type=Path)
    p.add_argument('--self-test', action='store_true')
    a = p.parse_args()
    if a.self_test:
        raise SystemExit(0 if self_test() else 1)
    output = a.output or HERE / SETS[a.which]['meta'] / 'catalog.json'
    entry = build(a.voice, a.wavs, a.takes, a.which)
    text = json.dumps(entry, ensure_ascii=False, indent=2, allow_nan=False) + '\n'
    if a.check:
        if not output.exists() or output.read_text(encoding='utf-8') != text:
            raise SystemExit('Catalog differs from the takes and the manifest: run catalog.py')
    elif a.voice == BANK:
        output.write_text(text, encoding='utf-8')
    if a.import_raw:
        print('Imported recordings:', import_raw(entry, a.import_raw, a.wavs, a.voice, a.which))
    v = entry[bank_of(entry)]['validation']
    print(f'{"PASS" if v["clip_count"] else "EMPTY"}: {v["clip_count"]} of {v["line_count"]} {SETS[a.which]["pack"]} clips with a take '
          f'({bank_of(entry)}, {a.voice}); {v["template_count"]} time templates; {len(v["skipped"])} as text')
