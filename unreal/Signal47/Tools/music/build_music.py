#!/usr/bin/env python3
"""MUSIC-20261113 (Tom, 13 November 2026): the score's and the radio's pieces that are not in unreal/AudioSource/music or radio (web/public until WEB-OUT-20261118).

  build_music.py free  [--inbox DIR]    the free downloads (CC BY 4.0 and public domain): trimmed, levelled, the radio's narrowed to AM
  build_music.py own   [--own FILE]     Tom's own "Signal 47 - Track 1 - Intro Drive" (id signal47_intro_drive)
  build_music.py mixes [--bundle DIR]   our own arrangements of the bought loops: four from the "1984 Retro Music Production Bundle"
                                        and "ABYSS", and five quiet ones that lay the 1980s loops over the dark ones
  build_music.py quiet [--bundle DIR]   the quiet beds, including two Highway night pieces
  build_music.py highway [--bundle DIR] only the new Caliche drive and two Highway night pieces; --previews DIR: listening copies as highway2
  build_music.py highway2 [--previews DIR]  round three, for Tom's ear first (in no pool of S47Score yet): a dusk drive, a
                                        night piece for the field with astronaut radio, and an approach; staged as the others,
                                        and 85-second listening copies with Cosmic Ambient under them and Sideband WIDE on them
  build_music.py sneak [--previews DIR]  MUSIC-SNEAK (Tom 15 November: «Prøv å lag en mer horror ambient når man sniker»): two
                                        horror beds for crouching in the dark, without pulse, radio or hits, and with little in
                                        1-4 kHz (the steps and the breath live there); staged as the others, the pool "sneak" in
                                        S47Score; listening copies of 85-90 s without Cosmic Ambient (Tom: «susing») and with FAR
  build_music.py retro [--previews DIR]  RETRO-20261115, round four for Tom's ear (in no pool of S47Score): four tests after
                                        "Sør mot Caliche" in a Stranger Things-like direction (the style, no tune from it); staged as
                                        the others, with plain 85-90 s listening copies (no Cosmic Ambient, no WIDE) and a hiss table
  build_music.py invasion [--previews DIR]  INVASION-MUSIC-20261116 (Tom 16 November: «bruk dette til å lage skremmende
                                        ambient-musikk til INVASION»): six pieces on D sharp minor that build with the waves (the
                                        still bed between them, the low pulse of waves 1-3, the pressure of 4 and on, the boss, the
                                        cold way out after being taken, the menu's lullaby), from Horror Ambience, Space & Planet,
                                        ABYSS, Techno Fx, two Phonk songstarters, Orchestral Braams and Impacts, Horror Screamers, a
                                        Lofi melody and the 1984 bundle; staged as the others (the INVASION pool of S47Score), with
                                        plain listening copies of the whole pieces and a hiss table
  build_music.py ambient2 [--previews DIR]  AMBIENT2-20261116 (Tom 16 November: «Lag også flere sanger, bruk alle kildene til å
                                        lage ambient-spor, inkludert astronaut-effekter»): seven ambient pieces for Freeform's pools
                                        (two night with distant astronaut radio, two eerie, one sneak, one for anywhere with a worn
                                        Lofi melody far inside, one drive on the 1984 pulse), from every source named; staged as
                                        the others, with plain listening copies of the whole pieces, a radio table and a hiss table
  build_music.py stems [--bundle DIR]   SIDEBAND-20261113: the nine own mixes again as stems (channels), two to four per piece,
                                        to DIR/Audio/Raw/media/music/stems/<piece>__<stem>.wav with stems.json beside them. The
                                        stems sum to the mix before the bus; they carry the bus's linear parts and the mix's own
                                        gain curves, and the game runs the one tape curve over their sum (FS47ScoreStems). Every
                                        stem is an arrangement of two loops or more: no bought loop is staged alone. Checked here:
                                        the sum against the bus, the rebuilt mix against the staged file, the game's sum against it.
                                        Staged at half the mixes' rate (22.05 kHz, 16 bit; see STEM_RATE below for why and how), a
                                        stem whose sides are 30 dB or more under its middle as one channel; checked as staged and
                                        as the game plays them.
  build_music.py stems --adpcm          SIDEBAND-STEMS-ADPCM: the staged PCM stems again as IMA ADPCM (4 bits, 4:1) to
                                        DIR/Audio/Raw/media/music/stems_adpcm/ with a stems.json of the same rows (stems_adpcm.py,
                                        ima_adpcm.py; numpy only). The PCM stems are not rendered again and not touched.
  build_music.py stems --adpcm-check    decode that set back (the mirror of the game's decoder) and measure it against the PCM
                                        set, stem by stem and piece by piece: --report FILE, --ab DIR (A/B of the worst cases)
  build_music.py all                    free, own and mixes
  build_music.py index                  only media.json's rows for what is staged
  --content DIR    the project's Content (default: this project's); the files go to DIR/Audio/Raw/media/{music,radio}/<name>.wav,
                   where FS47MediaSource::Open finds music/<name>.mp3 and radio/<name>.mp3 (S47Media.cpp)
  --previews DIR   also write listening copies there (mp3, at -16 LUFS: the staged files are quieter, like the rest of the score)

Nothing here is in Git but this recipe: Content/Audio is ignored, the bought loops and Tom's own track never leave this machine,
and the game runs without any of it (S47Score skips a piece whose file is missing; the radio keeps its first record).
The raw loops are never staged, only the finished mixes. Function Loops' terms for the bundle (use and editing in a game, no
redistribution of the sounds as sound files: Docs/Research/Assets/LYD_ULTIMATE_SFX_2026-11-10.md) are Tom's and Claude's
earlier summary, not a licence file: Tom confirms them against the vendor's EULA before a public release.

Levels follow what is already there, measured with ffmpeg ebur128 on 13 November 2026: the score's 17 pieces are -19.6 to
-25.4 LUFS (median -21.5), the radio's four records -21.9 to -22.9 (mono, 22.05 kHz, 90 to 5500 Hz: unreal/THIRD_PARTY_NOTICES.md).
The downloads are data: only ffmpeg ever decodes them. free/own/index need python3 and ffmpeg; mixes also numpy and scipy
(on this machine: /home/tom/stable-diffusion-webui-forge/venv/bin/python3 -I Tools/music/build_music.py mixes).
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(os.path.dirname(HERE))
MUSIC_LUFS = -21.5
RADIO_LUFS = -22.7
PREVIEW_LUFS = -16.0
INBOX = os.path.expanduser('~/Assets/signal47-free/_inbox/music-20261113')
OWN = os.path.expanduser('~/Desktop/SIGNAL 47/Music/Signal 47 - Track 1-Intro Drive.mp3')
BUNDLE = os.path.expanduser('~/Desktop/SIGNAL 47/bt25_ultimatesfxforgames_softwarebundle')

# The free pieces. Licences read on the pages below on 13 November 2026 (Docs/Research/FREE_ASSET_CATALOG.md).
#   out: media/<out>.wav; fade: seconds of fade-out at the end.
# Left out on purpose: loc-jukebox-655645 "De gospel train am comin'" (Harry C. Browne and the Knickerbocker Quartet, Columbia
# A2255, 1916): a minstrel-dialect number by a blackface performer. Not for this game.
FREE = [
    {'src': 'fma_look-back-steelguitar-organ-f-35.mp3', 'out': 'music/look_back_steelguitar', 'fade': 1.0,
     'title': 'Look Back Steelguitar Organ (F 35)', 'by': 'Lobo Loco', 'licence': 'CC BY 4.0',
     'url': 'https://freemusicarchive.org/music/Lobo_Loco/completely-free-2/look-back-steelguitar-organ-f-35/'},
    # 80 seconds, cut as a loop: it plays once (the score never repeats a piece back to back), with a longer fade at its end
    {'src': 'fma_stumping-slow-deltablues-guitar-steelguitar-f-30.mp3', 'out': 'music/stumping_slow_deltablues', 'fade': 2.5,
     'title': 'Stumping Slow Deltablues - Guitar Steelguitar (F 30)', 'by': 'Lobo Loco', 'licence': 'CC BY 4.0',
     'url': 'https://freemusicarchive.org/music/Lobo_Loco/completely-free-2/stumping-slow-deltablues-guitar-steelguitar-f-30/'},
    {'src': 'fma_03_-_Uuriter_-_Standby_Mode.mp3', 'out': 'music/standby_mode', 'fade': 2.0,
     'title': 'Standby Mode', 'by': 'Uuriter', 'licence': 'CC BY 4.0',
     'url': 'https://freemusicarchive.org/music/Uuriter/Analog_Fields_1913/03_-_Uuriter_-_Standby_Mode/'},
    {'src': 'fma_08_-_Uuriter_-_Routine_Drone.mp3', 'out': 'music/routine_drone', 'fade': 2.0,
     'title': 'Routine Drone', 'by': 'Uuriter', 'licence': 'CC BY 4.0',
     'url': 'https://freemusicarchive.org/music/Uuriter/Analog_Fields_1913/08_-_Uuriter_-_Routine_Drone/'},
    # Library of Congress National Jukebox, by way of the Internet Archive (Public Domain Mark): acoustic 78s, for the AM dial
    {'src': 'loc-jukebox-711901-hawaiian-hotel.mp3', 'out': 'radio/hawaiian_hotel', 'fade': 1.0, 'old': True,
     'title': 'Hawaiian Hotel', 'by': 'Frank Ferera and Anthony Franchini (1920)', 'licence': 'public domain',
     'url': 'https://www.loc.gov/item/jukebox-711901/'},
    {'src': 'loc-jukebox-122577-roll-on-silver-moon.mp3', 'out': 'radio/roll_on_silver_moon', 'fade': 1.0, 'old': True,
     'title': 'Roll On, Silver Moon', 'by': 'yodel song, Victor (1906)', 'licence': 'public domain',
     'url': 'https://www.loc.gov/item/jukebox-122577/'},
    {'src': 'loc-jukebox-132141-till-the-sands-of-the-desert-grow-cold.mp3', 'out': 'radio/till_the_sands', 'fade': 1.0, 'old': True,
     'title': 'Till the Sands of the Desert Grow Cold', 'by': 'Victor Orchestra (1912)', 'licence': 'public domain',
     'url': 'https://www.loc.gov/item/jukebox-132141/'},
]
# Tom's own track: the score's copy, and one narrowed to AM for a set that plays it as the radio does
OWN_OUT = [('music/signal47_intro_drive', False), ('radio/signal47_intro_drive', True)]
# SIDEBAND-20261113: which layers (in the order they are added below) make which stem. Every stem is two loops or more.
STEMS = {
    's47_night_freight': [('bed', (0, 1, 4)), ('low', (2, 10)), ('arps', (3, 8, 9)), ('drums', (5, 6, 7, 11))],
    's47_cold_dish': [('ground', (0, 1)), ('pads', (2, 3)), ('high', (4, 5))],
    's47_carrier_lock': [('bed', (1, 6, 7)), ('pulse', (2, 3, 8)), ('arp', (0, 4, 5, 9))],
    's47_county_road': [('bed', (0, 1, 11)), ('low', (3, 6)), ('arps', (2, 7, 9)), ('drums', (4, 5, 8, 10))],
    's47_third_shift': [('ground', (0, 1)), ('inside', (2, 3, 4))],
    's47_dry_lake': [('ground', (0, 1, 3)), ('lights', (2, 4)), ('low', (5, 6))],
    's47_vacancy': [('ground', (0, 1)), ('chords', (2, 3, 4))],
    's47_grey_hour': [('ground', (0, 1, 2)), ('pads', (3, 4)), ('top', (5, 6))],
    's47_standing_wave': [('ground', (0, 1)), ('low', (2, 3)), ('far', (4, 5))],
}
# SIDEBAND-20261113 (Tom: can the stems take less space?). The stems are staged at half the mixes' rate. Measured on the nine
# pieces as the game sums them: what lies above 11.025 kHz is 47 to 70 dB under the whole (-71 to -94 dBFS): the bus's 9.5 kHz
# low-pass is baked into every stem (linear() in master). 24 kHz was tried and gains nothing (what lies between 11 and 12 kHz is
# 50 dB under the whole in the brightest piece, and its images are no lower). The engine plays a file by linear interpolation to
# its own 48 kHz (FS47MediaSource::Process), which takes 1.5 dB at 5 kHz and 3.9 dB at 8 kHz from a 22.05 kHz file (0.4 and 1.0 dB
# from a 44.1 kHz one) and leaves images above 12 kHz. So: the game runs a fourth-order low-pass at STEM_LOWPASS_HZ over the stems'
# sum (S47ScoreStems.cpp, two BiquadFilterNodes) against the images, and an equaliser baked into the stems here gives back what
# the interpolation and that low-pass take, magnitude and phase, down to what a 44.1 kHz file keeps. Measured as the game plays
# them: level per band within 0.1 dB of the 44.1 kHz stems up to 10 kHz, nothing added above 12 kHz.
STEM_RATE = 22050
STEM_LOWPASS_HZ = 11000.0
STEM_LOWPASS_Q = (0.5411961, 1.3065630)   # a fourth-order Butterworth as two sections (S47ScoreStems.cpp has the same two, in dB)
STEM_MONO_SIDE_DB = -30.0                 # a stem whose sides are this far under its middle over the whole file is staged as one channel
MIXES = ['music/s47_night_freight', 'music/s47_cold_dish', 'music/s47_carrier_lock', 'music/s47_county_road', 'radio/s47_night_freight',
         'music/s47_third_shift', 'music/s47_dry_lake', 'music/s47_vacancy', 'music/s47_grey_hour', 'music/s47_standing_wave']

TRIM = ('silenceremove=start_periods=1:start_duration=0:start_silence=0.15:start_threshold=-50dB:detection=peak,areverse,'
        'silenceremove=start_periods=1:start_duration=0:start_silence=0.15:start_threshold=-50dB:detection=peak,areverse')
# The AM dial: mono, 90 to 5500 Hz as the first four records; an acoustic 78 has nothing under 150 Hz but rumble and
# nothing over 5 kHz but shellac, and a station's own compressor evens it out
AM = 'pan=mono|c0=0.5*c0+0.5*c1,highpass=f=90,lowpass=f=5500'
# (the declicker and the limiter take the shellac's ticks down: measured 2 to 5 dB off the peaks, the loudness unchanged)
AM_OLD = ('pan=mono|c0=0.5*c0+0.5*c1,adeclick=threshold=4,highpass=f=150,highpass=f=150,lowpass=f=4800,lowpass=f=4800,'
          'acompressor=threshold=-26dB:ratio=3:attack=20:release=400:makeup=1,alimiter=limit=0.3:attack=2:release=60:level=false')


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, **kw)


def loudness(path, pre=None):
    """Integrated loudness (LUFS), true peak (dBTP) and length (s) of a file, after an optional filter chain."""
    chain = (pre + ',' if pre else '') + 'ebur128=peak=true'
    r = run(['ffmpeg', '-hide_banner', '-nostats', '-i', path, '-map', '0:a:0', '-af', chain, '-f', 'null', '-'])
    text = r.stderr.decode('utf-8', 'replace')
    tail = text[text.rfind('Summary:'):]
    i = re.search(r'I:\s+(-?[\d.]+) LUFS', tail)
    p = re.search(r'Peak:\s+(-?[\d.]+) dBFS', tail)
    t = re.findall(r'time=(\d+):(\d+):([\d.]+)', text)
    if r.returncode != 0 or not i or not p:
        sys.exit('S47 music: ffmpeg could not measure %s: %s' % (path, text[-300:]))
    secs = (int(t[-1][0]) * 3600 + int(t[-1][1]) * 60 + float(t[-1][2])) if t else 0.0
    return float(i.group(1)), float(p.group(1)), secs


def duration(path):
    r = run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', path])
    return float(r.stdout.decode().strip())


def stage(src, dst, target, pre=None, fade=1.0, rate=44100, channels=2):
    """src, through pre, without the silence at its ends, at target LUFS with short fades, as PCM16 WAVE at dst."""
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='s47music') as tmp:
        mid = os.path.join(tmp, 'mid.wav')
        chain = (pre + ',' if pre else '') + TRIM
        r = run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-map', '0:a:0', '-af', chain, '-ar', str(rate), '-ac', str(channels),
                 '-c:a', 'pcm_f32le', mid])
        if r.returncode != 0:
            sys.exit('S47 music: ffmpeg failed on %s: %s' % (src, r.stderr.decode('utf-8', 'replace')[-300:]))
        lufs, peak, _ = loudness(mid)
        secs = duration(mid)
        gain = target - lufs
        if peak + gain > -1.0:  # never louder than a true peak of -1 dBTP
            gain = -1.0 - peak
        out = 'volume=%.2fdB,afade=t=in:st=0:d=0.03,afade=t=out:st=%.3f:d=%.3f,aresample=osf=s16:dither_method=triangular' % (
            gain, max(0.0, secs - fade), fade)
        tmpdst = dst + '.tmp-%d.wav' % os.getpid()
        r = run(['ffmpeg', '-v', 'error', '-y', '-i', mid, '-af', out, '-c:a', 'pcm_s16le', '-f', 'wav', tmpdst])
        if r.returncode != 0:
            sys.exit('S47 music: ffmpeg failed writing %s: %s' % (dst, r.stderr.decode('utf-8', 'replace')[-300:]))
        os.replace(tmpdst, dst)
    lufs, peak, secs = loudness(dst)
    print('S47 music: %-44s %6.1f s  %6.1f LUFS  %5.1f dBTP' % (os.path.relpath(dst, os.path.dirname(os.path.dirname(dst))), duration(dst), lufs, peak))
    return dst


def preview(src, dst, start=None, secs=None):
    """A listening copy: mp3 at PREVIEW_LUFS; a clip when start and secs are given, and never over 6 MB."""
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    total = duration(src)
    cut = []
    if start is not None:
        start = max(0.0, min(start, total - secs))
        cut = ['-ss', '%.2f' % start, '-t', '%.2f' % secs]
    length = secs if start is not None else total
    lufs, peak, _ = loudness(src)
    gain = min(PREVIEW_LUFS - lufs, -1.0 - peak)
    rate = 192 if length * 192000 / 8 < 5.8e6 else 160 if length * 160000 / 8 < 5.8e6 else 128
    fades = 'volume=%.2fdB' % gain
    if start is not None:
        fades += ',afade=t=in:st=0:d=0.3,afade=t=out:st=%.2f:d=0.6' % (secs - 0.6)
    r = run(['ffmpeg', '-v', 'error', '-y'] + cut + ['-i', src, '-af', fades, '-c:a', 'libmp3lame', '-b:a', '%dk' % rate, dst])
    if r.returncode != 0:
        sys.exit('S47 music: preview failed for %s: %s' % (src, r.stderr.decode('utf-8', 'replace')[-300:]))


def index(media):
    """media.json: the web names of everything in media/{music,radio} (audio-raw.py writes the same rows)."""
    path = os.path.join(os.path.dirname(media), 'media.json')
    rows = {}
    if os.path.isfile(path):
        rows = json.load(open(path, encoding='utf-8'))
    for group in ('music', 'radio'):
        for wav in sorted(glob.glob(os.path.join(media, group, '*.wav'))):
            base = os.path.splitext(os.path.basename(wav))[0]
            rows['%s/%s.mp3' % (group, base)] = 'media/%s/%s.wav' % (group, base)
    tmp = path + '.tmp-%d' % os.getpid()
    with open(tmp, 'w', encoding='utf-8') as f:
        json.dump(rows, f, ensure_ascii=False, indent=1, sort_keys=True)
    os.replace(tmp, path)
    print('S47 music: media.json has %d rows' % len(rows))


def free(media, inbox, previews):
    if not os.path.isdir(inbox):
        print('S47 music: no %s: the free pieces are left out (the game plays without them)' % inbox)
        return
    for row in FREE:
        src = os.path.join(inbox, row['src'])
        if not os.path.isfile(src):
            print('S47 music: %s is not in the inbox: left out' % row['src'])
            continue
        radio = row['out'].startswith('radio/')
        dst = os.path.join(media, row['out'] + '.wav')
        if radio:
            stage(src, dst, RADIO_LUFS, AM_OLD if row.get('old') else AM, row['fade'], 22050, 1)
        else:
            stage(src, dst, MUSIC_LUFS, None, row['fade'])
        if previews:
            name = ('radio_am_' if radio else 'new_') + os.path.basename(row['out']) + '_30s.mp3'
            preview(dst, os.path.join(previews, name), 40, 30)


def own(media, src, previews):
    if not os.path.isfile(src):
        print('S47 music: no %s: Tom\'s own track is left out (the game plays without it)' % src)
        return
    for out, radio in OWN_OUT:
        dst = os.path.join(media, out + '.wav')
        if radio:
            stage(src, dst, RADIO_LUFS, AM, 1.0, 22050, 1)
        else:
            stage(src, dst, MUSIC_LUFS, None, 1.0)
    if previews:
        preview(os.path.join(media, OWN_OUT[0][0] + '.wav'), os.path.join(previews, 'new_signal47_intro_drive_20s.mp3'), 30, 20)


# ---------------------------------------------------------------- the mixes
# Each piece is one kit's loops, phase-locked to one bar grid (a loop always plays the bar the piece is on, whenever it comes
# in), so the kit's own chord cycle holds. Layers come and go on bar lines; levels are set from each loop's measured loudest
# half, not by ear. The bus: 30 Hz high-pass, a little narrower, 9.5 kHz low-pass, soft saturation, slow wow, 2:1 compression
# of the loudest few dB, a ceiling, then MUSIC_LUFS. Tom has heard the first four (13 November: "kule, og kan brukes utenfor radioen også").
SR = 44100


def mixes(media, bundle, previews, first=True, quiet=True, stems=False, highway_only=False, highway2=False, listen=None, sneak=False, retro_round=False, invasion=False, ambient2=False):
    retro = os.path.join(bundle, '1984 Retro Music Production Bundle')
    abyss = os.path.join(bundle, 'ABYSS - Dark Cinematic', 'Loops')
    scifi = os.path.join(bundle, 'Ambience & SFX', 'Ambience SciFi')
    if not os.path.isdir(retro) or not os.path.isdir(abyss) or not os.path.isdir(scifi):
        print('S47 music: no bought bundle at %s: the mixes are left out (the game plays without them)' % bundle)
        return
    try:
        import numpy as np
        from scipy.signal import butter, fftconvolve, freqz, lfilter, resample_poly, sosfilt, welch
    except ImportError:
        print('S47 music: numpy and scipy are needed for the mixes: left out (see this file\'s head)')
        return

    def load(path, semi=0):
        hits = glob.glob(glob.escape(path)) or glob.glob(path)
        if len(hits) != 1:
            sys.exit('S47 music: loop not found (or not unique): %s' % path)
        # semi: semitones by tape speed (pitch and tempo together, as on a deck: no stretching, so nothing to smear)
        speed = ['-af', 'aresample=%d,asetrate=%d,aresample=%d' % (SR, round(SR * 2 ** (semi / 12.0)), SR)] if semi else []
        raw = run(['ffmpeg', '-v', 'error', '-i', hits[0]] + speed + ['-ac', '2', '-ar', str(SR), '-f', 'f32le', '-']).stdout
        x = np.frombuffer(raw, dtype=np.float32).astype(np.float64).reshape(-1, 2)
        if len(x) < SR // 4:
            sys.exit('S47 music: loop is empty: %s' % path)
        return x

    def loud_rms(x):
        # the level of the loudest half of its 200 ms windows: a loop that rests half its bars is not turned up for it
        w = SR // 5
        n = len(x) // w
        p = (x[:n * w] ** 2).reshape(n, w, 2).mean(axis=(1, 2))
        p = np.sort(p)[n // 2:]
        return 10 * np.log10(p.mean() + 1e-12)

    def sos(kind, hz, order=2):
        return butter(order, hz, kind, fs=SR, output='sos')

    def ramp(n, up=True):
        t = np.sin(np.linspace(0, np.pi / 2, max(2, n))) ** 2
        return t if up else t[::-1]

    def split_of(name, n):
        # stems mode: one bus per stem, and which stem each layer goes to
        rows = STEMS[name] if stems else []
        where = {layer: k for k, (_, layers) in enumerate(rows) for layer in layers}
        return [np.zeros((n, 2)) for _ in rows], where

    class Piece:
        def __init__(self, bpm, bars, name):
            self.spb = SR * 240.0 / bpm
            self.bars = bars
            self.bpm = bpm
            self.n = int(round(bars * self.spb))
            self.bus = np.zeros((self.n, 2))
            self.used = []
            self.name = name
            self.parts, self.where = split_of(name, self.n)

        def named(self):
            if not stems:
                return None
            if sorted(self.where) != list(range(len(self.used))):
                sys.exit('S47 music: %s: STEMS does not name every layer once' % self.name)
            return dict(bpm=self.bpm, parts=[(STEMS[self.name][k][0], x, [self.used[i] for i in STEMS[self.name][k][1]]) for k, x in enumerate(self.parts)])

        def at(self, bar):
            return int(round(bar * self.spb))

        def add(self, path, level, spans, lp=None, hp=None, perc=False, once=False, open_from=None, close_to=None, width=1.0):
            """spans: (from bar, to bar, fade-in bars, fade-out bars). open_from/close_to: (Hz, bars) low-pass that opens over the
            first span's first bars or closes over the last span's last bars."""
            x = load(path)
            layer = len(self.used)
            self.used.append(os.path.relpath(path, bundle))
            x = x * 10 ** ((level - loud_rms(x)) / 20)
            if width != 1.0:
                mid, side = x.mean(axis=1), (x[:, 0] - x[:, 1]) / 2
                x = np.stack([mid + side * width, mid - side * width], axis=1)
            edge = int(0.002 * SR)
            x[-edge:] *= ramp(edge, False)[:, None]  # no click where a loop wraps
            if not perc:
                x[:edge // 2] *= ramp(edge // 2)[:, None]
            for k, (b0, b1, fin, fout) in enumerate(spans):
                s, e = self.at(b0), min(self.n, self.at(b1))
                if once:
                    e = min(e, s + len(x))
                    seg = x[:e - s].copy()
                else:
                    seg = x[np.arange(s, e) % len(x)]
                if hp:
                    seg = sosfilt(sos('highpass', hp), seg, axis=0)
                if lp:
                    seg = sosfilt(sos('lowpass', lp), seg, axis=0)
                if open_from and k == 0:
                    n = min(len(seg), int(open_from[1] * self.spb))
                    a = ramp(n)[:, None]
                    seg[:n] = sosfilt(sos('lowpass', open_from[0]), seg[:n], axis=0) * (1 - a) + seg[:n] * a
                if close_to and k == len(spans) - 1:
                    n = min(len(seg), int(close_to[1] * self.spb))
                    a = ramp(n, False)[:, None]
                    dull = sosfilt(sos('lowpass', close_to[0]), seg, axis=0)[-n:]
                    seg[-n:] = dull * (1 - a) + seg[-n:] * a
                n = min(len(seg), max(int(0.005 * SR), int(fin * self.spb)))
                seg[:n] *= ramp(n)[:, None]
                n = min(len(seg), max(int(0.005 * SR), int(fout * self.spb)))
                seg[-n:] *= ramp(n, False)[:, None]
                self.bus[s:e] += seg
                if self.parts:
                    self.parts[self.where[layer]][s:e] += seg

    def measure(x, rate=SR):
        raw = (np.clip(x, -1, 1)).astype('<f4').tobytes()
        r = run(['ffmpeg', '-hide_banner', '-nostats', '-f', 'f32le', '-ar', str(rate), '-ac', '2', '-i', '-', '-af', 'ebur128=peak=true', '-f', 'null', '-'], input=raw)
        tail = r.stderr.decode('utf-8', 'replace')
        tail = tail[tail.rfind('Summary:'):]
        return float(re.search(r'I:\s+(-?[\d.]+) LUFS', tail).group(1)), float(re.search(r'Peak:\s+(-?[\d.]+) dBFS', tail).group(1))

    def master(x, name, wow=0.0006, ceiling=-1.0, split=None):
        raw = x

        def linear(v):
            # the bus's linear parts, the same for the mix and for every stem
            v = sosfilt(sos('highpass', 30), v, axis=0)
            vm, vs = v.mean(axis=1), (v[:, 0] - v[:, 1]) / 2
            v = np.stack([vm + vs * 0.85, vm - vs * 0.85], axis=1)
            return sosfilt(sos('lowpass', 9500), v, axis=0)

        x = linear(x)
        # work at a known level: the loudest half at -18 dBFS
        scale = 10 ** ((-18 - loud_rms(x)) / 20)
        x *= scale
        x = np.tanh(x * 1.6) / 1.6  # tape-like: the peaks round off, the body is left alone
        # wow: a slow drift in pitch of about 0.06 %, as a deck's capstan gives
        t = np.arange(len(x), dtype=np.float64)
        delay = wow * SR / (2 * np.pi * 0.45) * (1 + np.sin(2 * np.pi * 0.45 * t / SR)) + 0.00008 * SR / (2 * np.pi * 5.7) * (1 + np.sin(2 * np.pi * 5.7 * t / SR))
        src = np.clip(t - delay, 0, len(x) - 1)
        x = np.stack([np.interp(src, t, x[:, 0]), np.interp(src, t, x[:, 1])], axis=1)
        # bus compression at control rate (10 ms): 2:1 over -20 dBFS RMS, 30 ms attack, 300 ms release, at most 4 dB
        hop = SR // 100
        n = len(x) // hop
        level = 10 * np.log10((x[:n * hop] ** 2).reshape(n, hop, 2).mean(axis=(1, 2)) + 1e-12)
        want = np.clip((level + 20) / 2, 0, 4) * -1.0
        got = np.zeros(n)
        g = 0.0
        ka, kr = 1 - np.exp(-0.010 / 0.030), 1 - np.exp(-0.010 / 0.300)
        for i in range(n):
            g += (want[i] - g) * (ka if want[i] < g else kr)
            got[i] = g
        gain = np.interp(np.arange(len(x)), np.arange(n) * hop + hop / 2, got)
        comp = 10 ** (gain / 20)
        x *= comp[:, None]
        # ceiling: 5 ms look-ahead, nothing over -4 dBFS at this working level
        peak = np.abs(x).max(axis=1)
        look = int(0.005 * SR)
        n2 = len(peak) // look
        blk = peak[:n2 * look].reshape(n2, look).max(axis=1)
        blk = np.maximum(blk, np.roll(blk, -1))
        need = np.minimum(1.0, 10 ** (-4 / 20) / np.maximum(blk, 1e-9))
        for i in range(1, n2):  # 80 ms release
            need[i] = min(need[i], need[i - 1] + (1 - need[i - 1]) * 0.06) if need[i] > need[i - 1] else need[i]
        ceil = np.interp(np.arange(len(x)), np.arange(n2) * look, need)
        x *= ceil[:, None]
        lufs, _ = measure(x)
        final = 10 ** ((MUSIC_LUFS - lufs) / 20)
        x *= final
        lufs, peak = measure(x)
        if peak > ceiling:
            sys.exit('S47 music: %s peaks at %.1f dBTP' % (name, peak))
        dst = os.path.join(media, 'music', name + '.wav')
        if split is not None:
            write_stems(x, raw, name, split, linear, scale, src, t, comp * ceil, final, dst)
            return dst
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        tmpdst = dst + '.tmp-%d.wav' % os.getpid()
        r = run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '-', '-af', 'aresample=osf=s16:dither_method=triangular',
                 '-c:a', 'pcm_s16le', '-f', 'wav', tmpdst], input=x.astype('<f4').tobytes())
        if r.returncode != 0:
            sys.exit('S47 music: ffmpeg failed writing %s' % dst)
        os.replace(tmpdst, dst)
        print('S47 music: %-44s %6.1f s  %6.1f LUFS  %5.1f dBTP (mix)' % ('music/' + name + '.wav', len(x) / SR, lufs, peak))
        if previews:
            preview(dst, os.path.join(previews, 'mix_' + name + '.mp3'))
        return dst

    def under(a, ref):
        return 10 * np.log10((a ** 2).mean() / ((ref ** 2).mean() + 1e-30) + 1e-30)

    def stem_lowpass():
        # the game's two BiquadFilterNodes ('lowpass', Q in dB there) at its 48 kHz: (b, a) each
        rows = []
        for q in STEM_LOWPASS_Q:
            w0 = 2 * np.pi * STEM_LOWPASS_HZ / 48000.0
            al, cs = np.sin(w0) / (2 * q), np.cos(w0)
            rows.append((np.array([(1 - cs) / 2, 1 - cs, (1 - cs) / 2]) / (1 + al), np.array([1 + al, -2 * cs, 1 - al]) / (1 + al)))
        return rows

    def stem_equaliser(taps=255, hold=10500.0, nfft=4096):
        """What the stems are given before they are staged, at STEM_RATE: the inverse of the engine's linear interpolation from that
        rate (sinc squared) and of the game's low-pass (magnitude and phase), down to what interpolation from 44.1 kHz leaves, so
        that a stem sounds in the game as its 44.1 kHz form did. The magnitude is held from `hold` up."""
        f = np.arange(nfft // 2 + 1) * STEM_RATE / nfft
        fc = np.minimum(f, hold)
        mag = np.sinc(fc / float(SR)) ** 2 / np.sinc(fc / float(STEM_RATE)) ** 2
        low, low_held = np.ones(len(f), dtype=complex), np.ones(len(f), dtype=complex)
        for b, a in stem_lowpass():
            low = low * freqz(b, a, worN=np.minimum(f, STEM_RATE / 2.0 - 1), fs=48000.0)[1]
            low_held = low_held * freqz(b, a, worN=fc, fs=48000.0)[1]
        want = mag / np.abs(low_held) * np.exp(-1j * np.unwrap(np.angle(low)))
        want = want * np.exp(-2j * np.pi * f / STEM_RATE * ((taps - 1) / 2))
        return np.fft.irfft(want, nfft)[:taps] * np.kaiser(taps, 6.0)

    def equalise(y, h):
        k = (len(h) - 1) // 2
        return np.stack([np.convolve(y[:, c], h, mode='full')[k:k + len(y)] for c in range(y.shape[1])], axis=1)

    def engine_play(x, rate, n48):
        # FS47MediaSource::Process: the position moves rate / 48000 a frame, linear interpolation between two frames
        pos = np.arange(n48) * (rate / 48000.0)
        pos = pos[pos < len(x) - 1]
        i = pos.astype(np.int64)
        f = (pos - i)[:, None]
        y = x[i] * (1 - f) + x[i + 1] * f
        return np.concatenate([y, np.zeros((n48 - len(y), x.shape[1]))])

    def band_levels(x48):
        f, P = welch(x48, 48000, nperseg=8192, axis=0)
        P = P.sum(axis=1)
        return [10 * np.log10(P[(f >= a) & (f < b)].sum() * (f[1] - f[0]) + 1e-30) for a, b in ((2000, 6000), (6000, 10000), (12000, 24000))]

    def write_wav16(path, y, rate):
        import wave
        q = np.clip(np.round(y * 32768.0), -32768, 32767).astype('<i2')
        with wave.open(path, 'wb') as w:
            w.setnchannels(y.shape[1])
            w.setsampwidth(2)
            w.setframerate(rate)
            w.writeframes(q.tobytes())
        return q.astype(np.float64) / 32768.0   # as the game reads it back

    def write_stems(mix, raw, name, split, linear, scale, src, t, curve, final, staged):
        """SIDEBAND-20261113. Each stem gets the bus's linear parts, the working level, the wow and the mix's own gain curves
        (compression, ceiling, level), but not the tape curve: that cannot be shared out between stems, so the game runs it once
        over their sum, at the working level (stems.json's "level" is the gain between that level and the staged one)."""
        parts = split['parts']
        total = sum(x for _, x, _ in parts)
        before = under(total - raw, raw)
        if before > -200:
            sys.exit('S47 music: %s: the stems do not sum to the mix before the bus (%.0f dB)' % (name, before))
        out, files = [], []
        for label, x, loops in parts:
            if len(loops) < 2:
                sys.exit('S47 music: %s: stem %s is one loop alone' % (name, label))
            v = linear(x) * scale
            v = np.stack([np.interp(src, t, v[:, 0]), np.interp(src, t, v[:, 1])], axis=1)
            out.append((label, v * curve[:, None] * final, loops))
        # what the game makes of them: the sum, to the working level, through the tape curve, back
        game = np.tanh(sum(v for _, v, _ in out) / final * 1.6) / 1.6 * final
        after = under(game - mix, mix)
        lufs_game, peak_game = measure(game)
        lufs_mix, _ = measure(mix)
        rebuilt = None
        if os.path.isfile(staged):
            was = np.frombuffer(run(['ffmpeg', '-v', 'error', '-i', staged, '-ac', '2', '-ar', str(SR), '-f', 'f32le', '-']).stdout, dtype=np.float32).astype(np.float64).reshape(-1, 2)
            m = min(len(was), len(mix))
            rebuilt = under(mix[:m] - was[:m], was[:m])
        if after > -30 or abs(lufs_game - lufs_mix) > 0.5 or peak_game > -0.5:
            sys.exit('S47 music: %s: the stems through the tape curve are %.1f dB from the mix (%.1f against %.1f LUFS, peak %.1f)' % (name, after, lufs_game, lufs_mix, peak_game))
        folder = os.path.join(media, 'music', 'stems')
        os.makedirs(folder, exist_ok=True)
        # the staged form: half the rate, the equaliser, one channel where the sides are far enough under the middle, 16 bit
        h = stem_equaliser()
        n48 = int(len(mix) * 48000 // SR)
        played, lin_got, lin_ref, size, frames, ends, pending = np.zeros((n48, 2)), 0.0, 0.0, 0, 0, 0.0, []
        for label, v, loops in out:
            mid, side = v.mean(axis=1), (v[:, 0] - v[:, 1]) / 2
            side_db = float(under(side, mid))
            likeness = float((v[:, 0] * v[:, 1]).sum() / (np.sqrt((v[:, 0] ** 2).sum() * (v[:, 1] ** 2).sum()) + 1e-30))
            mono = side_db <= STEM_MONO_SIDE_DB
            whole = equalise(resample_poly(v, 1, 2, axis=0), h)
            y = equalise(resample_poly(mid[:, None], 1, 2, axis=0), h) if mono else whole
            if np.abs(y).max() >= 1.0:
                sys.exit('S47 music: %s: stem %s would clip as staged' % (name, label))
            dst = os.path.join(folder, '%s__%s.wav' % (name, label))
            z = write_wav16(dst + '.new', y, STEM_RATE)   # (beside the old one until this piece has passed its checks)
            pending.append(dst)
            both = np.repeat(z, 2, axis=1) if mono else z   # (a one-channel deck goes to both speakers as it is: no pan law)
            lin_got, lin_ref = lin_got + both, lin_ref + whole
            played += engine_play(both, STEM_RATE, n48)
            edge = int(0.005 * STEM_RATE)
            ends = max(ends, float(np.abs(z[:edge]).max()), float(np.abs(z[-edge:]).max()))
            size += os.path.getsize(dst + '.new')
            frames = len(z)
            files.append(dict(stem=label, file='%s__%s.wav' % (name, label), loops=len(loops), lufs=round(measure(v)[0], 1), channels=1 if mono else 2,
                              mono=bool(mono), side_under_mid_db=round(side_db, 1), likeness=round(likeness, 3),
                              why='sides %.1f dB under the middle: %s' % (-side_db, 'one channel' if mono else 'kept in two (needs %.0f)' % -STEM_MONO_SIDE_DB)))
        # as staged: the staged stems against the full stems through the same resampling and equaliser (what rounding and folding cost)
        staged_db = float(under(lin_got - lin_ref, lin_ref))
        # as the game plays them: each deck interpolated to 48 kHz, summed, the low-pass, the tape curve; against the mix file played the same way
        for b, a in stem_lowpass():
            played = lfilter(b, a, played, axis=0)
        heard = np.tanh(played / final * 1.6) / 1.6 * final
        mix48 = engine_play(mix, SR, n48)
        heard_db = float(under(heard - mix48, mix48))
        heard_lu = measure(heard, 48000)[0] - measure(mix48, 48000)[0]
        hb, mb = band_levels(heard), band_levels(mix48)
        seconds_off = abs(frames / float(STEM_RATE) - len(mix) / float(SR))
        # (a band is held to the mix's level unless both are under -80 dBFS there: then it is only the 16 bits' own floor)
        level_ok = all(abs(x - y) <= 0.5 or max(x, y) < -80 for x, y in zip(hb[:2], mb[:2])) and (hb[2] - mb[2] <= 6 or hb[2] < -80)
        if staged_db > -60 or heard_db > -30 or abs(heard_lu) > 0.5 or not level_ok or seconds_off > 1.0 / STEM_RATE or ends > 0.002:
            for dst in pending:
                os.remove(dst + '.new')
            sys.exit('S47 music: %s: the staged stems fail their checks: as staged %.1f dB, as played %.1f dB and %+.2f LU against the mix, bands %s, '
                     'length off by %.6f s, ends %.4f' % (name, staged_db, heard_db, heard_lu, ['%+.1f' % (x - y) for x, y in zip(hb, mb)], seconds_off, ends))
        for dst in pending:
            os.replace(dst + '.new', dst)
        index_path = os.path.join(folder, 'stems.json')
        rows = json.load(open(index_path, encoding='utf-8')) if os.path.isfile(index_path) else {}
        rows.setdefault('pieces', {})[name] = dict(level=float(final), bpm=split['bpm'], frames=int(frames), rate=STEM_RATE, lowpass_hz=STEM_LOWPASS_HZ, stems=files,
                                                   seconds=round(frames / float(STEM_RATE), 4), bytes=int(size),
                                                   sum_before_bus_db=round(float(before), 0), game_sum_against_mix_db=round(float(after), 1),
                                                   rebuilt_mix_against_staged_db=None if rebuilt is None else round(float(rebuilt), 1),
                                                   staged_against_full_stems_db=round(staged_db, 1), played_against_mix_db=round(heard_db, 1),
                                                   played_against_mix_lu=round(float(heard_lu), 2),
                                                   played_bands_against_mix_db=dict(zip(('2_6k', '6_10k', 'over_12k'), [round(float(x - y), 1) for x, y in zip(hb, mb)])),
                                                   ends_peak=round(ends, 5))
        rows['format'] = dict(rate=STEM_RATE, bits=16, mono_when_sides_under_middle_db=-STEM_MONO_SIDE_DB, lowpass_hz=STEM_LOWPASS_HZ,
                              note='half the mixes\' rate; an equaliser baked in gives back what the game\'s interpolation and its low-pass take (build_music.py)')
        rows['made_by'] = 'Tools/music/build_music.py stems'
        tmp = index_path + '.tmp-%d' % os.getpid()
        with open(tmp, 'w', encoding='utf-8') as f:
            json.dump(rows, f, indent=1, sort_keys=True)
        os.replace(tmp, index_path)
        print('S47 music: %-22s %d stems (%s); sum before the bus %.0f dB, the game\'s sum against the mix %.1f dB (%.1f against %.1f LUFS)%s' % (
            name, len(out), ', '.join('%s %d' % (label, len(loops)) for label, _, loops in out), before, after, lufs_game, lufs_mix,
            '' if rebuilt is None else ', this build against the staged mix %.1f dB' % rebuilt), flush=True)
        print('S47 music:   staged at %d Hz, %.1f MB (%s); as staged %.1f dB from the full stems; as the game plays them %.1f dB and %+.2f LU from the mix, '
              'bands 2-6k %+.1f, 6-10k %+.1f, over 12k %+.1f dB; ends %.5f' % (
                  STEM_RATE, size / 1e6, ', '.join('%s %s %.1f' % (f['stem'], 'mono' if f['mono'] else 'stereo', f['side_under_mid_db']) for f in files),
                  staged_db, heard_db, heard_lu, hb[0] - mb[0], hb[1] - mb[1], hb[2] - mb[2], ends), flush=True)

    used = {}
    if first and not highway_only and not highway2:
        # (a) "Night Freight": the late truck radio. Neon Highway kit 5, 80 BPM, F#-E-B-D, 72 bars = 3:36.
        # intro 0-8 (pad, air) / A 8-24 (bass, arp; shaker and high pad from 16) / B 24-40 (kick; lead and snare from 32) /
        # break 40-48 (pads and the high arp) / C 48-64 (all; lead from 56) / outro 64-72
        k5 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT05_80BPM_F#-E-B-D', 'FL_NHW_KIT05_80BPM_LOOPS', 'FL_NHW_KIT05_80_')
        p = Piece(80, 72, 's47_night_freight')
        p.add(k5 + 'F#-E-B-D_LOW NOTE PAD.wav', -23, [(0, 72, 4, 7)])
        p.add(k5 + 'ATMO SFX.wav', -33, [(0, 16, 2, 2), (40, 48, 1, 1)])
        p.add(k5 + 'F#-E-B-D_BASS.wav', -21, [(8, 40, 0.1, 0.25), (48, 64, 0.1, 1)], open_from=(260, 6))
        p.add(k5 + 'F#-E-B-D_ARP.wav', -27, [(8, 72, 4, 7)], open_from=(900, 8))
        p.add(k5 + 'F#-E-B-D_HIGH PAD.wav', -28, [(16, 40, 2, 1), (48, 64, 1, 2)])
        p.add(k5 + 'SHAKER.wav', -39, [(16, 40, 1, 0.5), (48, 64, 0.5, 1)], perc=True)
        p.add(k5 + 'KICK.wav', -25, [(24, 40, 0.02, 0.1), (48, 64, 0.02, 0.5)], lp=240, perc=True)
        p.add(k5 + 'SNARE.wav', -32, [(32, 40, 0.02, 0.1), (56, 64, 0.02, 0.5)], lp=3000, perc=True)
        p.add(k5 + 'F#-E-B-D_LEAD.wav', -29, [(32, 40, 0.5, 0.5), (56, 64, 0.5, 1)], lp=4500)
        p.add(k5 + 'F#_HIGH ARP.wav', -33, [(40, 56, 1, 2)])
        p.add(k5 + 'F#-E-B-D_MID BASS.wav', -30, [(48, 64, 1, 1)])
        p.add(k5 + 'CRASH.wav', -36, [(24, 28, 0, 1), (48, 52, 0, 1)], perc=True, once=True)
        freight = master(p.bus, 's47_night_freight', split=p.named())
        used['s47_night_freight'] = p.used

        # (b) "Cold Dish": the observatory's night bed, no drums. ABYSS, 100 BPM, D# minor (D#m, D#m, B, G#m every 8 bars), 88 bars = 3:31.
        # pedal 0-8 / sub 8-16 / first pad 16-32 / second pad over it 32-48 / thin and high 48-56 / darker pair 56-72 / down 72-88
        pad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_D#_Obsidian_')
        p = Piece(100, 88, 's47_cold_dish')
        p.add(pad + '21_8bars.wav', -23, [(0, 88, 4, 8)])
        p.add(os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_D#_Void_08_4bars.wav'), -25, [(8, 48, 4, 4), (56, 80, 4, 6)], lp=140)
        p.add(pad + '01_8bars.wav', -23, [(16, 48, 4, 3), (56, 82, 3, 8)])
        p.add(pad + '18_8bars.wav', -26, [(32, 48, 4, 3)])
        p.add(pad + '19_8bars.wav', -27, [(46, 58, 2, 3), (72, 82, 3, 6)])
        p.add(pad + '02_8bars.wav', -25, [(56, 72, 3, 3)])
        master(p.bus, 's47_cold_dish', wow=0.0004, split=p.named())
        used['s47_cold_dish'] = p.used

        # (c) "Carrier Lock": tension, a pulse over a C pedal. Retrowave, 100 BPM, C minor, 72 bars = 2:53.
        # arp alone 0-8 / pulse 8-16 / heartbeat kick 16-24 / B 24-40 (bass and pad move C, C, Eb, F) / break 40-48 /
        # pulse again 48-64 / out 64-72
        rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops')
        p = Piece(100, 72, 's47_carrier_lock')
        p.add(os.path.join(rw, 'Synth Loops', 'Arps', 'FL_SKY_100_Synth_Arp_Analog_Cm.wav'), -26, [(0, 72, 3, 6)], open_from=(500, 8), close_to=(600, 6))
        p.add(os.path.join(rw, 'Synth Loops', 'Pads', 'FL_SKY_100_Synth_Pad_Velvet_Cmin.wav'), -25, [(0, 24, 4, 1), (40, 48, 0.5, 1), (64, 72, 1, 6)])
        p.add(os.path.join(rw, 'Bass Loops', 'FL_SKY_100_Bass_Synth_Pulse_Cm_Bas.wav'), -21, [(8, 24, 0.5, 0.1), (48, 64, 0.5, 1)], open_from=(220, 4))
        p.add(os.path.join(rw, 'Drum Loops', 'Kicks', 'FL_SKY_100_Drum_Kick_Feedback.wav'), -26, [(16, 40, 0.02, 0.1), (48, 64, 0.02, 1)], lp=160, perc=True)
        p.add(os.path.join(rw, 'Synth Loops', 'Arps', 'FL_SKY_100_Synth_Arp_Electric_Cm.wav'), -31, [(16, 24, 2, 0.5), (56, 64, 2, 1)], lp=5000)
        p.add(os.path.join(rw, 'Synth Loops', 'Leads', 'FL_SKY_100_Synth_Lead_Flashes_Cmin.wav'), -30, [(16, 24, 0.5, 0.5), (56, 64, 0.5, 1)], lp=5000)
        p.add(os.path.join(rw, 'Bass Loops', 'FL_SKY_100_Bass_Synth_Deep_Cm.wav'), -21, [(24, 40, 0.1, 0.25)])
        p.add(os.path.join(rw, 'Synth Loops', 'Pads', 'FL_SKY_100_Synth_Pad_Starlit_Cmin.wav'), -25, [(24, 40, 1, 1)])
        p.add(os.path.join(rw, 'Drum Loops', 'Hats', 'FL_SKY_100_Drum_Hat_Textured.wav'), -40, [(24, 40, 1, 1)], perc=True)
        p.add(os.path.join(rw, 'Synth Loops', 'Leads', 'FL_SKY_100_Synth_Lead_Slowdive_Cmin.wav'), -29, [(40, 48, 0.5, 1)], lp=5000)
        master(p.bus, 's47_carrier_lock', split=p.named())
        used['s47_carrier_lock'] = p.used

        # (d) "County Road": the drive. Neon Highway kit 4, 124 BPM, A-C-D, 96 bars = 3:06.
        # pad 0-4 / arp 4-16 / bass 16-24 / kick and hat 24-40 (mid bass, pluck from 32) / lead and snare 40-56 /
        # break 56-64 / all 64-88 (lead and snare from 72) / out 88-96
        k4 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT04_124BPM_A-C-D', 'FL_NHW_KIT04_124BPM_LOOPS', 'FL_NHW_KIT04_124_')
        p = Piece(124, 96, 's47_county_road')
        p.add(k4 + 'A-C-D_PAD.wav', -21, [(0, 96, 2, 7)])
        p.add(k4 + 'ATMO SFX.wav', -30, [(0, 16, 1, 2), (56, 64, 1, 1)])
        p.add(k4 + 'A_ARP.wav', -26, [(4, 96, 4, 7)], open_from=(800, 8))
        p.add(k4 + 'A-C-D_BASS.wav', -20, [(16, 56, 0.1, 0.25), (64, 88, 0.1, 1)], open_from=(260, 6))
        p.add(k4 + 'KICK.wav', -23, [(24, 56, 0.02, 0.1), (64, 88, 0.02, 0.5)], lp=320, perc=True)
        p.add(k4 + 'CLSHAT.wav', -37, [(24, 56, 1, 0.25), (64, 88, 0.5, 1)], perc=True)
        p.add(k4 + 'A-C-D_MID BASS.wav', -27, [(32, 56, 1, 0.25), (64, 88, 1, 1)])
        p.add(k4 + 'A_HIGH PLUCK.wav', -31, [(32, 40, 0.5, 0.5), (56, 64, 0.5, 0.5), (80, 88, 0.5, 1)])
        p.add(k4 + 'SNARE.wav', -30, [(40, 56, 0.02, 0.1), (72, 88, 0.02, 0.5)], lp=3200, perc=True)
        p.add(k4 + 'A-C-D_LEAD.wav', -28, [(40, 56, 0.5, 0.5), (72, 88, 0.5, 1)], lp=4500)
        p.add(k4 + 'CRASH.wav', -36, [(24, 28, 0, 1), (64, 68, 0, 1)], perc=True, once=True)
        p.add(k4 + 'FLYBY.wav', -33, [(56, 64, 0, 1)], once=True)
        master(p.bus, 's47_county_road', split=p.named())
        used['s47_county_road'] = p.used

        # the radio's copy of (a): the far station's late record
        if not stems:
            stage(freight, os.path.join(media, 'radio', 's47_night_freight.wav'), RADIO_LUFS, AM, 1.0, 22050, 1)
        if previews and not stems:
            preview(os.path.join(media, 'radio', 's47_night_freight.wav'), os.path.join(previews, 'radio_am_s47_night_freight_30s.mp3'), 80, 30)

    # ---------------------------------------------------------------- the quiet ones
    # Tom, 13 November 2026: "Prøv å mikse sammen de andre musikk-loopene med 1980s-loopene, noe ambient, skummelt men rolig."
    # Five beds. Each is a sustained ground from the bundle's dark kits (ABYSS, and the tonal beds of "Ambience SciFi") with one
    # or two of the 1984 bundle's analog synth loops (Retrowave, Neon Highway, Darkwave) far inside it: low-passed, a little
    # of the shared room on them, never a drum kit and never a lead. Two to four things sound at a time; they come and go over
    # 10 to 30 seconds; every piece starts from nothing and ends in nothing. The other music kits in the bundle ("Modern Music
    # Kits": trap, phonk, breakcore, indie, lofi, pop) are the wrong decade and the wrong weather, and are not used.
    # The loops were chosen by measurement (Tools/music/measure_music.py and the catalogue's features): the pitch classes of
    # every bar, how still a loop is, its centroid and how much of it is pulse. A loop in another key is brought over by tape
    # speed, one or two semitones at most (semi=): pitch and tempo together, as on a deck, so nothing is stretched. A loop with a
    # pulse keeps its exact length (lock=); a sustained one wraps over a crossfade of its own tail (xf=).
    # Nobody has listened to these either: they are checked by measurement, and the previews are for Tom's ear.
    def seam(x, xf):
        """One period of a sustained loop whose end runs into its beginning over xf seconds."""
        n = min(int(xf * SR), len(x) // 3)
        if n < 64:
            return x
        size = len(x) - n
        head, tail = x[:n], x[size:]
        alike = float((head * tail).sum() / (np.sqrt((head ** 2).sum() * (tail ** 2).sum()) + 1e-12))
        up = ramp(n) if alike > 0.5 else np.sqrt(ramp(n))  # the same sound: amplitudes add up; another: powers do
        down = up[::-1]
        per = x[:size].copy()
        per[:n] = head * up[:, None] + tail * down[:, None]
        return per

    def room(send, secs=4.5):
        """The one room all five share: a 4.5 s tail of filtered noise (the same every build), dark, and different in each ear."""
        n = int(secs * SR)
        t = np.arange(n) / SR
        ir = np.random.default_rng(47).standard_normal((n, 2)) * np.exp(-6.9 * t / (secs * 0.8))[:, None]
        ir = sosfilt(sos('lowpass', 3000), sosfilt(sos('highpass', 220), ir, axis=0), axis=0)
        ir[:int(0.03 * SR)] *= ramp(int(0.03 * SR))[:, None]
        ir /= np.sqrt((ir ** 2).sum(axis=0))
        return np.stack([fftconvolve(send, ir[:, c])[:len(send)] for c in (0, 1)], axis=1)

    class Bed:
        def __init__(self, secs, name):
            self.n = int(round(secs * SR))
            self.bus = np.zeros((self.n, 2))
            self.send = np.zeros(self.n)
            self.used = []
            self.stems = []
            self.name = name
            self.parts, self.where = split_of(name, self.n)
            self.sends = [np.zeros(self.n) for _ in self.parts]

        def named(self, wet=0.5):
            # each stem with its own share of the room, and the piece's own edges (all linear: they sum to mix())
            if not stems:
                return None
            if sorted(self.where) != list(range(len(self.used))):
                sys.exit('S47 music: %s: STEMS does not name every layer once' % self.name)
            edge = int(1.0 * SR)
            rows = []
            for k, x in enumerate(self.parts):
                x = x + wet * room(self.sends[k])
                x[:edge] *= ramp(edge)[:, None]
                x[-edge:] *= ramp(edge, False)[:, None]
                rows.append((STEMS[self.name][k][0], x, [self.used[i] for i in STEMS[self.name][k][1]]))
            return dict(bpm=0, parts=rows)

        def add(self, path, level, spans, semi=0, lock=False, xf=2.0, hp=None, lp=None, move=None, far=0.0, width=1.0, sway=None):
            """level: dB of its loudest half, after its filters at their most open. spans: (from s, to s, fade-in s, fade-out s).
            lp: Hz, or (dark Hz, open Hz) with move: [(s, 0..1), ...], how open it is when. far: 0..1, how much of it is only
            the room. sway: (dB, period s, phase 0..1), a slow breath in its level."""
            x = load(path, semi)
            name = os.path.relpath(path, bundle) + (' (%+g semitones)' % semi if semi else '')
            layer = len(self.used)
            self.used.append(name)
            # safe in mono: no layer is wider than a correlation of 0.3 between its two channels (two of the beds come wider than 0)
            mid, side = x.mean(axis=1), (x[:, 0] - x[:, 1]) / 2
            width *= min(1.0, np.sqrt(0.54 * (mid ** 2).mean() / ((side ** 2).mean() + 1e-20)))
            if width != 1.0:
                x = np.stack([mid + side * width, mid - side * width], axis=1)
            if lock:
                edge = int(0.002 * SR)
                x[-edge:] *= ramp(edge, False)[:, None]
                x[:edge] *= ramp(edge)[:, None]
            else:
                x = seam(x, xf)
            # no click where it wraps: the join's sharpest corner against the loop's own sharpest thousandth
            m = np.concatenate([x[-64:], x[:64]]).mean(axis=1)
            corner = np.abs(np.diff(m, 2))[56:70].max() / (np.percentile(np.abs(np.diff(x.mean(axis=1), 2)), 99.9) + 1e-9)
            if corner > 3:
                sys.exit('S47 music: %s would click where it wraps (%.1f)' % (name, corner))
            dark, bright = (lp if isinstance(lp, tuple) else (None, lp))

            def shaped(seg, cut):
                if hp:
                    seg = sosfilt(sos('highpass', hp), seg, axis=0)
                return sosfilt(sos('lowpass', cut), seg, axis=0) if cut else seg

            twice = shaped(np.concatenate([x, x]), bright)
            gain = 10 ** ((level - loud_rms(twice[len(x):])) / 20)
            stem = np.zeros(self.n)
            for t0, t1, fin, fout in spans:
                s, e = int(t0 * SR), min(self.n, int(t1 * SR))
                seg = x[(np.arange(s, e) if lock else np.arange(e - s)) % len(x)]
                if dark:
                    a = np.interp(np.arange(s, e) / SR, [m[0] for m in move], [m[1] for m in move])[:, None]
                    seg = shaped(seg, dark) * (1 - a) + shaped(seg, bright) * a
                else:
                    seg = shaped(seg, bright)
                seg = seg * gain
                if sway:
                    seg *= (10 ** (sway[0] * np.sin(2 * np.pi * (np.arange(s, e) / SR / sway[1] + sway[2])) / 20))[:, None]
                n = min(len(seg), int(fin * SR))
                seg[:n] *= ramp(n)[:, None]
                n = min(len(seg), int(fout * SR))
                seg[-n:] *= ramp(n, False)[:, None]
                self.bus[s:e] += seg * (1 - 0.6 * far)
                self.send[s:e] += seg.mean(axis=1) * far
                if self.parts:
                    self.parts[self.where[layer]][s:e] += seg * (1 - 0.6 * far)
                    self.sends[self.where[layer]][s:e] += seg.mean(axis=1) * far
                stem[s:e] += (seg ** 2).mean(axis=1)
            self.stems.append((name, stem))

        def mix(self, wet=0.5):
            x = self.bus + wet * room(self.send)
            edge = int(1.0 * SR)
            x[:edge] *= ramp(edge)[:, None]
            x[-edge:] *= ramp(edge, False)[:, None]
            return x

        def table(self, name, step=30.0):
            # which layer carries how much of each half minute (dB under the sum of the layers): written, since nobody hears it
            w = int(step * SR)
            total = sum(s for _, s in self.stems)
            print('S47 music: %s, layers in dB under their sum, per %d s' % (name, step))
            for label, s in self.stems:
                row = []
                for i in range(0, self.n, w):
                    part, whole = s[i:i + w].mean(), total[i:i + w].mean()
                    row.append('  . ' if part < whole * 1e-4 else '%4.0f' % (10 * np.log10(part / (whole + 1e-20) + 1e-20)))
                print('S47 music:   %-58s%s' % (os.path.basename(label)[:58], ''.join(row)))

    def quiet_piece(name, bed, wow=0.0010):
        bed.table(name)
        used[name] = bed.used
        # (the same bus as the four above, so the nine are one score; a true peak of -7 dBTP at the most, like the calm ones there)
        return master(bed.mix(), name, wow=wow, ceiling=-7.0, split=bed.named())

    def night_highway(bed, wow, clips, ceiling=-7.0):
        """A bed with NASA radio over it (unreal/ArtSource/Audio/AstronautNight, public domain), one clip at a time: (second,
        clip, dB of its RMS under the music's RMS over the same window). Returns the staged file and, per clip, the voice's
        loudness against the music's in its window (ebur128, before the bus)."""
        bed.table(bed.name)
        used[bed.name] = bed.used
        mix = bed.mix()
        radio_dir = os.path.join(os.path.dirname(PROJECT), 'ArtSource', 'Audio', 'AstronautNight')
        heard = []
        for seconds, clip, relative_db in clips:
            path = os.path.join(radio_dir, clip + '.wav')
            if not os.path.isfile(path):
                print('S47 music: optional astronaut clip missing: %s' % clip)
                continue
            voice = load(path)
            start = round(seconds * SR)
            target = mix[start:start + len(voice)]
            voice = voice[:len(target)]
            level = np.sqrt((target ** 2).mean() / ((voice ** 2).mean() + 1e-12))
            placed = voice * (level * 10 ** (relative_db / 20))
            if highway2:
                heard.append((seconds, clip, len(voice) / SR, measure(placed)[0] - measure(target.copy())[0]))
            target += placed
        dst = master(mix, bed.name, wow=wow, ceiling=ceiling)
        for seconds, clip, secs, lu in heard:
            print('S47 music:   radio %-22s at %5.1f s (%.1f s): %.1f LU under the music in its window' % (clip, seconds, secs, -lu))
        return dst, heard

    if quiet and not highway_only and not highway2:
        sci = os.path.join(scifi, 'FL_GFX_Ambience_SciFi_')
        opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
        orhy = os.path.join(abyss, 'Rhythmic Loops', 'FL_ABB_Rhythm_100_')
        obas = os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_')
        rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops', 'Synth Loops')
        rpad = os.path.join(rw, 'Pads', 'FL_SKY_100_Synth_Pad_')
        rarp = os.path.join(rw, 'Arps', 'FL_SKY_100_Synth_Arp_')
        nhw2 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT02_90BPM_D-G-Bb-D#', 'FL_NHW_KIT02_90BPM_LOOPS', 'FL_NHW_KIT02_90_')
        dwpad = os.path.join(retro, 'Function Loops - Darkwave - Postpunk', 'FL_DW_Loops', 'FL_DW_Synth_Loops', 'FL_DW_150_Synth_Pad_')
        PAD = 0.08  # a pad with chords in it: a seam short enough to keep its bars, long enough not to tick

        # (e) "Third Shift": inside SARO at night. C, unresolved: a chord of fourths (G C F Bb D) that never lands. 100 BPM, 4:29.
        # the bed alone 0-19 / ABYSS' C minor pad 19-125 and 197-254 / the Retrowave fifth, pulsing like a machine two rooms
        # away, 48-134 and 202-257 / the Retrowave pad's four chords 110-192 / a low C with a B against it, far off, 154-202
        b = Bed(268.8, 's47_third_shift')
        b.add(sci + 'Retro_Smoothness_Cm.wav', -24, [(0, 268.8, 14, 20)], lp=(700, 4000), move=[(0, .15), (60, .6), (130, .9), (200, .5), (268, .1)], sway=(1.5, 47, 0))
        b.add(opad + 'Gm_Obsidian_41_8bars.wav', -25, [(19.2, 124.8, 14, 16), (196.8, 254.4, 16, 20)], xf=PAD, lp=3000)
        b.add(rarp + 'Electric_Cm.wav', -27, [(48, 134.4, 16, 16), (201.6, 256.8, 14, 18)], lock=True, lp=(500, 1500),
              move=[(48, .1), (90, .9), (134, .2), (201, .1), (230, .6), (257, .1)], far=.5)
        b.add(rpad + 'Starlit_Cmin.wav', -25, [(110.4, 192, 16, 18)], xf=PAD, lp=2600, far=.3)
        b.add(rarp + 'Midnight_Cm.wav', -30, [(153.6, 201.6, 12, 14)], lock=True, lp=900, far=.7)
        quiet_piece('s47_third_shift', b)

        # (f) "Dry Lake": out on the land at night. D, open: D G A and no third. Free time, 5:00.
        # the bed 0-300 / ABYSS' drone, a semitone down, 10-150 / the Neon Highway arpeggio (90 BPM) as lights far out, 40-112
        # and 228-284 / the pedal 100-190 / the Retrowave arpeggio opening and closing 136-214, alone with the bed near 195 /
        # the fifth and a slow sub 200-282
        b = Bed(300, 's47_dry_lake')
        b.add(sci + 'Gloomy_Silence_Dm.wav', -24, [(0, 300, 14, 20)], lp=(600, 3500), move=[(0, .2), (80, .7), (160, .4), (230, .9), (300, .1)], sway=(1.5, 53, .25))
        b.add(orhy + 'D#_Neural_04_8bars.wav', -27, [(10, 150, 16, 20)], semi=-1, sway=(2, 37, 0))
        b.add(nhw2 + 'D_ARP.wav', -27, [(40, 112, 18, 18), (228, 284, 16, 20)], lock=True, lp=1600, far=.7)
        b.add(opad + 'D#_Obsidian_21_8bars.wav', -26, [(100, 190, 18, 20)], semi=-1)
        b.add(rarp + 'Velvet_Dm.wav', -27, [(136, 214, 18, 18)], lock=True, lp=(500, 1400), move=[(136, .1), (175, 1), (214, .1)], far=.5)
        b.add(orhy + 'D#_Neural_07_8bars.wav', -27, [(200, 282, 18, 22)], semi=-1)
        b.add(obas + 'D#_Void_08_4bars.wav', -29, [(196, 272, 14, 20)], semi=-1, xf=PAD, lp=120)
        quiet_piece('s47_dry_lake', b)

        # (g) "Vacancy": the motel room. A minor over C, the warmest of the five: a major seventh that stays. 100 BPM, 4:10.
        # the bed 0-250 / the Retrowave pad (Am, C, F, F) 14-110 and 197-240 / ABYSS' still chord, a semitone up, 72-156 /
        # three long notes going down (C, A, F), far, 126-204 / the dark Retrowave chords 149-228
        b = Bed(249.6, 's47_vacancy')
        b.add(sci + 'Broken_Core_Am.wav', -24, [(0, 249.6, 12, 18)], lp=(800, 3500), move=[(0, .3), (70, .8), (150, .5), (210, .8), (249, .2)], sway=(1.2, 41, 0))
        b.add(rpad + 'Midnight_Amin.wav', -25, [(14.4, 110.4, 16, 18), (196.8, 240, 14, 18)], xf=PAD, lp=(900, 2600),
              move=[(14, .2), (60, 1), (110, .3), (196, .2), (220, .7), (240, .2)])
        b.add(opad + 'G#m_Obsidian_36_8bars.wav', -27, [(72, 156, 16, 18)], semi=1)
        b.add(opad + 'G#m_Obsidian_37_8bars.wav', -29, [(126, 204, 16, 18)], semi=1, xf=PAD, lp=2200, far=.6)
        b.add(os.path.join(rw, 'Chords', 'FL_SKY_100_Synth_Chord_Smooth_Amin.wav'), -26, [(148.8, 228, 16, 18)], xf=PAD, lp=1800)
        quiet_piece('s47_vacancy', b)

        # (h) "Grey Hour": before dawn. E minor; the low end leaves and the top opens, and nothing resolves (the bed itself brushes a
        # G sharp every half minute and lets it go). Free time, 4:24.
        # the bed 0-264, opening / a sub 0-105 / the pedal, a semitone up, 18-135 / the Darkwave pad opening 62-196 /
        # ABYSS' thin pad (Em, C, Am) 122-240 / the Retrowave arpeggio, far, 166-244 / a high shimmer, two semitones down, 204-254
        b = Bed(264, 's47_grey_hour')
        b.add(sci + 'Soft_Space_Em.wav', -24, [(0, 264, 12, 20)], lp=(700, 4500), move=[(0, .1), (100, .5), (200, 1), (264, .4)], sway=(1.2, 49, .5))
        b.add(obas + 'D#_Void_08_4bars.wav', -28, [(0, 105, 10, 30)], semi=1, xf=PAD, lp=130)
        b.add(opad + 'D#_Obsidian_21_8bars.wav', -26, [(18, 135, 16, 26)], semi=1)
        b.add(dwpad + 'Feedback_Em.wav', -26, [(62, 196, 20, 22)], xf=PAD, lp=(800, 3600), move=[(62, .05), (130, .6), (175, 1), (196, .5)], far=.3)
        b.add(opad + 'D#_Obsidian_19_8bars.wav', -26, [(122, 240, 18, 22)], semi=1, xf=PAD)
        b.add(rarp + 'Sunrise_Em.wav', -30, [(166, 244, 18, 20)], lock=True, lp=2400, far=.7)
        b.add(orhy + 'F#_Neural_21_4bars.wav', -35, [(204, 254, 16, 18)], semi=-2, lp=5000, far=.4)
        quiet_piece('s47_grey_hour', b)

        # (i) "Standing Wave": nearly still, for the archive and wherever the game waits. D#, one note and its fifth. Free time, 3:42.
        # the bed 0-222 / ABYSS' drone 6-214 and its pedal 30-196, each breathing at its own rate / a sub 20-204 /
        # the Retrowave pulse, a semitone up and nearly closed, 52-176 / a high drone, far, 88-204
        b = Bed(222, 's47_standing_wave')
        b.add(sci + 'Ellegant_Space_D#m.wav', -24, [(0, 222, 14, 20)], lp=(700, 3200), move=[(0, .3), (110, .7), (222, .3)], sway=(1.2, 61, 0))
        b.add(orhy + 'D#_Neural_04_8bars.wav', -26, [(6, 214, 16, 20)], sway=(2, 43, .5))
        b.add(opad + 'D#_Obsidian_21_8bars.wav', -27, [(30, 196, 18, 22)], sway=(2, 59, .2))
        b.add(obas + 'D#_Void_08_4bars.wav', -30, [(20, 204, 14, 20)], xf=PAD, lp=120)
        b.add(rarp + 'Pulse_Dm.wav', -29, [(52, 176, 20, 22)], semi=1, lock=True, lp=(450, 1000), move=[(52, .1), (114, .9), (176, .1)], far=.6)
        b.add(orhy + 'D#_Neural_06_8bars.wav', -33, [(88, 204, 20, 22)], lp=3500, far=.4)
        quiet_piece('s47_standing_wave', b, wow=0.0006)

    heard_copies = []
    if not stems and not highway2 and (first or highway_only):
        k5 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT05_80BPM_F#-E-B-D', 'FL_NHW_KIT05_80BPM_LOOPS', 'FL_NHW_KIT05_80_')
        p = Piece(80, 28, 's47_sor_mot_caliche')
        p.add(k5 + 'F#-E-B-D_LOW NOTE PAD.wav', -24, [(0, 28, 4, 4)], lp=5500)
        p.add(k5 + 'F#-E-B-D_ARP.wav', -28, [(0, 28, 4, 4)], open_from=(590, 9), lp=6000)
        p.add(k5 + 'F#-E-B-D_BASS.wav', -23, [(4, 16, 3, 2), (18, 26, 2, 3)], open_from=(200, 6))
        p.add(k5 + 'F#-E-B-D_HIGH PAD.wav', -27, [(8, 28, 3, 5)], lp=2800)
        p.add(k5 + 'KICK.wav', -33, [(10, 16, 2, 1), (18, 24, 1, 2)], lp=175, perc=True)
        p.add(k5 + 'F#_HIGH ARP.wav', -32, [(15, 25, 3, 4)], lp=3100)
        heard_copies.append((master(p.bus, 's47_sor_mot_caliche'), .35))


    if not stems and not highway2 and (quiet or highway_only):
        sci = os.path.join(scifi, 'FL_GFX_Ambience_SciFi_')
        opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
        orhy = os.path.join(abyss, 'Rhythmic Loops', 'FL_ABB_Rhythm_100_')
        rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops', 'Synth Loops')
        rpad = os.path.join(rw, 'Pads', 'FL_SKY_100_Synth_Pad_')
        rarp = os.path.join(rw, 'Arps', 'FL_SKY_100_Synth_Arp_')
        nhw2 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT02_90BPM_D-G-Bb-D#', 'FL_NHW_KIT02_90BPM_LOOPS', 'FL_NHW_KIT02_90_')
        PAD = 0.08  # a pad with chords in it: a seam short enough to keep its bars, long enough not to tick

        k5 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT05_80BPM_F#-E-B-D', 'FL_NHW_KIT05_80BPM_LOOPS', 'FL_NHW_KIT05_80_')
        b = Bed(84, 's47_sor_for_bylysene')
        b.add(k5 + 'F#-E-B-D_LOW NOTE PAD.wav', -23, [(0, 84, 6, 12)], lock=True, lp=1800)
        b.add(k5 + 'F#-E-B-D_ARP.wav', -27, [(0, 38, 8, 9), (49, 84, 9, 12)], lock=True, lp=1450, far=.30)
        b.add(orhy + 'F#_Neural_21_4bars.wav', -29, [(0, 84, 8, 14)], lp=680, far=.45, sway=(1.3, 40, .18))
        b.add(rpad + 'Distant_Amin.wav', -30, [(24, 62, 12, 12)], semi=-3, xf=PAD, lp=1280, far=.56)
        b.add(k5 + 'F#-E-B-D_BASS.wav', -28, [(12, 36, 8, 7), (52, 78, 8, 9)], lock=True, lp=310)
        heard_copies.append((night_highway(b, .00045, [(19, "mercury6-zero-g", -18), (48, "apollo12-cardiac-sim", -16)])[0], .25))

        b = Bed(85.333, 's47_etter_siste_avkjoring')
        b.add(sci + 'Gloomy_Silence_Dm.wav', -25, [(0, 85.333, 8, 14)], lp=2050, sway=(1.1, 52, .12))
        b.add(opad + 'D#_Obsidian_21_8bars.wav', -24, [(0, 85.333, 9, 14)], semi=-1, lp=1650, far=.32)
        b.add(nhw2 + 'D_ARP.wav', -26, [(9, 49, 10, 10), (50, 82, 10, 13)], lock=True, lp=1350, far=.45)
        b.add(rarp + 'Velvet_Dm.wav', -31, [(33, 77, 15, 14)], lock=True, lp=1150, far=.65)
        b.add(orhy + 'D#_Neural_04_8bars.wav', -29, [(15, 76, 17, 15)], semi=-1, lp=820, sway=(1.8, 32, .2))
        heard_copies.append((night_highway(b, .00064, [(25, "apollo12-all-weather", -16), (59, "mercury7-fireflies", -16)])[0], .25))
        if highway_only and listen:
            # MUSIC-DEHISS: the three are 84 to 85 s, so their listening copies are the whole pieces, made as highway2's are
            for staged, wide_amount in heard_copies:
                listening_copy(staged, os.path.join(listen, os.path.basename(staged)[:-4] + '.mp3'), 0.0, duration(staged), wide_amount, np)

    if highway2 and not stems:
        highway_round_three(Bed, night_highway, used, retro, abyss, scifi, listen, np)
    if sneak and not stems:
        sneak_pieces(Bed, night_highway, used, bundle, abyss, scifi, listen, np)

    if retro_round and not stems:
        retro_round_four(Bed, night_highway, retro, abyss, listen, media, np)

    if invasion and not stems:
        invasion_pieces(Bed, night_highway, bundle, retro, abyss, scifi, listen, np, dict(load=load, sos=sos, ramp=ramp, loud_rms=loud_rms, sosfilt=sosfilt))

    if ambient2 and not stems:
        ambient2_pieces(Bed, night_highway, bundle, retro, abyss, scifi, listen, np, dict(load=load, sos=sos, ramp=ramp, loud_rms=loud_rms, sosfilt=sosfilt, measure=measure))

    for name, loops in used.items():
        print('S47 music: %s: %s' % (name, '; '.join(os.path.basename(v) for v in loops)))


def highway_round_three(Bed, night_highway, used, retro, abyss, scifi, listen, np):
    """MUSIC-HIGHWAY round three (15 November 2026), after Tom liked "Sør mot Caliche". Three pieces for listening first: they
    are staged like the others but are in no pool of S47Score until Tom has heard them. The same Bed, room and bus as the quiet
    ones; every piece is five loops or more, and no bought loop is ever alone. Keys and lengths were chosen by measurement (the
    pitch classes of every loop, as measure_music.py reads them); nobody has listened to them yet."""
    sci = os.path.join(scifi, 'FL_GFX_Ambience_SciFi_')
    opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
    obas = os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_')
    rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops')
    rpad = os.path.join(rw, 'Synth Loops', 'Pads', 'FL_SKY_100_Synth_Pad_')
    rarp = os.path.join(rw, 'Synth Loops', 'Arps', 'FL_SKY_100_Synth_Arp_')
    nhw2 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT02_90BPM_D-G-Bb-D#', 'FL_NHW_KIT02_90BPM_LOOPS', 'FL_NHW_KIT02_90_')
    k5 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT05_80BPM_F#-E-B-D', 'FL_NHW_KIT05_80BPM_LOOPS', 'FL_NHW_KIT05_80_')
    PAD = 0.08
    # Neon Highway kit 2 two semitones down by tape speed: 90 BPM becomes 80.2, D-G-Bb-D# becomes C-F-Ab-Db, and every loop of the
    # kit stays the same length as the others (23.95 s, eight bars), so the locked ones keep in step
    bar = 240.0 / 90 * 2 ** (2 / 12.0)
    B = lambda *bars: tuple(round(v * bar, 3) for v in bars)
    made = []

    # (j) "Vest mot mesaen": the drive at dusk, a cousin of "Sør mot Caliche". F minor and A flat over a C pedal, 80 BPM,
    # 56 bars = 2:48. Brighter than Caliche: the kit's DX7 electric piano and its bell take the place of the dark arpeggio's top.
    # the bed and the pedal 0-56 / the first Retrowave pad 2-30 / arpeggio 4-26 and 34-52, opening / bass 8-28 and 34-50 /
    # electric piano 12-28 and 36-50 / a soft kick 16-28 and 38-48 / bell 20-28 and 40-48 / a break of pads alone 28-34 /
    # the second pad 26-54
    b = Bed(56 * bar, 's47_vest_mot_mesaen')
    b.add(sci + 'Lone_Star_Fm.wav', -25, [B(0, 56, 2, 5)], lp=(800, 2600), move=[(0, .2), (80, .9), (168, .5)], sway=(1.0, 43, .1))
    b.add(opad + 'Gm_Obsidian_41_8bars.wav', -28, [B(0, 56, 3, 5)], lp=1500, far=.3)
    b.add(rpad + 'Soft_Cmin.wav', -26, [B(2, 30, 4, 3)], xf=PAD, lp=2600, far=.3)
    b.add(nhw2 + 'D_ARP.wav', -27, [B(4, 26, 3, 2), B(34, 52, 2, 4)], semi=-2, lock=True, lp=(700, 2800),
          move=[(0, 0), (B(16)[0], .8), (B(26)[0], .6), (B(34)[0], .5), (B(44)[0], 1), (B(52)[0], .4)], far=.2)
    b.add(nhw2 + 'D-G-Bb-D#_BASS.wav', -26, [B(8, 28, 2, 1), B(34, 50, 1, 3)], semi=-2, lock=True, lp=330)
    b.add(nhw2 + 'D-G-Bb_DX7 E PIANO.wav', -29, [B(12, 28, 3, 1), B(36, 50, 2, 3)], semi=-2, lock=True, lp=3800, far=.25)
    b.add(nhw2 + 'KICK.wav', -32, [B(16, 28, 1, .5), B(38, 48, .5, 2)], semi=-2, lock=True, lp=180)
    b.add(nhw2 + 'D_BELL.wav', -32, [B(20, 28, 2, 1), B(40, 48, 2, 3)], semi=-2, lock=True, lp=4800, far=.5)
    b.add(rpad + 'Starlit_Cmin.wav', -27, [B(26, 54, 3, 4)], xf=PAD, lp=3000, far=.35)
    made.append((night_highway(b, .0005, [], ceiling=-1.0)[0], 40.0, 85.0, .35, 'drive'))

    # (k) "Langt ute på sletta": out on the field at night, with the radio. G minor, the kit's arpeggio (80.2 BPM) far off over
    # ABYSS, 3:00. The ground 0-180 / the ABYSS drone 6-176 / a sub 20-160 / the arpeggio 18-44, 92-120 and 146-172, away for
    # each voice / the Retrowave pad deep in the room 60-150 / a darker ABYSS chord with an F sharp in it 104-172.
    # Radio: Apollo 12 at 0:52, Mercury 6 at 2:08, each where the arpeggio has gone, and some 17 LU under the music in its window
    # (ebur128: the narrow voice reads 3 to 4 LU louder than its RMS, so the RMS figures here are lower than in the two above).
    b = Bed(180, 's47_langt_ute_pa_sletta')
    b.add(sci + 'Unknown_Fog_Gm.wav', -25, [(0, 180, 12, 18)], lp=(500, 1900), move=[(0, .2), (70, .6), (130, .3), (180, .1)], sway=(1.3, 47, 0))
    b.add(opad + 'Gm_Obsidian_42_8bars.wav', -25, [(6, 176, 14, 18)], lp=1600, far=.3, sway=(1.5, 59, .3))
    b.add(obas + 'Gm_Void_24_2bars.wav', -30, [(20, 160, 14, 20)], xf=PAD, lp=110)
    b.add(nhw2 + 'D_ARP.wav', -29, [(18, 44, 10, 6), (92, 120, 10, 6), (146, 172, 10, 8)], semi=-2, lock=True, lp=1250, far=.55)
    b.add(rpad + 'Midnight_Amin.wav', -31, [(60, 150, 18, 20)], semi=-2, xf=PAD, lp=1100, far=.7)
    b.add(opad + 'Gm_Obsidian_43_8bars.wav', -30, [(104, 172, 16, 16)], lp=1200, far=.4)
    made.append((night_highway(b, .0006, [(52, 'apollo12-all-weather', -19.5), (128, 'mercury6-zero-g', -20.5)])[0], 46.0, 90.0, .25, 'night'))  # (to 2:16: the second voice ends before the copy's fade)

    # (l) "Siste mil før gården": the approach, no radio and no drums. C minor, 100 BPM (Retrowave and ABYSS share it, so all
    # the pulses are locked), 2:40. The pulse is low and closed and opens and thickens; the rubs come late (G against A flat,
    # C against B) and nothing resolves: at the end the pulse closes again over the drone.
    # the ground 0-160 / Neon Highway's air far off 0-44 / the C pedal 8-156 / the bass pulse 14-152, opening / the Retrowave
    # pulse arpeggio 46-150, opening / ABYSS' G against A flat 84-150 / a C against its B, far, 108-148 / a second bass line,
    # with its own B, under the last of the climb 112-150
    b = Bed(160, 's47_siste_mil_for_garden')
    b.add(sci + 'Space_Nebula_Cm.wav', -25, [(0, 160, 10, 14)], lp=(500, 2600), move=[(0, .1), (60, .4), (130, .9), (160, .3)])
    b.add(k5 + 'ATMO SFX.wav', -33, [(0, 44, 6, 14)], lock=True, lp=2400, far=.6)
    b.add(opad + 'Gm_Obsidian_41_8bars.wav', -26, [(8, 156, 12, 14)], lp=1700, far=.25)
    b.add(os.path.join(rw, 'Bass Loops', 'FL_SKY_100_Bass_Synth_Pulse_Cm_Bas.wav'), -27, [(14, 152, 18, 10)], lock=True, lp=(140, 700),
          move=[(14, 0), (60, .25), (110, .7), (138, 1), (152, .3)])
    b.add(rarp + 'Analog_Cm.wav', -30, [(46, 150, 20, 12)], lock=True, lp=(350, 2200), move=[(46, 0), (100, .4), (136, 1), (150, .2)], far=.45)
    b.add(obas + 'Gm_Void_26_2bars.wav', -30, [(84, 150, 16, 10)], lock=True, lp=500, far=.2)
    b.add(rarp + 'Midnight_Cm.wav', -32, [(108, 148, 14, 10)], lock=True, lp=1600, far=.65)
    b.add(os.path.join(rw, 'Bass Loops', 'FL_SKY_100_Bass_Synth_Wired_Cm.wav'), -28, [(112, 150, 20, 8)], lock=True, lp=600)
    made.append((night_highway(b, .0007, [])[0], 70.0, 85.0, .15, 'approach'))
    if listen:
        for staged, start, secs, wide_amount, _ in made:
            listening_copy(staged, os.path.join(listen, os.path.basename(staged)[:-4] + '.mp3'), start, secs, wide_amount, np)


def sneak_pieces(Bed, night_highway, used, bundle, abyss, scifi, listen, np):
    """MUSIC-SNEAK (15 November 2026). Two beds for when the player crouches where something may be, both on a D sharp (E flat
    minor) and in free time: no drums, no arpeggio, no radio, no loop with a beat in it, nothing that comes in faster than a
    dozen seconds. They lie under footsteps, breath and the sounds one listens for, so every layer is low-passed to keep 1-4 kHz
    thin, and nothing hisses: every layer is closed far under 4 kHz, so 4-12 kHz lies 35 dB or more under the whole (Tom on the
    highway pieces: «brusing»). Checked here: that share, 1-4 kHz against the whole, the floor in the quietest second, and the
    largest rise of the short-term loudness."""
    sci = os.path.join(scifi, 'FL_GFX_Ambience_SciFi_')
    opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
    obas = os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_')
    ofx = os.path.join(abyss, 'Effect Loops', 'FL_ABB_Effect_100_')
    hor = os.path.join(bundle, 'Horror Ambience', 'FL_GFX_Horror_Ambience_')
    planet = os.path.join(bundle, 'Ambience Space & Planet', 'FL_GFX_Ambience_Space_Planet_')
    PAD = 0.08
    made = []

    # (m) "Stille bak låven": holding one's breath. D sharp and its fifth, nearly nothing else, 3:12. The ground (the darkest of
    # the SciFi beds) 0-192 / ABYSS' D sharp drone 4-188, breathing / the sub pedal 10-182 / an E against the D sharp, far, twice:
    # 40-80 and 130-164 / ABYSS' B against A sharp, deep in the room, 86-126 / the planet's air (A sharp, F) 20-176, far
    b = Bed(192, 's47_stille_bak_laven')
    b.add(sci + 'Thick_Silence_D#m.wav', -26, [(0, 192, 14, 22)], lp=(420, 1100), move=[(0, .2), (70, .6), (130, .3), (192, .1)], sway=(1.5, 53, 0))
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -25, [(4, 188, 16, 22)], lp=800, sway=(2.0, 61, .3))
    b.add(obas + 'D#_Void_08_4bars.wav', -29, [(10, 182, 18, 24)], xf=PAD, lp=110, sway=(2.0, 37, .1))
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -34, [(40, 80, 16, 18), (130, 164, 14, 18)], semi=1, lp=650, far=.7)
    b.add(opad + 'D#_Obsidian_19_8bars.wav', -36, [(86, 126, 18, 18)], xf=PAD, lp=900, far=.6)
    b.add(planet + '21.wav', -33, [(20, 176, 20, 24)], lp=1200, far=.6, sway=(2.0, 47, .6))
    made.append((night_highway(b, .0009, [])[0], 40.0, 88.0, .30, 'a'))

    # (n) "Noe ved vindmølla": something is near. The same ground, and an unrest over it, 3:00, still without a beat. The ground
    # 0-180 / the drone 4-176 / a second D sharp drone a sixteenth of a tone sharp, so the two beat slowly against each other,
    # 14-170 / the sub with an E in it, swelling every 26 s, 12-172 / a far, wavering metal (ABYSS Shadow: B, A, A sharp)
    # 30-96 and 112-168 / a low cluster (E, D sharp, D) 64-150 / a dark horror bed under it all 0-180
    b = Bed(180, 's47_noe_ved_vindmolla')
    b.add(sci + 'Thick_Silence_D#m.wav', -26, [(0, 180, 12, 20)], lp=(420, 1100), move=[(0, .3), (60, .7), (120, .5), (180, .2)], sway=(1.5, 43, .2))
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -25, [(4, 176, 14, 20)], lp=800, sway=(1.5, 59, .3))
    b.add(opad + 'D#_Obsidian_02_8bars.wav', -29, [(14, 170, 20, 22)], semi=0.12, xf=PAD, lp=700, far=.3)
    b.add(obas + 'D#_Void_07_4bars.wav', -29, [(12, 172, 16, 22)], xf=PAD, lp=120, sway=(4.5, 26, .75))
    b.add(ofx + 'D#_Shadow_04_4bars.wav', -34, [(30, 96, 18, 20), (112, 168, 18, 22)], xf=PAD, lp=1300, far=.8, sway=(3.0, 19, 0))
    b.add(hor + '18.wav', -31, [(64, 150, 22, 24)], lp=600, far=.4)
    b.add(hor + '26.wav', -31, [(0, 180, 16, 20)], lp=900, far=.3, sway=(2.0, 71, .5))
    made.append((night_highway(b, .0012, [])[0], 52.0, 88.0, .40, 'b'))

    for staged, _, _, _, _ in made:
        sneak_check(staged, np)
    if listen:
        for staged, start, secs, far_amount, _ in made:
            sneak_copy(staged, os.path.join(listen, os.path.basename(staged)[:-4] + '.mp3'), start, secs, far_amount, np)


def sneak_check(staged, np):
    """What a sneak bed must hold, measured on the staged file: 1-4 kHz and 4-12 kHz against the whole (dB), the floor of its
    quietest second (dBFS RMS) and the largest rise of the 400 ms loudness within one second (dB)."""
    from scipy.signal import butter, sosfilt, welch
    raw = run(['ffmpeg', '-v', 'error', '-i', staged, '-ac', '2', '-ar', str(SR), '-f', 'f32le', '-']).stdout
    x = np.frombuffer(raw, dtype=np.float32).astype(np.float64).reshape(-1, 2)
    f, P = welch(x, SR, nperseg=8192, axis=0)
    P = P.sum(axis=1)   # both ears: hiss is seldom the same in the two
    whole = P[f >= 20].sum()
    band = lambda a, b: 10 * np.log10(P[(f >= a) & (f < b)].sum() / whole + 1e-30)
    body = x[int(10 * SR):-int(10 * SR)]
    sec = 10 * np.log10((body[:len(body) // SR * SR].reshape(-1, SR, 2) ** 2).mean(axis=(1, 2)) + 1e-30)
    w = int(0.1 * SR)
    m = 10 * np.log10(np.convolve((body ** 2)[:len(body) // w * w].reshape(-1, w, 2).mean(axis=(1, 2)), np.ones(4) / 4, 'valid') + 1e-30)
    rise = (m[10:] - m[:-10]).max()
    # the hiss floor: 4-12 kHz alone, in the quietest five seconds
    k = int(np.argmin(np.convolve(sec, np.ones(5), 'valid')))
    hiss = sosfilt(butter(4, (4000, 12000), 'bandpass', fs=SR, output='sos'), body[k * SR:(k + 5) * SR], axis=0)
    floor = 10 * np.log10((hiss ** 2).mean() + 1e-30)
    print('S47 music: %s: 1-4 kHz %.1f dB, 4-12 kHz %.1f dB under the whole; quietest second %.1f dBFS, its 4-12 kHz %.1f dBFS; '
          'largest rise in 1 s %.1f dB' % (os.path.basename(staged), -band(1000, 4000), -band(4000, 12000), sec.min(), floor, rise))
    return -band(1000, 4000), -band(4000, 12000), sec.min(), floor, rise


def sneak_copy(staged, dst, start, secs, far_amount, np):
    """A listening copy of a sneak bed at -16 LUFS: Sideband FAR at a fixed amount (Tools/sideband/s47dsp.py, as the game may lay
    it on), and no Cosmic Ambient (Tom has called it «susing»; the game lays it on live, low)."""
    sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'sideband'))
    import s47dsp as d
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    x = d.load(staged, start, secs)
    y = d.far(x, np.full(len(x), float(far_amount)))
    edge_in, edge_out = int(1.5 * d.SR), int(3.0 * d.SR)
    y[:edge_in] *= np.linspace(0, 1, edge_in)[:, None]
    y[-edge_out:] *= np.linspace(1, 0, edge_out)[:, None] ** 2
    lufs, peak, _ = d.write_mp3(y, dst)
    print('S47 music: listening copy %-36s %5.1f s from %5.1f s  %5.1f LUFS  %5.1f dBTP  (no Cosmic Ambient, FAR %.2f)' % (
        os.path.basename(dst), secs, start, lufs, peak, far_amount))
def retro_round_four(Bed, night_highway, retro, abyss, listen, media, np):
    """RETRO-20261115 (Tom, 15 November 2026, evening): "Likte spesielt Sør mot Caliche ... veldig retro synthwave-aktig og rar",
    and four tests in that direction, "minner litt om Stranger Things-type musikken". The style only (minor arpeggios that pulse
    and breathe, a deep bass on the root, dark pads, little or no drums, a long climb), no tune or motif from the series. Listening
    tests: staged as the others, in no pool of S47Score. Every piece is four bought loops or more and none is ever alone.
    Keys and chords are read from the loops (pitch classes per bar); nobody has listened to them yet.
    Hiss (Tom: "høy brusing" in round three): no Cosmic Ambient and no Sideband WIDE in the listening copies, every bright layer
    low-passed, and 4-12 kHz measured per piece against the whole (retro_hiss), as the quiet parts' floor."""
    rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops')
    rarp = os.path.join(rw, 'Synth Loops', 'Arps', 'FL_SKY_100_Synth_Arp_')
    rpad = os.path.join(rw, 'Synth Loops', 'Pads', 'FL_SKY_100_Synth_Pad_')
    rbas = os.path.join(rw, 'Bass Loops', 'FL_SKY_100_Bass_Synth_')
    opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
    obas = os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_')
    orhy = os.path.join(abyss, 'Rhythmic Loops', 'FL_ABB_Rhythm_100_')
    k4 = os.path.join(retro, 'Function Loops - Neon Highway', 'FL_NHW_KIT04_124BPM_A-C-D', 'FL_NHW_KIT04_124BPM_LOOPS', 'FL_NHW_KIT04_124_')

    def grid(bpm, semi):
        # a kit brought down by tape speed: the bar in seconds, and bars -> seconds
        bar = 240.0 / bpm * 2 ** (-semi / 12.0)
        return bar, (lambda *bars: tuple(round(v * bar, 3) for v in bars))

    made = []   # (staged, copy start s, copy length s, bright spans in s, what)

    # (m) "Nord mot Socorro": the sibling of "Sør mot Caliche", built the same way: one Neon Highway kit (kit 4) for every layer,
    # the arpeggio and the bass opening slowly, the kick only as a deep pulse, one bright layer late and gone early. The kit is
    # 124 BPM in A; seven semitones down by tape speed (a fifth: pitch and tempo together, nothing stretched) it is 82.8 BPM in D,
    # and darker for it. Its 16 bars: Dm (8) - F (2) - G (2) - Dm (4); the G is major (the lead's B natural, the mid bass under it),
    # the Dorian IV borrowed into D minor: the "odd" chord, as D is in Caliche. 64 bars = 3:06.
    # pad and arp 0-64, the arp opening over 12 bars and closing in the break / sub bass 8-32 and 36-60, opening / mid bass 16-32
    # and 40-58 / kick 16-32 and 40-56 / break 32-36 / lead (the borrowed B) 34-50 / the bright pluck 40-52
    bar, B = grid(124, -7)
    b = Bed(64 * bar, 's47_nord_mot_socorro')
    b.add(k4 + 'A-C-D_PAD.wav', -24, [B(0, 64, 4, 6)], semi=-7, lock=True, lp=2600)
    b.add(k4 + 'A_ARP.wav', -28, [B(0, 64, 4, 6)], semi=-7, lock=True, lp=(450, 3200),
          move=[(0, 0), (B(12)[0], 1), (B(30)[0], .85), (B(34)[0], .35), (B(46)[0], 1), (B(64)[0], .3)])
    b.add(k4 + 'A-C-D_BASS.wav', -27, [B(8, 32, 3, 1), B(36, 60, 2, 4)], semi=-7, lock=True, lp=(150, 700),
          move=[(0, 0), (B(8)[0], 0), (B(16)[0], 1), (B(36)[0], .4), (B(44)[0], 1)])
    b.add(k4 + 'A-C-D_MID BASS.wav', -28, [B(16, 32, 3, 1), B(40, 58, 2, 4)], semi=-7, lock=True, lp=1100)
    b.add(k4 + 'KICK.wav', -33, [B(16, 32, 2, 1), B(40, 56, 1, 2)], semi=-7, lock=True, lp=175)
    b.add(k4 + 'A-C-D_LEAD.wav', -31, [B(34, 50, 2, 3)], semi=-7, lock=True, lp=2000, far=.3)
    b.add(k4 + 'A_HIGH PLUCK.wav', -32, [B(40, 52, 3, 4)], semi=-7, lock=True, lp=2600, far=.3)
    made.append((night_highway(b, .0006, [], ceiling=-1.0)[0], B(24)[0], 88.0, [B(34, 52)], 'drive'))

    # (n) "Under kraftlinjene": the dark arpeggio, no drums. Retrowave's A minor loops one semitone down by tape (94.4 BPM, G sharp
    # minor) over ABYSS' G sharp drone (100 BPM, unlocked: it holds its notes). G#m - E, two bars each (the bass and the pad), the
    # arpeggio on G# D# B A# all through; its low-pass breathes in waves (closed, half, nearly open, back), the second arpeggio
    # comes in under it and closes. 72 bars = 3:03.
    # the drone 0-72 / arpeggio 4-70, breathing / bass 12-36 and 40-66, opening / pad 24-60 / a dark ABYSS chord (C# F# D#) 30-66 /
    # the second arpeggio 44-64
    bar, B = grid(100, -1)
    b = Bed(72 * bar, 's47_under_kraftlinjene')
    b.add(opad + 'G#m_Obsidian_32_8bars.wav', -28, [B(0, 72, 4, 6)], lp=1800, far=.3, sway=(1.2, 41, 0))
    b.add(rarp + 'Chrome_Am.wav', -24, [B(4, 70, 6, 5)], semi=-1, lock=True, lp=(300, 2600),
          move=[(0, 0), (B(16)[0], .6), (B(24)[0], .15), (B(36)[0], .9), (B(44)[0], .3), (B(56)[0], 1), (B(64)[0], .35), (B(72)[0], .05)])
    b.add(rbas + 'Turbo_Am.wav', -25, [B(12, 36, 4, 2), B(40, 66, 2, 5)], semi=-1, lock=True, lp=(110, 520),
          move=[(0, 0), (B(12)[0], 0), (B(24)[0], .8), (B(40)[0], .3), (B(56)[0], 1), (B(66)[0], .5)])
    b.add(rpad + 'Midnight_Amin.wav', -28, [B(24, 60, 6, 6)], semi=-1, lock=True, lp=2200, far=.4)
    b.add(opad + 'G#m_Obsidian_38_8bars.wav', -30, [B(30, 66, 6, 6)], lp=1600, far=.5)
    b.add(rarp + 'Retro_Am.wav', -31, [B(44, 64, 4, 4)], semi=-1, lock=True, lp=(400, 1800),
          move=[(0, 1), (B(52)[0], 1), (B(64)[0], 0)], far=.5)
    made.append((night_highway(b, .0006, [], ceiling=-1.0)[0], B(30)[0], 88.0, [], 'night'))

    # (o) "Hjem før gatelysene": cycling home at dusk. Retrowave's C minor loops three semitones down by tape (84.1 BPM, A minor):
    # Am (2) - F (2) - C (4), the bass and the first pad on the same eight bars; ABYSS' still A minor chord a semitone up under it.
    # Warm and wide (much of it is only room), the arpeggio slow and soft. 64 bars = 3:03.
    # the chord 0-64 / first pad 2-62, opening / arpeggio 8-58 / bass 12-30 and 34-58 / break 30-34 / second pad 26-52
    bar, B = grid(100, -3)
    b = Bed(64 * bar, 's47_hjem_for_gatelysene')
    b.add(opad + 'G#m_Obsidian_36_8bars.wav', -27, [B(0, 64, 5, 7)], semi=1, lp=1700, far=.5, sway=(1.0, 47, .2))
    b.add(rpad + 'Horizon_Cmin.wav', -25, [B(2, 62, 6, 7)], semi=-3, lock=True, lp=(900, 2800),
          move=[(0, 0), (B(20)[0], .7), (B(40)[0], 1), (B(62)[0], .4)], far=.35)
    b.add(rarp + 'Electric_Cm.wav', -28, [B(8, 58, 6, 6)], semi=-3, lock=True, lp=2000, far=.45)
    b.add(rbas + 'Subzero_Cm.wav', -26, [B(12, 30, 4, 2), B(34, 58, 2, 5)], semi=-3, lock=True, lp=400)
    b.add(rpad + 'Lunar_Cmin.wav', -29, [B(26, 52, 6, 6)], semi=-3, lock=True, lp=2400, far=.5)
    made.append((night_highway(b, .0007, [], ceiling=-1.0)[0], B(20)[0], 88.0, [], 'dusk'))

    # (p) "Feil lys over jordet": night when something is wrong. Retrowave's F minor arpeggio at 100 BPM over ABYSS' F sharp drone a
    # semitone down (F); under them ABYSS' low F sharp pedal at its own pitch: a G flat a semitone over the root, deep, that slides
    # up to G and A flat every other two bars. The arpeggio's filter never opens past half; ABYSS' F sharp pulse a semitone down
    # (F against F sharp) comes and goes far off, and a second arpeggio with its own G flat in it. 70 bars = 2:48.
    # the drone 0-70 / arpeggio 8-66, half open at most / the low G flat 16-62 / the pulse 30-60 / the second arpeggio 40-64
    bar, B = grid(100, 0)
    b = Bed(70 * bar, 's47_feil_lys_over_jordet')
    b.add(opad + 'F#_Obsidian_23_8bars.wav', -26, [B(0, 70, 5, 7)], semi=-1, lp=1500, far=.3, sway=(1.5, 37, 0))
    b.add(rarp + 'Shadow_Fm.wav', -26, [B(8, 66, 8, 6)], lock=True, lp=(280, 1300),
          move=[(0, 0), (B(24)[0], .45), (B(32)[0], .15), (B(46)[0], .55), (B(54)[0], .2), (B(60)[0], .5), (B(70)[0], 0)], far=.3)
    b.add(obas + 'F#_Void_13_4bars.wav', -28, [B(16, 62, 8, 8)], lock=True, lp=400)
    b.add(orhy + 'F#_Neural_19_8bars.wav', -31, [B(30, 60, 6, 6)], semi=-1, lock=True, lp=1200, far=.6)
    b.add(rarp + 'Aurora_Fm.wav', -32, [B(40, 64, 6, 6)], lock=True, lp=(300, 900),
          move=[(0, 0), (B(52)[0], .6), (B(64)[0], 0)], far=.7)
    made.append((night_highway(b, .0007, [], ceiling=-1.0)[0], B(26)[0], 88.0, [], 'wrong'))

    ref = os.path.join(media, 'music', 's47_sor_mot_caliche.wav')
    rows = [(os.path.basename(ref)[:-4] + ' (reference)', retro_hiss(ref, [(15 * 3.0, 25 * 3.0)], np))] if os.path.isfile(ref) else []
    for staged, start, secs, bright, _ in made:
        rows.append((os.path.basename(staged)[:-4], retro_hiss(staged, bright, np)))
        if listen:
            retro_listen(staged, os.path.join(listen, os.path.basename(staged)[:-4] + '.mp3'), start, secs, np)
    print('S47 music: hiss: 4-12 kHz under the whole (dB): whole file / worst 5 s outside the bright parts / worst 5 s in them; '
          'the quietest 5 s (not the ends): level, 4-12 kHz in it (dBFS)')
    for name, h in rows:
        print('S47 music:   %-38s %6.1f  %6.1f  %6s   quiet %6.1f dBFS at %5.1f s, 4-12 kHz %6.1f dBFS' % (
            name, h['whole'], h['outside'], '%.1f' % h['inside'] if h['inside'] is not None else '-', h['quiet_level'], h['quiet_at'], h['quiet_band']))


def retro_read(path, np):
    raw = run(['ffmpeg', '-v', 'error', '-i', path, '-ac', '2', '-ar', str(SR), '-f', 'f32le', '-']).stdout
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64).reshape(-1, 2)


def retro_hiss(path, bright, np, win=5.0):
    """What lies between 4 and 12 kHz against the whole (dB, power of the two channels' sum), over the file and per 5 s; and the
    quietest 5 s that is not one of the ends (the floor), with its 4-12 kHz band in dBFS. bright: (from s, to s) of the bright
    layers; the worst window outside them is the figure that should be 30 dB under or more."""
    x = retro_read(path, np).mean(axis=1)
    n = int(win * SR)
    f = np.fft.rfftfreq(n, 1.0 / SR)
    band = (f >= 4000) & (f < 12000)
    w = np.hanning(n)
    norm = (w ** 2).sum() * n / 2.0
    rows, tot_all, band_all = [], 0.0, 0.0
    for i in range(0, len(x) - n + 1, n):
        P = np.abs(np.fft.rfft(x[i:i + n] * w)) ** 2
        tot, bnd = P.sum(), P[band].sum()
        tot_all, band_all = tot_all + tot, band_all + bnd
        rows.append((i / SR, 10 * np.log10(bnd / (tot + 1e-30) + 1e-30), 10 * np.log10(tot / norm + 1e-30), 10 * np.log10(bnd / norm + 1e-30)))
    loud = max(r[2] for r in rows)
    body = [r for r in rows if r[2] > loud - 20]   # (not the fades)
    hit = lambda t: any(t < b1 and t + win > b0 for b0, b1 in bright)
    out = [r[1] for r in body if not hit(r[0])]
    ins = [r[1] for r in body if hit(r[0])]
    mid = [r for r in rows if r[0] >= win and r[0] + 2 * win <= len(x) / SR]
    q = min(mid, key=lambda r: r[2])
    return dict(whole=-10 * np.log10(band_all / tot_all), outside=-max(out), inside=-max(ins) if ins else None,
                quiet_at=q[0], quiet_level=q[2], quiet_band=q[3])


def retro_listen(staged, dst, start, secs, np):
    """A plain listening copy: the cut, short fades, PREVIEW_LUFS, mp3. Nothing laid on it (no Cosmic Ambient, no WIDE: round three's
    copies had both, and Tom heard hiss); a soft limiter only if the gain would take a peak over -1.5 dBTP."""
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    cut = 'atrim=start=%.3f:duration=%.3f,asetpts=PTS-STARTPTS' % (start, secs)
    lufs, peak, _ = loudness(staged, cut)
    gain = PREVIEW_LUFS - lufs
    for _ in range(2):
        chain = cut + ',volume=%.2fdB' % gain
        if peak + gain > -1.5:
            chain += ',alimiter=limit=%.4f:attack=5:release=80:level=false' % 10 ** (-2.0 / 20)
        chain += ',afade=t=in:st=0:d=0.6,afade=t=out:st=%.3f:d=2.5' % (secs - 2.5)
        r = run(['ffmpeg', '-v', 'error', '-y', '-i', staged, '-af', chain, '-ar', '44100', '-c:a', 'libmp3lame', '-b:a', '192k', dst])
        if r.returncode != 0:
            sys.exit('S47 music: listening copy failed for %s: %s' % (staged, r.stderr.decode('utf-8', 'replace')[-300:]))
        got, top, length = loudness(dst)
        if abs(got - PREVIEW_LUFS) <= 0.3:
            break
        gain += PREVIEW_LUFS - got
    print('S47 music: listening copy %-36s %5.1f s from %5.1f s  %5.1f LUFS  %5.1f dBTP (plain)' % (os.path.basename(dst), length, start, got, top))


def invasion_pieces(Bed, night_highway, bundle, retro, abyss, scifi, listen, np, t):
    """INVASION-MUSIC-20261116 (Tom, 16 November 2026: «Andre ting som kan mikses sammen til musikk ... bruk dette til å lage
    skremmende ambient-musikk til INVASION (er det bra nok, kan det brukes i vanlig spill også)»). Six pieces for the INVASION
    pool of S47Score, one per moment of a round (FS47InvasionStage::CueFor):

      between     s47_inv_mellom_bolgene  free time   the still, threatening bed while the craft hangs over the arena
      waves_low   s47_inv_lav_puls        93.4 BPM    waves 1-3: a low pulse (Phonk songstarters far through a wall) and texture
      waves_high  s47_inv_trykk           93.4 BPM    wave 4 and on: pressure, a braam on every phrase, an impact between
      boss        s47_inv_moderskipet     94.4 BPM    the boss wave: heaviest, braams every four bars, a retro arpeggio that drags
      taken       s47_inv_kald_utgang     free time   after going down: short and cold
      menu        s47_inv_vuggevise       67.4 BPM    a dreamlike lullaby (a Lofi melody slowed by tape, worn) far inside

    One key for all: D sharp minor (ABYSS' D sharp, the D sharp minor braams, SciFi's D sharp beds, the songstarters seven
    semitones down by tape, Retrowave's E minor one down, the Lofi G sharp minor melody five down). The two pulse grids are 1 %
    apart (93.4 and 94.4 BPM), so Sideband's crossfades between them do not stumble. Every piece is several bought loops at once,
    never one alone; every bright layer is closed far under 4 kHz (Tom: no hiss), and 4-12 kHz is measured per 5 s (retro_hiss).
    The wave pieces open with a blow at 0 s: the stage starts them as the wave begins, and that is the blow. Nobody has heard them
    yet: the listening copies are for Tom's ear."""
    load, sos, ramp, loud_rms, sosfilt = t['load'], t['sos'], t['ramp'], t['loud_rms'], t['sosfilt']
    opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
    obas = os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_')
    ofx = os.path.join(abyss, 'Effect Loops', 'FL_ABB_Effect_100_')
    sci = os.path.join(scifi, 'FL_GFX_Ambience_SciFi_')
    hor = os.path.join(bundle, 'Horror Ambience', 'FL_GFX_Horror_Ambience_')
    planet = os.path.join(bundle, 'Ambience Space & Planet', 'FL_GFX_Ambience_Space_Planet_')
    braam = lambda k: os.path.join(bundle, 'Orchestral Braams', 'FL_GFX_Orchestral_Braams_%02d_D#m.wav' % k)
    impact = lambda k: os.path.join(bundle, 'Orchestral Impacts', 'FL_GFX_Orchestral_Impact_%02d.wav' % k)
    scream = lambda k: os.path.join(bundle, 'Horror Screamers', 'FL_GFX_Horror_Screamers_%02d.wav' % k)
    tfx = os.path.join(bundle, 'Techno textures and SFX', 'Fx', 'FL_VM_130_Fx_')
    phonk = os.path.join(bundle, 'Modern Music Kits', 'Function Loops - Phonk & Dark Hiphop', 'FL_UK_Songstarters', 'FL_UKT_140_Songstarter_')
    lofi = os.path.join(bundle, 'Modern Music Kits', 'Function Loops - Lofi & Dream Hop', 'FL_NSK_Melody_Loops', 'FL_NSK_90_Synth_Melody_Clockwork_G#m.wav')
    rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops')
    rpad = os.path.join(rw, 'Synth Loops', 'Pads', 'FL_SKY_100_Synth_Pad_')
    PAD = 0.08

    def put(b, x, name, level, t0, t1=None, fin=0.0, fout=None, lp=None, hp=None, far=0.0):
        """A one-shot or a layer already worked here (dragged, worn, reversed) into the bed, as Bed.add places a loop: level is
        its loudest half in dB after its filters; from t0 to t1 s (its own length at most), never repeated."""
        s = int(t0 * SR)
        e = min(b.n, s + len(x)) if t1 is None else min(b.n, int(t1 * SR), s + len(x))
        seg = x[:e - s].copy()
        if hp:
            seg = sosfilt(sos('highpass', hp), seg, axis=0)
        if lp:
            seg = sosfilt(sos('lowpass', lp), seg, axis=0)
        seg *= 10 ** ((level - loud_rms(seg)) / 20)
        n = max(int(0.003 * SR), int(fin * SR))
        seg[:n] *= ramp(n)[:, None]
        n = min(len(seg), max(int(0.02 * SR), int((fout if fout is not None else 0.0) * SR)))
        seg[-n:] *= ramp(n, False)[:, None]
        b.bus[s:e] += seg * (1 - 0.6 * far)
        b.send[s:e] += seg.mean(axis=1) * far
        stem = np.zeros(b.n)
        stem[s:e] = (seg ** 2).mean(axis=1)
        b.used.append(name)
        b.stems.append((name, stem))

    def hit(b, path, at, level, lp, far=0.25, semi=0, hp=None):
        put(b, load(path, semi), os.path.relpath(path, bundle) + (' (%+g semitones)' % semi if semi else '') + ' @%.1f s' % at, level, at, lp=lp, far=far, hp=hp)

    def tiled(path, semi, n, offset=0):
        # a loop that keeps its own grid from 0 s of the piece (as Bed.add's lock=)
        x = load(path, semi)
        edge = int(0.002 * SR)
        x[-edge:] *= ramp(edge, False)[:, None]
        x[:edge] *= ramp(edge)[:, None]
        return x[(np.arange(n) + offset) % len(x)]

    def drag(y, bar, phrase, sag=0.93, last=1.5, deeper=()):
        """The arpeggio drags: over the last bars of every phrase the tape slows (pitch and time sag to `sag`), lagging behind
        the grid, and it is put back on the grid at the next phrase (under that phrase's braam). deeper: phrases that sag more."""
        out = np.zeros_like(y)
        P = int(round(phrase * bar * SR))
        idx = np.arange(len(y), dtype=np.float64)
        for k, s in enumerate(range(0, len(y), P)):
            e = min(len(y), s + P)
            r = np.ones(e - s)
            m = min(e - s, int(last * bar * SR))
            low = sag - (0.05 if k in deeper else 0.0)
            r[-m:] = 1 - (1 - low) * ramp(m)
            pos = s + np.concatenate([[0.0], np.cumsum(r)[:-1]])
            seg = np.stack([np.interp(pos, idx, y[:, c]) for c in (0, 1)], axis=1)
            f = int(0.02 * SR)
            if s > 0:
                seg[:f] *= ramp(f)[:, None]
            seg[-f:] *= ramp(f, False)[:, None]
            out[s:e] = seg
        return out

    def worn(y, seed=47):
        """A tape that has been played too often: a slow warble (about 15 cents), a quicker flutter, soft saturation."""
        n = len(y)
        tt = np.arange(n, dtype=np.float64)
        rng = np.random.default_rng(seed)
        slow = 0.0055 * SR * (1 + np.sin(2 * np.pi * 0.23 * tt / SR + rng.uniform(0, 6)))
        flut = 0.0002 * SR * (1 + np.sin(2 * np.pi * 4.1 * tt / SR))
        src = np.clip(tt - slow - flut, 0, n - 1)
        z = np.stack([np.interp(src, tt, y[:, c]) for c in (0, 1)], axis=1)
        k = 2.4 / (np.abs(z).max() + 1e-9)
        return np.tanh(z * k) / k

    made = []

    # (a) "Mellom bølgene": between the waves, while the craft hangs over the arena. D sharp and its fifth, no pulse. It is heard
    # from its start for the banner's seconds, so it is there at once (fades of 2-3 s), and it stays still for two minutes:
    # the SciFi ground 0-120 / ABYSS' D sharp drone 0-120 / the sub, swelling every 23 s / a dark horror bed (D sharp) / the planet
    # (B, D sharp, F sharp: the sixth) 10-110 far / a horror bed on A sharp 34-96 far / ABYSS' wavering metal 52-104 far / one
    # distant thud at 60 s
    b = Bed(120, 's47_inv_mellom_bolgene')
    b.add(sci + 'Thick_Silence_D#m.wav', -26, [(0, 120, 2, 10)], lp=(420, 1100), move=[(0, .5), (40, .8), (80, .4), (120, .3)], sway=(1.5, 47, 0))
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -25, [(0, 120, 2.5, 12)], lp=800, sway=(2.0, 61, .3))
    b.add(obas + 'D#_Void_08_4bars.wav', -29, [(0, 120, 3, 12)], xf=PAD, lp=110, sway=(3.0, 23, .1))
    b.add(hor + '26.wav', -30, [(0, 120, 3, 12)], lp=900, far=.35)
    b.add(planet + '15.wav', -32, [(10, 110, 12, 14)], lp=1200, far=.6)
    b.add(hor + '23.wav', -33, [(34, 96, 14, 16)], lp=700, far=.6)
    b.add(ofx + 'D#_Shadow_04_4bars.wav', -36, [(52, 104, 14, 16)], xf=PAD, lp=1300, far=.8, sway=(3.0, 19, 0))
    hit(b, impact(11), 60, -31, 600, far=.7)
    made.append((night_highway(b, .0009, [], ceiling=-1.0)[0], 'between', 'free time', 'all of it'))

    # the pulse grid: the Hunter songstarter (140 BPM, A sharp minor) seven semitones down by tape is 93.4 BPM in D sharp minor;
    # its 8 bars are the phrase
    hunter = load(phonk + 'Hunter_A#m.wav', -7)
    bar = len(hunter) / SR / 8
    B = lambda *bars: tuple(round(v * bar, 3) for v in bars)
    print('S47 music: INVASION pulse grid %.2f BPM (bar %.4f s)' % (240.0 / bar, bar))

    # (b) "Lav puls": waves 1-3. 48 bars = 2:03. A blow at 0 (a deep impact, a dark braam), then the songstarter far through a
    # wall (closed to 260-900 Hz, half of it only room) with its 808 as the pulse; the drone and the sub under it; the second
    # songstarter deeper still in the middle; the techno rattle and a gong on phrase starts, far; a Retrowave pad six semitones
    # down far inside (the retro synth); a horror bed on D sharp and F
    b = Bed(48 * bar, 's47_inv_lav_puls')
    hit(b, impact(11), 0, -19, 900, far=.3)
    hit(b, braam(1), 0, -24, 1600, far=.4)
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -26, [B(0, 48, .5, 4)], lp=800)
    b.add(obas + 'D#_Void_08_4bars.wav', -29, [B(0, 48, 1, 4)], xf=PAD, lp=110)
    b.add(phonk + 'Hunter_A#m.wav', -27, [B(0, 46, .25, 3)], semi=-7, lock=True, lp=(260, 900),
          move=[(0, .2), (B(16)[0], .6), (B(24)[0], .35), (B(32)[0], .8), (B(40)[0], .5), (B(48)[0], .3)], far=.45)
    b.add(phonk + 'Ashers_Bbm.wav', -31, [B(24, 44, 4, 4)], semi=-7, lock=True, lp=500, far=.6)
    b.add(rpad + 'Distant_Amin.wav', -32, [B(8, 44, 6, 6)], semi=-6, xf=PAD, lp=1100, far=.7)
    b.add(hor + '21.wav', -33, [B(0, 48, 3, 6)], lp=800, far=.5)
    for at in (8, 24, 40):
        hit(b, tfx + 'Electronic_Rattle_D#.wav', B(at)[0], -34, 1500, far=.6)
    for at in (16, 32):
        hit(b, tfx + 'Gong_Strobe_D#.wav', B(at)[0], -33, 1300, far=.7)
    hit(b, impact(5), B(24)[0], -25, 800, far=.4)
    made.append((night_highway(b, .0007, [], ceiling=-1.0)[0], 'waves_low', '%.1f BPM' % (240 / bar), 'breaks: none (a pulse all through)'))

    # (c) "Trykk": wave 4 and on. 48 bars = 2:03. A braam on every phrase start (D sharp, D sharp-E, the dark one, in turn) with an
    # impact under the first, an impact four bars into every phrase, the songstarter opening wider over the piece and the second
    # one with it, the drone, the sub that swells, the welder's riser and the rattle as texture, two screamers far off and down
    # (one on A sharp, one low), a Retrowave pad far inside
    b = Bed(48 * bar, 's47_inv_trykk')
    hit(b, braam(5), 0, -19, 2600, far=.25)
    hit(b, impact(11), 0, -19, 900, far=.3)
    for at, k in ((8, 9), (16, 1), (24, 5), (32, 7), (40, 9)):
        hit(b, braam(k), B(at)[0], -21.5, 2600, far=.25)
    for i, at in enumerate((4, 12, 20, 28, 36, 44)):
        hit(b, impact(30 if i % 2 == 0 else 5), B(at)[0], -24, 1000, far=.3)
    b.add(phonk + 'Hunter_A#m.wav', -25, [B(0, 48, .1, 3)], semi=-7, lock=True, lp=(500, 1600),
          move=[(0, .3), (B(16)[0], .6), (B(32)[0], 1), (B(40)[0], .6), (B(48)[0], .4)], far=.3)
    b.add(phonk + 'Ashers_Bbm.wav', -28, [B(8, 40, 2, 2)], semi=-7, lock=True, lp=900, far=.4)
    b.add(opad + 'D#_Obsidian_02_8bars.wav', -26, [B(0, 48, 1, 4)], lp=900)
    b.add(obas + 'D#_Void_07_4bars.wav', -27, [B(0, 48, .5, 4)], xf=PAD, lp=120, sway=(3.0, 26, .75))
    b.add(rpad + 'Frozen_Amin.wav', -31, [B(16, 44, 6, 6)], semi=-6, xf=PAD, lp=1300, far=.6)
    for at in (14, 30):
        hit(b, tfx + 'Riser_Weld_D#.wav', B(at)[0], -32, 1800, far=.6)
    for at in (22, 38):
        hit(b, tfx + 'Electronic_Rattle_D#.wav', B(at)[0], -32, 1500, far=.6)
    hit(b, scream(25), B(19.5)[0], -30, 1600, far=.8, semi=-4)
    hit(b, scream(10), B(35.5)[0], -31, 1500, far=.8, semi=-5)
    made.append((night_highway(b, .0007, [], ceiling=-1.0)[0], 'waves_high', '%.1f BPM' % (240 / bar), 'breaks: none'))

    # (d) "Moderskipet": the boss wave. Retrowave one semitone down by tape (94.4 BPM, E minor to D sharp minor), 48 bars = 2:02.
    # A braam every four bars (six in turn), an impact on every phrase, the Miami arpeggio coming in at bar 2 and dragging at the
    # end of every phrase (the tape sags to 93 %, deeper before the break and the end), the feedback kick as a heartbeat 8-40 and
    # 44-48, a buried snare 16-40, ABYSS' long bass and a drone, a Retrowave pad far, one screamer, the shiver riser into the
    # break 40-44, where the kick is out and the arpeggio sags furthest
    arp_path = os.path.join(rw, 'Synth Loops', 'Arps', 'FL_SKY_100_Synth_Arp_Miami_Em.wav')
    arp_once = load(arp_path, -1)
    bar2 = len(arp_once) / SR / 4
    B2 = lambda *bars: tuple(round(v * bar2, 3) for v in bars)
    b = Bed(48 * bar2, 's47_inv_moderskipet')
    hit(b, braam(5), 0, -18, 2400, far=.25)
    hit(b, impact(11), 0, -18, 900, far=.3)
    hit(b, impact(30), 0, -22, 1200, far=.3)
    turn = (9, 2, 1, 10, 7, 5)
    for i, at in enumerate(range(4, 48, 4)):
        hit(b, braam(turn[i % len(turn)]), B2(at)[0], -21, 2300, far=.25)
        if at % 8 == 0:
            hit(b, impact(11), B2(at)[0], -20, 900, far=.3)
    arp = drag(tiled(arp_path, -1, b.n), bar2, 8, deeper=(4, 5))
    # (put places from t0 on: the dragged arp is tiled from 0 s, so it is cut to begin at bar 2 on its own grid)
    put(b, arp[int(B2(2)[0] * SR):], os.path.relpath(arp_path, bundle) + ' (-1 semitones, dragged)', -24, B2(2)[0], fin=B2(4)[0], fout=B2(1)[0], lp=1800, far=.2)
    b.add(os.path.join(rw, 'Drum Loops', 'Kicks', 'FL_SKY_100_Drum_Kick_Feedback.wav'), -26, [B2(8, 40, .05, .1), B2(44, 48, .05, 1)], semi=-1, lock=True, lp=160)
    b.add(os.path.join(rw, 'Drum Loops', 'Snares', 'FL_SKY_100_Drum_Snare_Burried.wav'), -33, [B2(16, 40, .05, .5)], semi=-1, lock=True, lp=2200, far=.4)
    b.add(obas + 'D#_Void_01_8bars.wav', -27, [B2(0, 48, 1, 4)], xf=PAD, lp=120)
    b.add(opad + 'D#_Obsidian_13_8bars.wav', -27, [B2(0, 48, 1, 4)], lp=900)
    b.add(rpad + 'Distant_Amin.wav', -31, [B2(0, 48, 4, 6)], semi=-6, xf=PAD, lp=1200, far=.6)
    hit(b, scream(25), B2(31.5)[0], -29, 1500, far=.7, semi=-3)
    hit(b, tfx + 'Riser_Shiver_D#.wav', B2(39)[0], -31, 1600, far=.5)
    made.append((night_highway(b, .0007, [], ceiling=-1.0)[0], 'boss', '%.1f BPM' % (240 / bar2), 'breaks: 40-44 bars'))

    # (e) "Kald utgang": after the player went down (or was taken). 30 s, free time, played once. The dissonant braam (D sharp
    # against E) and a deep impact at 0, then nothing but cold: the coldest SciFi bed, the darkest planet, ABYSS' drone, out by 30 s
    b = Bed(30, 's47_inv_kald_utgang')
    hit(b, braam(9), 0, -20, 2200, far=.45)
    hit(b, impact(3), 0, -21, 700, far=.3)
    b.add(sci + 'Cold_Star_D#m.wav', -28, [(.5, 30, 2, 12)], lp=1500, far=.4)
    b.add(planet + '01.wav', -27, [(0, 30, 1, 14)], lp=600)
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -30, [(2, 30, 4, 14)], lp=700, far=.5)
    made.append((night_highway(b, .0009, [], ceiling=-1.0)[0], 'taken', 'free time', 'all of it after the blow'))

    # (f) "Vuggevise": the menu and the records. The Lofi "Clockwork" melody (90 BPM, G sharp minor) five semitones down by tape
    # (67.4 BPM, D sharp minor), worn (warble, flutter, saturation), closed to 1500 Hz and half in the room: 8-142 s; the same
    # melody backwards, further still, 60-130 s; a dark SciFi ground, ABYSS' drone and sub, the planet far, a horror bed late. 2:30
    b = Bed(150, 's47_inv_vuggevise')
    b.add(sci + 'Ellegant_Space_D#m.wav', -26, [(0, 150, 6, 14)], lp=(500, 1300), move=[(0, .3), (50, .8), (100, .5), (150, .2)])
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -27, [(0, 150, 6, 14)], lp=800)
    b.add(planet + '15.wav', -32, [(20, 140, 14, 16)], lp=1100, far=.6)
    b.add(obas + 'D#_Void_08_4bars.wav', -31, [(16, 140, 10, 14)], xf=PAD, lp=100)
    b.add(hor + '26.wav', -34, [(40, 150, 16, 14)], lp=800, far=.5)
    mel = worn(tiled(lofi, -5, b.n))
    name = os.path.relpath(lofi, bundle) + ' (-5 semitones'
    put(b, mel[int(8 * SR):], name + ', worn)', -27, 8, 142, fin=8, fout=12, lp=1500, far=.45)
    put(b, mel[int(10 * SR):int(80 * SR)][::-1].copy(), name + ', worn, backwards)', -34, 60, 130, fin=14, fout=14, lp=1100, far=.85)
    made.append((night_highway(b, .0016, [], ceiling=-1.0)[0], 'menu', '%.1f BPM' % (90 * 2 ** (-5 / 12.0)), 'all of it'))

    print('S47 music: INVASION hiss: 4-12 kHz under the whole (dB): whole file / worst 5 s / the quietest 5 s (level, its 4-12 kHz)')
    for staged, cue, tempo, quiet in made:
        h = retro_hiss(staged, [], np)
        lufs, peak, secs = loudness(staged)
        print('S47 music:   %-24s %-10s %-10s %5.1f s %6.1f LUFS %5.1f dBTP  hiss %5.1f / %5.1f  quiet %6.1f dBFS at %5.1f s, 4-12 kHz %6.1f dBFS' % (
            os.path.basename(staged)[:-4], cue, tempo, secs, lufs, peak, h['whole'], h['outside'], h['quiet_level'], h['quiet_at'], h['quiet_band']))
        if listen:
            retro_listen(staged, os.path.join(listen, os.path.basename(staged)[:-4] + '.mp3'), 0.0, secs, np)


def ambient2_pieces(Bed, night_highway, bundle, retro, abyss, scifi, listen, np, t):
    """AMBIENT2-20261116 (Tom, 16 November 2026, after INVASION: «Lag også flere sanger, bruk alle kildene til å lage
    ambient-spor, inkludert astronaut-effekter»). Seven ambient pieces for Freeform's pools in S47Score, from every source he
    named: Ambience SciFi, Space & Planet, Horror Ambience, Horror Screamers, a Lofi melody, a Phonk songstarter, Orchestral
    Braams and Impacts, Techno Fx and the 1984 bundle, over ABYSS where a drone is wanted. Each is several loops at once, never
    one alone.

      lyttepost         night    free time   A sharp minor  the listening post: wonder, the radio far inside
      banen_over_oss    night    free time   F minor        the orbit over us: the radio further still, a radio check murmured
      noe_i_lufta       eerie    free time   C minor        horror beds, braams far off, a songstarter an octave down through a wall
      kaldt_signal      eerie    free time   B minor        colder: braams nearer, a screamer far off and down, a riser
      pust_i_morket     sneak    free time   D sharp minor  low and breathing (a sub that swells every 6.5 s), little over 1 kHz
      gammel_kassett    anywhere 80 BPM      F minor        a Lofi melody worn and far inside (night, motel, dawn)
      radiofyr          drive    100 BPM     C minor        the 1984 pulse, an arpeggio half closed, one voice from orbit

    The astronaut radio (Tom: «sporadisk fjern astronautprat er ønsket») is NASA's public-domain clips in
    unreal/ArtSource/Audio/AstronautNight (KILDER.md) and one of the bundle's Shooter Radio Commands, slowed five semitones:
    narrowed to a set's band, mostly room, and some 20 LU under the music in its window (24 for the murmured check), so it is a voice out there and
    never words in front. Every bright layer is closed far under 4 kHz (Tom: no hiss); 4-12 kHz is measured per 5 s."""
    load, sos, ramp, loud_rms, sosfilt = t['load'], t['sos'], t['ramp'], t['loud_rms'], t['sosfilt']
    sci = os.path.join(scifi, 'FL_GFX_Ambience_SciFi_')
    opad = os.path.join(abyss, 'Pad Loops', 'FL_ABB_Pad_100_')
    obas = os.path.join(abyss, 'Bass Loops', 'FL_ABB_Bass_100_')
    ofx = os.path.join(abyss, 'Effect Loops', 'FL_ABB_Effect_100_')
    hor = os.path.join(bundle, 'Horror Ambience', 'FL_GFX_Horror_Ambience_')
    planet = os.path.join(bundle, 'Ambience Space & Planet', 'FL_GFX_Ambience_Space_Planet_')
    braam = lambda k, key: os.path.join(bundle, 'Orchestral Braams', 'FL_GFX_Orchestral_Braams_%02d_%s.wav' % (k, key))
    impact = lambda k: os.path.join(bundle, 'Orchestral Impacts', 'FL_GFX_Orchestral_Impact_%02d.wav' % k)
    scream = lambda k: os.path.join(bundle, 'Horror Screamers', 'FL_GFX_Horror_Screamers_%02d.wav' % k)
    tfx = os.path.join(bundle, 'Techno textures and SFX', 'Fx', 'FL_VM_130_Fx_')
    phonk = os.path.join(bundle, 'Modern Music Kits', 'Function Loops - Phonk & Dark Hiphop', 'FL_UK_Songstarters', 'FL_UKT_')
    lofi = os.path.join(bundle, 'Modern Music Kits', 'Function Loops - Lofi & Dream Hop', 'FL_NSK_Melody_Loops', 'FL_NSK_')
    rw = os.path.join(retro, 'Function Loops - Retrowave', 'Loops')
    rpad = os.path.join(rw, 'Synth Loops', 'Pads', 'FL_SKY_100_Synth_Pad_')
    rarp = os.path.join(rw, 'Synth Loops', 'Arps', 'FL_SKY_100_Synth_Arp_')
    nasa = os.path.join(os.path.dirname(PROJECT), 'ArtSource', 'Audio', 'AstronautNight')
    shooter = os.path.join(bundle, 'Shooter Radio Commands', 'FL_GFX_Voice_Radio_Commands_')
    PAD = 0.08
    voices = []  # (piece, clip, at s, its length, LU under the bed in its window)

    def put(b, x, name, level, t0, t1=None, fin=0.0, fout=None, lp=None, hp=None, far=0.0):
        """A one-shot or a worked layer into the bed (as invasion_pieces' put): level is its loudest half in dB after its
        filters, from t0 to t1 s (its own length at most), never repeated."""
        s = int(t0 * SR)
        e = min(b.n, s + len(x)) if t1 is None else min(b.n, int(t1 * SR), s + len(x))
        seg = x[:e - s].copy()
        if hp:
            seg = sosfilt(sos('highpass', hp), seg, axis=0)
        if lp:
            seg = sosfilt(sos('lowpass', lp), seg, axis=0)
        seg *= 10 ** ((level - loud_rms(seg)) / 20)
        n = max(int(0.003 * SR), int(fin * SR))
        seg[:n] *= ramp(n)[:, None]
        n = min(len(seg), max(int(0.02 * SR), int((fout if fout is not None else 0.0) * SR)))
        seg[-n:] *= ramp(n, False)[:, None]
        b.bus[s:e] += seg * (1 - 0.6 * far)
        b.send[s:e] += seg.mean(axis=1) * far
        stem = np.zeros(b.n)
        stem[s:e] = (seg ** 2).mean(axis=1)
        b.used.append(name)
        b.stems.append((name, stem))

    def hit(b, path, at, level, lp, far=0.3, semi=0, hp=None):
        put(b, load(path, semi), os.path.relpath(path, bundle) + (' (%+g semitones)' % semi if semi else '') + ' @%.1f s' % at, level, at, lp=lp, far=far, hp=hp)

    def radio(b, path, at, under, far=0.65, semi=0, band=(380, 2200)):
        """A voice out there: through a set's band, mostly room, `under` LU (ebur128) under the bed in its own window as the
        bed stands before the room (the room only takes it further back). A missing clip is left out."""
        if not os.path.isfile(path):
            print('S47 music: optional radio clip missing: %s' % path)
            return
        x = load(path, semi)
        x = sosfilt(sos('lowpass', band[1]), sosfilt(sos('highpass', band[0]), x, axis=0), axis=0)
        s = int(at * SR)
        e = min(b.n, s + len(x))
        x = x[:e - s]
        bed_lu = t['measure'](b.bus[s:e].copy())[0]
        x = x * 10 ** ((bed_lu - under - t['measure'](x.copy())[0]) / 20)
        n = int(0.15 * SR)
        x[:n] *= ramp(n)[:, None]
        x[-n:] *= ramp(n, False)[:, None]
        name = (os.path.relpath(path, bundle) if path.startswith(bundle) else 'NASA ' + os.path.basename(path)) + (' (%+g semitones)' % semi if semi else '') + ' @%.0f s' % at
        b.bus[s:e] += x * (1 - 0.6 * far)
        b.send[s:e] += x.mean(axis=1) * far
        stem = np.zeros(b.n)
        stem[s:e] = (x ** 2).mean(axis=1)
        b.used.append(name)
        b.stems.append((name, stem))
        voices.append((b.name, os.path.basename(path)[:-4], at, (e - s) / SR, bed_lu - t['measure']((x * (1 - 0.6 * far)).copy())[0]))

    def tiled(path, semi, n):
        x = load(path, semi)
        edge = int(0.002 * SR)
        x[-edge:] *= ramp(edge, False)[:, None]
        x[:edge] *= ramp(edge)[:, None]
        return x[np.arange(n) % len(x)]

    def worn(y, seed=47):
        """A tape played too often: a slow warble (about 15 cents), a quicker flutter, soft saturation (as invasion_pieces)."""
        n = len(y)
        tt = np.arange(n, dtype=np.float64)
        rng = np.random.default_rng(seed)
        slow = 0.0055 * SR * (1 + np.sin(2 * np.pi * 0.23 * tt / SR + rng.uniform(0, 6)))
        flut = 0.0002 * SR * (1 + np.sin(2 * np.pi * 4.1 * tt / SR))
        src = np.clip(tt - slow - flut, 0, n - 1)
        z = np.stack([np.interp(src, tt, y[:, c]) for c in (0, 1)], axis=1)
        k = 2.4 / (np.abs(z).max() + 1e-9)
        return np.tanh(z * k) / k

    made = []

    # (1) "Lyttepost" (night): out at the dish at night, wondering. A sharp minor, free time, 2:44. The Pendulum ground (named
    # A sharp minor, measured on A: one up by tape) 0-164,
    # opening and closing / ABYSS' D sharp drone five semitones down (A sharp) 6-160 / the planet far 14-150 / the old SciFi
    # bed on A sharp far 40-130 / the Retrowave pad one up (A sharp minor) deep in the room 58-140 / the sub 20-150 /
    # Apollo 12 at 0:46 and Aurora 7 at 1:58, far
    b = Bed(164, 's47_amb_lyttepost')
    b.add(sci + 'Infinite_Pendulum_A#m.wav', -25, [(0, 164, 10, 16)], semi=1, lp=(500, 1800), move=[(0, .2), (60, .7), (110, .4), (164, .15)], sway=(1.3, 51, 0))
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -26, [(6, 160, 14, 18)], semi=-5, lp=900, sway=(1.8, 43, .3))
    b.add(planet + '07.wav', -31, [(14, 150, 14, 18)], lp=1300, far=.6)
    b.add(sci + 'Retro_SCI_FI_A#m.wav', -31, [(40, 130, 16, 18)], lp=1200, far=.55)
    b.add(rpad + 'Distant_Amin.wav', -31, [(58, 140, 18, 18)], semi=1, xf=PAD, lp=1300, far=.7)
    b.add(obas + 'D#_Void_08_4bars.wav', -30, [(20, 150, 14, 18)], semi=-5, xf=PAD, lp=110)
    radio(b, os.path.join(nasa, 'apollo12-all-weather.wav'), 46, 16)
    radio(b, os.path.join(nasa, 'mercury7-fireflies.wav'), 118, 17)
    made.append((night_highway(b, .0008, [], ceiling=-1.0)[0], 'night', 'free time', 'A# minor'))

    # (2) "Banen over oss" (night): the orbit over us. F minor, free time, 2:52. The Blind Orbit ground 0-172 / ABYSS' F sharp
    # drone one down 8-166 / the planet 0-172 far / the Retrowave arpeggio (Lunar, F minor, 100 BPM) closed to 1100 Hz and
    # nearly all room 50-124 / an ABYSS shadow far 96-160 / Mercury 6 at 0:34, a radio check from the Shooter set five
    # semitones down and murmured at 1:28, Apollo 12's long one at 2:12
    b = Bed(172, 's47_amb_banen_over_oss')
    b.add(sci + 'Blind_Orbit_Fm.wav', -25, [(0, 172, 10, 16)], lp=(500, 1700), move=[(0, .25), (70, .7), (130, .35), (172, .15)], sway=(1.2, 47, .2))
    b.add(opad + 'F#_Obsidian_24_8bars.wav', -26, [(8, 166, 14, 18)], semi=-1, lp=900, sway=(1.5, 59, 0))
    b.add(planet + '22.wav', -31, [(0, 172, 12, 18)], lp=1200, far=.55)
    b.add(rarp + 'Lunar_Fm.wav', -31, [(50, 124, 16, 16)], lock=True, lp=(600, 1100), move=[(50, 0), (90, 1), (124, .3)], far=.75)
    b.add(ofx + 'F#_Shadow_08_4bars.wav', -35, [(96, 160, 14, 16)], semi=-1, xf=PAD, lp=1100, far=.8)
    radio(b, os.path.join(nasa, 'mercury6-zero-g.wav'), 34, 16)
    radio(b, shooter + 'Radio_check_over.wav', 88, 19, far=.8, semi=-5, band=(450, 1500))
    radio(b, os.path.join(nasa, 'apollo12-cardiac-sim.wav'), 132, 17)
    made.append((night_highway(b, .0008, [], ceiling=-1.0)[0], 'night', 'free time', 'F minor'))

    # (3) "Noe i lufta" (eerie): something in the air. C minor, free time, 2:30. Two horror beds 0-150 and 30-140 / the
    # Crimson Dust ground 0-150 / the LV songstarter an octave down by tape (160 to 80 BPM, C minor) through a wall, its 808 a
    # heartbeat two rooms off, 52-108 / C minor braams far off at 0:38 and 1:52, an impact further at 1:12 / the techno clang far
    b = Bed(150, 's47_amb_noe_i_lufta')
    b.add(hor + '05.wav', -27, [(0, 150, 8, 14)], lp=1000)
    b.add(hor + '12.wav', -31, [(30, 140, 14, 16)], lp=800, far=.5)
    b.add(sci + 'Crimson_Dust_Cm.wav', -26, [(0, 150, 8, 16)], lp=(450, 1400), move=[(0, .2), (60, .6), (110, .8), (150, .2)])
    b.add(phonk + '160_Songstarter_LV_Cm.wav', -31, [(52, 108, 10, 12)], semi=-12, lock=True, lp=(180, 520), move=[(52, 0), (80, 1), (108, .4)], far=.6)
    hit(b, braam(3, 'Cm'), 38, -27, 1100, far=.8)
    hit(b, braam(7, 'Cm'), 112, -27, 1000, far=.8)
    hit(b, impact(11), 72, -31, 600, far=.75)
    hit(b, tfx + 'Electronic_Clang_C.wav', 90, -36, 1400, far=.85)
    made.append((night_highway(b, .0009, [], ceiling=-1.0)[0], 'eerie', 'free time', 'C minor'))

    # (4) "Kaldt signal" (eerie): colder. B minor, free time, 2:40. The Lost Ship ground 0-160 / ABYSS' G sharp minor pad three
    # up (B minor) 10-150 / horror beds 0-160 and 60-150 far / B minor braams at 0:30, 1:20 and 2:05, nearer than (3) / one
    # screamer seven semitones down, far, at 1:46 / the warp riser four down into the last braam / a deep impact under the first
    b = Bed(160, 's47_amb_kaldt_signal')
    b.add(sci + 'Lost_Ship_Bm.wav', -25, [(0, 160, 8, 16)], lp=(500, 1600), move=[(0, .3), (80, .8), (160, .2)], sway=(1.2, 41, 0))
    b.add(opad + 'G#m_Obsidian_33_8bars.wav', -27, [(10, 150, 14, 16)], semi=3, xf=PAD, lp=1000)
    b.add(hor + '17.wav', -30, [(0, 160, 6, 14)], lp=900, far=.4)
    b.add(hor + '28.wav', -32, [(60, 150, 16, 16)], lp=700, far=.6)
    for at, k in ((30, 2), (80, 6), (125, 10)):
        hit(b, braam(k, 'Bm'), at, -25, 1500, far=.55)
    hit(b, impact(3), 30, -28, 600, far=.5)
    hit(b, scream(14), 106, -33, 1300, far=.9, semi=-7)
    hit(b, tfx + 'Riser_Warp_D#.wav', 117, -34, 1500, far=.7, semi=-4)
    made.append((night_highway(b, .0009, [], ceiling=-1.0)[0], 'eerie', 'free time', 'B minor'))

    # (5) "Pust i mørket" (sneak): breathing in the dark. D sharp minor (the sneak pool's key), free time, 2:20. Low, without
    # pulse or radio, thin in 1-4 kHz for the steps and the breath: ABYSS' sub swelling as a breath every 6.5 s 0-140 / the
    # drone, its own slower breath 0-140 / a horror bed closed to 500 Hz 0-140 / the planet's darkest closed to 600 Hz 20-130 /
    # a second horror bed far and closed 50-120
    b = Bed(140, 's47_amb_pust_i_morket')
    b.add(obas + 'D#_Void_08_4bars.wav', -27, [(0, 140, 4, 14)], xf=PAD, lp=120, sway=(4.0, 6.5, 0))
    b.add(opad + 'D#_Obsidian_21_8bars.wav', -28, [(0, 140, 6, 14)], lp=500, sway=(2.5, 11, .4))
    b.add(hor + '26.wav', -29, [(0, 140, 6, 14)], lp=500)
    b.add(planet + '01.wav', -31, [(20, 130, 14, 16)], lp=600, far=.4)
    b.add(hor + '09.wav', -34, [(50, 120, 16, 16)], lp=700, far=.7)
    made.append((night_highway(b, .0008, [], ceiling=-1.0)[0], 'sneak', 'free time', 'D# minor'))

    # (6) "Gammel kassett" (anywhere): an old cassette. F minor (its relative A flat), 80 BPM, 2:36. The Lofi "Blackcurrant"
    # melody (80 BPM, A flat) worn, closed to 1400 Hz and half in the room 10-140 / the same backwards, further, 70-130 / the
    # Wild Hole ground (F minor) 0-156 / ABYSS' F sharp drone one down 6-150 / the Retrowave pad five up (F minor) far 30-120 /
    # the planet far 0-156
    b = Bed(156, 's47_amb_gammel_kassett')
    b.add(sci + 'Wild_Hole_Fm.wav', -26, [(0, 156, 8, 16)], lp=(500, 1400), move=[(0, .3), (60, .8), (120, .5), (156, .2)])
    b.add(opad + 'F#_Obsidian_26_8bars.wav', -27, [(6, 150, 12, 16)], semi=-1, lp=900)
    b.add(rpad + 'Horizon_Cmin.wav', -31, [(30, 120, 16, 16)], semi=5, xf=PAD, lp=1200, far=.6)
    b.add(planet + '18.wav', -32, [(0, 156, 12, 16)], lp=1100, far=.6)
    path = lofi + '80_Synth_Melody_Blackcurrant_Ab.wav'
    mel = worn(tiled(path, 0, b.n))
    put(b, mel[int(10 * SR):], os.path.relpath(path, bundle) + ' (worn)', -28, 10, 140, fin=8, fout=12, lp=1400, far=.5)
    put(b, mel[int(12 * SR):int(72 * SR)][::-1].copy(), os.path.relpath(path, bundle) + ' (worn, backwards)', -34, 70, 130, fin=12, fout=14, lp=1000, far=.85)
    made.append((night_highway(b, .0016, [], ceiling=-1.0)[0], 'anywhere', '80 BPM', 'F minor'))

    # (7) "Radiofyr" (drive): a radio beacon by the road. C minor, 100 BPM (the Retrowave kit), 64 bars = 2:34. The Atlas
    # ground 0-64 / the pulse bass 4-60, opening / the Cyber arpeggio 8-28 and 36-58, half closed / the Lunar pad 16-48 /
    # a soft kick 20-28 and 40-56 / the buried snare far 44-56 / a break of ground and pad 28-36, Aurora 7's radio in it, far
    bar = 2.4
    B = lambda *bars: tuple(round(v * bar, 3) for v in bars)
    b = Bed(64 * bar, 's47_amb_radiofyr')
    b.add(sci + 'Atlas_Cm.wav', -26, [B(0, 64, 3, 6)], lp=(600, 1800), move=[(0, .2), (B(32)[0], .7), (B(64)[0], .3)])
    b.add(os.path.join(rw, 'Bass Loops', 'FL_SKY_100_Bass_Synth_Pulse_Cm_Bas.wav'), -27, [B(4, 60, 4, 4)], lock=True, lp=(160, 700),
          move=[(B(4)[0], 0), (B(20)[0], .5), (B(44)[0], 1), (B(60)[0], .4)])
    b.add(rarp + 'Cyber_Cm.wav', -29, [B(8, 28, 3, 2), B(36, 58, 2, 4)], lock=True, lp=(700, 2400),
          move=[(0, 0), (B(24)[0], .6), (B(36)[0], .4), (B(50)[0], 1), (B(58)[0], .5)], far=.3)
    b.add(rpad + 'Lunar_Cmin.wav', -28, [B(16, 48, 4, 4)], xf=PAD, lp=2000, far=.3)
    b.add(os.path.join(rw, 'Drum Loops', 'Kicks', 'FL_SKY_100_Drum_Kick_Electronic.wav'), -31, [B(20, 28, 1, .5), B(40, 56, .5, 2)], lock=True, lp=170)
    b.add(os.path.join(rw, 'Drum Loops', 'Snares', 'FL_SKY_100_Drum_Snare_Burried.wav'), -35, [B(44, 56, 1, 2)], lock=True, lp=2000, far=.5)
    radio(b, os.path.join(nasa, 'mercury7-fireflies.wav'), B(30)[0], 16)
    made.append((night_highway(b, .0007, [], ceiling=-1.0)[0], 'drive', '100 BPM', 'C minor'))

    for piece, clip, at, secs, lu in voices:
        print('S47 music: AMBIENT2 radio %-26s %-34s at %5.1f s (%.1f s): %.1f LU under the bed' % (piece, clip, at, secs, lu))
    print('S47 music: AMBIENT2 hiss: 4-12 kHz under the whole (dB): whole file / worst 5 s / the quietest 5 s (level, its 4-12 kHz)')
    for staged, pool, tempo, key in made:
        h = retro_hiss(staged, [], np)
        lufs, peak, secs = loudness(staged)
        print('S47 music:   %-24s %-9s %-10s %-9s %5.1f s %6.1f LUFS %5.1f dBTP  hiss %5.1f / %5.1f  quiet %6.1f dBFS at %5.1f s, 4-12 kHz %6.1f dBFS' % (
            os.path.basename(staged)[:-4], pool, tempo, key, secs, lufs, peak, h['whole'], h['outside'], h['quiet_level'], h['quiet_at'], h['quiet_band']))
        if listen:
            retro_listen(staged, os.path.join(listen, os.path.basename(staged)[:-4] + '.mp3'), 0.0, secs, np)


_COSMIC = {}
# MUSIC-DEHISS (Tom, 15 November 2026: "en høy brusing på låtene ... er det ren støy?"). The hiss was Cosmic Ambient under the
# listening copies, not the mixes: it is filtered noise through one-pole filters, so its top is white (4-12 kHz 13.7 dB under
# its whole, spectral flatness -0.7 dB), and at -14 LU under the music it lifted 4-12 kHz in the copies by 7 to 26 dB and the
# floor of their quietest parts by 20 to 30 dB. Bus, room, tape, wow, compression, the radio and WIDE change it by 0.5 dB at
# most (each bypassed in turn). So the copies take Cosmic Ambient through a fourth-order low-pass here: its horizon and plasma
# stay, its dust goes. The game plays the same layer live (S47CosmicDSP.h) and wants the same cut (see the report).
COSMIC_LP = 1600.0


def listening_copy(staged, dst, start, secs, wide_amount, np, cosmic_lu=-14.0, cosmic_lp=COSMIC_LP):
    """An 80-90 s listening copy at -16 LUFS with what the game lays on the score: Cosmic Ambient low under it (its C++ preview,
    Tools/cosmic-ambient/preview.py, the first 60 s looped) and Sideband WIDE at a fixed, modest amount (Tools/sideband/s47dsp.py).
    The game does both live; the staged file has neither."""
    tools = os.path.dirname(HERE)
    sys.path.insert(0, os.path.join(tools, 'sideband'))
    import s47dsp as d
    if 'wav' not in _COSMIC:
        tmp = tempfile.mkdtemp(prefix='s47cosmic')
        out = os.path.join(tmp, 'cosmic.wav')
        r = run([sys.executable, os.path.join(tools, 'cosmic-ambient', 'preview.py'), '--output', out])
        _COSMIC['wav'] = out if r.returncode == 0 and os.path.isfile(out) else None
        if not _COSMIC['wav']:
            print('S47 music: Cosmic Ambient preview failed; listening copies without it: %s' % r.stderr.decode('utf-8', 'replace')[-300:])
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    x = d.load(staged, start, secs)
    n = len(x)
    y = x.copy()
    if _COSMIC['wav']:
        c = d.load(_COSMIC['wav'], 0, 60)
        fade = int(4 * d.SR)
        ramp = np.sin(np.linspace(0, np.pi / 2, fade)) ** 2
        period = len(c) - fade
        z = np.zeros((n + len(c), 2))
        for at in range(0, n, period):
            seg = c.copy()
            seg[:fade] *= np.sqrt(ramp)[:, None]
            seg[-fade:] *= np.sqrt(ramp[::-1])[:, None]
            z[at:at + len(c)] += seg
        z = z[:n]
        lx, lc = d.measure(x)[0], d.measure(z)[0]
        if cosmic_lp:
            # MUSIC-DEHISS: the level is set on the unfiltered layer, so its horizon and plasma stay where they were and only
            # the white top goes (the hiss Tom heard; see COSMIC_LP)
            from scipy.signal import butter, sosfilt
            z = sosfilt(butter(4, cosmic_lp, 'lowpass', fs=d.SR, output='sos'), z, axis=0)
        y = y + z * 10 ** ((lx + cosmic_lu - lc) / 20)
    y = d.wide(y, np.full(n, float(wide_amount)))
    edge_in, edge_out = int(0.6 * d.SR), int(2.5 * d.SR)
    y[:edge_in] *= np.linspace(0, 1, edge_in)[:, None]
    y[-edge_out:] *= np.linspace(1, 0, edge_out)[:, None] ** 2
    lufs, peak, _ = d.write_mp3(y, dst)
    print('S47 music: listening copy %-40s %5.1f s from %5.1f s  %5.1f LUFS  %5.1f dBTP  (Cosmic Ambient %s, WIDE %.2f)' % (
        os.path.basename(dst), secs, start, lufs, peak, '%+.0f LU' % cosmic_lu if _COSMIC['wav'] else 'off', wide_amount))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('what', choices=('free', 'own', 'mixes', 'quiet', 'stems', 'all', 'index', 'highway', 'highway2', 'sneak', 'retro', 'invasion', 'ambient2'))
    ap.add_argument('--content', default=os.path.join(PROJECT, 'Content'))
    ap.add_argument('--inbox', default=INBOX)
    ap.add_argument('--own', default=OWN)
    ap.add_argument('--bundle', default=BUNDLE)
    ap.add_argument('--previews')
    ap.add_argument('--adpcm', action='store_true', help='stems: transcode the staged PCM stems to IMA ADPCM (media/music/stems_adpcm)')
    ap.add_argument('--adpcm-check', action='store_true', help='stems: measure the ADPCM set against the PCM set')
    ap.add_argument('--report', help='--adpcm-check: write the table here (Markdown)')
    ap.add_argument('--ab', help='--adpcm-check: write A/B WAVs of the worst cases here')
    ap.add_argument('--jobs', type=int, default=8, help='--adpcm/--adpcm-check: processes')
    args = ap.parse_args()
    media = os.path.join(args.content, 'Audio', 'Raw', 'media')
    if not os.path.isdir(os.path.dirname(media)):
        sys.exit('S47 music: no %s (run Scripts/import-audio.sh first)' % os.path.dirname(media))
    if args.what in ('free', 'all'):
        free(media, args.inbox, args.previews)
    if args.what in ('own', 'all'):
        own(media, args.own, args.previews)
    if args.what in ('mixes', 'quiet', 'all', 'highway'):
        # (highway: --previews gets listening copies as highway2's, with Cosmic Ambient and WIDE, not the plain mix_ copies)
        highway = args.what == 'highway'
        mixes(media, args.bundle, None if highway else args.previews, first=args.what != 'quiet', highway_only=highway,
              listen=args.previews if highway else None)
    if args.what == 'highway2':
        # (listening copies of 85 s or so, not the whole pieces: --previews is where they go)
        mixes(media, args.bundle, None, highway2=True, listen=args.previews)
    if args.what == 'sneak':
        mixes(media, args.bundle, None, first=False, quiet=False, sneak=True, listen=args.previews)
    if args.what == 'retro':
        # (the four retro tests only; listening copies of 85 to 90 s without Cosmic Ambient and WIDE: --previews is where they go)
        mixes(media, args.bundle, None, first=False, quiet=False, retro_round=True, listen=args.previews)
    if args.what == 'invasion':
        # (the six INVASION pieces only; plain listening copies of the whole pieces: --previews is where they go)
        mixes(media, args.bundle, None, first=False, quiet=False, invasion=True, listen=args.previews)
    if args.what == 'ambient2':
        # (the seven AMBIENT2 pieces only; plain listening copies of the whole pieces: --previews is where they go)
        mixes(media, args.bundle, None, first=False, quiet=False, ambient2=True, listen=args.previews)
    if args.what == 'stems' and (args.adpcm or args.adpcm_check):
        # (the ADPCM set is made from the staged PCM set: nothing is rendered again, media.json is not touched)
        sys.path.insert(0, HERE)
        import stems_adpcm
        if args.adpcm:
            stems_adpcm.transcode(media, jobs=args.jobs)
        if args.adpcm_check:
            stems_adpcm.check(media, report=args.report, ab_dir=args.ab, jobs=args.jobs)
        return
    if args.what == 'stems':
        mixes(media, args.bundle, None, stems=True)
    index(media)


if __name__ == '__main__':
    main()
