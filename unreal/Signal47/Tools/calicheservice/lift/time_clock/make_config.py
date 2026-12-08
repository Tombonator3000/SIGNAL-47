"""Skriver Config/Props/caliche_lift/time_clock.json og materials.json fra clock_spec.py og den maalte rapporten.
  python3 make_config.py [UTMAPPE]     (vanlig Python, ikke Blender)
"""
import json, os, sys, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import clock_spec as C
OUT = os.path.expanduser(sys.argv[1] if len(sys.argv) > 1 else '~/scratch-bm/night-20261207/lift/time_clock/out')
rep = json.load(open(os.path.join(OUT, 'time_clock_report.json')))
CFGK = (2.8 * 1.0, 2.4 * 1.35)
labels = json.load(open(os.path.join(OUT, 'work', 'labels.json')))
P = 'SM_CalicheLift_'
L, R, CS = C.LEVER, C.RACK, C.CASE


def ue(p):
    """Blender-meter (x, y, z) -> Unreal-cm (x, -y, z)."""
    return [round(p[0] * 100, 3), round(-p[1] * 100, 3), round(p[2] * 100, 3)]


PIV = {
    'TimeClock': 'i veggplanet rett bak urskivas sentrum (kassen 0,260 x 0,360 x 0,165; skivas sentrum 0,130 under toppen)',
    'ClockHandHour': 'akselen (viserens dreiepunkt); viseren peker rett opp (+Z) i hvilestilling',
    'ClockHandMinute': 'akselen; viseren peker rett opp (+Z); navkapselen foelger med',
    'TimeClockLever': 'akselen i kassens hoeyre side; armen peker rett fram (Blender -y, Unreal +Y) i mesh-rammen',
    'TimeCard': 'kortets underkant, midt i bredden og tykkelsen; kortet staar loddrett, trykket vender mot -y (Unreal +Y)',
    'TimeCardUsed': 'som TimeCard',
    'CardRack': 'i veggplanet, midt i bredden, stativets underkant',
    'CardRackCards': 'samme ramme som CardRack (settes i samme transform)',
    'TimeClockGlass': 'samme ramme som TimeClock (settes i samme transform)',
}
MOVES = {'ClockHandHour', 'ClockHandMinute', 'TimeClockLever', 'TimeCard'}
parts = []
for name, m in rep['meshes'].items():
    short = name[len(P):]
    parts.append(dict(mesh=name, file=name + '.fbx', lod1_file=(name + '_LOD1.fbx') if 'lod1_tris' in m else None,
                      material_slots=m['slots'], pivot=PIV[short], bounds_local_m=[m['min_m'], m['max_m']],
                      lod_triangles=[m['tris']] + ([m['lod1_tris']] if 'lod1_tris' in m else []), moves=short in MOVES))
ang = lambda d: math.radians(d)
tip = lambda d: [L['x'] + .009, L['y'] - (L['arm'] + L['knob_r']) * math.cos(ang(d)), L['z'] - (L['arm'] + L['knob_r']) * math.sin(ang(d))]
slots = []
for i in range(R['slots']):
    (x, y, z), tilt = C.slot_pose(i)
    slots.append(dict(slot=i + 1, index=i, card_pivot_blender_m=[round(x, 5), round(y, 5), round(z, 5)], card_pivot_unreal_cm=ue((x, y, z)),
                      dressed=C.DRESS.get(i, [None])[0]))
t = math.degrees(C.TILT)
cfg = {
    '_comment': 'Boelge 5 (8. des 2026): stempelur, kort og kortstativ til personalrommet. Laget av build_time_clock.py; tallene er lest '
                'tilbake fra FBX. Ikke koblet inn ennaa: integrasjonsagenten leser denne. Settes bare inn i Night Shift, bak bryter.',
    'name': C.NAME,
    'cvar': 's47.caliche.TimeClock',
    'unreal_folder': '/Game/CalicheService/Lift/TimeClock',
    'source': 'Tools/calicheservice/lift/time_clock/build_time_clock.py (trykkark: paint_clock.py, maal: clock_spec.py)',
    'import': 'Tools/calicheservice/lift/time_clock/import_time_clock.py (ikke kjoert)',
    'exports_dir': '~/scratch-bm/night-20261207/lift/time_clock/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {
        'blender': 'x = hoeyre sett forfra, veggen er planet y = 0, fronten vender mot -y, z = opp',
        'unreal_local': 'X = hoeyre sett forfra, fronten vender mot +Y (veggen i Y = 0), Z = opp',
        'placing': 'Sett posisjon etter pivot (ikke Prop()). Roter om Z saa lokal +Y peker ut fra veggen. Delene under staar i urets ramme: '
                   'fest dem som barn av uret (AttachToComponent) med de lokale tallene.',
    },
    'parts': parts,
    'textures': dict(rep['textures'], size=rep['atlas'], px_per_m=rep['px_per_m'], px_per_m_print=rep['px_per_m_panels'],
                     uv_overlap_fraction=rep['uv_overlap_fraction'], atlas_coverage=rep['atlas_coverage']),
    'triangles': dict(lod0_total=rep['tris_total_lod0'], lod1_total=rep['tris_total_lod1'], budget_lod0=12000),
    'mounting': {
        'clock_pivot_height_over_floor_m': 1.45,
        'clock': 'pivot = urskivas sentrum 1,45 over gulvet. Kassen gaar fra 1,22 til 1,58, kortspaltens kant 1,598. Bakplata er 0,284 x 0,392.',
        'rack': 'stativets pivot (underkant) 1,02 over gulvet, 0,30 til hoeyre for urets pivot (0,114 luft mellom). Stativet er 0,800 hoyt: '
                'spor 1 (oeverst) i 1,77, spor 20 i 1,28. Kan ogsaa staa til venstre; stativet er symmetrisk.',
        'room': 'ROM.md: skaprekkas soerende mot soeraapningen, (7969.28, 2081.7), urskiva 1,45 over verkstedgulvet 6,158 (tre-verden Y 7,608). '
                'Uret trenger 0,29 m bredde og stativet 0,12; skapenden er 0,45 bred, saa stativet maa over paa veggen ved siden av '
                'eller begge maa paa en vegg. Ikke maalt mot rommet av modellagenten.',
    },
    'clock_face': {
        'dial_radius_m': C.DIAL_R,
        'hour_hand': {'mesh': P + 'ClockHandHour', 'local_blender_m': [0, C.HAND_Y['hour'], 0], 'local_unreal_cm': ue((0, C.HAND_Y['hour'], 0)), 'length_m': 0.050},
        'minute_hand': {'mesh': P + 'ClockHandMinute', 'local_blender_m': [0, C.HAND_Y['minute'], 0], 'local_unreal_cm': ue((0, C.HAND_Y['minute'], 0)), 'length_m': 0.077},
        'rotation': 'Viserne ligger i urets XZ-plan og dreier om lokal Y (aksen ut av skiva). Vinkel med klokka sett forfra: time = (h mod 12 + min/60) * 30, '
                    'minutt = min * 6 grader. Viserspissen skal havne i (sin v, 0, cos v) i urets lokale ramme. I Blender er det rotasjon +v om +y. '
                    'I Unreal: FRotator(Pitch = -v, 0, 0) etter utledning (FRotator-pitch loefter +X mot +Z); bruk FQuat(FVector::YAxisVector, ...) eller '
                    'kontroller mot spissformelen for vinkler over 90 grader. IKKE proevd i motoren.',
        'glass': {'mesh': P + 'TimeClockGlass', 'slot': 'M_CalicheLift_ClockGlass', 'note': 'valgfritt; gjennomskinnelig, samme transform som uret. Uten glasset staar viserne aapent bak kromringen.'},
        'no_second_hand': True,
    },
    'lever': {
        'mesh': P + 'TimeClockLever',
        'local_blender_m': [L['x'], L['y'], L['z']], 'local_unreal_cm': ue((L['x'], L['y'], L['z'])),
        'axis': 'lokal X (akselen gaar ut av hoeyre side)',
        'rest_deg': L['rest_deg'], 'pulled_deg': L['pulled_deg'],
        'rotation': 'Vinklene er Blender-rotasjon om +x: negativ = knotten opp. Hvile: knotten 25 grader over vannrett. Trukket: 30 grader under. '
                    'I Unreal er y speilet, saa fortegnet snur (Roll = -vinkel etter utledning; IKKE proevd). Kontroller mot knottens sentrum under.',
        'knob_centre_rest_blender_m': [round(v, 4) for v in tip(L['rest_deg'])], 'knob_centre_rest_unreal_cm': ue(tip(L['rest_deg'])),
        'knob_centre_pulled_blender_m': [round(v, 4) for v in tip(L['pulled_deg'])], 'knob_centre_pulled_unreal_cm': ue(tip(L['pulled_deg'])),
        'suggested_timing_s': {'down': 0.18, 'hold': 0.10, 'up': 0.35},
    },
    'card_slot': {
        'throat_centre_blender_m': [0, C.THROAT['y'], C.THROAT['top']], 'throat_centre_unreal_cm': ue((0, C.THROAT['y'], C.THROAT['top'])),
        'opening_m': [C.THROAT['w'], C.THROAT['gap']],
        'card_start_blender_m': [0, C.THROAT['y'], C.THROAT['top'] + .02], 'card_start_unreal_cm': ue((0, C.THROAT['y'], C.THROAT['top'] + .02)),
        'card_punched_blender_m': [0, C.THROAT['y'], C.CARD_IN_Z], 'card_punched_unreal_cm': ue((0, C.THROAT['y'], C.CARD_IN_Z)),
        'rule': 'Kortets pivot er underkanten. Kortet staar loddrett uten rotasjon i urets ramme (trykket ut mot spilleren) og foeres rett ned '
                'fra start til punched (0,138 m). I bunnen stikker 0,111 m av kortet opp over spalten. Spalten er malt moerk, ikke et hull: '
                'kortet gaar gjennom toppflaten, og delen under er skjult inne i kassen.',
    },
    'selector': {'knob_local_blender_m': [C.SELECT['x0'], -CS['d'], C.SELECT['z']], 'positions': 6, 'step_m': C.SELECT['step'],
                 'note': 'Knotten er en del av urets mesh og staar i foerste IN. Beveger seg ikke (ingen egen mesh).'},
    'key_lock': {'local_blender_m': [C.LOCK[0], -CS['d'], C.LOCK[1]], 'note': 'del av urets mesh; pynt, eller et sted aa bruke en noekkel senere'},
    'cards': {
        'size_m': [C.CARD['w'], C.CARD['h'], C.CARD['t']],
        'player': P + 'TimeCard',
        'player_note': 'Blankt skjema. Navn og nummer legges paa med TextRender eller en decal i feltet NAME: 22..80 mm fra venstre kant, '
                       '3..9,5 mm under overkanten (det som synes i stativet). Merknadene fra G-05/G-06 kan staa i ukeradene (fra 36 mm under overkanten, 22 mm per dag).',
        'used': P + 'TimeCardUsed',
        'used_note': 'Samme kort med R. ORTEGA nr. 03 og tre netter stemplet. Til pynt (paa bordet, i hylla), eller som spillerens kort etter foerste natt.',
        'in_rack_static': P + 'CardRackCards',
        'in_rack_static_note': 'Sju kort som ett statisk mesh i stativets ramme: ' + ', '.join('spor %d %s' % (k + 1, v[0]) for k, v in sorted(C.DRESS.items()))
                               + '. Spor 9 (E. KOWALSKI) er strooket og stemplet NO SHOW. Bare de oeverste 50 mm har eget trykk; resten er skjult.',
    },
    'rack': {
        'mesh': P + 'CardRack', 'slots': R['slots'], 'pitch_m': R['pitch'], 'card_tilt_deg': round(t, 3),
        'player_slot': C.PLAYER_SLOT + 1, 'player_slot_index': C.PLAYER_SLOT,
        'tilt_rule': 'Kortets topp heller %.2f grader ut fra veggen. Blender: rotasjon +%.2f om +x. Unreal: kortets opp-vektor skal bli (0, sin, cos) = (0, %.4f, %.4f) '
                     'i stativets ramme (Roll etter utledning -%.2f; IKKE proevd).' % (t, t, math.sin(C.TILT), math.cos(C.TILT), t),
        'slot_poses': slots,
        'take_card': 'Spilleren tar kortet rett opp langs kortets egen retning (0,10 m) og ut. 0,028 m av kortet synes over leppa; kortet foran dekker resten.',
    },
    'collision': {
        'clock_box_blender_m': [[-CS['w'] / 2, -CS['d'], CS['z0']], [CS['w'] / 2, 0, C.THROAT['top']]],
        'rack_box_blender_m': [[-R['w'] / 2, -R['d'] - .002, 0], [R['w'] / 2, 0, R['h']]],
        'note': 'Ingen UCX i FBX. Uret stikker 0,165 ut i 1,22..1,60 m hoyde: gi det en enkel boks (over) for spiller og sporing, '
                'eller bare sporing hvis det staar i en gangvei. Stativet (0,036 dypt) trenger bare sporing. Viser, spak og kort: NoCollision.',
    },
    'interaction': 'Forslag: (1) spilleren ser paa stativet og tar kortet i spor %d; (2) ser paa uret: kortet foeres ned i spalten; (3) spaken gaar ned og opp, '
                   'lyd; (4) kortet opp igjen og tilbake i stativet. Viserne settes fra spillklokka hvert minutt.' % (C.PLAYER_SLOT + 1),
    'strip': [],
    'strip_note': 'Ingenting fjernes fra stasjonsnettet. Uret finnes ikke i dag (stemplingen er et kort paa skjermen).',
    'printed_text': labels['texts'],
    'printed_text_note': 'Engelsk, oppdiktet merke TALLYMAN (Time Recorder Co., Dayton, Ohio). Kontrollert i paint_clock.py mot de forbudte ordene og sifrene. '
                         'Stempeltidene paa det brukte kortet er valgt uten sifrene 4 og 7 ved siden av hverandre.',
}
dst = os.path.join(HERE, '..', '..', '..', '..', 'Config', 'Props', 'caliche_lift', 'time_clock.json')
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)
tex = {k: C.TEX + '_' + s + '.png' for k, s in (('base_color', 'BC'), ('normal', 'N_DX'), ('roughness', 'R'), ('metallic', 'M'))}
rows = [dict(name=C.MAT, base_color_linear=[1, 1, 1, 1], metallic=0.0, roughness=0.6, specular=0.5, normal_strength=1.0, two_sided=False, textures=tex),
        dict(name='M_CalicheLift_ClockGlass', base_color_linear=[.9, .95, .92, 1], metallic=0.0, roughness=0.06, specular=0.5, alpha=0.12)]
json.dump(rows, open(os.path.join(HERE, 'materials.json'), 'w'), indent=1)
print('wrote', os.path.normpath(dst), 'and materials.json;', len(parts), 'parts')

# maaletabellen i README.md (mellom merkene)
rd = os.path.join(HERE, 'README.md')
if os.path.exists(rd):
    txt = open(rd).read()
    a, b = txt.find('<!--TABLE-->'), txt.find('<!--/TABLE-->')
    if a >= 0 and b > a:
        rows_md = ['| Fil | Trekanter LOD0 | LOD1 | Ytre mål fra pivot, min og maks (m, Blender x y z) | Spor |', '|---|---|---|---|---|']
        for name, m in rep['meshes'].items():
            rows_md.append('| `%s.fbx` | %d | %s | %s til %s | %s |' % (
                name, m['tris'], m.get('lod1_tris', 'ingen'), m['min_m'], m['max_m'], ', '.join('`%s`' % s for s in m['slots'])))
        rows_md.append('| **Sum** | **%d** | **%d** | | |' % (rep['tris_total_lod0'], rep['tris_total_lod1']))
        rows_md.append('')
        rows_md.append('Kart: 2048 px, %.0f px/m på vanlige flater og opptil %.0f px/m på trykkflatene, UV-overlapp %.4f, dekning %.0f %%.' % (
            rep['px_per_m'], rep['px_per_m'] * max(CFGK), rep['uv_overlap_fraction'], rep['atlas_coverage'] * 100))
        open(rd, 'w').write(txt[:a] + '<!--TABLE-->\n' + '\n'.join(rows_md) + '\n' + txt[b:])
        print('README table updated')
