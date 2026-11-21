"""Prepare Tom's five Tripo figures of the AlienEncounterConcepts sheets as private static meshes for Unreal (TRIPO5-20261121).

blender -b -t 8 --python-exit-code 1 --python prepare.py -- [--only kelly,petare] [--no-bake]

The recipe is tripo20261115/prepare.py's and triponew/prepare.py's: the one mesh of the GLB, scaled to its height, the pivot on the
ground under the middle of the feet (Flatwoods: under the middle of its hem, which hovers HOVER_M over the pivot), Blender metres,
Z up, the figure looking along -Y; one static FBX with the measured triponpcs recipe, so that in Unreal the figure faces +Y (Three
+Z), as the TripoNPC and TripoNew figures. What is new here is the budget: Tripo's H3.1 HD meshes are about two million triangles,
so LOD0 is a collapse decimation to LOD0_TRIS, cleaned of loose and tiny pieces, and its four maps are baked at 2K from the HD mesh
and its own 4K PBR (base colour, normal, roughness, metallic: the importer's roles, each its own PNG; no ORM in this pipeline).
LOD1 and LOD2 come from Unreal's reduction at import (import_assets.py), as for every Tripo model before.

The GLBs are only read (SHA256 before and after). Everything written goes to S47_TRIPO5_OUT (~/Assets/tripo5-20261121-unreal):
prepared/<id>/ (FBX, the four PNGs, an editable .blend), manifest.json. Never in Git (paid Tripo plan).
"""
from pathlib import Path
import argparse
import hashlib
import json
import math
import sys
import time

import bmesh
import bpy
import numpy as np
from mathutils import Matrix

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tripo5_models as T  # noqa: E402

HOVER_M = .15      # Flatwoods: the air under the hem, over the pivot (the concept's "thin air gap below")
FOOT_SLICE = .03   # the lowest 3 % of the height is "the feet" for the pivot
TEX = 2048
MIN_ISLAND = 24    # loose pieces with fewer faces than this after decimation are junk


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    s = bpy.context.scene
    s.unit_settings.system = 'METRIC'
    s.unit_settings.scale_length = 1


def coords(obj):
    co = np.empty(len(obj.data.vertices) * 3)
    obj.data.vertices.foreach_get('co', co)
    return co.reshape(-1, 3)


def select_only(obj):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def non_manifold(obj):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    n = sum(1 for e in bm.edges if not e.is_manifold)
    loose = sum(1 for v in bm.verts if not v.link_edges)
    bm.free()
    return n, loose


def clean(obj):
    """Merge coincident vertices, drop loose verts/edges and tiny islands; returns what was removed."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    before = len(bm.faces)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=1e-6)
    loose_v = [v for v in bm.verts if not v.link_faces]
    loose_e = [e for e in bm.edges if not e.link_faces]
    bmesh.ops.delete(bm, geom=loose_e, context='EDGES')
    bmesh.ops.delete(bm, geom=[v for v in loose_v if v.is_valid], context='VERTS')
    # islands
    bm.faces.ensure_lookup_table()
    seen = set()
    small = []
    islands = 0
    for f in bm.faces:
        if f.index in seen:
            continue
        stack, comp = [f], []
        seen.add(f.index)
        while stack:
            g = stack.pop()
            comp.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h.index not in seen:
                        seen.add(h.index)
                        stack.append(h)
        islands += 1
        if len(comp) < MIN_ISLAND:
            small.extend(comp)
    bmesh.ops.delete(bm, geom=small, context='FACES')
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()
    return {'faces_before': before, 'faces_after': len(obj.data.polygons), 'islands': islands, 'tiny_faces_removed': len(small),
            'loose_verts_removed': len(loose_v), 'loose_edges_removed': len(loose_e)}


def tex_nodes(mat):
    """The GLB material's images by role: base colour, normal, and the glTF metallicRoughness (G roughness, B metallic)."""
    nt = mat.node_tree
    bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    out = {}
    for l in nt.links:
        if l.to_node == bsdf and l.to_socket.name == 'Base Color' and l.from_node.type == 'TEX_IMAGE':
            out['base_color'] = l.from_node.image
        if l.to_node.type == 'NORMAL_MAP' and l.from_node.type == 'TEX_IMAGE':
            out['normal'] = l.from_node.image
        if l.to_node.type == 'SEPARATE_COLOR' and l.from_node.type == 'TEX_IMAGE':
            out['rm'] = l.from_node.image
    return out


def bake(hd, lo, out, row):
    """Four 2K maps on LOD0's UVs from the HD mesh with its own material (selected to active, Cycles CPU)."""
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 1
    scene.render.bake.use_selected_to_active = True
    scene.render.bake.use_cage = False
    h = row['height_m']
    scene.render.bake.cage_extrusion = .012 * h
    scene.render.bake.max_ray_distance = .04 * h
    scene.render.bake.margin = 16
    src = hd.material_slots[0].material
    nt = src.node_tree
    bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    # The low mesh gets a bake target material with one image node, active.
    target = bpy.data.materials.new('BakeTarget')
    target.use_nodes = True
    tnode = target.node_tree.nodes.new('ShaderNodeTexImage')
    target.node_tree.nodes.active = tnode
    lo.data.materials.clear()
    lo.data.materials.append(target)
    bpy.ops.object.select_all(action='DESELECT')
    hd.select_set(True)
    lo.select_set(True)
    bpy.context.view_layer.objects.active = lo
    files = {}
    times = {}

    def run(role, kind, colorspace, pass_filter=None):
        img = bpy.data.images.new('bake_' + role, TEX, TEX, alpha=False, float_buffer=False)
        img.colorspace_settings.name = colorspace
        tnode.image = img
        t0 = time.time()
        kw = {'type': kind}
        if pass_filter:
            kw['pass_filter'] = pass_filter
        if kind == 'NORMAL':
            kw.update(normal_space='TANGENT', normal_r='POS_X', normal_g='NEG_Y', normal_b='POS_Z')  # DirectX for Unreal
        bpy.ops.object.bake(**kw)
        times[role] = round(time.time() - t0, 1)
        path = out / (role + '.png')
        img.filepath_raw = str(path)
        img.file_format = 'PNG'
        img.save()
        files[role] = str(path.relative_to(T.OUT))
        bpy.data.images.remove(img)

    # Colour, roughness and metallic straight from the GLB's maps, each through an emission shader for its bake (exact, and
    # no diffuse pass that darkens what is metallic); the normal as Cycles' tangent normal of the HD surface with its own map.
    sep = next(n for n in nt.nodes if n.type == 'SEPARATE_COLOR')
    base = next(l.from_socket for l in nt.links if l.to_node == bsdf and l.to_socket.name == 'Base Color')
    outn = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
    old = [l for l in nt.links if l.to_node == outn][0].from_socket
    emit = nt.nodes.new('ShaderNodeEmission')
    run('normal', 'NORMAL', 'Non-Color')
    nt.links.new(emit.outputs['Emission'], outn.inputs['Surface'])
    for role, sock, cs in (('base_color', base, 'sRGB'), ('roughness', sep.outputs['Green'], 'Non-Color'), ('metallic', sep.outputs['Blue'], 'Non-Color')):
        nt.links.new(sock, emit.inputs['Color'])
        run(role, 'EMIT', cs)
    nt.links.new(old, outn.inputs['Surface'])
    nt.nodes.remove(emit)
    lo.data.materials.clear()
    bpy.data.materials.remove(target)
    return files, times


def copy_maps(hd, out):
    """--no-bake: the GLB's own maps at 2K (green flipped to DirectX, roughness and metallic split from the glTF pack)."""
    imgs = tex_nodes(hd.material_slots[0].material)
    files = {}
    for role, key in (('base_color', 'base_color'), ('normal', 'normal')):
        im = imgs[key].copy()
        im.scale(TEX, TEX)
        if role == 'normal':
            px = np.array(im.pixels[:]).reshape(-1, 4)
            px[:, 1] = 1 - px[:, 1]
            im.pixels[:] = px.ravel()
        im.filepath_raw = str(out / (role + '.png'))
        im.file_format = 'PNG'
        im.save()
        files[role] = str((out / (role + '.png')).relative_to(T.OUT))
    rm = imgs['rm'].copy()
    rm.scale(TEX, TEX)
    px = np.array(rm.pixels[:]).reshape(-1, 4)
    for role, ch in (('roughness', 1), ('metallic', 2)):
        im = bpy.data.images.new(role, TEX, TEX, alpha=False)
        im.colorspace_settings.name = 'Non-Color'
        q = np.ones_like(px)
        q[:, 0] = q[:, 1] = q[:, 2] = px[:, ch]
        im.pixels[:] = q.ravel()
        im.filepath_raw = str(out / (role + '.png'))
        im.file_format = 'PNG'
        im.save()
        files[role] = str((out / (role + '.png')).relative_to(T.OUT))
    return files, {}


def prepare(row, do_bake):
    source = T.SRC / row['src']
    before = sha(source)
    out = T.OUT / 'prepared' / row['id']
    out.mkdir(parents=True, exist_ok=True)
    fresh()
    bpy.ops.import_scene.gltf(filepath=str(source))
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if len(meshes) != 1:
        raise RuntimeError('%s: expected one mesh, found %d' % (row['id'], len(meshes)))
    hd = meshes[0]
    for o in [o for o in bpy.context.scene.objects if o is not hd]:
        bpy.data.objects.remove(o, do_unlink=True)
    hd.data.transform(hd.matrix_world)
    hd.matrix_world = Matrix.Identity(4)
    raw_tris = sum(len(p.vertices) - 2 for p in hd.data.polygons)
    raw = coords(hd)
    raw_lo, raw_hi = raw.min(axis=0), raw.max(axis=0)
    images = {k: list(v.size) for k, v in tex_nodes(hd.material_slots[0].material).items()}
    # Turn (none needed: Tripo's GLB faces -Y after the glTF import, checked in the previews), scale, pivot.
    turn = Matrix.Rotation(math.radians(row.get('turn_deg', 0.)), 4, 'Z')
    co = raw @ np.array(turn)[:3, :3].T
    factor = row['height_m'] / (co[:, 2].max() - co[:, 2].min())
    co = co * factor
    zmin = co[:, 2].min()
    feet = co[co[:, 2] < zmin + FOOT_SLICE * row['height_m']]
    mid = (feet.min(axis=0) + feet.max(axis=0)) / 2
    lift = HOVER_M if row.get('hover') else 0.
    shift = np.array([-mid[0], -mid[1], -zmin + lift])
    transform = Matrix.Translation(shift.tolist()) @ Matrix.Scale(factor, 4) @ turn
    hd.data.transform(transform)
    if hd.data.has_custom_normals:
        select_only(hd)
        bpy.ops.mesh.customdata_custom_splitnormals_clear()
    for p in hd.data.polygons:
        p.use_smooth = True
    nm_raw = non_manifold(hd)
    # glTF splits every vertex on a UV seam: weld them first (UVs stay per corner), so that the collapse sees one surface.
    bm = bmesh.new()
    bm.from_mesh(hd.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6 * row['height_m'])
    bm.to_mesh(hd.data)
    bm.free()
    hd.data.update()
    nm_welded = non_manifold(hd)
    # LOD0: a copy, collapse-decimated to the budget, then cleaned.
    lo = hd.copy()
    lo.data = hd.data.copy()
    bpy.context.scene.collection.objects.link(lo)
    select_only(lo)
    t0 = time.time()
    dec = lo.modifiers.new('Budget', 'DECIMATE')
    dec.decimate_type = 'COLLAPSE'
    dec.ratio = (T.LOD0_TRIS * .985) / raw_tris
    dec.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=dec.name)
    decimate_s = round(time.time() - t0, 1)
    cleaned = clean(lo)
    tri = lo.modifiers.new('StaticTriangles', 'TRIANGULATE')
    bpy.ops.object.modifier_apply(modifier=tri.name)
    for p in lo.data.polygons:
        p.use_smooth = True
    # The collapse may sink a vertex a fraction of a millimetre under the floor: lay those on it.
    co = coords(lo)
    co[:, 2] = np.maximum(co[:, 2], lift)
    lo.data.vertices.foreach_set('co', co.ravel())
    lo.data.update()
    nm_lo = non_manifold(lo)
    tris = len(lo.data.polygons)
    if tris > T.LOD0_TRIS:
        raise RuntimeError('%s: %d triangles over the budget %d' % (row['id'], tris, T.LOD0_TRIS))
    lo.data.uv_layers[0].name = 'S47_Atlas'
    lo.name = row['name']
    files, times = bake(hd, lo, out, row) if do_bake else copy_maps(hd, out)
    # The low mesh's own material: the slot name the importer matches; Blender shows the baked maps in it.
    mat_name = 'M_Tripo5_' + row['id'].title()
    mat = bpy.data.materials.new(mat_name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get('Principled BSDF')
    for role, sock in (('base_color', 'Base Color'), ('roughness', 'Roughness'), ('metallic', 'Metallic')):
        n = nt.nodes.new('ShaderNodeTexImage')
        n.image = bpy.data.images.load(str(T.OUT / files[role]))
        if role != 'base_color':
            n.image.colorspace_settings.name = 'Non-Color'
        nt.links.new(n.outputs['Color'], bsdf.inputs[sock])
    lo.data.materials.clear()
    lo.data.materials.append(mat)
    for p in lo.data.polygons:
        p.material_index = 0
    co = coords(lo)
    blo, bhi = co.min(axis=0), co.max(axis=0)
    if abs(blo[2] - lift) > 1e-4:
        raise RuntimeError('%s: not at its floor (%.4f)' % (row['id'], blo[2]))
    bpy.data.objects.remove(hd, do_unlink=True)
    select_only(lo)
    fbx = out / (row['name'] + '.fbx')
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
                             mesh_smooth_type='FACE', use_tspace=True, path_mode='STRIP', embed_textures=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (row['name'] + '.blend')), copy=True)
    if sha(source) != before:
        raise RuntimeError('source changed')
    result = {
        'role': row['id'], 'name': row['name'], 'label': row['label'], 'kind': 'figure',
        'mesh_path': '%s/%s.%s' % (T.DEST, row['name'], row['name']),
        'source': str(source), 'source_sha256': before, 'fbx': str(fbx.relative_to(T.OUT)),
        'blend': str((out / (row['name'] + '.blend')).relative_to(T.OUT)),
        'raw_triangles': raw_tris, 'raw_bounds': [raw_lo.round(4).tolist(), raw_hi.round(4).tolist()], 'raw_images': images,
        'scale': factor, 'turn_deg': row.get('turn_deg', 0.), 'hover_m': lift,
        'height_m': round(float(bhi[2] - blo[2]), 4), 'size_m': [round(float(v), 4) for v in (bhi - blo)],
        'bounds_blender_m': [blo.round(4).tolist(), bhi.round(4).tolist()],
        'triangles': tris, 'decimate_s': decimate_s, 'clean': cleaned,
        'non_manifold_edges': {'raw': nm_raw[0], 'welded': nm_welded[0], 'lod0': nm_lo[0]}, 'bake_s': times, 'baked': do_bake,
        'collision': 'capsule', 'texture_px': TEX,
        'materials': [{'slot': mat_name, 'name': mat_name, 'roughness': .7, 'metallic': 0, 'specular': .4, 'normal_strength': 1.,
                       'two_sided': False, 'textures': files}],
    }
    print('TRIPO5 READY ' + json.dumps({k: result[k] for k in ('role', 'raw_triangles', 'triangles', 'size_m', 'non_manifold_edges', 'clean', 'bake_s', 'decimate_s')}), flush=True)
    return result


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--only')
    p.add_argument('--no-bake', action='store_true')
    args = p.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    known = [m['id'] for m in T.MODELS]
    wanted = set(args.only.split(',')) if args.only else set(known)
    if wanted - set(known):
        raise RuntimeError('unknown: %s' % sorted(wanted - set(known)))
    T.OUT.mkdir(parents=True, exist_ok=True)
    path = T.OUT / 'manifest.json'
    have = {r['role']: r for r in json.loads(path.read_text())['assets']} if path.exists() else {}
    for row in T.MODELS:
        if row['id'] in wanted:
            have[row['id']] = prepare(row, not args.no_bake)
            manifest = {'version': 1, 'source': "Tom's Tripo H3.1 HD figures of 18 November 2026 (AlienEncounterConcepts; paid plan, private; never in Git)",
                        'dest': T.DEST, 'coordinates': 'Blender metres, Z up, figure faces -Y; Unreal (100x, -100y, 100z) via the triponpcs FBX recipe, '
                        'figure faces +Y; pivot on the ground under the middle of the feet (Flatwoods: under its hem, which hovers %.2f m)' % HOVER_M,
                        'assets': [have[k] for k in known if k in have]}
            path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + '\n')
    print('TRIPO5 PREPARED %d' % len(have), flush=True)


if __name__ == '__main__':
    main()
