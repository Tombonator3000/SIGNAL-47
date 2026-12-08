"""Skriver tabellene i README.md (mellom merkene) fra goods.json, slik at tallene i teksten alltid er de målte."""
import json
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
d = json.loads((HERE.parents[3] / 'Config/Props/caliche_lift/goods.json').read_text())
rows = ['| Mesh (`SM_CalicheLift_Goods_`) | Spillets vare | Seksjon | Merke | Mål b x d x h (cm) | Trekanter LOD0 / LOD1 | I bredden per facing | Rader i dybden: side / gavl | Stabel | Kjølerhylle |', '|---|---|---|---|---|---|---|---|---|---|']
for u in d['units']:
    f = u['fit']
    s = u['size_m']
    rows.append('| `%s` | %s | %s | %s | %.1f x %.1f x %.1f | %d / %s | %s | %d / %d | %d | %s |' % (
        u['name'], (u['game_name'] + ' ($%.2f)' % (u['price_cents'] / 100)) if u['game_name'] else 'ingen (ekstra)', u['section'], u['brand'], s[0] * 100, s[1] * 100, s[2] * 100,
        u['tris'], u['tris_lod1'] or 'ingen', ('%d' % f['across_per_span']) if u['facings_wide'] == 1 else '1 over 2 facinger',
        f['gondola_side_shelf']['rows_deep'], f['gondola_cap_shelf']['rows_deep'], u['stack_max'],
        ('%d (%d x %d)' % (f['cooler_shelf']['units'], f['cooler_shelf']['across'], f['cooler_shelf']['rows_deep'])) if f['cooler_shelf']['intended'] else 'ikke ment'))
crows = ['| Mesh (`SM_CalicheLift_Goods_`) | Slag | Seksjon | Trekanter | Mål (m) |', '|---|---|---|---|---|']
for c in d['cartons']:
    crows.append('| `%s` | %s | %s | %d | %.3f x %.3f x %.3f |' % (c['name'], dict(closed='lukket, tapet', open='åpen, malte topper', open_empty='åpen, tom')[c['kind']], c['section'] or 'alle', c['tris'], *c['size_m']))
p = HERE / 'README.md'
t = p.read_text()
t = re.sub(r'(<!-- ENHETER -->\n).*?(<!-- /ENHETER -->)', lambda m: m.group(1) + '\n'.join(rows) + '\n' + m.group(2), t, flags=re.S)
t = re.sub(r'(<!-- KARTONGER -->\n).*?(<!-- /KARTONGER -->)', lambda m: m.group(1) + '\n'.join(crows) + '\n' + m.group(2), t, flags=re.S)
p.write_text(t)
print('tabeller skrevet:', len(rows) - 2, 'enheter,', len(crows) - 2, 'kartonger')
