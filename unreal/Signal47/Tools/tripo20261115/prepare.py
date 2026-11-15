"""Prepare Tom's Tripo export of 15 November 2026 (three dead cows, the shared single-wide) as private static meshes for Unreal.

blender -b -t 4 --python-exit-code 1 --python prepare.py -- [--only hereford,angus,charolais,singlewide]

No rendering here (preview.py does that, through q.py). Paid Tripo plan: the FBX sources, everything written here and the native
assets stay out of Git. Sources are read from S47_TRIPO_1115_SRC (default Tom's desktop folder, below), each FBX with its .fbm
folder of 4K basecolor beside it; they are only read (their SHA256 is checked before and after). Everything written goes to
S47_TRIPO_1115_OUT (default ~/Assets/tripo-20261115-unreal): per model an FBX, a 2K basecolor PNG and an editable .blend, and
manifest.json for import_assets.py.

Tripo exports every model normalised (longest side 1, lying on Z=0, FBX Y-up turned to Blender Z-up). The measures below were read
from these very files (README: "Kildemål"). Blender metres, Z up; the FBX recipe (triponpcs/triponew) gives Unreal (100x, -100y, 100z).

Cows: a cow's head is +Y (Unreal -Y, Three -Z), as the existing SM_Cow_Abducted and the alive cow (ArtSource/Cows). Hereford is
fitted into SM_Cow_Abducted's own frame (the Alderete find swaps the mesh on the same component, so the frame is the anchor):
same length nose to tail (2.84 m) and the same middle of its bounds, lying on its side with the legs toward -X as that one.
Angus and Charolais are free props for the other finds: pivot on the ground under the middle of their bounds.
Charolais kneels on folded forelegs with the hindquarters raised; Tripo left her hind hooves in the air, so she is tipped about X
until the hind hooves touch the ground as the knees and muzzle do.

Single-wide: one shell for the eight trailer lots, in four lengths (16.5, 18.3, 19.2, 20.1 m; the lots' own). Long axis Y, the end
toward the lane at -Y (Unreal +Y, the lot's south end before it is turned), the door side +X. Pivot: the middle of the footprint on
the ground (bottom of the skirting). Warped piecewise along each axis so that the doors stand where TRIPO_TRAILERHUS.md wants them
(door frames 3.1-4.3 and 12.1-13.3 m from the lane end, openings about 3.2-4.2 and 12.2-13.2), the floor 0.75 m up, the door
frames 2.15 m tall, 3.30 m to the ridge, 4.30 m over the eaves; the windows and trims keep one scale and the bare siding between
them takes up the change (the extra length of the longer ones goes behind the second door). Four material slots: panel, trim,
roof, skirt (one texture; the panel tinted per lot in the game).
"""
from pathlib import Path
import argparse
import hashlib
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix

SRC = Path(os.environ.get('S47_TRIPO_1115_SRC', '/home/tom/Desktop/SIGNAL 47/3D MODELLER/Tripo-eksport-2026-11-15'))
OUT = Path(os.environ.get('S47_TRIPO_1115_OUT', str(Path.home() / 'Assets/tripo-20261115-unreal')))
DEST = '/Game/Licensed/Tripo20261115'

# SM_Cow_Abducted's bounds in its own frame (ArtSource/Cows/model_contract.json, metres): the Hereford goes into this frame.
ABDUCTED_LO = np.array([-0.6350000500679016, -1.0759601593017578, -0.03374873101711273])
ABDUCTED_HI = np.array([0.9406500458717346, 1.7637052536010742, 0.9880150556564331])

COWS = [
    # turn: degrees about Z bringing the raw head onto +Y; mirror_y: the Hereford lies on her other side from the abducted cow's,
    # so she is mirrored front to back instead of turned (the head goes to +Y, the legs stay toward -X).
    {'id': 'hereford', 'src': 'Kufunn/S47_Cow_Hereford/S47_Cow_Hereford.fbx', 'name': 'SM_Tripo1115_Cow_Hereford', 'turn': 0, 'mirror_y': True,
     'length_m': float(ABDUCTED_HI[1] - ABDUCTED_LO[1]), 'frame': 'abducted', 'sink_m': .03, 'roughness': .78,
     'label': 'Hereford on her side, the Alderete find (in SM_Cow_Abducted\'s frame)'},
    {'id': 'angus', 'src': 'Kufunn/S47_Cow_Angus/S47_Cow_Angus.fbx', 'name': 'SM_Tripo1115_Cow_Angus', 'turn': -90, 'mirror_y': False,
     'length_m': 2.85, 'frame': 'centre', 'sink_m': .03, 'roughness': .7, 'label': 'Black Angus, polled, flat on her side'},
    {'id': 'charolais', 'src': 'Kufunn/S47_Cow_Charolais/S47_Cow_Charolais.fbx', 'name': 'SM_Tripo1115_Cow_Charolais', 'turn': -90, 'mirror_y': False,
     'length_m': 2.90, 'frame': 'centre', 'tip_hind': True, 'roughness': .8,
     'label': 'Pale Charolais cross on folded forelegs, a grey round mark on the flank'},
]

TRAILER_SRC = 'Bygg/S47_TrailerPark_SingleWide/S47_TrailerPark_SingleWide.fbx'
TRAILER_LENGTHS = [16.5, 18.3, 19.2, 20.1]
# Along the raw length (x, -0.5 .. 0.5; the lane end is raw -X, the doors are on raw -Y): the stretches with windows, doors or
# corner trims on either long side, read from the raw vertices (README). Between them is bare siding.
FEATURES = [(-0.5, -0.475), (-0.40, -0.315), (-0.26, -0.13), (0.035, 0.125), (0.18, 0.26), (0.315, 0.405), (0.475, 0.5)]
DOOR_FRAMES = [(-0.39, -0.32), (0.185, 0.255)]  # raw -Y side
DOOR_FRAME_AT = [3.1, 12.1]                      # metres from the lane end, where each frame starts (1.2 m wide: opening ~1.0 m)
FEATURE_SCALE = 1.2 / (DOOR_FRAMES[0][1] - DOOR_FRAMES[0][0])
# Up: raw z -> metres. Skirting top / floor line, door frame foot and head, eave, ridge.
Z_POINTS = [(0., 0.), (.0552, .70), (.0581, .75), (.1973, 2.90), (.2120, 3.00), (.2570, 3.30)]
# Across: |raw y| -> metres from the middle. The siding's face, the eaves.
Y_POINTS = [(0., 0.), (.1359, 2.12), (.1555, 2.15)]


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0  # (no .blend1 beside each run's file)
    s = bpy.context.scene
    s.unit_settings.system = 'METRIC'
    s.unit_settings.scale_length = 1


def import_raw(rel):
    """The one mesh of a Tripo FBX, its transform applied (raw normalised coordinates), and its basecolor image."""
    path = SRC / rel
    if not path.is_file():
        raise RuntimeError('missing source %s' % path)
    fresh()
    bpy.ops.import_scene.fbx(filepath=str(path))
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if len(meshes) != 1:
        raise RuntimeError('%s: expected one mesh, found %d' % (rel, len(meshes)))
    obj = meshes[0]
    for o in [o for o in bpy.context.scene.objects if o is not obj]:
        bpy.data.objects.remove(o, do_unlink=True)
    obj.data.transform(obj.matrix_world)
    obj.matrix_world = Matrix.Identity(4)
    image = None
    for slot in obj.material_slots:
        if slot.material and slot.material.node_tree:
            for n in slot.material.node_tree.nodes:
                if n.type == 'TEX_IMAGE' and n.image:
                    image = n.image
    if image is None:
        raise RuntimeError('%s: no basecolor image (keep the .fbm folder beside the FBX)' % rel)
    return path, obj, image


def coords(obj):
    co = np.empty(len(obj.data.vertices) * 3)
    obj.data.vertices.foreach_get('co', co)
    return co.reshape(-1, 3)


def set_coords(obj, co):
    obj.data.vertices.foreach_set('co', co.astype(np.float64).ravel())
    obj.data.update()


def save_texture(image, target, limit=2048):
    copy = image.copy()
    copy.pixels[:] = image.pixels[:]
    w, h = copy.size
    scale = min(1, limit / max(w, h))
    if scale < 1:
        copy.scale(round(w * scale), round(h * scale))
    copy.filepath_raw = str(target)
    copy.file_format = 'PNG'
    copy.save()
    size = list(copy.size)
    bpy.data.images.remove(copy)
    return size


def contact(co, along=1, slices=10):
    """The lowest point of each tenth of the length (rear to front, metres over the ground), for the side check."""
    lo, hi = co[:, along].min(), co[:, along].max()
    out = []
    for i in range(slices):
        a, b = lo + (hi - lo) * i / slices, lo + (hi - lo) * (i + 1) / slices
        s = co[(co[:, along] >= a) & (co[:, along] <= b)]
        out.append(round(float(s[:, 2].min()), 3) if len(s) else None)
    return out


def export(obj, out, name):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    obj.name = name
    tri = obj.modifiers.new('StaticTriangles', 'TRIANGULATE')
    bpy.ops.object.modifier_apply(modifier=tri.name)
    fbx = out / (name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
                             mesh_smooth_type='FACE', use_tspace=True, path_mode='STRIP', embed_textures=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (name + '.blend')), copy=True)
    return fbx


def bounds(obj):
    co = coords(obj)
    return co.min(axis=0), co.max(axis=0), co


# ---------------------------------------------------------------- cows
def prepare_cow(row):
    source, obj, image = import_raw(row['src'])
    before = sha(source)
    out = OUTPUT_DIR(row['id'])
    co = coords(obj)
    turn = Matrix.Rotation(math.radians(row['turn']), 3, 'Z')
    co = co @ np.array(turn).T
    if row['mirror_y']:
        co[:, 1] *= -1
    factor = row['length_m'] / (co[:, 1].max() - co[:, 1].min())
    co *= factor
    tip = 0.
    if row.get('tip_hind'):
        # Tip about X (the rear, -Y, coming down) until the lowest point of the hind third is as low as the lowest of the rest of
        # her (knees, brisket, muzzle): she then rests on her hind hooves and her front, as a cow getting up or going down does.
        span = co[:, 1].max() - co[:, 1].min()
        rear = co[:, 1] < co[:, 1].min() + span * .3

        def gap(deg):
            r = Matrix.Rotation(math.radians(deg), 3, 'X')
            c = co @ np.array(r).T
            return c[rear, 2].min() - c[~rear, 2].min()
        a, b = 0., 30.
        if gap(a) <= 0:
            raise RuntimeError('charolais: the hind end already touches; nothing to tip')
        for _ in range(40):
            m = (a + b) / 2
            a, b = (m, b) if gap(m) > 0 else (a, m)
        tip = b
        co = co @ np.array(Matrix.Rotation(math.radians(tip), 3, 'X')).T
    lo, hi = co.min(axis=0), co.max(axis=0)
    # A cow on her side lies a little into the dirt (SM_Cow_Abducted lies 3.4 cm in): her flank on the ground, not only her hooves.
    sink = row.get('sink_m', 0.)
    if row['frame'] == 'abducted':
        # The middle of the abducted cow's bounds across and along; on the ground (her lowest point at Z=0).
        mid = (ABDUCTED_LO + ABDUCTED_HI) / 2
        shift = np.array([mid[0] - (lo[0] + hi[0]) / 2, mid[1] - (lo[1] + hi[1]) / 2, -lo[2] - sink])
    else:
        shift = np.array([-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2] - sink])
    co += shift
    set_coords(obj, co)
    if row['mirror_y']:
        obj.data.flip_normals()
    # Custom normals of the source no longer match after a mirror and a scale: let Blender's own smooth normals stand.
    if obj.data.has_custom_normals:
        bpy.context.view_layer.objects.active = obj
        bpy.ops.mesh.customdata_custom_splitnormals_clear()
    for p in obj.data.polygons:
        p.use_smooth = True
    obj.data.uv_layers[0].name = 'S47_Atlas'
    mat_name = 'M_Tripo1115_Cow_' + row['id'].title()
    mat = obj.material_slots[0].material
    mat.name = mat_name
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    for p in obj.data.polygons:
        p.material_index = 0
    tex_size = save_texture(image, out / 'base_color.png')
    lo, hi, co = bounds(obj)
    if abs(lo[2] + sink) > 1e-4:
        raise RuntimeError('%s: not on the ground (%.4f)' % (row['id'], lo[2]))
    touch = contact(co + np.array([0, 0, sink]))
    fbx = export(obj, out, row['name'])
    if sha(source) != before:
        raise RuntimeError('source changed')
    tris = len(obj.data.polygons)
    result = {
        'role': row['id'], 'name': row['name'], 'label': row['label'], 'kind': 'cow',
        'mesh_path': '%s/%s.%s' % (DEST, row['name'], row['name']),
        'source': str(source), 'source_sha256': before, 'fbx': str(fbx.relative_to(OUT)),
        'blend': str((out / (row['name'] + '.blend')).relative_to(OUT)),
        'frame': row['frame'], 'sink_m': sink, 'turn_deg': row['turn'], 'mirror_y': row['mirror_y'], 'scale': factor, 'tip_x_deg': round(tip, 2),
        'size_m': [round(float(v), 4) for v in (hi - lo)], 'bounds_blender_m': [lo.round(4).tolist(), hi.round(4).tolist()],
        'height_m': round(float(hi[2] - lo[2]), 4), 'length_m': round(float(hi[1] - lo[1]), 4),
        'lowest_per_tenth_m': touch, 'triangles': tris, 'collision': 'box', 'texture_px': tex_size,
        'materials': [{'slot': mat_name, 'name': mat_name, 'roughness': row['roughness'], 'metallic': 0, 'specular': .35,
                       'textures': {'base_color': str((out / 'base_color.png').relative_to(OUT))}}],
    }
    print('TRIPO1115 READY ' + json.dumps({k: result[k] for k in ('role', 'size_m', 'triangles', 'tip_x_deg', 'lowest_per_tenth_m')}), flush=True)
    return result


# ---------------------------------------------------------------- the single-wide
def length_points(L, x0=-0.5, x1=0.5):
    """Raw x -> metres from the lane end, for a house L long (raw x0..x1 its ends): features at one scale, bare siding taking up
    the rest."""
    f = FEATURE_SCALE
    pts = [(x0, 0.)]

    def feature(a, b, at):
        pts.append((a, at))
        pts.append((b, at + (b - a) * f))
    corner = FEATURES[0]
    pts.append((corner[1], (corner[1] - x0) * f))
    # The first door's stretch (with the window opposite it) starts so that the door frame starts at DOOR_FRAME_AT[0].
    a, b = FEATURES[1]
    feature(a, b, DOOR_FRAME_AT[0] - (DOOR_FRAMES[0][0] - a) * f)
    # The second door's stretch likewise; the two windows between share the siding left over.
    a2, b2 = FEATURES[4]
    start2 = DOOR_FRAME_AT[1] - (DOOR_FRAMES[1][0] - a2) * f
    mids = FEATURES[2:4]
    gaps = [mids[0][0] - b, mids[1][0] - mids[0][1], a2 - mids[1][1]]
    room = start2 - pts[-1][1] - sum((q - p) * f for p, q in mids)
    k = room / sum(gaps)
    at = pts[-1][1] + gaps[0] * k
    feature(mids[0][0], mids[0][1], at)
    at = pts[-1][1] + gaps[1] * k
    feature(mids[1][0], mids[1][1], at)
    feature(a2, b2, start2)
    # Behind the second door: one window and the far corner; the length left over is the bare siding round the window.
    a3, b3 = FEATURES[5]
    c0, c1 = FEATURES[6][0], x1
    tail = [a3 - b2, c0 - b3]
    room = L - pts[-1][1] - (b3 - a3) * f - (c1 - c0) * f
    if room <= 0:
        raise RuntimeError('a house %.2f m long has no room behind its second door' % L)
    k2 = room / sum(tail)
    feature(a3, b3, pts[-1][1] + tail[0] * k2)
    feature(c0, c1, pts[-1][1] + tail[1] * k2)
    xs, ts = zip(*pts)
    if any(np.diff(xs) < 0) or any(np.diff(ts) <= 0) or abs(ts[-1] - L) > 1e-6:
        raise RuntimeError('bad length warp for %.2f: %s' % (L, pts))
    return np.array(xs), np.array(ts), {'feature_scale': f, 'siding_scale_front': k, 'siding_scale_back': k2}


def classify(raw, polys):
    """Each face's slot from where it is on the raw model: 0 panel, 1 trim, 2 roof, 3 skirt."""
    n = len(polys)
    c = np.empty(n * 3)
    polys.foreach_get('center', c)
    c = c.reshape(-1, 3)
    nm = np.empty(n * 3)
    polys.foreach_get('normal', nm)
    nm = nm.reshape(-1, 3)
    slot = np.zeros(n, dtype=np.int64)
    ay = np.abs(c[:, 1])
    on_wall = ay > .12
    in_feature = np.zeros(n, dtype=bool)
    for a, b in FEATURES[1:-1]:
        in_feature |= (c[:, 0] >= a) & (c[:, 0] <= b)
    corner = (np.abs(c[:, 0]) > .47) & on_wall
    band = (c[:, 2] > .056) & (c[:, 2] < .2)
    # The siding's face is at |y| 0.134..0.1365; a window's or door's frame, glass and leaf stand out of it or are set back.
    off_face = (ay < .1338) | (ay > .1365)
    trim = corner | (on_wall & in_feature & band & off_face) | ((ay > .1365) & (c[:, 2] > .19) & (c[:, 2] < .215)) | ((nm[:, 2] < -.3) & (c[:, 2] > .19) & (ay > .1365))
    # (the roof's top, and what faces down under it inside the walls: the shell's ceiling, never seen from outside)
    roof = ((nm[:, 2] > .3) & (c[:, 2] > .19)) | ((nm[:, 2] < -.3) & (c[:, 2] > .19) & (ay <= .1365))
    skirt = c[:, 2] < .0552
    slot[trim] = 1
    slot[roof] = 2
    slot[skirt & ~roof] = 3
    return slot


def prepare_singlewide(lengths):
    rows = []
    source, obj, image = import_raw(TRAILER_SRC)
    before = sha(source)
    raw = coords(obj).copy()
    slots = classify(raw, obj.data.polygons)
    area = np.empty(len(obj.data.polygons))
    obj.data.polygons.foreach_get('area', area)
    area_share = (np.bincount(slots, weights=area, minlength=4) / area.sum()).round(3).tolist()
    # The raw features must be where they were read: the long walls' details lie inside FEATURES, little on the bare siding.
    wall = raw[(np.abs(raw[:, 1]) > .12) & (raw[:, 2] > .056) & (raw[:, 2] < .2)]
    inside = np.zeros(len(wall), dtype=bool)
    for a, b in FEATURES:
        inside |= (wall[:, 0] >= a - .005) & (wall[:, 0] <= b + .005)
    bare = 1 - inside.mean()
    for a, b in DOOR_FRAMES:
        n = ((wall[:, 0] >= a) & (wall[:, 0] <= b) & (wall[:, 1] < 0)).sum()
        if n < 100:
            raise RuntimeError('door frame %.3f..%.3f not found on the raw -Y wall (%d vertices): the source changed?' % (a, b, n))
    base_mesh = obj.data.copy()
    out = OUTPUT_DIR('singlewide')
    tex_size = save_texture(image, out / 'base_color.png')
    names = ['Panel', 'Trim', 'Roof', 'Skirt']
    src_mat = obj.material_slots[0].material
    mats = []
    for i, n in enumerate(names):
        m = src_mat if i == 0 else src_mat.copy()
        m.name = 'M_Tripo1115_Trailer_' + n
        mats.append(m)
    zs, zt = zip(*Z_POINTS)
    ys, yt = zip(*Y_POINTS)
    for L in lengths:
        tag = '%03d' % round(L * 10)
        name = 'SM_Tripo1115_SingleWide_' + tag
        obj.data = base_mesh.copy()
        xs, ts, scales = length_points(L, float(raw[:, 0].min()), float(raw[:, 0].max()))
        co = np.empty_like(raw)
        co[:, 0] = -np.sign(raw[:, 1]) * np.interp(np.abs(raw[:, 1]), ys, yt)  # the door side (raw -Y) to +X
        co[:, 1] = np.interp(raw[:, 0], xs, ts) - L / 2                          # the lane end (raw -X) to -Y
        co[:, 2] = np.interp(raw[:, 2], zs, zt)
        set_coords(obj, co)
        me = obj.data
        if me.has_custom_normals:
            bpy.context.view_layer.objects.active = obj
            bpy.ops.mesh.customdata_custom_splitnormals_clear()
        me.materials.clear()
        for m in mats:
            me.materials.append(m)
        me.polygons.foreach_set('material_index', slots)
        me.update()
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(35))
        me.uv_layers[0].name = 'S47_Atlas'
        lo, hi, co = bounds(obj)
        if abs(lo[2]) > 1e-4 or abs(hi[1] - lo[1] - L) > .01:
            raise RuntimeError('%s: bounds %s %s' % (name, lo, hi))
        door_m = [[float(np.interp(a, xs, ts)), float(np.interp(b, xs, ts))] for a, b in DOOR_FRAMES]
        fbx = export(obj, out, name)
        counts = np.bincount(slots, minlength=4).tolist()
        rows.append({
            'role': 'singlewide_' + tag, 'name': name, 'label': 'Single-wide shell, %.1f m' % L, 'kind': 'trailer',
            'mesh_path': '%s/%s.%s' % (DEST, name, name),
            'source': str(source), 'source_sha256': before, 'fbx': str(fbx.relative_to(OUT)),
            'blend': str((out / (name + '.blend')).relative_to(OUT)),
            'length_m': round(float(hi[1] - lo[1]), 4), 'size_m': [round(float(v), 4) for v in (hi - lo)],
            'height_m': round(float(hi[2] - lo[2]), 4), 'bounds_blender_m': [lo.round(4).tolist(), hi.round(4).tolist()],
            'door_frames_from_lane_end_m': [[round(a, 3), round(b, 3)] for a, b in door_m],
            'door_frame_height_m': [Z_POINTS[2][1], Z_POINTS[3][1]], 'floor_m': Z_POINTS[2][1],
            'warp': {k: round(v, 3) for k, v in scales.items()}, 'raw_wall_bare_share_outside_features': round(float(bare), 4),
            'triangles': len(obj.data.polygons), 'faces_per_slot': dict(zip(names, counts)), 'raw_area_share_per_slot': dict(zip(names, area_share)), 'collision': 'box', 'texture_px': tex_size,
            'materials': [{'slot': m.name, 'name': m.name, 'roughness': r, 'metallic': mt, 'specular': .4,
                           'textures': {'base_color': str((out / 'base_color.png').relative_to(OUT))}}
                          for m, r, mt in zip(mats, (.72, .6, .55, .85), (0, 0, .35, 0))],
        })
        print('TRIPO1115 READY ' + json.dumps({k: rows[-1][k] for k in ('role', 'size_m', 'door_frames_from_lane_end_m', 'triangles', 'raw_area_share_per_slot')}), flush=True)
    if sha(source) != before:
        raise RuntimeError('source changed')
    return rows


def OUTPUT_DIR(role):
    p = OUT / 'prepared' / role
    p.mkdir(parents=True, exist_ok=True)
    return p


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--only')
    args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    known = [c['id'] for c in COWS] + ['singlewide']
    wanted = set(args.only.split(',')) if args.only else set(known)
    if wanted - set(known):
        raise RuntimeError('unknown: %s' % sorted(wanted - set(known)))
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / 'manifest.json'
    have = {r['role']: r for r in json.loads(path.read_text())['assets']} if path.exists() else {}
    for row in COWS:
        if row['id'] in wanted:
            have[row['id']] = prepare_cow(row)
    if 'singlewide' in wanted:
        for r in prepare_singlewide(TRAILER_LENGTHS):
            have[r['role']] = r
    order = [c['id'] for c in COWS] + ['singlewide_%03d' % round(L * 10) for L in TRAILER_LENGTHS]
    manifest = {'version': 1, 'source': "Tom's Tripo export of 15 November 2026 (paid plan, private; never in Git)", 'dest': DEST,
                'coordinates': 'Blender metres, Z up; Unreal (100x, -100y, 100z) via the triponpcs FBX recipe. Cow head +Y; '
                               'single-wide lane end -Y, doors +X; pivots on the ground',
                'assets': [have[k] for k in order if k in have]}
    path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + '\n')
    print('TRIPO1115 PREPARED %d' % len(manifest['assets']), flush=True)


if __name__ == '__main__':
    main()
