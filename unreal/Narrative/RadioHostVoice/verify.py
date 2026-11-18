#!/usr/bin/env python3
"""Technical and ASR check of the 1420 host's takes: EveningShift/voice/verify.py over manifest.json.

Same checks as the Evening Shift pack and DaleVoice (48 kHz PCM16 mono, hash against generation.json,
peak <= -2 dBFS, active RMS within 3 dB of -20 dBFS, faded edges, speech not at the file edge,
faster-whisper ASR through VoiceStudio /transcribe, asr-review.json for accepted differences). ASR uses
the GPU: run it through session.py / q.py, never while Tom plays.

One difference in the word comparison: the host says years and the frequency the way radio does
("fourteen-twenty", "nineteen seventy-nine"), and the ASR writes them as digits (1420, 1979). Four-digit
numbers are read as two pairs here, a time like 2:05 as "two oh five", and "oh" in "two-oh-five" counts
the same as the ASR's 0. Nothing else in the comparison changes.

  python3 verify.py --voice radiohost_low --only NL_e01
  python3 verify.py                    # voice radiohost, every take
  python3 verify.py --no-asr           # format and level only (CPU)
  python3 verify.py --set town         # Earl in town: metadata in town/, files under RadioHostTownVoice/

Writes verification.json and takes.json in the voice's metadata folder (here for radiohost,
~/.cache/signal47-radiohost-voice/CANDIDATE/meta for auditions). takes.json files are relative to
Content/Audio, under RadioHostVoice/.
"""
from pathlib import Path
import importlib.util
import json
import re
import sys

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True

_spec = importlib.util.spec_from_file_location('signal47_radiohost_generate', HERE / 'generate.py')
host = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(host)          # takes --voice out of sys.argv
_spec_v = importlib.util.spec_from_file_location('signal47_existing_voice_verify', HERE.parent / 'EveningShift/voice/verify.py')
base = importlib.util.module_from_spec(_spec_v)
_spec_v.loader.exec_module(base)
base.HERE = host.base.HERE
base.HOME_DATA = host.HOME_DATA
base.cues = host.manifest_cues
_number_words = base.number_words


def number_words(n):
    if 1000 <= n <= 9999 and n % 100:          # 1420 -> fourteen twenty, 1979 -> nineteen seventy nine
        return _number_words(n // 100) + ' ' + _number_words(n % 100)
    if 1000 <= n <= 9999:                      # 1900 -> nineteen hundred
        return _number_words(n // 100) + ' hundred'
    if 100 <= n < 1000 and n % 100:            # 205 (a time) -> two oh five / two fifteen
        rest = n % 100
        return _number_words(n // 100) + (' oh ' + _number_words(rest) if rest < 10 else ' ' + _number_words(rest))
    return _number_words(n)


def tokens(text):
    text = re.sub(r'\b(\d{1,2})[:.](\d{2})\b', lambda m: m.group(1) + m.group(2), text)  # 2:05, 2.05 -> 205
    text = re.sub(r"\bo'clock\b", 'oclock', text, flags=re.I)
    words = base_tokens(text)
    return ['oh' if w in ('zero', 'o') else w for w in words]


base.number_words = number_words
base_tokens = base.tokens
base.tokens = tokens
transcribe, edit_distance = base.transcribe, base.edit_distance


def main():
    if '--no-asr' not in sys.argv:
        host.refuse_while_busy([])  # ASR is GPU work
    code = base.main()
    # The base names its own bank folder; the host's takes are their own bank.
    path = base.HERE / 'takes.json'
    if path.exists():
        takes = json.loads(path.read_text())
        for row in takes['takes'].values():
            row['file'] = host.SET['sync'] + '/' + row['file'].split('/', 1)[-1]
        takes['voice'] = host.VOICE
        base.atomic_json(path, takes)
    report_path = base.HERE / 'verification.json'
    if report_path.exists():
        report = json.loads(report_path.read_text())
        report.pop('alias', None)
        report['voice'] = host.VOICE
        if host.LINE_SET != 'radio':
            report['set'] = host.LINE_SET
        base.atomic_json(report_path, report)
    return code


if __name__ == '__main__':
    raise SystemExit(main())
