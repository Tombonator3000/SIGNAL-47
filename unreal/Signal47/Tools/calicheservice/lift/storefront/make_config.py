"""Skriver Config/Props/caliche_lift/storefront.json fra spesifikasjonen og de maalte rapportene.
  VENV/bin/python make_config.py UTMAPPE"""
import json
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sfkit as K
import storefront_spec as SP

OUT = os.path.abspath(sys.argv[1])
data = json.load(open(os.path.join(OUT, 'meshes.json')))
build = json.load(open(os.path.join(OUT, 'build_report.json')))
check = json.load(open(os.path.join(OUT, 'check_report.json'))) if os.path.exists(os.path.join(OUT, 'check_report.json')) else {}
strip = json.load(open(os.path.join(HERE, 'strip.json')))
strip_test = json.load(open(os.path.join(OUT, 'strip_test.json'))) if os.path.exists(os.path.join(OUT, 'strip_test.json')) else None
PIV = {'SM_CalicheLift_StoreFront': 'midt nederst i vindusaapningen, paa ytterveggens flate (tre X 7983.025)',
       'SM_CalicheLift_StorePaySash': 'midt nederst paa heveramma i lukket stilling (paa terskelplata, 28 mm innenfor veggflaten)',
       'SM_CalicheLift_StoreDoorTransom': 'samme punkt som SM_CalicheLift_DoorFrontLeaf/-Frame: hengsellinja paa butikkgulvet',
       'SM_CalicheLift_StoreDoorGuard': 'samme punkt som SM_CalicheLift_DoorFrontLeaf: hengsellinja paa butikkgulvet; settes paa bladets transform'}
parts = []
for p in data['lod0']:
    nm = p['name']
    b = build['meshes'][nm]
    fb = check.get(nm + '.fbx', {})
    row = dict(mesh=nm, file=nm + '.fbx', lod1_file=nm + '_LOD1.fbx', slots=p['slots'], material_slots=p['slots'], pivot_three_m=K.three(p['origin']), pivot=PIV[nm],
               bounds_local_m=p['bounds_local_m'], lod_triangles=b['tris'], ucx_boxes=len(p['ucx']), ucx_object_m=p['ucx'], moves=bool(p['notes'].get('moves')),
               uv_overlap_px_1024=b.get('uv_overlap_px_1024'), measured_fbx={k: v for k, v in fb.items()})
    row.update({k: v for k, v in p['notes'].items() if k != 'moves'})
    parts.append(row)
O = SP.O
def t3(s, t, d):
    return K.three(SP.pt(s, t, d))
cfg = {
    '_comment': 'Boelge 6 (8. des 2026): ny butikkfront i den eksisterende vindusaapningen. Laget av storefront_spec.py + paint_storefront.py + lift2_blender.py. Ikke importert og ikke koblet inn: integrasjonsagenten leser denne.',
    'name': 'storefront', 'cvar': 's47.look.GasModels.StoreFront', 'master_cvar': 's47.look.GasModels',
    'mode': 'Stasjonen er felles for alle modi. Settes inn bak bryter; verdien 0 = dagens hvite karm (da maa strip-boksene ikke brukes, se strip_note).',
    'unreal_folder': '/Game/CalicheService/Lift/StoreFront',
    'source': ['Tools/calicheservice/lift/storefront/storefront_spec.py', 'Tools/calicheservice/lift/storefront/paint_storefront.py', 'Tools/calicheservice/lift/storefront/lift2_blender.py'],
    'import': 'Tools/calicheservice/lift/storefront/import_storefront.py', 'materials': 'Tools/calicheservice/lift/storefront/materials.json',
    'exports_dir': '~/scratch-bm/night-20261207/lift/storefront/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {'blender': 'x = tre X (ut paa forplassen), y = minus tre Z, z = opp', 'unreal_local': 'X = tre X, Y = tre Z, Z = tre Y. Ingen rotasjon: FRotator(0,0,0), skala 1.'},
    'opening_measured': {
        'source': 'gas_station.py: WZ0, WZ1, WY0, WY1 = 2070.7, 2075.3, F1 + 0.675, F1 + 2.425; FX = -16.975; innervegg IX1 = -17.2',
        'width_m': 4.6, 'height_m': 1.75, 'three_world_m': {'x_wall_face': 7983.025, 'x_inner_wall': 7982.8, 'y': [6.0925, 7.8425], 'z': [2070.7, 2075.3]},
        'sill_over_shop_floor_m': round(SP.WY0 - SP.FLO, 4), 'head_over_shop_floor_m': round(SP.WY1 - SP.FLO, 4), 'wall_thickness_m': 0.225},
    'frame': {
        'outer_size_m': [4.6, 1.75], 'fits': 'Karmen staar INNE i aapningen, kant i kant med hullet (ingen klaring; 8 mm fugemasse paa utsiden). Dagens karm laa utenpaa veggen, 4,80 x 1,95 m.',
        'profile_m': {'face': 0.05, 'depth': 0.115, 'in_front_of_wall': 0.030, 'behind_wall_face': 0.085},
        'three_world_x': [round(8000 + SP.FX + SP.DB, 4), round(8000 + SP.FX + SP.DF, 4)], 'glass_plane_three_x': round(8000 + SP.FX + SP.GL, 4),
        'bays_three_z': 'Fem fag. Glassbredder fra nord til soer: 0,85 / 0,875 / 0,85 (luka) / 0,875 / 0,85 m. Sprossenes senter: z 2074.375, 2073.45, 2072.55, 2071.625.',
        'bay_centres_three_z': [2074.825, 2073.9125, 2073.0, 2072.0875, 2071.175],
        'transom': 'Losholt 50 mm, underkant 1,39 m over aapningens bunn (tre Y 7.4825..7.5325). Overlys 0,26 m hoeye med skiltmalerens tekst (GROCERIES, COLD DRINKS, NIGHT WINDOW, ICE & SNACKS, MOTOR OIL, lest utenfra fra venstre).',
        'main_pane_clear_m': {'bottom_over_opening': 0.05, 'top_over_opening': 1.39, 'height': 1.34, 'three_y': [6.1425, 7.4825]},
        'sight_rule': 'Nedre to tredeler av hovedrutene (tre Y 6.1425..7.036) holdes fri: ingen skilt, ingen malt tekst. Bare stoev, falmet tilbudsskrift (alfa under 0,35) og to haandavtrykk ligger der.'},
    'extra_outside_wall': {
        'gate_track_three_m': {'x': [7983.025, 7983.097], 'y': [7.8465, 7.8985], 'z': [2070.5, 2075.5]},
        'gate_stacks_three_m': [{'x': [7983.045, 7983.083], 'y': [6.0625, 7.8645], 'z': [2070.523, 2070.698]}, {'x': [7983.045, 7983.083], 'y': [6.0625, 7.8645], 'z': [2075.302, 2075.477]}],
        'sill_flashing_three_m': {'x': [7983.025, 7983.193], 'y': [5.9745, 6.0965], 'z': [2070.7, 2075.3]},
        'note': 'Toppskinna ligger der dagens karm hadde overstykket (under GROCERY-bokstavene, som begynner ca. 7,97). Stablene staar paa veggen ved siden av aapningen. Betongbenken under vinduet (M_ConcreteClean) blir staaende; blikket ligger over den.'},
    'pay_window': {
        'keeps_function': 'Proxyen gasWindow og betjentens plass (x -17.4, z 2073) er uroert. Midtfaget har ingen bunnprofil: en 6 mm terskelplate i rustfritt gaar gjennom karmen og ut i skaalbrettet.',
        'hatch_clear_three_m': {'y': [round(SP.WY0 + 0.006, 4), round(SP.WY0 + SP.HATCH_RAIL[0], 4)], 'z': [2072.575, 2073.425]},
        'sash': 'SM_CalicheLift_StorePaySash er en heveramme (0,84 x 0,55 m) som skyves rett OPP 0,44 m bak den faste ruta over. Lukket = pivot_three_m. Aapen = pivot + (0, 0.44, 0) i tre-verden (UE-lokal +Z 44 cm).',
        'tray_three_m': {'x': [7983.025, 7983.225], 'y': [round(SP.WY0 - 0.035, 4), round(SP.WY0 + 0.03, 4)], 'z': [2072.7, 2073.3]},
        'tray_note': 'Samme ytre maal og plass som dagens skuffebrett (M_Galv), saa mynter og kort lander paa samme hoeyde (tre Y 6.0925).',
        'intercom_three_m': t3(0.45, 0.755, SP.DF + 0.016), 'hatch_centre_three_m': t3(0.0, 0.28, 0.0), 'tray_centre_three_m': t3(0.0, 0.0, 0.10)},
    'door': {
        'meets_doors_set': 'Inngangsdoeras blad og karm er doors-settet (SM_CalicheLift_DoorFrontLeaf/-Frame). Dette settet legger bare til: blindt overlys paa veggen over karmen (1,29 x 0,38 m, AIR CONDITIONED) med dryppnese, og sparkeplate (inne) + to stoetboeyler (ute) som foelger bladet.',
        'transom_three_m': {'x': [7983.025, 7983.14], 'y': [7.7325, 8.1165], 'z': [2066.525, 2067.875]},
        'guard': 'SM_CalicheLift_StoreDoorGuard settes paa SAMME transform som bladet (ogsaa naar det svinger). Boeylene sitter 0,44 og 0,70 m over gulvet paa utsiden (mellom bladets sparkeplate og skyveboeylen), sparkeplata 0,025..0,245 m paa innsiden.',
        'check': 'Ikke proevd mot doors-settets blad i samme scene (forhaandsvisningen viser Toms gamle doer). Se at boeylenes fester treffer bladets stolper (70 mm) og at sparkeplata ikke kolliderer med noe paa bladets innside.'},
    'awning': 'Ikke bygget. Fasaden har allerede Toms flate markise (0,725 m dyp, underkant tre Y 8.80) rett over vinduet og doera, med to lysroer under; en ekstra solskjerm ville dekke CALICHE SERVICE / GROCERY-bokstavene.',
    'security': 'Saksegitter (foldet) i stedet for rullegitter: en kasse over vinduet ville dekket GROCERY-bokstavene. Gitteret er statisk og foldet; et utdratt gitter er ikke modellert.',
    'parts': parts,
    'textures': {
        'set': 'T_CalicheLift_StoreFront', 'resolution': 2048, 'px_per_m': data['atlases']['T_CalicheLift_StoreFront']['dens'], 'atlas_fill': data['atlases']['T_CalicheLift_StoreFront']['fill'],
        'files': {'base_color': 'T_CalicheLift_StoreFront_BC.png', 'normal_opengl': 'T_CalicheLift_StoreFront_N.png', 'normal_directx': 'T_CalicheLift_StoreFront_N_DX.png',
                  'roughness': 'T_CalicheLift_StoreFront_R.png', 'metallic': 'T_CalicheLift_StoreFront_M.png'},
        'glass': {'set': 'T_CalicheLift_StoreGlass', 'resolution': [4096, 2048], 'px_per_m': 888, 'files': {'base_color_rgba': 'T_CalicheLift_StoreGlass_BC.png', 'roughness': 'T_CalicheLift_StoreGlass_R.png'},
                  'note': 'Avvik fra ett 2K-sett: glasset har et eget 4096 x 2048 RGBA-kart saa skiltmalerens tekst (bokstavhoeyde 7 til 11 cm) er skarp paa 1,5 m. Kan halveres til 2048 x 1024 uten andre endringer.'},
        'shared_uv': 'Liggende profiler deler oeyer annethvert fag (sill_a/b, tran_a/b, head_a/b), de to ytterste sprossene deler mull_a, gitterstavene deler gate_bar og saksene gate_link. Det er meningen (ikke bakte kart, men malte).',
        'text_painted': data['said']},
    'emission_slots': [],
    'strip': strip,
    'strip_note': 'Samme radform som counter.json og doors.json (what, materials, box_three_world_m): fjern bare flater med de oppgitte materialene der ALLE hjoerner ligger i boksen. Stripen maa foelge bryteren: med s47.look.GasModels.StoreFront 0 skal Station vaere uroert. NIGHT WINDOW-skiltet, RING BELL, ringeknappen og klokka (z 2070.02..2070.48) ligger utenfor boksene og blir staaende. Betongbenken (M_ConcreteClean) blir staaende. Innvendig listverk (M_WoodTop), laminatbenken og smyget (M_InPaint) er ikke roert.',
    'strip_test': strip_test,
    'integration_notes': [
        'L-12 (S47StationWindow.cpp) gjoer M_GlassNight halvspeilet om natta. Vindusruta er naa M_StoreGlass: legg det sporet til samme effekt, ellers speiler bare doerglasset.',
        'S47StationSurfaces.cpp:376 lister M_GlassNight blant materialene den kjenner; M_StoreGlass og M_CalicheLift_StoreFront er nye navn.',
        'Gangkollisjonen (town.json gasStation.blocks) er uendret. Meshets UCX: en boks for hele vinduet (ogsaa luka: som dagens rute stopper den linjespor), en for brettet, to for gitterstablene.',
        'Neonskiltene (neon_signs.json) henger i smyget BAK karmen (tre X 7982.925) og paa glasset i soerfaget.',
        'Isboksen (z 2068.315..2069.72) og brusautomaten (z 2075.988..2077.0) er ikke dekket: gitterstablene slutter paa z 2070.523 og 2075.477.'],
    'weak': 'Se README.md, avsnittet Svakt.',
}
dst = os.path.join(HERE, '..', '..', '..', '..', 'Config', 'Props', 'caliche_lift', 'storefront.json')
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)
print('skrev', os.path.abspath(dst), [(p['mesh'], p['lod_triangles']) for p in parts], build['total'])
