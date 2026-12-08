# Skriver Config/Props/caliche_lift/counter.json fra malte tall (build_report.json, verify_report.json).
#   python3 make_config.py [UTMAPPE]
import json, os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import counter_geo as CG

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else Path.home() / 'scratch-bm/night-20261207/lift/counter/out')
rep = json.loads((OUT / 'build_report.json').read_text())
PX, FLO, PZ = CG.PIVOT_TOWN
STATION = (7983.3441, 3.94, 2064.9075)          # gasStation 'at' i town.json (tre-verden)
r3 = lambda v: [round(x, 4) for x in v]


def three(x, h, z): return r3((x + 8000, FLO + h, z))


def part(name, slots, ucx):
    a, b = rep['fbx'][name], rep['fbx'][name + '_LOD1']
    return {'mesh': name, 'fbx': name + '.fbx', 'lod1_fbx': name + '_LOD1.fbx', 'slots': slots, 'lod_triangles': [a['tris'], b['tris']],
            'bounds_local_m': [a['min'], a['max']], 'ucx_boxes': ucx, 'nanite': False}


def strip(x0, x1, z0, z1, h1, mats, why):
    return {'box_three_world_m': {'x': [round(x0 + 8000, 3), round(x1 + 8000, 3)], 'y': [round(FLO - 0.005, 4), round(FLO + h1, 4)], 'z': [z0, z1]},
            'materials': mats, 'what': why}


def rack(i, x, z, yaw, L, along, front, fp):
    return {'id': 'candy_rack_%d' % i, 'mesh': 'SM_CalicheLift_CandyRack', 'town_m': r3((x, FLO, z)), 'three_world_m': three(x, 0, z),
            'station_local_m': r3((x + 8000 - STATION[0], FLO - STATION[1], z - STATION[2])),
            'yaw_blender_deg': yaw, 'yaw_unreal_deg': -yaw, 'scale': [round(L / 1.9, 5), 1, 1], 'length_m': L,
            'along_town_xz': along, 'front_town_xz': front, 'footprint_town': fp}


cfg = {
    'name': 'counter',
    'cvar': 's47.look.GasModels.Counter',
    'master_cvar': 's47.look.GasModels',
    'unreal_dir': '/Game/CalicheService/Lift/Counter',
    'source': 'unreal/Signal47/Tools/calicheservice/lift/counter/build_counter.py',
    'out_dir': '~/scratch-bm/night-20261207/lift/counter/out',
    'units': 'meter; FBX: 1 enhet = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    'axes': 'Blender X = bylokal +x, Blender Y = bylokal -z, Blender Z = opp (samme regel som prepare_backyard.local()). Etter FBX-import '
            '(import_recipe.import_mesh): Unreal X = x, Y = z, Z = opp, i cm. yaw_unreal_deg = -yaw_blender_deg.',
    'three_world': 'x = bylokal x + 8000, y = hoyde, z = bylokal z (som placement.json three_world)',
    'floor_y': FLO,
    'top_y': round(FLO + CG.TOP, 4),
    'parts': [part('SM_CalicheLift_Counter', [CG.MW, CG.MT, CG.MK], 2), part('SM_CalicheLift_CandyRack', ['M_CalicheLift_CandyRack'], 0)],
    'placement': {
        'counter': {
            'mesh': 'SM_CalicheLift_Counter', 'pivot': 'gulvet (FLO), midt i diskens fotavtrykk', 'town_m': r3((PX, FLO, PZ)), 'three_world_m': three(PX, 0, PZ),
            'station_local_m': r3((PX + 8000 - STATION[0], FLO - STATION[1], PZ - STATION[2])), 'yaw_blender_deg': 0, 'yaw_unreal_deg': 0, 'scale': [1, 1, 1],
            'note': 'Samme akser og rotasjon som stasjonsmeshet (gasStation / SM_CalicheBackyard); station_local_m er forskyvningen fra stasjonens pivot i dens egne meter.',
            'footprint_town': {'long_run_body': {'x': [-20.72, -20.02], 'z': [2070.45, 2076.30]}, 'return_body': {'x': [-20.72, -17.20], 'z': [2069.78, 2070.45]},
                               'top_outline': {'customer_overhang_m': 0.03, 'attendant_overhang_m': 0.02, 'x': [-20.75, -17.20], 'z': [2069.75, 2076.33]}, 'height_m': CG.TOP},
        },
        'candy_racks': [
            rack(0, -20.845, 2071.6, -90, 2.0, [0, 1], [-1, 0], {'x': [-20.97, -20.72], 'z': [2070.6, 2072.6]}),
            rack(1, -20.845, 2075.15, -90, 1.9, [0, 1], [-1, 0], {'x': [-20.97, -20.72], 'z': [2074.2, 2076.1]}),
            rack(2, -19.60, 2069.655, 180, 1.9, [-1, 0], [0, -1], {'x': [-20.55, -18.65], 'z': [2069.53, 2069.78]}),
        ],
        'candy_rack_note': 'Ett mesh, 1.90 m; den forste er 2.00 m og skaleres 1.0526 langs lokal X. Pivot nederst midt i fotavtrykket (1.90 x 0.25). '
                           'Lokal +Y (Blender) er ryggen mot disken, -Y er forkanten mot kunden. along_town_xz er lokal +X, front_town_xz er lokal -Y, begge i bylokale (x, z).',
    },
    'heights_over_floor_m': {'top': CG.TOP, 'top_underside': CG.BODY_TOP, 'candy_decks': [0.14, 0.44, 0.72], 'candy_rack_top': 0.90, 'kick': 0.09},
    'kept': {
        'TOPY': 'Disktoppen er plan i hoyde FLO + 0.95 = 6.3955 over hele flaten, ogsa kantlista (den gamle lista sto 6 mm opp; den nye er i flukt).',
        'card_patch': {'x': [-20.62, -20.12], 'z': [2073.2, 2073.5], 'kept_clear': {'x': [-20.72, -20.02], 'z': [2072.75, 2073.95]}, 'note': 'Ingen geometri pa toppen. Arkskjoten i laminatet ligger pa z 2074.052, utenfor den frie sonen.'},
        'attendant_clear': 'x -18.2..-17.2, z 2072.45..2073.55: urort (disken har samme fotavtrykk).',
        'walk_rects_station_local': [[-4.094, -3.344, 5.443, 11.423], [-4.094, -0.544, 4.843, 5.543]],
        'walk_rect_note': 'Kroppen og kundesidens overheng ligger innenfor. Returens topp henger 2 cm ut pa betjentsiden (til lokal z 5.5625), i hoyde 0.91 til 0.95; '
                          'den gamle hadde ikke overheng der. Vil integratoren ha det dekket: utvid rektangel to til [-4.094, -0.544, 4.843, 5.563].',
        'candy_goods': 'Godteriet (M_Goods) blir i Station. Tradhyllenes overkant er noyaktig 0.14, 0.44 og 0.72 over FLO, og varene far plass i dybden 0 til 0.24 fra diskflaten.',
    },
    'strip': [
        strip(-20.78, -19.99, 2070.44, 2076.34, 0.957, ['M_WoodPanel', 'M_Laminate', 'M_Black', 'M_WoodTop'], 'langlopet: panel, laminat, sparkelist, kantlist'),
        strip(-20.78, -17.195, 2069.72, 2070.46, 0.957, ['M_WoodPanel', 'M_Laminate', 'M_Black', 'M_WoodTop'], 'returen: panel, laminat, sparkelist, kantlist'),
        strip(-20.985, -20.71, 2070.585, 2072.615, 0.905, ['M_Wire'], 'godterireol, diskens kundeflate sor'),
        strip(-20.985, -20.71, 2074.185, 2076.115, 0.905, ['M_Wire'], 'godterireol, diskens kundeflate nord'),
        strip(-20.565, -18.635, 2069.515, 2069.79, 0.905, ['M_Wire'], 'godterireol, returen'),
    ],
    'strip_note': 'Fjern bare flater med de oppgitte materialene der alle hjorner ligger i boksen. Glass, krukker, lightere, trinnstativet, sigaretthylla og godteriet (M_Goods) '
                  'blir staende. y-taket 0.957 over FLO tar den gamle kantlista (til 0.956), men ikke ting som star pa disken. Kilde: gs_interior.py:120-125, gs_shop.py:535-559.',
    'collision': {'counter': 'To UCX-bokser i samme FBX (UCX_SM_CalicheLift_Counter_01 langlop, _02 retur), hele hoyden 0 til 0.95 med toppens overheng. Gangkollisjonen er fortsatt rektanglene i town.json.',
                  'candy_rack': 'Ingen; dekkes av gangrektanglene [-4.314, -4.064, 5.693, 7.693], [-4.314, -4.064, 9.293, 11.193] og [-3.894, -1.994, 4.623, 4.873].'},
    'material': {
        'rows': 'materials.json',
        'slots': {
            CG.MW: 'treverk og alt annet pa kroppen: panel, kantlist, ramme, skuffer, skyvedorer, beslag, nattsafe, esker (settet T_CalicheLift_Counter, 4096 x 4096)',
            CG.MT: 'bare laminatflaten (settet T_CalicheLift_CounterTop, 4096 x 2048)',
            CG.MK: 'svart vinyllist og sparkefelt (samme sett som CounterWood)',
            'M_CalicheLift_CandyRack': 'godterireolen (settet T_CalicheLift_CandyRack, 2048 x 2048)',
        },
        'textures': {k: {'base_color': 'T_CalicheLift_%s_BC.png' % k, 'normal_opengl': 'T_CalicheLift_%s_N.png' % k, 'normal_directx': 'T_CalicheLift_%s_N_DX.png' % k,
                         'roughness': 'T_CalicheLift_%s_R.png' % k, 'metallic': 'T_CalicheLift_%s_M.png' % k} for k in ('Counter', 'CounterTop', 'CandyRack')},
        'px_per_m': {k: round(v) for k, v in rep['density_px_per_m'].items()},
        'L06_note': 'S47StationSurfaces (L-06) lager MID pa M_WoodTop, M_Laminate og M_WoodPanel. Disse nye navnene treffes ikke, sa ingenting dobles; vil L-06 styre glansen pa den nye toppen, ma M_CalicheLift_CounterTop legges til der.',
    },
    'integration_notes': [
        'Betjentsiden har apne rom, 30 cm dype (kroppen er 70 cm). Alt spillet i dag gjemmer inne i den gamle boksen naermere betjentflaten enn 30 cm, vil synes.',
        'Nattsafen, skuffene, skyvedorene og eskene under disken er del av meshet og kan ikke brukes.',
        'Bevisbilder: kassa-spiller og reol-gang (kjoel viser hjornet mot dora).',
    ],
}
dst = HERE.parents[3] / 'Config/Props/caliche_lift/counter.json'
dst.write_text(json.dumps(cfg, indent=1, ensure_ascii=False) + '\n')
print('skrev', dst)
