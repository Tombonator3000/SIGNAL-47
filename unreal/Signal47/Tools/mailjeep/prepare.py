"""Gjør Libau Medias «FREE 1950s American Postal van (based on Jeep)» (CC BY 4.0) om til postbilen i spillet.

Headless, bare geometri (ingen render):
  blender -b --factory-startup <kilde>/POSTALJEEPBLEND.blend -P prepare.py -- --out ~/scratch-bm/mailjeep-20261117

Kilden ligger utenfor Git (~/scratch-bm/free-mailvan-20261117/libau-1950s-postal-van). Skriptet
  * fjerner skilt og merker (packardplatesand badges), dekalen «AMERICA POST 1775-1955» (postal service-flatene
    males hvite) og speedometerets tekstbilde (SPEEDO blir mørk trim),
  * maler bilen hvit med en smal rød/blå stripe (den røde stripen deles på midten, nedre halvdel blå),
  * skiller ut de fire hjulene (pivot i navet) og legger til et gult takblink som eget objekt,
  * reduserer tunge deler (ramme, motorrom, interiør, hjul) til om lag 28k trekanter,
  * snur bilen 180 grader (nesen +Y, høyre side +X i Blender), skalerer til 3,7 m lengde og setter
    origo midt under bilen på bakkenivå (hjulenes underkant),
  * slår sammen alle materialer til ni flate spor (MJ_*), som FS47MailCarModel toner med prosjektets
    M_Web_Lit_Opaque (ingen teksturer trengs),
  * eksporterer FBX med prosjektets målte akser (axis_forward -Y, axis_up Z; import_recipe gir UE=(Bx,-By,Bz)*100),
    lagrer game.blend og contract.json (mål, trekanter, navsentre).
Kilden er høyrestyrt alt i kildefilen (setet og rattet står på bilens høyre side), slik Dispatcher-jeepene var.
"""
import json
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = Path(ARGS[ARGS.index('--out') + 1] if '--out' in ARGS else '~/scratch-bm/mailjeep-20261117').expanduser()
LENGTH = 3.7
TARGET_TRIS = 28000

# Kildens materialer -> spillets flate spor (farge, ruhet, metall settes i C++).
SLOTS = {
    'MJ_Paint': ['paint_whitee', 'blue_paint', 'postal service', '[Color_001]1', '<Snow>1', '[0132_LightGray]'],
    'MJ_StripeRed': ['red'],
    'MJ_Trim': ['Metal_painted', 'grooves', 'Pelle1', 'CHASSIS', 'van_paint_2', 'SPEEDO', '[Color_F11]', 'Dots Stroke'],
    'MJ_Interior': ['leather', 'seats', 'wood varnished', 'woody', 'Si_ges1'],
    'MJ_Chrome': ['Metallic', 'mirror'],
    'MJ_Glass': ['Glass', 'Glass_Window_Neutral'],
    'MJ_Lamp': ['headlight glass'],
    'MJ_Tail': ['tail light'],
    'MJ_Amber': ['orange light'],
    'MJ_Tire': ['tyre black'],
    'MJ_Rim': ['v8wheel', 'paint_red_dark'],  # paint_red_dark er hjulskiven
}
# Flate forhåndsvisningsfarger (sRGB hex) som også står i FS47MailCarModel.
PREVIEW = {'MJ_Paint': (0xe6e4dc, .45, .05), 'MJ_StripeRed': (0xb3241c, .45, .05), 'MJ_StripeBlue': (0x1f3a78, .45, .05),
           'MJ_Trim': (0x2e3032, .65, .3), 'MJ_Interior': (0x3a3128, .85, 0), 'MJ_Chrome': (0xa9adae, .3, .9),
           'MJ_Glass': (0x1a1e22, .08, .2), 'MJ_Lamp': (0xd9d6c8, .2, .1), 'MJ_Tail': (0x7a1410, .3, .05),
           'MJ_Amber': (0xc0561f, .3, .05), 'MJ_Tire': (0x1c1c1c, .92, 0), 'MJ_Rim': (0xc4c2ba, .45, .5),
           'MJ_Beacon': (0xff8a1c, .3, .05)}
DROP_OBJECTS = ('packardplatesand badges', 'packardplatesand badges.001')  # skilt og merker
WHEELS = ('Cylinder.124', 'Cylinder.125', 'Cylinder.126', 'Cylinder.127')
STRIPE_Z = (0.975, 1.085)  # den røde stripen i kildens høyde (m)
# Tunge, lite synlige deler: (navn, minste andel) — reduseres samlet til TARGET_TRIS.
HEAVY = ['G-__560271.001', 'G-__559560.001', 'default.001', 'G-__559983.001', 'G-__559479.001', 'Cube.042', 'Cube.043',
         'G-__557328', 'G-__555672', 'Cylinder.124', 'Cylinder.125', 'Cylinder.126', 'Cylinder.127', '座席背もたれ.002',
         'Cylinder', 'G-__557238', 'G-__557319', 'G-__557148']


def require(ok, msg):
    if not ok:
        raise SystemExit('MAILJEEP FEIL: ' + msg)


def srgb(c):
    v = [((c >> s) & 255) / 255 for s in (16, 8, 0)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in v] + [1]


def tris(o):
    return sum(len(p.vertices) - 2 for p in o.data.polygons)


def new_material(name):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    rgb, rough, metal = PREVIEW[name]
    m.use_nodes = True
    b = m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value = srgb(rgb)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if name == 'MJ_Beacon':
        b.inputs['Emission Color'].default_value = srgb(rgb)
        b.inputs['Emission Strength'].default_value = 0.0
    return m


def clean_slots(o):
    """Ett spor per materiale: flatene flyttes til første spor med samme materiale, tomme spor fjernes."""
    me = o.data
    first = {}
    remap = []
    for i, s in enumerate(o.material_slots):
        remap.append(first.setdefault(s.material.name, i))
    for p in me.polygons:
        p.material_index = remap[p.material_index]
    bpy.context.view_layer.objects.active = o
    for i in reversed(range(len(o.material_slots))):
        if not any(p.material_index == i for p in me.polygons):
            o.active_material_index = i
            bpy.ops.object.material_slot_remove()


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    report = {'source_tris': 0}
    bpy.ops.object.select_all(action='DESELECT')
    for o in list(bpy.data.objects):
        if o.type != 'MESH' or o.name in DROP_OBJECTS:
            bpy.data.objects.remove(o)
    # Modifikatorer (speil, geometrinoder) brukes, så alt er vanlig geometri i verdensrom.
    meshes = list(bpy.data.objects)
    # To av hjulene har nøkkelrammer på posisjonen i kilden: de ville hoppe tilbake ved eksport og render.
    for o in meshes:
        o.animation_data_clear()
        o.data.animation_data_clear() if o.data.animation_data else None
    for o in meshes:
        o.hide_set(False); o.hide_viewport = False; o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.make_single_user(object=True, obdata=True)
    bpy.ops.object.convert(target='MESH')
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for o in list(bpy.data.objects):
        if not o.data.polygons:
            bpy.data.objects.remove(o)
    report['source_tris'] = sum(tris(o) for o in bpy.data.objects)

    # Materialer: alt til de flate sporene.
    lookup = {src: dst for dst, srcs in SLOTS.items() for src in srcs}
    mats = {n: new_material(n) for n in PREVIEW}
    unknown = set()
    for o in bpy.data.objects:
        for s in o.material_slots:
            name = s.material.name if s.material else ''
            if name not in lookup:
                unknown.add(name)
            s.link = 'OBJECT'
            s.material = mats[lookup.get(name, 'MJ_Trim')]
    report['unmapped_materials_to_trim'] = sorted(unknown)

    # Stripen: røde flater i stripebeltet deles på midten, nedre halvdel blir blå.
    mid = sum(STRIPE_Z) / 2
    split = 0
    for o in bpy.data.objects:
        names = [s.material.name for s in o.material_slots]
        if 'MJ_StripeRed' not in names:
            continue
        red = names.index('MJ_StripeRed')
        o.data.materials.append(mats['MJ_StripeBlue']); blue = len(o.material_slots) - 1
        bm = bmesh.new(); bm.from_mesh(o.data)
        faces = [f for f in bm.faces if f.material_index == red and
                 min(v.co.z for v in f.verts) >= STRIPE_Z[0] and max(v.co.z for v in f.verts) <= STRIPE_Z[1]]
        if faces:
            geom = list({e for f in faces for e in f.edges}) + list({v for f in faces for v in f.verts}) + faces
            bmesh.ops.bisect_plane(bm, geom=geom, plane_co=(0, 0, mid), plane_no=(0, 0, 1))
            for f in bm.faces:
                if f.material_index == red and f.calc_center_median().z < mid - 1e-4 and \
                        min(v.co.z for v in f.verts) >= STRIPE_Z[0] - 1e-4:
                    f.material_index = blue; split += 1
        bm.to_mesh(o.data); bm.free()
        clean_slots(o)
    require(split > 0, 'fant ingen stripe å dele')
    report['stripe_blue_faces'] = split

    # Takblinket: et lavt sokkelstykke (trim, i karosseriet) og en gul kuppel (eget objekt) midt på taket, foran.
    roof = bpy.data.objects['G-__555807.006']
    rz = max((roof.matrix_world @ Vector(c)).z for c in roof.bound_box)
    cx = -0.15
    bpy.ops.mesh.primitive_cylinder_add(vertices=20, radius=0.11, depth=0.03, location=(cx, 0.45, rz + 0.015))
    base = bpy.context.active_object; base.name = 'BeaconBase'; base.data.materials.append(mats['MJ_Trim'])
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=8, radius=0.085, location=(cx, 0.45, rz + 0.03))
    lens = bpy.context.active_object; lens.name = 'Beacon'
    lens.scale = (1, 1, 1.45)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bm = bmesh.new(); bm.from_mesh(lens.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < -1e-4], context='VERTS')
    bm.to_mesh(lens.data); bm.free()
    lens.data.materials.append(mats['MJ_Beacon'])

    # Reduksjon av tunge deler, samme andel for alle, til målet nås (aldri under 15 %).
    def total():
        return sum(tris(o) for o in bpy.data.objects)
    heavy = [bpy.data.objects[n] for n in HEAVY if n in bpy.data.objects]
    rest = total() - sum(tris(o) for o in heavy)
    want = max(.15, (TARGET_TRIS - rest) / max(1, sum(tris(o) for o in heavy)))
    for o in heavy:
        ratio = want if o.name not in WHEELS else max(want, .45)
        m = o.modifiers.new('dec', 'DECIMATE'); m.ratio = ratio; m.use_collapse_triangulate = True
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.modifier_apply(modifier='dec')
    report['heavy_ratio'] = round(want, 3)

    # Snu 180 grader (nesen mot +Y, høyre side mot +X), skaler til LENGTH, origo midt under bilen på bakken.
    objs = list(bpy.data.objects)
    rot = Matrix.Rotation(math.pi, 4, 'Z')
    for o in objs:
        o.matrix_world = rot @ o.matrix_world
    bpy.context.view_layer.update()
    def bounds(objs):
        pts = [o.matrix_world @ v.co for o in objs for v in o.data.vertices]
        return [min(p[i] for p in pts) for i in range(3)], [max(p[i] for p in pts) for i in range(3)]
    lo, hi = bounds(objs)
    k = LENGTH / (hi[1] - lo[1])
    # Sideveis midt mellom hjulene: speilet står bare på venstre side og ville ellers skjøve midten.
    wl, wh = bounds([bpy.data.objects[n] for n in WHEELS])
    shift = Vector((-(wl[0] + wh[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))
    fit = Matrix.Diagonal((k, k, k, 1)) @ Matrix.Translation(shift)
    for o in objs:
        o.matrix_world = fit @ o.matrix_world
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    lo, hi = bounds(objs)
    report['scale'] = round(k, 4)
    report['size_m'] = [round(h - l, 3) for l, h in zip(lo, hi)]
    mirror = [o for o in objs if o.name == 'Cylinder']
    bl, bh = bounds([o for o in objs if o not in mirror])
    report['size_without_mirror_m'] = [round(h - l, 3) for l, h in zip(bl, bh)]
    report['body_x_m'] = [round(bl[0], 3), round(bh[0], 3)]

    # Hjulene: eget objekt hver, origo i navet, navn etter plass (front +Y, høyre +X).
    wheels = {}
    for n in WHEELS:
        o = bpy.data.objects[n]
        wl, wh = bounds([o])
        hub = Vector([(a + b) / 2 for a, b in zip(wl, wh)])
        tag = ('F' if hub.y > 0 else 'R') + ('R' if hub.x > 0 else 'L')
        o.name = 'SM_MailJeep_Wheel_' + tag
        o.data.transform(Matrix.Translation(-hub)); o.location = hub
        clean_slots(o)
        wheels[tag] = {'hub_m': [round(x, 4) for x in hub], 'diameter_m': round(wh[2] - wl[2], 4),
                       'width_m': round(wh[0] - wl[0], 4), 'tris': tris(o)}
    require(sorted(wheels) == ['FL', 'FR', 'RL', 'RR'], 'fant ikke fire hjul: %s' % sorted(wheels))
    lens = bpy.data.objects['Beacon']; lens.name = 'SM_MailJeep_Beacon'
    bl, bh = bounds([lens])
    report['beacon'] = {'centre_m': [round((a + b) / 2, 4) for a, b in zip(bl, bh)], 'tris': tris(lens)}

    # Karosseriet: alt annet i ett objekt.
    body = [o for o in bpy.data.objects if not o.name.startswith('SM_MailJeep_')]
    bpy.ops.object.select_all(action='DESELECT')
    for o in body:
        o.select_set(True)
    bpy.context.view_layer.objects.active = body[0]
    bpy.ops.object.join()
    b = bpy.context.active_object; b.name = 'SM_MailJeep_Body'
    clean_slots(b)
    report['body'] = {'tris': tris(b), 'slots': [s.material.name for s in b.material_slots]}
    report['wheels'] = wheels
    report['total_tris'] = total()
    # Høyrestyrt: førersetet (kildens 座席背もたれ) står på høyre side (+X etter snuing) — målt over i kilden.
    report['coordinates'] = {'blender': 'metres; X right, Y forward (nose +Y), Z up; origin centre at ground',
                             'export': "axis_forward='-Y', axis_up='Z'",
                             'unreal_after_import_recipe': 'UEcm=(Bx,-By,Bz)*100: nose -Y, right +X, matches FS47MailCarModel'}
    report['parts'] = {}
    for o in bpy.data.objects:
        vs = [v.co for v in o.data.vertices]
        report['parts'][o.name] = {'fbx': o.name + '.fbx', 'tris': tris(o), 'slots': [s.material.name for s in o.material_slots],
                                   'bounds_local_m': [[round(min(v[i] for v in vs), 4) for i in range(3)],
                                                      [round(max(v[i] for v in vs), 4) for i in range(3)]]}
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
        keep = o.location.copy(); o.location = (0, 0, 0)
        bpy.ops.export_scene.fbx(filepath=str(OUT / (o.name + '.fbx')), use_selection=True, object_types={'MESH'},
                                 apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
                                 bake_anim=False, use_mesh_modifiers=True, mesh_smooth_type='FACE', use_tspace=True,
                                 path_mode='AUTO', embed_textures=False)
        o.location = keep
    report['slots_preview'] = {k: '#%06x rough %.2f metal %.2f' % v for k, v in PREVIEW.items()}
    (OUT / 'contract.json').write_text(json.dumps(report, indent=2, ensure_ascii=False) + '\n')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'game.blend'))
    print('MAILJEEP OK', json.dumps(report, ensure_ascii=False))


main()
