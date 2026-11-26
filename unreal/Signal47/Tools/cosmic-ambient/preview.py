#!/usr/bin/env python3
"""Compile the production DSP kernel, run behavioral checks and render a listening file."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import os
import shutil

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, help='Optional 72-second PCM16 stereo WAV')
# COSMIC-MIX2-20261126: the approved mix (s47.audio.CosmicMix2 1, cosmic-astronaut-v3.wav); 0 renders the old layer alone.
parser.add_argument('--mix2', type=int, choices=(0, 1), default=1)
parser.add_argument('--game-level', action='store_true', help='write mix2 at the game\'s scale with its default trim (s47.audio.CosmicMix2Gain)')
parser.add_argument('--content', type=Path, help='Content dir with Audio/Raw/sound_design (default: this project\'s, else the main copy\'s)')
parser.add_argument('--voices', type=Path, help='astronaut clips (default: Content/Audio/Raw/cosmic, else unreal/ArtSource/Audio/AstronautNight)')
args = parser.parse_args()
here = Path(__file__).resolve().parent
if args.output:
    args.output.parent.mkdir(parents=True, exist_ok=True)
compiler = os.environ.get('CXX') or shutil.which('c++') or shutil.which('clang++')
flags = []
if not compiler:
    sdk = Path.home() / '.local/opt/UnrealEngine-5.8.4/Engine/Extras/ThirdPartyNotUE/SDKs/HostLinux/Linux_x64'
    candidates = sorted(sdk.glob('*/x86_64-unknown-linux-gnu/bin/clang++'))
    if not candidates:
        parser.error('No C++ compiler found; set CXX or install a C++17 compiler')
    compiler = str(candidates[-1])
    flags = ['--sysroot=' + str(candidates[-1].parent.parent)]
project = here.parents[1]
main_project = Path.home() / 'SIGNAL-47/unreal/Signal47'
contents = [args.content] if args.content else [project / 'Content', main_project / 'Content']
refs = []
for content in contents:
    found = [content / 'Audio/Raw/sound_design' / (key + '.wav') for key in ('nasa_earth_chorus', 'nasa_cassini_jupiter')]
    if all(p.is_file() for p in found):
        refs = found
        break
voice_dirs = [args.voices] if args.voices else [c / 'Audio/Raw/cosmic' for c in contents] + [
    project.parents[0] / 'ArtSource/Audio/AstronautNight', main_project.parents[0] / 'ArtSource/Audio/AstronautNight']
voices = []
for folder in voice_dirs:
    voices = sorted(p for p in folder.glob('*.wav')) if folder.is_dir() else []
    if voices:
        break
if args.mix2 and (not refs or not voices):
    print('Warning: mix2 without ' + ' and '.join(n for n, v in (('references', refs), ('astronaut clips', voices)) if not v))
extra = ['--mix2', str(args.mix2)] + (['--game-level'] if args.game_level else [])
for p in refs:
    extra += ['--ref', str(p)]
for p in voices:
    extra += ['--voice', str(p)]
with tempfile.TemporaryDirectory(prefix='s47-cosmic-') as tmp:
    binary = Path(tmp) / 'preview'
    subprocess.run([compiler, *flags, '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                    '-I', str(here.parents[1] / 'Source/Signal47/Public'),
                    str(here / 'preview.cpp'), '-o', str(binary)], check=True)
    subprocess.run([str(binary)] + ([str(args.output.resolve())] if args.output else []) + extra, check=True)
