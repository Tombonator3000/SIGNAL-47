"""Skriver Config/Props/caliche_lift/soda_machine.json fra soda_spec.py og build_report.json (maalte tall).
  python3 make_config.py UTMAPPE      (vanlig python, trenger numpy: bruk venv)"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import soda_spec as S

OUT = os.path.abspath(sys.argv[1])
rep = json.load(open(os.path.join(OUT, 'build_report.json')))
PX, PY, PZ = S.PIVOT_THREE


def three(p):
    """objektrom (x, y, z) -> tre-verdenens meter (X, Y opp, Z)."""
    return [round(PX + p[0], 4), round(PY + p[2], 4), round(PZ - p[1], 4)]


parts = []
for M in S.MESHES:
    r = rep['meshes'][M['mesh']]
    parts.append(dict(mesh=M['mesh'], file=M['mesh'] + '.fbx', lod1_file=M['mesh'] + '_LOD1.fbx', slots=M['slots'], material_slots=M['slots'],
                      pivot_object_m=list(M['origin']), pivot_three_m=three(M['origin']), bounds_local_m=r['bounds_local_m'], lod_triangles=r['tris'],
                      ucx_boxes=len(M.get('ucx', [])), ucx_object_m=[[list(a), list(b)] for a, b in M.get('ucx', [])], moves=M['moves']))
parts[0]['pivot'] = 'midt i fotavtrykket, paa hoeyeste bakkepunkt under automaten; sokkel og bein gaar 0,11 m under pivot fordi plata heller'
parts[1]['pivot'] = 'hengselaksen oeverst paa klaffen (langs UE-lokal Y), midt paa'
parts[1]['pose'] = 'SetWorldLocationAndRotation(ToUE(pivot_three_m), FRotator(-Angle, 0, 0)); Angle 0 = lukket, 35..60 = skjoevet inn. Fortegnet er regnet, ikke proevd i motoren: underkanten skal gaa INN i automaten.'
cfg = {
    '_comment': 'Boelge 5 (8. des 2026): brusautomaten ved kassevinduet. Laget av soda_spec.py + paint_soda.py + lift_blender.py. Ikke importert og ikke koblet inn: integrasjonsagenten leser denne.',
    'name': S.NAME, 'cvar': 's47.look.GasModels.SodaMachine', 'master_cvar': 's47.look.GasModels', 'mode': 'bare Night Shift, bak bryter',
    'unreal_folder': '/Game/CalicheService/Lift/SodaMachine',
    'source': ['Tools/calicheservice/lift/soda_machine/soda_spec.py', 'Tools/calicheservice/lift/soda_machine/paint_soda.py', 'Tools/calicheservice/lift/soda_machine/lift_blender.py'],
    'import': 'Tools/calicheservice/lift/soda_machine/import_soda_machine.py', 'materials': 'Tools/calicheservice/lift/soda_machine/materials.json',
    'exports_dir': '~/scratch-bm/night-20261207/lift/soda_machine/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {'blender': 'x = tre X (front mot +x, ut paa forplassen), y = minus tre Z, z = opp',
             'unreal_local': 'X = tre X, Y = tre Z, Z = tre Y. Ingen rotasjon: FRotator(0,0,0), skala 1.'},
    'placement': {'pivot_three_m': list(S.PIVOT_THREE), 'rotation_ue': [0, 0, 0], 'scale': 1.0,
                  'code': 'SetWorldLocation(S47Three::ToUE(7983.43, 5.135, 2076.5)). Plasser etter pivot, ikke med Prop() (Prop() sentrerer og skalerer etter bounding box).',
                  'old_box_three_m': {'x': [7983.0, 7983.86], 'y': [5.07, 7.03], 'z': [2075.99, 2077.01]},
                  'new_bounds_three_m': {'x': [round(PX + rep['meshes'][S.BODY]['bounds_local_m'][0][0], 3), round(PX + rep['meshes'][S.BODY]['bounds_local_m'][1][0], 3)],
                                         'y': [round(PY + rep['meshes'][S.BODY]['bounds_local_m'][0][2], 3), round(PY + rep['meshes'][S.BODY]['bounds_local_m'][1][2], 3)],
                                         'z': [round(PZ - rep['meshes'][S.BODY]['bounds_local_m'][1][1], 3), round(PZ - rep['meshes'][S.BODY]['bounds_local_m'][0][1], 3)]},
                  'note': 'Samme fotavtrykk og plass som dagens boks (innen 1,5 cm; hengelaasen paa soersiden stikker 1,2 cm ut). Bakken under heller fra 5,047 til 5,135; automaten staar i vater paa bein, og beina synker ned i plata paa oppsiden.'},
    'parts': parts,
    'materials_note': {
        'M_CalicheLift_SodaMachine': 'hele automaten, ett 2K-sett',
        'M_SodaPanel': 'lysskiltet og de seks valgknappenes front. Samme kart; emisjon = BC x EmissiveFactor (materials.json: emission 1,1,1 x 1.6). Props::ApplyLit kan slaa den av ved stroembrudd. NB: stasjonen har et gammelt materiale med samme navn i /Game/Free/Town/gas_station/Materials; dette ligger i /Game/CalicheService/Lift/SodaMachine/Materials.'},
    'textures': {'set': S.TSET, 'resolution': S.TEX, 'px_per_m': rep['px_per_m'], 'atlas_fill': rep['atlas_fill'],
                 'density_note': '512 px/m paa sidene, 768 paa doerfront, lysskilt og valgsoeyle, 358 paa baksiden og toppen',
                 'files': {'base_color': S.TSET + '_BC.png', 'normal_opengl': S.TSET + '_N.png', 'normal_directx': S.TSET + '_N_DX.png', 'roughness': S.TSET + '_R.png', 'metallic': S.TSET + '_M.png'}},
    'marks': {
        'lit_panel': {'centre_three_m': three((0.4125, -0.13, 1.17)), 'size_m': [0.544, 1.084], 'normal_three': [1, 0, 0], 'use': 'rektangellys eller glød foran skiltet'},
        'buttons': [{'label': S.SELECT[i], 'centre_three_m': three((0.426, (b[0] + b[1]) / 2, (b[2] + b[3]) / 2)), 'size_m': [0.17, 0.08]} for i, b in enumerate(S.BUTTONS)],
        'coin_slot': {'centre_three_m': three((0.427, 0.365, 0.92))},
        'coin_return': {'centre_three_m': three((0.424, 0.32, 0.7125))},
        'chute_opening': {'min_three_m': three((0.285, S.HOLE['y1'], S.HOLE['z0'])), 'max_three_m': three((0.41, S.HOLE['y0'], S.HOLE['z1'])), 'use': 'her faller boksen ned; klaffen henger 2,4 cm innenfor fronten'},
        'padlock': {'centre_three_m': three((0.3225, 0.5025, 0.96)), 'use': 'hengelaas paa soersiden (pynt)'},
        'collider': 'UCX-boks 0,83 x 0,98 x 1,96 m i samme FBX; dagens kolliderer kan staa uendret'},
    'strip': [{
        'what': 'dagens brusautomat soda() i gas_station.py:641..656: roed boks, galv topp, hvit plakat, bokstaver, seks kromknapper, myntplate, svart uttak',
        'materials': ['M_PaintRed', 'M_Galv', 'M_SodaPanel', 'M_SodaRedLit', 'M_Chrome', 'M_Black'],
        'box_three_world_m': {'x': [7982.99, 7983.90], 'y': [5.05, 7.05], 'z': [2075.97, 2077.03]},
        'note': 'Boksen ligger 3 cm utenfor den gamle automaten paa alle sider. Veggen bak er M_Stucco og sokkelen M_ConcreteClean (ikke i lista). Kontroller antall flater: bare soda() skal treffes; veggens roede og blaa baand er bredere enn boksen og blir staaende.'}],
    'strip_note': 'Samme radform som counter.json og doors.json (what, box_three_world_m, materials). Stasjonen deles med grunnspillet og Dead Air County: stripen gjelder bare _Lift-varianten som Night Shift bruker. Uten stripen staar den nye automaten inni den gamle.',
}
dst = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/soda_machine.json'))
json.dump(cfg, open(dst, 'w'), indent=2, ensure_ascii=False)
open(dst, 'a').write('\n')
print('wrote', dst)
