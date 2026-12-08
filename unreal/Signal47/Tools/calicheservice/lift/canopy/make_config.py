"""Writes Config/Props/caliche_lift/canopy.json from canopy_spec.py and the build's own measurements (build_report.json).
Plain Python:  python3 make_config.py [OUTDIR]"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import canopy_spec as SP

OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.expanduser('~/scratch-bm/night-20261207/lift/canopy/out')
DEST = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/canopy.json'))
rep = json.load(open(os.path.join(OUT, 'build_report.json'))) if os.path.exists(os.path.join(OUT, 'build_report.json')) else None


def part(name, **more):
    d = {'mesh': name, 'fbx': name + '.fbx', 'lod1_fbx': name + '_LOD1.fbx'}
    if rep:
        m, l = rep['meshes'][name], rep['lod1'][name + '_LOD1']
        d.update(slots=m['slots'], lod_triangles=[m['tris'], l['tris']], bounds_local_m=[m['min_m'], m['max_m']])
    d.update(nanite=False, **more)
    return d


r3 = lambda v: [round(x, 4) for x in v]
deck_town = SP.DECK_PIVOT_TOWN
cfg = {
    '_comment': 'Brief J (MODEL-PLAN punkt 10, bølge 2, 8. des 2026): kalesjen over forplassen. Laget av lift/canopy/make_config.py. Ikke koblet inn ennå: integrasjonsagenten leser denne.',
    'name': 'canopy',
    'cvar': 's47.look.GasModels.Canopy',
    'master_cvar': 's47.look.GasModels',
    'unreal_dir': '/Game/CalicheService/Lift/Canopy',
    'source': 'unreal/Signal47/Tools/calicheservice/lift/canopy/ (canopy_spec.py, canopy_paint.py, canopy_geo.py, build_canopy.py)',
    'import': 'unreal/Signal47/Tools/calicheservice/lift/canopy/import_canopy.py (ikke kjørt)',
    'out_dir': '~/scratch-bm/night-20261207/lift/canopy/out',
    'units': 'meter; FBX: 1 enhet = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    'axes': 'Blender X = bylokal +x, Blender Y = bylokal -z, Blender Z = opp (samme regel som bølge 1 og prepare_backyard.local()). Etter FBX-import (import_recipe.import_mesh): Unreal X = x, Y = z, Z = opp, i cm. yaw_unreal_deg = -yaw_blender_deg.',
    'three_world': 'x = bylokal x + 8000, y = høyde, z = bylokal z (som placement.json three_world)',
    'kept_from_today': {
        'outer_town': {'x': [SP.CX0, SP.CX1], 'z': [SP.CZ0, SP.CZ1], 'with_coping': 0.015},
        'soffit_y': round(SP.SOF, 4), 'fascia_y': [SP.FB, SP.FT], 'coping_top_y': round(SP.FT + SP.COPING_H, 4),
        'posts_town_xz': [[SP.IX, z] for z in SP.POST_Z], 'post_square_m': 2 * SP.POST_HALF, 'post_start_y': list(SP.POST_Y0),
        'fixtures': {'rows_town_x': list(SP.ROWS), 'middles_town_z': list(SP.FZS), 'housing_m': [SP.FIX_W, SP.FIX_L, SP.FIX_DEPTH], 'lowest_under_soffit_m': SP.LENS_DROP},
        'lights': 'town.json gasCanopyTubes er urørt: lysene henger på den komponenten og står der de sto (y 8,54 til 8,72).',
        'source_lines': '~/Assets/signal47-free/own/gas_station/src/gas_station.py 367-427, gs_ground.py',
    },
    'parts': [
        part('SM_CalicheLift_CanopyDeck', role='dekke, himling, frontbånd, skiltkasser, renne, nedløp, rør og bokser for strøm', collision='ingen (4,3 m over bakken; gangkollisjonen er rektanglene i town.json)', ucx_boxes=0),
        part('SM_CalicheLift_CanopyColumn', role='søyle med fotplate, bolter og påstøp; to forekomster', collision='UCX: søyle 0,36 x 0,36 og fot 0,60 x 0,60 x 0,07', ucx_boxes=2),
        part('SM_CalicheLift_CanopyFixture', role='armaturhus med ramme, hengsler, låser og døde insekter; åtte forekomster', collision='ingen', ucx_boxes=0),
        part('SM_CalicheLift_CanopyLamp', role='linse, begge rør lyser (seks forekomster)', collision='ingen', ucx_boxes=0),
        part('SM_CalicheLift_CanopyLampHalfDead', role='linse, +x-røret er dødt (én forekomst)', collision='ingen', ucx_boxes=0),
        part('SM_CalicheLift_CanopyLampFlicker', role='linse, begge rør flimrer (én forekomst)', collision='ingen', ucx_boxes=0),
    ],
    'placement': {
        'note': 'Alle deler står med yaw 0 unntatt nordsøylen (180 grader, så skrapene ikke står likt på begge). Pivot per del står under. station_local_m er forskyvningen fra gasStation-pivoten (town.json at).',
        'deck': {'mesh': 'SM_CalicheLift_CanopyDeck', 'pivot': 'midt i kalesjen, i himlingsplanet (undersiden)', 'town_m': r3(deck_town), 'three_world_m': SP.three_world(deck_town),
                 'station_local_m': SP.station_local(deck_town), 'yaw_blender_deg': 0, 'yaw_unreal_deg': 0},
        'columns': [{'id': c['id'], 'mesh': 'SM_CalicheLift_CanopyColumn', 'pivot': 'midt i fotavtrykket, 2 cm under øyas topp (der dagens søyle starter)',
                     'town_m': r3(c['town']), 'three_world_m': SP.three_world(c['town']), 'station_local_m': SP.station_local(c['town']),
                     'yaw_blender_deg': c['yaw_blender_deg'], 'yaw_unreal_deg': -c['yaw_blender_deg'], 'pivot_to_soffit_m': c['to_soffit'],
                     'collide': True} for c in SP.COLUMNS],
        'column_note': 'Ett mesh, 4,30 m høyt. Toppen går 4 cm (nord) og 23 cm (sør) opp i dekket og er skjult der; kragen rundt søylen i himlingen ligger i dekkmeshet. Øya heller, derfor to ulike starthøyder.',
        'fixtures': [{'id': f['id'], 'mesh': 'SM_CalicheLift_CanopyFixture', 'pivot': 'himlingsplanet, midt i armaturen', 'town_m': r3(f['town']),
                      'three_world_m': SP.three_world(f['town']), 'station_local_m': SP.station_local(f['town']), 'yaw_blender_deg': 0, 'yaw_unreal_deg': 0,
                      'along': 'z', 'lamp': {'mesh': f['lamp'], 'same_transform': True, 'glow_slots': SP.LAMP_SLOTS[f['lamp']], 'why': f['why']}} for f in SP.FIXTURES],
    },
    'tube_glow': {
        'rule': 'Linsen er eget mesh med bare lysende flater. Spornavnene er de samme som gas_station_CanopyTubes har i dag: M_TubeLens (stripen under hvert rør), M_TubeBody (akrylen), M_TubeDead og M_TubeDeadBody (dødt rør), M_TubeFlicker og M_TubeFlickerBody. Sett gasCanopyTubes-komponentens egne materialinstanser (dem AS47Props::AddLit lager med CreateDynamicMaterialInstance) på sporene med samme navn, slik S47CalicheLift gjør for gasInsideTubes. Da styrer AddLit/ApplyLit, flimmeret (lit.flicker = TubeFlicker), emissive_tint og L-04 (S47StationExterior glow_tint) gløden uten ny lyskode.',
        'old_mesh': 'gasCanopyTubes-komponenten må bli stående (lysene er festet til den og materialinstansene bor der). Skjul bare dens eget mesh når bryteren er 1 (SetVisibility(false) uten å la det gå videre til barna), og vis lift-linsene i stedet; følg komponentens synlighet som for gasInsideTubes.',
        'fallback': 'Brukes ikke lift-linsene, kan gas_station_CanopyTubes stå synlig sammen med de nye husene: den gamle linsen (halv bredde 0,15, til 0,15 under himlingen) ligger 4 mm utenfor den nye rammens åpning og vil skjære litt i rammen.',
        'lens_in_fixture_m': {'half_width': SP.LENS_HW, 'half_length': SP.LENS_HL, 'lowest_z': SP.LENS_Z, 'hot_streak_at_x': [-SP.HOT_AT, SP.HOT_AT], 'hot_streak_half_width': SP.HOT_HALF},
    },
    'sign_box': {
        'slot': SP.M_SIGN,
        'where': 'to lyskasser i dekkmeshet: østsiden (mot veien), midt på, og nordenden (mot veiskiltet). 3,60 x 0,52 m, ramma 15 mm utenfor frontplaten (like langt som beslaget på toppen, så ytre mål er uendret).',
        'material': 'Egen rad i materials.json: samme teksturer som dekket, emission [1, 0.93, 0.80] x 3.0 gjennom parameteren EmissiveFactor ganget med fargekartet (import_recipe.material gjør det når emission_strength > 0). Fargekartet har MESA-merket (oppdiktet), gulnet akryl, en nyere og hvitere plate til høyre, støv og døde insekter langs bunnen.',
        'driving': 'Lyser fast etter importen. Skal skiltet følge flomlysplanen og strømbrudd som rørene, lag en MID på sporet og gang EmissiveFactor med samme K som AS47Props::ApplyLit bruker for gasCanopyTubes (parameternavnet er det samme som lit-koden leser). Ikke koblet av modellagenten.',
        'emission_strength_note': '3.0 er et utgangspunkt, sett i Blender under AgX. Juster i spillet mot neonskiltet (M_SignWhite hadde 7.0, M_PanelWhite 4.5).',
    },
    'material': {
        'rows': 'materials.json',
        'sets': {
            'M_CalicheLift_Canopy': {'textures': 'T_CalicheLift_Canopy_{BC,N,N_DX,R,M}.png', 'size_px': [4096, 4096], 'px_per_m': round(4096 / 8.08, 1),
                                      'note': 'Trimark: 8 malte himlingsplater deles av 46, 4 frontbånd på 8 m flislegges rundt, rør og klammer flislegges. Taket oppå er malt i 8 % tetthet (40 px/m).'},
            'M_CalicheLift_CanopySignLit': {'textures': 'som M_CalicheLift_Canopy', 'emissive': True},
            'M_CalicheLift_CanopyColumn': {'textures': 'T_CalicheLift_CanopyColumn_{BC,N,N_DX,R,M}.png', 'size_px': [2048, 2048], 'px_per_m': {'under 1,30 m': 960, 'over 1,30 m': 480}},
            'M_CalicheLift_CanopyFixture': {'textures': 'T_CalicheLift_CanopyFixture_{BC,N,N_DX,R,M}.png', 'size_px': [2048, 512], 'px_per_m': 640},
        },
        'normal': '_N er OpenGL (+Y), _N_DX samme kart med grønn snudd; materials.json bruker _N_DX, normal_strength 1.0',
    },
    'strip': [
        {'id': 'deck', 'what': 'frontbånd, innside, beslag, himling, tak, armaturhus, linserammer, strømrør, insektflekker',
         'materials': ['M_Fascia', 'M_PaintWhite', 'M_Galv', 'M_Soffit', 'M_Roof', 'M_Black'],
         'min_three_world': [round(8000 + SP.CX0 - 0.03, 3), 8.59, round(SP.CZ0 - 0.03, 3)],
         'max_three_world': [round(8000 + SP.CX1 + 0.03, 3), 9.50, round(SP.CZ1 + 0.03, 3)]},
    ] + [
        {'id': 'post ' + c['id'], 'what': 'søyle (rød fot, hvit over), fotplate' + (', nedløpsrør' if i == 1 else ''),
         'materials': ['M_PaintRed', 'M_PaintWhite', 'M_Galv'],
         'min_three_world': [round(8000 + SP.IX - 0.27, 3), round(SP.POST_Y0[i] - 0.03, 3), round(SP.POST_Z[i] - 0.27, 3)],
         'max_three_world': [round(8000 + SP.IX + 0.30, 3), round(SP.SOF + 0.01, 3), round(SP.POST_Z[i] + 0.27, 3)]}
        for i, c in enumerate(SP.COLUMNS)
    ],
    'strip_rule': 'Samme regel som lift_strip() i prepare_backyard.py: en flate går når alle hjørnene ligger i unionen av boksene som tar materialet dens. Søylenes hvite del går fra søyleboksen opp i dekkboksen (unionen dekker den). gas_station_CanopyTubes er eget objekt og strippes ikke: se tube_glow.old_mesh. Kontrollert mot Toms kilde med check_strip.py (tallene står i README).',
    'proof': ['forplass-veien', 'forplass-hoyt', 'skilt-naer'],
}
if rep:
    cfg['measured'] = {'density_px_per_m': rep['density_px_per_m'], 'fixture_with_lens_tris': rep['fixture_with_lens_tris'], 'fbx_read_back_all_same': rep['fbx_read_back_all_same']}
os.makedirs(os.path.dirname(DEST), exist_ok=True)
json.dump(cfg, open(DEST, 'w'), indent=1, ensure_ascii=False)
open(DEST, 'a').write('\n')
print('wrote', DEST, 'with measurements' if rep else 'WITHOUT measurements (no build_report.json yet)')
