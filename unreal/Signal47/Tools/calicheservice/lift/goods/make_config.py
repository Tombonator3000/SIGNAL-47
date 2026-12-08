"""Skriver Config/Props/caliche_lift/goods.json og materials.json fra goods_spec (og metrics.json når Blender har målt).

  python3 make_config.py UTMAPPE
"""
import json
import os
import sys
from pathlib import Path

import goods_spec as G

HERE = Path(__file__).resolve().parent
CFG = HERE.parents[3] / 'Config/Props/caliche_lift'
OUT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else None
M = G.build_all()
L, used = G.pack()
metrics = json.loads((OUT / 'metrics.json').read_text())['meshes'] if OUT and (OUT / 'metrics.json').is_file() else {}
gondola = json.loads((CFG / 'gondola.json').read_text())
cooler = json.loads((CFG / 'cooler_wall.json').read_text())

# spillets mål i dag (S47MidnightProducts.cpp, SizeCm = bredde, dybde, høyde)
GAME_SIZE = dict(Crackers=[11, 6, 15], Batteries=[9, 3, 8], RoadAtlas=[23, 17, 1.5], WorkGloves=[15, 12, 2.8], MotorOil=[11, 11, 17], Cola=[7, 7, 12],
                 LampFuse=[9, 5, 3.5], Postcards=[15, 10, 1.5], HoseTape=[11, 11, 3.5], Peanuts=[9, 4, 13], FlashlightBulb=[7, 6, 6.5],
                 SparkPlug=[9.8, 3.8, 2.05], OrangeSoda=[7, 7, 12], MintGum=[7.9, 2.83, 1.3], SunflowerSeeds=[10, 4, 13])
RAIL = 0.035        # prisskinna og hyllekanten under dekket over tar 3,5 cm av åpningen i forkant

# fri høyde over hvert gondoldekk
clear = {}
for R, run in gondola['runs'].items():
    groups = {}
    for d in run['decks']:
        groups.setdefault(d['id'].rsplit('-', 1)[0], []).append(d)
    for g in groups.values():
        g.sort(key=lambda d: d['height_over_floor'])
        for a, b in zip(g, g[1:] + [None]):
            clear[a['id']] = round(b['height_over_floor'] - a['height_over_floor'] - RAIL, 3) if b else None


def measured(name, f0):
    if name in metrics:
        return metrics[name]['size'], metrics[name]['tris']
    lo, hi = G.bounds(f0)
    return [round(hi[i] - lo[i], 4) for i in range(3)], G.tri_count(f0)


units = []
for u in G.UNITS:
    m = M[u['mesh']]
    size, tris = measured(u['mesh'], m['lod0'])
    lod1 = u['mesh'] + '_LOD1' if m['lod1'] else None
    f = G.fits(u)
    need = u['size'][2] * 1.0 + 0.012
    d = dict(name=u['name'], mesh=u['mesh'], fbx=u['mesh'] + '.fbx', lod1_fbx=(lod1 + '.fbx') if lod1 else None,
             tris=tris, tris_lod1=(metrics.get(lod1, {}).get('tris') or G.tri_count(m['lod1'])) if lod1 else None,
             product=u['product'], game_name=u['game_name'], price_cents=u['cents'], section=u['section'], extra=u['extra'], brand=u['brand'], what=u['what'],
             size_m=size, footprint_m=[u['size'][0], u['size'][1]], height_m=u['size'][2],
             pivot='nederst i midten av fotavtrykket', front='Blender -Y (Unreal +Y etter import_recipe)',
             facings_wide=u['span'], stack_max=u['stack'], lean_back_deg=u['lean_deg'], fit=f,
             too_tall_for_gondola_decks=sorted(k for k, c in clear.items() if c is not None and c < need),
             game_size_cm_today=GAME_SIZE.get(u['product']), size_cm_for_game=[round(v * 100, 2) for v in u['size']])
    if u['name'] in G.PEG_HOLE:
        d['peg_hole_local_m'] = dict(x=G.PEG_HOLE[u['name']][0], z=G.PEG_HOLE[u['name']][1], diameter=0.0053)
    if u['note']:
        d['note'] = u['note']
    units.append(d)

cartons = []
for c in G.CARTONS:
    m = M[c['mesh']]
    size, tris = measured(c['mesh'], m['lod0'])
    cartons.append(dict(name=c['name'], mesh=c['mesh'], fbx=c['mesh'] + '.fbx', lod1_fbx=None, tris=tris, kind=c['kind'], section=c['section'] if c['kind'] != 'open_empty' else None,
                        size_m=size, body_m=list(G.CARTON), collision='UCX_%s_01' % c['mesh'],
                        content=G.CARTON_CONTENT.get(c['section'])))

# eksempel på hylleplan (brukes av preview_goods.py): gondol B, nordsiden, første seksjon, og kjølerens dør 1
N = None
planogram = {
    'gondola': {
        'B-N1-L4': ['PeanutsTin', 'PeanutsTin', 'PeanutsTin', 'SunflowerBag', 'SunflowerBag', 'MintGum', 'ChileCrackers', 'ChileCrackers'],
        'B-N1-L3': ['MotorOilCan', 'MotorOilCan', 'MotorOilCan', 'SparkPlugBox', 'LampFuseCard', 'BulbBox', 'HoseTape', 'HoseTape'],
        'B-N1-L2': ['X_ChiliCan', 'X_ChiliCan', 'X_ChiliCan', 'X_SoupBox', 'X_SoupBox', 'ChileCrackers', 'AABatteries', 'AABatteries'],
        'B-N1-L1': ['RoadAtlas', N, 'RoadAtlas', N, 'PostcardStack', 'PostcardStack', 'WorkGloves', 'WorkGloves'],
        'B-N1-L0': ['ColaCan', 'ColaCan', 'ColaCan', 'X_LemonLimeCan', 'X_LemonLimeCan', 'OrangeSodaCan', 'OrangeSodaCan', 'OrangeSodaCan'],
    },
    'cooler_door_1': {
        '4': ['OrangeSodaBottle'] * 5 + ['OrangeSodaCan'] * 5,
        '3': ['OrangeSodaBottle'] * 6 + ['ColaCan'] * 4,
        '2': ['ColaCan'] * 5 + ['X_LemonLimeCan'] * 5,
        '1': ['OrangeSodaCan'] * 4 + ['ColaCan'] * 3 + ['X_LemonLimeCan'] * 3,
        '0': ['OrangeSodaBottle'] * 10,
    },
    'note': 'Bare et eksempel til forhåndsvisningen. Spillets seksjoner og fronter står i FS47MidnightShelves::Facings.',
}

doc = dict(
    name='goods', cvar='s47.look.GasModels.Goods', master_cvar='s47.look.GasModels', unreal_dir='/Game/CalicheService/Lift/Goods',
    source='unreal/Signal47/Tools/calicheservice/lift/goods/build_goods.py', out_dir='~/scratch-bm/night-20261207/lift/goods/out',
    units_note='meter; FBX: 1 enhet = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    axes='Hver enhet: X bredde langs hyllekanten, Y dybde, Z opp. Pivot nederst i midten av fotavtrykket. Forsiden (hovedetiketten) vender mot Blender -Y; '
         'etter FBX-import med import_recipe blir det Unreal +Y (samme aksebytte som bølge 1: Unreal Y = -Blender Y). Må bekreftes ved første import: '
         'ChileCrackers har ordet LOBO stort på forsiden og strekkode på baksiden.',
    use='Én UInstancedStaticMeshComponent (eller HISM) per mesh, alle med samme materiale. En solgt enhet fjernes med RemoveInstance eller skjules ved å '
        'skalere forekomsten til 0. Rekkefølgen innen en facing: rad 0 står på facing-linja (forkanten), rad r står r * pitch_depth lenger inn langs -out.',
    material=dict(slot=G.MAT, row='materials.json', size_px=G.TEX, unit_px_per_m=G.UNIT_PPM, carton_px_per_m=G.CARTON_PPM, patches=len(L), atlas_rows_used=used,
                  textures=dict(base_color=G.TSET + '_BC.png', normal_opengl=G.TSET + '_N.png', normal_directx=G.TSET + '_N_DX.png', roughness=G.TSET + '_R.png', metallic=G.TSET + '_M.png'),
                  note='Ett felles atlas og ett materialspor for alle 19 enheter og 11 kartonger. Glass og blisterplast er malt (ugjennomsiktig) for å holde ett materiale.'),
    grids=dict(
        gondola=dict(facing_width=G.FACING_W, depths=G.DEPTHS, gap_between_units=dict(width=G.GAP_X, depth=G.GAP_Y), rail_allowance=RAIL,
                     rule='Enhetens midte i bredden: first_facing_front_left + along * (k + 0.5 * facings_wide) * facing_width (flere i bredden: fordel across_per_span jevnt i spennet). '
                          'Midten i dybden: -out * (footprint dybde / 2 + r * pitch_depth). Yaw slik at enhetens forside peker langs out.',
                     deck_clear_height_m=clear),
        cooler=dict(cell=G.COOLER_CELL, cols=G.COOLER_COLS, rows=G.COOLER_ROWS, clear_height_m=cooler['shelves']['clear_height_m'],
                    rule='Som cooler_wall.json facing_grid. Enheter med cells_wide 1 står i hver kolonne; forsiden mot glasset (rad 0).'),
        candy_rack=dict(decks_over_floor=[0.14, 0.44, 0.72], depth=0.24, note='Trådreolen på disken (counter.json): 0,24 m dyp. MintGum (3 i høyden), SunflowerBag, PeanutsTin og X-varene passer; '
                                                                             'bruk samme regel som gondolens gavlhylle (dybde 0,24).')),
    units=units, cartons=cartons, planogram_example=planogram,
    carton_inner_m=dict(width=G.CARTON[0] - 0.008, depth=G.CARTON[1] - 0.008, content_plane_below_rim=0.035,
                        note='CartonOpen_<Seksjon> har en malt flate med enhetenes topper 35 mm under kanten. CartonOpen_Empty har synlig bunn og kan fylles med ekte forekomster.'),
    integration_notes=[
        'Spillets SizeCm (S47MidnightProducts.cpp) passer ikke de nye formene: Prop() skalerer meshets boks til SizeCm. Sett SizeCm lik size_cm_for_game per enhet, eller plasser forekomstene uskalert.',
        'OrangeSoda har to former (flaske og boks). Spillet har én vare; bruk flaska i kjøleren og boksen som variant, eller bare én av dem.',
        'Peanuts er nå en boks (8,6 cm bred) og ikke en flat pakke (9 x 4 cm): fire i bredden trenger 36 cm, ikke 42 cm som dagens Pitch gir; fire facinger à 11 cm passer.',
        'WorkGloves, PostcardStack og RoadAtlas er laget smalere enn spillets mål for å gå i 11 cm-rutenettet (atlaset tar to facinger).',
        'AABatteries står på høykant (blisterkort); spillet har bLayFlat = true for batterier. Kortet kan også legges flatt: roter 90 grader om X, da er målene 8,5 x 12 x 1,7 cm.',
        'Prislappene er malt med prisene fra S47MidnightProducts.cpp (price_cents). Endres en pris i spillet, må paint_goods.py kjøres på nytt.',
        'Kartongene har UCX-boks (kroppen 0,36 x 0,26 x 0,22 m, uten klaffene). Enhetene har ingen kollisjon.',
        'Fjerning av bakte varer fra SM_CalicheBackyard er ikke en del av dette objektet: M_Goods og de andre varematerialene (keep-listene i gondola.json og cooler_wall.json) må strippes når enhetene tar over en hylle.',
    ],
    files=sorted([u['fbx'] for u in units] + [u['lod1_fbx'] for u in units if u['lod1_fbx']] + [c['fbx'] for c in cartons]
                 + [G.TSET + s for s in ('_BC.png', '_N.png', '_N_DX.png', '_R.png', '_M.png')]),
)
(CFG / 'goods.json').write_text(json.dumps(doc, indent=1, ensure_ascii=False) + '\n')
rows = [dict(name=G.MAT, base_color=[1, 1, 1, 1], roughness=0.5, metallic=0.0, specular=0.5, normal_strength=1.0, two_sided=False,
             textures=dict(base_color=G.TSET + '_BC.png', normal=G.TSET + '_N_DX.png', roughness=G.TSET + '_R.png', metallic=G.TSET + '_M.png'),
             note='import_recipe.material() setter flip_green_channel = False, derfor DirectX-kartet (N_DX). ' + G.TSET + '_N.png er samme kart i OpenGL (+Y).')]
(HERE / 'materials.json').write_text(json.dumps(rows, indent=1, ensure_ascii=False) + '\n')
print('skrev', CFG / 'goods.json', 'med', len(units), 'enheter og', len(cartons), 'kartonger;', 'målt i Blender' if metrics else 'tall fra spec (ikke målt i Blender ennå)')
