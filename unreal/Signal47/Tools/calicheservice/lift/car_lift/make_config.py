# Skriver kontrakten for bilheisen: Config/Props/caliche_lift/car_lift.json og materials.json, fra lift_spec.py og build_report.json.
#   python3 make_config.py UTMAPPE
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lift_spec as S
OUT = os.path.abspath(sys.argv[1])
rep = json.load(open(os.path.join(OUT, 'build_report.json')))
N = S.NAME
WX, WY, WZ = S.WORLD
R = lambda v, n=4: round(v, n)


def world(x, y, z=0.0):
    """lift (x, y, z) -> tre-verden (X, hoyde, Z)."""
    return [R(WX + x), R(WY + z), R(WZ - y)]


def yaw_ue(yaw_blender):
    """UE-yaw i grader for et nett uten annen rotasjon (UE X = tre X, UE Y = tre Z)."""
    d = -math.degrees(yaw_blender)
    return R((d + 180) % 360 - 180, 2)


def part(m, pivot, moves, instances, note):
    f = rep['fbx'][N + m]
    p = {'mesh': N + m, 'file': N + m + '.fbx', 'material_slots': ['M_CalicheLift_CarLift'], 'pivot': pivot,
         'bounds_local_m': [f['min_m'], f['max_m']], 'triangles': f['tris'], 'lod_triangles': [f['tris']], 'moves': moves, 'instances': instances, 'note': note}
    if N + m + '_LOD1' in rep['fbx']:
        p['lod1_file'] = N + m + '_LOD1.fbx'
        p['lod_triangles'].append(rep['fbx'][N + m + '_LOD1']['tris'])
    if f['ucx']:
        g = S.all_geo()['geos'][N + m]
        p['collision'] = {'in_fbx': True, 'names': f['ucx'], 'boxes_local_m': [[list(lo), list(hi)] for lo, hi in g.ucx]}
    else:
        p['collision'] = None
    return p


pins = S.pins()
CAR = (1.10, 0.68)
def pose_json(p):
    out = {}
    for k, (yaw, ext, pad) in p.items():
        out[k] = {'yaw_ue_deg': yaw_ue(yaw), 'direction_three_xz': [R(math.cos(yaw)), R(-math.sin(yaw))], 'ext_m': R(ext), 'pad_centre_three_world_xz': [R(WX + pad[0]), R(WZ - pad[1])],
                  'pad_centre_lift_xy': [R(pad[0]), R(pad[1])]}
    return out


cols = {'A': {'three_world': world(0, S.COL_Y), 'yaw_ue_deg': 0.0, 'town_z': 2080.95, 'what': 'nordre stolpe (lavest Z), med kraftenheten'},
        'B': {'three_world': world(0, -S.COL_Y), 'yaw_ue_deg': 180.0, 'town_z': 2085.05, 'what': 'sondre stolpe'}}
inst = {'Column': 2, 'Carriage': 2, 'Ram': 2, 'Arm': 4, 'ArmExt': 4, 'Overhead': 1, 'PowerUnit': 1, 'Lever': 1}
scene = [sum(rep['fbx'][N + m + (('_LOD1' if lod and (N + m + '_LOD1') in rep['fbx'] else ''))]['tris'] * k for m, k in inst.items()) for lod in (0, 1)]
hy = S.COL_HY
cfg = {
    '_comment': 'Bolge 5 (BRIEF-MODEL-3, 8. des 2026): tostolpers bilheis i verkstedet. Laget av build_car_lift.py. Ikke koblet inn: integrasjonsagenten leser denne. Denne fila skrives av make_config.py.',
    'name': 'car_lift',
    'cvar': 's47.look.GasModels.CarLift',
    'master_cvar': 's47.look.GasModels',
    'unreal_folder': '/Game/CalicheService/Lift/CarLift',
    'source': 'Tools/calicheservice/lift/car_lift/build_car_lift.py (lift_spec.py, lift_geo.py, lift_paint.py)',
    'import': 'Tools/calicheservice/lift/car_lift/import_car_lift.py',
    'exports_dir': '~/scratch-bm/night-20261207/lift/car_lift/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh, som pumpeoya.',
    'axes': {'blender': 'X = byens x (ost), Y = -byens z, Z = opp', 'unreal_local': 'X = tre-verden X, Y = tre-verden Z, Z = opp. Ingen rotasjon for nett i heisens origo.',
             'lift_frame': 'lift (x, y, z) = (tre X - %s, %s - tre Z, hoyde over hallgulvet)' % (WX, WZ)},
    'origin': {'three_world': [WX, WY, WZ], 'town': [S.TOWN_X, S.TOWN_Z], 'floor_y': WY, 'floor_note': 'Bay = 6.158 i S47MidnightBackrooms.cpp:23 (FLB i gs_interior.py). Maal gulvet der om bolter eller fotplate svever.',
               'what': 'gulvet midt mellom stolpene'},
    'scene_triangles': {'lod0': scene[0], 'lod1': scene[1], 'budget_lod0': 20000, 'instances': inst},
    'parts': [
        part('Column', 'gulvet, midt i stolpens tverrsnitt; innsiden (vogna) vender lokal -y i Blender = UE +Y', False,
             [dict(cols[c], id=c) for c in 'AB'], 'Ett nett for begge stolpene: B er A dreid 180 grader. Fotplate, 6 ankerbolter, knekter, sylinderroer, adapterhylle, merkeplate (+x), varselmerke (-x).'),
        part('Carriage', 'som stolpen (gulvet, stolpens midte)', True,
             [dict(cols[c], id=c) for c in 'AB'], 'Loftes rett opp: hoyde = gulv + raise, raise 0..%.2f m. Baerer armboltene, orene, sperrehaken.' % S.RAISE_MAX),
        part('Ram', 'som stolpen (gulvet, stolpens midte)', True,
             [dict(cols[c], id=c) for c in 'AB'], 'Stempelstang, kjedehjul og kjede inne i stolpen. Loftes raise * %.1f (kjede over hjul). Kan staa stille om koden ikke vil animere den; da ser kanalen over vogna tommere ut naar heisen er oppe.' % S.RAM_RATIO),
        part('Arm', 'armboltens akse; nettets +X peker langs armen; z = 0 er gulvet naar vogna er nede', True,
             [{'id': k, 'pin_three_world': world(p[0], p[1]), 'pin_lift_xy': list(p), 'column': k[0]} for k, p in pins.items()],
             'Fire like armer. Plasser i bolten (hoyde = gulv + raise) og drei om Z (yaw). Se poses.'),
        part('ArmExt', 'samme som armen (boltens akse)', True,
             [{'id': k, 'pin_three_world': world(p[0], p[1]), 'column': k[0]} for k, p in pins.items()],
             'Innerarm med pute. Samme transform som sin arm, pluss forskyvning ext (0..%.2f m) langs armens +X. Putesenter = bolt + (%.2f + ext) langs armen.' % (S.EXT_MAX, S.PAD_X)),
        part('Overhead', 'heisens origo (gulvet midt mellom stolpene)', False, [{'id': 'one', 'three_world': world(0, 0), 'yaw_ue_deg': 0.0}],
             'Overligger (aapen kanal ned) med slange og to utjevningsvaiere, skjoteplate, stoppboyle med bryter og ror.'),
        part('PowerUnit', 'heisens origo', False, [{'id': 'one', 'three_world': world(0, 0), 'yaw_ue_deg': 0.0}],
             'Kraftenhet paa stolpe A sin +X-side (mot porten): motor, manifold, tank, koblingsboks, slanger opp og ned, ror. Henger 0,80..1,58 m over gulvet.'),
        part('Lever', 'hengselet paa manifolden; dreies om lokal Y (UE pitch)', True, [{'id': 'one', 'three_world': world(*S.LEVER_PIVOT), 'yaw_ue_deg': 0.0}],
             'Senkespaken. Hvile 0 grader; trekk -18 grader (kula mot +X og ned) for senking. Fortegnet maa sees i spillet.'),
    ],
    'animation': {
        'raise_m': [0.0, S.RAISE_MAX],
        'carriage': 'SetWorldLocation(ToUE(kolonne.three_world + (0, raise, 0))), samme yaw som stolpen',
        'ram': 'som vogna, men hoyde + raise * %.1f' % S.RAM_RATIO,
        'arm': 'ToUE(pin_three_world + (0, raise, 0)), FRotator(0, yaw_ue_deg, 0)',
        'arm_ext': 'armens transform + ext_m langs armens retning (direction_three_xz)',
        'latch_click_every_m': 0.10,
        'latch_note': 'Sperrehullene i stolpens leppe staar hver 10. cm fra 0,50 til 3,40 m. Lyd: ett klikk per 10 cm paa vei opp.',
    },
    'dimensions_m': {
        'column_section_xy': [2 * S.COL_HX, 2 * hy], 'column_height': S.COL_H, 'overall_height': R(S.COL_H + 0.172), 'overall_width_over_base_plates': R(2 * S.COL_Y + 0.60),
        'base_plate': [0.60, 0.60, S.BASE_T], 'column_centre_distance': 2 * S.COL_Y,
        'clear_between_column_faces': R(2 * (S.COL_Y - hy)), 'clear_between_carriage_plates': R(2 * (S.COL_Y - hy - 0.056)),
        'clear_between_ear_tips': R(2 * (S.COL_Y - 0.40)), 'drive_through_under_beam': R(S.COL_H + 0.012), 'under_shutoff_bar': 3.501, 'ceiling': S.CEILING,
        'pin_offset_from_column_centre': {'along_x': S.PIN[0], 'toward_car': -S.PIN[1]},
        'pad_reach_from_pin': [S.PAD_X, R(S.PAD_X + S.EXT_MAX)], 'pad_radius': S.PAD_R, 'pad_top_lowered': S.PAD_TOP, 'pad_top_raised_max': R(S.PAD_TOP + S.RAISE_MAX),
        'arm_tube_top_lowered': 0.115, 'arm_swing': 'fra rett langs kjoreretningen (tre X) til rett inn mot den andre stolpen (90 grader per arm)',
    },
    'poses': {
        'home': {'what': 'tom heis: armene trukket inn og svingt 20 grader inn fra kjoreretningen (dagens armer peker 38 grader inn)', 'arms': pose_json(S.pose('home'))},
        'car_el_alamo_78': {'what': 'putene under antatte loftepunkter %.2f m foran/bak bilens midte og %.2f m ut fra midtlinja' % CAR,
                            'lift_points_assumed_m': {'along': CAR[0], 'across': CAR[1]}, 'arms': pose_json(S.pose('car', CAR))},
        'rule': 'For andre loftepunkter (a langs, b paa tvers): rekkevidde = hypot(a - 0.19, 1.725 - b) maa ligge i 0.95..1.50; ext = rekkevidde - 0.95; retning fra bolt mot punktet.',
    },
    'vehicle': {
        'mesh': '/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78', 'size_cm': [512.6, 190.9, 138.2],
        'centre_three_world_xz': [WX, WZ], 'heading': 'lengdeaksen langs tre-verden X (nesen mot porten i ost eller mot vest)',
        'wheels_bottom_height': 'gulv + raise + %.3f - c, der c er hoyden fra hjulenes underkant til terskelen/ramma der putene tar (antatt 0,17 m; maa maales paa nettet)' % S.PAD_TOP,
        'recommended_raise_m': 1.80, 'why': 'Ved 1,80 ligger putene og bilens bunn 1,94 m over gulvet, saa spilleren gaar under. Ved 1,60 (ROM.md) ligger bunnen paa 1,74 m og hodet gaar gjennom: da trengs en gangblokk under bilen.',
        'roof_height_at_recommended': R(1.80 + S.PAD_TOP - 0.17 + 1.382), 'clearance_to_shutoff_bar': R(3.501 - (1.80 + S.PAD_TOP - 0.17 + 1.382)),
        'side_clearance_to_carriage_plates': R(S.COL_Y - hy - 0.056 - 0.9545),
        'footprint_three_world': {'x': [R(WX - 2.563), R(WX + 2.563)], 'z': [R(WZ - 0.9545), R(WZ + 0.9545)]},
        'route_note': 'Bilen stenger ikke gangen rundt stolpene; linja dor 6 - porten gaar utenfor (VerkstedOgRenhold). Armene ligger 4,5..12 cm over gulvet og har ingen blokk (som i dag).',
    },
    'collision': {
        'walk_blocks_kept': [[-6.144, -5.744, 15.823, 16.263], [-6.144, -5.744, 19.923, 20.363]],
        'walk_blocks_note': 'Stolpene (0,34 x 0,36) staar inne i dagens to rektangler i town.json gasStation.blocks (0,40 x 0,44). Vogna og orene stikker 0,17 m lenger inn mot bilen enn rektangelet; armene har ingen blokk.',
        'optional_block_power_unit_local': [-5.774, -5.534, 15.893, 16.193],
        'optional_note': 'Kraftenheten stikker 0,23 m ut paa stolpe A sin ostside, 0,80..1,58 m over gulvet (dagens kloss gjorde det samme uten blokk).',
        'ucx': 'UCX-bokser ligger i FBX for Column, Overhead og PowerUnit. Bevegelige deler har ingen.',
    },
    'strip': [
        {'what': 'gammel heis, nordre stolpe med fotplate, armer, puter, skinne, kraftenhet og slange', 'materials': ['M_PaintBlueLift', 'M_SteelDark', 'M_Rubber'],
         'box_three_world_m': {'x': [7976.26, 7978.54], 'y': [6.138, 9.863], 'z': [2080.58, 2082.04]}},
        {'what': 'gammel heis, sondre stolpe med fotplate, armer, puter og skinne', 'materials': ['M_PaintBlueLift', 'M_SteelDark', 'M_Rubber'],
         'box_three_world_m': {'x': [7976.26, 7978.54], 'y': [6.138, 9.863], 'z': [2083.96, 2085.42]}},
        {'what': 'gammel overligger', 'materials': ['M_PaintBlueLift'],
         'box_three_world_m': {'x': [7977.26, 7977.54], 'y': [9.853, 10.048], 'z': [2080.93, 2085.07]}},
    ],
    'strip_note': 'Regnet fra gs_interior.py:343-357 (LX -22.6, lz 2080.95/2085.05, FLB = 6.158). Sluket (M_SteelDark, tre X 7978.5, Z 2083.0), liggebrettet og oljeflekkene ligger utenfor boksene. '
                  'Bare Night Shift bak bryteren: stasjonen i SARO og Dead Air beholder den gamle heisen. Ikke kjort: kontroller i strip.log (straddling, face claimed twice).',
    'textures': {
        'set': 'T_CalicheLift_CarLift', 'resolution': 4096, 'px_per_m': rep['px_per_m'], 'charts': rep['charts'], 'uv_covered_share': rep['uv_covered_share'],
        'density_factors': 'stolpens ytterhud 1,0; armer 1,2; puter 1,5..2,2; merkeplater 3,0; overligger 0,62; innsider 0,3..0,5',
        'files': {'base_color': 'T_CalicheLift_CarLift_BC.png', 'normal_opengl': 'T_CalicheLift_CarLift_N.png', 'normal_directx': 'T_CalicheLift_CarLift_N_DX.png',
                  'roughness': 'T_CalicheLift_CarLift_R.png', 'metallic': 'T_CalicheLift_CarLift_M.png', 'ao_reference_only': 'T_CalicheLift_CarLift_AO.png'},
        'note': 'AO er ganget inn i BC. materials.json bruker N_DX (import_recipe.material() snur ikke gronn kanal). Ett materiale paa alle atte nett.',
    },
    'text_in_textures': ['VANTREL (stolpene, loddrett)', 'VANTREL  TWIN-POST 7  CAPACITY 7000 LBS. (overliggeren)', 'VANTREL HOIST CO. / TULSA, OKLA. U.S.A. / MODEL TP-7 SERIAL 6-2291 / CAPACITY 7000 LBS. MAX. 2200 PSI / MOTOR 2 HP 230 V 1 PH 60 CY (merkeplate)',
                         'CAUTION ... (varselmerke)', 'LATCH MUST CLICK WHILE RISING', 'CAP. 7000 LBS', '1750 LBS PER ARM', 'LOWERING VALVE PULL TO LOWER', 'A.C. MOTOR 2 HP 1725 RPM ...', 'USE HYDRAULIC OIL ONLY'],
    'integration_notes': [
        'Plasser etter pivot (SetWorldLocation/Rotation), ikke med Prop(): alle nett er usymmetriske.',
        'Atten komponenter: 2 Column, 2 Carriage, 2 Ram, 4 Arm, 4 ArmExt, Overhead, PowerUnit, Lever.',
        'Stolpe B, vogn B og stempel B er de samme nettene dreid 180 grader om Z. Merkeplata sitter derfor mot ost paa A og mot vest paa B.',
        'UE-yaw i poses forutsetter UE X = tre X og UE Y = tre Z (som pumpeoya). Blir armene speilvendt, bytt fortegn paa yaw; kontroller mot pad_centre_three_world_xz.',
        'Lyskilde: heisen har ingen lysende flater og ingen egne spor.',
    ],
}
dst = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/car_lift.json'))
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)
mats = [{'name': 'M_CalicheLift_CarLift', 'base_color_linear': [1, 1, 1, 1], 'metallic': 0.0, 'roughness': 0.6, 'specular': 0.5, 'normal_strength': 1.0, 'normal_convention': 'DirectX', 'two_sided': False,
         'textures': {'base_color': 'T_CalicheLift_CarLift_BC.png', 'normal': 'T_CalicheLift_CarLift_N_DX.png', 'roughness': 'T_CalicheLift_CarLift_R.png', 'metallic': 'T_CalicheLift_CarLift_M.png'}}]
json.dump(mats, open(os.path.join(HERE, 'materials.json'), 'w'), indent=1)
json.dump(mats, open(os.path.join(OUT, 'materials.json'), 'w'), indent=1)
blob = json.dumps(cfg).lower()
bad = [w for w in ('dale', 'jeep', 'ford', 'colour', 'silhouette', 'alien', 'ufo', 'saucer', 'abduct', 'thermos') if w in ' '.join(cfg['text_in_textures']).lower()]
print('[config]', dst, 'scene tris', scene, 'banned in texture text:', bad)
