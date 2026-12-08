"""Skriver Config/Props/caliche_lift/lockers.json og materials.json fra lockers_spec.py (vanlig python3, ingen Blender).

  python3 make_config.py [UTMAPPE]

Finnes UTMAPPE/check_report.json (fra build_lockers.py check), legges de målte tallene fra FBX-ene ved siden av tallene
fra oppskriften, og avvik stopper skriptet.
"""
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import lockers_spec as S

OUT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else None
CONFIG = HERE.parents[3] / 'Config/Props/caliche_lift/lockers.json'
meshes = S.build_all()
check = None
if OUT and (OUT / 'check_report.json').is_file():
    check = json.loads((OUT / 'check_report.json').read_text())
    assert check['status'] == 'PASS', check['failures']


def r4(v):
    return [round(x, 4) for x in v]


def ue(p):
    """Blender-meter -> Unreal-lokale cm."""
    return [round(p[0] * 100, 2), round(-p[1] * 100, 2), round(p[2] * 100, 2)]


def part(name, role, extra):
    m0, m1 = meshes[name]
    lo, hi = m0.bounds()
    p = {'mesh': name, 'role': role, 'file': name + '.fbx', 'lod1_file': name + '_LOD1.fbx', 'slots': [S.SLOT], 'lod_triangles': [m0.tris(), m1.tris()],
         'bounds_local_m': [r4(lo), r4(hi)], 'bounds_note': 'Blender-meter; UE-lokal er (x, -y, z) * 100', 'ucx_boxes': len(m0.ucx),
         'ucx': [{'name': 'UCX_%s_%02d' % (name, i + 1), 'in_fbx': True,
                  'hull_local_m': [r4([min(q[k] for q in h) for k in range(3)]), r4([max(q[k] for q in h) for k in range(3)])]} for i, h in enumerate(m0.ucx)]}
    p.update(extra)
    if check:
        c = check['meshes'][name]
        p['measured_fbx'] = {'lod_triangles': [c['lod0']['triangles'], c['lod1']['triangles']], 'bounds_local_m': c['lod0']['bounds_m'],
                             'uv_overlap_px_2048': [c['lod0']['uv_overlap_px_2048'], c['lod1']['uv_overlap_px_2048']], 'ucx': c['lod0']['ucx']}
        assert p['measured_fbx']['lod_triangles'] == p['lod_triangles'], (name, p['measured_fbx'])
    return p


W, D, TOP = S.W, S.D, S.TOP
bank_note = 'Pivot nederst midt i fotavtrykket (gulvet). Fronten vender mot Blender -Y = UE +Y. Ryggen er ferdig lakkert.'
parts = [
    part('SM_CalicheLift_Locker3A', 'bank', {'moves': False, 'units': 3, 'fronts': ['A', 'B', 'C'], 'size_m': [3 * W, D, TOP], 'pivot': bank_note}),
    part('SM_CalicheLift_Locker3B', 'bank', {'moves': False, 'units': 3, 'fronts': ['D', 'E', 'F'], 'size_m': [3 * W, D, TOP], 'pivot': bank_note,
                                             'note': 'Samme skrog, andre fronter: veksle A og B i en rekke så klistremerkene ikke gjentas side om side.'}),
    part('SM_CalicheLift_Locker1', 'single', {'moves': False, 'units': 1, 'fronts': ['E'], 'size_m': [W, D, TOP], 'pivot': bank_note,
                                              'note': 'Ett fast skap for å fylle en rekke som ikke går opp i tre.'}),
    part('SM_CalicheLift_LockerHeroBody', 'hero_body', {
        'moves': False, 'units': 1, 'fronts': ['D'], 'size_m': [W, D, TOP], 'pivot': bank_note,
        'note': 'Åpent skrog med innside, hylle, stang og to kroker. Døra er eget mesh. Kollisjonen er fem bokser (bunn, to sider, rygg, tak) med 2 cm vegg, så innsiden er hul.',
        'interior_clear_m': {'width': round(2 * S.IX, 4), 'depth_frame_to_back': round(S.IY1 - S.IY0, 4), 'depth_closed_door_to_back': round(S.IY1 - (S.YD + S.DOOR_T), 4),
                             'floor_z': S.IZ0, 'under_shelf_z': S.SHELF_Z0, 'height_floor_to_shelf': round(S.SHELF_Z0 - S.IZ0, 4), 'ceiling_z': round(S.IZ1, 4)},
        'opening_m': {'width': round(2 * S.OX, 4), 'z0': S.OZ0, 'z1': round(S.OZ1, 4)},
        'shelf_m': {'z_top': S.SHELF_Z1, 'y_front': S.SHELF_Y0}, 'coat_rod_m': {'y': S.ROD_Y, 'z': S.ROD_Z, 'radius': S.ROD_R},
        'hooks_m': {'y': S.HOOK_Y, 'z': S.HOOK_Z, 'note': 'én på hver sidevegg, 4,8 cm ut'}}),
    part('SM_CalicheLift_LockerHeroDoor', 'hero_door', {
        'moves': True, 'pivot': 'Hengsellinja (stiften), på gulvnivå. Døra ligger langs +X fra pivoten når den er lukket (hengsel mot lås), fronten mot UE +Y.',
        'attach_to_body_local_m': r4((S.HINGE_X, S.HINGE_Y, 0.0)), 'attach_to_body_local_ue_cm': ue((S.HINGE_X, S.HINGE_Y, 0.0)),
        'closed_yaw_ue': 0.0, 'open_yaw_ue': 105.0, 'open_note': 'Positiv Unreal-gir (yaw) åpner døra utover. 0 er lukket. 105 er fullt åpen; ved 90 står døra rett ut og holder seg innenfor sitt eget skaps bredde.',
        'leaf_box_m': {'width': round(S.DX1 - S.DX0, 4), 'height': round(S.DZ1 - S.DZ0, 4), 'thickness': S.DOOR_T, 'above_floor': round(S.DZ0, 4)},
        'louvres': {'through': True, 'slit_clear_height_m': round(S.LOUVRE_H - S.LOUVRE_HOOD, 4), 'width_m': 2 * S.LOUVRE_HALF,
                    'upper_tops_z_m': r4(S.LOUVRES_UP), 'lower_tops_z_m': r4(S.LOUVRES_LOW), 'note': 'Hullene går tvers gjennom bare i LOD0. Hver spalte har 6 mm fri, vannrett sikt under hetta.'}}),
    part('SM_CalicheLift_LockerPadlock', 'padlock', {
        'moves': True, 'pivot': 'Innsiden av bøylens topp (der låsen henger på haspen). Låsen henger ned langs -Z, flatsiden mot UE +Y.',
        'attach_unit_local_m': r4(S.PADLOCK_AT), 'attach_unit_local_ue_cm': ue(S.PADLOCK_AT),
        'note': 'Egen instans per skap som skal være låst. Heroskapet skal ikke ha lås (skjulestedet). Litt gir (±10 grader) per instans ser naturlig ut.'}),
    part('SM_CalicheLift_LockerSlopeTop3', 'slope_top', {'moves': False, 'pivot': 'Nederst midt i fotavtrykket; settes på toppen av et treskap (z = %.2f m over skapets pivot).' % TOP,
                                                        'place_z_m': TOP, 'rise_m': S.SLOPE_RISE, 'optional': True}),
    part('SM_CalicheLift_LockerSlopeTop1', 'slope_top', {'moves': False, 'pivot': 'Som SlopeTop3, for ett skap.', 'place_z_m': TOP, 'rise_m': S.SLOPE_RISE, 'optional': True}),
    part('SM_CalicheLift_LockerBench', 'bench', {'moves': False, 'pivot': 'Nederst midt i fotavtrykket (gulvet). Lengden går langs X.',
                                                 'size_m': [S.BENCH_L, S.BENCH_D, S.BENCH_H], 'pedestals_x_m': [-S.PED_X, S.PED_X], 'seat_height_m': S.BENCH_H}),
]


def unit_centres(n):
    return [round((i - (n - 1) / 2) * W, 4) for i in range(n)]


config = {
    '_comment': 'Bølge 5 (8. des 2026): garderobeskap og benk til personalrommet og verkstedet. Laget av make_config.py fra lockers_spec.py. Ikke koblet inn: integrasjonsagenten leser denne.',
    'name': 'lockers',
    'cvar': 's47.look.GasModels.Lockers',
    'related_cvars': {'s47.caliche.StaffRoom': 'planløsning og kollisjon for skaprekka (PLAN.md)', 's47.caliche.LockerHide': 'skjul i heroskapet'},
    'unreal_folder': '/Game/CalicheService/Lift/Lockers',
    'source': 'Tools/calicheservice/lift/lockers/lockers_spec.py (geometri og UV), paint_lockers.py (kart), build_lockers.py (Blender: FBX, bilder, kontroll)',
    'import': 'Tools/calicheservice/lift/lockers/import_lockers.py',
    'exports_dir': '~/scratch-bm/night-20261207/lift/lockers/out',
    'units': 'FBX i meter (FBX_SCALE_UNITS). Blender (x,y,z) m -> UE (x,-y,z) cm med import_recipe.import_mesh.',
    'axes': {'blender_local': 'x = bredde (hengsel på -x, grep og lås på +x), fronten på -y, z opp fra gulvet',
             'unreal_local': 'X = bredde, fronten vender mot +Y, Z opp. Pivot på gulvet midt i fotavtrykket (unntak: dør og hengelås).'},
    'unit_m': {'width': W, 'depth': D, 'base_height': S.BASE, 'body_height': S.H, 'total_height': TOP, 'kick_recess': S.KICK_IN,
               'note': 'Sokkelen er trukket inn 15 mm foran og bak; endene går rett ned. Hengslene stikker 8 mm foran fronten.'},
    'parts': parts,
    'materials': {
        'file': 'Tools/calicheservice/lift/lockers/materials.json',
        'slot': S.SLOT,
        'variants': {'M_CalicheLift_LockersBlue': 'verkstedblå: fettete ved grepet, flere bulker og riper (verkstedets skapbank)',
                     'M_CalicheLift_LockersGreen': 'grågrønn: renere, mer støv, flere klistremerker (personalrommet). Settes av koden med SetMaterial(0, ...).'},
        'note': 'Begge settene deler UV. Benken, hengelåsen og skråtoppene ligger i samme ark; treet og de svarte føttene på benken er like i begge.',
        'texture_size': S.SIZE, 'atlas_scale': S.ATLAS.scale,
        'px_per_m': {n: round(S.ATLAS.isl[n].px[2] / S.ATLAS.isl[n].w) for n in ('front_A', 'side_l', 'back', 'top', 'kick_f', 'in_l', 'door_in', 'slat0_top')}},
    'code_text': {
        'note': 'Nummerskilt og navnelomme er malt blanke på hver dør; tall og navn settes med TextRender. Posisjoner er skaplokale (ett skaps midtlinje er x = 0).',
        'number_plate': {'centre_unit_local_m': r4((S.NUM_PLATE[0], S.YD, S.NUM_PLATE[1])), 'centre_unit_local_ue_cm': ue((S.NUM_PLATE[0], S.YD - 0.001, S.NUM_PLATE[1])),
                         'size_m': [S.NUM_PLATE[2], S.NUM_PLATE[3]], 'text_height_cm': 1.6, 'colour': 'svart, preget'},
        'name_strip': {'centre_unit_local_m': r4((S.NAME_STRIP[0], S.YD, S.NAME_STRIP[1])), 'centre_unit_local_ue_cm': ue((S.NAME_STRIP[0], S.YD - 0.001, S.NAME_STRIP[1])),
                       'card_size_m': [round(S.NAME_STRIP[2] - 0.008, 4), round(S.NAME_STRIP[3] - 0.007, 4)], 'text_height_cm': 1.3, 'colour': 'blå kulepenn eller svart tusj, håndskrift'},
        'unit_centres_x_m': {'bank3': unit_centres(3), 'single': [0.0]},
        'facing': 'Teksten vender mot UE +Y (ut fra fronten). På heroskapet må teksten festes til døra: trekk fra dørens feste (attach_to_body_local_m).'},
    'hide': {
        'cvar': 's47.caliche.LockerHide',
        'camera_body_local_m': r4(S.HIDE_CAMERA), 'camera_body_local_ue_cm': ue(S.HIDE_CAMERA), 'look_dir_ue': [0, 1, 0],
        'note': 'Kameraet står 15 cm bak fronten, 1,50 m over gulvet, og ser ut gjennom de seks øvre spaltene (overkant 1,43 til 1,58 m). Hylla er over hodet (underkant 1,63 m), '
                'stanga 13,5 cm bak kameraet. Nærklipp må være 1 cm eller mindre: det er 14 cm til døras innside. Innvendig fri bredde er 0,357 m: spillerkapselen får ikke plass, '
                'så skjulet må være skriptet (kamera flyttes inn, kapselen står igjen foran eller kollisjonen slås av), slik FS47MidnightHide gjør i luftinntaket.',
        'enter_point_body_local_m': r4((0.0, S.YF - 0.45, 0.0)), 'door_must_open_deg': 75},
    'placement': {
        'staff_room_row': {
            'from': 'play-20261208/ROM.md: X 7969.30..7969.75 (0,45 m dyp), Z 2082.0..2085.6 (3,60 m)',
            'fits': 'Ti skap à 0,36 m = 3,60 m nøyaktig: Locker3A, Locker3B, Locker3A og heroskapet ytterst (anbefalt i sørenden, ved åpningen mot trappa).',
            'offsets_along_row_m': {'SM_CalicheLift_Locker3A#1': -1.26, 'SM_CalicheLift_Locker3B': -0.18, 'SM_CalicheLift_Locker3A#2': 0.90, 'SM_CalicheLift_LockerHeroBody': 1.62},
            'material': 'M_CalicheLift_LockersGreen', 'facing': 'Fronten (UE +Y) mot personalrommet (vest). Ryggen mot delelageret er ferdig lakkert med skjøter og bolter; hullplate og plakater kan henges utenpå.',
            'deviation': 'ROM.md regnet åtte skap à 0,45 m og et dobbelt skjuleskap på 0,9 m. Oppdraget satte bredden til 0,30 til 0,38 m, så rekka er ti skap à 0,36 m og skjulet er ett enkelt skap.'},
        'workshop_bank': {
            'from': 'SetPartsCabinets() S47MidnightStation.cpp :2406..2449: (7978.10, 2087.40), 3,26 x 0,76 x 1,94 m',
            'fits': 'Ni skap = 3,24 m: Locker3A, Locker3B, Locker3A, med skråtopp (SlopeTop3) hvis ønsket. Dybden er 0,45 m mot 0,76 m i dag: sett ryggen mot veggen.',
            'material': 'M_CalicheLift_LockersBlue', 'keep': 'Førstehjelpsskrinet og bjelletavla skal stå på samme punkt (ROM.md); de henger nå 0,31 m foran den nye fronten hvis de ikke flyttes inn.'},
        'bench': 'Én benk foran hver rekke, 0,6 til 0,8 m fra fronten, lengden langs rekka.'},
    'collision': 'UCX i FBX-ene (se parts[].ucx). Gangrektangler i koden: rekka er n x 0,36 m bred og 0,45 m dyp. Benken: 1,20 x 0,30 m, 0,44 m høy.',
    'strip': {'boxes': [], 'note': 'Ingenting skal fjernes fra stasjonsnettet. Skapene erstatter kodekuber i Night Shift: SetPartsCabinets() (én kube og seks blå plater) og plassholderne i personalrommet. '
                                   'Disse skjules bak bryteren, ikke slettes, så SARO og Dead Air beholder stasjonen som den er.'},
    'lod': {'lod1_note': 'LOD1 er flat front med malt fuge og spalter, uten hull, hengsler og småbeslag (5 til 10 prosent av LOD0, lavere enn 35 prosent fordi rekkene er billige fra før). '
                         'Sett LOD1 først når skapet er under cirka 12 prosent av skjermhøyden: spaltene mister dybden.'},
}
if check:
    config['check_report'] = {'status': check['status'], 'file': 'check_report.json'}
CONFIG.write_text(json.dumps(config, indent=1, ensure_ascii=False) + '\n')


def row(name, variant, note):
    t = 'T_CalicheLift_Lockers%s_%%s.png' % variant
    return {'name': name, 'base_color_linear': [1, 1, 1, 1], 'metallic': 0.0, 'roughness': 0.5, 'specular': 0.5, 'normal_strength': 1.0, 'two_sided': False,
            'textures': {'base_color': t % 'BC', 'normal': t % 'N_DX', 'roughness': t % 'R', 'metallic': t % 'M'}, 'note': note}


rows = [row('M_CalicheLift_LockersBlue', 'Blue', 'Verkstedblå. Sporet i alle mesh. N_DX fordi import_recipe.material() ikke snur grønn kanal; T_..._N.png er samme kart i OpenGL.'),
        row('M_CalicheLift_LockersGreen', 'Green', 'Grågrønn for personalrommet. Samme UV; settes av koden på instansene.')]
(HERE / 'materials.json').write_text(json.dumps(rows, indent=1, ensure_ascii=False) + '\n')
print('skrev', CONFIG, 'og materials.json;', sum(p['lod_triangles'][0] for p in parts), 'trekanter LOD0 i alt')
