#!/usr/bin/env python3
"""SIDEBAND-20261113: FAR's wet trim per piece of the score, measured.

  measure_far.py [--content DIR] [--write]

A long room rings up far more on a held pad than on a plucked guitar, so FAR's send carries one number per piece (dB), as the
score's table has a gain per piece. For every staged piece (DIR/Audio/Raw/media/music/*.ogg or *.wav) this takes 24 s from two fifths in,
runs the offline stand-in of FAR at full (s47dsp.py: the same chain and numbers as S47Sideband.cpp) and finds the trim at which
the whole is TARGET LU under the dry passage. The four pieces of the prototype keep the numbers Tom heard.
--write: Source/Signal47/Private/S47SidebandTrim.inl (FS47SidebandBus reads it through S47Sideband::FarTrimDb).
"""
import argparse
import tempfile
from pathlib import Path
import subprocess
import wave
import os
import sys

import numpy as np
from scipy.signal import lfilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import s47dsp as D  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(PROJECT, 'Tools', 'music'))
import media_ogg as M  # noqa: E402

TARGET = -5.5
HEARD = {'s47_cold_dish': -10.0, 'look_back_steelguitar': -6.5, 's47_night_freight': -3.0, 's47_carrier_lock': -6.0}
_K1 = ([1.53512485958697, -2.69169618940638, 1.19839281085285], [1.0, -1.69065929318241, 0.73248077421585])
_K2 = ([1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621])


def lufs(x):
    k = lfilter(_K2[0], _K2[1], lfilter(_K1[0], _K1[1], x, axis=0), axis=0)
    return float(-0.691 + 10 * np.log10((k ** 2).sum(axis=1).mean() + 1e-12))


def far_parts(x, P=D.FAR):
    """FAR at full as (what is left dry, everything wet at a trim of 0 dB)."""
    n = len(x)
    f = np.ones(n)
    dry = D.biquad(x * (1 - (1 - P['dry_left']) * f ** 2)[:, None], 'lowpass', P['dry_lp'][1], -3.0)
    dry = D.panner(dry, P['dry_pan'][1] * f * D.sine(n, P['dry_pan'][0]))
    send = D.biquad(D.biquad(x.mean(axis=1), 'highpass', P['send_hp'], -3.0), 'lowpass', P['send_lp'], -3.0)
    tA, tB, fb, lp, pos, lvl = P['pp']
    A, B = D.pingpong(send, tA, tB, fb, lp)
    wet = (D.place(A, -pos) + D.place(B, pos)) * lvl
    r = D.delay(send + P['pp_to_rev'] * (A + B), P['predelay'])
    for secs, g in P['ap']:
        r = D.allpass(r, secs, g)
    o = D.fdn(r, P['lines'], P['rt60'], P['shelf'], P['mod'])
    sg = np.array([1, 1, -1, -1, 1, 1, -1, -1])[:, None]
    rev = D.place((o[0::2] * sg[0::2]).sum(axis=0), -0.8) + D.place((o[1::2] * sg[1::2]).sum(axis=0), 0.8)
    return dry, wet + D.biquad(rev, 'lowpass', P['rev_lp'], -3.0) * P['rev']


def plain(path):
    p = Path(path).absolute()
    if p.is_symlink() or p.resolve() != p:
        raise ValueError('symbolic link or indirect path: ' + str(path))
    return p


def table_state(dst):
    destination = plain(dst)
    previous = destination.stat() if destination.exists() else None
    if previous and (not destination.is_file() or previous.st_nlink != 1):
        raise ValueError('not a regular unshared file')
    return previous


def write_table(dst, rows, previous):
    destination = plain(dst)
    if table_state(dst) != previous:
        raise ValueError('output changed during measurement')
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', dir=destination.parent, delete=False) as f:
            temporary = Path(f.name)
            f.write("// FAR's wet trim per staged piece, dB (written by Tools/sideband/measure_far.py; the file's base name)\n")
            for name, trim in rows:
                f.write('{ TEXT("%s"), %.1f },\n' % (name, trim))
            if previous:
                os.fchmod(f.fileno(), previous.st_mode & 0o777)
        if table_state(dst) != previous:
            raise ValueError('output changed while preparing table')
        os.replace(temporary, destination)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def staged(content):
    """S47Media::Resolve without the developer PCM override. No stems, radio or unstaged masters."""
    root = os.path.abspath(content)
    music = os.path.join(root, 'Audio', 'Raw', 'media', 'music')
    plain(music)
    if not os.path.isdir(music):
        return []
    names = {os.path.splitext(f)[0] for f in os.listdir(music)
             if not f.startswith('.') and f.endswith(('.ogg', '.wav'))}
    files = []
    for name in sorted(names):
        if not name or any(ord(c) < 32 or c in '"\\' for c in name):
            raise ValueError('unsafe piece name: ' + repr(name))
        wav, ogg, _ = M.paths(root, 'music/' + name)
        plain(wav)
        plain(ogg)
        # FUnixPlatformFile::GetTimeStamp uses st_mtime, in whole seconds. Equal means Ogg.
        def stamp(path):
            return os.stat(path).st_mtime_ns // 1000000000
        if os.path.isfile(ogg) and (not os.path.isfile(wav) or stamp(wav) <= stamp(ogg)):
            files.append(ogg)
        elif os.path.isfile(wav):
            files.append(wav)
        else:
            raise ValueError('missing media for ' + name)
    return files


def passage(path):
    """Read the same 24 seconds through the staged music codecs. Do not fall back from a bad winner."""
    if path.endswith('.ogg'):
        v = M.Vorbis(path)
        try:
            channels, rate, frames = v.channels, v.rate, v.frames
            if v.streams != 1 or channels not in (1, 2) or rate <= 0 or frames <= 0:
                raise ValueError('invalid Vorbis stream')
            # libvorbisfile can silently accept a file cut before the final page.
            with open(path, 'rb') as f:
                f.seek(max(0, os.path.getsize(path) - 65307))
                tail = f.read()
            marker = b'OggS' + bytes([0])
            at = tail.find(marker)
            while at >= 0:
                end = tail[at:]
                if (len(end) >= 27 and end[5] & 4 and int.from_bytes(end[6:14], 'little') == frames
                        and 27 + end[26] + sum(end[27:27 + end[26]]) == len(end)):
                    break
                at = tail.find(marker, at + 1)
            else:
                raise ValueError('incomplete Vorbis end page')
            if frames < 40 * rate:
                return None
            if rate > 384000:
                raise ValueError('unsupported Vorbis sample rate for offline measurement')
            if not v.seek(2 * frames // 5):
                raise ValueError('failed Vorbis seek')
            pcm = v.read(24 * rate)
        finally:
            v.close()
    else:
        with wave.open(path, 'rb') as w:
            channels, rate, frames = w.getnchannels(), w.getframerate(), w.getnframes()
            if w.getsampwidth() != 2 or channels not in (1, 2) or rate <= 0 or frames <= 0:
                raise ValueError('expected mono/stereo PCM16')
            w.setpos(frames - 1)
            if len(w.readframes(1)) != channels * 2:
                raise ValueError('truncated WAVE')
            if frames < 40 * rate:
                return None
        # Keep the existing PCM measurement (including seek rounding).
        x = D.load(path, frames / rate * 0.4, 24.0)
        if x.shape != (24 * D.SR, 2):
            raise ValueError('short WAVE passage')
        return x
    if len(pcm) != 24 * rate * channels * 2:
        raise ValueError('short passage')
    # Same stereo conversion and sample rate as s47dsp.load, with frame-exact Vorbis input.
    proc = subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-nostdin', '-f', 's16le', '-ac', str(channels),
                           '-ar', str(rate), '-i', '-', '-ac', '2', '-ar', str(D.SR), '-f', 'f32le', '-'],
                          input=pcm, capture_output=True)
    if proc.returncode or len(proc.stdout) != 24 * D.SR * 2 * 4:
        raise ValueError('failed passage conversion: ' + proc.stderr.decode('utf-8', 'replace')[-300:])
    return np.frombuffer(proc.stdout, dtype='<f4').astype(np.float64).reshape(-1, 2)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--content', default=os.path.join(PROJECT, 'Content'))
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args()
    try:
        if args.write:
            dst = os.path.join(PROJECT, 'Source', 'Signal47', 'Private', 'S47SidebandTrim.inl')
            previous = table_state(dst)
        files = staged(args.content)
    except (OSError, ValueError) as e:
        sys.exit('S47 sideband: %s' % e)
    if not files:
        sys.exit('S47 sideband: no staged music under %s' % args.content)
    rows = []
    for path in files:
        name = os.path.splitext(os.path.basename(path))[0]
        try:
            x = passage(path)
        except (OSError, ValueError, EOFError, wave.Error) as e:
            sys.exit('S47 sideband: %s: %s' % (path, e))
        if x is None:
            continue
        dry, wet = far_parts(x)
        skip = 6 * D.SR  # past the room's rise
        ref = lufs(x[skip:])
        lo, hi = -20.0, 6.0
        for _ in range(24):
            mid = (lo + hi) / 2
            if lufs((dry + wet * D.db(mid))[skip:]) - ref > TARGET:
                hi = mid
            else:
                lo = mid
        found = round((lo + hi) / 2 * 2) / 2
        trim = HEARD.get(name, float(np.clip(found, -14.0, 0.0)))
        got = lufs((dry + wet * D.db(trim))[skip:]) - ref
        rows.append((name, trim))
        print('S47 sideband: %-32s trim %5.1f dB  (measured %5.1f)  FAR at full %5.1f LU against dry%s' % (
            name, trim, found, got, '  [as heard]' if name in HEARD else ''), flush=True)
    if not rows:
        sys.exit('S47 sideband: no staged music of at least 40 seconds under %s' % args.content)
    if args.write:
        try:
            write_table(dst, rows, previous)
        except (OSError, ValueError) as e:
            sys.exit('S47 sideband: %s' % e)
        print('S47 sideband: %d rows in %s' % (len(rows), dst))


if __name__ == '__main__':
    main()
