"""Skriver Config/Props/caliche_lift/doors.json og materials.json fra doors_spec.py (vanlig python3, ingen Blender).

  python3 make_config.py [UTMAPPE]

Finnes UTMAPPE/check_report.json (fra build_doors.py check), legges de målte tallene fra FBX-ene ved siden av tallene fra
oppskriften, og avvik stopper skriptet.
"""
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import doors_spec as S

OUT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else None
CONFIG = HERE.parents[3] / 'Config/Props/caliche_lift/doors.json'
atlases, meshes = S.build_all()
check = None
if OUT and (OUT / 'check_report.json').is_file():
    check = json.loads((OUT / 'check_report.json').read_text())


def r4(v):
    return [round(x, 4) for x in v]


def slots_of(m):
    order = []
    for f in m.faces:
        if f[4] not in order:
            order.append(f[4])
    return sorted(order, key=lambda s: (s != m.slot, s))


def part(name, role, extra):
    m0, m1 = meshes[name]
    lo, hi = m0.bounds()
    p = {'mesh': name, 'role': role, 'file': name + '.fbx', 'lod1_file': name + '_LOD1.fbx', 'slots': slots_of(m0), 'lod_triangles': [m0.tris(), m1.tris()],
         'bounds_local_m': [r4(lo), r4(hi)], 'bounds_note': 'Blender-meter; UE-lokal er (x, -y, z) * 100'}
    if m0.ucx:
        P = [m0.to_blender((x, y, z)) for (a, b) in m0.ucx for x in (a[0], b[0]) for y in (a[1], b[1]) for z in (a[2], b[2])]
        p['ucx'] = {'name': 'UCX_%s_01' % name, 'in_fbx': True, 'box_local_m': [r4([min(q[i] for q in P) for i in range(3)]), r4([max(q[i] for q in P) for i in range(3)])]}
        p['ucx_boxes'] = 1
    else:
        p['ucx'] = None
        p['ucx_boxes'] = 0
    p.update(extra)
    if check:
        c = check['meshes'][name]
        p['measured_fbx'] = {'lod_triangles': [c['lod0']['triangles'], c['lod1']['triangles']], 'bounds_local_m': c['lod0']['bounds_m'],
                             'uv_overlap_px_2048': [c['lod0']['uv_overlap_px_2048'], c['lod1']['uv_overlap_px_2048']]}
        assert p['measured_fbx']['lod_triangles'] == p['lod_triangles'], (name, p['measured_fbx'])
    return p


parts = [
    part('SM_CalicheLift_DoorFrontLeaf', 'leaf', {
        'moves': True, 'pivot': 'hengsellinja (bladets midtplan, åpningskanten z 2066.65) på butikkgulvet 5.4455',
        'leaf_box_m': {'width': round(S.F_LEAF[1] - S.F_LEAF[0], 3), 'height': round(S.F_LEAF[3] - S.F_LEAF[2], 3), 'thickness': S.T_SLAB, 'from_hinge': S.F_LEAF[0], 'above_floor': S.F_LEAF[2]},
        'axes_unreal_local': 'X = byens x (ut, mot forplassen), Y = byens z (fra hengsel mot lås), Z = opp. Samme akser som gas_station_Door, bare med pivot i hengselet.'}),
    part('SM_CalicheLift_DoorFrontFrame', 'frame', {
        'moves': False, 'pivot': 'samme punkt som bladet', 'opening_m': {'width': round(S.F_OPEN_W, 3), 'height': round(S.F_OPEN_TOP, 3)},
        'envelope_note': 'Samme ytre mål som de gamle M_Alu-boksene i Station: stolper 95 mm brede og 100 mm dype utenpå stukkaturen, overligger til 2,287 over gulvet. Terskelen er en 8 mm sadel på gulvet (den gamle lå under trappetoppen).'}),
]
for kind, k in S.KINDS.items():
    common = {'kind': kind, 'family': k['fam'], 'opening_width_m': k['W'], 'hand': k['hand'], 'features': list(k['feat']), 'doors_index': k['doors']}
    parts.append(part('SM_CalicheLift_Door%sLeaf' % kind, 'leaf', dict(common, moves=True, pivot='hengselpunktet DoorAt(I, Hinge*Width/2, 0): åpningskanten, veggens midtplan, gulvet',
                      code_box_m={'thickness': S.BOX_T, 'height': S.LEAF_H, 'width': round(k['W'] - 2 * S.EDGE, 3), 'from_hinge': S.EDGE},
                      visible_slab_thickness_m=S.T_SLAB, hardware_half_depth_m=S.GRIP_HALF,
                      axes_unreal_local='X fra hengsel mot lås, Z opp, svingsiden er Y * hand')))
    parts.append(part('SM_CalicheLift_Door%sFrame' % kind, 'frame', dict(common, moves=False, pivot='samme punkt som bladet', deep=k['deep'],
                      profile_m={'face_width': 0.058, 'outer_edge_from_opening': 0.048, 'rabbet_inside_opening': 0.010, 'stop_inside_opening': 0.029,
                                 'depth_pull_side': 0.122 if k['deep'] else 0.100, 'depth_push_side': 0.224 if k['deep'] else 0.100, 'head_rabbet_height': round(S.HEAD - 0.010, 3),
                                 'top': round(S.HEAD + 0.048, 3)})))

sets = {}
for n in ('Front', 'Wood', 'Steel', 'WireGlass'):
    a = atlases[n]
    files = {'base_color': 'T_CalicheLift_Door%s_BC.png' % n}
    if n != 'WireGlass':
        files.update(normal_opengl='T_CalicheLift_Door%s_N.png' % n, normal_directx='T_CalicheLift_Door%s_N_DX.png' % n, roughness='T_CalicheLift_Door%s_R.png' % n,
                     metallic='T_CalicheLift_Door%s_M.png' % n)
    sets[n] = {'set': 'T_CalicheLift_Door' + n, 'resolution': list(a.size), 'fill': round(a.used, 3), 'rects': len(a.rects), 'files': files}
sets['Front']['texel_px_per_m'] = {'inside_faces_and_edges': 1024, 'outside_faces_frame_threshold': 512}
sets['Wood']['texel_px_per_m'] = {'all': 1024}
sets['Steel']['texel_px_per_m'] = {'inside': 1024, 'receiving_door_outside_face_and_hardware': 512}
sets['WireGlass']['texel_px_per_m'] = {'all': 1024}
sets['WireGlass']['note'] = 'RGBA: alfa 1 i tråden, 0,3 til 0,75 i glasset (støv). Ett felt, delt av alle tre rutene.'

fx = S.FX + 8000.0
config = {
    '_comment': 'MODEL-PLAN punkt 8 (bølge 2, 8. des 2026): dørfamilien. Laget av make_config.py fra doors_spec.py. Ikke koblet inn: integrasjonsagenten leser denne.',
    'name': 'doors',
    'cvar': 's47.look.GasModels.Doors',
    'unreal_folder': '/Game/CalicheService/Lift/Doors',
    'source': 'Tools/calicheservice/lift/doors/doors_spec.py (geometri og UV), paint_doors.py (kart), build_doors.py (Blender: FBX, bilder, kontroll)',
    'import': 'Tools/calicheservice/lift/doors/import_doors.py',
    'exports_dir': '~/scratch-bm/night-20261207/lift/doors/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {
        'three_world': 'x øst, y opp, z sør (S47Three::ToUE gir UE (x, z, y) * 100)',
        'front_door': 'UE-lokal X = byens x, Y = byens z, Z = opp; bladet ligger langs +Y fra pivoten når det er lukket',
        'interior_doors': 'UE-lokal X fra hengsel mot lås, Z opp. Lukket gir og åpen gir står per dør i instances (closed_yaw_ue, open_yaw_ue).',
    },
    'parts': parts,
    'instances': S.instances(),
    'instance_rule': {
        'leaf': 'SetWorldLocationAndRotation(S47Three::ToUE(hinge_three_world_m), FRotator(0, Open ? open_yaw_ue : closed_yaw_ue, 0)). Ingen skalering, ingen forskyvning av sentrum.',
        'frame': 'Samme sted, alltid closed_yaw_ue.',
        'closed_yaw_from_code': 'AlongX ? (Hinge < 0 ? 0 : 180) : (Hinge > 0 ? -90 : 90)',
        'swing_sign_from_code': 'AlongX ? -Hinge*Swing : Hinge*Swing; open_yaw = closed_yaw + 90 * swing_sign. Hver mesh er bygd for sin hånd og kan ikke brukes på en dør med motsatt fortegn uten speiling.',
        'hinge_point_from_code': 'DoorAt(I, D.Hinge*D.Width*.5, 0.), det samme punktet DoorState allerede regner ut',
    },
    'materials': {
        'M_CalicheLift_DoorFront': 'inngangsdøras blad, karm, terskel, beslag og lapper (T_CalicheLift_DoorFront, 4096 x 2048)',
        'M_CalicheLift_DoorWood': 'de fire brune innerdørene med karm (T_CalicheLift_DoorWood, 4096)',
        'M_CalicheLift_DoorSteel': 'de to stålmalte dørene med karm (T_CalicheLift_DoorSteel, 4096)',
        S.SLOT_GLASS_FRONT: 'inngangsdøras to ruter. IKKE laget av importen: sporet bindes til /Game/Free/Town/gas_station/Materials/M_GlassNight, som S47StationWindow (L-12) og S47StationSurfaces finner på navnet.',
        S.SLOT_GLASS_WIRE: 'trådglasset i Wood100, Wood135 og Steel125: gjennomskinnelig med alfa fra BC. Må prøves i spillet for Lumen-støy; nødløsning er opacity_from_base_color av (da blir ruta tett).',
    },
    'textures': sets,
    'front_door': {
        'replaces': 'prop gasDoor (gas_station_Door, 2 353 trekanter med bokstaver som geometri) og de fire M_Alu-karmboksene som er bakt inn i Station',
        'town_json_gasDoor': S.instances()[0]['town_json'],
        'town_json_note': 'Med pivot i hengselet blir "hinge" [0, 0] og "at" hengselpunktet. "block" er samme rektangel som før, regnet om til den nye pivoten. deg 95 og bruken gasDoor er uendret. Karmen legges som egen prop på samme "at" uten "door".',
        'swing': 'Positiv gir i UE: låskanten går mot byens -x, altså inn i butikken (som i dag). Skyvebøylen sitter ute, trekkhåndtaket inne.',
        'text_baked': ['SEEN LIGHTS? CALL THE NIGHT LINE 1420 AM MIDNIGHT TO FOUR (lappen, vendt ut)', 'OPEN 6 AM - 10 PM (vendt ut)', 'CLOSED (ut) / OPEN (inn)', 'MESA CHARGE, TRAVEL CHEX, NO SHIRT NO SHOES NO SERVICE (ut)', 'THANK YOU COME AGAIN (inn)', 'PUSH (ute), PULL (inne)'],
        'brace_slat': 'Pakkelekta (Bar, 5 x 116 x 7 cm ved x 7983.00, høyde gulv + 0,97 til 1,04) går fritt mellom trekkhåndtakets to fester (0,90 og 1,20) og bak grepet (85 mm klaring); den ligger mot midtsprossen.',
        'closer': 'Lukkerhuset og armen sitter på bladet (ute, øverst ved hengselet) og følger det; festet under overliggerens stopplist blir stående. Armen leddes ikke.',
    },
    'interior_doors': {
        'replaces': 'Leaves[I] og Grips[I] (kuber) og de to Galv-kubene per dør i FS47MidnightBackrooms::FinishExterior; DoorState setter bare ny transform (se instance_rule)',
        'unchanged': 'Block-rektanglene i DoorState, FacingDoor, DoorPrompt, lyden og merkene (BackExit, BackStaffDoor ...). UCX-boksen i hvert blad er kodens kube: 0,061 x 2,09 x (Width - 0,026).',
        'header_boxes': 'Overstykket over hver dør (fra 2,12) kan stå: karmens overligger går fra 2,093 til 2,151 og dekker underkanten.',
        'liner_boxes': 'De brune foringene {.24, 2.104, .024} ved dør 3, 4 og 6 (indeks 2, 3, 5) ligger inne i den dype karmen og kan fjernes når cvaren er på.',
        'deep_frame': 'Dør 3, 4 og 6 står i den originale vestveggen (0,23 m tykk). Over overliggeren sitter en dekklist (2,143 til 2,208 over gulvet, 2 mm utenpå veggflata på butikksiden, flukt med karmen på bakromssiden) fordi veggen er skåret til 2,18. Karmen der fôrer hele smyget: 0,122 på trekksiden (bakrommet) og 0,224 på skyvesiden (x 7973.234): 30 mm utenpå butikkpanelet og 4 mm foran brystningslista og skiltplanet (x 7973.23). Karmtoppen er 2,151 over gulvet; skiltteksten har midten på 2,21 og må ses i spillet (dekker karmen underkanten av teksten, senk skyvesiden til 0,216).',
        'open_leaf': 'Koden dreier bladet om midtplanet i åpningskanten, ikke om hengseltappen. Åpent blad står derfor om lag 3 cm inn i hengselstolpen (som kuben gjør i dag). Hengseltappene står i karmen og skjules av det åpne bladet.',
        'wide_leaves': 'Dør 3 (1,35), 5 (1,50) og 6 (1,25) er enkeltblad fordi koden dreier ett blad. Et ekte blad er sjelden over 1,2 m; se rapporten.',
    },
    'strip': [
        {'what': 'gammel aluminiumskarm rundt inngangsdøra (fire bokser, M_Alu)', 'materials': ['M_Alu'],
         'box_three_world_m': {'x': [round(fx - 0.002, 4), round(fx + 0.112, 4)], 'y': [round(S.DY0 - 0.062, 4), round(S.DY1 + 0.097, 4)], 'z': [round(S.DZ0 - 0.097, 4), round(S.DZ1 + 0.097, 4)]}},
    ],
    'strip_note': 'Samme radform som counter.json (what, box_three_world_m, materials). Innerdørene har ingenting i Station. prepare_backyard.py må få ("doors", "Doors") i LIFT_PARTS og lese radene som for counter. Uten strippen står den nye karmen inni den gamle (samme ytre mål, z-kamp).',
    'marks_kept': {
        'gasDoor_use': 'town:gasDoor og AS47Props::UseDoor("gasDoor") uendret',
        'DoorOutside_DoorInside': '(7984.8, 2067.20) og (7982.35, 2067.20) uendret; åpningen er 1,10 m fri (1,074 mellom stopplistene)',
        'door_aim': 'DoorAt(I, 0, 1.07): knott, vrider og trekkhåndtak har midten på 1,07 og 0,087 fra bladets låskant, som Grips',
    },
}
CONFIG.parent.mkdir(parents=True, exist_ok=True)
CONFIG.write_text(json.dumps(config, indent=1, ensure_ascii=False) + '\n')

rows = []
for n, note in (('Front', 'Inngangsdøra.'), ('Wood', 'De brune innerdørene.'), ('Steel', 'De stålmalte dørene.')):
    rows.append({'name': 'M_CalicheLift_Door' + n, 'base_color_linear': [1, 1, 1, 1], 'metallic': 0.0, 'roughness': 0.6, 'specular': 0.5, 'normal_strength': 1.0, 'two_sided': False,
                 'textures': {'base_color': 'T_CalicheLift_Door%s_BC.png' % n, 'normal': 'T_CalicheLift_Door%s_N_DX.png' % n, 'roughness': 'T_CalicheLift_Door%s_R.png' % n,
                              'metallic': 'T_CalicheLift_Door%s_M.png' % n},
                 'note': note + ' N_DX fordi import_recipe.material() ikke snur grønn kanal; T_..._N.png er samme kart i OpenGL.'})
rows.append({'name': S.SLOT_GLASS_WIRE, 'base_color_linear': [1, 1, 1, 1], 'metallic': 0.0, 'roughness': 0.12, 'specular': 0.5, 'two_sided': False, 'opacity_from_base_color': True,
             'alpha_mode': 'translucent', 'textures': {'base_color': 'T_CalicheLift_DoorWireGlass_BC.png'},
             'note': 'Trådglass. Alfa fra BC (tråden tett, glasset 0,3 til 0,75). To plan rygg mot rygg, derfor ikke tosidig.'})
(HERE / 'materials.json').write_text(json.dumps(rows, indent=1, ensure_ascii=False) + '\n')
print('skrev', CONFIG, 'og materials.json;', len(parts), 'deler,', len(config['instances']), 'dører')
