#!/usr/bin/env python3
"""AUDIO-SIZE-20261119 (Tom 19 November 2026, "Raa wav tar for mye plass"): the long media the game streams (FS47MediaSource,
S47Media.cpp) as Ogg Vorbis instead of 16-bit PCM WAVE. That is Content/Audio/Raw/media/music (the score, with its stems/) and
media/radio (the records): about 2.5 GB of PCM, nearly all of the .pak. Vorbis at quality 6 (about 190 kbit/s for 44.1 kHz stereo)
is about 9:1.

  media_ogg.py encode [--stash]   every media WAVE without an Ogg as new as it gets <name>.ogg beside it (ffmpeg libvorbis), checked
                                  with libvorbisfile (the decoder the game links): the same channels, rate and length in frames as
                                  the WAVE, and a chunk read after a seek the same samples as read in order. A file that fails keeps
                                  only its WAVE. With --stash, each WAVE whose Ogg passed is moved to Content/Audio/RawPcm/media
                                  (the same path below it): that folder is not staged (DefaultGame.ini stages Audio/Raw), so the
                                  package carries the Ogg only. A rename on the same disk: no copy.
  media_ogg.py restore            the stashed WAVEs back to Audio/Raw/media, and the Ogg files beside them removed: the package is
                                  PCM again (the game reads whichever is there).
  media_ogg.py check              every Ogg against its WAVE (in Raw/media or the stash), and the sizes.
  media_ogg.py ab DIR             A/B WAVs for listening: the PCM and the Ogg decoded back, for a few cues and one stem mix (README).

The game prefers the Ogg (FS47MediaSource::Resolve); a WAVE newer than its Ogg wins (a piece staged again by audio-raw.py or
build_music.py plays until the next encode); -S47MediaPcm plays the PCM, also from the stash, in a dev build. Scripts/package-linux.sh
runs "encode --stash" before the cook unless S47_MEDIA_PCM=1, which runs "restore" instead.
Content/Audio is ignored by Git: nothing here goes into Git. Needs ffmpeg with libvorbis, and libvorbisfile.so.3.
Usage: media_ogg.py {encode [--stash]|restore|check|ab DIR} [--content DIR] [--quality Q] [--jobs N]"""
import argparse
import array
import ctypes
import os
import shutil
import subprocess
import sys
import wave
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
CONTENT = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'Content')
GROUPS = ('music', 'radio')
CHUNK = 32768  # S47Media.cpp ChunkFrames


class Vorbis:
    """libvorbisfile through ctypes: the same calls S47Media.cpp makes (ov_pcm_total, ov_pcm_seek, ov_read)."""

    class _Info(ctypes.Structure):
        _fields_ = [('version', ctypes.c_int), ('channels', ctypes.c_int), ('rate', ctypes.c_long)]

    lib = None

    def __init__(self, path):
        if Vorbis.lib is None:
            L = ctypes.CDLL('libvorbisfile.so.3')
            L.ov_fopen.argtypes = [ctypes.c_char_p, ctypes.c_void_p]
            L.ov_clear.argtypes = [ctypes.c_void_p]
            L.ov_pcm_total.restype = ctypes.c_int64
            L.ov_pcm_total.argtypes = [ctypes.c_void_p, ctypes.c_int]
            L.ov_pcm_seek.argtypes = [ctypes.c_void_p, ctypes.c_int64]
            L.ov_streams.restype = ctypes.c_long
            L.ov_streams.argtypes = [ctypes.c_void_p]
            L.ov_read.restype = ctypes.c_long
            L.ov_read.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int,
                                  ctypes.POINTER(ctypes.c_int)]
            L.ov_info.restype = ctypes.POINTER(Vorbis._Info)
            L.ov_info.argtypes = [ctypes.c_void_p, ctypes.c_int]
            Vorbis.lib = L
        self.vf = ctypes.create_string_buffer(8192)  # (OggVorbis_File is under 1 KB on x86_64)
        if Vorbis.lib.ov_fopen(path.encode(), self.vf) != 0:
            raise ValueError('not an Ogg Vorbis file: ' + path)
        info = Vorbis.lib.ov_info(self.vf, -1).contents
        self.channels, self.rate = info.channels, info.rate
        self.frames = Vorbis.lib.ov_pcm_total(self.vf, -1)
        self.streams = Vorbis.lib.ov_streams(self.vf)

    def seek(self, frame):
        return Vorbis.lib.ov_pcm_seek(self.vf, frame) == 0

    def read(self, frames):
        want = frames * self.channels * 2
        buf = ctypes.create_string_buffer(want)
        got, section, holes = 0, ctypes.c_int(0), 0
        while got < want:
            n = Vorbis.lib.ov_read(self.vf, ctypes.addressof(buf) + got, min(want - got, 1 << 16), 0, 2, 1, ctypes.byref(section))
            if n == -3:  # OV_HOLE: go on after it, a few times at most (as S47Media.cpp)
                holes += 1
                if holes < 8:
                    continue
                break
            if n <= 0:
                break
            got += n
        return buf.raw[:got]

    def close(self):
        Vorbis.lib.ov_clear(self.vf)


def wav_shape(path):
    with wave.open(path, 'rb') as w:
        return w.getnchannels(), w.getframerate(), w.getnframes(), w.getsampwidth()


SKIP_DIRS = ('stems_adpcm',)  # the IMA ADPCM stems (stems_adpcm.py): already 4-bit, read as they are


def pcm16(path):
    """Whether a WAVE is 16-bit PCM (the wave module reads only PCM: an ADPCM or float file is not one)."""
    try:
        with wave.open(path, 'rb') as w:
            return w.getsampwidth() == 2
    except (OSError, EOFError, wave.Error):
        return False


def medias(content):
    """(media-relative path without extension) for every 16-bit PCM WAVE or Ogg under Raw/media/{music,radio}, and under the
    stash; not stems_adpcm/ or any other WAVE that is not 16-bit PCM (those stay as they are)."""
    out = set()
    for root in (os.path.join(content, 'Audio', 'Raw', 'media'), os.path.join(content, 'Audio', 'RawPcm', 'media')):
        for g in GROUPS:
            top = os.path.join(root, g)
            for d, dirs, files in os.walk(top):
                dirs[:] = [x for x in dirs if x not in SKIP_DIRS]
                for f in files:
                    base, ext = os.path.splitext(f)
                    if ext.lower() == '.ogg' or (ext.lower() == '.wav' and pcm16(os.path.join(d, f))):
                        out.add(os.path.relpath(os.path.join(d, base), root))
    return sorted(out)


def paths(content, rel):
    raw = os.path.join(content, 'Audio', 'Raw', 'media', rel)
    return raw + '.wav', raw + '.ogg', os.path.join(content, 'Audio', 'RawPcm', 'media', rel) + '.wav'


def verify(wav_path, ogg_path):
    """'' when the Ogg holds what the WAVE holds (channels, rate, frames) and seeks exactly; else why not."""
    try:
        return _verify(wav_path, ogg_path)
    except (OSError, ValueError, EOFError, wave.Error) as e:
        return 'unreadable: %s' % e


def _verify(wav_path, ogg_path):
    ch, rate, frames, width = wav_shape(wav_path)
    if width != 2:
        return 'the WAVE is not 16-bit'
    v = Vorbis(ogg_path)
    try:
        if v.streams != 1:
            return 'more than one logical stream'
        if (v.channels, v.rate, v.frames) != (ch, rate, frames):
            return 'shape %s against the WAVE %s' % ((v.channels, v.rate, v.frames), (ch, rate, frames))
        # a chunk read after a seek gives the samples a read in order gives (what grouped stems rely on)
        last = max(0, (frames - 1) // CHUNK)
        k = min(3, last)
        v.seek(0)
        seq = v.read(min(frames, (k + 1) * CHUNK))
        v.seek(k * CHUNK)
        if v.read(CHUNK)[:len(seq) - k * CHUNK * ch * 2] != seq[k * CHUNK * ch * 2:]:
            return 'a seek to chunk %d does not give the samples read in order' % k
        v.seek(last * CHUNK)
        tail = v.read(frames - last * CHUNK)
        if len(tail) != (frames - last * CHUNK) * ch * 2:
            return 'the last chunk is short'
        # and that chunk is the WAVE's, on the same frames (not shifted: the error is small against the signal there)
        with wave.open(wav_path, 'rb') as w:
            w.setpos(k * CHUNK)
            pcm = array.array('h', w.readframes(CHUNK))
        dec = array.array('h', seq[k * CHUNK * ch * 2:])
        n = min(len(pcm), len(dec))
        sig = sum(pcm[i] * pcm[i] for i in range(0, n, 7))
        err = sum((pcm[i] - dec[i]) ** 2 for i in range(0, n, 7))
        if sig > n * 4 and err > 0.1 * sig:
            return 'chunk %d does not match the WAVE (error %.3f of the signal)' % (k, err / sig)
    finally:
        v.close()
    return ''


def shape_matches(wav_path, ogg_path):
    """'' when the Ogg opens as one stream with the WAVE's channels, rate and frames (the cheap check of a stashed pair)."""
    try:
        ch, rate, frames, _ = wav_shape(wav_path)
        v = Vorbis(ogg_path)
        try:
            if v.streams != 1 or (v.channels, v.rate, v.frames) != (ch, rate, frames):
                return 'shape %s against the stashed WAVE %s' % ((v.channels, v.rate, v.frames), (ch, rate, frames))
        finally:
            v.close()
    except (OSError, ValueError, EOFError, wave.Error) as e:
        return 'unreadable: %s' % e
    return ''


def encode_one(content, rel, quality, stash):
    wav, ogg, kept = paths(content, rel)
    if not os.path.exists(wav) and not os.path.exists(kept):
        return rel, 'Ogg only (no WAVE to check it against)', 0, 0
    # the source: the staged WAVE, or (a second run, after --stash) the stashed one
    src = wav if os.path.exists(wav) else kept
    if src == kept and os.path.exists(ogg) and os.path.getmtime(ogg) >= os.path.getmtime(kept):
        why = shape_matches(kept, ogg)
        return (rel, 'stashed' if not why else 'FAIL ' + why, os.path.getsize(kept), os.path.getsize(ogg))
    if os.path.exists(ogg) and os.path.getmtime(ogg) >= os.path.getmtime(src):
        why = verify(src, ogg)
        state = 'kept' if not why else 'FAIL ' + why
    else:
        tmp = ogg + '.part'
        r = subprocess.run(['ffmpeg', '-v', 'error', '-nostdin', '-y', '-i', src, '-map_metadata', '-1', '-c:a', 'libvorbis',
                            '-q:a', str(quality), '-f', 'ogg', tmp], capture_output=True, text=True)
        if r.returncode != 0:
            if os.path.exists(tmp):
                os.remove(tmp)
            return rel, 'FAIL ffmpeg: ' + r.stderr.strip()[-200:], 0, 0
        why = verify(src, tmp)
        if why:
            os.remove(tmp)
            return rel, 'FAIL ' + why, 0, 0
        os.replace(tmp, ogg)
        state = 'encoded' if src == wav else 'encoded again from the stash'
    sizes = (os.path.getsize(src), os.path.getsize(ogg) if os.path.exists(ogg) else 0)
    if src == kept:
        if not state.startswith('FAIL'):
            os.utime(ogg)  # (newer than the stash, so the next run checks it cheaply)
    elif stash and not state.startswith('FAIL'):
        os.makedirs(os.path.dirname(kept), exist_ok=True)
        os.replace(wav, kept)
        os.utime(ogg)  # (the Ogg stays the newer: Resolve plays the newer of the two when both are back)
        state += ', WAVE stashed'
    return (rel, state) + sizes


def cmd_encode(a):
    rels = medias(a.content)
    with ThreadPoolExecutor(a.jobs) as ex:
        rows = list(ex.map(lambda r: encode_one(a.content, r, a.quality, a.stash), rels))
    pcm = sum(r[2] for r in rows)
    ogg = sum(r[3] for r in rows)
    fails = [r for r in rows if r[1].startswith('FAIL')]
    for r in rows:
        if a.verbose or r[1].startswith('FAIL'):
            print('S47 media_ogg: %s: %s' % (r[0], r[1]))
    counts = {}
    for r in rows:
        counts[r[1]] = counts.get(r[1], 0) + 1
    print('S47 media_ogg: %d media, %s; this run: %.1f MB of PCM as %.1f MB of Ogg' % (
        len(rows), ', '.join('%d %s' % (n, k) for k, n in sorted(counts.items())), pcm / 1e6, ogg / 1e6))
    return 1 if fails else 0


def cmd_restore(a):
    n = 0
    for rel in medias(a.content):
        wav, ogg, kept = paths(a.content, rel)
        if os.path.exists(kept):
            if os.path.exists(wav) and os.path.getmtime(wav) >= os.path.getmtime(kept):
                os.remove(kept)  # (a WAVE staged again since: it is the newer recording, the stash is stale)
            else:
                os.makedirs(os.path.dirname(wav), exist_ok=True)
                os.replace(kept, wav)
                n += 1
        if os.path.exists(wav) and os.path.exists(ogg):
            os.remove(ogg)
    print('S47 media_ogg: %d WAVEs back in Audio/Raw/media, their Ogg files removed' % n)
    return 0


def cmd_check(a):
    bad = 0
    pcm = ogg_bytes = 0
    for rel in medias(a.content):
        wav, ogg, kept = paths(a.content, rel)
        src = wav if os.path.exists(wav) else kept if os.path.exists(kept) else None
        if not os.path.exists(ogg):
            print('S47 media_ogg: %s: no Ogg (plays as PCM)' % rel)
            continue
        if not src:
            print('S47 media_ogg: %s: Ogg without a WAVE to check against' % rel)
            continue
        why = verify(src, ogg)
        pcm += os.path.getsize(src)
        ogg_bytes += os.path.getsize(ogg)
        if why:
            bad += 1
            print('S47 media_ogg: %s: FAIL %s' % (rel, why))
    print('S47 media_ogg: check %s; %.1f MB of PCM as %.1f MB of Ogg' % ('FAIL %d' % bad if bad else 'PASS', pcm / 1e6, ogg_bytes / 1e6))
    return 1 if bad else 0


AB = [
    # (name, media path, start s, length s, what it is)
    ('01_neon_drive', 'music/neon', 30, 45, 'Scott Buckley, "Neon": the drive and town cue (bright synths, the most top end)'),
    ('02_long_note_four_quiet', 'music/long_note_four', 60, 45, '"Long Note Four": eerie pool, long quiet pad (where any hiss would show)'),
    ('03_stille_bak_laven', 'music/s47_stille_bak_laven', 20, 45, 'own mix "Stille bak laaven": sneaking/ambient, sparse and soft'),
    ('04_radio_bama_country', 'radio/bama_country', 15, 40, 'the car radio record "Bama Country" (before the radio filter)'),
]


def decode(src, start, length, out):
    """An excerpt as 16-bit WAVE: from a WAVE as it is, from an Ogg with libvorbisfile (the samples the game plays; ffmpeg's own
    Vorbis decoder starts some files a few dozen samples off)."""
    if src.endswith('.ogg'):
        v = Vorbis(src)
        try:
            v.seek(int(start * v.rate))
            data, ch, rate = v.read(int(length * v.rate)), v.channels, v.rate
        finally:
            v.close()
    else:
        with wave.open(src, 'rb') as w:
            ch, rate = w.getnchannels(), w.getframerate()
            w.setpos(int(start * rate))
            data = w.readframes(int(length * rate))
    with wave.open(out, 'wb') as w:
        w.setnchannels(ch)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(data)


def levels(a_path, b_path):
    """(the excerpt's RMS level, the difference B - A's RMS level), dBFS, over both channels."""
    def rms(args):
        r = subprocess.run(['ffmpeg', '-v', 'info', '-nostdin'] + args + ['-f', 'null', '-'], capture_output=True, text=True)
        vals = [float(l.rsplit(':', 1)[1]) for l in r.stderr.splitlines() if 'RMS level dB' in l and 'Overall' not in l
                and l.rsplit(':', 1)[1].strip() not in ('-inf', 'inf')]
        over = [l for l in r.stderr.splitlines() if 'RMS level dB' in l]
        return float(over[-1].rsplit(':', 1)[1]) if over and over[-1].rsplit(':', 1)[1].strip() != '-inf' else (max(vals) if vals else -999.)
    sig = rms(['-i', a_path, '-af', 'astats=measure_perchannel=none'])
    diff = rms(['-i', a_path, '-i', b_path, '-filter_complex', '[1]volume=-1[n];[0][n]amix=inputs=2:normalize=0,astats=measure_perchannel=none'])
    return sig, diff


def cmd_ab(a):
    os.makedirs(a.ab, exist_ok=True)
    lines = []
    for name, rel, start, length, what in AB:
        wav, ogg, kept = paths(a.content, rel)
        src = wav if os.path.exists(wav) else kept
        if not (os.path.exists(src) and os.path.exists(ogg)):
            print('S47 media_ogg: ab: %s missing' % rel)
            continue
        decode(src, start, length, os.path.join(a.ab, name + '_A_pcm.wav'))
        decode(ogg, start, length, os.path.join(a.ab, name + '_B_ogg.wav'))
        lines.append((name, rel, start, length, what))
    # one stem mix: every stem of one piece summed (what the player hears with all stems in), PCM against Ogg
    piece = a.stem_piece
    stems = sorted(r for r in medias(a.content) if r.startswith('music/stems/' + piece + '__'))
    if stems:
        for tag, pick in (('A_pcm', 0), ('B_ogg', 1)):
            ins = []
            for k, rel in enumerate(stems):
                wav, ogg, kept = paths(a.content, rel)
                part = os.path.join(a.ab, '.stem%d.wav' % k)
                decode(ogg if pick else (wav if os.path.exists(wav) else kept), 20, 45, part)
                ins.append(part)
            cmd = ['ffmpeg', '-v', 'error', '-nostdin', '-y']
            for f in ins:
                cmd += ['-i', f]
            cut = ''.join('[%d]aformat=channel_layouts=stereo[s%d];' % (k, k) for k in range(len(ins)))
            cmd += ['-filter_complex', cut + ''.join('[s%d]' % k for k in range(len(ins))) + 'amix=inputs=%d:normalize=0' % len(ins),
                    '-c:a', 'pcm_s16le', os.path.join(a.ab, '05_stems_%s_%s.wav' % (piece, tag))]
            subprocess.run(cmd, check=True)
            for f in ins:
                os.remove(f)
        lines.append(('05_stems_' + piece, 'music/stems/%s__*' % piece, 20, 45,
                      'the stems of "%s" (%s) summed at unity, as SIDEBAND plays them with every stem in' % (
                          piece, ', '.join(s.split('__')[1] for s in stems))))
    with open(os.path.join(a.ab, 'README.md'), 'w', encoding='utf-8') as f:
        f.write('# A/B: media as 16-bit PCM WAVE (A) and as Ogg Vorbis q%s (B), AUDIO-SIZE-20261119\n\n' % a.quality)
        f.write('Each pair is the same excerpt: `_A_pcm.wav` is what the package carried until now, `_B_ogg.wav` is the Ogg the\n'
                'package carries now, decoded back to WAVE with libvorbisfile (the decoder the game links: the samples it plays).\n'
                'Listen on headphones at a high level; the quiet passages are where a codec shows. Made by\n'
                '`unreal/Signal47/Tools/music/media_ogg.py ab DIR`.\n\n')
        f.write('| pair | source | excerpt | what | level A | B - A |\n|---|---|---|---|---|---|\n')
        for name, rel, start, length, what in lines:
            sig, diff = levels(os.path.join(a.ab, name + '_A_pcm.wav'), os.path.join(a.ab, name + '_B_ogg.wav'))
            f.write('| `%s_A_pcm.wav` / `%s_B_ogg.wav` | `Content/Audio/Raw/media/%s` | %d s from %d s | %s | %.1f dBFS | %.1f dBFS (%.1f dB under) |\n' % (
                name, name, rel, length, start, what, sig, diff, sig - diff))
        f.write('\n"B - A" is the RMS level of what the codec changed (B minus A, sample by sample). Vorbis shapes that change under\n'
                'the music by its masking model, so it is not a hiss floor as the 4-bit ADPCM\'s was (10-16 dB(A) under the music).\n')
        f.write('\nIf B is not good enough anywhere: `S47_MEDIA_PCM=1` when packaging (or `media_ogg.py restore`) ships PCM again,\n'
                'and `-S47MediaPcm` plays the PCM in a dev build without moving anything.\n')
    print('S47 media_ogg: A/B files in %s (%d pairs)' % (a.ab, len(lines)))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', choices=('encode', 'restore', 'check', 'ab'))
    ap.add_argument('dir', nargs='?', help='ab: where the A/B files go')
    ap.add_argument('--content', default=CONTENT)
    ap.add_argument('--quality', type=float, default=6)
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--stash', action='store_true', help='encode: move the WAVEs whose Ogg passed to Content/Audio/RawPcm/media')
    ap.add_argument('--stem-piece', default='s47_county_road', help='ab: the piece whose stems are mixed')
    ap.add_argument('-v', '--verbose', action='store_true')
    a = ap.parse_args()
    if not shutil.which('ffmpeg'):
        sys.exit('media_ogg: needs ffmpeg')
    if a.cmd == 'ab':
        if not a.dir:
            sys.exit('media_ogg: ab needs a directory')
        a.ab = a.dir
    return {'encode': cmd_encode, 'restore': cmd_restore, 'check': cmd_check, 'ab': cmd_ab}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main())
