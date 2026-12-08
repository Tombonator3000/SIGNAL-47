"""Fyller tabellene i README.md fra out/metrics.json og out/paint_report.json (mellom merkene). Bruk: python3 make_readme_table.py UTMAPPE"""
import json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1]
met = json.load(open(os.path.join(OUT, 'metrics.json')))
paint = json.load(open(os.path.join(OUT, 'paint_report.json')))
PRE = 'SM_CalicheLift_JK_'
WHAT = dict(Extinguisher='10 lb pulverapparat: sylinder, ventil, klem- og bærehåndtak, splint med ring, slange, horn, måler, kontrollkort, etikett', ExtBracket='veggbrakett: skinne, gaffel, sal og spennbånd',
            FireSign='veggskilt FIRE EXTINGUISHER', MopBucket='gul bøtte på fire hjul med bærebøyle', MopWringer='wringer i stål som henger på bøttekanten', WringerLever='wringer-armen (dreier)',
            MopWater='vannflaten (spor M_MopWater)', Mop='garnmopp med skaft', PushBroom='skyvekost, bruksstilling', PushBroomStored='samme kost satt bort mot vegg', WetFloorSign='gult A-skilt',
            ToolRack='brett med tre klyper', MopSink='gulvvask i terrazzo med sprutplate, servicekran, slange, tappekran og kobberrør', SupplyShelf='to hyller på skinner og knekter',
            BleachJug='klorkanne', AmmoniaJug='salmiakkanne', PineCleaner='furuoljeflaske', SprayBottle='sprayflaske', CleanserCan='skurepulverboks', WaxCan='gulvvoksdunk', PowderBox='vaskepulvereske',
            PadBox='eske stålull', TowelCarton='kartong tørkeruller')
rows = ['| Mesh | Hva | Sett | LOD0 | LOD1 | Mål x, y, z (m) | px/m |', '| --- | --- | --- | --- | --- | --- | --- |']
for name in sorted(n for n in met['meshes'] if not n.endswith('_LOD1')):
    d = met['meshes'][name]
    l1 = met['meshes'].get(name + '_LOD1')
    s = name[len(PRE):]
    rows.append('| %s | %s | %s | %d | %s | %.3f, %.3f, %.3f | %d |' % (s, WHAT.get(s, ''), d['set'] if d['set'] != 'W' else 'eget', d['tris'], l1['tris'] if l1 else 'ingen', *d['size'], d['px_per_m']))
t0, t1 = met['total_tris_lod0'], met['total_tris_lod1']
nolod = sum(d['tris'] for n, d in met['meshes'].items() if not n.endswith('_LOD1') and n + '_LOD1' not in met['meshes'])
rows.append('')
rows.append('Sum: %d trekanter i LOD0 over %d mesh. LOD1 finnes for %d av dem og har %d trekanter (%.0f prosent av de samme meshenes LOD0). De andre er små (%d trekanter til sammen) og har ingen LOD1.' % (
    t0, sum(1 for n in met['meshes'] if not n.endswith('_LOD1')), sum(1 for n in met['meshes'] if n.endswith('_LOD1')), t1, 100.0 * t1 / (t0 - nolod), nolod))
dens = ['Teksttetthet: ' + '; '.join('sett %s %d px/m i grunnen (lapper fra %d til %d, median %d), %d prosent av atlaset brukt' % (s, p['px_per_m'], p['density_min'], p['density_max'], p['density_median'], round(p['fill'] * 100)) for s, p in sorted(paint.items())) + '. Etikett, måler og kontrollkort på brannslukkeren og skiltet har 1,5 til 3 ganger grunntettheten; undersider og innsider har ned til 0,35.']
ov = {n[len(PRE):]: d['uv_overlap_px'] for n, d in met['meshes'].items() if d['uv_overlap_px'] and not n.endswith('_LOD1')}
dens.append('')
dens.append('Målt UV-overlapp utenom delte lapper (piksler av 2048 × 2048, alt er endelokk på rør): ' + ', '.join('%s %d' % kv for kv in sorted(ov.items())) + '. Speilede UV-flater: %d.' % sum(d['uv_flipped_tris'] for d in met['meshes'].values()))
p = os.path.join(HERE, 'README.md')
s = open(p).read()
for mark, body in (('TABELL', rows), ('TETTHET', dens)):
    a, b = '<!-- %s -->' % mark, '<!-- /%s -->' % mark
    block = a + '\n' + '\n'.join(body) + '\n' + b
    s = re.sub(re.escape(a) + r'.*?' + re.escape(b), lambda m: block, s, flags=re.S) if b in s else s.replace(a, block)
open(p, 'w').write(s)
print('README oppdatert')
