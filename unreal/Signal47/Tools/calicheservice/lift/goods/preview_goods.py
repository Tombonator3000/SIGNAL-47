"""Forhåndsvisninger av varene (Cycles på CPU, 960x540, tidsgrense per bilde).

  q.py blender -b --factory-startup -P build_goods.py -P preview_goods.py -- UTMAPPE [bilde ...]
  q.py blender -b --factory-startup UTMAPPE/goods.blend -P preview_goods.py -- UTMAPPE [bilde ...]
Bilder: front, trekvart, naer (alle enhetene på en disk i øyehøyde), gondol (én gondolseksjon fylt fra facing-rutenettet, halvtom),
kjoler (én kjølerdør fylt fra rutenettet, halvtom), kartong. Gondol og kjøler lastes fra bølge 1 sine FBX-filer bare til bildet.
Skriver til lift/goods/preview/. Baksider vises i magenta.
"""
import bpy, json, math, os, random, sys
from mathutils import Vector
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import goods_spec as G

args = sys.argv[sys.argv.index('--') + 1:]
OUT = args[0]
want = [a for a in args[1:] if not a.startswith('--')] or ['front', 'trekvart', 'naer', 'gondol', 'kjoler', 'kartong']
if 'gondol_naer' in want and 'gondol' not in want: want.append('gondol')
if 'kjoler_naer' in want and 'kjoler' not in want: want.append('kjoler')
DEST = os.path.join(HERE, 'preview')
os.makedirs(DEST, exist_ok=True)
LIFT = os.path.dirname(os.path.dirname(os.path.abspath(OUT)))
CFGDIR = os.path.join(HERE, '..', '..', '..', '..', 'Config', 'Props', 'caliche_lift')
goods = json.load(open(os.path.join(CFGDIR, 'goods.json')))
gondola = json.load(open(os.path.join(CFGDIR, 'gondola.json')))
cooler = json.load(open(os.path.join(CFGDIR, 'cooler_wall.json')))
UNIT = {u['name']: u for u in goods['units']}
rng = random.Random(G.SEED)

sc = bpy.context.scene
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 64
sc.cycles.time_limit = 24
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 960, 540
sc.render.resolution_percentage = 100
try:
    sc.view_settings.view_transform = 'Khronos PBR Neutral'      # etikettfargene skal vises som de er malt (AgX bleker oransje og gult)
except TypeError:
    sc.view_settings.view_transform = 'Standard'
sc.render.threads_mode = 'FIXED'
sc.render.threads = 10
w = bpy.data.worlds.new('W'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.05, 0.04, 0.03, 1)


def backface_magenta(mat):
    nt = mat.node_tree
    outn = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
    bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    em = nt.nodes.new('ShaderNodeBsdfDiffuse'); em.inputs['Color'].default_value = (1, 0, 1, 1)
    mx = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(geo.outputs['Backfacing'], mx.inputs['Fac'])
    nt.links.new(bsdf.outputs['BSDF'], mx.inputs[1]); nt.links.new(em.outputs['BSDF'], mx.inputs[2])
    nt.links.new(mx.outputs['Shader'], outn.inputs['Surface'])


def textured(name, folder, tset, emission=None):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree
    b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    def tx(suffix, cs):
        p = os.path.join(folder, '%s_%s.png' % (tset, suffix))
        if not os.path.isfile(p):
            return None
        n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(p, check_existing=True); n.image.colorspace_settings.name = cs
        return n
    n = tx('BC', 'sRGB')
    if n:
        nt.links.new(n.outputs['Color'], b.inputs['Base Color'])
        if emission:
            nt.links.new(n.outputs['Color'], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = emission
    if not emission:
        for suf, inp in (('R', 'Roughness'), ('M', 'Metallic')):
            n = tx(suf, 'Non-Color')
            if n: nt.links.new(n.outputs['Color'], b.inputs[inp])
        n = tx('N', 'Non-Color')
        if n:
            nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs['Color'], nm.inputs['Color']); nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    return m


def flat(name, rgb, rough=0.5, metal=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*rgb, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    return m


gm = bpy.data.materials.get(G.MAT)
for img in bpy.data.images:
    if img.filepath:
        img.reload()
backface_magenta(gm)
VIS = bpy.data.collections.new('Forhandsvisning'); sc.collection.children.link(VIS)


def inst(mesh_name, loc, yaw=0.0, tilt=0.0, coll=None):
    o = bpy.data.objects.new('Vis_' + mesh_name, bpy.data.objects[mesh_name].data)
    o.location = loc
    o.rotation_euler = (tilt, 0, yaw)
    (coll or VIS).objects.link(o)
    return o


def import_fbx(path, coll):
    before = set(bpy.data.objects)
    try:
        bpy.ops.import_scene.fbx(filepath=path)
    except Exception:
        bpy.ops.wm.fbx_import(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    kept = []
    for o in new:
        for c in list(o.users_collection):
            c.objects.unlink(o)
        if o.name.startswith('UCX_') or o.type != 'MESH':
            bpy.data.objects.remove(o)
        else:
            coll.objects.link(o)
            kept.append(o)
    return kept


def room(ox, floor_checker=True):
    """Butikkrommet rundt et oppsett: sjakkgulv, brunt panel, lysrør i taket. ox = oppsettets x-forskyvning."""
    fm = bpy.data.materials.new('Vis_Gulv'); fm.use_nodes = True
    fb = next(n for n in fm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    ch = fm.node_tree.nodes.new('ShaderNodeTexChecker'); ch.inputs['Scale'].default_value = 1 / 0.6
    ch.inputs['Color1'].default_value = (0.62, 0.56, 0.42, 1); ch.inputs['Color2'].default_value = (0.42, 0.17, 0.08, 1)
    tc = fm.node_tree.nodes.new('ShaderNodeTexCoord')
    fm.node_tree.links.new(tc.outputs['Object'], ch.inputs['Vector']); fm.node_tree.links.new(ch.outputs['Color'], fb.inputs['Base Color'])
    fb.inputs['Roughness'].default_value = 0.35
    bpy.ops.mesh.primitive_plane_add(size=12, location=(ox, 0, 0)); bpy.context.object.data.materials.append(fm)
    wm = flat('Vis_Vegg', (0.16, 0.08, 0.04), 0.6)
    for (loc, rot) in (((ox, 4.3, 1.5), (math.pi / 2, 0, 0)), ((ox, -5.5, 1.5), (math.pi / 2, 0, 0)), ((ox - 5.5, 0, 1.5), (math.pi / 2, 0, math.pi / 2)), ((ox + 5.5, 0, 1.5), (math.pi / 2, 0, math.pi / 2))):
        bpy.ops.mesh.primitive_plane_add(size=12, location=loc, rotation=rot); bpy.context.object.data.materials.append(wm)
    cm = flat('Vis_Tak', (0.6, 0.55, 0.42), 0.8)
    bpy.ops.mesh.primitive_plane_add(size=12, location=(ox, 0, 3.1)); bpy.context.object.data.materials.append(cm)
    for (x, y) in ((-0.8, -1.1), (0.8, -1.1), (-0.8, 1.2), (0.8, 1.2), (-2.6, -2.6), (2.6, -2.6), (0.0, -3.4)):
        Ld = bpy.data.lights.new('LGT_Key_Lysror', 'AREA'); Ld.shape = 'RECTANGLE'; Ld.size, Ld.size_y = 1.2, 0.14
        Ld.energy = 34; Ld.use_temperature = True; Ld.temperature = 4100
        o = bpy.data.objects.new(Ld.name, Ld); o.location = (ox + x, y, 3.0); sc.collection.objects.link(o)


CAMS = {}

# ------------------------------------------------------------------ 1. alle enhetene på en disk
OX1 = 0.0
room(OX1)
bpy.ops.mesh.primitive_cube_add(size=1, location=(OX1, 0.0, 0.475)); c = bpy.context.object; c.scale = (2.6, 0.7, 0.95)
c.data.materials.append(flat('Vis_Disk', (0.55, 0.42, 0.26), 0.4))
order_back = ['ChileCrackers', 'X_SoupBox', 'RoadAtlas', 'OrangeSodaBottle', 'MotorOilCan', 'SunflowerBag', 'AABatteries', 'LampFuseCard', 'PeanutsTin', 'X_ChiliCan']
order_front = ['OrangeSodaCan', 'ColaCan', 'X_LemonLimeCan', 'SparkPlugBox', 'BulbBox', 'HoseTape', 'MintGum', 'PostcardStack', 'WorkGloves']
x = -1.02
for nme in order_back:
    u = UNIT[nme]
    x += u['footprint_m'][0] / 2
    inst(u['mesh'], (OX1 + x, 0.02, 0.95), yaw=math.radians(rng.uniform(-6, 6)), tilt=-math.radians(u['lean_back_deg']) if nme == 'RoadAtlas' else 0.0)
    if nme in ('MotorOilCan', 'PeanutsTin'):                      # én snudd, så baksiden synes
        pass
    x += u['footprint_m'][0] / 2 + 0.05
x = -0.95
for nme in order_front:
    u = UNIT[nme]
    x += u['footprint_m'][0] / 2
    inst(u['mesh'], (OX1 + x, -0.21, 0.95), yaw=math.radians(rng.uniform(-8, 8)))
    if u['stack_max'] > 1:
        inst(u['mesh'], (OX1 + x + 0.004, -0.208, 0.95 + u['height_m']), yaw=math.radians(rng.uniform(-14, 14)))
    x += u['footprint_m'][0] / 2 + 0.06
for nme, dx in (('MotorOilCan', 0.22), ('X_ChiliCan', 0.38), ('ChileCrackers', 0.53), ('SunflowerBag', 0.68)):       # fire med baksiden frem
    inst(UNIT[nme]['mesh'], (OX1 + dx + 0.55, -0.20, 0.95), yaw=math.radians(180 + rng.uniform(-10, 10)))
CAMS['bak'] = ((OX1 + 1.00, -0.95, 1.5), (OX1 + 1.00, -0.20, 1.02), 40)
CAMS['front'] = ((OX1 - 0.28, -0.95, 1.6), (OX1 - 0.28, -0.06, 1.0), 30)
CAMS['trekvart'] = ((OX1 - 1.15, -0.80, 1.55), (OX1 - 0.50, -0.08, 1.0), 36)
CAMS['naer'] = ((OX1 + 0.42, -0.62, 1.30), (OX1 + 0.22, -0.08, 1.0), 50)
CAMS['naer2'] = ((OX1 - 0.62, -0.62, 1.30), (OX1 - 0.70, -0.06, 1.0), 50)
CAMS['naer3'] = ((OX1 + 0.05, -0.70, 1.25), (OX1 - 0.10, -0.12, 0.99), 50)

# ------------------------------------------------------------------ 2. én gondolseksjon, halvtom
OX2 = 30.0
if 'gondol' in want:
    room(OX2)
    GC = bpy.data.collections.new('Vis_Gondol'); sc.collection.children.link(GC)
    gmat = textured('Vis_M_Gondola', os.path.join(LIFT, 'gondola', 'out'), 'T_CalicheLift_Gondola')
    run = gondola['runs']['B']
    for o in import_fbx(os.path.join(LIFT, 'gondola', 'out', run['mesh'] + '.fbx'), GC):
        o.location.x += OX2
        o.data.materials.clear(); o.data.materials.append(gmat)
    ox, FLO, oz = run['at_town']
    B = lambda p: Vector((p[0] - ox + OX2, -(p[2] - oz), p[1] - FLO))            # bylokal (x, høyde, z) -> Blender
    Bd = lambda v: Vector((v[0], -v[2], v[1]))
    decks = {d['id']: d for d in run['decks']}
    placed = empty = 0
    for did, row in goods['planogram_example']['gondola'].items():
        d = decks[did]
        p0, al, ou = B(d['first_facing_front_left_town']), Bd(d['along']), Bd(d['out'])
        yaw0 = math.atan2(ou.x, -ou.y)
        kind = 'gondola_side_base' if d['kind'] == 'base' else 'gondola_side_shelf'
        for k, nme in enumerate(row):
            if not nme:
                continue
            u = UNIT[nme]
            f = u['fit'][kind]
            span, across, rows, stack = u['facings_wide'], u['fit']['across_per_span'], min(f['rows_deep'], 10), u['stack_max']       # ingen butikk har 29 kort i én rekke
            wdt, dep = u['footprint_m']
            # halvtomt: hver facing har et tilfeldig antall rader igjen; noen er utsolgt, noen er dratt frem, noen står igjen bakerst
            have = 0 if rng.random() < 0.14 else rng.randint(1, rows)
            fronted = rng.random() < 0.6
            if not have:
                empty += 1
            for r in range(rows):
                if not (r < have if fronted else r >= rows - have):
                    continue
                for a in range(across):
                    for s in range(stack if rng.random() < 0.7 else max(1, stack - 1)):
                        cx = (k + 0.5 * span) * d['facing_width'] + (a - (across - 1) / 2) * (wdt + G.GAP_X)
                        pos = p0 + al * (cx + rng.uniform(-0.002, 0.002)) - ou * (dep / 2 + r * f['pitch_depth'] + rng.uniform(0, 0.003))
                        pos.z += s * u['height_m']
                        rnd = nme in ('PeanutsTin', 'MotorOilCan', 'X_ChiliCan', 'ColaCan', 'OrangeSodaCan', 'X_LemonLimeCan', 'HoseTape')
                        jy = math.radians(rng.uniform(-28, 28) if rnd and rng.random() < 0.35 else rng.uniform(-3, 3))
                        inst(u['mesh'], pos, yaw=yaw0 + jy, tilt=-math.radians(u['lean_back_deg']) if u['lean_back_deg'] and r == (rows - 1 if not fronted else have - 1) else 0.0)
                        placed += 1
    print('@@GONDOL@@ %d enheter, %d tomme facinger' % (placed, empty))
    # nordsiden vender mot -Y i Blender; kunden står i gangen 1,25 m fra hyllekanten
    cxs = B(decks['B-N1-L2']['first_facing_front_left_town']) + Bd(decks['B-N1-L2']['along']) * 0.44
    CAMS['gondol'] = ((cxs.x + 0.10, cxs.y - 1.30, 1.6), (cxs.x + 0.02, cxs.y + 0.1, 0.88), 25)
    CAMS['gondol_naer'] = ((cxs.x + 0.30, cxs.y - 0.62, 1.55), (cxs.x + 0.05, cxs.y + 0.1, 1.08), 30)

# ------------------------------------------------------------------ 3. én kjølerdør, halvtom
OX3 = 60.0
if 'kjoler' in want:
    room(OX3)
    KC = bpy.data.collections.new('Vis_Kjoler'); sc.collection.children.link(KC)
    cdir = os.path.join(LIFT, 'cooler_wall', 'out')
    frame = textured('Vis_M_CoolerFrame', cdir, 'T_CalicheLift_Cooler')
    lit = textured('Vis_M_CoolerLit', cdir, 'T_CalicheLift_Cooler', emission=3.2)
    glass = bpy.data.materials.new('Vis_M_CoolerGlass'); glass.use_nodes = True
    nt = glass.node_tree
    outn = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
    tr, gl, mx, fr = nt.nodes.new('ShaderNodeBsdfTransparent'), nt.nodes.new('ShaderNodeBsdfGlossy'), nt.nodes.new('ShaderNodeMixShader'), nt.nodes.new('ShaderNodeFresnel')
    gl.inputs['Roughness'].default_value = 0.03; fr.inputs['IOR'].default_value = 1.25
    nt.links.new(fr.outputs['Fac'], mx.inputs['Fac']); nt.links.new(tr.outputs['BSDF'], mx.inputs[1]); nt.links.new(gl.outputs['BSDF'], mx.inputs[2])
    nt.links.new(mx.outputs['Shader'], outn.inputs['Surface'])
    MATS = {'M_CalicheLift_CoolerFrame': frame, 'M_CoolerLit': lit, 'M_CalicheLift_CoolerGlass': glass}

    def remat(o):
        for i, s in enumerate(o.material_slots):
            base = s.material.name.split('.')[0] if s.material else ''
            if base in MATS:
                s.material = MATS[base]

    case = import_fbx(os.path.join(cdir, 'SM_CalicheLift_CoolerCase.fbx'), KC)
    for o in case:
        o.location.x += OX3; remat(o)
    shelf = import_fbx(os.path.join(cdir, 'SM_CalicheLift_CoolerShelf.fbx'), KC)[0]
    door = import_fbx(os.path.join(cdir, 'SM_CalicheLift_CoolerDoor.fbx'), KC)[0]
    remat(shelf); remat(door)
    for i, s in enumerate(cooler['shelves']['instances']):
        o = shelf if i == 0 else bpy.data.objects.new('Vis_Hylle', shelf.data)
        if i: KC.objects.link(o)
        o.location = (OX3 + s['at_local_m'][0], s['at_local_m'][1], s['at_local_m'][2])
    for i, dr in enumerate(cooler['doors']['instances']):
        o = door if i == 0 else bpy.data.objects.new('Vis_Dor', door.data)
        if i: KC.objects.link(o)
        o.location = (OX3 + dr['hinge_local_m'][0], dr['hinge_local_m'][1], dr['hinge_local_m'][2])
        o.rotation_euler = (0, 0, math.radians(96 if dr['door'] == 1 and '--lukket' not in args else 0))
    fg = cooler['facing_grid']
    fx, fy, _ = fg['first_slot_shelf_local_m']
    placed = 0
    for s in cooler['shelves']['instances']:
        if s['door'] != 1:
            continue
        row = goods['planogram_example']['cooler_door_1'][str(s['level'])]
        for ccol, nme in enumerate(row):
            u = UNIT[nme]
            rows = u['fit']['cooler_shelf']['rows_deep']
            have = 0 if rng.random() < 0.12 else rng.randint(1, rows)
            fronted = rng.random() < 0.5
            for r in range(rows):
                if not (r < have if fronted else r >= rows - have):
                    continue
                loc = (OX3 + s['at_local_m'][0] + fx + ccol * fg['facing_width'] + rng.uniform(-0.002, 0.002),
                       s['at_local_m'][1] + fy + r * fg['facing_depth'] + rng.uniform(-0.002, 0.002), s['at_local_m'][2])
                inst(u['mesh'], loc, yaw=math.radians(rng.uniform(-40, 40) if rng.random() < 0.4 else rng.uniform(-5, 5)))
                placed += 1
    print('@@KJOLER@@ %d enheter i dør 1' % placed)
    dx = OX3 + cooler['shelves']['instances'][5]['at_local_m'][0]
    CAMS['kjoler'] = ((dx - 0.25, -0.40 - 1.35, 1.6), (dx - 0.05, -0.2, 1.02), 24)
    CAMS['kjoler_naer'] = ((dx - 0.05, -0.40 - 0.55, 1.5), (dx - 0.02, -0.15, 1.12), 28)

# ------------------------------------------------------------------ 4. kartongene på lagerreolens dekk
OX4 = 90.0
if 'kartong' in want:
    room(OX4)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(OX4, 0.1, 0.62)); c = bpy.context.object; c.scale = (2.6, 0.55, 0.04)
    c.data.materials.append(flat('Vis_Reol', (0.55, 0.57, 0.58), 0.45, 1.0))
    names = ['Carton_Snacks', 'CartonOpen_Snacks', 'CartonOpen_Motor', 'CartonOpen_Cooler', 'Carton_Travel']
    for i, nme in enumerate(names):
        inst(G.PREFIX + nme, (OX4 - 0.98 + i * 0.49, 0.1, 0.64), yaw=math.radians(rng.uniform(-5, 5)))
    inst(G.PREFIX + 'Carton_Motor', (OX4 - 0.98, 0.1, 0.86), yaw=math.radians(4))
    inst(G.PREFIX + 'CartonOpen_Travel', (OX4 - 0.5, -0.75, 0.0), yaw=math.radians(-20))
    inst(G.PREFIX + 'CartonOpen_Grocery', (OX4 + 0.1, -0.8, 0.0), yaw=math.radians(12))
    inst(G.PREFIX + 'CartonOpen_Empty', (OX4 + 0.7, -0.7, 0.0), yaw=math.radians(-8))
    inst(G.PREFIX + 'Carton_Cooler', (OX4 + 1.25, -0.6, 0.0), yaw=math.radians(25))
    inst(G.PREFIX + 'Carton_Grocery', (OX4 + 1.3, -0.62, 0.22), yaw=math.radians(100))
    CAMS['kartong'] = ((OX4 + 0.15, -1.75, 1.6), (OX4 + 0.15, -0.3, 0.42), 27)

for name in want:
    if name not in CAMS:
        continue
    pos, tgt, lens = CAMS[name]
    cd = bpy.data.cameras.new(name); cd.lens = lens; cd.sensor_width = 36; cd.clip_start = 0.02
    cam = bpy.data.objects.new('Kam_' + name, cd); sc.collection.objects.link(cam)
    cam.location = pos
    cam.rotation_euler = (Vector(tgt) - Vector(pos)).to_track_quat('-Z', 'Y').to_euler()
    sc.camera = cam
    sc.render.filepath = os.path.join(DEST, name + '.png')
    bpy.ops.render.render(write_still=True)
    print('@@BILDE@@', sc.render.filepath)
