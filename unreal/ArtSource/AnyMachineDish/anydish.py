"""ANYMACHINE-20261120 object 2: build, bake, export, render and read back the AnyDish.

  blender -b --factory-startup --python anydish.py -- --stage build    (geometry, UV, LOD1, sweep; no render)
  q.py blender -b --factory-startup --python anydish.py -- --stage bake    (2 x 2K bakes, FBX export)
  q.py blender -b --factory-startup --python anydish.py -- --stage render  (3/4 and side beside the sheet)
  blender -b --factory-startup --python anydish.py -- --stage verify   (FBX read-back, measured)

Outputs go to $ANYDISH_OUT (default ~/scratch-bm/anymachine-dish), outside Git.
"""
import json
import math
import os
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import anydish_geo as G      # noqa: E402
import anydish_look as L     # noqa: E402

OUT = Path(os.environ.get('ANYDISH_OUT', str(Path.home() / 'scratch-bm/anymachine-dish')))
REF = Path(os.environ.get('ANYDISH_REF', str(Path.home() / 'scratch-bm/refs/anymachine-20261120/dish')))
PREVIEW = HERE / 'previews'
SRC_BLEND = OUT / 'blend/anydish_src.blend'
BAKED_BLEND = OUT / 'blend/anydish_baked.blend'
TEX = 2048
TRI_BUDGET = 12000
LOD1_TARGET = 0.40
PARTS = ['SM_AnyDish_Base', 'SM_AnyDish_Azimuth', 'SM_AnyDish_Elevation', 'SM_AnyDish_Dish']
ATLAS = {'SM_AnyDish_Base': 'Mech', 'SM_AnyDish_Azimuth': 'Mech', 'SM_AnyDish_Elevation': 'Mech', 'SM_AnyDish_Dish': 'Dish'}
FBX = dict(use_selection=True, object_types={'MESH'}, global_scale=1.0, apply_unit_scale=True,
           apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_space_transform=False,
           use_mesh_modifiers=True, mesh_smooth_type='FACE', use_triangles=True, add_leaf_bones=False, path_mode='AUTO')


def args():
    a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    return a[a.index('--stage') + 1] if '--stage' in a else 'build'


def clean_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def tris(me):
    me.calc_loop_triangles()
    return len(me.loop_triangles)


def clean_degenerate(me):
    """Zero-area triangles (decimation leaves a few) are dropped by the FBX and UE importers: remove them first."""
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.dissolve_degenerate(bm, dist=1e-5, edges=bm.edges[:])
    # back-to-back twins over the same three vertices (a shell collapsed flat): both go
    seen = {}
    for f in bm.faces:
        seen.setdefault(frozenset(v.index for v in f.verts), []).append(f)
    twins = [f for fs in seen.values() if len(fs) > 1 for f in fs]
    bmesh.ops.delete(bm, geom=twins, context='FACES_ONLY')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='BEAUTY', ngon_method='EAR_CLIP')
    bm.to_mesh(me)
    bm.free()


def select_only(objs, active=None):
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active or objs[0]


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2))


# ------------------------------------------------------------------ build
def sweep(objs):
    """Interpenetration of the moving parts over the game's whole range (the AnyMachine check)."""
    local = {}
    for o in objs:
        me = o.data
        local[o.name] = ([v.co.copy() for v in me.vertices], [tuple(p.vertices) for p in me.polygons])

    def bvh(names, mats):
        verts, polys = [], []
        for n, m in zip(names, mats):
            vs, ps = local[n]
            off = len(verts)
            verts += [m @ v for v in vs]
            polys += [tuple(i + off for i in p) for p in ps]
        return BVHTree.FromPolygons(verts, polys, all_triangles=True)

    hits, poses = [], 0
    for el in [-5, 0, 5, 10, 15, 20, 30, 40, 50, 60, 70, 80, 90]:
        b, az, e = G.pose(0, el)
        moving = bvh(['SM_AnyDish_Elevation', 'SM_AnyDish_Dish'], [e, e])
        turn = bvh(['SM_AnyDish_Azimuth'], [az])
        n = len(moving.overlap(turn))
        poses += 1
        if n:
            hits.append({'az': 0, 'el': el, 'pair': 'elevation+dish vs azimuth', 'triangle_pairs': n})
        for a in range(0, 360, 30):
            b, az, e = G.pose(a, el)
            top = bvh(['SM_AnyDish_Azimuth', 'SM_AnyDish_Elevation', 'SM_AnyDish_Dish'], [az, e, e])
            fixed = bvh(['SM_AnyDish_Base'], [b])
            n = len(top.overlap(fixed))
            poses += 1
            if n:
                hits.append({'az': a, 'el': el, 'pair': 'turning parts vs base', 'triangle_pairs': n})
    # the reflector's lowest rim over the ground at el -5
    b, az, e = G.pose(0, -5)
    vs, _ = local['SM_AnyDish_Dish']
    low = min((e @ v).z for v in vs)
    return {'poses': poses, 'hits': hits, 'dish_lowest_at_el_minus5_m': round(low, 4)}


def stage_build():
    clean_scene()
    parts = G.build()
    objs, mats = [], {}
    for p in parts:
        me = bpy.data.meshes.new(p.name)
        p.bm.to_mesh(me)
        p.bm.free()
        ob = bpy.data.objects.new(p.name, me)
        bpy.context.scene.collection.objects.link(ob)
        ob.location = G.ORIGINS[p.name]
        for look in p.looks:
            key = 'L_%s_%s' % (p.atlas, look)
            if key not in mats:
                mats[key] = L.make_look(key, look, G.dust_up(p.level))
            me.materials.append(mats[key])
        ob['level'] = p.level
        ob['atlas'] = p.atlas
        objs.append(ob)
    report = {'parts': {}, 'contract': contract()}
    total = 0
    for o in objs:
        t = tris(o.data)
        total += t
        report['parts'][o.name] = {'triangles_lod0': t, 'looks': [m.name for m in o.data.materials]}
    report['triangles_lod0_total'] = total
    assert total < TRI_BUDGET, ('over budget', total)
    report['sweep'] = sweep(objs)
    # UV: one smart projection per atlas (all objects of an atlas share one 0-1 space)
    for atlas in ('Dish', 'Mech'):
        group = [o for o in objs if o['atlas'] == atlas]
        select_only(group)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.004, area_weight=0.0,
                                 correct_aspect=True, scale_to_bounds=False)
        bpy.ops.uv.pack_islands(margin=0.004, rotate=True, shape_method='CONCAVE')
        bpy.ops.object.mode_set(mode='OBJECT')
        area3d = sum(p.area for o in group for p in o.data.polygons)
        uv_area = 0.0
        for o in group:
            uvl = o.data.uv_layers.active.data
            for p in o.data.polygons:
                pts = [uvl[i].uv for i in p.loop_indices]
                a = 0.0
                for i in range(len(pts)):
                    x0, y0 = pts[i]
                    x1, y1 = pts[(i + 1) % len(pts)]
                    a += x0 * y1 - x1 * y0
                uv_area += abs(a) / 2
        report.setdefault('atlas', {})[atlas] = {'surface_m2': round(area3d, 2), 'uv_coverage': round(uv_area, 3),
                                                  'texels_per_m': round(TEX * math.sqrt(uv_area / area3d), 1)}
    # LOD1: drop the small parts, then collapse to about 40 % (UVs carry over, same atlas)
    dg = bpy.context.evaluated_depsgraph_get()
    lod_total = 0
    for o in objs:
        bm = bmesh.new()
        bm.from_mesh(o.data)
        lay = bm.faces.layers.int.get('lod_drop')
        drop = [f for f in bm.faces if lay is not None and f[lay]]
        bmesh.ops.delete(bm, geom=drop, context='FACES')
        loose = [v for v in bm.verts if not v.link_faces]
        bmesh.ops.delete(bm, geom=loose, context='VERTS')
        me1 = bpy.data.meshes.new(o.name + '_LOD1')
        bm.to_mesh(me1)
        bm.free()
        for m in o.data.materials:
            me1.materials.append(m)
        ob1 = bpy.data.objects.new(o.name + '_LOD1', me1)
        bpy.context.scene.collection.objects.link(ob1)
        ob1.location = o.location
        ob1['level'] = o['level']
        ob1['atlas'] = o['atlas']
        t0, t1 = report['parts'][o.name]['triangles_lod0'], tris(me1)
        ratio = LOD1_TARGET * t0 / max(1, t1)
        if ratio < 1.0:
            mod = ob1.modifiers.new('lod', 'DECIMATE')
            mod.decimate_type = 'COLLAPSE'
            mod.ratio = ratio
            mod.use_collapse_triangulate = True
            dg = bpy.context.evaluated_depsgraph_get()
            me2 = bpy.data.meshes.new_from_object(ob1.evaluated_get(dg))
            ob1.modifiers.remove(mod)
            old = ob1.data
            ob1.data = me2
            me2.name = o.name + '_LOD1'
            bpy.data.meshes.remove(old)
        clean_degenerate(ob1.data)
        t1 = tris(ob1.data)
        lod_total += t1
        report['parts'][o.name]['triangles_lod1'] = t1
        ob1.hide_render = True
    report['triangles_lod1_total'] = lod_total
    report['lod1_fraction'] = round(lod_total / total, 3)
    SRC_BLEND.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(SRC_BLEND))
    write_json(OUT / 'reports/build.json', report)
    print('ANYDISH BUILD', json.dumps({k: report[k] for k in ('triangles_lod0_total', 'triangles_lod1_total', 'lod1_fraction')}),
          'sweep hits', len(report['sweep']['hits']))


def contract():
    s = 1.0 / 0.85
    return {
        'units': 'metres, Blender Z up, +Y north (dish faces +Y at az 0); FBX axis_forward -Y, axis_up Z; UE cm (x,-y,z)*100',
        'pivots_m': {'base': [0, 0, 0], 'azimuth': [0, 0, G.H_AZ], 'elevation': [0, 0, G.H_EL]},
        'azimuth_rotation': 'Rz(-az) about the base origin vertical (three: Ry(-az))',
        'elevation_rotation': 'Rx(-(90-el)) about the elevation origin (three: Rx(-(90-el))); rest pose el 90 opens +Z',
        'dish': {'diameter_m': 2 * G.DISH_R, 'focal_m': G.FOCAL, 'vertex_over_axle_m': G.VERTEX,
                 'rim_centre_over_axle_m': round(G.RIM_Z, 4), 'beacon_over_axle_m': G.BEACON_Z},
        'elevation_range_deg': list(G.EL_RANGE),
        'game_rig_root_units': {
            'note': 'AS47Web::FDishRig for s47.look.AnyDish 1 (MeshScale 1/0.85 makes a scale-0.85 dish 4.0 m)',
            'MeshScale': s, 'AzY': G.H_AZ * s, 'ElRise': (G.H_EL - G.H_AZ) * s,
            'Beacon': G.BEACON_Z * s, 'Bowl': G.RIM_Z * s, 'Radius': G.DISH_R * s, 'FootHalf': 0.85 * s},
        'legacy_rig_root_units': {'MeshScale': 1, 'AzY': 7.8, 'ElRise': 4.6, 'Beacon': 9.2, 'Bowl': 1.1 + 81 / 28.8, 'Radius': 9},
    }


# ------------------------------------------------------------------ bake + export
def new_image(name, colorspace):
    img = bpy.data.images.new(name, TEX, TEX, alpha=False, float_buffer=False)
    img.colorspace_settings.name = colorspace
    return img


def stage_bake():
    bpy.ops.wm.open_mainfile(filepath=str(SRC_BLEND))
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.render.bake.margin = 8
    sc.render.bake.margin_type = 'EXTEND'
    sc.render.bake.use_clear = True
    texdir = OUT / 'textures'
    texdir.mkdir(parents=True, exist_ok=True)
    report = {}
    baked = {}
    for atlas in ('Dish', 'Mech'):
        group = [bpy.data.objects[n] for n in PARTS if ATLAS[n] == atlas]
        mats = {m for o in group for m in o.data.materials}
        imgs = {}
        for what, cs, kind in (('BC', 'sRGB', 'color'), ('R', 'Non-Color', 'rough'), ('N', 'Non-Color', 'bsdf')):
            img = new_image('T_AnyDish_%s_%s' % (atlas, what), cs)
            for m in mats:
                L.route(m, kind)
                nt = m.node_tree
                node = nt.nodes.get('BAKE_TARGET') or nt.nodes.new('ShaderNodeTexImage')
                node.name = 'BAKE_TARGET'
                node.image = img
                nt.nodes.active = node
            select_only(group)
            sc.cycles.samples = 16 if kind != 'bsdf' else 8
            if kind == 'bsdf':
                sc.render.bake.normal_space = 'TANGENT'
                sc.render.bake.normal_g = 'POS_Y'
                bpy.ops.object.bake(type='NORMAL')
            else:
                bpy.ops.object.bake(type='EMIT')
            path = texdir / (img.name + '.png')
            img.filepath_raw = str(path)
            img.file_format = 'PNG'
            img.save()
            imgs[what] = img
            print('ANYDISH BAKED', img.name)
        # DirectX normal for Unreal (the radio array importer keeps flip_green_channel off)
        import numpy as np
        px = np.empty(TEX * TEX * 4, dtype=np.float32)
        imgs['N'].pixels.foreach_get(px)
        px[1::4] = 1.0 - px[1::4]
        dx = new_image('T_AnyDish_%s_N_DX' % atlas, 'Non-Color')
        dx.pixels.foreach_set(px)
        dx.filepath_raw = str(texdir / (dx.name + '.png'))
        dx.file_format = 'PNG'
        dx.save()
        baked[atlas] = imgs
        report[atlas] = {k: str(texdir / (v.name + '.png')) for k, v in imgs.items()}
        report[atlas]['N_DX'] = str(texdir / (dx.name + '.png'))
    for m in {m for n in PARTS for m in bpy.data.objects[n].data.materials}:
        L.route(m, 'bsdf')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'blend/anydish_looks.blend'))
    # one baked material per atlas replaces the looks on LOD0 and LOD1
    final = {}
    for atlas, imgs in baked.items():
        m = bpy.data.materials.new('M_AnyDish_' + atlas)
        m.use_nodes = True
        nt = m.node_tree
        bsdf = nt.nodes['Principled BSDF']
        def tex(img, cs):
            t = nt.nodes.new('ShaderNodeTexImage')
            t.image = bpy.data.images.load(str(texdir / (img.name + '.png')), check_existing=True)
            t.image.colorspace_settings.name = cs
            return t
        nt.links.new(tex(imgs['BC'], 'sRGB').outputs['Color'], bsdf.inputs['Base Color'])
        nt.links.new(tex(imgs['R'], 'Non-Color').outputs['Color'], bsdf.inputs['Roughness'])
        nm = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(tex(imgs['N'], 'Non-Color').outputs['Color'], nm.inputs['Color'])
        nt.links.new(nm.outputs['Normal'], bsdf.inputs['Normal'])
        bsdf.inputs['Metallic'].default_value = 0.0
        final[atlas] = m
    for n in PARTS:
        for ob in (bpy.data.objects[n], bpy.data.objects[n + '_LOD1']):
            me = ob.data
            me.materials.clear()
            me.materials.append(final[ATLAS[n]])
            for p in me.polygons:
                p.material_index = 0
            if 'lod_drop' in me.attributes:
                me.attributes.remove(me.attributes['lod_drop'])
    for img in list(bpy.data.images):
        if img.name.startswith('T_AnyDish_') and not img.filepath:
            bpy.data.images.remove(img)
    bpy.ops.wm.save_as_mainfile(filepath=str(BAKED_BLEND))
    export(report)


def stage_export():
    """Re-export from the baked file (no bake): clean the meshes, write the FBX and the manifest again."""
    bpy.ops.wm.open_mainfile(filepath=str(BAKED_BLEND))
    old = json.loads((OUT / 'exports/manifest.json').read_text())
    export(old['textures'])
    bpy.ops.wm.save_as_mainfile(filepath=str(BAKED_BLEND))


def export(bake_report):
    for n in PARTS:
        for name in (n, n + '_LOD1'):
            clean_degenerate(bpy.data.objects[name].data)
    exp = OUT / 'exports'
    exp.mkdir(parents=True, exist_ok=True)
    manifest = {'contract': contract(), 'meshes': {}, 'textures': bake_report,
                'materials': {'M_AnyDish_Dish': 'T_AnyDish_Dish_{BC,R,N_DX}', 'M_AnyDish_Mech': 'T_AnyDish_Mech_{BC,R,N_DX}'}}
    for n in PARTS:
        for name in (n, n + '_LOD1'):
            ob = bpy.data.objects[name]
            keep = ob.location.copy()
            ob.location = (0, 0, 0)
            ob.hide_render = False
            select_only([ob])
            bpy.ops.export_scene.fbx(filepath=str(exp / (name + '.fbx')), **FBX)
            me = ob.data
            mins = [min(v.co[i] for v in me.vertices) for i in range(3)]
            maxs = [max(v.co[i] for v in me.vertices) for i in range(3)]
            manifest['meshes'][name] = {'triangles': tris(me), 'vertices': len(me.vertices),
                                        'materials': [m.name for m in me.materials],
                                        'uv_layers': [u.name for u in me.uv_layers],
                                        'bounds_local_m': [[round(x, 5) for x in mins], [round(x, 5) for x in maxs]],
                                        'pivot_in_assembly_m': list(keep), 'level': G.LEVELS[n], 'fbx': name + '.fbx'}
            ob.location = keep
    write_json(exp / 'manifest.json', manifest)
    print('ANYDISH EXPORT', len(manifest['meshes']), 'fbx')


# ------------------------------------------------------------------ render
def studio(sc, ortho=None):
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 64
    sc.cycles.use_denoising = True
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Base Contrast' if 'AgX - Base Contrast' in [i.identifier for i in sc.view_settings.bl_rna.properties['look'].enum_items] else 'None'
    w = bpy.data.worlds.new('studio')
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputWorld')
    lit = nt.nodes.new('ShaderNodeBackground')
    lit.inputs['Color'].default_value = (0.55, 0.55, 0.56, 1)
    lit.inputs['Strength'].default_value = 1.0
    bg = nt.nodes.new('ShaderNodeBackground')
    bg.inputs['Color'].default_value = (0.205, 0.205, 0.205, 1)   # the sheets' mid grey
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs[0])
    nt.links.new(lit.outputs[0], mix.inputs[1])
    nt.links.new(bg.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    sun = bpy.data.lights.new('key', 'SUN')
    sun.energy = 2.2
    sun.angle = math.radians(8)
    so = bpy.data.objects.new('key', sun)
    so.rotation_euler = (math.radians(50), 0, math.radians(-35))
    sc.collection.objects.link(so)


def camera(sc, loc, target, ortho=None, lens=50):
    cam = bpy.data.cameras.new('cam')
    if ortho:
        cam.type = 'ORTHO'
        cam.ortho_scale = ortho
    else:
        cam.lens = lens
    co = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co)
    co.location = loc
    d = Vector(target) - Vector(loc)
    co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    sc.camera = co
    return co


def pose_objects(az, el, suffix=''):
    b, a, e = G.pose(az, el)
    for n, m in zip(PARTS, (b, a, e, e)):
        ob = bpy.data.objects[n + suffix]
        ob.matrix_world = m
        ob.hide_render = False


def side_by_side(ref_crop, render_path, out_path, height=900):
    """Sheet panel (left) and our render (right) in one PNG, both scaled to one height."""
    import numpy as np
    ref = bpy.data.images.load(str(REF / 'turn.png'))
    W, H = ref.size
    full = np.empty(W * H * 4, dtype=np.float32)
    ref.pixels.foreach_get(full)
    full = full.reshape(H, W, 4)
    x0, y0, x1, y1 = ref_crop                      # in image pixels from the top-left
    crop = full[H - y1:H - y0, x0:x1].copy()
    ch, cw = crop.shape[:2]
    tmp = bpy.data.images.new('crop', cw, ch, alpha=True)
    tmp.pixels.foreach_set(crop.ravel())
    tmp.scale(int(cw * height / ch), height)
    cw2 = tmp.size[0]
    cropped = np.empty(cw2 * height * 4, dtype=np.float32)
    tmp.pixels.foreach_get(cropped)
    cropped = cropped.reshape(height, cw2, 4)
    ren = bpy.data.images.load(str(render_path))
    rw, rh = ren.size
    ren.scale(int(rw * height / rh), height)
    rw2 = ren.size[0]
    rp = np.empty(rw2 * height * 4, dtype=np.float32)
    ren.pixels.foreach_get(rp)
    rp = rp.reshape(height, rw2, 4)
    gap = np.full((height, 12, 4), 1.0, dtype=np.float32)
    comp = np.concatenate([cropped, gap, rp], axis=1)
    out = bpy.data.images.new('compare', comp.shape[1], height, alpha=True)
    # the render is in display space already (saved PNG); keep both as stored bytes
    out.colorspace_settings.name = 'sRGB'
    out.pixels.foreach_set(comp.ravel())
    out.filepath_raw = str(out_path)
    out.file_format = 'PNG'
    out.save()
    return comp.shape[1], height


def stage_render():
    bpy.ops.wm.open_mainfile(filepath=str(BAKED_BLEND))
    sc = bpy.context.scene
    for o in list(sc.objects):
        if o.type != 'MESH':
            bpy.data.objects.remove(o)
    studio(sc)
    rd = OUT / 'renders'
    rd.mkdir(parents=True, exist_ok=True)
    sc.render.resolution_percentage = 100
    for n in PARTS:
        bpy.data.objects[n + '_LOD1'].hide_render = True
    shots = {
        # sheet 3/4: rear three-quarter, dish up at about 60 degrees
        '34': dict(az=0, el=58, loc=(-5.9, -7.1, 3.5), target=(0, 0.4, 2.15), lens=50, res=(900, 900), crop=(1040, 470, 1536, 950)),
        # sheet LEFT: the dish's side, boresight to image right
        'left': dict(az=0, el=60, loc=(9.0, 0.6, 2.3), target=(0, 0.6, 2.3), ortho=5.7, res=(900, 900), crop=(560, 0, 1000, 470)),
        # game distance at eye height, the dish at the export's resting pose
        'eye': dict(az=26, el=32, loc=(5.5, -9.5, 1.6), target=(0, 0, 2.1), lens=40, res=(1200, 800), crop=None),
    }
    made = {}
    for key, s in shots.items():
        pose_objects(s['az'], s['el'])
        for o in list(sc.objects):
            if o.type == 'CAMERA':
                bpy.data.objects.remove(o)
        camera(sc, s['loc'], s['target'], s.get('ortho'), s.get('lens', 50))
        sc.render.resolution_x, sc.render.resolution_y = s['res']
        path = rd / ('render_%s.png' % key)
        sc.render.filepath = str(path)
        sc.render.image_settings.file_format = 'PNG'
        bpy.ops.render.render(write_still=True)
        made[key] = str(path)
        if s['crop']:
            comp = rd / ('compare_%s.png' % key)
            side_by_side(s['crop'], path, comp)
            made['compare_' + key] = str(comp)
    # LOD0 beside LOD1 (same atlas), at the eye shot
    for n in PARTS:
        bpy.data.objects[n].hide_render = True
    pose_objects(26, 32, '_LOD1')
    sc.render.filepath = str(rd / 'render_eye_lod1.png')
    bpy.ops.render.render(write_still=True)
    made['eye_lod1'] = str(rd / 'render_eye_lod1.png')
    write_json(OUT / 'reports/render.json', made)
    stage_previews()
    print('ANYDISH RENDER', json.dumps(made))


def stage_previews():
    """Small previews for Git: our renders only (the reference sheets stay out of Git; the
    side-by-side comparisons stay in renders/)."""
    PREVIEW.mkdir(parents=True, exist_ok=True)
    for key, w in (('34', 460), ('left', 460), ('eye', 520)):
        img = bpy.data.images.load(str(OUT / 'renders' / ('render_%s.png' % key)))
        img.scale(w, int(img.size[1] * w / img.size[0]))
        img.filepath_raw = str(PREVIEW / ('anydish_%s.png' % key))
        img.file_format = 'PNG'
        bpy.context.scene.render.image_settings.compression = 100
        img.save()
    print('ANYDISH PREVIEWS', sorted(p.name for p in PREVIEW.glob('*.png')))


# ------------------------------------------------------------------ verify (FBX read-back)
def stage_verify():
    manifest = json.loads((OUT / 'exports/manifest.json').read_text())
    result = {'checks': [], 'meshes': {}}

    def check(name, ok, detail=None):
        result['checks'].append({'name': name, 'pass': bool(ok), 'detail': detail})

    for name, row in manifest['meshes'].items():
        clean_scene()
        bpy.ops.import_scene.fbx(filepath=str(OUT / 'exports' / row['fbx']))
        meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
        check(name + ' one mesh', len(meshes) == 1, len(meshes))
        ob = meshes[0]
        ws = [ob.matrix_world @ v.co for v in ob.data.vertices]
        mins = [min(v[i] for v in ws) for i in range(3)]
        maxs = [max(v[i] for v in ws) for i in range(3)]
        t = tris(ob.data)
        got = {'triangles': t, 'bounds_m': [[round(x, 4) for x in mins], [round(x, 4) for x in maxs]],
               'materials': [m.name for m in ob.data.materials], 'uv_layers': [u.name for u in ob.data.uv_layers],
               'object_scale': list(ob.scale), 'object_location': list(ob.location)}
        result['meshes'][name] = got
        check(name + ' triangles', t == row['triangles'], [t, row['triangles']])
        err = max(abs(a - b) for a, b in zip(mins + maxs, row['bounds_local_m'][0] + row['bounds_local_m'][1]))
        check(name + ' bounds within 1 mm', err < 0.001, round(err, 6))
        check(name + ' one material slot', len(got['materials']) == 1 and got['materials'][0].startswith(row['materials'][0]), got['materials'])
        check(name + ' UV map', len(got['uv_layers']) >= 1, got['uv_layers'])
    m = result['meshes']
    # asymmetric markers: what has to be where for the game's rotations to be right
    check('dish opens +Z at rest: lamp is the top', abs(m['SM_AnyDish_Dish']['bounds_m'][1][2] - 2.474) < 0.003, m['SM_AnyDish_Dish']['bounds_m'][1][2])
    check('elevation motor on +X (east)', m['SM_AnyDish_Azimuth']['bounds_m'][1][0] > 1.8, m['SM_AnyDish_Azimuth']['bounds_m'][1][0])
    check('ladder cage on -Y (back)', m['SM_AnyDish_Azimuth']['bounds_m'][0][1] < -0.7, m['SM_AnyDish_Azimuth']['bounds_m'][0][1])
    check('reflector 4 m across', abs(m['SM_AnyDish_Dish']['bounds_m'][1][0] - m['SM_AnyDish_Dish']['bounds_m'][0][0] - 4.09) < 0.03,
          m['SM_AnyDish_Dish']['bounds_m'])
    check('base foot on the ground, conduit 0.2 m into it', abs(m['SM_AnyDish_Base']['bounds_m'][0][2] + 0.20) < 0.01, m['SM_AnyDish_Base']['bounds_m'][0][2])
    tot0 = sum(m[n]['triangles'] for n in PARTS)
    tot1 = sum(m[n + '_LOD1']['triangles'] for n in PARTS)
    result['triangles'] = {'lod0': tot0, 'lod1': tot1, 'lod1_fraction': round(tot1 / tot0, 3)}
    check('under 12k triangles per dish', tot0 < TRI_BUDGET, tot0)
    check('LOD1 about 40 %', 0.30 <= tot1 / tot0 <= 0.50, round(tot1 / tot0, 3))
    result['status'] = 'PASS' if all(c['pass'] for c in result['checks']) else 'FAIL'
    write_json(OUT / 'reports/readback.json', result)
    print('ANYDISH VERIFY', result['status'], json.dumps(result['triangles']))
    for c in result['checks']:
        if not c['pass']:
            print('  FAIL', c['name'], c['detail'])


if __name__ == '__main__':
    stages = {'build': stage_build, 'bake': stage_bake, 'export': stage_export, 'render': stage_render, 'previews': stage_previews,
              'verify': stage_verify}
    for st in args().split('+'):   # e.g. bake+render: one queued Blender run
        stages[st]()
