#!/usr/bin/env python3
"""The CB's and the walkie's recorded chatter (CB-SOUND-20261115): cut, band and level the clips in sources.json.

  python3 -I Tools/cbsounds/prepare.py --originals DIR   cut DIR/<source file> (the archive.org FLAC) into clips/<clip>.ogg
  python3 -I Tools/cbsounds/prepare.py --stage [CONTENT] write CONTENT/Audio/Raw/cb/<clip>.wav (default: this project's Content),
                                                         which the game reads at run time (S47CB::Clip)
  python3 -I Tools/cbsounds/prepare.py --check           the clips are all there and match sources.json

The original is downloaded data: it is only ever decoded by ffmpeg, never run. Needs python3 and ffmpeg only.
Each clip: mono, 44.1 kHz, band-passed 300 Hz to 3 kHz (two poles twice each side), levelled to its row's integrated loudness
(lufs; the mumbles -27 to -28, the tails -30, the beds -32) with the true peak under -3 dBFS, and 20 to 40 ms fades.
"""
import argparse
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
RATE = 44100
PEAK_DB = -3.0
BAND = 'highpass=f=300,highpass=f=300,lowpass=f=3000,lowpass=f=3000,aresample=%d' % RATE
FADES = {'mumble': (0.03, 0.04), 'tail': (0.02, 0.03), 'bed': (0.04, 0.04)}


def table():
    return json.load(open(os.path.join(HERE, 'sources.json'), encoding='utf-8'))


def measure(src, start, end, extra=''):
    chain = BAND + (',' + extra if extra else '') + ',ebur128=peak=true'
    err = subprocess.run(['ffmpeg', '-nostats', '-hide_banner', '-ss', '%.3f' % start, '-to', '%.3f' % end, '-i', src,
                          '-ac', '1', '-af', chain, '-f', 'null', '-'], capture_output=True, text=True, check=True).stderr
    summary = err[err.rfind('Summary:'):]
    loud = float(re.search(r'I:\s+(-?[\d.]+|-inf) LUFS', summary).group(1))
    peak = float(re.search(r'Peak:\s+(-?[\d.]+|-inf) dBFS', summary).group(1))
    return loud, peak


def cut(originals):
    t = table()
    src = os.path.join(originals, t['source']['file'])
    if not os.path.isfile(src):
        sys.exit('S47: cb sounds: missing original %s' % src)
    os.makedirs(os.path.join(HERE, 'clips'), exist_ok=True)
    for row in t['clips']:
        loud, peak = measure(src, row['from'], row['to'])
        gain = row['lufs'] - loud
        if peak + gain > PEAK_DB:
            gain = PEAK_DB - peak
        secs = row['to'] - row['from']
        fin, fout = FADES[row['kind']]
        chain = '%s,volume=%.2fdB,afade=t=in:d=%.3f,afade=t=out:st=%.3f:d=%.3f' % (BAND, gain, fin, secs - fout, fout)
        out = os.path.join(HERE, 'clips', row['clip'] + '.ogg')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', '%.3f' % row['from'], '-to', '%.3f' % row['to'], '-i', src,
                        '-ac', '1', '-af', chain, '-c:a', 'libvorbis', '-q:a', '6', out], check=True)
        now, top = measure(out, 0, secs + 1)
        print('S47: cb sound %s (%s): %.2f s, %.1f LUFS, peak %.1f dBFS' % (row['clip'], row['kind'], secs, now, top))


def stage(content):
    dest = os.path.join(content, 'Audio', 'Raw', 'cb')
    os.makedirs(dest, exist_ok=True)
    n = 0
    for row in table()['clips']:
        src = os.path.join(HERE, 'clips', row['clip'] + '.ogg')
        if not os.path.isfile(src):
            sys.exit('S47: cb sounds: no clip %s (run --originals first)' % src)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-ac', '1', '-ar', str(RATE), '-c:a', 'pcm_s16le',
                        os.path.join(dest, row['clip'] + '.wav')], check=True)
        n += 1
    print('S47: cb sounds staged: %d in %s' % (n, dest))


def check():
    rows = table()['clips']
    missing = [row['clip'] for row in rows if not os.path.isfile(os.path.join(HERE, 'clips', row['clip'] + '.ogg'))]
    if missing:
        sys.exit('S47: cb sounds missing: %s' % ', '.join(missing))
    print('S47: cb sounds: all %d clips there' % len(rows))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--originals')
    p.add_argument('--stage', nargs='?', const=os.path.join(HERE, '..', '..', 'Content'))
    p.add_argument('--check', action='store_true')
    a = p.parse_args()
    if a.originals:
        cut(a.originals)
    if a.stage:
        stage(os.path.abspath(a.stage))
    if a.check or not (a.originals or a.stage):
        check()


if __name__ == '__main__':
    main()
