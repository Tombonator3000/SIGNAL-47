# The free models' credits, from both CREDITS.txt in ~/Assets/signal47-free (CC BY 4.0 asks for title,
# author, licence and link), written twice:
#   Source/Signal47/Private/S47FreeCredits.inl   the rows SS47Ending::CreditsRows rolls at the end
#   CREDITS.txt                                  everything credited, with links; package-linux.sh puts
#                                                it beside the game
# Run by import_free.sh; the two files are committed (the roll must not depend on ignored content).
# CREDITS.txt also holds blocks that other tools and hand edits keep (the Freeform terrain textures, the moon, the
# Sierra Motor Court, the music and sounds...): this script rewrites only its own blocks (own_blocks) in place and
# keeps every other line byte for byte. It used to write the whole file and drop them (88 lines, 23 November).
# Usage: python3 -I credits.py           writes S47FreeCredits.inl and its own blocks of CREDITS.txt
#        python3 -I credits.py --check   the same update on a copy of CREDITS.txt in a temporary folder: line counts
#                                        before and after, every other line kept; writes nothing in the project
import difflib
import os
import shutil
import sys
import json
import re
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gltf_prep  # noqa: E402  (read_credits only; -I leaves the script's folder out of the path)

PROJECT = os.path.normpath(os.path.join(HERE, '..', '..'))
LIMINAL = 'Vintage Liminal Props Pack (Superhive), Standard License'
# CC BY models prepared outside this pipeline (their own Blender script), credited with the others, marked as modified.
EXTRA_BY = [
	# Tools/mailjeep: the carrier's postal jeep (decal, plates and badges removed, repainted, wheels split, a roof light added)
	{'title': 'FREE 1950s American Postal van (based on Jeep)', 'author': 'Libau Media', 'licence': 'CC BY 4.0',
	 'link': 'https://sketchfab.com/3d-models/free-1950s-american-postal-van-based-on-jeep-10fccc5140d84ec89575a2af5d8c3294',
	 'source': 'sketchfab', 'modified': True},
]


def cpp(s):
	out = []
	for ch in s:
		if ch in '"\\':
			out.append('\\' + ch)
		elif ord(ch) > 126:
			out.append('\\u%04x' % ord(ch))
		else:
			out.append(ch)
	return 'TEXT("%s")' % ''.join(out)


def read_sources():
	"""Everything both files are made from: the free models' credits, the sky photograph, the Fab packs, the space radio."""
	c = gltf_prep.read_credits()
	by = sorted([v for v in c.values() if v['source'] == 'sketchfab'] + EXTRA_BY, key=lambda v: (v['author'].lower(), v['title'].lower()))
	cc0 = sorted((v for v in c.values() if v['source'] == 'polyhaven'), key=lambda v: v['title'].lower())
	with open(os.path.join(PROJECT, 'Tools', 'sky', 'puresky', 'source.json'), encoding='utf-8') as source:
		sky = json.load(source)
	sky_credit = '"%s" by %s, CC0, %s' % (sky['title'], ' / '.join(sky['authors']), sky['source'])
	# Public provenance contains names/links only; licensed model/texture bytes stay private.
	with open(os.path.join(PROJECT, 'Tools', 'routenature', 'provenance.json'), encoding='utf-8') as source:
		route_packs = json.load(source)['source_packs']
	route_credits = ['"%s" by %s%s' % (pack['title'], pack['publisher'],
		' (including Quixel Megascans)' if key == 'oldwest' else '')
		for key, pack in route_packs.items()]
	# Keep recording links when model imports regenerate the combined credits.
	with open(os.path.join(PROJECT, 'Tools', 'sound-workshop', 'space-radio-credits.txt'), encoding='utf-8') as audio:
		radio = audio.read().strip()
	return by, cc0, sky_credit, route_packs, route_credits, radio


def inl_text(by, cc0, sky_credit, route_credits):
	# Keep the four existing model-credit rows: Ending preserves its conditional
	# SFX row and original roll order. New licensed packs join the licensed row;
	# sky photography joins the CC0 row, with its own explicit label.
	# One model per line ("Title" by Author); links remain in CREDITS.txt.
	by_lines = ['"%s" by %s%s' % (v['title'], v['author'], ' (modified)' if v.get('modified') else '') for v in by]
	rows = [
		('3D models', LIMINAL + '\nAdditional licensed environment assets (Fab):\n' + '\n'.join(route_credits)),
		('3D models, CC BY 4.0 (sketchfab.com)', '\n'.join(by_lines)),
		('', 'Links to every model: CREDITS.txt beside the game.'),
		('3D models, CC0', 'Poly Haven (polyhaven.com): ' + ', '.join(v['title'] for v in cc0) + '.' + '\nSky photography, CC0:\n' + sky_credit),
	]
	inl = ['// Made by Tools/freemodels/credits.py from ~/Assets/signal47-free/*/CREDITS.txt: do not edit.',
		'// The bought and the free 3D models, for SS47Ending::CreditsRows (Unreal only: the web version',
		'// has its own low-poly world and does not use them).']
	for k, v in rows:
		inl.append('Rows.Emplace(%s, %s);' % (cpp(k), cpp(v).replace('\n', '\\n')))
	return '\n'.join(inl) + '\n'


# a line of the CC BY or the Poly Haven list, any licence ("Title" by Author, licence, link): a paragraph of these right
# after the list's heading is that list, whatever models it had
CREDIT_LINE = re.compile(r'".+" by .+, https?://\S+')


def own_blocks(by, cc0, sky_credit, route_packs, route_credits, radio):
	"""credits.py's blocks of CREDITS.txt, in the order a new file has them: (key, runs, follow). The key is how the block's
	first line begins (found at the start of a paragraph); the runs are its paragraphs, one blank line apart (a heading, then
	its list). follow says which paragraph of the old file is the block's next one: a regex every line of it matches (the
	lists, whatever models they had), or None for the new paragraph itself, unchanged (the space radio file's later
	paragraphs, if it ever has some). A paragraph that does not follow is not the block's and is kept."""
	by_txt = ['"%s" by %s%s, %s, %s' % (v['title'], v['author'], ' (modified)' if v.get('modified') else '', v['licence'], v['link']) for v in by]
	cc0_txt = ['"%s" by %s, %s, %s' % (v['title'], v['author'], v['licence'], v['link']) for v in cc0]
	fab_txt = [credit + ', ' + pack['url'] for credit, pack in zip(route_credits, route_packs.values())]
	blocks = [
		('SIGNAL / 47: credits for the 3D models', [['SIGNAL / 47: credits for the 3D models used in the Unreal version']]),
		('Bought: ', [['Bought: ' + LIMINAL + '.']]),
		('Licensed under Creative Commons Attribution 4.0', [
			['Licensed under Creative Commons Attribution 4.0 (CC BY 4.0, https://creativecommons.org/licenses/by/4.0/).',
			'Some models were rescaled, re-centred, combined or cut apart, and brand names and logos may be removed.'], by_txt]),
		('Poly Haven, CC0 (public domain', [
			['Poly Haven, CC0 (public domain, https://creativecommons.org/publicdomain/zero/1.0/); credited by choice:'], cc0_txt]),
		('Daytime sky photography', [['Daytime sky photography, CC0:', sky_credit]]),
		('Additional licensed environment assets (Fab)', [['Additional licensed environment assets (Fab):'] + fab_txt]),
		('MetaHuman character and hair assets', [['MetaHuman character and hair assets: Epic Games, https://www.metahuman.com/',
			'Original waitress uniform and native integration: SIGNAL / 47.']]),
		('Music, sound and fonts are credited', [['Music, sound and fonts are credited in the game\'s end credits.']]),
		('Space radio listening references', paragraphs(radio)),
	]
	follow = {'Licensed under Creative Commons Attribution 4.0': [CREDIT_LINE], 'Poly Haven, CC0 (public domain': [CREDIT_LINE]}
	out = []
	for key, runs in blocks:
		runs = [run for run in runs if run]
		out.append((key, runs, (follow.get(key, []) + [None] * len(runs))[:max(len(runs) - 1, 0)]))
	return out


def blank(line):
	return not line.strip()


def paragraphs(text):
	runs = [[]]
	for line in text.split('\n'):
		if blank(line):
			if runs[-1]:
				runs.append([])
		else:
			runs[-1].append(line)
	return [run for run in runs if run]


def block_lines(runs):
	out = []
	for run in runs:
		out += ([''] if out else []) + run
	return out


def run_end(lines, i):
	while i < len(lines) and not blank(lines[i]):
		i += 1
	return i


def find_spans(lines, blocks):
	"""Each own block's lines in a CREDITS.txt (split at \\n): (start, end) or None when the file does not have it. A block
	starts at a paragraph whose first line begins with its key and takes in the next paragraphs, one blank line apart, only
	while they follow it (own_blocks): never two blank lines on, never a paragraph that starts another own block, never
	one that is not its own, so it cannot take in a block it does not own."""
	keys = [key for key, _, _ in blocks]

	def starts_block(i):
		return (i == 0 or blank(lines[i - 1])) and any(lines[i].startswith(k) for k in keys)

	spans, taken = [], []
	for key, runs, follow in blocks:
		start = next((i for i, line in enumerate(lines) if line.startswith(key) and (i == 0 or blank(lines[i - 1]))
			and not any(a <= i < b for a, b in taken)), None)
		if start is None:
			spans.append(None)
			continue
		i = run_end(lines, start)
		for r, rule in enumerate(follow, 1):
			if not (i + 1 < len(lines) and blank(lines[i]) and not blank(lines[i + 1]) and not starts_block(i + 1)):
				break
			end = run_end(lines, i + 1)
			para = lines[i + 1:end]
			if not (all(rule.fullmatch(line) for line in para) if rule else para == runs[r]):
				break
			i = end
		spans.append((start, i))
		taken.append((start, i))
	return spans


def splice(old, blocks):
	"""The new CREDITS.txt: each own block written over its old lines, a missing one after the block before it (or first),
	every other line as it was. Returns the text and, per line of it, whether credits.py wrote it."""
	new = [block_lines(runs) for _, runs, _ in blocks]
	if not old.strip():
		lines = []
		for j, b in enumerate(new):
			lines += ([''] if j else []) + b
		return '\n'.join(lines) + '\n', [True] * len(lines) + [False]
	lines = old.split('\n')
	spans = find_spans(lines, blocks)
	after = {j: [] for j in range(len(blocks))}
	head = []
	for j, span in enumerate(spans):
		if span is None:
			(after[j - 1] if j else head).append(j)
	out, own = [], []

	def emit(j, lead):
		if lead:
			out.append('')
			own.append(True)
		out.extend(new[j])
		own.extend([True] * len(new[j]))
		for k in after[j]:
			emit(k, True)

	for j in head:
		emit(j, False)
		out.append('')
		own.append(True)
	start_of = {span[0]: j for j, span in enumerate(spans) if span}
	i = 0
	while i < len(lines):
		if i in start_of:
			j = start_of[i]
			emit(j, False)
			i = spans[j][1]
		else:
			out.append(lines[i])
			own.append(False)
			i += 1
	return '\n'.join(out), own


def kept_lines(text, blocks):
	"""The lines of a CREDITS.txt that are not in an own block, and the number that are."""
	lines = text.split('\n')
	inside = [False] * len(lines)
	for span in find_spans(lines, blocks):
		if span:
			for i in range(*span):
				inside[i] = True
	return [line for line, mine in zip(lines, inside) if not mine], sum(inside)


def line_count(text):
	return text.count('\n') + (1 if text and not text.endswith('\n') else 0)


def read_text(path):
	if not os.path.isfile(path):
		return ''
	with open(path, encoding='utf-8', newline='') as f:
		return f.read()


def write_text(path, text):
	with open(path, 'w', encoding='utf-8', newline='') as f:
		f.write(text)


def update_credits_txt(path, blocks):
	"""Rewrites the own blocks of the CREDITS.txt at path; returns the old text, the new text and splice's own-line marks."""
	old = read_text(path)
	text, own = splice(old, blocks)
	if text != old:
		write_text(path, text)
	return old, text, own


def other_lines(text, own):
	return [line for line, mine in zip(text.split('\n'), own) if not mine]


def check(blocks):
	"""--check: the update on a copy of CREDITS.txt. The other lines must come through byte for byte, the line count must
	change by exactly what the own blocks change by, and a second run must change nothing."""
	real = os.path.join(PROJECT, 'CREDITS.txt')
	d = tempfile.mkdtemp(prefix='s47credits-')
	try:
		copy = os.path.join(d, 'CREDITS.txt')
		if os.path.isfile(real):
			shutil.copyfile(real, copy)
		before, _, own = update_credits_txt(copy, blocks)
		after = read_text(copy)
		again = splice(after, blocks)[0]
	finally:
		shutil.rmtree(d, ignore_errors=True)
	kept_before, own_before = kept_lines(before, blocks)
	kept_after = other_lines(after, own)
	own_after = sum(own)
	n0, n1 = line_count(before), line_count(after)
	missing = [key for (key, _, _), span in zip(blocks, find_spans(before.split('\n'), blocks)) if span is None] if before.strip() else []
	print('S47FREE credits --check (a copy of %s):' % real)
	print('  lines before %d, after %d (own blocks %d -> %d, other lines %d -> %d)' % (
		n0, n1, own_before, own_after, n0 - own_before, n1 - own_after))
	if missing:
		print('  own blocks not in the file, added after the block before them: ' + '; '.join(missing))
	ok = True
	if kept_after != kept_before:
		ok = False
		gone = [line for line in kept_before if line not in kept_after]
		print('  FAIL: the other lines changed (%d lines, first: %r)' % (len(gone), gone[:3]))
	if (n1 - n0) != (own_after - own_before):
		ok = False
		print('  FAIL: the line count changed by %d, the own blocks by %d' % (n1 - n0, own_after - own_before))
	if again != after:
		ok = False
		print('  FAIL: a second run changes the file again')
	diff = [line[0] for line in difflib.ndiff(before.split('\n'), after.split('\n')) if line.startswith(('+ ', '- '))]
	print('  %s; a real run %s' % ('PASS' if ok else 'FAIL', 'changes nothing' if after == before else
		'writes a new CREDITS.txt' if not before.strip() else
		'changes its own blocks: %d lines in, %d out (the free models or their sources changed)' % (diff.count('+'), diff.count('-'))))
	return ok


def main():
	by, cc0, sky_credit, route_packs, route_credits, radio = read_sources()
	blocks = own_blocks(by, cc0, sky_credit, route_packs, route_credits, radio)
	if '--check' in sys.argv[1:]:
		sys.exit(0 if check(blocks) else 1)
	write_text(os.path.join(PROJECT, 'Source', 'Signal47', 'Private', 'S47FreeCredits.inl'), inl_text(by, cc0, sky_credit, route_credits))
	old, text, own = update_credits_txt(os.path.join(PROJECT, 'CREDITS.txt'), blocks)
	kept_old, _ = kept_lines(old, blocks)
	kept_new = other_lines(text, own)
	print('S47FREE credits: %d CC BY, %d CC0; CREDITS.txt %d -> %d lines, %d other lines kept%s' % (
		len(by), len(cc0), line_count(old), line_count(text), line_count(text) - sum(own),
		'' if kept_new == kept_old or not old.strip() else ' (WARN: other lines changed, run credits.py --check)'))


if __name__ == '__main__':
	main()
