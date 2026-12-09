"""Shared SARO V2 Blender mesh builder & Cycles QA helper.

Coordinate convention:
- Accepts Three.js metres: (x_east, y_up, z_south).
- Converts to Blender metres: (x_east, -z_south, y_up).
- Exports FBX matching Signal47 import_recipe.py (axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE').
"""
import math
import os
from pathlib import Path
import bmesh
import bpy
from mathutils import Vector

QA_DIR = Path('/home/tom/scratch-bm/world-overhaul/etappe3_blender_qa')
TEX_DIR = Path('/home/tom/SIGNAL-47/unreal/ArtSource/SaroV2/textures')


class Geo:
    def __init__(self):
        self.v = []
        self.f = []

    def vert(self, p):
        self.v.append((float(p[0]), float(p[1]), float(p[2])))
        return len(self.v) - 1

    def face(self, idx, mat, smooth=False, uv=None):
        self.f.append((tuple(idx), mat, smooth, uv))

    def quad(self, pts, mat, uv=None, smooth=False):
        self.face([self.vert(p) for p in pts], mat, smooth, uv)

    def box(self, mat, at, size, yaw=0.0, pitch=0.0, roll=0.0, bevel=0.0):
        cx, cy, cz = at
        hx, hy, hz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5
        cy_, sy_ = math.cos(yaw), math.sin(yaw)
        cp, sp = math.cos(pitch), math.sin(pitch)
        cr, sr = math.cos(roll), math.sin(roll)

        def T(x, y, z):
            x, y = x * cr - y * sr, x * sr + y * cr
            y, z = y * cp - z * sp, y * sp + z * cp
            x, z = x * cy_ + z * sy_, -x * sy_ + z * cy_
            return (cx + x, cy + y, cz + z)

        if bevel <= 0.0:
            P = [self.vert(T(sx * hx, sy * hy, sz * hz))
                 for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
            for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1),
                      (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
                self.face([P[i] for i in q], mat)
            return

        b = min(bevel, hx * 0.9, hy * 0.9, hz * 0.9)
        P = {}
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    P[(sx, sy, sz, 0)] = self.vert(T(sx * (hx - b), sy * (hy - b), sz * hz))
                    P[(sx, sy, sz, 1)] = self.vert(T(sx * (hx - b), sy * hy, sz * (hz - b)))
                    P[(sx, sy, sz, 2)] = self.vert(T(sx * hx, sy * (hy - b), sz * (hz - b)))
        for sz in (-1, 1):
            q = [P[(-1, -1, sz, 0)], P[(1, -1, sz, 0)], P[(1, 1, sz, 0)], P[(-1, 1, sz, 0)]]
            self.face(q if sz > 0 else q[::-1], mat)
        for sy in (-1, 1):
            q = [P[(-1, sy, -1, 1)], P[(1, sy, -1, 1)], P[(1, sy, 1, 1)], P[(-1, sy, 1, 1)]]
            self.face(q if sy > 0 else q[::-1], mat)
        for sx in (-1, 1):
            q = [P[(sx, -1, -1, 2)], P[(sx, 1, -1, 2)], P[(sx, 1, 1, 2)], P[(sx, -1, 1, 2)]]
            self.face(q if sx > 0 else q[::-1], mat)
        for sy in (-1, 1):
            for sz in (-1, 1):
                q = [P[(-1, sy, sz, 0)], P[(1, sy, sz, 0)], P[(1, sy, sz, 1)], P[(-1, sy, sz, 1)]]
                self.face(q if sy * sz > 0 else q[::-1], mat)
        for sx in (-1, 1):
            for sz in (-1, 1):
                q = [P[(sx, -1, sz, 0)], P[(sx, 1, sz, 0)], P[(sx, 1, sz, 2)], P[(sx, -1, sz, 2)]]
                self.face(q if sx * sz < 0 else q[::-1], mat)
        for sx in (-1, 1):
            for sy in (-1, 1):
                q = [P[(sx, sy, -1, 1)], P[(sx, sy, 1, 1)], P[(sx, sy, 1, 2)], P[(sx, sy, -1, 2)]]
                self.face(q if sx * sy > 0 else q[::-1], mat)
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    q = [P[(sx, sy, sz, 0)], P[(sx, sy, sz, 1)], P[(sx, sy, sz, 2)]]
                    self.face(q if sx * sy * sz > 0 else q[::-1], mat)

    def hollow_frame(self, mat, cx, cy, cz, w, h, border, depth, axis='z', bevel=0.002):
        """Build 4 perimeter frame bars around an aperture."""
        if axis == 'z':
            self.box(mat, (cx - w * 0.5 - border * 0.5, cy, cz), (border, h + border * 2, depth), bevel=bevel)
            self.box(mat, (cx + w * 0.5 + border * 0.5, cy, cz), (border, h + border * 2, depth), bevel=bevel)
            self.box(mat, (cx, cy + h * 0.5 + border * 0.5, cz), (w, border, depth), bevel=bevel)
            self.box(mat, (cx, cy - h * 0.5 - border * 0.5, cz), (w, border, depth), bevel=bevel)
        elif axis == 'x':
            self.box(mat, (cx, cy, cz - w * 0.5 - border * 0.5), (depth, h + border * 2, border), bevel=bevel)
            self.box(mat, (cx, cy, cz + w * 0.5 + border * 0.5), (depth, h + border * 2, border), bevel=bevel)
            self.box(mat, (cx, cy + h * 0.5 + border * 0.5, cz), (depth, border, w), bevel=bevel)
            self.box(mat, (cx, cy - h * 0.5 - border * 0.5, cz), (depth, border, w), bevel=bevel)

    def lathe(self, mat, at, prof, sides=16, axis='y', cap=False):
        cx, cy, cz = at
        rings = []
        for r, h in prof:
            ring = []
            for i in range(sides):
                a = i / sides * 2.0 * math.pi
                ca, sa = math.cos(a) * r, math.sin(a) * r
                if axis == 'y':
                    p = (cx + ca, cy + h, cz + sa)
                elif axis == 'x':
                    p = (cx + h, cy + ca, cz + sa)
                else:
                    p = (cx + ca, cy + sa, cz + h)
                ring.append(self.vert(p))
            rings.append(ring)
        rev = (axis == 'y') != ((prof[-1][1] - prof[0][1]) < 0)
        for a, b in zip(rings, rings[1:]):
            for i in range(sides):
                q = [a[i], a[(i + 1) % sides], b[(i + 1) % sides], b[i]]
                self.face(q[::-1] if rev else q, mat, True)
        if cap:
            top = rings[-1]
            bot = rings[0]
            self.face(top[::-1] if rev else top, mat)
            self.face(bot if rev else bot[::-1], mat)

    def cyl(self, mat, at, r, h, axis='y', sides=12, cap=True):
        self.lathe(mat, at, [(r, 0), (r, h)], sides, axis, cap)

    def tube(self, mat, path, r, sides=6):
        P = [Vector(p) for p in path]
        n = len(P)
        up = Vector((0, 1, 0))
        rings = []
        prev_side = None
        for i, p in enumerate(P):
            t = (P[min(i + 1, n - 1)] - P[max(i - 1, 0)]).normalized()
            if prev_side is None:
                side = t.cross(up)
                if side.length < 0.01:
                    side = t.cross(Vector((1, 0, 0)))
            else:
                side = prev_side - t * prev_side.dot(t)
            side.normalize()
            prev_side = side
            nor = side.cross(t).normalized()
            ring = [
                self.vert(p + side * math.cos(a) * r + nor * math.sin(a) * r)
                for a in [j / sides * 2.0 * math.pi for j in range(sides)]
            ]
            rings.append(ring)
        for a, b in zip(rings, rings[1:]):
            for i in range(sides):
                j = (i + 1) % sides
                self.face([a[i], b[i], b[j], a[j]], mat, True)


def build(geo: Geo, name: str, mat_defs: dict | None = None, uvscale: dict | None = None):
    me = bpy.data.meshes.new(name)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new()
    uvl = bm.loops.layers.uv.new('UVMap')
    V = [bm.verts.new((x, -z, y)) for x, y, z in geo.v]
    bm.verts.ensure_lookup_table()
    mats = {}
    tris = 0
    for idx, mat, smooth, uv in geo.f:
        if mat not in mats:
            m = bpy.data.materials.get(mat) or _make_preview_material(mat, (mat_defs or {}).get(mat))
            me.materials.append(m)
            mats[mat] = len(mats)
        try:
            f = bm.faces.new([V[i] for i in idx])
        except ValueError:
            continue
        f.material_index = mats[mat]
        f.smooth = smooth
        tris += len(idx) - 2
        if uv:
            for l, t in zip(f.loops, uv):
                l[uvl].uv = t
    bm.normal_update()
    for f in bm.faces:
        if any(l[uvl].uv.length_squared > 0 for l in f.loops):
            continue
        n = f.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            c = l.vert.co
            t = {0: (c.y, c.z), 1: (c.x, c.z), 2: (c.x, c.y)}[ax]
            k = uvscale.get(me.materials[f.material_index].name, 1.0) if uvscale else 1.0
            l[uvl].uv = (t[0] / k, t[1] / k)
    bm.to_mesh(me)
    bm.free()
    return ob, tris


def _make_preview_material(name: str, spec: dict | None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes.get('Principled BSDF')
    if not spec:
        bsdf.inputs['Base Color'].default_value = (0.5, 0.5, 0.5, 1.0)
        return m
    col = spec.get('color', (0.5, 0.5, 0.5))
    bsdf.inputs['Base Color'].default_value = (*col[:3], 1.0)
    bsdf.inputs['Roughness'].default_value = spec.get('roughness', 0.6)
    bsdf.inputs['Metallic'].default_value = spec.get('metallic', 0.0)
    tex_path = spec.get('base_color_tex')
    if tex_path and Path(tex_path).is_file():
        tex = nt.nodes.new('ShaderNodeTexImage')
        tex.image = bpy.data.images.load(str(tex_path), check_existing=True)
        nt.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])
    em_tex = spec.get('emissive_tex')
    if em_tex and Path(em_tex).is_file():
        et = nt.nodes.new('ShaderNodeTexImage')
        et.image = bpy.data.images.load(str(em_tex), check_existing=True)
        nt.links.new(et.outputs['Color'], bsdf.inputs['Emission Color'])
        bsdf.inputs['Emission Strength'].default_value = spec.get('emissive_strength', 1.5)
    return m


def export_fbx(ob, path: Path):
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    t = ob.modifiers.new('Tri', 'TRIANGULATE')
    bpy.ops.object.modifier_apply(modifier=t.name)
    bpy.ops.export_scene.fbx(
        filepath=str(path),
        use_selection=True,
        object_types={'MESH'},
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',
        axis_up='Z',
        bake_anim=False,
        mesh_smooth_type='FACE',
    )
    return len(ob.data.polygons)


def render_qa(tag: str, views: list[tuple[str, tuple[float, float, float], tuple[float, float, float]]], lens: float = 28.0):
    """Render CPU Cycles QA previews (Three coords -> Blender) without touching export assets."""
    QA_DIR.mkdir(parents=True, exist_ok=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 24
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = max(2, (os.cpu_count() or 4) - 4)
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    try:
        sc.view_settings.view_transform = 'AgX'
    except TypeError:
        pass
    w = bpy.data.worlds.new('QA_World')
    sc.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (0.35, 0.42, 0.52, 1.0)
    w.node_tree.nodes['Background'].inputs[1].default_value = 0.85

    sun = bpy.data.objects.new('QA_Sun', bpy.data.lights.new('QA_Sun', 'SUN'))
    sc.collection.objects.link(sun)
    sun.data.energy = 3.5
    sun.rotation_euler = (math.radians(48), 0.0, math.radians(-135))

    key = bpy.data.objects.new('QA_Fill', bpy.data.lights.new('QA_Fill', 'AREA'))
    sc.collection.objects.link(key)
    key.data.energy = 120.0
    key.data.size = 4.0
    key.location = Vector((-4.0, 2.0, 3.0))

    cam = bpy.data.objects.new('QA_Cam', bpy.data.cameras.new('QA_Cam'))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.lens = lens

    def B(p):
        return Vector((p[0], -p[2], p[1]))

    for vname, eye, at in views:
        cam.location = B(eye)
        cam.rotation_euler = (B(at) - B(eye)).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = str(QA_DIR / f'{tag}_{vname}.png')
        bpy.ops.render.render(write_still=True)

    for obj in (sun, key, cam):
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.worlds.remove(w)
