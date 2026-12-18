"""Skriver Config/Props/caliche_lift/janitor_kit.json og materials.json fra målte tall (metrics.json, paint_report.json,
strip_check.json i utmappa) og plasseringene i jk_place.py. Ren Python.  Bruk: python3 make_config.py UTMAPPE"""
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import jk_place as P
OUT = sys.argv[1]
CFG = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/janitor_kit.json'))
PRE = 'SM_CalicheLift_JK_'
met = json.load(open(os.path.join(OUT, 'metrics.json')))
paint = json.load(open(os.path.join(OUT, 'paint_report.json'))) if os.path.isfile(os.path.join(OUT, 'paint_report.json')) else {}
sc = os.path.join(OUT, 'strip_check.json')
strip_check = json.load(open(sc)) if os.path.isfile(sc) else None
marks = met['marks']
FLO = P.FLO


def to_three(pivot, yaw, local):
    """Blender-lokal (x, y, z) i meter -> tre-verden, for et mesh satt med FRotator(0, yaw, 0) i pivot (tre-verden)."""
    lx, ly = local[0], -local[1]
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    return [round(pivot[0] + lx * c - ly * s, 4), round(pivot[1] + local[2], 4), round(pivot[2] + lx * s + ly * c, 4)]


PIV = {
    'Extinguisher': 'veggplanet bak apparatet, i høyde med bunnen av sylinderen; aksen står 0,090 m ut fra veggen',
    'ExtBracket': 'samme punkt som Extinguisher (settes på samme sted)',
    'FireSign': 'veggplanet, midt på skiltet',
    'MopBucket': 'gulvet, midt i fotavtrykket; wringer-enden er lokal -x, forsiden med etikett lokal -y',
    'MopWringer': 'samme punkt som MopBucket (henger på -x-enden)',
    'WringerLever': 'akslingen (dreier om meshets lokale Y); settes i MopBucket + lever.pivot_in_bucket_frame',
    'MopWater': 'samme punkt som MopBucket; flaten ligger i z = 0,270',
    'Mop': 'gulvet midt under mopphodet; skaftet går rett opp langs +z (1,505 m)',
    'PushBroom': 'gulvet midt under busta; skaftet heller 38 grader bakover (+y)',
    'PushBroomStored': 'veggplanet på gulvet under skaftenden; hodet opp, busta mot veggen',
    'WetFloorSign': 'gulvet midt mellom de to platene',
    'ToolRack': 'veggplanet, midt på brettet',
    'MopSink': 'veggplanet på gulvet, midt på karet langs veggen',
    'SupplyShelf': 'veggplanet, midt på hylla langs veggen, i høyde med oversiden av nedre hylle',
}
MOVES = {
    'WringerLever': 'dreier om lokal Y i pivot. Hvile = som modellert (12 grader fra lodd mot wringer-enden). Press: toppen av håndtaket føres mot bøttas +x-ende, inntil 70 grader. Fortegnet på pitch er ikke prøvd i motoren.',
    'MopWater': 'kan senkes inntil 4 cm (flaten er 3 mm større enn karet der den står) og skjules når bøtta er tom. Koden farger M_MopWater fra rent til skittent.',
    'Mop': 'bæres (eget mesh). I bøtta: se marks.bucket.mop_in_bucket.',
    'MopBucket': 'kan trilles eller bæres; wringer, arm og vann følger samme transform.',
    'WetFloorSign': 'flyttes dit det er vått.',
    'PushBroom': 'bruksstilling; PushBroomStored er samme kost satt bort.',
}
parts = []
for name in sorted(n for n in met['meshes'] if not n.endswith('_LOD1')):
    d = met['meshes'][name]
    short = name[len(PRE):]
    lod1 = met['meshes'].get(name + '_LOD1')
    parts.append(dict(mesh=name, file=name + '.fbx', lod1_file=(name + '_LOD1.fbx') if lod1 else None, material=d['slot'], material_slots=[d['slot']],
                      pivot=PIV.get(short, 'bunnen, midt i fotavtrykket; forsiden med etikett er lokal -y'), bounds_local_m=[d['min'], d['max']],
                      lod_triangles=[d['tris']] + ([lod1['tris']] if lod1 else []), px_per_m=d['px_per_m'],
                      collision=[dict(name='UCX_%s_%02d' % (name, i + 1), box_min_m=b[0], box_max_m=b[1], in_fbx=True) for i, b in enumerate(d['ucx'])] or None,
                      moves=MOVES.get(short, False)))

SHOP_N = round(P.WALL_N, 4)
ext = [7976.30, round(FLO + 0.62, 4), SHOP_N]
bkt = [7974.25, FLO, 2077.40]
JAN_W, JAN_S = 7965.76, 2066.145
sink = [JAN_W, FLO, 2069.43]
shelf = [JAN_W, round(FLO + 1.459, 4), 2070.12]
rack = [7967.28, round(FLO + 1.18, 4), JAN_S]
sys.path.insert(0, HERE)
SUP = [('BleachJug', 0, -0.385, -0.130, 8), ('AmmoniaJug', 0, -0.215, -0.120, -6), ('PineCleaner', 0, -0.085, -0.105, 4), ('SprayBottle', 0, 0.020, -0.135, 24),
       ('CleanserCan', 0, 0.125, -0.150, -30), ('CleanserCan', 0, 0.190, -0.085, 65), ('WaxCan', 0, 0.355, -0.130, -4), ('TowelCarton', 1, -0.290, -0.150, 3),
       ('PowderBox', 1, -0.030, -0.085, -5), ('PowderBox', 1, 0.005, -0.170, 12), ('PadBox', 1, 0.180, -0.110, 6), ('PadBox', 1, 0.330, -0.120, -14)]
SHELF_Z = marks['shelf']['shelf_top_z']
pl = [
    dict(mesh=PRE + 'Extinguisher', pivot_three_world=ext, yaw_ue=180, where='butikken, nordveggen ved trappa; erstatter I-03', needs_strip=True),
    dict(mesh=PRE + 'ExtBracket', pivot_three_world=ext, yaw_ue=180, where='samme', needs_strip=True),
    dict(mesh=PRE + 'FireSign', pivot_three_world=[7976.30, round(FLO + 1.47, 4), SHOP_N], yaw_ue=180, where='over brannslukkeren (gammelt FIRE-skilt hadde senter FLO+1,45)', needs_strip=True),
    dict(mesh=PRE + 'MopBucket', pivot_three_world=bkt, yaw_ue=180, where='ved STOCK / STAFF, under hullplata; erstatter I-02. Wringeren vender mot trappa (øst)', needs_strip=True),
    dict(mesh=PRE + 'MopWringer', pivot_three_world=bkt, yaw_ue=180, where='på bøtta', needs_strip=True),
    dict(mesh=PRE + 'MopWater', pivot_three_world=bkt, yaw_ue=180, where='i bøtta', needs_strip=True),
    dict(mesh=PRE + 'WringerLever', pivot_three_world=to_three(bkt, 180, marks['lever']['pivot_in_bucket_frame']), yaw_ue=180, where='på wringeren', needs_strip=True),
    dict(mesh=PRE + 'MopSink', pivot_three_world=sink, yaw_ue=-90, where='vaskerommet, vestveggen; erstatter kubene i DressJanitor() :236..246 (I-16)', needs_strip=False),
    dict(mesh=PRE + 'SupplyShelf', pivot_three_world=shelf, yaw_ue=-90, where='vaskerommet, vestveggen nord for karet; erstatter hyllekubene :247 (I-17)', needs_strip=False),
    dict(mesh=PRE + 'ToolRack', pivot_three_world=rack, yaw_ue=0, where='vaskerommet, sørveggen; erstatter krokbrettet :256..257 (I-50)', needs_strip=False),
    dict(mesh=PRE + 'Mop', pivot_three_world=to_three(rack, 0, [0.0, -0.046, -1.18]), yaw_ue=0, where='hjemme i midtre klype på brettet; erstatter PlaceMop() (I-18). IncidentMop-merket står urørt', needs_strip=False),
    dict(mesh=PRE + 'PushBroomStored', pivot_three_world=to_three(rack, 0, [0.18, 0.0, -1.18]), yaw_ue=0, where='i klypa til høyre for moppen (ny gjenstand)', needs_strip=False),
    dict(mesh=PRE + 'WetFloorSign', pivot_three_world=[7967.95, FLO, 2066.75], yaw_ue=25, where='forslag: hjemme i vaskerommet ved sørveggen; koden kan sette det ved sølet (ny gjenstand)', needs_strip=False),
]
mib = marks['bucket']['mop_in_bucket']
mop_in_bucket = dict(mesh=PRE + 'Mop', pivot_three_world=to_three(bkt, 180, mib['pivot_local']), handle_dir_three_world=to_three([0, 0, 0], 180, mib['handle_dir_local']),
                     how='FRotationMatrix::MakeFromZ(S47Three::DirToUE(handle_dir)) i pivot: skaftet lener seg mot hullplata. Mopphodet står på bøttebunnen, garnet ligger under vannflaten.',
                     note='Valgfritt: Tom vil kanskje ha bøtta ved trappa og moppen i den. Hjemme på brettet i vaskerommet er den andre plasseringen.')
for name, tier, x, y, rz in SUP:
    pl.append(dict(mesh=PRE + name, pivot_three_world=to_three(shelf, -90, [x, y, SHELF_Z[tier]]), yaw_ue=round(-90 - rz, 1), where='hylle %d' % (tier + 1), needs_strip=False,
                   local_on_shelf_m=[x, y, SHELF_Z[tier]]))

rows = [dict(name='M_CalicheLift_Janitor' + s, base_color_linear=[1.0, 1.0, 1.0, 1.0], metallic=0.0, roughness=0.6, specular=0.5, normal_strength=1.0, two_sided=False,
             textures=dict(base_color='T_CalicheLift_Janitor%s_BC.png' % s, normal='T_CalicheLift_Janitor%s_N_DX.png' % s, roughness='T_CalicheLift_Janitor%s_R.png' % s, metallic='T_CalicheLift_Janitor%s_M.png' % s))
        for s in 'AB']
rows.append(dict(name='M_MopWater', base_color_linear=[0.030, 0.045, 0.040, 1.0], metallic=0.0, roughness=0.06, specular=0.5, normal_strength=1.0, two_sided=False,
                 note='Ingen kart. Oppskriften lager vektorparameteren Color: koden lager en MID og setter Color fra rent (0.030, 0.045, 0.040) til skittent (forslag 0.11, 0.085, 0.045) og Roughness opp mot 0.25.'))
json.dump(rows, open(os.path.join(HERE, 'materials.json'), 'w'), indent=1, ensure_ascii=False)

cfg = dict(
    _comment='Bølge 5 (8. des 2026): renholdssettet ved trappa og i vaskerommet. Laget av make_config.py fra målte tall. Ikke koblet inn: integrasjonen leser denne.',
    name='janitor_kit',
    cvar='s47.look.GasModels.ShopKit (brannslukker, skilt, bøtte: avhenger av stripe-passet) og s47.look.GasModels.Janitor (vaskerommet: bare kodekuber, ingen strip). Forslag, navnene følger play-20261208/PLAN.md.',
    master_cvar='s47.look.GasModels',
    mode_rule='Bare Night Shift. Stasjonen er felles for Dead Air og grunnspillet: der skal Toms bakte brannslukker, FIRE-skilt og bøtte stå som i dag (ikke strippet stasjon).',
    unreal_folder='/Game/CalicheService/Lift/JanitorKit',
    source='Tools/calicheservice/lift/janitor_kit/ (jk_core.py, jk_spec.py, paint_janitor.py, build_janitor.py, preview_janitor.py, run_all.sh)',
    import_script='Tools/calicheservice/lift/janitor_kit/import_janitor_kit.py',
    exports_dir='~/scratch-bm/night-20261207/lift/janitor_kit/out',
    units='FBX i meter (FBX_SCALE_UNITS), forward -Y, up Z. Blender (x, y, z) m -> UE (x, -y, z) cm med import_recipe.import_mesh.',
    axes=dict(blender='x mot høyre sett forfra, -y er forsiden (mot rommet), +y mot veggen, z opp',
              unreal_local='X = Blender x, Y = -Blender y (forsiden er +Y), Z opp',
              placement_rule='SetWorldLocationAndRotation(ToUE(pivot_three_world), FRotator(0, yaw_ue, 0)). yaw 0: forsiden vender mot tre +Z (nord). yaw 180: mot -Z (sør). yaw -90: mot +X (øst). Sett etter pivot, ikke med Prop() (Prop sentrerer og skalerer etter bounding box).',
              check='Etter import: FIRE EXTINGUISHER og etiketten på apparatet skal kunne leses fra butikken; slangen henger på apparatets høyre side sett forfra (tre -X, vest); wringeren står på bøttas østende.'),
    floor_y=FLO, shop_north_panel_z=SHOP_N, janitor_west_wall_x=JAN_W, janitor_south_wall_z=JAN_S,
    wall_note='Vaskerommets vegger er regnet fra Shell() i S47MidnightBackrooms.cpp (Rear + 0,16 og South + 0,17). Dagens kuber står 4 til 5 cm ut fra de planene (karets bakkant 7965,80, krokbrettet 2066,196): se på første bilde om karet og brettet sitter i veggen, og flytt pivot ut om veggen har en kledning.',
    parts=parts, placements=pl, mop_in_bucket=mop_in_bucket, marks=json.loads(json.dumps(marks), parse_float=lambda v: round(float(v), 4)),
    collision=dict(note='UCX-bokser ligger i FBX for MopBucket og MopSink. Dagens Block(X-.29, X+.29, Z-.39, Z+.39) for karet kan stå; nytt fotavtrykk er 0,62 dypt x 0,76 bredt fra veggen. Bøtta: 0,48 x 0,33 m, wringer-armen når 0,97 m opp.',
                   sink_block_three_world=dict(x=[JAN_W, round(JAN_W + 0.62, 3)], z=[round(2069.43 - 0.38, 3), round(2069.43 + 0.38, 3)]),
                   bucket_block_three_world=dict(x=[round(7974.25 - 0.255, 3), round(7974.25 + 0.24, 3)], z=[round(2077.40 - 0.17, 3), round(2077.40 + 0.17, 3)])),
    textures=dict(sets=['T_CalicheLift_JanitorA', 'T_CalicheLift_JanitorB'], resolution=2048, suffixes=dict(base_color='_BC.png', normal_directx='_N_DX.png', normal_opengl='_N.png', roughness='_R.png', metallic='_M.png'),
                  px_per_m={s: dict(base=paint[s]['px_per_m'], min=paint[s]['density_min'], median=paint[s]['density_median'], max=paint[s]['density_max'], fill=paint[s]['fill']) for s in paint},
                  note='Malt i numpy (ikke bakt): ingen AO-kart. materials.json bruker N_DX. Mesh i sett A: brannslukker, brakett, skilt, bøtte, wringer, arm, mopp, kost, gulvskilt, krokbrett. Sett B: kar, hylle og alle flasker og esker. MopWater har eget spor M_MopWater uten kart.'),
    strip=P.STRIP,
    strip_note='Samme radform som counter.json og doors.json (what, box_three_world_m, materials). prepare_backyard.py må få ("janitor_kit", "ShopKit") i LIFT_PARTS og lese radene som for counter. En flate tas når alle hjørner og midtpunktet ligger i boksen og materialet står i lista. M_Goods (kileremkortene på hullplata, 8 flater krysser bøtteboksen) står ikke i lista og blir stående. Dead Air og grunnspillet skal bruke stasjonen som IKKE er strippet for disse tre radene.',
    strip_check=strip_check and dict(source='~/Assets/signal47-free/own/gas_station/s47_gas_station.blend, lest 8. des 2026 med strip_check.py (samme regel som lift_strip)',
                                     rows=[dict(what=r['what'], taken=r['taken'], taken_total=r['taken_total'], straddle=r['straddle'], other_materials_fully_inside=r['other_materials_fully_inside'],
                                                taken_bounds_three_world=r['taken_bounds_three_world']) for r in strip_check['rows']]),
    printed_text=json.load(open(os.path.join(OUT, 'texts.json'))) if os.path.isfile(os.path.join(OUT, 'texts.json')) else None,
    totals=dict(lod0_triangles=met['total_tris_lod0'], lod1_triangles=met['total_tris_lod1'], meshes=len(parts)),
)
os.makedirs(os.path.dirname(CFG), exist_ok=True)
json.dump(cfg, open(CFG, 'w'), indent=1, ensure_ascii=False)
print('@@CONFIG', CFG, len(parts), 'mesh', met['total_tris_lod0'], 'trekanter')
