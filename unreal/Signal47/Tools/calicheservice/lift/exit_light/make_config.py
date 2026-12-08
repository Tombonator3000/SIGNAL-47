"""Skriver Config/Props/caliche_lift/exit_light.json og materials.json fra exit_spec.py og den maalte rapporten.
  python3 make_config.py [UTMAPPE]     (vanlig Python, ikke Blender)
"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import exit_spec as X
OUT = os.path.expanduser(sys.argv[1] if len(sys.argv) > 1 else '~/scratch-bm/night-20261207/lift/exit_light/out')
rep = json.load(open(os.path.join(OUT, 'exit_light_report.json')))
CFGK = (2.4,)
labels = json.load(open(os.path.join(OUT, 'work', 'labels.json')))
P = 'SM_CalicheLift_'
FLOOR_SHOP, FLOOR_BAY = 5.446, 6.158
U, S, CB, CE = X.UNIT, X.SIGN, X.COMBO, X.CEIL
PIV = {
    'ExitSignWall': 'i veggplanet, midt i skiltkassen (kassen 0,330 x 0,210, 0,070 ut fra veggen)',
    'ExitSignCeiling': 'i himlingsplanet, midt paa dekkplata; skiltet henger under (kassens midte 0,155 under pivot)',
    'ExitCombo': 'i veggplanet, midt i kassen (0,330 x 0,245, 0,095 ut fra veggen)',
    'EmergencyUnit': 'i veggplanet, midt i skapet (0,320 x 0,190, 0,115 ut fra veggen)',
    'EmergencyHead': 'kuleleddets sentrum; lampa peker mot -y (Unreal +Y) i hvilestilling, linsens midte 0,058 over pivot',
    'ExitConduit': 'roerets akse, nederst; roeret gaar 0,500 opp; veggen ligger 0,030 bak aksen (Blender +y, Unreal -Y)',
}
parts = []
for name, m in rep['meshes'].items():
    short = name[len(P):]
    parts.append(dict(mesh=name, file=name + '.fbx', lod1_file=(name + '_LOD1.fbx') if 'lod1_tris' in m else None,
                      material_slots=m['slots'], pivot=PIV[short], bounds_local_m=[m['min_m'], m['max_m']],
                      lod_triangles=[m['tris']] + ([m['lod1_tris']] if 'lod1_tris' in m else []),
                      collision='ingen (henger over hodehoyde; NoCollision)', moves=short == 'EmergencyHead'))


def heads(d, hx):
    z = d['h'] / 2 + X.KNUCKLE_H
    return dict(blender_m=[[-hx, -d['d'] / 2, z], [hx, -d['d'] / 2, z]], unreal_cm=[[-hx * 100, d['d'] * 50, z * 100], [hx * 100, d['d'] * 50, z * 100]])


cfg = {
    '_comment': 'Boelge 5 (8. des 2026): noedlys og EXIT-skilt. Laget av build_exit_light.py; tallene under er lest tilbake fra FBX. '
                'Ikke koblet inn ennaa: integrasjonsagenten leser denne. Settes bare inn i Night Shift, bak bryter.',
    'name': X.NAME,
    'cvar': 's47.look.GasModels.Emergency',
    'master_cvar': 's47.look.GasModels',
    'unreal_folder': '/Game/CalicheService/Lift/ExitLight',
    'source': 'Tools/calicheservice/lift/exit_light/build_exit_light.py (trykkark: paint_exit.py, maal: exit_spec.py)',
    'import': 'Tools/calicheservice/lift/exit_light/import_exit_light.py (ikke kjoert)',
    'exports_dir': '~/scratch-bm/night-20261207/lift/exit_light/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {
        'blender': 'x = hoeyre sett forfra, veggen er planet y = 0, fronten vender mot -y, z = opp',
        'unreal_local': 'X = hoeyre sett forfra, fronten vender mot +Y (veggen ligger paa -Y-siden, i Y = 0), Z = opp',
        'placing': 'Sett posisjon etter pivot (ikke Prop(), som sentrerer etter bounding box). Roter om Z saa lokal +Y peker ut fra veggen.',
    },
    'parts': parts,
    'textures': dict(rep['textures'], size=rep['atlas'], px_per_m=rep['px_per_m'], px_per_m_print=rep['px_per_m_panels'],
                     uv_overlap_fraction=rep['uv_overlap_fraction'], atlas_coverage=rep['atlas_coverage']),
    'triangles': dict(lod0_total=rep['tris_total_lod0'], lod1_total=rep['tris_total_lod1'], budget_lod0=12000),
    'materials': {
        'M_CalicheLift_ExitLight': 'hus, plate, roer, krom, knapp. Ingen lys.',
        'M_ExitFace': 'roed spreder bak bokstavene og den frostede lysspalten i bunnen. Paa naar nettet er paa OG under stroembrudd (batteri).',
        'M_LampLens': 'glasset i lampehodene. Av naar nettet er paa, paa under stroembrudd.',
        'M_Pilot': 'roed ladelampe paa EmergencyUnit og ExitCombo. Paa naar nettet er paa, av under stroembrudd.',
        'drive': 'Alle tre er laget av import_recipe.material(): Emissive = BaseColor-teksturen x vektorparameteren EmissiveFactor. '
                 'Koden lager en MID per spor (eller per armatur) og setter EmissiveFactor. Fargen ligger i teksturen: bruk noytral '
                 'faktor (k, k, k), ikke roed. Forslag: M_ExitFace 4 (paa) / 0 (helt doed), M_LampLens 0 / 40 med varm hvit (1, .92, .78), '
                 'M_Pilot 6 / 0. Slukket leses fortsatt: moerk roed plast bak hvit plate, graatt glass med synlig paere.',
        'defaults_in_materials_json': 'ExitFace lyser (4), Pilot lyser (6), LampLens er moerk (0): riktig for en natt med stroem.',
    },
    'heads': {
        'mesh': P + 'EmergencyHead',
        'on_EmergencyUnit': heads(U, U['head_x']),
        'on_ExitCombo': heads(CB, CB['head_x']),
        'rule': 'Ett hode per kule (to per enhet), satt med pivot i kulas sentrum. Lokal +Y (Unreal) er lysretningen. '
                'Rett hodet mot EmergencyRoute[i].Target: yaw om Z, saa pitch. Kjeglas kilde: 0,06 foran pivot og 0,058 over (linsens midte).',
        'limits_deg': 'pitch -15 (opp) til 55 (ned), yaw +-70: utenfor dette gaar lampa inn i huset eller veggen',
        'preview_pose_deg': 'pitch 32 ned, yaw 24 utover',
    },
    'conduit': {
        'built_in_stub_m': X.CONDUIT['stub'],
        'stub_top_blender_m': {'ExitSignWall': [0, -X.CONDUIT['wall'], S['h'] / 2 + X.CONDUIT['stub']],
                               'ExitCombo': [0, -X.CONDUIT['wall'], CB['h'] / 2 + X.CONDUIT['stub']],
                               'EmergencyUnit': [0, -X.CONDUIT['wall'], U['h'] / 2 + X.CONDUIT['stub']]},
        'piece': P + 'ExitConduit',
        'rule': 'Valgfritt. Sett roerstykket med pivot i stussens topp og skaler Z saa det naar himlingen (0,5 m i skala 1; '
                'klammeret sitter midt paa og taaler skala 0,6 til 2). Uten roerstykket ender stussen 0,10 m over huset.',
    },
    'mounting': {
        'door_height_m': 2.03,
        'ExitSignWall': 'over doer: underkant 2,14 over gulvet, pivot 2,245 over gulvet (doer 2,03 + karm 0,07 + 0,04 luft). Midt over doeraapningen.',
        'ExitSignCeiling': 'pivot i himlingen (butikk 8,55 / bakbygg 8,475 i tre-verden); skiltets underkant 0,262 under. '
                           'Bruk der veggen over doera er for lav eller skiltet skal ses fra to sider (gangen ved STOCK / STAFF).',
        'ExitCombo': 'som veggskiltet, pivot 2,26 over gulvet; hodene rekker 0,285 over pivot. Trenger 2,56 m fri vegghoyde.',
        'EmergencyUnit': 'pivot 2,20 til 2,40 over gulvet (typeskiltet sier minst 7 fot), hodene rekker 0,245 over pivot.',
        'floors_three_world_y': {'shop': FLOOR_SHOP, 'service_bay': FLOOR_BAY},
        'suggested_for_emergency_route': [
            {'route_index': 0, 'what': 'ExitCombo over inngangsdoera innvendig (erstatter L-01 og ett av L-15-skiltene)', 'three_world': [7982.95, FLOOR_SHOP + 2.26, 2067.20]},
            {'route_index': 1, 'what': 'EmergencyUnit paa nordveggen i salgsgangen, lys mot soer (L-02)', 'three_world': [7980.40, 7.90, 2077.72]},
            {'route_index': 2, 'what': 'ExitSignWall + EmergencyUnit, eller ExitCombo, over trappeaapningen (L-03; det roede lyset i Toms bilde 2)', 'three_world': [7975.47, 8.05, 2077.74]},
            {'route_index': 3, 'what': 'EmergencyUnit paa verkstedets soervegg over loepet, lys mot nord (L-04)', 'three_world': [7975.55, 8.60, 2078.26]},
            {'route_index': 4, 'what': 'EmergencyUnit paa oestveggen over sikringsskapet, hodene ned mot skapet (L-05)', 'three_world': [7982.35, 8.75, 2080.20]},
            {'what': 'ExitSignWall over mottaksdoera (doer 4) og ved verkstedporten (L-15)', 'three_world': 'pivot 2,245 over gulvet ved doera; ikke regnet ut her'},
        ],
        'note': 'Posisjonene er ROM.md sine forslag (L-01..L-05), ikke maalt mot veggene av modellagenten. three_world er pivot; '
                'kontroller at pivot ligger i veggflaten og at veggen er minst saa hoy som enheten trenger.',
    },
    'code_today': 'S47MidnightStoreLook.cpp:28..34: fem FEmergencyLamp (Source, Target, Lumens, Reach), hver med en roed kube 9,5 x 4,5 x 2,8 cm. '
                  'Med bryteren paa skjules kubene, enhetene settes inn, og lyskjeglene flyttes til hodenes linser. Kjeglene, fargen ved stroembrudd og merkene staar.',
    'strip': [],
    'strip_note': 'Ingenting fjernes fra stasjonsnettet: noedlysene i dag er kodekuber, ikke en del av Toms modell. Gjelder bare Night Shift.',
    'printed_text': labels['texts'],
    'printed_text_note': 'Engelsk, oppdiktet merke TRU-BEACON. Kontrollert i paint_exit.py mot de forbudte ordene og sifrene.',
    'paint_over': 'Veggmaling (kremgul) er dratt 7 til 15 mm inn paa huset langs veggen paa ExitSignWall, ExitCombo og EmergencyUnit, '
                  'og langs himlingen paa dekkplata til ExitSignCeiling. Den er bakt i BaseColor og passer best mot lys vegg; mot trepanelet '
                  'i butikken ser den ut som gammel maling fra foer panelet.',
}
dst = os.path.join(HERE, '..', '..', '..', '..', 'Config', 'Props', 'caliche_lift', 'exit_light.json')
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)
tex = {k: X.TEX + '_' + s + '.png' for k, s in (('base_color', 'BC'), ('normal', 'N_DX'), ('roughness', 'R'), ('metallic', 'M'))}
base = dict(base_color_linear=[1, 1, 1, 1], metallic=0.0, roughness=0.6, specular=0.5, normal_strength=1.0, two_sided=False, textures=tex)
rows = [dict(name=X.MAT, **base),
        dict(name='M_ExitFace', emission=[1, 1, 1, 1], emission_strength=4.0, **base),
        dict(name='M_LampLens', emission=[1, .92, .78, 1], emission_strength=0.0, **base),
        dict(name='M_Pilot', emission=[1, 1, 1, 1], emission_strength=6.0, **base)]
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
