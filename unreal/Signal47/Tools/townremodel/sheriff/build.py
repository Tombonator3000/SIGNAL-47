"""Lensmannskontoret: bygger alle deler i Blender (uten rendering), eksporterer FBX med UCX og leser eksporten tilbake.

python3 ~/.claude/skills/signal47-nattskift/scripts/q.py /home/tom/.local/bin/blender -b -t 4 --python-exit-code 1 --python build.py

Skriver ~/Assets/townremodel-20261118/sheriff/{Sheriff.blend, SM_TR_Sheriff_*.fbx, sheriff-materials.json} (utenfor Git) og i denne
mappa manifest.json (trekanter, materialplasser og grenser lest tilbake fra FBX) og measure.json (mål tatt med stråler mot den
eksporterte geometrien). Geometrien lages rett i rammen B (plan.py): origo i fasadeplanet på ferdig gulv, +x øst, +y nord.
FBX-oppskriften er husets (legacy, -Y frem, Z opp, FBX_SCALE_UNITS): Blender (x, y, z) m blir UE (100x, -100y, 100z) cm.
"""
import json
import math
import sys
import time
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import plan as P  # noqa: E402
import shell as S  # noqa: E402
import materials as MT  # noqa: E402
import rooms as R  # noqa: E402

ART = Path.home() / 'Assets/townremodel-20261118/sheriff'
EXPORT = ART
EXPORT.mkdir(parents=True, exist_ok=True)
PRE = 'M_TR_Sheriff_'
MIN_AREA = 5e-9      # UE sin FBX-import forkaster mindre trekanter
T0 = time.time()
ONLY = [a for a in sys.argv[sys.argv.index('--') + 1:]] if '--' in sys.argv else []


def log(*a):
    print(f'[{time.time() - T0:6.1f}s]', *a, flush=True)


def to_b(p):
    return Vector((p[0], p[1], p[2]))


# ---------- materialer (forhåndsvisning i Blender; Unreal får radene i sheriff-materials.json) ----------
def material(slot):
    if slot in bpy.data.materials:
        return bpy.data.materials[slot]
    name = slot[len(PRE):]
    d = MT.MATS[name]
    mat = bpy.data.materials.new(slot)
    mat.use_nodes = True
    nt = mat.node_tree
    b = nt.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value = (*d['color'], 1)
    b.inputs['Roughness'].default_value = d['rough']
    b.inputs['Metallic'].default_value = d['metal']
    mat.diffuse_color = (*d['color'], 1)
    if d['emit']:
        b.inputs['Emission Color'].default_value = (*d['emit'], 1)
        b.inputs['Emission Strength'].default_value = d['strength']
    decal = name in MT.DECALS
    if d['tex'] and (ART / d['tex']).exists():
        img = nt.nodes.new('ShaderNodeTexImage')
        img.image = bpy.data.images.load(str(ART / d['tex']), check_existing=True)
        uv = nt.nodes.new('ShaderNodeUVMap')
        uv.uv_map = 'UVMap'
        mp = nt.nodes.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (d['scale'], d['scale'], 1)
        nt.links.new(uv.outputs['UV'], mp.inputs['Vector'])
        nt.links.new(mp.outputs['Vector'], img.inputs['Vector'])
        out = img.outputs['Color']
        if d['tint']:
            mix = nt.nodes.new('ShaderNodeMix')
            mix.data_type, mix.blend_type = 'RGBA', 'MULTIPLY'
            mix.inputs[0].default_value = 1.0
            nt.links.new(out, mix.inputs[6])
            mix.inputs[7].default_value = (*d['tint'], 1)
            out = mix.outputs[2]
        nt.links.new(out, b.inputs['Base Color'])
        if d['emit']:
            nt.links.new(out, b.inputs['Emission Color'])
        if decal:
            nt.links.new(img.outputs['Alpha'], b.inputs['Alpha'])
    if d['alpha'] < 1:
        if not decal:
            b.inputs['Alpha'].default_value = d['alpha']
        try:
            mat.surface_render_method = 'BLENDED'
        except AttributeError:
            mat.blend_method = 'BLEND'
    mat.use_backface_culling = not d['two']
    return mat


# ---------- fra kit.Mesh til Blender-objekt ----------
def dirt_rgba(p, mode):
    """Dirt-laget etter regel (MODELLER_NOTES 1.4): R jordsprut ute, G slitasje ved gulvet inne, B solbleking, A relieffmaske.
    A er 0 overalt: alle punkter ligger i dag på harde kanter (ingen faser eller innfelte kantsløyfer ennå), så relieffet er av."""
    x, y, z = p
    inside = P.X0 + .29 < x < P.X1 - .29 and P.Y0 + .29 < y < P.Y1 - .29 and z < 3.3
    if mode == 'int' or inside:
        return (0.0, max(0.0, min(1.0, 1 - z / .35)), 0.0, 0.0)
    b = 1.0 if (x >= P.X1 - .02 or z >= 3.44) else .5 if (y <= P.Y0 + .02 or y >= P.Y1 - .02) else 0.0
    return (max(0.0, min(1.0, 1 - max(z, 0.0) / 1.2)), 0.0, b, 0.0)


def make_object(m, name, coll, dirt=None):
    me = bpy.data.meshes.new(name)
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new('UVMap')
    dl = bm.loops.layers.float_color.new('Dirt') if dirt else None
    slots = []
    for f, uvs, mat, smooth in zip(m.f, m.uv, m.mat, m.smooth):
        if mat not in slots:
            slots.append(mat)
        vs = [bm.verts.new(to_b(m.v[i])) for i in f]
        try:
            face = bm.faces.new(vs)
        except ValueError:
            continue
        face.material_index = slots.index(mat)
        face.smooth = smooth
        for loop, t in zip(face.loops, uvs):
            loop[uv].uv = t
            if dl is not None:
                loop[dl] = dirt_rgba(loop.vert.co, dirt)
    bm.to_mesh(me)
    bm.free()
    for s in slots:
        me.materials.append(material(s))
    ob = bpy.data.objects.new(name, me)
    coll.objects.link(ob)
    return ob


SERIF = '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'


def add_text(ob, body, height, depth, slot, pos, normal, name, font=None):
    """Legg ekstruderte bokstaver til et objekt. pos = senter i B, normal = (nx, ny) retningen teksten vender (leses rett vei derfra)."""
    cu = bpy.data.curves.new(name, 'FONT')
    cu.body = body
    if font and Path(font).exists():
        cu.font = bpy.data.fonts.load(font, check_existing=True)
    cu.size = height / .69
    cu.extrude = depth / 2
    cu.align_x, cu.align_y = 'CENTER', 'CENTER'
    cu.resolution_u = 3
    cu.offset = 0.0 if font else (height * .028 if height > .1 else height * .02)
    tob = bpy.data.objects.new(name, cu)
    bpy.context.scene.collection.objects.link(tob)
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    tme = bpy.data.meshes.new_from_object(tob.evaluated_get(dg))
    nx, ny = normal
    r = (-ny, nx)
    me = ob.data
    key = slot[len(PRE):]
    fixed_uv = None
    if key in MT.SWATCH:      # ensfarget plass: sammenslått plass og UV i fargekartets rute
        slot = PRE + MT.SWATCH[key][0]
        fixed_uv = MT.swatch_uv(MT.SWATCH[key][1])
    if slot not in [mm.name for mm in me.materials]:
        me.materials.append(material(slot))
    idx = [mm.name for mm in me.materials].index(slot)
    bm = bmesh.new()
    bm.from_mesh(me)
    uv = bm.loops.layers.uv['UVMap']
    tb_ = bmesh.new()
    tb_.from_mesh(tme)
    bmesh.ops.triangulate(tb_, faces=tb_.faces[:])
    for f in tb_.faces:
        if f.calc_area() < 4 * MIN_AREA:
            continue
        vs, uvs = [], []
        for v in f.verts:
            lx, ly, lz = v.co
            sp = (pos[0] + r[0] * lx + nx * lz, pos[1] + r[1] * lx + ny * lz, pos[2] + ly)
            vs.append(bm.verts.new(to_b(sp)))
            uvs.append(fixed_uv or (lx, ly))
        try:
            nf = bm.faces.new(vs)
        except ValueError:
            continue
        nf.material_index = idx
        for loop, t in zip(nf.loops, uvs):
            loop[uv].uv = t
    tb_.free()
    bm.to_mesh(me)
    bm.free()
    bpy.data.objects.remove(tob)
    bpy.data.meshes.remove(tme)
    bpy.data.curves.remove(cu)


def finalize(ob):
    """Sveis, trianguler, fjern nullflater, lag UV1 (lyskart, uten overlapp)."""
    me = ob.data
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='FIXED', ngon_method='BEAUTY')
    bad = [f for f in bm.faces if f.calc_area() < MIN_AREA]
    if bad:
        bmesh.ops.delete(bm, geom=bad, context='FACES')
    loose = [v for v in bm.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(bm, geom=loose, context='VERTS')
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    me.uv_layers.new(name='Lightmap')
    me.uv_layers.active = me.uv_layers['Lightmap']
    me.uv_layers['UVMap'].active_render = True
    bpy.ops.object.select_all(action='DESELECT')
    ob.hide_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    try:
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=.002, area_weight=0.0, correct_aspect=True, scale_to_bounds=False)
        how = 'smart'
    except Exception as e:  # noqa: BLE001
        log('smart_project feilet, bruker lightmap_pack:', e)
        bpy.ops.uv.lightmap_pack(PREF_CONTEXT='ALL_FACES', PREF_PACK_IN_ONE=True, PREF_MARGIN_DIV=.2)
        how = 'lightmap_pack'
    bpy.ops.object.mode_set(mode='OBJECT')
    me.uv_layers.active = me.uv_layers['UVMap']
    return len(bad), how


def ucx_objects(m, name, coll):
    out = []
    for i, (x0, x1, y0, y1, z0, z1) in enumerate(m.ucx):
        cm = bpy.data.meshes.new(f'UCX_{name}_{i + 1:02d}')
        vs = [to_b((x, y, z)) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        cm.from_pydata(vs, [], [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)])
        bmx = bmesh.new()
        bmx.from_mesh(cm)
        bmesh.ops.recalc_face_normals(bmx, faces=bmx.faces[:])
        bmx.to_mesh(cm)
        bmx.free()
        co = bpy.data.objects.new(cm.name, cm)
        coll.objects.link(co)
        co.display_type = 'WIRE'
        co.hide_render = True
        out.append(co)
    return out


def export(ob, extra=()):
    bpy.ops.object.select_all(action='DESELECT')
    keep = ob.location.copy()
    ob.location = (0, 0, 0)
    for o in [ob, *extra]:
        o.hide_set(False)
        o.hide_viewport = False
        o.select_set(True)
    bpy.context.view_layer.objects.active = ob
    path = EXPORT / (ob.name + '.fbx')
    kw = dict(filepath=str(path), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
              apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
              add_leaf_bones=False, mesh_smooth_type='FACE', use_mesh_modifiers=True, path_mode='STRIP')
    try:
        bpy.ops.export_scene.fbx(colors_type='LINEAR', **kw)
    except TypeError:
        bpy.ops.export_scene.fbx(**kw)
    ob.location = keep
    return path


def collection(name, hide=False):
    c = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(c)
    c.hide_render = hide
    return c


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system, sc.unit_settings.scale_length = 'METRIC', 1.0
    c0, c1, c2, cu = collection('SHERIFF_LOD0'), collection('SHERIFF_LOD1', True), collection('SHERIFF_LOD2', True), collection('SHERIFF_UCX', True)
    lodc = {0: c0, 1: c1, 2: c2}
    parts = {}
    exported = []

    def add(name, role, builder, lods=(0,), collision='complex', texts=None, pivot=None, dirt=None, recentre=False, nanite=False, flags=None):
        entry = dict(role=role, lods=[], collision=collision, pivot=pivot, vertex_dirt=bool(dirt), nanite=nanite, flags=flags or {})
        for lod in lods:
            m = builder(lod)
            if not m.f:
                continue
            bad_slots = sorted({s for s in m.mat if s[len(PRE):] not in MT.MATS})
            assert not bad_slots, (name, bad_slots)
            oname = name if lod == 0 else f'{name}_LOD{lod}'
            if recentre:
                m.v = [(q[0] - pivot[0], q[1] - pivot[1], q[2] - pivot[2]) for q in m.v]
            ob = make_object(m, oname, lodc[lod], dirt)
            for t in (texts or []):
                if lod <= t.get('max_lod', 0):
                    add_text(ob, t['body'], t['height'], t['depth'], PRE + t['slot'], t['pos'], t['normal'], oname + '_text', t.get('font'))
            bad, how = finalize(ob)
            ux = ucx_objects(m, name, cu) if lod == 0 else []
            if pivot is not None:
                ob.location = to_b(pivot)
            path = export(ob, ux)
            exported.append(path)
            log(f'{oname}: {len(ob.data.polygons)} trekanter, {len(ob.data.materials)} plasser, nullflater fjernet {bad}, UV1 {how}, UCX {len(ux)}')
            if lod == 0:
                entry['fbx'], entry['ucx'] = path.name, len(ux)
            else:
                entry['lods'].append(path.name)
        parts[name] = entry

    sg = P.SIGN
    # hevede bokstaver i malt aluminium på avstandsbolter foran det malte båndet (slab-serif: DejaVu Serif Bold, fri lisens)
    shell_text = [dict(body=sg['text'], height=sg['height'], depth=.03, slot='SignLetter', pos=(.088, sg['y'], sg['z']), normal=(1, 0), max_lod=2, font=SERIF),
                  dict(body=sg['sub'], height=sg['sub_height'], depth=.014, slot='SignLetter', pos=(.064, sg['y'], sg['sub_z']), normal=(1, 0), max_lod=1, font=SERIF)]
    door_text = {'SM_TR_Sheriff_Door_E1_L': [dict(body='COUNTY', height=.058, depth=.002, slot='StarGold', pos=(.004, .375, 1.60), normal=(1, 0), max_lod=0, font=SERIF)],
                 'SM_TR_Sheriff_Door_E1_R': [dict(body='SHERIFF', height=.058, depth=.002, slot='StarGold', pos=(.004, -.375, 1.60), normal=(1, 0), max_lod=0, font=SERIF)]}
    # Bygg alt først, og del så opp etter utseendeløftets regler: glass i Glass, dekaler i Dirt (ikke Nanite), vinduer/gitter/skilt/
    # takutstyr i Exterior (tynt, ikke Nanite), listverk og kledning i Structure_Trim, papirremsa i Paper (egen pivot i valsen).
    EXT = ('Grille_', 'Flag_', 'Scupper', 'Conductor', 'Downspout', 'Splash', 'Service_', 'Meter', 'Breaker', 'Ground_wire', 'EMT', 'Phone_', 'Wall_AC', 'Hose_bib',
           'Bell_', 'Hours_card', 'Night_box', 'Cooler', 'Evaporative', 'Roof_vent', 'Roof_hatch', 'Roof_tar', 'Antenna', 'Coax', 'Yagi', 'Guy_', 'Gas_', 'Star_', 'Sign_band',
           'Canopy_drip', 'Canopy_fascia', 'Stoop_mat', 'Window_jamb', 'Window_head', 'Window_sill_rail', 'Window_mullion', 'Window_transom', 'Window_stool',
           'Window_lining', 'Window_casing', 'Window_apron', 'Door_')
    TRIM = ('Door_', 'Skirting', 'Wainscot', 'Chair_rail', 'Wood_panelling', 'Picture_rail', 'Panel_groove', 'Dado_paint', 'Painted_block', 'Wall_tile', 'Tile_cap',
            'Hatch_', 'Ceiling_tee', 'Ceiling_wall_angle', 'Diffuser_')
    built = {}
    for lod in (0, 1, 2):
        sh, st, g = S.build_shell(lod), S.build_structure(lod), S.build_fixtures(lod)
        rooms = R.build_all(lod, g)
        glass, dirt_m = S.build_glass(lod), S.Mesh('SM_TR_Sheriff_Dirt', lod)
        for m_ in [sh, st, *rooms.values()]:
            glass.merge(m_.take(lambda s, t: s in MT.GLASS, 'x'))
            dirt_m.merge(m_.take(lambda s, t: s in MT.DECALS or s == 'StuccoJoint', 'x'))
        ext = sh.take(lambda s, t: t.startswith(EXT), 'SM_TR_Sheriff_Exterior')
        trim = st.take(lambda s, t: t.startswith(TRIM), 'SM_TR_Sheriff_Structure_Trim')
        paper = rooms['dispatch'].take(lambda s, t: t in ('Teletype_paper', 'Fanfold_paper'), 'SM_TR_Sheriff_Paper')
        built[lod] = dict(shell=sh, structure=st, fixtures=g, rooms=rooms, glass=glass, dirt=dirt_m, ext=ext, trim=trim, paper=paper)
    add('SM_TR_Sheriff_Shell', 'shell', lambda lod: built[lod]['shell'], (0, 1, 2), dirt='ext', nanite=True)
    add('SM_TR_Sheriff_Exterior', 'fixtures', lambda lod: built[lod]['ext'], (0, 1), collision='none', texts=shell_text, flags=dict(note='windows, welded grilles, door frames, sign, roof and service gear: thin, not Nanite'))
    add('SM_TR_Sheriff_Structure', 'structure', lambda lod: built[lod]['structure'], (0, 1, 2), dirt='int', nanite=True)
    add('SM_TR_Sheriff_Structure_Trim', 'structure', lambda lod: built[lod]['trim'], (0, 1, 2), dirt='int', nanite=True)
    add('SM_TR_Sheriff_Glass', 'glass', lambda lod: built[lod]['glass'], (0,), collision='none')
    add('SM_TR_Sheriff_Dirt', 'fixtures', lambda lod: built[lod]['dirt'], (0,), collision='none', flags=dict(dirt=True, look_role='dirt', shadow=False))
    add('SM_TR_Sheriff_Fixtures', 'fixtures', lambda lod: built[lod]['fixtures'], (0, 1), collision='none')
    for room in R.PARTS:
        add(R.part_name(room), 'interior', lambda lod, room=room: built[lod]['rooms'][room], (0, 1, 2), texts=R.TEXTS.get(room), dirt='int', nanite=True,
            flags=dict(hero=True) if room == 'dispatch_hero' else None)
    PAPER_PIVOT = (-.62, -7.66, .975)      # fjernskriverens valse
    add('SM_TR_Sheriff_Paper', 'fixtures', lambda lod: built[lod]['paper'], (0,), collision='none', pivot=PAPER_PIVOT, recentre=True, flags=dict(fx='paper'))
    for name, m, h in S.build_doors(0):
        # dørbladet er bygget med hengselaksen i origo: objektet flyttes til hengselen i .blend, og eksporteres med pivot i hengselen
        add(name, 'door', lambda lod, m=m: m, (0,), pivot=(h['hinge'][0], h['hinge'][1], 0.0), texts=door_text.get(name))
    for name, builder, gid, at, yaw, rect_, texts in S.build_ground():
        # står på terrenget: egen del med pivot midt i foten (kontraktens ground_props)
        add(name, 'ground', builder, (0, 1), pivot=(at[0], at[1], 0.0), texts=texts, dirt='ext', nanite=True)

    blend = ART / 'Sheriff.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(blend), compress=True)
    b1 = Path(str(blend) + '1')
    if b1.exists():
        b1.unlink()
    log('lagret', blend)
    (ART / 'sheriff-materials.json').write_text(json.dumps(MT.rows(), indent=1, ensure_ascii=False) + '\n')

    # ---------- les eksporten tilbake ----------
    bpy.ops.wm.read_factory_settings(use_empty=True)
    info, geo = {}, []
    for path in exported:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(path))
        new = [o for o in bpy.data.objects if o not in before]
        main_ob = [o for o in new if not o.name.startswith('UCX_')]
        assert len(main_ob) == 1, (path, [o.name for o in new])
        o = main_ob[0]
        me = o.data
        mw = o.matrix_world
        vs = [mw @ v.co for v in me.vertices]
        tri = sum(len(p.vertices) - 2 for p in me.polygons)
        assert all(len(p.vertices) == 3 for p in me.polygons), path
        zero = sum(1 for p in me.polygons if p.area * (mw.to_scale().x ** 2) < MIN_AREA)
        uvs_ok = True
        if len(me.uv_layers) > 1:
            d = me.uv_layers[1].data
            uvs_ok = all(-1e-4 <= c <= 1 + 1e-4 for l in d for c in l.uv)
        info[path.stem] = dict(triangles=tri, vertices=len(vs), triangles_degenerate=zero,
                               materials=[m.name.split('.')[0] for m in me.materials], uv_layers=[u.name for u in me.uv_layers], uv1_in_unit_square=uvs_ok,
                               vertex_colors=[a.name for a in me.color_attributes],
                               bounds_local_m=[[round(min(v[k] for v in vs), 4) for k in range(3)], [round(max(v[k] for v in vs), 4) for k in range(3)]],
                               ucx=len([x for x in new if x.name.startswith('UCX_')]))
        if path.stem in ('SM_TR_Sheriff_Shell', 'SM_TR_Sheriff_Structure', 'SM_TR_Sheriff_Exterior', 'SM_TR_Sheriff_Structure_Trim'):
            geo.append((vs, [tuple(p.vertices) for p in me.polygons]))
    verts, polys = [], []
    for vs, ps in geo:
        n = len(verts)
        verts += vs
        polys += [tuple(i + n for i in p) for p in ps]
    bvh = BVHTree.FromPolygons(verts, polys)

    def ray(p, d, far=40.0):
        hit = bvh.ray_cast(Vector(p), Vector(d), far)
        return None if hit[0] is None else tuple(hit[0])
    meas = {}
    meas['east'] = ray((5, -7.6, 1.5), (-1, 0, 0))[0]
    meas['west'] = ray((-21, 6.0, 1.5), (1, 0, 0))[0]
    meas['south'] = ray((-2.0, -13, 1.5), (0, 1, 0))[1]
    meas['north'] = ray((-2.0, 12, 1.5), (0, -1, 0))[1]
    meas['parapet'] = ray((-8.0, P.Y0 + .15, 10), (0, 0, -1))[2]
    meas['roof_underside'] = ray((-10.0, 3.0, 3.0), (0, 0, 1))[2]
    meas['roof_top'] = ray((-10.0, 3.0, 10), (0, 0, -1))[2]
    meas['skirt_bottom'] = info['SM_TR_Sheriff_Shell']['bounds_local_m'][0][2]
    meas['rooms'] = {}
    for room in S.ALL_ROOMS:
        c0_ = P.room_center(room)
        cell = S.cell_of(room, *c0_)
        c = ((cell[0] + cell[1]) / 2 + .07, (cell[2] + cell[3]) / 2 + .11)
        p = (c[0], c[1], 3.0)
        meas['rooms'][room] = [ray(p, (-1, 0, 0))[0], ray(p, (1, 0, 0))[0], ray(p, (0, -1, 0))[1], ray(p, (0, 1, 0))[1],
                               ray((c[0], c[1], 1.0), (0, 0, -1))[2], ray((c[0], c[1], 1.0), (0, 0, 1))[2]]
    meas['doors'] = {}
    for d in P.DOORS:
        c = (d['c'], d['at']) if d['along'] == 'x' else (d['at'], d['c'])
        u = (1, 0, 0) if d['along'] == 'x' else (0, 1, 0)
        k = 0 if d['along'] == 'x' else 1
        a = ray((c[0], c[1], 1.0), tuple(-v for v in u))[k]
        b = ray((c[0], c[1], 1.0), u)[k]
        meas['doors'][d['id']] = dict(lo=a, hi=b, width=b - a, head=ray((c[0], c[1], .5), (0, 0, 1))[2], threshold=ray((c[0], c[1], .5), (0, 0, -1))[2])
    meas['windows'] = {}
    for n, side, a, b, sill, head, room, barred, blind in P.WINDOWS:
        w = S.WALLS[side]
        mid, zc = (a + b) / 2 + .02, (sill + head) / 2
        e = S.EXT_SIDE[side]
        inner = w['at'] - e * (w['thick'] / 2 - .02)      # 2 cm innenfor innerflaten: inne i murlivet, forbi karm og gitter
        c = (mid, inner, zc) if w['along'] == 'x' else (inner, mid, zc)
        u = (1, 0, 0) if w['along'] == 'x' else (0, 1, 0)
        k = 0 if w['along'] == 'x' else 1
        meas['windows'][n] = dict(lo=ray(c, tuple(-v for v in u))[k], hi=ray(c, u)[k], sill=ray(c, (0, 0, -1))[2], head=ray(c, (0, 0, 1))[2])
    (HERE / 'measure.json').write_text(json.dumps(meas, indent=1) + '\n')
    man = dict(parts={}, materials=sorted({s for i in info.values() for s in i['materials']}))
    for name, e in parts.items():
        i = info[name]
        man['parts'][name] = dict(role=e['role'], fbx=e['fbx'], lods=e['lods'], collision=e['collision'], pivot=e['pivot'], vertex_dirt=e['vertex_dirt'], nanite=e['nanite'], flags=e['flags'],
                                  lod_triangles=[info[Path(l).stem]['triangles'] for l in e['lods']], **i)
    man['total_triangles_lod0'] = sum(p['triangles'] for p in man['parts'].values())
    man['total_triangles_lod1'] = sum((p['lod_triangles'][0] if p['lod_triangles'] else p['triangles']) for p in man['parts'].values())
    man['total_triangles_lod2'] = sum((p['lod_triangles'][-1] if p['lod_triangles'] else p['triangles']) for p in man['parts'].values())
    (HERE / 'manifest.json').write_text(json.dumps(man, indent=1) + '\n')
    log('LOD0 i alt', man['total_triangles_lod0'], 'trekanter;', len(exported), 'FBX')
    bpy.ops.wm.open_mainfile(filepath=str(blend))


main()
