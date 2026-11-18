"""Forhåndsvisning av lensmannskontoret fra Sheriff.blend. Kjør gjennom q.py:

python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b ~/Assets/townremodel-20261118/sheriff/Sheriff.blend -t 4 \
    --python preview.py -- clay|final <utmappe> [bare disse visningene, kommadelt]

clay = Workbench i grå leire (form og mål), final = Eevee med materialer og lys fra plan.LIGHTS. Kameraer står i rammen B
(x øst mot gata, y nord, z opp), øyehøyde 1,65 m. Planvisningen er ortografisk med klipp under himlingen (taket «av»), gata nederst.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import plan as P  # noqa: E402
import shell as S  # noqa: E402

args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
MODE = args[0] if args else 'clay'
OUT = Path(args[1]) if len(args) > 1 else Path.home() / 'scratch-bm/town-remodel-20261118/sheriff/preview-r2'
ONLY = set(args[2].split(',')) if len(args) > 2 else None
OUT.mkdir(parents=True, exist_ok=True)
E = 1.65
VIEWS = [  # navn, øye, mål, brennvidde, lys ('day'|'in'|'night')
    ('01_ext_street', (17.0, -1.5, E), (0.0, -.4, 2.1), 24, 'day'),
    ('02_ext_northeast', (11.0, 15.0, E), (-4.0, 2.5, 2.0), 24, 'day'),
    ('03_ext_southwest', (-27.0, -18.0, 3.2), (-8.0, -1.0, 1.9), 26, 'day'),
    ('04_ext_back_yard', (-28.0, 1.5, E), (-16.0, -.6, 2.0), 24, 'day'),
    ('05_plan', None, None, 0, 'in'),
    ('06_reception_from_E1', (-.75, 4.4, E), (-6.0, 4.3, 1.0), 14, 'in'),
    ('07_reception_staff_side', (-7.4, 3.0, E), (-2.6, 5.4, 1.0), 15, 'in'),
    ('08_corridor_from_street_end', (-.9, -.3, E), (-15.0, -.6, 1.2), 15, 'in'),
    ('09_corridor_from_E2', (-15.2, -.6, E), (-1.0, -.4, 1.2), 15, 'in'),
    ('10_dispatch_from_D3', (-4.3, -3.0, E), (-2.4, -8.0, .9), 14, 'in'),
    ('11_dispatch_from_window', (-.8, -3.3, E), (-6.6, -7.4, 1.0), 14, 'in'),
    ('12_dispatch_console', (-2.75, -6.15, 1.45), (-2.5, -8.2, .98), 20, 'in'),
    ('13_office_from_D4', (-12.0, -3.05, E), (-12.0, -7.6, .9), 14, 'in'),
    ('14_office_from_D6', (-8.4, -5.6, E), (-14.0, -4.4, 1.1), 14, 'in'),
    ('15_office_behind_screen', (-15.2, -6.2, E), (-14.4, -2.8, 1.2), 14, 'in'),
    ('16_records_from_D2', (-12.0, 1.8, E), (-12.0, 7.0, 1.2), 14, 'in'),
    ('17_records_from_D5', (-8.35, 4.4, E), (-14.5, 4.2, 1.1), 14, 'in'),
    ('18_records_west_aisle', (-14.6, 1.9, E), (-14.6, 6.8, 1.1), 15, 'in'),
    ('19_wc', (-14.22, -8.0, E), (-15.6, -7.1, 1.05), 14, 'in'),
    ('20_night_street', (13.0, 8.5, E), (0.0, 1.0, 2.3), 24, 'night'),
    ('21_night_corridor', (-1.4, -.5, E), (-14.0, -.6, 1.2), 15, 'night'),
    ('22_night_dispatch', (-5.6, -3.6, E), (-2.6, -8.0, 1.0), 15, 'night'),
    ('23_ext_entrance_detail', (4.6, 1.6, E), (0.0, 4.5, 1.55), 28, 'day'),
    ('24_ext_window_detail', (3.6, -9.0, E), (0.0, -5.6, 1.5), 30, 'day'),
    ('25_ext_roof', (-1.0, 8.5, 10.0), (-8.0, -1.5, 3.4), 22, 'day'),
    ('26_ext_north_side', (-9.0, 17.5, E), (-10.5, 7.4, 1.9), 24, 'day'),
    ('27_records_reading_shelf', (-10.3, 5.75, E), (-10.3, 7.0, 1.0), 18, 'in'),
    ('30_cu_console', (-2.95, -6.80, 1.42), (-2.93, -8.05, 1.02), 22, 'in'),
    ('31_cu_mic_phone', (-1.80, -6.95, 1.32), (-1.95, -8.0, .86), 22, 'in'),
    ('32_cu_teletype', (-1.95, -7.05, 1.45), (-.62, -7.85, .88), 22, 'in'),
    ('33_cu_reyes_drawer', (-11.95, 4.15, 1.45), (-12.9, 4.89, .72), 22, 'in'),
    ('34_cu_counter', (-1.35, 4.75, 1.5), (-3.0, 5.25, 1.25), 20, 'in'),
    ('35_cu_window_grille', (1.5, -7.6, 1.5), (0.0, -5.9, 1.5), 26, 'day'),
    ('36_cu_sign_star', (6.5, -4.6, E), (0.0, -2.9, 3.08), 30, 'day'),
    ('37_cu_E3_latch', (-11.25, 8.55, 1.4), (-11.55, 7.4, 1.08), 28, 'day'),
    ('38_cu_gun_cabinet', (-14.2, -3.15, 1.5), (-15.4, -3.2, 1.2), 20, 'in'),
    ('39_cu_hold_bench', (-9.6, -.25, 1.5), (-9.7, 1.25, .65), 20, 'in'),
    ('40_cu_office_desk', (-12.0, -6.95, 1.38), (-12.25, -5.85, .82), 20, 'in'),
    ('41_cu_evidence_shelf', (-14.55, 5.0, 1.5), (-15.5, 5.2, 1.15), 20, 'in'),
    ('42_ext_yard_drum', (-20.5, -6.5, E), (-16.5, -2.6, 1.0), 26, 'day'),
    ('43_cu_break_corner', (-2.0, -.3, 1.5), (-1.7, 1.2, 1.0), 20, 'in'),
    ('44_cu_entrance_door', (1.25, 4.4, 1.5), (0.0, 4.4, 1.45), 22, 'day'),
    ('45_cu_cooler_roof', (-3.6, 1.6, 5.2), (-5.4, -.4, 3.9), 26, 'day'),
    ('46_night_records_lamp', (-12.0, 2.0, E), (-10.6, 6.8, 1.1), 16, 'night'),
    ('28_reception_board', (-1.6, 4.6, E), (-1.6, 7.1, 1.55), 22, 'in'),
]

sc = bpy.context.scene
for o in bpy.data.objects:
    if o.name.startswith('UCX_') or '_LOD' in o.name:
        o.hide_render = True
engines = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items]
sc.render.resolution_x, sc.render.resolution_y = 1280, 720
sc.render.image_settings.file_format = 'PNG'
cam_data = bpy.data.cameras.new('Eye')
cam = bpy.data.objects.new('Eye', cam_data)
sc.collection.objects.link(cam)
sc.camera = cam
cam_data.clip_start, cam_data.clip_end = .05, 400

gm = bpy.data.meshes.new('PreviewGround')
gm.from_pydata([(-90, -90, P.GROUND), (70, -90, P.GROUND), (70, 90, P.GROUND), (-90, 90, P.GROUND)], [], [(0, 1, 2, 3)])
ground = bpy.data.objects.new('PreviewGround', gm)
sc.collection.objects.link(ground)
gmat = bpy.data.materials.new('PreviewDirt')
gmat.use_nodes = True
gmat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.33, .25, .17, 1)
gmat.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 1
gmat.diffuse_color = (.33, .25, .17, 1)
gm.materials.append(gmat)
world = bpy.data.worlds.new('PreviewSky')
sc.world = world
world.use_nodes = True
bg = world.node_tree.nodes['Background']
lamps = {}


def lamp(kind, name, at, energy, color, size=.15, rot=None, spot=None):
    ld = bpy.data.lights.new(name, kind)
    ld.energy, ld.color = energy, color
    if kind == 'SUN':
        ld.angle = math.radians(2)
    elif kind == 'AREA':
        ld.size, ld.size_y, ld.shape = .5, 1.1, 'RECTANGLE'
    else:
        ld.shadow_soft_size = size
    if spot:
        ld.spot_size, ld.spot_blend = math.radians(spot), .5
    ob = bpy.data.objects.new(name, ld)
    ob.location = at
    if rot:
        ob.rotation_euler = rot
    sc.collection.objects.link(ob)
    return ob


if MODE == 'final':
    sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in engines else 'BLENDER_EEVEE_NEXT'
    try:
        sc.eevee.taa_render_samples = 32
        sc.eevee.use_shadows = True
        sc.eevee.use_raytracing = False
    except AttributeError:
        pass
    vt = [i.identifier for i in sc.view_settings.bl_rna.properties['view_transform'].enum_items]
    sc.view_settings.view_transform = 'AgX' if 'AgX' in vt else 'Filmic'
    try:
        sc.view_settings.look = 'AgX - Medium High Contrast'
    except TypeError:
        pass
    # sola står i sørøst (formiddag): gatefasaden mot øst er belyst
    sun = lamp('SUN', 'Sun', (0, 0, 30), 3.0, (1.0, .9, .78), rot=(math.radians(50), 0, math.radians(125)))
    for l in P.LIGHTS:
        x, y, z = S.light_at(l)
        w = l['lumen'] / 14.0
        k = l['kind']
        if k == 'troffer':
            ob = lamp('AREA', l['id'], (x, y, z - .04), w * .30, l['color'])
        elif k == 'uplight':
            ob = lamp('SPOT', l['id'], (x + .1, y, z + .05), w * 3.0, l['color'], .05, rot=(0, math.radians(180 - 33), 0), spot=70)
            ob.data.use_shadow = False
        elif k == 'gooseneck':
            ob = lamp('SPOT', l['id'], (x - .04, y, z - .16), w * 3.0, l['color'], .05, rot=(0, math.radians(32), 0), spot=125)
            ob.data.use_shadow = False
        else:
            off = {'lamp_e1': (0, 0, -.14), 'lamp_e2': (-.2, 0, 0), 'lamp_e3': (0, .2, 0)}.get(l['id'], (0, 0, -.14 if k == 'globe' else -.08 if k == 'desk' else 0))
            ob = lamp('POINT', l['id'], (x + off[0], y + off[1], z + off[2]), w * (.9 if k != 'desk' else 2.2), l['color'], .06)
            ob.data.use_shadow = k not in ('desk', 'globe')
        lamps[l['id']] = (ob, l)
else:
    sc.render.engine = 'BLENDER_WORKBENCH'
    sh = sc.display.shading
    sh.light, sh.color_type, sh.single_color = 'STUDIO', 'SINGLE', (.62, .62, .6)
    sh.show_cavity, sh.cavity_type, sh.show_shadows, sh.show_object_outline = True, 'BOTH', False, True
    sc.display.render_aa = '8'
    for o in bpy.data.objects:
        if 'Glass' in o.name:
            o.hide_render = True


def light_setup(kind):
    if MODE != 'final':
        return
    night = kind == 'night'
    sun.data.energy = {'day': 2.6, 'in': 0.0, 'night': .05}[kind]      # inne: ingen sol (Eevee slipper sollys gjennom tak når skyggebufferen er full)
    sc.view_settings.exposure = {'day': -.7, 'in': -.4, 'night': .6}[kind]
    sun.data.color = (.55, .65, 1.0) if night else (1.0, .9, .78)
    bg.inputs['Color'].default_value = (.012, .016, .035, 1) if night else (.45, .58, .8, 1)
    bg.inputs['Strength'].default_value = .35 if night else (1.0 if kind == 'in' else .7)
    for ob, l in lamps.values():
        on = True
        if night:
            on = l['id'] in P.NIGHT_ON
        if kind in ('day', 'in') and l['kind'] in ('gooseneck', 'bulkhead', 'canopy'):
            on = False
        ob.hide_render = not on
    for name, mat in bpy.data.materials.items():   # glødeflatene følger nattilstanden
        key = name[len('M_TR_Sheriff_'):]
        nt = mat.node_tree
        b = nt.nodes.get('Principled BSDF') if nt else None
        if b is None or not key.startswith(('Glow', 'DeskLamp', 'DoorLamp', 'SignLamp')):
            continue
        lit = (key in ('GlowCorridorBad', 'DeskLampNight', 'DeskLampRecords', 'DoorLampGlow', 'SignLampGlow')) if night else key not in ('DoorLampGlow', 'SignLampGlow')
        b.inputs['Emission Strength'].default_value = 4.0 if lit else 0.0


def look(at, target, lens):
    cam_data.type = 'PERSP'
    cam.location = Vector(at)
    cam.rotation_euler = (Vector(target) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    cam_data.lens = lens
    cam_data.clip_start = .05


for name, at, target, lens, kind in VIEWS:
    if ONLY and name not in ONLY and name[:2] not in ONLY:
        continue
    light_setup(kind)
    if at is None:   # plan: ortografisk rett ned, klippet like under himlingen; gata (øst) nederst, nord til høyre
        cam_data.type = 'ORTHO'
        cam_data.ortho_scale = 24.0
        cam.location = (-7.7, -.6, P.HUNG - .06)
        cam.rotation_euler = (0, 0, math.radians(90))
        cam_data.clip_start = .001
        sc.render.resolution_y = 1000
    else:
        look(at, target, lens)
        sc.render.resolution_y = 720
    sc.render.filepath = str(OUT / f'{name}_{MODE}.png')
    bpy.ops.render.render(write_still=True)
    print('SHOT', sc.render.filepath, flush=True)
