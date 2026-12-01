#!/usr/bin/env python3
"""NOYT-STAGE-20261201: packages never carry the YouTube-made sound-bank WAVEs (docs: YT_AUDIO_AUDIT, s47.audio.NoYtAll).

Content/Audio/Raw is staged whole (DefaultGame.ini DirectoriesToAlwaysStageAsUFS) and UE's ini cannot exclude single files, so
Scripts/package-linux.sh calls this around the cook:
  noyt-stage.py stash            move the nine files out of Content/Audio/Raw/sound_design into Content/Audio/RawYtStash (not staged)
  noyt-stage.py check-source     exit 1 if any of them is still under Audio/Raw (stash did not work)
  noyt-stage.py verify <dir>...  exit 1 if any of them is in a staged/package dir (file name match, and inside *.pak/*.utoc)
  noyt-stage.py restore          move them back (package-linux.sh does this on exit, also on failure)
Nothing is deleted. Keep the list in step with US47Audio::YtBankNames() (S47AudioMixer.cpp)."""
import os
import shutil
import sys

D = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW = os.path.join(D, 'Content', 'Audio', 'Raw', 'sound_design')
STASH = os.path.join(D, 'Content', 'Audio', 'RawYtStash')
NAMES = ['fluorescent_hum', 'fluorescent_flicker', 'electrical_hum', 'contact', 'old_vhs', 'vhs_noise', 'broken_radio', 'radio_noise', 'modem']
FILES = [n + '.wav' for n in NAMES]


def present(root):
    return [os.path.join(root, f) for f in FILES if os.path.isfile(os.path.join(root, f))]


def main(argv):
    cmd = argv[1] if len(argv) > 1 else ''
    if cmd == 'stash':
        for p in present(RAW):
            os.makedirs(STASH, exist_ok=True)
            dst = os.path.join(STASH, os.path.basename(p))
            if os.path.exists(dst):
                print('noyt-stage: %s exists in the stash already; not overwriting' % dst, file=sys.stderr)
                return 1
            shutil.move(p, dst)
            print('noyt-stage: stashed', os.path.basename(p))
        return main(['', 'check-source'])
    if cmd == 'restore':
        for f in FILES:
            src = os.path.join(STASH, f)
            if os.path.isfile(src) and not os.path.exists(os.path.join(RAW, f)):
                shutil.move(src, os.path.join(RAW, f))
        return 0
    if cmd == 'check-source':
        bad = present(RAW)
        for p in bad:
            print('noyt-stage: YouTube-made file would be staged: ' + p, file=sys.stderr)
        return 1 if bad else 0
    if cmd == 'verify':
        bad = []
        for root in argv[2:]:
            for dp, _, fs in os.walk(root):
                for f in fs:
                    p = os.path.join(dp, f)
                    if f in FILES:
                        bad.append(p)
                    elif f.endswith(('.pak', '.utoc')):
                        with open(p, 'rb') as h:
                            data = h.read()
                        for n in FILES:
                            if ('sound_design/' + n).encode() in data:
                                bad.append('%s (contains %s)' % (p, n))
        for p in bad:
            print('noyt-stage: YouTube-made file found in package: ' + p, file=sys.stderr)
        return 1 if bad else 0
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
