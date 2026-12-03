"""SHADE-NEW-20261203: Tom's V2 Shadow Man (Tripo H3.1, ~1.89M tris, three 4K maps) as a static game mesh.

Blender, background, CPU only, no render:

    blender -b -t 4 --python-exit-code 1 --python prepare.py -- [--source GLB] [--out DIR] [--tris 35000] [--height 1.96] [--uv bake|keep]

What it does, in the frame of Tools/triponpcs/prepare.py (the old SM_Tripo_shadow_man's recipe):
  * imports the GLB, joins its meshes, turns him to face Blender -Y (found from the toes, logged; --yaw overrides), scales him to
    --height metres, pivot on the floor under the pelvis (x/y of the hip band, z = lowest point);
  * collapse-decimates a copy to about --tris triangles with a protect group (hands and fingers, face and eye sockets fully, the rest
    of the head half) and checks afterwards that the protected parts really kept more of their density than the body (else redoes it
    with the group inverted: the weight sense of Decimate is measured, not assumed);
  * --uv bake (default): new UVs on the low, Cycles CPU bakes from the high: base colour (emission of the source atlas, exact) and a
    DirectX tangent normal (NEG_Y), both 2K. --uv keep: the decimated source UVs with the source maps scaled to 2K (green flipped);
  * exports FBX with the measured TripoNPC recipe (forward -Y, Z up, FBX_SCALE_UNITS: UE cm, figure faces UE +Y like the old one),
    a GLB for viewing, the .blend, and manifest.json (tris, bounds, texture sizes, the material row the importer reads).

Nothing of this goes into Git: the source is Tom's paid Tripo model, the output stays in the scratch/private folder.
"""
from pathlib import Path
import argparse
import json
import math
import sys
import time

import bpy
import numpy as np
from mathutils import Matrix, Vector

DEFAULT_SOURCE = Path.home() / 'SIGNAL-47/Docs/Design/World/ShadowMan/S47_Shadow_Man_H31_V2.glb'
DEFAULT_OUT = Path.home() / 'scratch-bm/shade-new-20261203'
NAME = 'SM_Tripo_shadow_man_v2'
MATERIAL = 'M_Tripo_shadow_man_v2'
# Matte charcoal: the importer multiplies the baked atlas by this tint so that the atlas' mean lands here (linear albedo).
CHARCOAL_LINEAR = .012
# Decimation: the protect weight (hands, face; half on the head) and how far off the target the count may land.
PROTECT_WEIGHT = .5
HAND_SHARE = .115
TOLERANCE = .15
GAIN = 1.8


def log(*parts):
    print('SHADE NEW', *parts, flush=True)


def args():
    p = argparse.ArgumentParser()
    p.add_argument('--source', default=str(DEFAULT_SOURCE))
    p.add_argument('--out', default=str(DEFAULT_OUT))
    p.add_argument('--tris', type=int, default=35000)
    # The old SM_Tripo_shadow_man is 1.96 m (triponpcs/roles.json and its manifest's bounds); the game's framing (beam_figure,
    # horizon_figure, shadeglow, the eye line) is set to it, so the new one stands as tall. (S47TripoNew's 2.45 is the Bigfoot's own.)
    p.add_argument('--height', type=float, default=1.96, help='metres, crown to sole')
    p.add_argument('--size', type=int, default=2048)
    p.add_argument('--uv', choices=('bake', 'keep'), default='bake')
    p.add_argument('--yaw', type=float, default=None, help='degrees about Z instead of the toe-found facing')
    p.add_argument('--protect', type=float, default=1., help='Decimate vertex_group_factor in the second stage (mild)')
    p.add_argument('--stage', type=int, default=120000, help='triangles after the first, even collapse')
    p.add_argument('--hand-margin', type=float, default=.04, help='metres outside the legs\' width that count as hand')
    p.add_argument('--threads', type=int, default=4)
    return p.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])


def mesh_points(obj):
    co = np.empty(len(obj.data.vertices) * 3, dtype=np.float64)
    obj.data.vertices.foreach_get('co', co)
    return co.reshape(-1, 3)


def tri_count(obj):
    return sum(len(p.vertices) - 2 for p in obj.data.polygons)


def import_source(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1
    # merge_vertices: glTF splits vertices at every UV seam; left split, the collapse opens hairline cracks along them (06:31 preview:
    # lines over the wrist and the brow). UVs stay per loop, so --uv keep is unaffected.
    bpy.ops.import_scene.gltf(filepath=str(path), merge_vertices=True)
    meshes = [o for o in scene.objects if o.type == 'MESH']
    if not meshes:
        raise RuntimeError('no mesh in ' + str(path))
    graph = bpy.context.evaluated_depsgraph_get()
    baked = []
    for obj in meshes:
        data = bpy.data.meshes.new_from_object(obj.evaluated_get(graph), preserve_all_data_layers=True, depsgraph=graph)
        data.transform(obj.matrix_world)
        new = bpy.data.objects.new('High', data)
        scene.collection.objects.link(new)
        baked.append(new)
    for obj in list(scene.objects):
        if obj not in baked:
            bpy.data.objects.remove(obj, do_unlink=True)
    bpy.ops.object.select_all(action='DESELECT')
    for obj in baked:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = baked[0]
    if len(baked) > 1:
        bpy.ops.object.join()
    high = bpy.context.view_layer.objects.active
    high.name = 'High'
    if not high.data.uv_layers:
        raise RuntimeError('source has no UVs')
    return high


def facing(points, override):
    """Rotation about Z that turns him to face -Y. The toes stick out in front of the ankles: the sole band's centre against the shins'."""
    if override is not None:
        return Matrix.Rotation(math.radians(override), 4, 'Z'), 'override %.1f deg' % override
    z0, z1 = points[:, 2].min(), points[:, 2].max()
    h = z1 - z0
    sole = points[points[:, 2] < z0 + .025 * h]
    shin = points[(points[:, 2] > z0 + .09 * h) & (points[:, 2] < z0 + .2 * h)]
    d = sole[:, :2].mean(axis=0) - shin[:, :2].mean(axis=0)
    if np.hypot(*d) < .004 * h:
        return Matrix.Identity(4), 'toes unclear (%.3f m): glTF front kept' % np.hypot(*d)
    angle = math.atan2(d[1], d[0])
    # Turn the toe direction onto -Y (-90 degrees); snap to the quarter turn, Tripo exports face an axis.
    turn = -math.pi / 2 - angle
    snapped = round(turn / (math.pi / 2)) * (math.pi / 2)
    return Matrix.Rotation(snapped, 4, 'Z'), 'toes %.0f deg, turned %.0f deg (unsnapped %.1f)' % (math.degrees(angle), math.degrees(snapped), math.degrees(turn))


def normalise(high, height, yaw):
    pts = mesh_points(high)
    rot, method = facing(pts, yaw)
    high.data.transform(rot)
    pts = mesh_points(high)
    z0, z1 = pts[:, 2].min(), pts[:, 2].max()
    factor = height / (z1 - z0)
    hips = pts[(pts[:, 2] > z0 + .47 * (z1 - z0)) & (pts[:, 2] < z0 + .55 * (z1 - z0))]
    # the hip band also cuts the arms in an A-pose: keep the middle third of its width
    cx = np.median(hips[:, 0])
    core = hips[np.abs(hips[:, 0] - cx) < np.percentile(np.abs(hips[:, 0] - cx), 33)]
    centre = Vector((core[:, 0].mean(), core[:, 1].mean(), z0))
    high.data.transform(Matrix.Scale(factor, 4) @ Matrix.Translation(-centre))
    high.data.update()
    log('facing', method, 'scale %.4f' % factor)
    return method, factor


def protect_group(obj, height, margin):
    """Partial weights on what must keep more of its density: the hands below the wrists (fingers) and the face with its eye sockets
    and smile .5, the rest of the head .25. A weight lowers the local reduction; it never exempts a part (6:28 run: full weights on
    the arms held 360k of 362k triangles back)."""
    pts = mesh_points(obj)
    z = pts[:, 2]
    legs = pts[(z > .15 * height) & (z < .30 * height)]
    leg_half = np.percentile(np.abs(legs[:, 0]), 98)
    arm = (z > .25 * height) & (z < .62 * height) & (np.abs(pts[:, 0]) > leg_half * 1.35 + margin)
    hand = np.zeros(len(pts), dtype=bool)
    tips = {}
    for side in (-1, 1):
        mine = arm & (np.sign(pts[:, 0]) == side)
        if not mine.any():
            continue
        tip = z[mine].min()
        # the hand, fingertip to wrist, is about a tenth of the height (a bit more for his long fingers)
        hand |= mine & (z < tip + HAND_SHARE * height)
        tips[side] = float(tip)
    head = z > .86 * height
    head_y = np.median(pts[head, 1]) if head.any() else 0.
    face = head & (pts[:, 1] < head_y)
    weight = np.where(hand | face, PROTECT_WEIGHT, np.where(head, PROTECT_WEIGHT / 2, 0.))
    group = obj.vertex_groups.new(name='Protect')
    for value in (PROTECT_WEIGHT, PROTECT_WEIGHT / 2):
        idx = np.nonzero(weight == value)[0].tolist()
        if idx:
            group.add(idx, value, 'REPLACE')
    log('protect: hands %d, face %d, head %d of %d vertices (legs half-width %.3f m, fingertips z %s)'
        % (hand.sum(), face.sum(), head.sum(), len(pts), leg_half, {k: round(v, 3) for k, v in tips.items()}))
    return {'hand_vertices': int(hand.sum()), 'face_vertices': int(face.sum()), 'head_vertices': int(head.sum()),
            'vertices': int(len(pts)), 'legs_half_width_m': float(leg_half), 'fingertips_z_m': tips, 'weight': PROTECT_WEIGHT}


def weights_of(obj):
    group = obj.vertex_groups.get('Protect')
    w = np.zeros(len(obj.data.vertices))
    if group is None:
        return w
    for v in obj.data.vertices:
        for g in v.groups:
            if g.group == group.index:
                w[v.index] = g.weight
    return w


def protected_tris(obj):
    w = weights_of(obj)
    return sum(len(p.vertices) - 2 for p in obj.data.polygons if all(w[i] >= PROTECT_WEIGHT * .9 for i in p.vertices))


def decimate(source, target, factor, invert, name='Low'):
    scene = bpy.context.scene
    work = source.copy()
    work.data = source.data.copy()
    scene.collection.objects.link(work)
    mod = work.modifiers.new('Collapse', 'DECIMATE')
    mod.decimate_type = 'COLLAPSE'
    mod.ratio = min(1., target / tri_count(source))
    mod.use_collapse_triangulate = True
    if factor > 0:
        mod.vertex_group = 'Protect'
        mod.vertex_group_factor = factor
        mod.invert_vertex_group = invert
    graph = bpy.context.evaluated_depsgraph_get()
    data = bpy.data.meshes.new_from_object(work.evaluated_get(graph), preserve_all_data_layers=True, depsgraph=graph)
    old = work.data
    work.modifiers.clear()
    work.data = data
    bpy.data.meshes.remove(old)
    work.name = name
    return work


def decimate_checked(high, target, factor, stage):
    """Two stages: everything collapsed evenly to `stage` triangles, then to `target` with the protect weights. The weight factor is
    searched so that the protected parts keep about GAIN times the body's share of their triangles (06:30 run: factor 1 kept them
    whole, 62 percent of the mesh). The weight sense is measured, not assumed; the count is corrected until within 3 percent."""
    started = time.time()
    mid = decimate(high, stage, 0, False, 'Mid')
    mid_all, mid_keep = tri_count(mid), protected_tris(mid)
    log('stage 1: %d tris evenly, protected %d' % (mid_all, mid_keep))
    tries = []
    low = None

    def attempt(f, invert):
        nonlocal low
        want = target
        for _ in range(6):
            if low:
                bpy.data.objects.remove(low, do_unlink=True)
            low = decimate(mid, want, f, invert)
            all_, keep = tri_count(low), protected_tris(low)
            gain = (keep / max(1, mid_keep)) / (all_ / mid_all)
            tries.append({'invert_vertex_group': invert, 'factor': round(f, 4), 'asked': int(want), 'tris': all_, 'protected_tris': keep,
                          'protected_share': round(keep / all_, 3), 'protected_gain': round(gain, 2)})
            log('stage 2 invert=%s factor %.4f asked %d: %d tris, protected %d (%.1f%%, gain %.2f)' % (invert, f, want, all_, keep, 100 * keep / all_, gain))
            if abs(all_ - target) <= .03 * target:
                break
            want = max(1000, want * target / all_)
        return gain

    invert = True
    if attempt(factor, invert) < 1.05:
        invert = False
        attempt(factor, invert)
    # bisect the factor (log scale) towards GAIN
    lo, hi = 0., factor
    gain = tries[-1]['protected_gain']
    if gain > GAIN * 1.15:
        lo = factor * 1e-6  # the weight bites hard: on the merged mesh 0.001 still gave a gain of 2.1
        for _ in range(8):
            f = math.sqrt(lo * hi)
            gain = attempt(f, invert)
            if abs(gain - GAIN) <= .15 * GAIN:
                break
            if gain > GAIN:
                hi = f
            else:
                lo = f
    final = tries[-1]
    final['chosen'] = True
    if abs(final['tris'] - target) > TOLERANCE * target:
        raise SystemExit('decimation landed at %d triangles, more than %d%% off %d' % (final['tris'], round(TOLERANCE * 100), target))
    bpy.data.objects.remove(mid, do_unlink=True)
    tri = low.modifiers.new('Tri', 'TRIANGULATE')
    graph = bpy.context.evaluated_depsgraph_get()
    data = bpy.data.meshes.new_from_object(low.evaluated_get(graph), preserve_all_data_layers=True, depsgraph=graph)
    low.modifiers.remove(tri)
    old, low.data = low.data, data
    bpy.data.meshes.remove(old)
    for p in low.data.polygons:
        p.use_smooth = True
    return low, {'stage1_tris': mid_all, 'tries': tries, 'chosen_invert': final['invert_vertex_group'],
                 'protected_share': final['protected_share'], 'protected_gain': final['protected_gain'], 'seconds': round(time.time() - started)}


def restore_height(low, height):
    """Collapse pulls the crown and the soles in a few millimetres: back to the exact height, soles on z=0, the pivot kept."""
    pts = mesh_points(low)
    z0, z1 = pts[:, 2].min(), pts[:, 2].max()
    factor = height / (z1 - z0)
    low.data.transform(Matrix.Scale(factor, 4) @ Matrix.Translation(Vector((0, 0, -z0))))
    low.data.update()
    return float(factor)


def source_images(high):
    """The source material's base colour and normal images, found by following the Principled inputs."""
    found = {}
    for slot in high.material_slots:
        mat = slot.material
        if not mat or not mat.use_nodes:
            continue
        for node in mat.node_tree.nodes:
            if node.type != 'BSDF_PRINCIPLED':
                continue
            for name, role in (('Base Color', 'base_color'), ('Normal', 'normal')):
                stack = [link.from_node for link in node.inputs[name].links]
                while stack:
                    n = stack.pop()
                    if n.type == 'TEX_IMAGE' and n.image:
                        found.setdefault(role, n.image)
                        break
                    stack.extend(link.from_node for i in n.inputs for link in i.links)
    if 'base_color' not in found:
        raise RuntimeError('no base colour image in the source material')
    return found


def new_target(name, size, colour):
    image = bpy.data.images.new(name, size, size, alpha=True, float_buffer=False)
    image.colorspace_settings.name = 'sRGB' if colour else 'Non-Color'
    image.generated_color = (0, 0, 0, 0)
    return image


def low_material(low, image):
    mat = bpy.data.materials.new(MATERIAL)
    mat.use_nodes = True
    node = mat.node_tree.nodes.new('ShaderNodeTexImage')
    node.image = image
    mat.node_tree.nodes.active = node
    low.data.materials.clear()
    low.data.materials.append(mat)
    return mat, node


def unwrap(low):
    bpy.ops.object.select_all(action='DESELECT')
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    while low.data.uv_layers:
        low.data.uv_layers.remove(low.data.uv_layers[0])
    low.data.uv_layers.new(name='S47_Atlas')
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=.004, area_weight=0., correct_aspect=True, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode='OBJECT')


def bake(high, low, size, out, threads):
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 1
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = threads
    if not scene.world:
        scene.world = bpy.data.worlds.new('Bake')
    bake = scene.render.bake
    bake.use_selected_to_active = True
    bake.use_cage = False
    bake.cage_extrusion = .015
    bake.max_ray_distance = .04
    bake.margin = 8
    bake.margin_type = 'EXTEND'
    bake.normal_space = 'TANGENT'
    bake.normal_r, bake.normal_g, bake.normal_b = 'POS_X', 'NEG_Y', 'POS_Z'  # DirectX, as the importer expects (flip_green_channel False)
    images = {'normal': new_target('normal', size, False), 'base_color': new_target('base_color', size, True)}
    mat, node = low_material(low, images['normal'])
    bpy.ops.object.select_all(action='DESELECT')
    high.select_set(True)
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    timings = {}
    # Normal first, with the source materials as they are (their own normal map is part of the high's shading normal).
    t = time.time()
    bpy.ops.object.bake(type='NORMAL')
    timings['normal_s'] = round(time.time() - t)
    # Base colour: the source atlas as emission on the high, so that nothing but the texture comes across.
    src = source_images(high)['base_color']
    for slot in high.material_slots:
        tree = slot.material.node_tree
        tex = tree.nodes.new('ShaderNodeTexImage')
        tex.image = src
        uv = tree.nodes.new('ShaderNodeUVMap')
        uv.uv_map = high.data.uv_layers.active.name
        tree.links.new(uv.outputs['UV'], tex.inputs['Vector'])
        em = tree.nodes.new('ShaderNodeEmission')
        tree.links.new(tex.outputs['Color'], em.inputs['Color'])
        output = next(n for n in tree.nodes if n.type == 'OUTPUT_MATERIAL' and n.is_active_output)
        tree.links.new(em.outputs['Emission'], output.inputs['Surface'])
    node.image = images['base_color']
    t = time.time()
    bpy.ops.object.bake(type='EMIT')
    timings['base_color_s'] = round(time.time() - t)
    files = {}
    for role, image in images.items():
        path = out / ('T_' + NAME + '_' + role + '.png')
        image.filepath_raw = str(path)
        image.file_format = 'PNG'
        image.save()
        files[role] = path
    # the low's own preview material: the baked colour
    node.image = images['base_color']
    principled = mat.node_tree.nodes.get('Principled BSDF')
    mat.node_tree.links.new(node.outputs['Color'], principled.inputs['Base Color'])
    principled.inputs['Roughness'].default_value = .82
    return files, timings


def keep_maps(high, low, size, out):
    """--uv keep: the decimated source UVs and the source maps at 2K (normal turned to DirectX)."""
    low.data.uv_layers.active.name = 'S47_Atlas'
    files = {}
    for role, image in source_images(high).items():
        copy = image.copy()
        copy.colorspace_settings.name = 'sRGB' if role == 'base_color' else 'Non-Color'
        w, h = copy.size
        if max(w, h) > size:
            copy.scale(round(w * size / max(w, h)), round(h * size / max(w, h)))
        if role == 'normal':
            px = np.empty(len(copy.pixels), dtype=np.float32)
            copy.pixels.foreach_get(px)
            px[1::4] = 1 - px[1::4]
            copy.pixels.foreach_set(px)
        path = out / ('T_' + NAME + '_' + role + '.png')
        copy.filepath_raw = str(path)
        copy.file_format = 'PNG'
        copy.save()
        files[role] = path
    mat, node = low_material(low, bpy.data.images.load(str(files['base_color'])))
    principled = mat.node_tree.nodes.get('Principled BSDF')
    mat.node_tree.links.new(node.outputs['Color'], principled.inputs['Base Color'])
    return files


def mean_albedo(path):
    """Mean linear luminance of the written atlas over its covered texels (alpha), for the charcoal tint."""
    image = bpy.data.images.load(str(path), check_existing=False)
    image.colorspace_settings.name = 'Non-Color'  # read the stored sRGB values as they are, convert here
    px = np.empty(len(image.pixels), dtype=np.float32)
    image.pixels.foreach_get(px)
    px = px.reshape(-1, 4)
    covered = px[px[:, 3] > .5] if (px[:, 3] > .5).any() else px
    srgb = covered[:, :3]
    lin = np.where(srgb <= .04045, srgb / 12.92, ((srgb + .055) / 1.055) ** 2.4)
    lum = lin @ np.array([.2126, .7152, .0722])
    size = list(image.size)
    bpy.data.images.remove(image)
    return float(lum.mean()), float(covered.shape[0]) / (size[0] * size[1]), size


def export(low, out):
    bpy.ops.object.select_all(action='DESELECT')
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    low.name = NAME
    if low.vertex_groups.get('Protect'):
        low.vertex_groups.remove(low.vertex_groups['Protect'])
    fbx = out / (NAME + '.fbx')
    # The TripoNPC recipe (Tools/triponpcs/prepare.py): UE cm, Z up, the figure facing UE +Y as SM_Tripo_shadow_man does.
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
                             mesh_smooth_type='FACE', use_tspace=True)
    glb = out / (NAME + '.glb')
    bpy.ops.export_scene.gltf(filepath=str(glb), use_selection=True, export_format='GLB', export_yup=True)
    return fbx, glb


def main():
    a = args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    started = time.time()
    high = import_source(Path(a.source))
    source_tris = tri_count(high)
    source_maps = {k: list(v.size) for k, v in source_images(high).items()}
    log('source', a.source, source_tris, 'tris', source_maps)
    facing_method, factor = normalise(high, a.height, a.yaw)
    protect = protect_group(high, a.height, a.hand_margin)
    low, decimation = decimate_checked(high, a.tris, a.protect, a.stage)
    decimation['height_restore_factor'] = restore_height(low, a.height)
    if a.uv == 'bake':
        unwrap(low)
        files, bake_seconds = bake(high, low, a.size, out, a.threads)
    else:
        files, bake_seconds = keep_maps(high, low, a.size, out), {}
    albedo, coverage, base_size = mean_albedo(files['base_color'])
    tint = min(1., CHARCOAL_LINEAR / max(albedo, 1e-4))
    bpy.data.objects.remove(high, do_unlink=True)
    pts = mesh_points(low)
    fbx, glb = export(low, out)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (NAME + '.blend')))
    sizes = {}
    for role, path in files.items():
        image = bpy.data.images.load(str(path), check_existing=False)
        sizes[role] = list(image.size)
        bpy.data.images.remove(image)
    low_bounds = [pts.min(axis=0).tolist(), pts.max(axis=0).tolist()]
    row = {
        'role': 'shadow_man_v2', 'name': NAME, 'label': 'Shadow Man V2 (Tom, Tripo H3.1)',
        'mesh_path': '/Game/Licensed/TripoNPC/' + NAME, 'source_glb': a.source, 'fbx': fbx.name, 'glb': glb.name,
        'pose': 'standing', 'static_only': True,
        'height_m': float(pts[:, 2].max() - pts[:, 2].min()), 'standing_height_m': a.height, 'seat_z_m': None,
        'bounds_blender_m': low_bounds,
        'triangles': tri_count(low), 'source_triangles': source_tris, 'target_triangles': a.tris,
        'facing_method': facing_method, 'scale_factor': factor, 'uv': a.uv,
        'protect': protect, 'decimation': decimation, 'bake_seconds': bake_seconds,
        'source_texture_sizes': source_maps, 'texture_sizes': sizes,
        'base_color_mean_linear': albedo, 'atlas_coverage': coverage,
        'material': {'name': MATERIAL, 'roughness': .82, 'metallic': 0, 'specular': .3, 'normal_strength': 1.,
                     'emission_strength': 0, 'emission': [0, 0, 0, 1], 'texture_tint_linear': [tint, tint, tint],
                     'textures': {role: path.name for role, path in files.items()}},
    }
    manifest = {'version': 1, 'source': 'SHADE-NEW-20261203, Tom\'s V2 Shadow Man',
                'coordinates': 'Blender metres/Z-up/forward -Y; imported UE cm/Z-up/forward +Y (Three +Z), as SM_Tripo_shadow_man; foot pivot z=0',
                'static_only': True, 'seconds': round(time.time() - started), 'assets': [row]}
    (out / 'manifest.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n')
    log('READY', json.dumps({k: row[k] for k in ('triangles', 'height_m', 'facing_method', 'texture_sizes', 'base_color_mean_linear')}))
    if abs(row['triangles'] - a.tris) > TOLERANCE * a.tris:
        raise SystemExit('triangle count %d is more than %d%% off %d' % (row['triangles'], round(TOLERANCE * 100), a.tris))


if __name__ == '__main__':
    main()
