"""Writes Config/Props/caliche_lift/station_signs.json and materials.json from signs_spec.py and the measured build_report.json.

  python3 make_config.py OUTDIR
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import signs_spec as SP
import signs_geo as G

OUT = os.path.abspath(sys.argv[1])
REP = json.load(open(os.path.join(OUT, 'build_report.json')))
STRIP_CHECK = json.load(open(os.path.join(OUT, 'strip_check.json'))) if os.path.exists(os.path.join(OUT, 'strip_check.json')) else None
CONFIG = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/station_signs.json'))

PIVOTS = {
    'SM_CalicheLift_SignPole': 'the ground at the pole\'s axis (the concrete foot goes 0.30 m under it); faces A (-Y) and B (+Y)',
    'SM_CalicheLift_SignCardBracket': 'the pole\'s axis at the arm\'s height; the arm runs along -X',
    'SM_CalicheLift_SignCardShingle': 'the middle of its hook line (it hangs below); swing it about its own X',
    'SM_CalicheLift_SignFascia': 'on the awning\'s roof under the board\'s front face, mid width; the front looks -Y',
    'SM_CalicheLift_SignGooseLamp': 'its flange on the board\'s top rail; the shade hangs towards -Y',
    'SM_CalicheLift_SignBayWall': 'the wall\'s face behind the sign\'s middle; the front looks -Y',
    'SM_CalicheLift_SignTopperSelf': 'on the canopy\'s soffit over the sign\'s middle (the sign hangs 0.75 to 1.07 m below)',
    'SM_CalicheLift_SignTopperFull': 'as the other topper',
    'SM_CalicheLift_SignNoSmoking': 'as the toppers',
    'SM_CalicheLift_SignAirWater': 'the post\'s foot on the island\'s top',
    'SM_CalicheLift_SignHours': 'the wall\'s face behind the plate\'s middle',
    'SM_CalicheLift_SignRestrooms': 'the wall\'s face behind the plate\'s middle',
    'SM_CalicheLift_SignTireFrame': 'the ground under its middle; board A looks -Y, board B +Y',
}


def r4(v):
    return [round(float(x), 4) for x in v]


def where(at):
    return {'three_world_m': r4(at), 'town_m': r4((at[0] - 8000.0, at[1], at[2])), 'station_local_m': r4((at[0] - SP.STATION_AT[0], at[1] - SP.STATION_AT[1], at[2] - SP.STATION_AT[2]))}


parts = []
for name, m in REP['meshes'].items():
    lods = [m['tris'], REP['lod1'][name + '_LOD1']['tris']]
    row = {'mesh': name, 'fbx': name + '.fbx', 'lod1_fbx': name + '_LOD1.fbx', 'slots': m['slots'], 'lod_triangles': lods,
           'bounds_local_m': [m['min_m'], m['max_m']], 'pivot': PIVOTS[name], 'nanite': False, 'ucx_boxes': len(m.get('ucx', [])),
           'collision': 'UCX boxes in the FBX' if m.get('ucx') else 'none',
           'emission_slots': [x for x in m['slots'] if x in (SP.M_FACE, SP.M_PRICE, SP.M_READ, SP.M_BULB_A, SP.M_BULB_B, SP.M_GOOSE)]}
    if name + '_LOD2' in REP['lod2']:
        row['lod2_fbx'] = name + '_LOD2.fbx'
        row['lod_triangles'].append(REP['lod2'][name + '_LOD2']['tris'])
        row['lod_screen_sizes'] = [1.0, 0.30, 0.07]
        row['lod_note'] = 'the sign is 9 m tall: LOD1 from about 35 m, LOD2 from about 150 m (at a 90 degree view); tune in the engine'
    parts.append(row)

placements = []
for pl in SP.PLACEMENTS:
    row = {'id': pl['id'], 'mesh': pl['mesh']}
    row.update(where(pl['at']))
    row.update({'yaw_blender_deg': pl['yaw'], 'yaw_unreal_deg': -pl['yaw'], 'collide': bool(pl.get('collide')), 'why': pl['why']})
    if pl.get('ground'):
        row['seat_on_ground'] = True
    if pl.get('sway'):
        row['may_sway'] = True
    placements.append(row)

tiles = G.tile_places()


def tile_rows(kind):
    rows = []
    for k, side, row, col, local, yaw, ch in tiles:
        if k != kind:
            continue
        at = SP.place(local, SP.POLE_AT, 0)
        rows.append({'face': side, 'row': row, 'col': col, 'pole_local_m': list(local), 'three_world_m': list(at), 'yaw_blender_deg': yaw, 'yaw_unreal_deg': -yaw, 'default': ch})
    return rows


def cells(grid):
    out = {}
    for line in grid:
        for ch in line:
            u0, v0, u1, v1 = SP.cell_uv(grid, ch)
            out[ch] = {'mesh_suffix': SP.glyph_name(ch), 'uv_v_up': [round(u0, 5), round(v0, 5), round(u1, 5), round(v1, 5)]}
    return out


mouth, aim = G.goose_aim()
goose = []
for pl in SP.PLACEMENTS:
    if 'gooseneck' in pl['id']:
        at = SP.place(mouth, pl['at'], pl['yaw'])
        to = SP.place((mouth[0] + aim[0], mouth[1] + aim[1], mouth[2] + aim[2]), pl['at'], pl['yaw'])
        goose.append({'id': pl['id'], 'at_three_world_m': list(at), 'direction_three_world': r4((to[0] - at[0], to[1] - at[1], to[2] - at[2]))})

cfg = {
    '_comment': 'Station signs for Caliche Motor Service (8 Dec 2026): the roadside pole sign, the name board with its gooseneck lamps, the bay\'s wall sign and the forecourt\'s small signs. Written by lift/station_signs/make_config.py from measured numbers. Not wired in yet: the integration agent reads this.',
    'name': 'station_signs',
    'cvar': 's47.look.GasModels.StationSigns',
    'master_cvar': 's47.look.GasModels',
    'unreal_dir': '/Game/CalicheService/Lift/StationSigns',
    'source': 'unreal/Signal47/Tools/calicheservice/lift/station_signs/ (signs_spec.py, signs_paint.py, signs_geo.py, build_signs.py)',
    'import': 'unreal/Signal47/Tools/calicheservice/lift/station_signs/import_station_signs.py (not run)',
    'out_dir': '~/scratch-bm/night-20261207/lift/station_signs/out',
    'units': 'metres; FBX: 1 unit = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    'axes': 'Blender X = town +x (east), Blender Y = -town z (north), Z = up, as the earlier waves. After FBX import (import_recipe.import_mesh): Unreal X = x, Y = z, Z = up, in cm; yaw_unreal_deg = -yaw_blender_deg. Each sign is modelled in its own frame (width +X, front -Y) and turned by its yaw: yaw 0 looks south (+z), yaw 90 looks east (+x, at the road).',
    'three_world': 'x = town x + 8000, y = height, z = town z (z grows southward; southbound traffic drives +z in the lane at x 7998.2)',
    'modes': 'The station is shared by Night Shift, Dead Air County and the base game. Everything here is added behind the switch; only the pole sign needs something removed (see strip and old_sign).',
    'parts': parts,
    'placements': placements,
    'budget': REP['budget'],
    'texture_sets': [
        {'set': 'T_CalicheLift_StationSignPole', 'size_px': [4096, 4096], 'density_px_per_m': 512, 'note': 'returns of the cabinets and the oval\'s band at 435, bolts and straps on shared trim', 'maps': ['_BC', '_N', '_N_DX', '_R', '_M']},
        {'set': 'T_CalicheLift_StationSignFascia', 'size_px': [2048, 2048], 'density_px_per_m': 512, 'note': 'the bay\'s wall sign at 384', 'maps': ['_BC', '_N', '_N_DX', '_R', '_M']},
        {'set': 'T_CalicheLift_StationSignSmall', 'size_px': [2048, 2048], 'density_px_per_m': 1024, 'note': 'the sandwich board at 768', 'maps': ['_BC', '_N', '_N_DX', '_R', '_M']},
        {'set': 'T_CalicheLift_SignDigits', 'size_px': list(SP.DIGIT_ATLAS), 'note': 'the numerals\' atlas, 6 x 2 cells', 'maps': ['_BC', '_R', '_N', '_N_DX', '_M']},
        {'set': 'T_CalicheLift_SignLetters', 'size_px': list(SP.LETTER_ATLAS), 'note': 'the letters\' atlas, 12 x 4 cells', 'maps': ['_BC', '_R', '_N', '_N_DX', '_M']},
    ],
    'emission': {
        'rule': 'Every lit slot is the base colour map times EmissiveFactor (materials.json), as M_CalicheLift_CanopySignLit. To follow the flood plan and power cuts, make a MID per slot and scale EmissiveFactor; strengths below were set by eye in Blender and must be tuned in the game.',
        'slots': [
            {'slot': SP.M_FACE, 'mesh': 'SM_CalicheLift_SignPole', 'what': 'the MESA oval\'s two faces', 'strength': 2.2},
            {'slot': SP.M_PRICE, 'mesh': 'SM_CalicheLift_SignPole', 'what': 'the price cabinet\'s two faces', 'strength': 1.9},
            {'slot': SP.M_READ, 'mesh': 'SM_CalicheLift_SignPole', 'what': 'the reader board\'s two faces', 'strength': 1.9},
            {'slot': SP.M_DIGIT, 'mesh': 'SM_CalicheLift_SignDigit_*', 'what': 'the numeral tiles; keep equal to M_SignPriceLit', 'strength': 1.9},
            {'slot': SP.M_LETTER, 'mesh': 'SM_CalicheLift_SignLetter_*', 'what': 'the letter tiles; keep equal to M_SignReaderLit', 'strength': 1.9},
            {'slot': SP.M_BULB_A, 'mesh': 'SM_CalicheLift_SignPole', 'what': 'the arrow\'s bulbs, group A (12 of 22)', 'strength': 9.0},
            {'slot': SP.M_BULB_B, 'mesh': 'SM_CalicheLift_SignPole', 'what': 'the arrow\'s bulbs, group B (10 of 22)', 'strength': 9.0},
            {'slot': SP.M_GOOSE, 'mesh': 'SM_CalicheLift_SignGooseLamp', 'what': 'the gooseneck\'s bulb', 'strength': 14.0},
        ],
        'flashing': 'The arrow is the sign\'s flashing element (a bulb arrow of the kind every roadside lot had by 1986). Swap the strengths of M_SignBulbA and M_SignBulbB about twice a second (A bright and B dim, then the other way) for a chase; all dark when the station is closed or the power is out.',
        'dead_tubes': 'Painted into the faces: one tube out behind face A of the oval and of the reader board, one behind face B of the price cabinet. They show as dull upright strips when lit.',
        'lights_for_the_game': {
            'gooseneck_spots': goose,
            'gooseneck_spot': 'warm white (about 2700 K), cone about 125 degrees, reach 3 m; in Blender 55 W each read well',
            'pole_faces': 'if the faces should light the ground: one rect light per face, at three-world x %.2f, z %.2f -/+ 0.4, heights %.2f (oval), %.2f (price), %.2f (reader), looking north (face B) and south (face A)' % (SP.POLE_AT[0], SP.POLE_AT[2], SP.POLE_AT[1] + SP.OVAL_Z, SP.POLE_AT[1] + (SP.PRICE_Z0 + SP.PRICE_Z1) / 2, SP.POLE_AT[1] + (SP.READ_Z0 + SP.READ_Z1) / 2),
        },
    },
    'digits': {
        'what': 'The price board\'s numerals: three tiles per grade, both faces (18 places). Each place takes one tile mesh; the code sets a price by choosing the mesh per place (SetStaticMesh). A fixed 9/10 is painted on the face after each row.',
        'atlas': 'T_CalicheLift_SignDigits_BC.png', 'atlas_px': list(SP.DIGIT_ATLAS), 'cols': 6, 'rows': 2, 'cell_rows_top_to_bottom': list(SP.DIGIT_CELLS),
        'cells': cells(SP.DIGIT_CELLS),
        'mesh': 'SM_CalicheLift_SignDigit_<suffix> (0..9, Blank, Dash), 10 triangles each, slot M_SignDigitLit, no LOD1',
        'tile_m': [SP.DIGIT_W, SP.DIGIT_H], 'tile_pivot': 'the tile\'s middle, on its back; the face looks -Y',
        'one_quad_instead': 'With one tile mesh and a material that offsets UVs: every tile\'s UVs are its cell; cell (col, row) is Blank\'s UVs plus ((col - 4) / 6, (1 - row) / 2).',
        'grades_top_to_bottom': [g[0] for g in SP.GRADES], 'default_prices': [''.join(p) for p in SP.PRICES],
        'default_meaning': '89.9, 94.9 and 92.9 cents: the pump island\'s three prices. The first tile of each row is Blank (no dollar digit in 1986); use it for prices from 1.00.',
        'rule_no_47': 'Never set 4 followed by 7 in a row, and never 4 over 7 in the same column: check before showing. The atlas itself has 4 and 7 in different rows.',
        'places': tile_rows('digit'),
    },
    'letters': {
        'what': 'The reader board\'s removable letters: 3 rows of 15, both faces (90 places). One tile mesh per character; an empty place has no tile.',
        'atlas': 'T_CalicheLift_SignLetters_BC.png', 'atlas_px': list(SP.LETTER_ATLAS), 'cols': 12, 'rows': 4, 'cell_rows_top_to_bottom': list(SP.LETTER_CELLS),
        'cells': cells(SP.LETTER_CELLS),
        'mesh': 'SM_CalicheLift_SignLetter_<suffix> (A..Z, 0..9, Blank, Period, Comma, Bang, Query, And, Dash, Apos, Slash, Dollar, Cent, Colon), 10 triangles each, slot M_SignLetterLit, no LOD1',
        'tile_m': [SP.LETTER_W, SP.LETTER_H], 'pitch_m': SP.LETTER_PITCH, 'rows_cols': [SP.READ_ROWS, SP.READ_COLS], 'tile_pivot': 'the tile\'s middle, on its back; the face looks -Y',
        'default_message': list(SP.MESSAGE), 'default_rule': 'each line centred in its 15 places',
        'rule': 'English capitals. Never the digits 47 together and never the words: ' + ', '.join(SP.BANNED) + '. A message of 15 characters or fewer per line.',
        'places': tile_rows('letter'),
    },
    'old_sign': {
        'what': 'Today a GAS / DIESEL neon cabinet over a price board stands on this spot: its foot, pole and cabinets are baked into the station mesh (moved 8.35 m to the road by prepare_backyard.move_roadside_sign), its lit faces and neon are the prop gasSignFaces (SM_CalicheRoadNeon) with two red rect lights (town.json lit, slot 8).',
        'with_the_switch_on': ['strip the old foot, pole and cabinets from the station mesh (strip below) into SM_CalicheOld_StationSigns', 'hide gasSignFaces\' own mesh; keep the component (S47CalicheStreet moves the proxy world.town.proxies.gasSign to its bounds) or move the proxy to three-world x 7993.15, z 2042.0', 'its two red lights no longer fit a white-and-red plastic sign: tint them warm white or switch them off with the switch; L-07 (s47.look.GasPhoto.Neon, S47StationExterior) drives materials named RoadNeonBlue and RoadPricePanel, which the new sign does not have'],
        'text_to_change': 'S47Caliche.cpp:329 says "GAS. DIESEL. No brand, just the words." and S47Looks.cpp:218 "GAS. DIESEL. Two rows of glass tubes above the price board.": with the new sign these should name the MESA oval and the price board. Not changed by the model agent.',
        'walk_block_station_local': [9.526, 10.086, -23.187, -22.627],
        'traffic_box_three_world': [7992.87, 7993.43, 2041.72, 2042.28],
        'fit': 'The new foot is a round concrete pier of the old one\'s radius (0.28 m), so the walk block and S47MidnightTraffic\'s box stand as they are.',
    },
    'collision': {
        'ucx': 'SM_CalicheLift_SignPole: UCX_01 (the concrete foot) and UCX_02 (the pole, up to the first cabinet). SM_CalicheLift_SignAirWater: UCX_01 (the post). SM_CalicheLift_SignTireFrame: UCX_01 (the A-frame). Everything else hangs over head height or sits flat on a wall: no collision.',
        'walk_blocks': [
            {'what': 'pole sign foot', 'station_local_m': [9.526, 10.086, -23.187, -22.627], 'three_world': {'x': [7992.87, 7993.43], 'z': [2041.72, 2042.28]}, 'status': 'exists today (town.json gasStation block and S47MidnightTraffic FixedObstacles): no change'},
            {'what': 'air and water post', 'three_world': {'x': [7989.72, 7989.78], 'z': [2061.40, 2062.00]}, 'status': 'inside the island block 0 (x 7988.95..7990.55, z 2046.6..2063.4): no new rect'},
            {'what': 'tire A-frame (yaw 20)', 'three_world': {'x': [7984.25, 7984.95], 'z': [2079.45, 2080.15]}, 'status': 'new: add one rect to town.json gasStation.blocks if the player should not walk through it; it lies west of every traffic route (FixedObstacles keeps cars out of x < 7984.5 between z 2064 and 2090 anyway)'}],
        'overhead_clearances_m': {'pole sign boards over the ground': 3.7, 'soffit signs over the island top': 3.1, 'card shingle over the ground': 2.0}},
    'strip': SP.STRIP,
    'strip_in_toms_source': SP.STRIP_SOURCE,
    'strip_optional': SP.STRIP_OPTIONAL,
    'strip_note': 'Same rule as lift_strip() in prepare_backyard.py: a face goes when all its corners lie in the box and its material is listed. The box is the one move_roadside_sign uses, shifted with the sign. Checked by preview_signs.py on Tom\'s unmoved source (strip_check below); not checked on SM_CalicheBackyard. Nothing else is stripped: the fascia board stands on the awning, the wall keeps its painted CALICHE SERVICE and GROCERY (strip_optional takes the upper line if the two names are one too many).',
    'strip_check': STRIP_CHECK,
    'neighbours': {
        'canopy': 'The three soffit signs hang from the canopy\'s soffit plane (y 8.7558) on the island\'s middle line (x 7989.75), between the fixture rows (x 7987.65 and 7991.85) and clear of the columns (z 2049, 2061). The canopy column already carries a small enamel NO SMOKING / STOP MOTOR plate at 1.52 m.',
        'pump_island': 'The air and water post stands on the island at z 2061.7, between the south column and the old air post (z 2062.45); the bollard at z 2063.0 is 1.3 m away. Nothing covers a pump, a hose or a mark.',
        'doors': 'The front door\'s leaf already shows OPEN 6 AM - 10 PM, MESA CHARGE and TRAVEL CHEX inside its glass; the hours plate and the card shingle use the same words.',
    },
}
with open(CONFIG, 'w') as fh:
    json.dump(cfg, fh, indent=1, ensure_ascii=False)
    fh.write('\n')


def mat(name, tex, rough, emission=None, strength=0.0):
    row = {'name': name, 'base_color': [1.0, 1.0, 1.0, 1.0], 'roughness': rough, 'metallic': 0.0, 'specular': 0.5}
    if emission:
        row['emission'] = emission
        row['emission_strength'] = strength
    row.update({'normal_strength': 1.0, 'normal_convention': 'DirectX',
                'textures': {'base_color': 'T_CalicheLift_%s_BC.png' % tex, 'normal': 'T_CalicheLift_%s_N_DX.png' % tex, 'roughness': 'T_CalicheLift_%s_R.png' % tex, 'metallic': 'T_CalicheLift_%s_M.png' % tex}})
    return row


WARM = [1.0, 0.93, 0.80, 1.0]
rows = [mat(SP.M_POLE, 'StationSignPole', 0.5), mat(SP.M_FACE, 'StationSignPole', 0.3, WARM, 2.2), mat(SP.M_PRICE, 'StationSignPole', 0.3, WARM, 1.9),
        mat(SP.M_READ, 'StationSignPole', 0.3, WARM, 1.9), mat(SP.M_BULB_A, 'StationSignPole', 0.25, [1.0, 0.80, 0.45, 1.0], 9.0),
        mat(SP.M_BULB_B, 'StationSignPole', 0.25, [1.0, 0.80, 0.45, 1.0], 9.0), mat(SP.M_DIGIT, 'SignDigits', 0.3, WARM, 1.9), mat(SP.M_LETTER, 'SignLetters', 0.3, WARM, 1.9),
        mat(SP.M_FASCIA, 'StationSignFascia', 0.5), mat(SP.M_GOOSE, 'StationSignFascia', 0.2, [1.0, 0.85, 0.62, 1.0], 14.0), mat(SP.M_SMALL, 'StationSignSmall', 0.45)]
with open(os.path.join(HERE, 'materials.json'), 'w') as fh:
    json.dump(rows, fh, indent=1)
    fh.write('\n')
print('wrote', CONFIG, 'and materials.json;', len(parts), 'parts,', len(placements), 'placements')
