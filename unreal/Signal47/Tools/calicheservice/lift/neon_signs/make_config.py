"""Skriver Config/Props/caliche_lift/neon_signs.json fra spesifikasjonen og de maalte rapportene.
  VENV/bin/python make_config.py UTMAPPE"""
import json
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import neon_spec as N

OUT = os.path.abspath(sys.argv[1])
data = json.load(open(os.path.join(OUT, 'meshes.json')))
build = json.load(open(os.path.join(OUT, 'build_report.json')))
check = json.load(open(os.path.join(OUT, 'check_report.json'))) if os.path.exists(os.path.join(OUT, 'check_report.json')) else {}
NEON = sorted(N.NEON.values())
parts = []
for p in data['lod0']:
    nm = p['name']
    b = build['meshes'][nm]
    pl = data['place'][nm]
    row = dict(mesh=nm, file=nm + '.fbx', lod1_file=nm + '_LOD1.fbx', slots=p['slots'], material_slots=p['slots'], emission_slots=[s for s in p['slots'] if s in NEON or s == N.LIT],
               pivot_three_m=pl['pivot_three_m'], rotation_ue=[0, pl['yaw_unreal_deg'], 0], yaw_blender_deg=pl['yaw_blender_deg'], where=pl['where'], pivot=p['notes'].get('hang', p['notes'].get('pivot', '')),
               bounds_local_m=p['bounds_local_m'], lod_triangles=b['tris'], ucx_boxes=0, ucx_object_m=[], moves=bool(p['notes'].get('moves')), uv_overlap_px_1024=b.get('uv_overlap_px_1024'),
               measured_fbx=check.get(nm + '.fbx', {}))
    for k in ('size', 'follows', 'centre_local_m'):
        if k in p['notes']:
            row[k] = p['notes'][k]
    parts.append(row)
def _bottoms():
    out = {}
    for p in data['lod0']:
        nm = p['name']
        if nm not in ('SM_CalicheLift_NeonOpen', 'SM_CalicheLift_NeonLager', 'SM_CalicheLift_NeonLight', 'SM_CalicheLift_NeonSmokes'):
            continue
        y0 = data['place'][nm]['pivot_three_m'][1]
        tube = [k for k, sl in enumerate(p['slots']) if sl in NEON]
        tv = set(i for f, sl in zip(p['faces'], p['face_slot']) if sl in tube for i in f)
        out[nm] = {'lowest_point': round(y0 + min(v[2] for v in p['verts']), 4), 'lowest_glass_tube': round(y0 + min(p['verts'][i][2] for i in tv), 4)}
    return out


BOTTOMS = _bottoms()
cfg = {
    '_comment': 'Boelge 6 (8. des 2026): neonskilt, lysskilt, prisliste, klistremerker og oppslag. Laget av neon_spec.py + paint_neon.py + lift2_blender.py. Ikke importert og ikke koblet inn: integrasjonsagenten leser denne.',
    'name': 'neon_signs', 'cvar': 's47.look.GasModels.NeonSigns', 'master_cvar': 's47.look.GasModels',
    'mode': 'Nye objekter (finnes ikke i stasjonen i dag). Bak bryter; verdien 0 = ingen skilt. Ingenting fjernes fra Station.',
    'unreal_folder': '/Game/CalicheService/Lift/NeonSigns',
    'source': ['Tools/calicheservice/lift/neon_signs/neon_spec.py', 'Tools/calicheservice/lift/neon_signs/paint_neon.py', 'Tools/calicheservice/lift/neon_signs/lift2_blender.py'],
    'import': 'Tools/calicheservice/lift/neon_signs/import_neon_signs.py', 'materials': 'Tools/calicheservice/lift/neon_signs/materials.json',
    'exports_dir': '~/scratch-bm/night-20261207/lift/neon_signs/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {'blender': 'skiltet vender mot +x; +y er betrakterens hoeyre; z opp. Pivot i opphengspunktet.',
             'unreal_local': 'X = ut av skiltet (mot betrakteren), Y = betrakterens VENSTRE, Z = opp. Plasser paa pivot_three_m med FRotator(0, yaw_unreal, 0) = rotation_ue; yaw 0 vender mot tre +X (forplassen), 180 inn i butikken, -90 mot tre -Z (soer).'},
    'brands_invented': {'ARROYO': 'lager (nytt)', 'YUCCA LIGHT': 'lettoel (nytt)', 'PALOMINO': 'sigaretter (Toms merke i gs_labels.py)', 'MESA / COYOTE / SILVER SAGE / RANCHO / TUMBLEWEED': 'sigaretter paa prislista (Toms merker)',
                        'LUCKY MESA': 'skrapelodd (Toms merke)', 'BLUE NORTHER': 'is (isboksens merke)', 'HI-MESA SIGN WORKS': 'trafoens merkeskilt (nytt)'},
    'emission': {
        'slots': {s: 'glassroer, egen farge; EmissiveFactor styres per spor (flimmer, blink, av)' for s in NEON},
        'M_SignLit': 'gjennomlyst plast (lysskiltets motiv og urskiva): BC ganget med EmissiveFactor',
        'defaults': 'materials.json: emission_strength 20 paa roerene, 1,6 paa M_SignLit (som brusautomatens M_SodaPanel). Ikke proevd i motoren; juster mot eksponeringen i StepExposure.',
        'light_hint': 'Eevee og Lumen lyser lite fra saa tynne roer: sett ett svakt farget punktlys 7 cm foran hvert skilt per farge (klokka 0,3 m foran, ellers blaaser urskiva ut; forhaandsvisningen bruker 3 W per farge), og la det foelge samme flimmer.'},
    'sight_rule': {
        'rule': 'Nedre to tredeler av hovedrutene i frontvinduet holdes fri (tre Y 6.1425..7.036), og midtfaget (betalingsluka, z 2072.575..2073.425) har ingen skilt. Vindusskiltene er hoeyst 0,41 m hoeye og henger med underkant paa 7.05 eller hoeyere.',
        'why': 'Betjenten maa se kunder ved doera og forplassen gjennom vinduet. Siktlinja fra oeyehoeyde 7.05 bak disken (x -19.3) til pumpene (x -10.25, hoeyde ca. 5.5) krysser glasset paa ca. 6.65, under skiltene.',
        'window_sign_bottoms_three_y': BOTTOMS,
        'window_sign_bottoms_note': 'Maalt i meshes.json. Grensen er 7.036. Det eneste som kan gaa under ramma er trekkjedet (1 mm) med kula (9 mm), 5 cm langt.'},
    'parts': parts,
    'textures': {'set': 'T_CalicheLift_NeonSigns', 'resolution': 2048, 'px_per_m': '1024 paa rammer og hus; 1500 til 2000 paa trykk', 'atlas_fill': data['atlases']['T_CalicheLift_NeonSigns']['fill'],
                 'files': {'base_color': 'T_CalicheLift_NeonSigns_BC.png', 'normal_opengl': 'T_CalicheLift_NeonSigns_N.png', 'normal_directx': 'T_CalicheLift_NeonSigns_N_DX.png',
                           'roughness': 'T_CalicheLift_NeonSigns_R.png', 'metallic': 'T_CalicheLift_NeonSigns_M.png'},
                 'shared_uv': 'Smaadeler (rammestag, kjetting, ledning, stoetter, svartmalte roer) deler smaa fargefelt i atlaset med vilje. Glassroerene har UV i ett punkt (ensfargede materialer).',
                 'text_painted': sorted(set(data['said']))},
    'totals': {'lod_triangles': build['total'], 'budget_lod0': 30000},
    'strip': [],
    'strip_note': 'Ingenting fjernes fra Station. Vindusskiltene forutsetter storefront-settet (de henger i smyget bak den nye karmen); med dagens hvite karm maa de flyttes 3 cm inn (tre X 7982.90).',
    'check': ['Ikke proevd i spillet.', 'Over kjoeleveggen: se at skiltene ikke treffer lysroersarmaturene i himlingen (tube_fixture) eller kjoelerens overskriftskasse; flytt i Z om noedvendig.',
              'Oestveggen over vinduet (klokke og lysskilt): Toms kilde har smaa kort og skilt paa veggene; se at de ikke overlapper.',
              'Klistremerkene ligger 4 mm innenfor bladets midtplan; doors-settets glass kan ligge annerledes (z-kamp eller synlig glippe).'],
}
dst = os.path.join(HERE, '..', '..', '..', '..', 'Config', 'Props', 'caliche_lift', 'neon_signs.json')
json.dump(cfg, open(dst, 'w'), indent=1, ensure_ascii=False)
print('skrev', os.path.abspath(dst), build['total'])
