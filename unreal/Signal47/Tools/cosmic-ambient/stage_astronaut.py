#!/usr/bin/env python3
"""COSMIC-MIX2-20261126: stage the NASA astronaut radio clips (unreal/ArtSource/Audio/AstronautNight, KILDER.md: NASA, public
domain; the same clips build_music.py lays into the night tracks) for the cosmic layer's far voice (s47.audio.CosmicMix2).

They go, unchanged, to Content/Audio/Raw/cosmic/<name>.wav, which the game reads at run time (FS47CosmicAmbient::LoadVoices) and
which is staged with the build like the other raw recordings (DefaultGame.ini: DirectoriesToAlwaysStageAsUFS Audio/Raw).
Content/Audio is git-ignored; no editor import is needed. Only the clips listed in KILDER.md are taken; a file already there
with the same bytes is left alone, nothing else in Content/Audio/Raw is touched.

Usage: stage_astronaut.py [--source DIR] [--content DIR] [--check]"""
import argparse
import hashlib
import shutil
import sys
import wave
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[1]
CLIPS = ('mercury6-zero-g.wav', 'mercury7-fireflies.wav', 'apollo12-cardiac-sim.wav', 'apollo12-all-weather.wav')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def pcm(path):
    with wave.open(str(path), 'rb') as w:
        if w.getsampwidth() != 2 or w.getnchannels() not in (1, 2) or w.getframerate() < 8000:
            raise ValueError(f'{path}: expected PCM16 mono/stereo')
        seconds = w.getnframes() / w.getframerate()
    if not 0.5 <= seconds <= 30:
        raise ValueError(f'{path}: {seconds:.1f} s, expected a short clip')
    return seconds


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--source', type=Path, default=PROJECT.parent / 'ArtSource/Audio/AstronautNight')
    ap.add_argument('--content', type=Path, default=PROJECT / 'Content')
    ap.add_argument('--check', action='store_true', help='only verify the staged clips match the sources')
    args = ap.parse_args()
    target = args.content / 'Audio/Raw/cosmic'
    if not (args.source / 'KILDER.md').is_file():
        raise ValueError(f'{args.source}: no KILDER.md (the clips\' provenance)')
    staged = 0
    for name in CLIPS:
        src = args.source / name
        seconds = pcm(src)
        dst = target / name
        if args.check:
            if not dst.is_file() or digest(dst) != digest(src):
                raise ValueError(f'{dst}: missing or differs from {src}')
        elif not dst.is_file() or digest(dst) != digest(src):
            target.mkdir(parents=True, exist_ok=True)
            tmp = dst.with_suffix('.staging')
            shutil.copyfile(src, tmp)
            tmp.replace(dst)
        staged += 1
        print(f'{"ok" if args.check else "staged"} {name} {seconds:.1f} s')
    print(f'{staged} astronaut clips in {target}')


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, wave.Error) as exc:
        sys.exit(f'stage_astronaut: {exc}')
