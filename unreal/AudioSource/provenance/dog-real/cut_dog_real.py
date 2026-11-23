#!/usr/bin/env python3
"""DOG-REAL-20261123: cuts the real CC0 dog recordings into the short clips the game plays in place of the synthesised dog0/dog1.
Needs only ffmpeg. Sources: see README.md here (kept outside Git, 30 MB). Usage: cut_dog_real.py SRC_DIR OUT_DIR [COPY_DIR]
Each cut: trimmed, 70 Hz high-pass, 15 ms fades, normalised to about -24 LUFS (measured, then a plain gain), true-peak limited, 48 kHz mono 16-bit."""
import json, os, re, shutil, subprocess, sys
SRC, OUT = sys.argv[1], sys.argv[2]
COPY = sys.argv[3] if len(sys.argv) > 3 else None
RL = lambda n: os.path.join(SRC, n)
# name: (source, start, end, extra filter)
CUTS = {
 'dog_real_whimper_a1': (RL('R01-13-Dog Whimpering.wav'), 1.0, 4.6, ''),
 'dog_real_whimper_a2': (RL('R01-13-Dog Whimpering.wav'), 5.5, 9.1, ''),
 'dog_real_whimper_a3': (RL('R01-13-Dog Whimpering.wav'), 10.0, 13.6, ''),
 'dog_real_whimper_b1': (RL('Puppy_at_a_night.ogg'), 5.8, 9.5, ''),
 'dog_real_whimper_b2': (RL('Puppy_at_a_night.ogg'), 25.0, 30.2, ''),
 'dog_real_whimper_b3': (RL('Puppy_at_a_night.ogg'), 33.0, 38.5, ''),
 'dog_real_pant_c': (RL('R01-19-Dog Panting.wav'), 4.0, 12.0, ''),
 'dog_real_bark_whine': (RL('R01-16-Low Bark and Whine.wav'), 1.4, 6.0, ''),
 'dog_real_bark_whine_short': (RL('R01-16-Low Bark and Whine.wav'), 6.4, 8.7, ''),
 'dog_real_bark_far1': (RL('R01-66-Dogs Barking and Whining.wav'), 29.8, 32.2, ',lowpass=f=2600,aecho=0.8:0.5:90:0.25'),
 'dog_real_bark_far2': (RL('R01-66-Dogs Barking and Whining.wav'), 43.9, 46.4, ',lowpass=f=2600,aecho=0.8:0.5:90:0.25'),
}
os.makedirs(OUT, exist_ok=True)
for name, (src, a, b, extra) in CUTS.items():
    d = b - a
    base = 'atrim=%s:%s,asetpts=PTS-STARTPTS,highpass=f=70,aformat=sample_rates=48000:channel_layouts=mono,afade=t=in:d=0.015,afade=t=out:st=%.3f:d=0.05' % (a, b, d - 0.05)
    base += extra
    m = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', src, '-af', base + ',loudnorm=I=-24:TP=-2:print_format=json', '-f', 'null', '-'], capture_output=True, text=True).stderr
    j = json.loads(re.findall(r'\{[^{}]*\}', m)[-1])
    gain = -24.0 - float(j['input_i'])
    dst = os.path.join(OUT, name + '.wav')
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-i', src, '-af', base + ',volume=%.2fdB,alimiter=limit=0.708:level=disabled' % gain, '-ar', '48000', '-ac', '1', '-c:a', 'pcm_s16le', dst], check=True)
    print('%-28s %5.1fs  gain %+.1f dB' % (name, d, gain))
    if COPY:
        os.makedirs(COPY, exist_ok=True); shutil.copy(dst, COPY)
