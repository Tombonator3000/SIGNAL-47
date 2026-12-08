"""Skriver Config/Props/caliche_lift/ice_box.json fra ice_spec.py og build_report.json (maalte tall).
  python3 make_config.py UTMAPPE      (trenger numpy: bruk venv)"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ice_spec as S

OUT = os.path.abspath(sys.argv[1])
rep = json.load(open(os.path.join(OUT, 'build_report.json')))
PX, PY, PZ = S.PIVOT_THREE


def three(p):
    return [round(PX + p[0], 4), round(PY + p[2], 4), round(PZ - p[1], 4)]


AX_UE = [round(float(S.ES[0]), 4), 0.0, round(float(S.ES[2]), 4)]
parts = []
for M in S.MESHES:
    r = rep['meshes'][M['mesh']]
    parts.append(dict(mesh=M['mesh'], file=M['mesh'] + '.fbx', lod1_file=M['mesh'] + '_LOD1.fbx', slots=M['slots'], material_slots=M['slots'],
                      pivot_object_m=[round(float(v), 4) for v in M['origin']], pivot_three_m=three(M['origin']), bounds_local_m=r['bounds_local_m'],
                      lod_triangles=r['tris'], ucx_boxes=len(M.get('ucx', [])), ucx_object_m=[[list(a), list(b)] for a, b in M.get('ucx', [])], moves=M['moves']))
P = {p['mesh']: p for p in parts}
P[S.CAB]['pivot'] = 'midt i fotavtrykket, paa hoeyeste bakkepunkt under boksen; sokkel og bein gaar 0,12 m under pivot fordi plata heller'
for name, sign, side in ((S.DOORL, 1, 'betrakterens venstre, mot nord (stoerre tre Z)'), (S.DOORR, -1, 'betrakterens hoeyre, mot soer (inngangsdoera)')):
    P[name]['pivot'] = 'nederst paa hengselaksen i ytterkanten (%s)' % side
    P[name]['hinge_axis_ue_local'] = AX_UE
    P[name]['open_sign'] = sign
    P[name]['pose'] = ('Lukket: samme rotasjon som skapet, plassert paa pivot_three_m. Aapen: SetWorldLocationAndRotation(ToUE(pivot_three_m), FQuat(FVector(%s, 0, %s), FMath::DegreesToRadians(%d * Angle))), '
                       'Angle 0..105. Fortegnet er regnet fra Blender (speilet y), ikke proevd i motoren: doerene skal svinge UT og FRA hverandre.' % (AX_UE[0], AX_UE[2], sign))
P[S.BAGS]['pivot'] = 'samme som skapet (plasseres paa samme transform). Ti poser stablet i fryserommet.'
P[S.BAGS]['note'] = 'Alle posene deler ett trykk (UV-ene ligger med vilje oppaa hverandre). Skjul eller bytt meshet naar boksen er tom.'
P[S.BAG]['pivot'] = 'midt under posen (loes rekvisitt, 0,24 x 0,40 x 0,09 m). Kan baeres, legges paa disken eller i en kjoelebag.'
b = rep['meshes'][S.CAB]['bounds_local_m']
cfg = {
    '_comment': 'Boelge 5 (8. des 2026): isboks for poseis paa frontveggen. Laget av ice_spec.py + paint_ice.py + lift_blender.py. NYTT objekt (finnes ikke i stasjonen i dag). Ikke importert og ikke koblet inn.',
    'name': S.NAME, 'cvar': 's47.look.GasModels.IceBox', 'master_cvar': 's47.look.GasModels', 'mode': 'bare Night Shift, bak bryter. Verdien 0 = ingen isboks (som i dag).',
    'unreal_folder': '/Game/CalicheService/Lift/IceBox',
    'source': ['Tools/calicheservice/lift/ice_box/ice_spec.py', 'Tools/calicheservice/lift/ice_box/paint_ice.py', 'Tools/calicheservice/lift/ice_box/lift_blender.py'],
    'import': 'Tools/calicheservice/lift/ice_box/import_ice_box.py', 'materials': 'Tools/calicheservice/lift/ice_box/materials.json',
    'exports_dir': '~/scratch-bm/night-20261207/lift/ice_box/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {'blender': 'x = tre X (front mot +x, ut paa forplassen), y = minus tre Z, z = opp',
             'unreal_local': 'X = tre X, Y = tre Z, Z = tre Y. Ingen rotasjon: FRotator(0,0,0), skala 1.'},
    'placement': {
        'pivot_three_m': list(S.PIVOT_THREE), 'rotation_ue': [0, 0, 0], 'scale': 1.0,
        'code': 'SetWorldLocation(S47Three::ToUE(7983.41, 4.78, 2069.0)) for skapet og posene; doerene paa sine pivot_three_m. Plasser etter pivot, ikke med Prop().',
        'bounds_three_m': {'x': [round(PX + b[0][0], 3), round(PX + b[1][0], 3)], 'y': [round(PY + b[0][2], 3), round(PY + b[1][2], 3)], 'z': [round(PZ - b[1][1], 3), round(PZ - b[0][1], 3)]},
        'why_here': 'Frontveggen (tre X 7983.0) mellom trappa til inngangsdoera (Z 2066.3..2068.1) og ringeknappen ved nattluka (Z 2070.25). Boksen dekker Z 2068.315..2069.685 (avloepsroeret til 2069.72) og staar 2 cm fra veggen, 0,80 m ut. Lysroeret under markisen (Z 2068.9) henger rett over.',
        'clear_of': ['trappa og rekkverket (21 cm klaring mot trappas side, Z 2068.1)', 'skiltet NIGHT WINDOW og ringeknappen (Z 2070.02..2070.48; 30 cm klaring, knappen naas fra siden)',
                     'nattluka og skuffen (Z 2070.6..2075.4)', 'kundenes rute DoorOutside (7984.8, 2067.2): 1,0 m oest for boksens front',
                     'skadedyrbanen (7985.12, 2068.65) og betrakterplassen (7985.4, 2070.4): 1,3 m og 1,6 m fra fronten', 'S47MidnightLink-rutene langs X 7986.97'],
        'check': 'Ikke maalt i spillet. Doerene trenger 0,65 m fri plass foran naar de svinger ut (til tre X 7984.45). Se at inngangsdoeras blad og den lokale som staar ved doera ikke kolliderer med boksen.',
        'alternative': 'Passer den ikke: speilvend plassen til soer for trappa, pivot (7983.41, ~4.62, 2064.4) ved siden av avisboksen (Z 2065.6). Da maa bakkehoeyden leses paa nytt (ground() i gs_ground.py).'},
    'parts': parts,
    'textures': {'set': S.TSET, 'resolution': S.TEX, 'px_per_m': rep['px_per_m'], 'atlas_fill': rep['atlas_fill'],
                 'density_note': 'ca. 504 px/m paa front, sider og poser, 605 paa doerer og skiltkasse, 302 inne i fryserommet og paa toppen, 252 paa baksiden',
                 'files': {'base_color': S.TSET + '_BC.png', 'normal_opengl': S.TSET + '_N.png', 'normal_directx': S.TSET + '_N_DX.png', 'roughness': S.TSET + '_R.png', 'metallic': S.TSET + '_M.png'}},
    'marks': {
        'handle_left': {'centre_three_m': three(S.sl((0.094, -0.085, 0.43))), 'use': 'grep paa venstre doer'},
        'handle_right': {'centre_three_m': three(S.sl((0.094, 0.085, 0.43))), 'use': 'grep paa hoeyre doer'},
        'cavity': {'min_three_m': three((-0.33, 0.63, S.FLOOR)), 'max_three_m': three((0.33, -0.63, 1.54)), 'use': 'fryserommet (gulv 0,62 over pivot). Plass til gjemte ting, en haand, noe som ikke skal ligge der.'},
        'bag_pile_top': {'centre_three_m': three((0.10, 0.0, S.FLOOR + 0.26))},
        'thermometer': {'centre_three_m': three((0.402, 0.585, 0.745))},
        'header_sign': {'centre_three_m': three((0.06, 0.0, 1.71)), 'size_m': [1.37, 0.22], 'use': 'malt blikkskilt, ikke lyst. Skal det lyse: eget spor maa lages (ikke gjort).'},
        'collider': 'tre UCX-bokser i skapets FBX (sokkel og nedre del, oevre bakdel, et trinn for skraaflaten). Doerene har ingen kollisjon.'},
    'strip': [],
    'strip_note': 'Ingenting fjernes fra Station: isboksen er ny. Med cvar 0 finnes den ikke. Stasjonen ellers er uroert i alle modi.',
}
dst = os.path.normpath(os.path.join(HERE, '../../../../Config/Props/caliche_lift/ice_box.json'))
json.dump(cfg, open(dst, 'w'), indent=2, ensure_ascii=False)
open(dst, 'a').write('\n')
print('wrote', dst)
