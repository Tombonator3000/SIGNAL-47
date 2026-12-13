"""Read local SIGNAL / 47 indexes and container metadata. Never import or publish files.

Run with python3 -IB Tools/audio/register.py ~/scratch-bm/etappe6/audio-private/new.json
The optional --events accepts Agent G's complete coverage.csv. Links are candidate key matches only.
"""
import argparse
import ast
import collections
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
import wave

ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / 'unreal/Signal47'
CONTENT = PROJECT / 'Content'
AUDIO = {'.ogg', '.wav', '.mp3', '.flac', '.aiff', '.aif', '.m4a', '.opus'}
OGG = runpy.run_path(str(PROJECT / 'Tools/music/media_ogg.py'))
RAW = Path('Audio/Raw')
PRIVATE = Path.home() / 'scratch-bm/etappe6/audio-private'


def inside(path, parent):
    if not path.is_absolute() or not path.is_relative_to(parent) or path.is_symlink() or path.resolve() != path:
        raise ValueError('unsafe path')
    return path


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError('duplicate JSON key')
    return result


def select_media(content, path):
    # Normal FS47MediaSource::Resolve, not the diagnostic -S47MediaPcm.
    wav = inside(content / path.with_suffix('.wav'), content)
    ogg = inside(content / path.with_suffix('.ogg'), content)
    # UE 5.8 FUnixPlatformFile uses time_t (whole seconds).
    def stamp(f):
        return f.stat().st_mtime_ns // 1_000_000_000
    if ogg.is_file() and (not wav.is_file() or stamp(wav) <= stamp(ogg)):
        return ogg.relative_to(content)
    return wav.relative_to(content)



def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def shape(path):
    if path.suffix.lower() == '.ogg':
        stream = OGG['Vorbis'](str(path))
        try:
            if stream.streams != 1:
                raise ValueError('chained Ogg')
            return 'vorbis', stream.channels, stream.rate, stream.frames, True
        finally:
            stream.close()
    if path.suffix.lower() == '.wav':
        try:
            with wave.open(str(path), 'rb') as w:
                n = w.getnframes()
                w.setpos(max(0, n-1))
                if len(w.readframes(1)) != w.getsampwidth() * w.getnchannels():
                    raise ValueError('truncated PCM')
                return 'pcm' + str(8*w.getsampwidth()), w.getnchannels(), w.getframerate(), n, True
        except wave.Error:
            pass
    info = subprocess.check_output(['ffprobe', '-v', 'error', '-protocol_whitelist', 'file',
                                    '-format_whitelist', 'wav,mp3,flac,aiff,ogg,mov,mp4,m4a,3gp,3g2,mj2',
                                    '-select_streams', 'a', '-show_entries',
                                    'stream=sample_rate,channels,codec_name,duration', '-of', 'json', str(path)])
    item, = json.loads(info)['streams']
    rate = int(item['sample_rate'])
    return item['codec_name'], int(item['channels']), rate, round(float(item['duration']) * rate), False


def metadata(content):
    """Resolve names using the game's two distinct addressing schemes."""
    errors = []
    refs = collections.defaultdict(list)
    files, keys, stems = {}, {}, {}

    def read(path):
        return json.loads(inside(content / path, content).read_bytes(), object_pairs_hook=unique)

    def register(folder, name, key, media=False):
        path = folder / name
        if path.is_absolute() or '..' in path.parts or not (content / path).resolve().is_relative_to((content / folder).resolve()):
            raise ValueError('index escaped bank')
        inside(content / path, content)
        if media:
            path = select_media(content, path)
        if 'audiohero' in str(path).lower():
            raise ValueError('restricted')
        if not (content / path).is_file():
            errors.append(['missing', key, str(path)])
        refs[path].append(key)
        return path

    for folder in (RAW, Path('Licensed/Raw')):
        for key, name in read(folder / 'index.json')['sources'].items():
            path = register(folder, name, key)
            for index, token in ((files, path.stem), (keys, key)):
                if token in index:
                    errors.append(['ambiguous', token, str(index[token]), str(path)])
                index[token] = path
    for key, name in read(RAW / 'media.json').items():
        register(RAW, name, 'media:' + key, True)
    for group, bank in read(RAW / 'voices.json').items():
        for clip in bank['catalog']['clips']:
            if clip.get('raw'):
                register(RAW, clip['raw'], 'voice:' + group + '/' + clip['id'])
    folder = RAW / 'media/music/stems'
    for piece, spec in read(folder / 'stems.json')['pieces'].items():
        for layer in spec['stems']:
            path = register(folder, layer['file'], 'stem:' + piece + '/' + layer['stem'], True)
            stems[path] = (layer['channels'], spec['rate'], spec['frames'])
    return refs, stems, errors


def importer_loops():
    tree = ast.parse((PROJECT / 'Scripts/import-audio.py').read_text())
    loops, = [ast.literal_eval(n.value) for n in tree.body
              if isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', '') == 'LOOPS']
    return loops


def take_groups(keys):
    """Indexed candidates, not loaded buffers. Follow US47Audio::Step and S47SoundTakes::Takes."""
    groups = {}
    for surface in ('concrete', 'wood', 'dirt', 'carpet'):
        for action in ('step', 'stepc', 'land'):
            prefix = f'lic:{action}_{surface}_'
            takes = []
            for i in range(8):
                key = prefix + str(i)
                if key in keys:
                    takes.append(key)
                elif action != 'step':
                    # Takes stops at the first gap. The standing walk scans all eight.
                    break
            if len(takes) >= 2:
                for key in takes:
                    groups[key] = f'{action} {surface} · {len(takes)} indeksvalg'
        kind = 'Gravel' if surface == 'dirt' else surface.capitalize()
        fallback = [f'step{kind}{i}' for i in range(5)]
        if all(k in keys for k in fallback):
            for k in fallback:
                groups[k] = f'STEPS {surface} · 5 reservevalg'
    return groups


def annotate(rows, recipes, calls, loops):
    """Only document declared or requested loops. Unknown is not a one-shot."""
    requests = collections.defaultdict(set)
    for name, code in calls.items():
        for i, line in enumerate(code.splitlines(), 1):
            # Stay conservative. Ignore Or(), comments, dynamic and multiline arguments.
            for key in re.findall(r'->LoopSfx\([^,;]+,\s*TEXT\("([\w:]+)"\)\s*,', line.split('//')[0]):
                requests[key].add(f'LoopSfx · {name}:{i}')
    layers = collections.defaultdict(set)
    for recipe in recipes['recipes']:
        for layer in recipe['layers']:
            if layer.get('loop') is True:
                file = recipes['sources'][layer['source']]['file']
                layers['unreal/Signal47/Content/Audio/Raw/sound_design/' + file].add(
                    'Oppskrift · ' + recipe['name'])
    groups = take_groups({k for row in rows for k in row['keys']})
    for row in rows:
        labels = set(layers.get(row['file'], ()))
        if 'object' in row and Path(row['file']).stem in loops:
            labels.add('Importregel · import-audio.py')
        for key in row['keys']:
            labels.update(requests.get(key, ()))
        row['loop'] = sorted(labels) or None
        row['variations'] = sorted({groups[k] for k in row['keys'] if k in groups}) or None


def patterns(rows):
    src = PROJECT / 'Source/Signal47/Private'
    recipes = inside(CONTENT / RAW / 'sound_design/bank.json', CONTENT)
    names = ('S47EngineSound.cpp', 'S47Visitors.cpp', 'S47TownEvents.cpp')
    annotate(rows, json.loads(recipes.read_bytes(), object_pairs_hook=unique),
             {name: (src / name).read_text() for name in names}, importer_loops())


def inventory(events):
    refs, stems, errors = metadata(CONTENT)
    cfg = (PROJECT / 'Config/DefaultGame.ini').read_text()
    ufs = re.findall(r'^\+DirectoriesToAlwaysStageAsUFS=\(Path="([^"]+)"\)', cfg, re.M)
    excluded = re.findall(r'^\+DirectoriesToNeverCook=\(Path="/Game/([^"]+)"\)', cfg, re.M)
    rows, hashes = [], collections.defaultdict(list)
    external = ROOT / 'unreal/AudioSource'
    for base in (CONTENT, external):
        for path in sorted(base.rglob('*')):
            rel = path.relative_to(base)
            asset = path.suffix == '.uasset' and (rel.parts[0] == 'Audio' or rel.is_relative_to('Licensed/Sfx'))
            if not asset and path.suffix.lower() not in AUDIO:
                continue
            if not path.is_file() or path.resolve() != path or 'audiohero' in str(rel).lower():
                errors.append(['excluded', str(rel)])
                continue
            name = str(path.relative_to(ROOT))
            uid = 'S47-' + hashlib.sha256(name.encode()).hexdigest()[:20]
            start = path.stat()
            sha = digest(path)
            hashes[sha].append(uid)
            bound = refs.get(rel, []) if base == CONTENT else []
            state = 'SOURCE' if base == external else 'STAGED_PATH' if any(rel.is_relative_to(x) for x in ufs) else 'LOCAL'
            fields = {}
            if asset:
                state = 'EXCLUDED_FROM_COOK' if any(rel.is_relative_to(x) for x in excluded) else 'ASSET_PRESENT'
                fields['object'] = '/Game/' + str(rel.with_suffix('')) + '.' + rel.stem
            else:
                try:
                    codec, channels, rate, frames, exact = shape(path)
                    if min(rate, channels, frames) <= 0:
                        raise ValueError('empty stream')
                    if base == CONTENT and rel in stems and (not exact or stems[rel] != (channels, rate, frames)):
                        errors.append(['stem shape', name, stems[rel], [channels, rate, frames]])
                    fields.update(codec=codec, channels=channels, rate=rate, frames=frames if exact else None,
                                  duration_source='header' if exact else 'estimate', seconds=round(frames/rate, 6))
                except (ValueError, KeyError, EOFError, OSError, subprocess.CalledProcessError) as exc:
                    errors.append(['format', name, type(exc).__name__])
            if (start.st_mtime_ns, start.st_size) != (path.stat().st_mtime_ns, path.stat().st_size):
                raise ValueError('file changed during scan')
            matches = []
            if bound and events:
                # An identical token is only a candidate. No audibility inference.
                for e in events:
                    if set(bound).intersection(re.findall(r'[\w:]+', e['source'])):
                        matches.append(e['id'])
            links = [e for e in events if e['id'] in matches]
            rows.append(dict(id=uid, file=name, sha256=sha, bytes=start.st_size, source=str(rel.parent),
                             provider=None, track=None, rights='UNCHECKED', category=rel.parent.name,
                             keys=bound, event_candidates=matches, region=sorted({e['area'] for e in links}),
                             function=sorted({e['perception'] for e in links}), trigger=sorted({e['trigger'] for e in links}),
                             position=sorted({e['position'] for e in links}), import_status=state,
                             implementation='INDEXED' if bound else 'UNCHECKED', listening='UNVERIFIED', **fields))
    patterns(rows)
    summary = collections.Counter(r.get('codec', 'asset' if 'object' in r else 'format_error') for r in rows)
    summary['duration_estimates'] = sum(r.get('duration_source') == 'estimate' for r in rows)
    return dict(summary=summary, scope='Project media files and dedicated audio asset folders. Local metadata only.',
                rows=rows, events=events, errors=errors, duplicates=[v for v in hashes.values() if len(v)>1])


def private_root():
    inside(PRIVATE, PRIVATE)
    stat = PRIVATE.stat()
    if not PRIVATE.is_dir() or stat.st_mode & 0o077 or stat.st_uid != os.getuid():
        raise ValueError('use a private directory owned by the current user with mode 0700')


def write_private(path, data):
    private_root()
    inside(path, PRIVATE)
    if path.parent != PRIVATE or path.suffix != '.json':
        raise ValueError('use private directory with mode 0700')
    with os.fdopen(os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600), 'w') as f:
        json.dump(data, f, ensure_ascii=False, sort_keys=True, indent=1)
        f.write('\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report', type=Path)
    parser.add_argument('--events', type=Path)
    a = parser.parse_args()
    private_root()
    events = []
    if a.events:
        if a.events.parent != PRIVATE or a.events.name != 'coverage.csv':
            raise ValueError('expected private coverage.csv')
        with inside(a.events, PRIVATE).open() as f:
            events = list(csv.DictReader(f))
        if not events or len({e['id'] for e in events}) != len(events) or any(e['listening'] != 'UNVERIFIED' for e in events):
            raise ValueError('expected unique static coverage')
    inside(a.report, PRIVATE)
    data = inventory(events)
    if a.events:
        data['events_sha256'] = digest(a.events)
        data['event_count'] = len(events)
        print('Coverage rows', len(events), data['events_sha256'])
    print(data['summary'])
    write_private(a.report, data)
    print('Files', len(data['rows']), 'duplicate groups', len(data['duplicates']),
          'issues', len(data['errors']), collections.Counter(r['import_status'] for r in data['rows']))
    if data['errors']:
        raise SystemExit(1)
