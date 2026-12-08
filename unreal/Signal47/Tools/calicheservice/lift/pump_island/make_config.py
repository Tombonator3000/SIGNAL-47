# Skriver kontrakten Config/Props/caliche_lift/pump_island.json fra tallene i pump_geo.py og (om den finnes) build_report.json.
#   python3 make_config.py UTMAPPE
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pump_geo as G
OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.expanduser('~/scratch-bm/night-20261207/lift/pump_island/out')
DST = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/pump_island.json'))
S = G.all_geo()
rep = json.load(open(os.path.join(OUT, 'build_report.json'))) if os.path.exists(os.path.join(OUT, 'build_report.json')) else None
r4 = lambda v: round(v, 4)


def three(x, y, z):
    """Oyas lokale (Blender) meter -> tre-verden."""
    return [r4(G.IX + x), r4(G.ISL_Y0 + z), r4(G.ISL_ZC - y)]


def part(g, setname, lods=None, **extra):
    lo, hi = g.bounds()
    measured = rep['fbx'][g.name] if rep else None
    d = {'mesh': g.name, 'file': g.name + '.fbx', 'material_slots': S[setname]['mats'] if setname == 'disp' else S[setname]['mats'][:1],
         'bounds_local_m': [[r4(v) for v in lo], [r4(v) for v in hi]], 'triangles': measured['tris'] if measured else g.tris(),
         'triangles_measured_in_blender': bool(measured)}
    if lods:
        d['lod1_file'] = lods.name + '.fbx'
        d['lod_triangles'] = [d['triangles'], rep['fbx'][lods.name]['tris'] if rep else lods.tris()]
    d.update(extra)
    return d


isl_g, disp_g = S['island']['geos'][0], S['disp']['geos'][0]
noz_g, hose_g = S['hose']['geos']
kit = {g.name: g for g in S['kit']['geos']}
pumps = [{'id': 'regular', 'grade_today': 'REGULAR', 'three_world': [G.IX, r4(G.isl(G.PUMP_Z[0])), G.PUMP_Z[0]], 'material': 'M_CalicheLift_Dispenser',
          'note': 'PumpService/PumpService2, Freeform PumpPoint. Samme x/z som i dag; y er oyas topp der (PumpPoint().Y - 1,59).'},
         {'id': 'second', 'grade_today': 'DIESEL', 'three_world': [G.IX, r4(G.isl(G.PUMP_Z[1])), G.PUMP_Z[1]], 'material': 'M_CalicheLift_DispenserDiesel',
          'note': 'Briefen ber om REGULAR / UNLEADED; koden (AtDiesel, Freeform) og dagens modell sier DIESEL her. Begge varianter er levert (..._Unleaded_BC, ..._Diesel_BC); velg materiale.'}]
for p in pumps:
    x, y, z = p['three_world']
    p['sides'] = []
    for s, name in ((1, 'east'), (-1, 'west')):
        n, h, e = G.NOZ_PIVOT, G.HOSE_TOP, G.HOSE_END
        p['sides'].append({'side': name, 'yaw_deg': 0 if s > 0 else 180,
                           'nozzle_pivot_three_world': [r4(x + s * n[0]), r4(y + n[2]), r4(z - s * n[1])],
                           'hose_pivot_three_world': [x, y, z],
                           'hose_outlet_three_world': [r4(x + s * h[0]), r4(y + h[2]), r4(z - s * h[1])],
                           'hose_nozzle_end_three_world': [r4(x + s * e[0]), r4(y + e[2]), r4(z - s * e[1])]})

KIT = [('SM_CalicheLift_IslandBollard', 0.0, 2047.45, 0, 0.0, 'pullert, sornesa... nord: se note'), ('SM_CalicheLift_IslandBollard', 0.0, 2050.85, 0, 0.0, 'pullert foran REGULAR-pumpa'),
       ('SM_CalicheLift_IslandBollard', 0.0, 2059.6, 0, 0.0, 'pullert bak den andre pumpa (1,4 m fra vokterens plass 2058,2)'), ('SM_CalicheLift_IslandBollard', 0.0, 2063.0, 0, 0.0, 'pullert paa nesa mot butikken'),
       ('SM_CalicheLift_TrashDrum', 0.0, 2046.0, 34, 0.0, 'soppeldunk paa forplassen ved nesa mot veien, der dagens blaa dunk staar (blokk 6)'),
       ('SM_CalicheLift_WasherStand', -0.55, 2053.55, 0, 0.0, 'vaskestativ der dagens boettestolpe staar'),
       ('SM_CalicheLift_SqueegeeBucket', -0.55, 2053.725, 23, 0.60, 'boetta paa stativets hylle'),
       ('SM_CalicheLift_TowelBox', -0.528, 2053.55, 0, 0.74, 'papirkassa paa stolpen, fronten mot ost')]
placements = []
for name, dx, z, yaw, lift, what in KIT:
    base = G.ground(G.IX_TOWN, z) if name == 'SM_CalicheLift_TrashDrum' else G.isl(z)
    placements.append({'mesh': name, 'three_world': [r4(G.IX + dx), r4(base + lift), z], 'yaw_deg_about_up_ccw_from_above_in_blender': yaw, 'what': what})
placements[0]['what'] = 'pullert paa nesa mot veien (der bilene kommer inn)'

# ---- merkene: avstand i planet (x/z) fra merket til naermeste nye flate, og til den samme flaten i dagens modell
def d_rect(px, pz, x0, x1, z0, z1):
    dx, dz = max(x0 - px, 0, px - x1), max(z0 - pz, 0, pz - z1)
    return math.hypot(dx, dz) if (dx or dz) else -min(px - x0, x1 - px, pz - z0, z1 - pz)


def d_island(px, pz):
    x, y = px - G.IX, G.ISL_ZC - pz
    yn = (G.ISL_Z1 - G.ISL_Z0) / 2 - G.ISL_HW
    return (abs(x) if abs(y) < yn else math.hypot(x, abs(y) - yn)) - G.ISL_HW


NEW = [('pumpe %d sokkel' % (i + 1), (G.IX - 0.33, G.IX + 0.33, z - 0.50, z + 0.50)) for i, z in enumerate(G.PUMP_Z)]
for i, z in enumerate(G.PUMP_Z):
    for s in (1, -1):
        xs = sorted((G.IX + s * 0.358, G.IX + s * 0.451)); zs = sorted((z - s * (-0.417), z - s * 0.337))
        NEW.append(('pumpe %d slange/pistol %s' % (i + 1, 'ost' if s > 0 else 'vest'), (xs[0], xs[1], zs[0], zs[1])))
for name, dx, z, yaw, lift, what in KIT:
    r = {'SM_CalicheLift_IslandBollard': 0.10, 'SM_CalicheLift_TrashDrum': 0.303, 'SM_CalicheLift_WasherStand': 0.15, 'SM_CalicheLift_SqueegeeBucket': 0.14, 'SM_CalicheLift_TowelBox': 0.16}[name]
    NEW.append((name.replace('SM_CalicheLift_', '') + ' z %.2f' % z, (G.IX + dx - r, G.IX + dx + r, z - r, z + r)))
OLD_PUMP = [(G.IX - 0.33, G.IX + 0.33, z - 0.50, z + 0.50) for z in G.PUMP_Z]


def mark(name, src, pts, use):
    row = {'mark': name, 'source': src, 'use': use, 'points': []}
    for label, (px, py, pz) in pts:
        near = min(((d_rect(px, pz, *box), nm) for nm, box in NEW), key=lambda t: t[0])
        row['points'].append({'point': label, 'three_world': [px, py, pz], 'to_island_edge_m': r4(d_island(px, pz)), 'to_island_edge_today_m': r4(d_island(px, pz)),
                              'to_nearest_new_part_m': r4(near[0]), 'nearest_new_part': near[1],
                              'to_pump_cabinet_m': r4(min(d_rect(px, pz, *b) for b in OLD_PUMP)), 'to_pump_cabinet_today_m': r4(min(d_rect(px, pz, *b) for b in OLD_PUMP))})
    return row


SRC = 'S47MidnightStation.cpp'
marks = [
    mark('PumpService', SRC + ':98', [('Stand', (7991.55, 4.5, 2052.4)), ('Aim', (7992.5, 5.49, 2052.4))], 'Aim er bilens tankluke (bakke + 0,99), ikke pumpa. Pumpas ostflate er x 7990,065 som i dag: 1,485 m fra Stand.'),
    mark('PumpService2', SRC + ':99', [('Stand', (7987.95, 4.5, 2052.4)), ('Aim', (7987.0, 5.49, 2052.4))], 'Speilet: pumpas vestflate x 7989,435, 1,485 m fra Stand.'),
    mark('MorningRide', SRC + ':167', [('Stand', (7990.9, 4.5, 2054.5)), ('Aim', (7992.3, 5.8, 2054.5))], 'Dagsjaaforen staar paa forplassen ost for oya; ingenting nytt naermere enn oykanten.'),
    mark('TokenPump', SRC + ':191', [('Stand', (7991.7, 4.5, 2055.85)), ('Aim', (7991.7, 4.5, 2055.05))], 'Sjetongen ligger paa forplassen 1,15 m ost for oykanten.'),
    mark('Plate1', SRC + ':200', [('Stand', (7993.45, 4.7, 2048.70)), ('Aim', (7993.45, 5.38, 2050.15))], 'Skiltet sitter paa bilen (CarX = IslandX + 3,7).'),
    mark('Plate2', SRC + ':201', [('Stand', (7986.05, 4.7, 2048.70)), ('Aim', (7986.05, 5.38, 2050.15))], 'Som Plate1, vestsiden.'),
    mark('Spill', SRC + ':92', [('Stand', (7987.4, 4.38, 2057.0)), ('Aim', (7987.3, 4.385, 2055.85))], 'Oljesolet paa forplassen vest for oya.'),
    mark('WatcherSpot step 1', SRC + ':5809', [('Spot', (7989.75, 4.6, 2058.2))], 'Vokteren staar PAA oya 0,10 m sor for den andre pumpas sokkel, som i dag. Pullerten 2059,6 staar 1,4 m unna.'),
    mark('FullWalk aisle nodes', 'S47MidnightFullWalk.cpp:91', [('node', (7990.0, 4.5, 2052.8)), ('node', (7989.7, 4.5, 2048.4))], 'Rutehint inne i oyas blokk i dag ogsaa; FindPath siler dem mot Blocks.'),
    mark('Grime pump-east / pump-west', 'S47StationGrime.cpp:318', [('pump-east', (7990.95, 4.4, 2052.4)), ('pump-west', (7988.55, 4.4, 2052.4))], 'Oljedekaler paa forplassen 0,40 m utenfor oykanten: uendret, og oya har naa sitt eget sol som moter dem.'),
]
hose_code = {'source': SRC + ':2695 HoseVisible', 'note': 'Kodens slange (4 punkter per side) starter inne i hodet og kommer ut av flaten ved slangeuttaket.',
             'points_side_east': [[G.IX + 0.22, 'Floor+1.98', 2052.86], [G.IX + 1.1, 'Floor+0.28', 2052.48], [G.IX + 1.9, 'Floor+0.2', 2052.5], [G.IX + 2.76, 'Floor+0.96', 2052.4]],
             'exits_face_at': {'x_local': 0.315, 'z_three_offset': 0.419, 'height_over_island_top': 1.556}, 'new_outlet_flange_centre': {'x_local': 0.315, 'z_three_offset': 0.40, 'height_over_island_top': 1.56, 'radius': 0.036},
             'distance_m': 0.019, 'when_filling': 'skjul SM_CalicheLift_PumpHose og SM_CalicheLift_PumpNozzle paa den siden (eller flytt pistolen til tankluka), saa kodens slange ikke dobles'}
isl_lo, isl_hi = isl_g.bounds()
blocks = {'island_block_0_local': [5.606, 7.206, -18.307, -1.507], 'island_block_three_world': {'x': [7988.95, 7990.55], 'z': [2046.6, 2063.4]},
          'new_island_three_world': {'x': [r4(G.IX + isl_lo[0]), r4(G.IX + isl_hi[0])], 'z': [r4(G.ISL_ZC - isl_hi[1]), r4(G.ISL_ZC - isl_lo[1])]},
          'drum_block_6_local': [6.076, 6.736, -19.237, -18.577], 'drum_block_three_world': {'x': [7989.42, 7990.08], 'z': [2045.67, 2046.33]},
          'new_drum_three_world': {'x': [r4(G.IX - 0.303), r4(G.IX + 0.303)], 'z': [r4(2046.0 - 0.303), r4(2046.0 + 0.303)]},
          'verdict': 'Oya har dagens omriss (halvsirkler r 0,8), pumpene dagens sokkel (0,66 x 1,00) og alt utstyr staar inne i blokk 0; dunken er 0,606 i diameter i blokk 6 (0,66). Ingen ny FS47Rect trengs.'}


def sbox(x, y, z, mats, what, keep=None):
    d = {'box_three_world_m': {'x': [r4(v) for v in x], 'y': [r4(v) for v in y], 'z': [r4(v) for v in z]}, 'materials': mats, 'what': what}
    if keep:
        d['note'] = keep
    return d


PUMP_MATS = ['M_SteelDark', 'M_PaintCream', 'M_Chrome', 'M_PaintRed', 'M_PaintGreen', 'M_Black', 'M_PumpLit', 'M_LetterWhite', 'M_LetterRed', 'M_LetterBlack',
             'M_PaintWhite', 'M_Alu', 'M_Brass', 'M_Rubber']
gmin = min(G.ground(G.IX_TOWN + dx, z) for dx in (-0.8, 0.8) for z in (G.ISL_Z0, G.ISL_Z1))
strip = [
    sbox((7989.15, 7990.35), (4.48, 6.76), (2051.79, 2053.01), PUMP_MATS, 'REGULAR-pumpa med slanger, pistoler og bokstaver', 'Samme boks som remove_regular_pump() i prepare_backyard.py (alt unntatt M_Concrete* og M_CurbYellow). I _NoRegularPump-varianten er den alt borte.'),
    sbox((7989.15, 7990.35), (r4(G.isl(2057.6) - 0.07), r4(G.isl(2057.6) + 2.21)), (2056.99, 2058.21), PUMP_MATS, 'den andre pumpa (DIESEL) med slanger, pistoler og bokstaver'),
    sbox((G.IX - 0.81, G.IX + 0.81), (r4(gmin - 0.13), r4(G.isl(G.ISL_Z1) + 0.01)), (G.ISL_Z0 - 0.01, G.ISL_Z1 + 0.01), ['M_Concrete', 'M_CurbYellow'], 'oya: kantstein, gule neser og topp',
         'Bare flater som ligger helt inne i boksen (som local()-testen i remove_regular_pump). Forplassens ruter er bredere enn boksen og blir staaende. Taksoyler, oljeboksstativ og luftstolpe staar igjen paa den nye toppen (samme hoyde).'),
    sbox((G.IX - 0.78, G.IX - 0.42), (r4(G.isl(2053.55) - 0.01), r4(G.isl(2053.55) + 1.32)), (2053.36, 2053.72), ['M_Galv', 'M_PaintBlue', 'M_Black', 'M_Rubber'], 'dagens boettestolpe med boette og nal'),
    sbox((G.IX - 0.35, G.IX + 0.35), (r4(G.ground(G.IX_TOWN, 2046.0) - 0.03), r4(G.ground(G.IX_TOWN, 2046.0) + 0.96)), (2045.65, 2046.35), ['M_PaintBlue', 'M_TrashBag'], 'dagens blaa soppeldunk ved nesa mot veien'),
]

cfg = {
    '_comment': 'MODEL-PLAN punkt 9 (bolge 2, 8. des 2026): pumpeoya. Laget av Tools/calicheservice/lift/pump_island (pump_geo.py, pump_paint.py, build_pump_island.py). Ikke koblet inn ennaa: integrasjonsagenten leser denne.',
    'name': 'pump_island', 'cvar': 's47.look.GasModels.PumpIsland', 'master_cvar': 's47.look.GasModels',
    'unreal_folder': '/Game/CalicheService/Lift/PumpIsland',
    'source': 'Tools/calicheservice/lift/pump_island/build_pump_island.py', 'import': 'Tools/calicheservice/lift/pump_island/import_pump_island.py',
    'exports_dir': '~/scratch-bm/night-20261207/lift/pump_island/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {'blender': 'x = tre-verdenens x (ost), y = -tre-verdenens z (nord; +z er sor mot butikken), z = opp',
             'unreal_local': 'X = tre x, Y = tre z, Z = tre y. Ingen rotasjon: sett komponenten paa S47Three::ToUE(pivot) med FRotator(0,0,0). Side vest (og bare den): FRotator(0,180,0).',
             'warning': 'Bruk IKKE Prop(): den sentrerer og skalerer etter bounding box. Sett posisjon etter pivot.'},
    'ground': {'note': 'Oya folger forplassens helling som i dag (topp = forplass + 0,24). Hoydene her er regnet fra samme hoydenett som stasjonens kilde (gs_ground.py); spillets GroundAt kan avvike noen millimeter.',
               'island_top_y_at_pumps': [r4(G.isl(z)) for z in G.PUMP_Z], 'island_top_y_ends': [r4(G.isl(G.ISL_Z0)), r4(G.isl(G.ISL_Z1))]},
    'island': part(isl_g, 'island', S['island']['lods'][0], pivot='forplassen midt under oya', pivot_three_world=[G.IX, r4(G.ISL_Y0), G.ISL_ZC],
                   collision={'in_fbx': True, 'names': ['UCX_SM_CalicheLift_PumpIsland_%02d' % i for i in range(1, 6)], 'what': 'tre skraa bokser langs oya og to halve tolvkanter paa nesene'},
                   outline='som i dag: 1,60 x 16,80 m, halvsirkler r 0,80; topp = forplass + 0,24, skjort til forplass - 0,05'),
    'dispenser': part(disp_g, 'disp', S['disp']['lods'][0], pivot='midt i fotavtrykket, paa oyas topp', footprint_m=[0.66, 1.00], height_m=2.10,
                      collision={'in_fbx': True, 'names': ['UCX_SM_CalicheLift_Dispenser_01'], 'box_m': [0.66, 1.00, 2.10]},
                      face_planes_local_x_m={'head_face': 0.315, 'glass': 0.317, 'bezel_front': 0.327, 'cabinet_face': 0.30, 'today_head_face': 0.315, 'today_black_panel': 0.319, 'today_bezel_front': 0.327, 'today_cabinet_face': 0.30},
                      window={'centre_height_over_island_top_m': 1.585, 'width_m': 0.54, 'height_m': 0.51, 'note': 'Samme vindu som i dag. Freeforms maalerplate (Face 0,348, 0,55 x 0,50) ligger 2,1 cm foran rammen som foer.'},
                      emissive_slot={'slot': 1, 'material': 'M_CalicheLift_PumpLit', 'what': 'lysskiltet i kronen (0,88 x 0,14 m paa hver langside), BC ganget med EmissiveFactor'},
                      grade_variants={'M_CalicheLift_Dispenser': 'REGULAR 89,9', 'M_CalicheLift_DispenserUnleaded': 'UNLEADED 94,9', 'M_CalicheLift_DispenserDiesel': 'DIESEL 92,9',
                                      'note': 'Ett nett for alle pumper. Sorten sitter i BC (krone, sparkesone, skilt, telleverk); N, R og M er felles. Lysskiltet (spor 1) maa ha samme variant: M_CalicheLift_PumpLit / PumpLitUnleaded / PumpLitDiesel.'}),
    'nozzle': part(noz_g, 'hose', pivot='der tuten henger i hylsa', pivot_in_dispenser_local_m=list(G.NOZ_PIVOT), moves=True,
                   pose='Hvile: samme rotasjon som pumpa (vestsiden yaw 180). Loftes fritt av spillet; slangens innlop er 0,30 m under pivot.'),
    'hose': part(hose_g, 'hose', pivot='pumpas pivot (slangen er modellert i pumpas koordinater, hvilestilling)', moves=False,
                 outlet_in_dispenser_local_m=list(G.HOSE_TOP), nozzle_end_in_dispenser_local_m=[r4(v) for v in G.HOSE_END]),
    'accessories': [part(kit[n], 'kit', pivot='nede, midt i fotavtrykket' if n != 'SM_CalicheLift_TowelBox' else 'bak, nede, midt paa (mot stolpen)') for n in kit],
    'pumps': pumps, 'placements': placements,
    'textures': {k: {'set': s['tex'], 'resolution': list(s['size']), 'px_per_m': round(s['base'] * s['f'], 1),
                     'files': {'base_color': s['tex'] + '_BC.png', 'normal_opengl': s['tex'] + '_N.png', 'normal_directx': s['tex'] + '_N_DX.png', 'roughness': s['tex'] + '_R.png', 'metallic': s['tex'] + '_M.png'}}
                 for k, s in S.items()},
    'texel_note': 'Forplassen 512 px/m. Pumpas glasserte ansikt, lysskilt og skiltplater har dobbel tetthet. Slange og pistol 1024 px/m (handteres tett paa).',
    'marks': marks, 'hose_code': hose_code, 'collision_blocks': blocks,
    'freeform': {'pump_point': [G.IX, 6.136, 2052.4], 'note': 'InstallPumpModel bytter i dag til en lisensiert pumpe (/Game/Licensed/TripoPump). Den er ikke brukt som kilde eller referanse her. Vil dere bruke lift-pumpa der: Base = PumpPoint() - (0,1.59,0) er pivoten, ingen skalering, ingen yaw; maalerplatene (Face .348, Height .50, Width .55) passer vinduet.'},
    'strip': strip,
    'strip_note': 'Tre-verdenens meter, som prepare_backyard.local(). En flate fjernes naar alle hjornene ligger i boksen og materialet staar i lista. Soylene (2049,0 og 2061,0), oljeboksstativet (2055,0) og luftstolpen (2062,45) skal bli staaende.',
}
cfg['textures']['disp']['files']['base_color_variants'] = {'Unleaded': 'T_CalicheLift_Dispenser_Unleaded_BC.png', 'Diesel': 'T_CalicheLift_Dispenser_Diesel_BC.png'}
os.makedirs(os.path.dirname(DST), exist_ok=True)
json.dump(cfg, open(DST, 'w'), indent=1)
print('skrev', DST)
for m in marks:
    for p in m['points']:
        print('  %-28s %-9s oykant %+.3f  pumpeskap %+.3f  naermeste nye del %+.3f (%s)' % (m['mark'], p['point'], p['to_island_edge_m'], p['to_pump_cabinet_m'], p['to_nearest_new_part_m'], p['nearest_new_part']))
