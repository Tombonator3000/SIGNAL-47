#!/usr/bin/env python3
"""Collect every line the 1420 AM host (Earl, the Night Line) speaks in Freeform into manifest.json.

Sources, read as text (nothing is compiled or run), all under unreal/Signal47/Source/Signal47/Private:
  S47NightLine.cpp   Freeform's hourly programme: Earl between the records (EARL, EARL_MILD, EARL_CLOUD), his
                     answers to the callers (SLEEPLESS, STRANGE_HINT, STRANGE_GLIMPSE, STRANGE_FULL, TONIGHT), QUIET,
                     the sponsors (ADS) and the station breaks (STATION_IDS),
                     Host(...) and Line(..., "host") literals, and the hour's station calls with the time in them.
  S47Radio.cpp       BOY_CALL and SIGN_OFF_SEQ (both play in Freeform too). NIGHT_LINE and EVENING_LINE are
                     Story's own loops (no Story mode, Tom 16 November): listed as pack story, not generated.
  S47BigNight.cpp    Earl's answer to the big night's caller (FWords::Earl) and RadioHost while it is up.
  S47RadioTips.cpp   Earl's answers to the AM callers (AmCalls), the call-back answers, and the tip read on air.
  Content/Director   director lines with who "radio" (FS47Station::CutIn as the host).
  S47Caliche.cpp     EARL-TOWN-20261118: Earl met in town, at the 1420 door (person "host", speaker EARL; FS47EarlDialogue,
                     kind earl). Pack town, channel room: its own bank radiohost-town in the same voice (generate.py --set town).

Each entry: id, text, source (repo path:line), channel radio, pack, kind and status:
  voice      fixed text: generate.py makes one take for it.
  alias      the same words as an earlier entry: the game finds that take by its text.
  template   text with runtime parts ({place}, {day}, {artist}, Printf ...): text only in the game, see variables.
  story      Story's own loop, not reachable in Freeform: not generated.
  time_part / time_frame
             the time bank: hours, minutes and the fixed words around {time} in the station calls, so that
             FS47RadioVoice::Resolve can put a call together for any minute (as the old bank did).

  python3 build_manifest.py           # write manifest.json and print the statistics
  python3 build_manifest.py --check   # fail if manifest.json is out of date
"""
from pathlib import Path
import argparse
import collections
import json
import re
import sys

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent.parent
CPP = REPO / 'unreal/Signal47/Source/Signal47/Private'
DIRECTOR = REPO / 'unreal/Signal47/Content/Director'
LIT = r'"((?:[^"\\]|\\.)*)"'
CALLER = ('woman', 'man', 'old', 'boy', 'news')


def rel(path):
    return str(Path(path).resolve().relative_to(REPO))


def unescape(text):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), text)


def clean(text):
    """As FS47RadioVoice::Clean keeps a text: whitespace made single."""
    return ' '.join(text.split())


def placeholders(text):
    return sorted(set(re.findall(r'\{(\w+)\}', text)) | {m for m in ('%s', '%d') if m in text})


class Out:
    def __init__(self):
        self.lines, self.seen = [], {}

    def add(self, line_id, text, path, number, kind, pack='freeform', status=None, variables=None, note=None):
        text = unescape(text)
        status = status or ('template' if placeholders(text) else 'voice')
        entry = {'id': line_id, 'text': text, 'source': f'{rel(path)}:{number}', 'channel': 'radio', 'pack': pack,
                 'kind': kind, 'status': status}
        if status == 'template':
            entry['variables'] = variables or placeholders(text)
        if note:
            entry['note'] = note
        if status == 'voice':
            key = (pack, clean(text))  # each pack is its own bank: an alias only within one
            if key in self.seen:
                entry['status'] = 'alias'
                entry['alias_of'] = self.seen[key]
            else:
                self.seen[key] = line_id
        if any(l['id'] == line_id for l in self.lines):
            raise SystemExit(f'duplicate id {line_id}')
        self.lines.append(entry)


def numbered(path):
    return list(enumerate(path.read_text(encoding='utf-8').splitlines(), 1))


def literals(segment):
    return [unescape(m.group(1)) for m in re.finditer(r'TEXT\(' + LIT + r'\)', segment)]


# ------------------------------------------------------------------ S47NightLine.cpp
def night_line(out):
    path = CPP / 'S47NightLine.cpp'
    rows = numbered(path)
    table = None
    piece = re.compile(r'\{TEXT\("([A-Za-z0-9_]+)"\)((?:,TEXT\("(?:host|woman|man|old|boy)"\),TEXT\(' + LIT + r'\))+)\}')
    for number, line in rows:
        m = re.match(r'\s*const FPiece (\w+)', line)
        if m:
            table = m.group(1)
        for p in piece.finditer(line):
            parts = re.findall(r'TEXT\("(host|woman|man|old|boy)"\),TEXT\(' + LIT + r'\)', p.group(2))
            hosts = [i for i, (who, _) in enumerate(parts) if who == 'host']
            for k, i in enumerate(hosts, 1):
                suffix = '' if len(parts) == 1 else ('_host' if len(hosts) == 1 else f'_host{k}')
                kind = 'between_records' if table in ('EARL', 'EARL_MILD', 'EARL_CLOUD') else 'answer_' + (table or '').lower()
                out.add(f'NL_{p.group(1)}{suffix}', parts[i][1], path, number, kind)
    text = path.read_text(encoding='utf-8')
    line_of = lambda offset: text.count('\n', 0, offset) + 1

    def array(name):
        m = re.search(r'const TCHAR\* const ' + name + r'\[\]=\{(.*?)\};', text, re.S)
        return [(line_of(m.start(1) + t.start()), unescape(t.group(1))) for t in re.finditer(r'TEXT\(' + LIT + r'\)', m.group(1))]

    for n, (number, said) in enumerate(array('QUIET')):
        out.add(f'NL_qt{n}', said, path, number, 'quiet')
    # RADIO-CONTENT-20261118: the sponsors' cards and the station breaks without a time (fixed text: one take each).
    for name, prefix, kind in (('ADS', 'ad', 'sponsor'), ('STATION_IDS', 'sid', 'station_id')):
        for n, (number, said) in enumerate(array(name)):
            out.add(f'NL_{prefix}{n:02d}', said, path, number, kind)
    for m in re.finditer(r'\bHost\(TEXT\("(\w+)"\),TEXT\(' + LIT + r'\)\)', text):
        out.add(f'NL_{m.group(1)}', m.group(2), path, line_of(m.start()), 'host')
    for m in re.finditer(r'\bLine\(TEXT\(' + LIT + r'\),TEXT\("host"\)\)', text):
        out.add('NL_rd_trust', m.group(1), path, line_of(m.start()), 'road_trust')
    m = re.search(r'Call\.Lines\.Add\(FS47RadioLine\(TEXT\(' + LIT + r'\),TEXT\("host"\)\)\)', text)
    out.add('NL_op_rec', m.group(1), path, line_of(m.start()), 'station_call')
    # Templates: said with runtime parts. Not generated; the game shows them as text (or, for {time}, the time bank).
    for name, kind, variables in (('CALLS', 'station_call', ['time']), ('INTROS', 'record_intro', ['artist', 'title']),
                                  ('NOTICES', 'notice', ['day']), ('ROAD_HEAD', 'road', ['road', 'condition'])):
        for n, (number, said) in enumerate(array(name)):
            out.add(f'NL_{name.lower()}{n}', said, path, number, kind, status='template', variables=variables)
    m = re.search(r'HostAt\(TEXT\("op_on"\),TEXT\(' + LIT + r'\)\)', text)
    out.add('NL_op_on', m.group(1), path, line_of(m.start()), 'station_call', status='template', variables=['time'])
    out.add('NL_op_rec_time', "It's {time} in Caliche.", path, line_of(text.index('FString(TEXT("It\'s "))+SafeTime(C)')),
            'station_call', status='template', variables=['time'])
    for name, var in (('Big', 'where'), ('Tip', 'place')):
        m = re.search(r'static const TCHAR\* const ' + name + r'\[\]=\{(.*?)\};', text, re.S)
        for n, t in enumerate(re.finditer(r'TEXT\(' + LIT + r'\)', m.group(1))):
            out.add(f'NL_rx_{name.lower()}{n}', t.group(1), path, line_of(m.start(1) + t.start()), 'last_nights', status='template', variables=[var])
    for rid in ('rx_land', 'rx_burst', 'rx_dark'):
        m = re.search(r'Host\(TEXT\("' + rid + r'"\),FString::Printf\(TEXT\(' + LIT + r'\)', text)
        out.add(f'NL_{rid}', m.group(1), path, line_of(m.start()), 'last_nights', status='template', variables=['way', 'when'])
    m = re.search(r'FItem Weather\(|Socorro County weather', text)
    out.add('NL_weather', 'Socorro County weather. Tonight {sky}, low around {low}. {wind}', path, line_of(m.start()), 'weather',
            status='template', variables=['sky', 'low', 'wind', 'now', 'tomorrow'], note='built from the day\'s weather (Weather in S47NightLine.cpp)')


# ------------------------------------------------------------------ S47Radio.cpp
def radio(out):
    path = CPP / 'S47Radio.cpp'
    function, counts = None, collections.Counter()
    for number, line in numbered(path):
        m = re.match(r'TArray<TSharedPtr<FS47RadioSeg>> (\w+)\(\)', line)
        if m:
            function = m.group(1)
        if line.startswith('}'):
            function = None
            continue
        if function is None or not re.search(r'TEXT\("host"\)', line):
            continue
        pack = 'story' if function in ('NIGHT_LINE', 'EVENING_LINE') else 'freeform'
        for t in re.finditer(r'FS47RadioLine\(TEXT\(' + LIT + r'\), TEXT\("host"\)\)', line):
            counts[function] += 1
            out.add(f'RA_{function.lower()}_{counts[function]}', t.group(1), path, number, function.lower(), pack=pack,
                    status='story' if pack == 'story' else None)
        if 'SayTime' in line:
            counts[function] += 1
            out.add(f'RA_{function.lower()}_{counts[function]}', '{time} (spoken)', path, number, function.lower(), pack=pack,
                    status='story' if pack == 'story' else 'template', variables=['time'])


# ------------------------------------------------------------------ S47BigNight.cpp
def big_night(out):
    path = CPP / 'S47BigNight.cpp'
    text = path.read_text(encoding='utf-8')
    line_of = lambda offset: text.count('\n', 0, offset) + 1
    start = text.index('const FWords Words[]={')
    end = text.index('static_assert(UE_ARRAY_COUNT(Words)', start)
    entries = re.split(r'\n  \{(?=TEXT\()', text[start:end])[1:]
    offset = start
    for n, entry in enumerate(entries):
        at = text.index(entry, offset)
        offset = at + len(entry)
        found = list(re.finditer(r'TEXT\(' + LIT + r'\)', entry))
        earl = found[4]  # FWords: Seen, DaleLine, Caller, Voice, Earl
        out.add(f'BN_earl{n}', earl.group(1), path, line_of(at + earl.start()), 'big_night_answer')
    m = re.search(r'RadioHost=TEXT\(' + LIT + r'\)', text)
    out.add('BN_radio_host', m.group(1), path, line_of(m.start()), 'big_night_live')


# ------------------------------------------------------------------ S47RadioTips.cpp
def radio_tips(out):
    path = CPP / 'S47RadioTips.cpp'
    text = path.read_text(encoding='utf-8')
    line_of = lambda offset: text.count('\n', 0, offset) + 1
    start = text.index('FS47RadioTips::AmCalls()')
    end = text.index('\n };', start)
    row = re.compile(r'\{TEXT\("(am\d+)"\),TEXT\("\w+"\),TEXT\(' + LIT + r'\),(?:TEXT\(' + LIT + r'\)|nullptr)')
    for m in row.finditer(text, start, end):
        if m.group(3) is not None:
            out.add(f'AM_{m.group(1)}', m.group(3), path, line_of(m.start()), 'am_call_answer')
    m = re.search(r'static const TCHAR\* const Answers\[\]=\{(.*?)\};', text, re.S)
    for n, t in enumerate(re.finditer(r'TEXT\(' + LIT + r'\)', m.group(1))):
        out.add(f'AM_callback{n}', t.group(1), path, line_of(m.start(1) + t.start()), 'tip_callback_answer')
    m = re.search(r'OutAnswer=TEXT\(' + LIT + r'\);', text)
    out.add('AM_callback_nothing', m.group(1), path, line_of(m.start()), 'tip_callback_answer')
    m = re.search(r'FS47RadioTips::OnAirLine.*?Printf\(TEXT\(' + LIT + r'\)', text, re.S)
    out.add('AM_tip_on_air', m.group(1), path, line_of(m.start(1)), 'tip_on_air', status='template', variables=['place'])


# ------------------------------------------------------------------ Content/Director
def director(out):
    count = collections.Counter()
    for path in sorted(DIRECTOR.rglob('*.json')):
        rows = path.read_text(encoding='utf-8').splitlines()

        def walk(value):
            if isinstance(value, dict):
                if value.get('who') == 'radio' and value.get('do') == 'line' and isinstance(value.get('text'), str):
                    yield value['text']
                for v in value.values():
                    yield from walk(v)
            elif isinstance(value, list):
                for v in value:
                    yield from walk(v)

        for said in walk(json.loads(path.read_text(encoding='utf-8'))):
            literal = json.dumps(said, ensure_ascii=False)[1:-1]
            number = next((n for n, r in enumerate(rows, 1) if literal in r), 0)
            count[path.stem] += 1
            out.add(f'DR_{re.sub(r"[^A-Za-z0-9]", "_", path.stem)}_{count[path.stem]}', said, path, number, 'director_cut_in')


# ------------------------------------------------------------------ S47Caliche.cpp (Earl in town)
def town(out):
    """Every EARL line of the person "host" in FS47Caliche: the first and later greeting and each topic, in order."""
    path = CPP / 'S47Caliche.cpp'
    rows = numbered(path)
    start = next(n for n, l in rows if 'P.Id = TEXT("host")' in l)
    end = next(n for n, l in rows if n > start and 'Out.Add(MoveTemp(P));' in l)
    earl = re.compile(r'\{ TEXT\("EARL"\), TEXT\(' + LIT + r'\) \}')
    for number, line in rows[start - 1:end]:
        topic = re.search(r'T\.Id = TEXT\("(\w+)"\)', line)
        part = topic.group(1) if topic else 'first' if 'P.First' in line else 'again' if 'P.Again' in line else None
        said = [m.group(1) for m in earl.finditer(line)]
        if said and part is None:
            raise SystemExit(f'S47Caliche.cpp:{number}: an EARL line outside a greeting or topic')
        for k, text in enumerate(said, 1):
            out.add(f'TW_{part}' + (f'_{k}' if len(said) > 1 else ''), text, path, number, 'town_' + part, pack='town')
    for entry in out.lines:
        if entry['pack'] == 'town':
            entry['channel'] = 'room'
    if not any(l['pack'] == 'town' for l in out.lines):
        raise SystemExit('S47Caliche.cpp: no EARL line found for the person host')


# ------------------------------------------------------------------ the time bank
ONES = 'zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split()
TENS = ['', '', 'twenty', 'thirty', 'forty', 'fifty']


def minute_words(m):
    """The minute as S47Radio::SayTime says it, split the way FS47RadioVoice::Resolve joins it (hour, then '-' before 1-9, else ' ')."""
    if m == 0:
        return "o'clock"
    if m < 10:
        return 'oh-' + ONES[m]
    return ONES[m] if m < 20 else TENS[m // 10] + ('-' + ONES[m % 10] if m % 10 else '')


def time_bank(out):
    """Hours one to twelve, minutes 0 to 59 (47 is never said: SafeTime skips it), and the frames of the station calls.
    Template ids are the station-call entries; before/after are the frame clips."""
    path = CPP / 'S47NightLine.cpp'
    number = next(n for n, l in numbered(CPP / 'S47Radio.cpp') if 'FString S47Radio::SayTime' in l)
    for h in range(1, 13):
        out.add(f'TB_h{h:02d}', ONES[h], CPP / 'S47Radio.cpp', number, 'time_hour', status='time_part')
    for m in range(60):
        if m == 47:
            continue
        out.add(f'TB_m{m:02d}', minute_words(m), CPP / 'S47Radio.cpp', number, 'time_minute', status='time_part')
    frames = []
    for entry in [l for l in out.lines if l['status'] == 'template' and l.get('variables') == ['time'] and l['pack'] == 'freeform'
                  and '{' in l['text'] and l['id'].startswith('NL_')]:
        said = entry['text']
        cap = '{Time}' in said
        prefix, suffix = re.split(r'\{[Tt]ime\}', said)
        before, after = prefix.strip(), suffix.strip()
        ids = {}
        for side, words in (('before', before), ('after', after)):
            if re.search(r'[A-Za-z]', words):
                said = words.lstrip(',. ') if side == 'after' else words
                same = next((l['id'] for l in out.lines if l['status'] == 'time_frame' and l['text'] == said), None)
                fid = same or f'TF_{entry["id"][3:]}_{side}'
                if not same:  # one clip per frame text: the bank is looked up by text
                    out.add(fid, said, CPP / 'S47NightLine.cpp', int(entry['source'].rsplit(':', 1)[1]), 'time_frame', status='time_frame')
                ids[side] = fid
        frames.append({'id': entry['id'], 'prefix': prefix, 'suffix': suffix, 'capitalize': cap,
                       'before': ids.get('before'), 'after': ids.get('after'), 'source': entry['source']})
    return frames


def build():
    out = Out()
    night_line(out)
    radio(out)
    big_night(out)
    radio_tips(out)
    director(out)
    templates = time_bank(out)
    town(out)
    stats = collections.Counter(l['status'] for l in out.lines if l['pack'] != 'town')
    town_stats = collections.Counter(l['status'] for l in out.lines if l['pack'] == 'town')
    return {'version': 1,
            'note_nb': 'Laget av build_manifest.py fra kildene. Alle replikker 1420-verten (Earl, Night Line) sier i Freeform, '
                       'og (pakken town) Earls replikker når man møter ham i byen. '
                       'Kjør --check etter tekstendringer.',
            'character': 'Earl, the fictional late-night host of the Night Line on 1420 AM, Caliche, New Mexico (1986)',
            'statistics': dict(sorted(stats.items())),
            'statistics_town': dict(sorted(town_stats.items())),
            'lines': out.lines,
            'time_templates': templates}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    manifest = build()
    text = json.dumps(manifest, ensure_ascii=False, indent=1) + '\n'
    target = HERE / 'manifest.json'
    if args.check:
        if not target.exists() or target.read_text(encoding='utf-8') != text:
            print('manifest.json is out of date: run build_manifest.py', file=sys.stderr)
            return 1
        print('manifest.json up to date:', manifest['statistics'])
        return 0
    target.write_text(text, encoding='utf-8')
    print(json.dumps(manifest['statistics']), json.dumps({'town': manifest['statistics_town']}))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
