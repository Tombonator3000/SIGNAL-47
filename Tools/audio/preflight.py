"""Local dry-run companion for import-audio.py. Never starts Unreal or writes audio.

Only for explicitly cleared, privately staged PCM16 WAVE inputs. No AudioHero files.
The report is not permission to run the legacy batch importer (which can overwrite).
"""
import argparse
import json
import math
from pathlib import Path
import re
import struct
import subprocess
import wave

if __name__ == '__main__':
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parent))
from register import CONTENT, PRIVATE, importer_loops, digest, inside, private_root, shape, unique, write_private


def level(path, loop=False):
    # FFmpeg can leave its oversampler's tail unmeasured. Bound the result by
    # the exact PCM peak and give the peak meter guard silence at both ends.
    peak_pcm = 0
    with wave.open(str(path), 'rb') as w:
        if w.getsampwidth() != 2:
            raise ValueError('expected PCM16')
        frames, rate = w.getnframes(), w.getframerate()
        while data := w.readframes(32768):
            peak_pcm = max(peak_pcm, max(abs(v) for v, in struct.iter_unpack('<h', data)))
    if not peak_pcm:
        raise ValueError('digital silence')
    if peak_pcm >= 32767:
        raise ValueError('full-scale PCM sample')

    def meter(filters, field, repeat=False):
        out = subprocess.run(['ffmpeg', '-hide_banner', '-nostdin', '-nostats', '-threads', '1',
                              '-protocol_whitelist', 'file', '-stream_loop', '1' if repeat else '0',
                              '-f', 'wav', '-i', str(path),
                              '-filter_threads', '1', '-af', filters, '-f', 'null', '-'],
                             check=True, capture_output=True, text=True)
        summary = out.stderr.rsplit('Summary:', 1)[-1]
        match = re.search(field, summary)
        if not match or not math.isfinite(float(match[1])):
            raise ValueError('missing or invalid loudness measurement')
        return float(match[1])

    measured = meter('adelay=200:all=1,apad=pad_dur=0.4,ebur128=peak=true:framelog=verbose',
                     r'Peak:\s+([-\d.]+) dBFS', repeat=loop)
    peak = max(measured, 20 * math.log10(peak_pcm / 32768))
    # Keep the guard silence out of integrated loudness.
    lufs = meter('ebur128=framelog=verbose', r'\bI:\s+([-\d.]+) LUFS') if frames * 5 >= rate * 2 else None
    return lufs, peak


def loop_jump(path, start, end):
    with wave.open(str(path), 'rb') as w:
        if not 0 <= start < end-1 < w.getnframes() or w.getsampwidth() != 2:
            raise ValueError('loop bounds')
        def sample(i):
            w.setpos(i)
            return struct.unpack('<' + 'h'*w.getnchannels(), w.readframes(1))
        return max(abs(a-b) for a, b in zip(sample(start), sample(end-1))) / 32768


def plan(entries, folder, content=CONTENT):
    reserved, hashes, tasks = set(), set(), []
    loops = importer_loops()
    if not entries:
        raise ValueError('empty batch')
    for e in entries:
        name = e['file']
        if (e['rights'] not in ('OWN_ORIGINAL', 'SYNTHETIC_TEST') or 'audiohero' in name.lower()
                or not re.fullmatch(r'(Sfx|Synth)/[A-Za-z][A-Za-z0-9_]*\.wav', name)
                or not re.fullmatch(r'[a-zA-Z0-9_.:-]+', e['event'])):
            raise ValueError('unsupported input')
        path = inside(folder / name, folder)
        if not path.is_file() or path.stat().st_nlink != 1:
            raise ValueError('expected isolated input')
        sha = digest(path)
        if sha != e['sha256'] or sha in hashes:
            raise ValueError('wrong hash or duplicate file')
        hashes.add(sha)
        uid = path.stem.casefold()
        if uid in reserved:
            raise ValueError('duplicate sound name')
        reserved.add(uid)
        for bank in ('Audio/Sfx', 'Audio/Synth', 'Audio/Radio', 'Audio/Music', 'Licensed/Sfx'):
            directory = inside(content / bank, content)
            if directory.exists() and any(x.stem.casefold() == uid for x in directory.iterdir()):
                raise ValueError('existing Unreal sound')
        codec, channels, rate, frames, exact = shape(path)
        if codec != 'pcm16' or not exact or channels not in (1, 2) or rate not in (22050, 24000, 44100, 48000):
            raise ValueError('unsupported by this preflight')
        if e['spatial'] is not False and (e['spatial'] is not True or channels != 1):
            raise ValueError('spatial source must be mono')
        if type(e['loop']) is not bool or e['loop'] != (path.stem in loops):
            raise ValueError('loop disagrees with legacy import')
        jump = loop_jump(path, 0, frames) if e['loop'] else None
        loudness, peak = level(path, e['loop'])
        if peak >= 0 or digest(path) != sha:
            raise ValueError('nonnegative true peak or changed source')
        dest = '/Game/Audio/' + str(Path(name).with_suffix(''))
        tasks.append(dict(file=name, sha256=sha, event=e['event'], target=dest+'.'+path.stem,
                          rate=rate, channels=channels, frames=frames, integrated_lufs=loudness if frames >= .4*rate else None,
                          true_peak_dbtp=peak, seam_jump=jump, loop=e['loop'], spatial=e['spatial'],
                          status='DRY_RUN', listening='UNVERIFIED'))
    return sorted(tasks, key=lambda item: item['target'])


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('input', type=Path)
    ap.add_argument('output', type=Path)
    args = ap.parse_args()
    private_root()
    if args.input.parent != PRIVATE or args.input.suffix != '.json':
        ap.error('expected a manifest in the private root')
    manifest = json.loads(inside(args.input, PRIVATE).read_bytes(), object_pairs_hook=unique)
    write_private(args.output, plan(manifest, inside(PRIVATE/'stage', PRIVATE)))
