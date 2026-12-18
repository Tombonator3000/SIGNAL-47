#!/usr/bin/env python3
"""The recordings core/Audio.ts decodes into its AudioContext, written as WAVE files for the
game's own Web Audio (S47WebAudio.h, US47Audio::DecodeAll), with the tables it looks them up by.

  Content/Audio/Raw/sfx/<file>.wav        every sound in unreal/AudioSource/sfx (Audio.ts SOURCES: phoneRing,
                                          thudSoft, the steps, the aliens ..., named as Audio.ts names them)
  Content/Audio/Raw/character/<id>.wav    the character voices on the telephone and the CB (Audio.ts characterKeys):
                                          none since VOICE-OUT-3 (below); kept for a speaker's own future recordings
  Content/Audio/Raw/index.json            sources (web name -> file), character (voice -> text ->
                                          character:<id>, empty for now); texts normalised
                                          as readAloud.ts normalizeReadingText
  Content/Audio/Raw/media/{music,radio}/*.wav  the long recordings, seekable PCM16 for S47Media (and, kept as they are, the
                                          pieces Tools/music/build_music.py stages there: MUSIC-20261113)
  Content/Audio/Raw/voice/<bank>/*.wav    the voice banks read a clip at a time, decoded lazily by RadioVoice: the
                                          radio callers (radiocast) and the designed banks the narrative catalogs import
                                          (evening, horror, dale, radiohost, radiohost-town, townvoices)
  Content/Audio/Raw/voices.json           every voice bank's catalog (radiocast here; the narrative catalogs add theirs)
                                          with the asset each clip is imported as (/Game/Audio/Voice/<Bank>/v_<file>) and
                                          its raw file (raw: voice/<bank>/<file>.wav), for RecordedDialogue and RadioVoice
  Content/Audio/Raw/tv/                  left as it is: the TVs' programme sound (Scripts/prepare-tv.py)
  Content/Licensed/Raw/<name>.wav, index.json   the bought sounds (lic:<name>), when the private
                                          clone's sfx folder is there (--licensed, S47_LICENSED_SFX)

KINSKI-READ-OUT (Tom 9 November 2026): the web version's kinski bank (a clone of a real person's voice) is
not imported any more: no Raw/voice/kinski, no Raw/phone, no kinski entry in voices.json (also dropped from
an existing one with --recordings-only). Its files were moved to ~/.cache/signal47-kinski-retired.

VOICE-OUT-3 (Tom 9 November 2026, "Fjern bare bacall, price, lynch enn saa lenge"): the ensemble's voices
bacall (N. Vega), price (THE LINE) and lynch (the souvenir man) are clones of real people's voices and are
not imported any more: no Raw/character lines, none of their clips in voices.json's ensemble or in
Raw/voice/ensemble (also dropped from an existing voices.json and index.json with --recordings-only). Their
lines are text. The ensemble keeps stanton and stack. Their files were moved to ~/.cache/signal47-voices-retired.

VOICE-CLONES-20261122 (Tom 22 November 2026, A5: "sterling Stack og Stanton maa fjernes"): the Serling narrator's banks
(serling, serling-intro) and the ensemble's last two voices (stanton, the attendant; stack, the deputy), clones of real
people's voices, are gone from unreal/AudioSource and from the game. Their banks are never indexed or written, and an
existing voices.json, index.json and Raw/voice/<bank> folder lose them on any run. --prune-retired does only that and
nothing else (Scripts/package-linux.sh runs it before every cook, so a Content tree from before cannot ship them).

Content/Audio and Content/Licensed are ignored by Git. The WAVE files keep each recording's own
sample rate and channels (the context resamples, as decodeAudioData does). Needs ffmpeg.
WEB-OUT-20261118 (Tom 18 November 2026, "rydd bort nettutgaven"): the sources are no longer read from web/,
which is gone; the recordings the game uses were moved with their history to unreal/AudioSource
(sfx/, voice/<bank>/, music/, radio/; README.md there).
Usage: audio-raw.py [--source AUDIO_SOURCE] [--licensed LICENSED_SFX] [--content CONTENT_DIR] [--prune-retired]"""
import argparse
import importlib.util
import json
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = os.path.dirname(os.path.abspath(__file__))
D = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(D))
ap = argparse.ArgumentParser()
ap.add_argument('--source', default=os.path.join(ROOT, 'unreal', 'AudioSource'), help='unreal/AudioSource: sfx/, voice/<bank>/, music/, radio/')
# the bought sounds: the private SIGNAL-47-assets clone, outside Git (it stayed where it was cloned when web/ went)
ap.add_argument('--licensed', default=os.environ.get('S47_LICENSED_SFX', os.path.join(ROOT, 'web', 'src', 'assets', 'licensed', 'sfx')))
ap.add_argument('--content', default=os.path.join(D, 'Content'))
ap.add_argument('--recordings-only', action='store_true', help='refresh long media and the voice banks (ReadAloud\'s and RadioVoice\'s) without replacing existing sfx/phone/bought raw files')
ap.add_argument('--evening-only', action='store_true', help='validate and import only the EveningShift bank, preserving every other bank and raw file')
ap.add_argument('--evening-wav-dir', type=Path, help='approved original EveningShift WAVs; defaults to Content/Audio/EveningShift')
ap.add_argument('--prune-retired', action='store_true', help='only remove the retired voice banks (clones) from Raw/voice, voices.json and index.json, and stop')
args = ap.parse_args()
SOURCE = args.source
AUDIO = os.path.join(SOURCE, 'sfx')
VOICE = os.path.join(SOURCE, 'voice')
LICENSED = args.licensed
RAW = os.path.join(args.content, 'Audio', 'Raw')
LICRAW = os.path.join(args.content, 'Licensed', 'Raw')

# KINSKI-READ-OUT and VOICE-OUT-3: never imported, as a bank or as a voice inside one (the ensemble's bacall,
# price and lynch), and removed from an existing voices.json and index.json
# ARTBELL-OUT-20261118: the artbell and artbell-town banks (clones of a real radio host) are removed by Tom's decision
# VOICE-CLONES-20261122: the Serling narrator's banks, the ensemble (all of it was clones) and its stack and stanton
RETIRED_BANKS = ('kinski', 'bacall', 'price', 'lynch', 'artbell', 'artbell-town',
                 'serling', 'serling-intro', 'ensemble', 'stack', 'stanton')


def retired(name):
    return (name or '').lower() in RETIRED_BANKS


def drop_retired(voices):
    # no retired bank, and no clip of a retired voice in any bank (VOICE-OUT-3)
    for bank in [b for b in voices if retired(b)]:
        voices.pop(bank)
    for entry in voices.values():
        cat = entry.get('catalog') if isinstance(entry, dict) else None
        if isinstance(cat, dict) and isinstance(cat.get('clips'), list):
            cat['clips'] = [c for c in cat['clips'] if not retired(c.get('voice'))]
    return voices


def write_json(path, data, **kw):
    # atomically: a reader (the game, another script) never sees half a table
    tmp = path + '.tmp-%d' % os.getpid()
    with open(tmp, 'w', encoding='utf-8') as f:
        json.dump(data, f, ensure_ascii=False, indent=1, **kw)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)


def prune_retired():
    # VOICE-CLONES-20261122: a retired bank's raw folder, its voices.json entry (and a retired voice's clips in any bank) and a
    # retired voice's character lines in index.json go, whatever else this run does. Returns what went, for the log.
    gone = []
    voice_raw = os.path.join(RAW, 'voice')
    for name in sorted(os.listdir(voice_raw)) if os.path.isdir(voice_raw) else []:
        path = os.path.join(voice_raw, name)
        if retired(name) and os.path.isdir(path) and not os.path.islink(path):
            shutil.rmtree(path)
            gone.append('Raw/voice/' + name)
    voices_path = os.path.join(RAW, 'voices.json')
    if os.path.isfile(voices_path):
        voices = json.load(open(voices_path, encoding='utf-8'))
        before = json.dumps(voices, sort_keys=True)
        names = [b for b in voices if retired(b)]
        drop_retired(voices)
        if json.dumps(voices, sort_keys=True) != before:
            write_json(voices_path, voices)
            gone.append('voices.json (%s)' % (', '.join(names) or 'retired voices\' clips'))
    index_path = os.path.join(RAW, 'index.json')
    if os.path.isfile(index_path):
        index = json.load(open(index_path, encoding='utf-8'))
        character = index.get('character', {})
        lines = set()
        popped = [v for v in character if retired(v)]
        for voice in popped:
            lines |= set(character.pop(voice).values())
        if popped:
            for key in [k for k in index.get('sources', {}) if k in lines]:
                index['sources'].pop(key)
            write_json(index_path, index, sort_keys=True)
            gone.append('index.json (%s: %d character lines)' % (', '.join(popped), len(lines)))
    return gone


if args.prune_retired:
    went = prune_retired()
    print('S47: retired voice banks pruned: %s' % (', '.join(went) if went else 'none were there'))
    raise SystemExit(0)

# EveningShift is native narrative data, independent of the archived web banks.
# Preflight before any destructive refresh, and reuse the strict standalone catalog.
spec = importlib.util.spec_from_file_location('s47_evening_catalog', os.path.join(HERE, 'evening-voice-catalog.py'))
evening_catalog = importlib.util.module_from_spec(spec)
spec.loader.exec_module(evening_catalog)
evening_dir = args.evening_wav_dir or Path(args.content) / 'Audio/EveningShift'
dale_dir = Path(args.content) / 'Audio/DaleVoice'
evening_entry = None
if evening_dir.is_dir() or args.evening_only or args.evening_wav_dir:
    try:
        manifest_path = evening_catalog.DEFAULT_MANIFEST
        # Dale's cues are his own voice (DALE-STORY-SWAP): Content/Audio/DaleVoice and DaleVoice/takes.json
        evening_entry = evening_catalog.catalog(evening_catalog.read_json(manifest_path),
            evening_catalog.read_json(manifest_path.with_name('subtitles.json')), evening_dir,
            evening_catalog.read_json(evening_catalog.DEFAULT_TAKES), dale_dir,
            evening_catalog.read_json(evening_catalog.DEFAULT_DALE_TAKES))
    except (ValueError, OSError, KeyError, TypeError, evening_catalog.wave.Error) as exc:
        sys.exit('S47: EveningShift validation failed: %s' % exc)
def evening_counts():
    v = evening_entry['evening']['validation']
    return '%d supplied PCM WAVs (%d Dale), %d cues' % (v['unique_recording_count'], v['dale_recording_count'], v['cue_count'])


if args.evening_only:
    evening_catalog.import_bank(evening_entry, evening_dir, Path(RAW), dale_dir=dale_dir)
    print('S47: raw voice evening: %s; other banks preserved' % evening_counts())
    raise SystemExit(0)

# the voice banks and the folders their clips are imported to (import-audio.sh does the same). VOICE-CLONES-20261122: no
# serling, serling-intro or ensemble any more (RETIRED_BANKS above)
BANKS = [('radiocast', 'Radiocast')]
# the banks whose clips are also written as WAVE files, read one clip at a time (RadioVoice's)
RAW_BANKS = ('radiocast',)


def camel(base):
    # step_concrete0 -> stepConcrete0, thud_soft -> thudSoft, alien_voice -> alienVoice (Audio.ts's names)
    parts = base.split('_')
    return parts[0] + ''.join(p[:1].upper() + p[1:] for p in parts[1:])


def wav(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    r = subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', src, '-c:a', 'pcm_s16le', '-f', 'wav', dst], capture_output=True, text=True)
    if r.returncode != 0:
        print('S47: ffmpeg failed on %s: %s' % (src, r.stderr.strip()), file=sys.stderr)
        return False
    return True


if not args.recordings_only:
    # (Raw/tv is the TVs' programme sound from prepare-tv.py, and Raw/night Freeform's recorded night from
    # Tools/nightsounds, and Raw/cb the CB's chatter from Tools/cbsounds (CB-SOUND-20261115), not from AudioSource: they stay. So does Raw/media, MUSIC-20261113: beside AudioSource's music and radio,
    # written again below, it holds the pieces Tools/music/build_music.py stages from sources that are not in Git)
    for d in (RAW, LICRAW):
        for name in os.listdir(d) if os.path.isdir(d) else []:
            path = os.path.join(d, name)
            # (Raw/sound_design is Scripts/sound-workshop.py's staged bank and the cattle (BigSoundBank CC0): not rebuilt here, so it
            # stays. 15 Nov 2026 a full import removed it and the cows fell back to silence; restored from the d74 package.)
            if d == RAW and name in ('tv', 'night', 'media', 'cb', 'sound_design'):
                continue
            if os.path.isdir(path) and not os.path.islink(path):
                shutil.rmtree(path)
            else:
                os.remove(path)
    os.makedirs(RAW, exist_ok=True)
    index = {'sources': {}, 'character': {}}

    # the free sounds: everything in assets/audio (Audio.ts's SOURCES and the drive's engine loops)
    n = 0
    for name in sorted(os.listdir(AUDIO)):
        base, ext = os.path.splitext(name)
        if ext.lower() not in ('.mp3', '.wav', '.ogg') or not os.path.isfile(os.path.join(AUDIO, name)):
            continue
        if wav(os.path.join(AUDIO, name), os.path.join(RAW, 'sfx', base + '.wav')):
            index['sources'][camel(base)] = 'sfx/%s.wav' % base
            n += 1
    print('S47: raw sfx: %d' % n)

    # (KINSKI-READ-OUT: no telephone lines from the retired kinski bank; the 24 PHONE_TEXTS are captions
    # until they are recorded in the speakers' own voices)

    # (VOICE-OUT-3: no character voices on the line. The web version's were the ensemble's bacall for
    # N. Vega and price for THE LINE, both retired; her calls, CB words and room 6 are captions until the
    # speakers have recordings of their own, which index['character'] will hold)
    print('S47: raw character lines: 0 (bacall and price retired: VOICE-OUT-3)')

    write_json(os.path.join(RAW, 'index.json'), index, sort_keys=True)
else:
    # an existing index keeps its sources, without a retired voice's character lines and their files' entries
    index_path = os.path.join(RAW, 'index.json')
    if os.path.isfile(index_path):
        index = json.load(open(index_path, encoding='utf-8'))
        character = index.get('character', {})
        gone = set()
        for voice in [v for v in character if retired(v)]:
            gone |= set(character.pop(voice).values())
        if gone:
            for key in [k for k, v in index.get('sources', {}).items() if k in gone]:
                index['sources'].pop(key)
            write_json(index_path, index, sort_keys=True)
            print('S47: index.json: %d retired character lines dropped' % len(gone))


# every voice bank's catalog, with the asset each clip is imported as
os.makedirs(RAW, exist_ok=True)
voices_path = os.path.join(RAW, 'voices.json')
voices = drop_retired(json.load(open(voices_path, encoding='utf-8')) if args.recordings_only and os.path.isfile(voices_path) else {})
for bank, folder in BANKS:
    path = os.path.join(VOICE, bank, 'catalog.json')
    if not os.path.isfile(path):
        continue
    cat = json.load(open(path, encoding='utf-8'))
    cat['clips'] = [c for c in cat.get('clips', []) if not retired(c.get('voice'))]  # VOICE-OUT-3
    for clip in cat['clips']:
        clip['asset'] = 'v_' + os.path.splitext(clip['file'])[0]
        if bank in RAW_BANKS:
            clip['raw'] = 'voice/%s/%s.wav' % (bank, os.path.splitext(clip['file'])[0])
    voices[bank] = {'folder': '/Game/Audio/Voice/' + folder, 'catalog': cat}
write_json(voices_path, drop_retired(voices))
print('S47: voice banks indexed: %s' % ', '.join('%s %d' % (b, len(v['catalog'].get('clips', []))) for b, v in voices.items()))
# VOICE-CLONES-20261122: with --recordings-only the old Raw/voice folders stay; a retired bank's goes here as well
went = prune_retired()
if went:
    print('S47: retired voice banks pruned: %s' % ', '.join(went))

if evening_entry is not None:
    evening_catalog.import_bank(evening_entry, evening_dir, Path(RAW), voices, dale_dir=dale_dir)
    print('S47: raw voice evening: %s; measured hashes/timings verified' % evening_counts())

# DALE-STORY-SWAP-20261109: HorrorStory's bank "horror" (SC01 dispatch and Dale's own takes from DaleVoice,
# Narrative/HorrorStory/voice/catalog.py, which keeps every other bank as it is). Without this, a full refresh
# rebuilt voices.json without it and Story's horror lines lost their voice.
try:
    spec = importlib.util.spec_from_file_location('s47_horror_catalog', os.path.join(ROOT, 'unreal', 'Narrative', 'HorrorStory', 'voice', 'catalog.py'))
    horror_catalog = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(horror_catalog)
    horror_entry = horror_catalog.catalog(horror_catalog.generate.HOME_DATA)
    print('S47: raw voice horror: %d takes' % horror_catalog.import_raw(horror_entry, horror_catalog.generate.HOME_DATA, Path(RAW)))
    voices = json.load(open(os.path.join(RAW, 'voices.json'), encoding='utf-8'))
except (ValueError, OSError, KeyError, TypeError) as exc:
    print('S47: raw voice horror left out: %s' % exc, file=sys.stderr)

# DALE-WIRE-20261109: Dale's own Freeform takes as the "dale" bank (Narrative/DaleVoice/catalog.py, which keeps every other bank
# as it is). Until there are takes it is an empty bank, and the game keeps his lines as text with the walkie's own chatter.
try:
    spec = importlib.util.spec_from_file_location('s47_dale_catalog', os.path.join(ROOT, 'unreal', 'Narrative', 'DaleVoice', 'catalog.py'))
    dale_catalog = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(dale_catalog)
    print('S47: raw voice dale: %d takes' % dale_catalog.import_raw(dale_catalog.build(), Path(RAW)))
except (ValueError, OSError, KeyError, TypeError) as exc:
    print('S47: raw voice dale left out: %s' % exc, file=sys.stderr)

# RADIOHOST-20261117: the 1420 host's own designed voice as the "radiohost" bank (Narrative/RadioHostVoice/catalog.py, which
# keeps every other bank as it is). FS47Radio's HostBank reads it; no clone bank exists any more.
# Until there are takes it is an empty bank, and the host's lines stay text with the station's chatter.
try:
    spec = importlib.util.spec_from_file_location('s47_radiohost_catalog', os.path.join(ROOT, 'unreal', 'Narrative', 'RadioHostVoice', 'catalog.py'))
    radiohost_catalog = importlib.util.module_from_spec(spec)
    sys.modules.pop('paths', None)  # each catalog has its own paths.py next to it
    spec.loader.exec_module(radiohost_catalog)
    print('S47: raw voice radiohost: %d takes' % radiohost_catalog.import_raw(radiohost_catalog.build(), Path(RAW)))
except (ValueError, OSError, KeyError, TypeError, ImportError) as exc:
    print('S47: raw voice radiohost left out: %s' % exc, file=sys.stderr)
# EARL-TOWN-20261118: Earl met in town, the same designed voice, as the "radiohost-town" bank (catalog.py --set town).
# FS47EarlDialogue (kind earl) reads it; a reply without takes stays text.
try:
    print('S47: raw voice radiohost-town: %d takes' % radiohost_catalog.import_raw(radiohost_catalog.build(which='town'), Path(RAW)))
except (ValueError, OSError, KeyError, TypeError, NameError) as exc:
    print('S47: raw voice radiohost-town left out: %s' % exc, file=sys.stderr)
# VOICE-DESIGNED-20261123: the Caliche townsfolk's own designed voices (deputy, attendant, the woman at the laundromat, the
# souvenir man) as the "townvoices" bank (Narrative/TownVoices/catalog.py, which keeps every other bank as it is).
# FS47NpcDialogue (kind ensemble) reads it by role and text; a reply without every take stays text. Never the retired clones.
try:
    spec = importlib.util.spec_from_file_location('s47_townvoices_catalog', os.path.join(ROOT, 'unreal', 'Narrative', 'TownVoices', 'catalog.py'))
    town_catalog = importlib.util.module_from_spec(spec)
    sys.modules.pop('paths', None)  # RadioHostVoice/paths.py is cached under the same name
    spec.loader.exec_module(town_catalog)
    print('S47: raw voice townvoices: %d takes' % town_catalog.import_raw(town_catalog.build(), Path(RAW)))
except (ValueError, OSError, KeyError, TypeError, ImportError) as exc:
    print('S47: raw voice townvoices left out: %s' % exc, file=sys.stderr)

# core/radioVoice.ts and core/readAloud.ts decode only the selected clips, so keep the banks outside
# index.sources. This lets their LRUs (24 buffers / 24 MiB, 4 buffers / 32 MiB) work without US47Audio
# preloading a whole bank (Serling's is some 1500 clips and an hour and a half).
# (some 3000 files: the ffmpeg runs go side by side)
with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
    for bank in RAW_BANKS:
        cat = voices.get(bank, {}).get('catalog', {})
        jobs = []
        for clip in cat.get('clips', []):
            src = os.path.join(VOICE, bank, clip['file'])
            if os.path.isfile(src):
                jobs.append(pool.submit(wav, src, os.path.join(RAW, clip['raw'])))
        n = sum(1 for j in jobs if j.result())
        print('S47: raw voice %s: %d' % (bank, n))

# core/score.ts and core/radio.ts use long HTMLAudioElements. Keep each recording's own
# sample rate/channels; S47Media reads PCM16 in bounded chunks and resamples in the graph.
media = {}
for group in ('music', 'radio'):
    srcdir = os.path.join(SOURCE, group)
    count = 0
    if os.path.isdir(srcdir):
        for name in sorted(os.listdir(srcdir)):
            base, ext = os.path.splitext(name)
            if ext.lower() not in ('.mp3', '.wav', '.ogg'):
                continue
            rel = 'media/%s/%s.wav' % (group, base)
            if wav(os.path.join(srcdir, name), os.path.join(RAW, rel)):
                media[group + '/' + name] = rel
                count += 1
    print('S47: raw media %s: %d' % (group, count))
    # MUSIC-20261113: the staged pieces beside them (Tools/music/build_music.py) keep their rows
    staged = os.path.join(RAW, 'media', group)
    for name in sorted(os.listdir(staged)) if os.path.isdir(staged) else []:
        base, ext = os.path.splitext(name)
        # (AUDIO-SIZE-20261119: or its Ogg, Tools/music/media_ogg.py, with the WAVE put aside)
        if ext.lower() in ('.wav', '.ogg') and not any(k.startswith(group + '/' + base + '.') for k in media):
            media['%s/%s.mp3' % (group, base)] = 'media/%s/%s%s' % (group, base, ext.lower())
with open(os.path.join(RAW, 'media.json'), 'w', encoding='utf-8') as f:
    json.dump(media, f, ensure_ascii=False, indent=1, sort_keys=True)

# the bought sounds, when the private clone is there
if not args.recordings_only and os.path.isdir(LICENSED):
    lic = {'sources': {}}
    for name in sorted(os.listdir(LICENSED)):
        base, ext = os.path.splitext(name)
        if ext.lower() not in ('.mp3', '.wav', '.ogg'):
            continue
        if wav(os.path.join(LICENSED, name), os.path.join(LICRAW, base + '.wav')):
            lic['sources']['lic:' + base] = base + '.wav'
    with open(os.path.join(LICRAW, 'index.json'), 'w', encoding='utf-8') as f:
        json.dump(lic, f, ensure_ascii=False, indent=1, sort_keys=True)
    print('S47: raw bought sounds: %d' % len(lic['sources']))
elif not args.recordings_only:
    print('S47: no %s: the bought sounds are left out (the game sounds as it does without them)' % LICENSED)
