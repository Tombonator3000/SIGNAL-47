"""Skriver Config/Props/caliche_lift/cooler_wall.json fra tallene i cooler_geom.py og build_stats.json.

  python3 make_config.py UTMAPPE      (vanlig Python, etter build_cooler_wall.py)
"""
import json, sys
from pathlib import Path
import cooler_geom as cg

OUT = Path(sys.argv[1])
HERE = Path(__file__).resolve().parent
stats = json.loads((OUT / 'build_stats.json').read_text())
parts, atlas, spec = cg.build()
FLO = 5.4455
OX, OZ = -26.40, 2069.70          # kassas origo i bylokale meter (midt på fotavtrykket, på gulvet)


def town(p):
    """Kassas Blender-meter -> bylokal (x, høyde, z)."""
    return [round(OX - p[1], 4), round(FLO + p[2], 4), round(OZ - p[0], 4)]


def ue(p):
    """Kassas Blender-meter -> meshets egne Unreal-cm etter import (x, -y, z)."""
    return [round(p[0] * 100, 2), round(-p[1] * 100, 2), round(p[2] * 100, 2)]


def part(key, extra):
    name = parts[key].name
    m, m1 = stats['meshes'][name], stats['meshes'][name + '_LOD1']
    d = {'mesh': name, 'fbx': name + '.fbx', 'lod1_fbx': name + '_LOD1.fbx', 'slots': m['slots'], 'lod_triangles': [m['tris'], m1['tris']],
         'bounds_local_m': [m['min_m'], m['max_m']], 'ucx_boxes': m['ucx'],
         'ucx_local_m': [[list(lo), list(hi)] for lo, hi in parts[key].ucx]}
    d.update(extra)
    return d


clear = [round(b - a - 0.014, 3) for a, b in zip(cg.SHELF_Z, cg.SHELF_Z[1:])] + [round(1.845 - cg.SHELF_Z[-1], 3)]
cfg = {
    'name': 'cooler_wall',
    'cvar': 's47.look.GasModels.Cooler',
    'master_cvar': 's47.look.GasModels',
    'unreal_dir': '/Game/CalicheService/Lift/CoolerWall',
    'source': 'unreal/Signal47/Tools/calicheservice/lift/cooler_wall/build_cooler_wall.py',
    'out_dir': '~/scratch-bm/night-20261207/lift/cooler_wall/out',
    'units': 'meter; FBX: 1 enhet = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    'axes': 'Kassas Blender-akser: X langs veggen, Y dybde (front -0,40, bak +0,40), Z opp, origo midt på fotavtrykket på gulvet. '
            'Bylokal x = -26,40 - Y, z = 2069,70 - X, høyde = 5,4455 + Z (fronten vender mot bylokal +x, X peker mot lavere z). '
            'Etter FBX-import har meshet Unreal-aksene (X, -Y, Z) i cm, og kassa settes med yaw -90 grader (yaw_blender +90).',
    'three_world': 'x = bylokal x + 8000, y = høyde, z = bylokal z (som placement.json three_world)',
    'floor_y': FLO,
    'placement': {'town_m': [OX, FLO, OZ], 'three_world_m': [OX + 8000, FLO, OZ], 'yaw_blender_deg': 90, 'yaw_unreal_deg': -90,
                  'footprint_town': {'x': [-26.80, -26.00], 'z': [2068.00, 2071.40], 'height_m': cg.H},
                  'walk_rect_station_local': [-10.174, -9.314, 3.063, 6.523],
                  'note': 'Fotavtrykket er uendret (3,40 x 0,80 x 2,24 m). Håndtakene stikker 4,6 cm foran dørplanet (kilden: 3,5 cm), hengslene 1,4 cm.'},
    'material': {
        'rows': 'materials.json',
        'slots': {
            'M_CoolerLit': 'lysrør (5) og lysskilt; navnet er det StepExposure og L-09 leter etter (inneholder CoolerLit, har EmissiveFactor). '
                           'StepExposure leser i dag sporet på stasjonsmeshet og må også lage MID på SM_CalicheLift_CoolerCase.',
            'M_CalicheLift_CoolerFrame': 'alt annet (lakk, aluminium, tråd, gummi, plast) fra samme 4K-sett',
            'M_CalicheLift_CoolerGlass': 'ett glassplan per dør, translucent, uten tekstur'},
        'textures': {'base_color': 'T_CalicheLift_Cooler_BC.png', 'normal_opengl': 'T_CalicheLift_Cooler_N.png', 'normal_directx': 'T_CalicheLift_Cooler_N_DX.png',
                     'roughness': 'T_CalicheLift_Cooler_R.png', 'metallic': 'T_CalicheLift_Cooler_M.png'},
        'size_px': cg.S, 'px_per_m': cg.PPM, 'px_per_m_interior_liner': cg.PPM // 2,
        'note': 'Ett felles atlas for kasse, dør og hylle. AO er ganget inn i BC. Skilteksten ICE COLD / DRINKS / MILK / JUICE er tekstur.'},
    'parts': [
        part('case', {'pivot': 'nederst i midten av fotavtrykket', 'instances': 1}),
        part('door', {'pivot': 'på hengselaksen i gulvhøyde; bladet strekker seg mot meshets -X, fronten ligger 0,7 cm bak aksen', 'instances': 4}),
        part('shelf', {'pivot': 'midt i dørfeltet på tvers, kassas Y = 0 i dybden, Z = ståflaten (overkant tråd)', 'instances': 20}),
    ],
    'doors': {
        'mesh': parts['door'].name,
        'blade_m': {'width': round(-spec['door']['x0'], 4), 'height': round(spec['door']['z1'] - spec['door']['z0'], 4), 'thickness': 0.038, 'gap_between': 2 * cg.GAP},
        'hinge_side': 'alle fire er hengslet på samme side: kassas +X-kant av hvert felt (laveste bylokale z). Kilden hadde annenhver speilet; ett instansert blad gir én hengselside.',
        'open': {'axis': 'Z (opp) gjennom pivoten', 'blender_deg': '0 lukket, +90 helt åpen', 'unreal_relative_yaw_deg': '0 lukket, -90 helt åpen (regnet ut fra aksebyttet, må bekreftes i motoren)',
                 'max_deg': 100, 'note': 'Bladet svinger fritt ut foran dørplanet; ingen del krysser nabodøra eller karmstolpen mellom 0 og 100 grader.'},
        'handle': {'local_m': [round(spec['door']['x0'] + 0.025, 4), -0.032, 1.10], 'length_m': 0.80, 'note': 'gripepunkt i dørens egne meter (midt på håndtaket)'},
        'instances': [{'door': d['door'], 'hinge_local_m': d['hinge_m'], 'hinge_mesh_cm': ue(d['hinge_m']), 'hinge_town_m': town(d['hinge_m']),
                       'opening_town_z': [round(OZ - cg.bay_x(d['door']) - cg.DW / 2, 4), round(OZ - cg.bay_x(d['door']) + cg.DW / 2, 4)]} for d in spec['doors']],
    },
    'shelves': {
        'mesh': parts['shelf'].name,
        'levels_above_floor_m': list(cg.SHELF_Z),
        'levels_note': 'Samme høyder som gs_shop.py SHL (0,14 0,50 0,84 1,18 1,52). Nederste nivå er nå også en trådhylle, over en senket bunn på 0,105.',
        'clear_height_m': clear,
        'size_m': {'width': cg.SHELF_W, 'depth': round(cg.SHELF_Y1 - cg.SHELF_Y0, 3), 'wire_pitch': 0.025, 'wire_diameter': 0.005},
        'instances': [{'door': s['door'], 'level': s['level'], 'at_local_m': s['at_m'], 'at_mesh_cm': ue(s['at_m']), 'at_town_m': town(s['at_m'])} for s in spec['shelves']],
    },
    'facing_grid': {
        'facing_width': cg.FACING_W, 'facing_depth': cg.FACING_D, 'facings_per_shelf': cg.FACING_COLS, 'rows_deep': cg.FACING_ROWS,
        'units_per_shelf': cg.FACING_COLS * cg.FACING_ROWS, 'shelves': 20, 'units_total': 20 * cg.FACING_COLS * cg.FACING_ROWS,
        'first_slot_shelf_local_m': [cg.FACING_X0, cg.FACING_Y0, 0.0],
        'rule': 'Plass (kolonne c 0..9, rad r 0..8) på en hylle har midten i hyllens egne meter (first_x + c * facing_width, first_y + r * facing_depth, 0). '
                'Rad 0 er fremst mot glasset. Kolonne 0 ligger mot kassas -X (høyeste bylokale z i feltet). Enheten står med bunnen på Z = 0.',
        'town_rule': 'bylokal x = -26,10 - r * 0,072; bylokal z = hyllas z - (first_x + c * 0,072); høyde = 5,4455 + nivå',
        'max_unit': {'diameter_m': 0.070, 'note': 'bokser (0,066) og flasker (0,070) tar én plass; literflaske (0,115) og kanne (0,17) tar to eller tre plasser i bredden'},
        'kept_station_stock': 'Kildens flasker står i fremste rad med midten 0,10 bak dørplanet (rad 0) og radavstand 0,080 til 0,084; de passer oppå hyllene uten å flyttes.',
    },
    'lights_hint': {'tubes_local_m': spec['tubes_m'], 'tube_length_m': round(cg.TUBE_Z1 - cg.TUBE_Z0, 3), 'tube_radius_m': cg.TUBE_R,
                    'note': 'Rørene lyser bare som emissiv flate (M_CoolerLit). Trengs ekte lys i kassa, sett ett svakt punktlys per rør her.'},
    'strip': {
        'box_town_m': {'x': [-26.81, -25.955], 'height': [5.44, 7.71], 'z': [2067.985, 2071.415]},
        'box_three_world_m': {'x': [8000 - 26.81, 8000 - 25.955], 'y': [5.44, 7.71], 'z': [2067.985, 2071.415]},
        'remove': 'alt innenfor boksen: sokkel og rist (M_Black, M_SteelDark), overskriftskasse, endevegger (M_ShelfCream), lysflater (M_CoolerLit), M_Frost, hyller (M_Wire-bokser), '
                  'glass (M_GlassClear), karmer (M_Steel), håndtak (M_Chrome), bokstavene ICE COLD ... (M_LetterRed) og lappen på glasset (s_pop)',
        'keep_materials': ['M_Goods', 'M_GlassGreen', 'M_GlassBrown', 'M_CanTop', 'M_PackWhite', 'M_PackGreen', 'M_PackRed', 'M_Cardboard'],
        'note': 'Flaskenes korker kan ligge i M_Wire eller M_CanTop; skill hyllene (flate bokser 12 mm høye, 0,70 x 0,80 m) fra småting på form, ikke bare materiale.'},
    'totals': {'assembled_triangles': stats['assembled_tris'], 'budget': [12000, 20000]},
}
dest = HERE.parents[3] / 'Config/Props/caliche_lift/cooler_wall.json'
dest.write_text(json.dumps(cfg, indent=1, ensure_ascii=False) + '\n')
print('skrev', dest)
