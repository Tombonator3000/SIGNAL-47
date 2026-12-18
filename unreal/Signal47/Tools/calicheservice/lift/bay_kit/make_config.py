"""Skriv Config/Props/caliche_lift/bay_kit.json fra den maalte rapporten (bay_kit_report.json). Vanlig Python, ingen Blender.

    python3 make_config.py UTMAPPE
"""
import ast
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.abspath(sys.argv[1])
rep = json.load(open(os.path.join(OUT, 'bay_kit_report.json')))
src = open(os.path.join(HERE, 'bay_geo.py')).read()
PRE = 'SM_CalicheLift_Bay'
FLB = 6.158


def const(name):
    return ast.literal_eval(re.search(r'^%s\s*=\s*(.+?)(?:\s+#.*)?$' % name, src, re.M).group(1))


BIN_HINGE, CADDY_TOP, SLEEVE, BUNG = const('BIN_HINGE'), const('CADDY_TOP'), const('STAND_SLEEVE_TOP'), const('BUNG')
RAIL_Y, TIERS = 0.18, (0.22, 1.02)
REST = ((0.33 + .017) ** 2 - RAIL_Y ** 2) ** .5


def ue(v):
    """Blender lokal meter (x, y, z) -> Unreal lokal cm (x, -y, z)."""
    return [round(v[0] * 100, 2), round(-v[1] * 100, 2), round(v[2] * 100, 2)]


PIVOT = {
    'DrumA': 'gulvet, midt i fatet. Logoene vender mot lokal -y (Unreal +Y) og +y. Stort spuns foran.',
    'DrumB': 'som DrumA',
    'DrumPump': 'midt i det store spunset paa lokket (fatets pivot + (0, -0.19, 0.86) m i Blender). Tut mot -y, sveiv paa +x.',
    'DrumPumpCrank': 'navet paa pumpehuset; dreies om lokal X (pumpas pivot + (0.04, 0, 0.262) m)',
    'DrainPan': 'gulvet, midt i panna',
    'OilCaddy': 'gulvet, midt i tanken. Skiltet vender mot lokal -y.',
    'OilCaddyFunnel': 'toppen av tanken (vognas pivot + (0, 0, %.3f)); loeftes langs Z, 0 til 45 cm' % CADDY_TOP,
    'RagsBin': 'gulvet, midt i boksen. Pedal og tekst mot lokal -y, hengsel mot +y.',
    'RagsBinLid': 'hengselaksen (lokal X) bak paa boksen: boksens pivot + %s m. Aapnes ved aa dreie om X slik at forkanten loefter seg.' % (BIN_HINGE,),
    'ShopRag': 'underkant, midt i fillen (ligger flatt, ensidig)',
    'TyreRack': 'gulvet, midt i stativet (1,57 x 0,55 m med fotplatene). Skiltet vender mot lokal -y.',
    'Tyre': 'dekkets senter, akse langs lokal X',
    'TyreRackLoad': 'samme pivot som TyreRack (aatte dekk paa plass i stativet)',
    'Balancer': 'gulvet, midt i foten. Merkeplata mot lokal -y.',
    'Creeper': 'gulvet, midt i brettet. Lengde langs lokal X, hodeputa mot +X.',
    'JackStand': 'gulvet, midt i foten. Spaken mot -X, merkelappen mot -y.',
    'JackStandPost': 'toppen av hylsa naar stanga er helt nede (bukkens pivot + (0, 0, %.3f)); loeftes langs Z, 0 til 12 cm i trinn paa 2,4 cm' % SLEEVE,
    'PegDress': 'hullplatas nedre midtpunkt, y = 0 er plateflata (forsiden av hardboardet). Kroker, malte omriss og skilt.',
    'PegBelts': 'hullplatas nedre midtpunkt, y = 0 er plateflata',
    'PegToolsSet': 'samme pivot som PegDress (alle aatte verktoey paa plass)',
}
MOVES = {'DrumPumpCrank': 'dreies om lokal X', 'OilCaddyFunnel': 'loeftes langs Z', 'RagsBinLid': 'dreies om lokal X',
         'JackStandPost': 'loeftes langs Z'}

geo = {}
exec(compile(re.search(r'^TOOLS = \((.+?)^\)', src, re.S | re.M).group(0).replace('t_ballpeen', '0').replace('t_mallet', '0')
             .replace('t_hacksaw', '0').replace('t_pliers', '0').replace('t_snips', '0').replace('t_wrench', '0'), 'tools', 'exec'), geo)
TOOLS = [(t[0], t[3]) for t in geo['TOOLS']]

meshes = {}
for name, m in rep['meshes'].items():
    lo, hi = m['bounds_local_m']
    meshes[m['mesh']] = dict(
        file=m['file'], lod1_file=m.get('lod1_file'), lod_triangles=m['lod_triangles'], material=m['material'],
        material_slots=[m['material']], bounds_local_m=m['bounds_local_m'], size_cm=[round(x * 100, 1) for x in m['size_m']],
        bounds_ue_cm=[ue((lo[0], hi[1], lo[2])), ue((hi[0], lo[1], hi[2]))], px_per_m=m.get('px_per_m'),
        pivot=PIVOT.get(name, 'opphenget paa plateflata (y = 0): kroken verktoeyet henger paa'),
        moves=MOVES.get(name, False))


def P(mesh, X, h, Z, yaw, note=None, kids=None, collision=None):
    d = dict(mesh=PRE + mesh, three_m=[X, 'Bay+%.3f' % h if h else 'Bay', Z], three_y=round(FLB + h, 3), yaw_ue=yaw)
    if note:
        d['note'] = note
    if kids:
        d['children'] = kids
    if collision:
        d['collision'] = collision
    return d


def K(mesh, off, note=None, kids=None):
    d = dict(mesh=PRE + mesh, offset_blender_m=[round(x, 4) for x in off], offset_ue_local_cm=ue(off))
    if note:
        d['note'] = note
    if kids:
        d['children'] = kids
    return d


WALL_X, PEG = 7973.212, 1.05
placement = [
    P('PegBelts', WALL_X, PEG, 2079.48, -90, 'soerligste av tre hullplater (SM_EW_Pegboard, 1,22 x 1,22 m). y = 0 skal ligge paa platas forside: maal den i motoren.'),
    P('PegDress', WALL_X, PEG, 2080.70, -90, 'midtre hullplate',
      kids=[K('PegToolsSet', (0, 0, 0), 'eller de aatte verktoeyene hver for seg, se tool_layout')]),
    P('RagsBin', 7973.45, 0, 2082.75, -90, 'mellom benken og verktoeykista',
      kids=[K('RagsBinLid', BIN_HINGE, 'lukket ved rotasjon 0')], collision=dict(cylinder_r_m=.19, height_m=.50)),
    P('JackStand', 7973.45, 0, 2085.62, -90, kids=[K('JackStandPost', (0, 0, SLEEVE))], collision=dict(box_m=[.26, .26, .40])),
    P('JackStand', 7973.47, 0, 2085.93, -70, kids=[K('JackStandPost', (0, 0, SLEEVE + .072), 'tre hakk opp')], collision=dict(box_m=[.26, .26, .47])),
    P('TyreRack', 7974.75, 0, 2087.44, 180, 'erstatter de tre dekkstablene i nordvesthjoernet',
      kids=[K('TyreRackLoad', (0, 0, 0))], collision=dict(box_m=[1.57, .66, 1.80], note='0,66 dyp med dekkene')),
    P('Balancer', 7976.00, 0, 2087.38, 180, collision=dict(cylinder_r_m=.26, height_m=.84)),
    P('OilCaddy', 7980.50, 0, 2087.36, 180, kids=[K('OilCaddyFunnel', (0, 0, CADDY_TOP))], collision=dict(cylinder_r_m=.23, height_m=1.33)),
    P('DrumA', 7981.15, 0, 2087.42, 180,
      kids=[K('DrumPump', (BUNG[0], BUNG[1], .860), kids=[K('DrumPumpCrank', (.04, 0, .262))])],
      collision=dict(cylinder_r_m=.295, height_m=.88)),
    P('DrumB', 7981.80, 0, 2087.42, 205, kids=[K('ShopRag', (.03, -.02, .861), 'dreid 20 grader om Z')], collision=dict(cylinder_r_m=.295, height_m=.88)),
    P('DrainPan', 7981.15, 0, 2086.86, 180, 'under tuten paa fatpumpa', collision=None),
    P('Creeper', 7979.30, 0, 2083.10, 90, 'samme sted og retning som dagens liggebrett; ingen kollisjon (12,8 cm hoeyt), som i dag'),
]

cfg = dict(
    _comment='bay_kit: verkstedets loese utstyr (boelge 5, 8. desember 2026). Maalene er lest fra bay_kit_report.json.',
    name='bay_kit', cvar='s47.look.GasModels.BayKit', master_cvar='s47.look.GasModels',
    unreal_dir='/Game/CalicheService/Lift/BayKit',
    source='unreal/Signal47/Tools/calicheservice/lift/bay_kit/build_bay_kit.py',
    import_script='unreal/Signal47/Tools/calicheservice/lift/bay_kit/import_bay_kit.py',
    out_dir='~/scratch-bm/night-20261207/lift/bay_kit/out',
    units='meter; FBX: 1 enhet = 1 m (FBX_SCALE_UNITS), forward -Y, up Z',
    axes=dict(blender='x = hoeyre sett forfra, -y = front, z = opp',
              unreal_local='(x, -y, z) i cm etter import_recipe.import_mesh: fronten er Unreal lokal +Y',
              yaw='yaw_ue er FRotator(0, yaw, 0) i S47CalicheLift::Placed(). yaw 0: fronten mot tre +Z; yaw 180: fronten mot tre -Z (ut fra nordveggen); yaw -90: fronten mot tre +X (ut fra vestveggen), lokal +x mot tre -Z.',
              children='offset_ue_local_cm er barnets pivot i forelderens lokale Unreal-akser; samme yaw som forelderen hvis ikke annet staar'),
    bay_floor_y=FLB,
    materials=dict(rows='materials.json', size_px=rep['atlas'],
                   sets={s['material']: dict(textures_prefix=s['textures'], px_per_m=s['px_per_m'], meshes=sorted(m['mesh'] for m in rep['meshes'].values() if m['material'] == s['material']),
                                            uv_overlap_fraction=s['uv_overlap_fraction'], atlas_coverage=s['atlas_coverage'])
                         for s in rep['sets'].values()},
                   note='BC (sRGB, AO bakt inn), N (OpenGL), N_DX (det materials.json peker paa), R, M og AO. TyreRackLoad og PegToolsSet deler UV med Tyre og enkeltverktoeyene med vilje.'),
    meshes=meshes,
    tool_layout=dict(note='Verktoeyenes oppheng paa plata i PegDress sine lokale akser (Blender-meter x, z; y = 0). Unreal lokal cm = (x*100, 0, z*100). Tar spillet et verktoey bort, staar kroken og det malte omrisset igjen.',
                     tools={PRE + n: dict(x_m=x, z_m=z) for n, (x, z) in TOOLS}),
    tyre_rack=dict(rail_y_m=RAIL_Y, tier_rail_z_m=list(TIERS), tyre_centre_above_rail_m=round(REST, 4),
                   note='Loese dekk (SM_CalicheLift_BayTyre) settes med senter i (x, 0, skinne + %.4f), akse langs X. Hvert lag har plass til seks.' % REST),
    placement=placement,
    skipped_existing_models=[
        dict(asked='arbeidsbenk med skrustikke', use='/Game/EastWing/Props/Extras/SM_EW_MechanicBench (200 x 91 x 109 cm) og SM_EW_GreenBench eller SM_EW_DrawerCabinet for resten av de 3,6 m', where='vestveggen Z 2078.9..2082.5'),
        dict(asked='hullplate og skrunoekler/skrutrekkere', use='/Game/EastWing/Props/Workshop/SM_EW_Pegboard (tre stk, 122 x 122 cm) og SM_EW_WallTools paa den nordligste', where='X 7973.212, underkant Bay+1.05, senter Z 2079.48, 2080.70, 2081.92'),
        dict(asked='kompressor', use='/Game/EastWing/Props/Extras/SM_EW_AirCompressor', where='(7979.98, Bay, 2087.45), yaw 180'),
        dict(asked='slangetrommel paa vegg', use='/Game/EastWing/Props/Extras/SM_EW_HoseReel', where='nordveggen over kompressoren, for eksempel (7979.98, Bay+1.5, 2087.78)'),
        dict(asked='rullende verktoeykiste', use='/Game/EastWing/Props/Workshop/SM_EW_RedToolChest', where='(7973.47, Bay, 2083.40), som dagens kiste'),
        dict(asked='dekkstabel', use='/Game/EastWing/Props/Workshop/SM_EW_TyreStack', where='for eksempel (7973.65, Bay, 2086.55) ved vestveggen nord for doer 6'),
        dict(asked='garasjejekk', use='/Game/EastWing/Props/Extras/SM_EW_FloorJack', where='for eksempel (7973.60, Bay, 2086.95)'),
        dict(asked='sikringsskap med roer', use='/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_ElectricalBox (staar allerede, S47MidnightStation.cpp:4423) og /Game/EastWing/Props/Extras/SM_EW_CeilingConduit', where='uendret'),
    ],
    strip=[
        dict(what='benk, hullplate, verktoey, skrustikke, verktoeykasse og faktura (gs_interior.py:358..377)',
             materials=['M_WoodTop', 'M_SteelDark', 'M_Pegboard', 'M_PaintBlueLift', 'M_Chrome', 'M_PackRed', 'M_BagYellow', 'M_Black', 'M_PaintChest', 'M_Paper'],
             box_three_world_m=dict(x=[7973.20, 7974.00], y=[FLB, FLB + 2.30], z=[2078.85, 2082.55])),
        dict(what='den roede verktoeykista (gs_interior.py:378..381)', materials=['M_PaintChest', 'M_Chrome'],
             box_three_world_m=dict(x=[7973.20, 7973.73], y=[FLB, FLB + 1.20], z=[2082.95, 2083.85])),
        dict(what='de tre dekkstablene (gs_interior.py:383..388)', materials=['M_Tyre'],
             box_three_world_m=dict(x=[7973.50, 7975.70], y=[FLB, FLB + 1.15], z=[2086.70, 2087.60])),
        dict(what='oljefat, haandpumpe og kompressor (gs_interior.py:389..397)', materials=['M_PaintBlueLift', 'M_Steel', 'M_PaintChest', 'M_SteelDark'],
             box_three_world_m=dict(x=[7980.30, 7982.05], y=[FLB, FLB + 1.30], z=[2086.90, 2087.65])),
        dict(what='liggebrettet (gs_interior.py:399)', materials=['M_PaintChest'],
             box_three_world_m=dict(x=[7978.95, 7979.65], y=[FLB, FLB + 0.12], z=[2082.55, 2083.65])),
    ],
    strip_note='Boksene er de samme som PLAN.md boelge 3B (regnet fra Toms kilde, ikke kjoert). De maa kontrolleres i strip.log. Stasjonen er felles for alle spillmoduser: stripingen gjelder bare _Lift-nettet som Night Shift viser bak bryteren.',
    routes=dict(
        note='Alt staar inntil vegg der dagens klosser staar. Ingen ny gjenstand staar i en gangrute.',
        clear_widths_m=[
            dict(route='doer 6 til delelageret (aapning Z 2083.855..2085.105)', clear='1,25 m aapning uendret; naermeste nye ting er en jekkbukk 0,39 m nord for karmen og 0,38 m ut fra veggen'),
            dict(route='merket Cover (7974.18, 2085.51)', clear='0,60 m fra bukkens ytterkant til staastedet'),
            dict(route='langs nordveggen foran dekkstativet', clear='1,84 m fra dekkenes forkant (Z 2087.11) til den nordre loeftestolpen (Z 2085.27); 0,33 m mer enn i dag'),
            dict(route='BellSwitch og FirstAid (staasted Z 2085.89)', clear='balansereren staar 0,21 m vest for skapbanken og 0,44 m vest for bjellemerket; staastedene er frie'),
            dict(route='nordoesthjoernet', clear='oljepanna stikker til Z 2086.61, 0,35 m lenger ut enn dagens fat; 1,81 m til portens nordre karm (Z 2084.8)'),
            dict(route='porten, merkene Bay og TokenBay', clear='liggebrettet ligger der dagens ligger (X 7979.08..7979.52, Z 2082.59..2083.61), uten kollisjon'),
            dict(route='sikringen (staasted 7981.55, 2080.32) og trappa fra butikken', clear='ingen nye gjenstander'),
        ]),
    integrator_checklist=[
        'Plasser med pivot (S47CalicheLift::Placed), ikke med Prop(): Prop() sentrerer og skalerer etter bounding box.',
        'Prop() og annen kode maa ikke overstyre materialet paa lift-meshene.',
        'PegDress og PegBelts: y = 0 er hullplatas forside. Maal SM_EW_Pegboard i motoren og legg dem paa flata (omrissene er 0,5 mm tykke og ligger 0,5 mm foran).',
        'LOD1 finnes bare for mesh over 1 500 trekanter (lod1_file). Importer med import_lod_same_frame.',
        'Kollisjon staar i placement[].collision (enkle bokser eller sylindre i meter); FBX-ene har ingen UCX.',
        'Bevegelige deler er egne mesh: sveiv, lokk, trakt og tannstang (meshes[].moves).',
        'ShopRag er ensidig og ligger paa lokket til fat B.',
    ],
    problems=rep['problems'], tris_total_lod0=rep['tris_total_lod0'])
dst = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/bay_kit.json'))
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)
print('wrote', dst, len(meshes), 'meshes')
