"""Mesa Diner V2: Tom's Tripo shell fitted to the measured plan, with real openings and a grey-box interior, for Unreal.

blender -b -t 4 --python-exit-code 1 --python prepare.py

No rendering. The Tripo source is private (paid plan): read from S47_MESA_DINER_V2_SRC (default Tom's desktop folder below; the FBX
with its .fbm folder of 4K basecolor beside it, only read, SHA256 checked before and after). Everything written goes to
S47_MESA_DINER_V2_OUT (default ~/Assets/mesadinerv2-unreal): one FBX per part with its UCX_ collision boxes, the editable
MesaDinerV2.blend, a 2K basecolor PNG for the shell, and manifest.json (parts, slots, hinges, measures read back) for
import_assets.py. Nothing of it goes in Git.

Frame: the old kit's Blender site frame (Tools/mesadiner/README.md), so the new parts stand on the same root with the same transform:
bx = 2 - y, by = x - 9, bz = h from the plan's (x, y, h) (plan.py). Parts are pivoted at the site origin, except the two hinged
public/rear leaves (D02, D03), pivoted on their hinge, baked open (runtime yaw 0, as the old door). The FBX recipe gives Unreal
(100 bx, -100 by, 100 bz).

Parts: Shell (the Tripo exterior, warped piecewise so its walls meet the 18 x 10 m outer faces, the fascia 0.25 m beyond, the eave at
3.60; faces inside the rooms, in the openings and the plinth/porch beyond the walls removed), Walls (the inner leaf of the exterior
walls, reveals and window mullions, the kitchen wall with D04/D05/D06 and the serving hatch, the toilet partition, the ceiling at
2.85), Floor (the hall/kitchen floor, the side apron x 18..20.75 y 3.90..7.00, the D03 landing), Counter, Booths (window booths and
the mid row with high opaque backs), Kitchen (back counter, range, toilet fixtures), Glass (front panes), DoorD02 (with its glass panel),
DoorD03, DoorsStaff (D04-D06, baked open). Material slots are named after the old kit's own materials (/Game/MesaDiner/Materials),
which import_assets.py binds when they exist; the shell's slot is its own (M_MesaV2_Tripo, the Tripo basecolor).
"""
from pathlib import Path
import hashlib
import json
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plan as P  # noqa: E402

SRC = Path(os.environ.get('S47_MESA_DINER_V2_SRC', '/home/tom/Desktop/SIGNAL 47/3D MODELLER/Tripo-eksport-2026-11-15/Bygg/S47_Mesa_Diner'))
OUT = Path(os.environ.get('S47_MESA_DINER_V2_OUT', str(Path.home() / 'Assets/mesadinerv2-unreal')))
FBX_NAME = 'S47_Mesa_Diner.fbx'
DEST = '/Game/Licensed/Tripo20261115/Diner'
REUSE = '/Game/MesaDiner/Materials/'

# Raw Tripo (normalised, Blender Z up) -> plan. Read from the source's vertices (README "Tripo-kilden"): the front (windows, the
# porch slab) faces raw -X with its wall at -0.3375, the back wall +0.4294; the side walls at raw y -0.4539 (east, toward the side
# door) and +0.4373 (west); roof edge +-0.481 / +-0.4998; the roof's underside at raw z ~0.235, its top 0.303.
WARP_Y = ([-0.481, -0.3375, 0.4294, 0.481], [-P.OVERHANG, 0.0, 10.0, 10.0 + P.OVERHANG])          # raw x -> plan y
WARP_X = ([-0.4998, -0.4539, 0.4373, 0.4998], [18.0 + P.OVERHANG, 18.0, 0.0, -P.OVERHANG])          # raw y -> plan x
WARP_H = ([0.0, 0.235, 0.3032], [0.0, P.ROOF_UNDER, P.EAVE])                                           # raw z -> h

COLOURS = {  # fallbacks when the old kit's material is not in the project (linear)
    'M_Mesa_WallCream': (.78, .72, .60), 'M_Mesa_Ceiling': (.82, .80, .74), 'M_Mesa_Wood': (.32, .20, .12),
    'M_Mesa_TealPaint': (.10, .32, .32), 'M_Mesa_CheckerFloor': (.55, .55, .52), 'M_Mesa_Concrete': (.52, .50, .46),
    'M_Mesa_TealTile': (.12, .40, .40), 'M_Mesa_Formica': (.80, .74, .62), 'M_Mesa_Vinyl': (.45, .08, .07),
    'M_Mesa_Chrome': (.75, .75, .75), 'M_Mesa_Ceramic': (.90, .90, .88), 'M_Mesa_FacadeGlass': (.20, .24, .25),
    'M_Mesa_DarkMetal': (.12, .12, .12),
}


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def site(x, y, h):
    return Vector(P.site(x, y, h))


# ---------------------------------------------------------------- grey-box kit
class Kit:
    """Boxes in plan metres, written in the site frame; one material slot name per face; UVs box-projected at 1 m."""

    def __init__(self, name):
        self.name, self.v, self.f, self.m, self.ucx = name, [], [], [], []

    def box(self, x0, x1, y0, y1, h0, h1, mat, skip=(), ucx=True):
        if x1 - x0 < 1e-4 or y1 - y0 < 1e-4 or h1 - h0 < 1e-4:
            return
        b = len(self.v)
        for (x, y, h) in [(x0, y0, h0), (x1, y0, h0), (x1, y1, h0), (x0, y1, h0), (x0, y0, h1), (x1, y0, h1), (x1, y1, h1), (x0, y1, h1)]:
            self.v.append(tuple(site(x, y, h)))
        faces = {'-h': (0, 3, 2, 1), '+h': (4, 5, 6, 7), '-y': (0, 1, 5, 4), '+x': (1, 2, 6, 5), '+y': (2, 3, 7, 6), '-x': (3, 0, 4, 7)}
        for k, q in faces.items():
            if k not in skip:
                self.f.append(tuple(b + i for i in q))
                self.m.append(mat)
        if ucx:
            self.ucx.append((x0, x1, y0, y1, h0, h1))

    def object(self, pivot=(0.0, 0.0, 0.0)):
        mesh = bpy.data.meshes.new(self.name)
        piv = Vector(pivot)
        mesh.from_pydata([tuple(Vector(v) - piv) for v in self.v], [], self.f)
        slots = sorted(set(self.m))
        for s in slots:
            mesh.materials.append(material(s))
        for poly, s in zip(mesh.polygons, self.m):
            poly.material_index = slots.index(s)
        uv = mesh.uv_layers.new(name='UVMap')
        for poly in mesh.polygons:
            n = poly.normal
            ax = max(range(3), key=lambda i: abs(n[i]))
            for li in poly.loop_indices:
                co = mesh.vertices[mesh.loops[li].vertex_index].co + piv
                a, b = [co[i] for i in range(3) if i != ax]
                uv.data[li].uv = (a, b)
        mesh.validate()
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        hulls = []
        for i, (x0, x1, y0, y1, h0, h1) in enumerate(self.ucx):
            k = Kit('UCX_%s_%02d' % (self.name, i))
            k.box(x0, x1, y0, y1, h0, h1, 'UCX', ucx=False)
            hm = bpy.data.meshes.new(k.name)
            hm.from_pydata([tuple(Vector(v) - piv) for v in k.v], [], k.f)
            ho = bpy.data.objects.new(k.name, hm)
            bpy.context.scene.collection.objects.link(ho)
            hulls.append(ho)
        return obj, hulls


MATERIALS = {}


def material(name):
    if name in MATERIALS:
        return MATERIALS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get('Principled BSDF')
    if bsdf and name in COLOURS:
        bsdf.inputs['Base Color'].default_value = (*COLOURS[name], 1)
    MATERIALS[name] = m
    return m


def wall_with_holes(k, along_x, fixed0, fixed1, a0, a1, holes, top, mat):
    """A wall along x (or y) between fixed0..fixed1 across, a0..a1 along, floor to top, with holes (b0, b1, sill, head)."""
    def put(b0, b1, h0, h1):
        if along_x:
            k.box(b0, b1, fixed0, fixed1, h0, h1, mat)
        else:
            k.box(fixed0, fixed1, b0, b1, h0, h1, mat)
    at = a0
    for b0, b1, sill, head in sorted(holes):
        put(at, b0, 0, top)
        put(b0, b1, 0, sill)
        put(b0, b1, head, top)
        at = b1
    put(at, a1, 0, top)


def frame(k, along_x, fixed0, fixed1, b0, b1, sill, head, mat, t=0.06):
    """Reveal lining round an exterior opening, outside its clear size, through the wall's depth."""
    if along_x:
        k.box(b0 - t, b0, fixed0, fixed1, sill, head + t, mat)
        k.box(b1, b1 + t, fixed0, fixed1, sill, head + t, mat)
        k.box(b0 - t, b1 + t, fixed0, fixed1, head, head + t, mat)
        if sill > 0:
            k.box(b0 - t, b1 + t, fixed0 - .04, fixed1, sill - t, sill, mat)
    else:
        k.box(fixed0, fixed1, b0 - t, b0, sill, head + t, mat)
        k.box(fixed0, fixed1, b1, b1 + t, sill, head + t, mat)
        k.box(fixed0, fixed1, b0 - t, b1 + t, head, head + t, mat)


def build_walls():
    k = Kit('SM_MesaV2_Walls')
    W, inner = P.WALL, 0.05          # the inner leaf is the inside 5 cm of the 20 cm wall; the Tripo shell is its outside
    x0, x1, y0, y1 = P.OUTER
    top = P.CLEAR
    op = lambda wall: [(o['a0'], o['a1'], 0.0, o['head']) for o in P.OPENINGS if o['wall'] == wall]
    windows = [(a, b, P.WINDOW_SILL, P.WINDOW_HEAD) for a, b in P.WINDOWS]
    wall_with_holes(k, True, y0 + W - inner, y0 + W, x0 + W, x1 - W, op('front') + windows, top, 'M_Mesa_WallCream')
    wall_with_holes(k, True, y1 - W, y1 - W + inner, x0 + W, x1 - W, op('back'), top, 'M_Mesa_WallCream')
    wall_with_holes(k, False, x0 + W - inner, x0 + W, y0 + W, y1 - W, [], top, 'M_Mesa_WallCream')
    wall_with_holes(k, False, x1 - W, x1 - W + inner, y0 + W, y1 - W, op('east'), top, 'M_Mesa_WallCream')
    # reveals through the full wall (they close the gap between the Tripo skin and the inner leaf)
    for b0, b1, sill, head in op('front') + windows:
        frame(k, True, y0, y0 + W, b0, b1, sill, head, 'M_Mesa_Wood' if sill == 0 else 'M_Mesa_TealPaint')
    for b0, b1, sill, head in op('back'):
        frame(k, True, y1 - W, y1, b0, b1, sill, head, 'M_Mesa_Wood')
    for b0, b1, sill, head in op('east'):
        frame(k, False, x1 - W, x1, b0, b1, sill, head, 'M_Mesa_Wood')
    # mullions in the front windows, about every 1.6 m
    for a, b in P.WINDOWS:
        n = max(1, round((b - a) / 1.6))
        for i in range(1, n):
            c = a + (b - a) * i / n
            k.box(c - .03, c + .03, y0 + .02, y0 + .14, P.WINDOW_SILL, P.WINDOW_HEAD, 'M_Mesa_TealPaint')
    # kitchen wall with the staff/toilet doors and the serving hatch; the toilet partition; the ceiling
    hs = [(o['a0'], o['a1'], 0.0, o['head']) for o in P.OPENINGS if o['wall'] == 'kitchen'] + [(P.HATCH[0], P.HATCH[1], P.HATCH[2], P.HATCH[3])]
    wall_with_holes(k, True, P.KITCHEN_Y, P.KITCHEN_Y + P.PARTITION, x0 + W, x1 - W, hs, top, 'M_Mesa_WallCream')
    for o in P.OPENINGS:
        if o['wall'] == 'kitchen':
            frame(k, True, P.KITCHEN_Y, P.KITCHEN_Y + P.PARTITION, o['a0'], o['a1'], 0.0, o['head'], 'M_Mesa_Wood', t=.04)
    k.box(P.TOILET_X, P.TOILET_X + P.PARTITION, P.KITCHEN_Y + P.PARTITION, y1 - W, 0, top, 'M_Mesa_WallCream')
    k.box(x0 + W - inner, x1 - W + inner, y0 + W - inner, y1 - W + inner, top, top + .05, 'M_Mesa_Ceiling')
    return k


def build_floor():
    k = Kit('SM_MesaV2_Floor')
    x0, x1, y0, y1 = P.OUTER
    k.box(x0, x1, y0, y1, -0.15, 0.0, 'M_Mesa_CheckerFloor')
    a = P.APRON
    k.box(a[0], a[1], a[2], a[3], -P.SKIRT, 0.0, 'M_Mesa_Concrete')
    # a plinth band round the outer walls (the Tripo skin starts a few cm up once its own plinth and porch are cut away)
    for wx0, wx1, wy0, wy1, wall in P.walls():
        if wall in ('front', 'back', 'west', 'east'):
            grow = lambda v0, v1, lo, hi: (v0 - .02 if v0 <= lo + 1e-6 else v0, v1 + .02 if v1 >= hi - 1e-6 else v1)
            gx0, gx1 = grow(wx0, wx1, x0, x1)
            gy0, gy1 = grow(wy0, wy1, y0, y1)
            k.box(gx0, gx1, gy0, gy1, -0.15, 0.12, 'M_Mesa_Concrete', ucx=False)
    d03 = next(o for o in P.OPENINGS if o['id'] == 'D03')
    k.box(d03['a0'] - .50, d03['a1'] + .50, y1, y1 + 1.40, -P.SKIRT, 0.0, 'M_Mesa_Concrete')
    return k


def build_counter():
    k = Kit('SM_MesaV2_Counter')
    x0, x1, y0, y1, top = P.COUNTER
    k.box(x0, x1, y0 + .08, y1, 0.0, top - .05, 'M_Mesa_TealTile')
    k.box(x0, x1, y0, y1, top - .05, top, 'M_Mesa_Formica')
    k.box(x0 + .05, x1 - .05, y0 + .04, y0 + .08, .10, .14, 'M_Mesa_Chrome')   # foot rail
    return k


def booth_row(k, x0, x1, y0, y1, bays, back_heights, end_t):
    """Bays along x; a back at each divider (heights per divider), a bench either side of it, a table in the middle of each bay."""
    w = (x1 - x0) / bays
    for i in range(bays + 1):
        d = x0 + i * w
        t = end_t if i in (0, bays) else .08
        a, b = (d, d + t) if i == 0 else (d - t, d) if i == bays else (d - t / 2, d + t / 2)
        k.box(a, b, y0, y1, 0.0, back_heights[i], 'M_Mesa_Vinyl')
    for i in range(bays):
        b0, b1 = x0 + i * w, x0 + (i + 1) * w
        k.box(b0 + .06, b0 + .52, y0, y1, 0.0, .45, 'M_Mesa_Vinyl')
        k.box(b1 - .52, b1 - .06, y0, y1, 0.0, .45, 'M_Mesa_Vinyl')
        c = (b0 + b1) / 2
        tw = min(.80, (b1 - b0) - 1.30)
        k.box(c - tw / 2, c + tw / 2, y0 + .08, y1 - .08, .73, .765, 'M_Mesa_Formica')
        k.box(c - .05, c + .05, (y0 + y1) / 2 - .05, (y0 + y1) / 2 + .05, 0.0, .73, 'M_Mesa_Chrome', ucx=False)


def build_booths():
    k = Kit('SM_MesaV2_Booths')
    for x0, x1, y0, y1, bays in P.WINDOW_BOOTHS:
        booth_row(k, x0, x1, y0, y1, bays, [P.BACK_LOW] * (bays + 1), .08)
    x0, x1, y0, y1, bays = P.MID_BOOTHS
    heights = [P.END_PANEL if i in (0, bays) else P.BACK_HIGH if i in P.HIGH_DIVIDERS else P.BACK_LOW for i in range(bays + 1)]
    booth_row(k, x0, x1, y0, y1, bays, heights, .12)
    return k


def build_kitchen():
    k = Kit('SM_MesaV2_Kitchen')
    for x0, x1, y0, y1, h, _ in P.KITCHEN_FIXTURES:
        k.box(x0, x1, y0, y1, 0.0, h - .04, 'M_Mesa_Chrome')
        k.box(x0, x1, y0, y1, h - .04, h, 'M_Mesa_DarkMetal')
    for x0, x1, y0, y1, h, _ in P.TOILET_FIXTURES:
        k.box(x0, x1, y0, y1, 0.0, h, 'M_Mesa_Ceramic')
    return k


def build_glass():
    k = Kit('SM_MesaV2_Glass')
    for a, b in P.WINDOWS:
        k.box(a, b, .08, .09, P.WINDOW_SILL, P.WINDOW_HEAD, 'M_Mesa_FacadeGlass', ucx=False)
    return k


def leaf(k, o, glass=None):
    """A leaf baked open by o['open_deg'] about its hinge, as plan boxes (90 degrees: perpendicular to its wall)."""
    hx, hy = o['hinge']
    w = (o['a1'] - o['a0']) - .04
    t = .045
    if o['wall'] == 'east':      # out: along +x, on the jamb's north side
        k.box(hx, hx + w, hy, hy + t, 0.0, o['head'] - .02, 'M_Mesa_TealPaint')
        if glass is not None:
            glass.box(hx + .25, hx + w - .25, hy - .002, hy + t + .002, 1.0, 1.85, 'M_Mesa_FacadeGlass', ucx=False)
    elif o['wall'] == 'back':    # out: along +y, west of its (west) jamb, clear of the landing's way east
        k.box(hx - t, hx, hy, hy + w, 0.0, o['head'] - .02, 'M_Mesa_TealPaint')
    else:                        # kitchen wall, in: along +y from the wall's kitchen face
        sx = hx - t if o['id'] == 'D04' else hx
        k.box(sx, sx + t, hy, hy + w, 0.0, o['head'] - .02, 'M_Mesa_Wood')


# ---------------------------------------------------------------- the Tripo shell
def interp(v, pts):
    return np.interp(v, pts[0], pts[1])


def build_shell(fbx):
    bpy.ops.import_scene.fbx(filepath=str(fbx))
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH' and not o.name.startswith(('SM_', 'UCX_'))]
    if len(meshes) != 1:
        raise RuntimeError('expected one Tripo mesh, found %d' % len(meshes))
    obj = meshes[0]
    for o in [o for o in bpy.context.scene.objects if o.type != 'MESH']:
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
        raise RuntimeError('no basecolor image (keep the .fbm folder beside the FBX)')
    raw = np.empty(len(obj.data.vertices) * 3)
    obj.data.vertices.foreach_get('co', raw)
    raw = raw.reshape(-1, 3)
    raw_lo, raw_hi = raw.min(0), raw.max(0)
    x = interp(raw[:, 1], WARP_X)
    y = interp(raw[:, 0], WARP_Y)
    h = interp(raw[:, 2], WARP_H)
    co = np.stack([2.0 - y, x - 9.0, h], axis=1)
    obj.data.vertices.foreach_set('co', co.ravel())
    obj.data.update()
    # cut and remove: openings, rooms, the plinth and porch beyond the walls
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    cuts = []
    for o in P.OPENINGS:
        if o['wall'] in ('front', 'back'):
            cuts += [('x', o['a0']), ('x', o['a1']), ('h', o['head'])]
        elif o['wall'] == 'east':
            cuts += [('y', o['a0']), ('y', o['a1']), ('h', o['head'])]
    for a, b in P.WINDOWS:
        cuts += [('x', a), ('x', b), ('h', P.WINDOW_SILL), ('h', P.WINDOW_HEAD)]
    for axis, v in cuts:
        if axis == 'x':
            co_, no = site(v, 0, 0), Vector((0, 1, 0))
        elif axis == 'y':
            co_, no = site(0, v, 0), Vector((1, 0, 0))
        else:
            co_, no = Vector((0, 0, v)), Vector((0, 0, 1))
        geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
        bmesh.ops.bisect_plane(bm, geom=geom, plane_co=co_, plane_no=no)
    holes = []
    for o in P.OPENINGS:
        if o['wall'] == 'front':
            holes.append((o['a0'], o['a1'], -0.6, 0.45, 0.0, o['head']))
        elif o['wall'] == 'back':
            holes.append((o['a0'], o['a1'], 9.55, 10.6, 0.0, o['head']))
        elif o['wall'] == 'east':
            holes.append((17.55, 18.6, o['a0'], o['a1'], 0.0, o['head']))
    for a, b in P.WINDOWS:
        holes.append((a, b, -0.6, 0.45, P.WINDOW_SILL, P.WINDOW_HEAD))
    x0, x1, y0, y1 = P.OUTER
    dead = []
    for f in bm.faces:
        c = f.calc_center_median()
        px, py, ph = c.y + 9.0, 2.0 - c.x, c.z
        inside = 0.15 < px < 17.85 and 0.15 < py < 9.85 and 0.02 < ph < P.ROOF_UNDER - 0.05
        hole = any(a <= px <= b and c0 <= py <= c1 and h0 - 1e-3 <= ph <= h1 + 1e-3 for a, b, c0, c1, h0, h1 in holes)
        beyond = (px < x0 - .06 or px > x1 + .06 or py < y0 - .06 or py > y1 + .06) and ph < P.ROOF_UNDER - .3
        below = ph < -0.01
        if inside or hole or beyond or below:
            dead.append(f)
    bmesh.ops.delete(bm, geom=dead, context='FACES')
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()
    if obj.data.has_custom_normals:
        bpy.context.view_layer.objects.active = obj
        bpy.ops.mesh.customdata_custom_splitnormals_clear()
    for p in obj.data.polygons:
        p.use_smooth = True
    obj.data.set_sharp_from_angle(angle=math.radians(35))
    obj.name = obj.data.name = 'SM_MesaV2_Shell'
    mat = bpy.data.materials.new('M_MesaV2_Tripo')
    mat.use_nodes = True
    tex = mat.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image = image
    mat.node_tree.links.new(tex.outputs['Color'], mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    uvs = obj.data.uv_layers
    if uvs and uvs[0].name != 'UVMap':
        uvs[0].name = 'UVMap'
    # its UCX: the roof slab and the exterior walls with their openings (the walk is held by the game's own boxes)
    k = Kit('SM_MesaV2_Shell')
    k.box(-P.OVERHANG, 18 + P.OVERHANG, -P.OVERHANG, 10 + P.OVERHANG, P.ROOF_UNDER, P.EAVE, 'UCX')
    for wx0, wx1, wy0, wy1, _ in P.walls():
        if _ in ('front', 'back', 'west', 'east'):
            k.box(wx0, wx1, wy0, wy1, 0.0, P.ROOF_UNDER, 'UCX')
    hulls = []
    for i, (a, b, c, d, e, f) in enumerate(k.ucx):
        kk = Kit('UCX_SM_MesaV2_Shell_%02d' % i)
        kk.box(a, b, c, d, e, f, 'UCX', ucx=False)
        hm = bpy.data.meshes.new(kk.name)
        hm.from_pydata(kk.v, [], kk.f)
        ho = bpy.data.objects.new(kk.name, hm)
        bpy.context.scene.collection.objects.link(ho)
        hulls.append(ho)
    return obj, hulls, image, {'raw_lo': [round(float(v), 4) for v in raw_lo], 'raw_hi': [round(float(v), 4) for v in raw_hi],
                               'removed_faces': len(dead), 'faces': len(obj.data.polygons)}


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


# ---------------------------------------------------------------- read back
def bvh_of(objs):
    deps = bpy.context.evaluated_depsgraph_get()
    verts, polys = [], []
    for o in objs:
        m = o.evaluated_get(deps).to_mesh()
        off = len(verts)
        mw = o.matrix_world
        verts += [tuple(mw @ v.co) for v in m.vertices]
        polys += [tuple(off + i for i in p.vertices) for p in m.polygons]
        o.evaluated_get(deps).to_mesh_clear()
    return BVHTree.FromPolygons(verts, polys)


def ray(tree, a, d, far=40.0):
    """Distance to the first face along d; nan when nothing is hit (a measure that reads nan is a failure in the manifest)."""
    hit = tree.ray_cast(Vector(a), Vector(d).normalized(), far)
    return float('nan') if hit[0] is None else (hit[0] - Vector(a)).length


def read_back(objs):
    """Measures from the built geometry, not from the plan: clear height and width of every opening, floor and ceiling, eave."""
    tree = bvh_of(objs)
    out = {'openings': {}}
    up, down = (0, 0, 1), (0, 0, -1)
    for o in P.OPENINGS:
        mid = (o['a0'] + o['a1']) / 2
        if o['wall'] == 'front':
            pt, across = (mid, 0.10), (0, 1, 0)
        elif o['wall'] == 'back':
            pt, across = (mid, 9.90), (0, 1, 0)
        elif o['wall'] == 'east':
            pt, across = (17.90, mid), (1, 0, 0)
        else:
            pt, across = (mid, P.KITCHEN_Y + P.PARTITION / 2), (0, 1, 0)
        base = site(pt[0], pt[1], 0.02)
        head = ray(tree, base, up, 5.0)
        # width at 1.0 m: from the middle to each jamb, along the wall
        along = site(1, 0, 0) - site(0, 0, 0) if o['wall'] != 'east' else site(0, 1, 0) - site(0, 0, 0)
        c = site(pt[0], pt[1], 1.0)
        width = ray(tree, c, along, 3) + ray(tree, c, -along, 3)
        out['openings'][o['id']] = {'clear_head_m': round(head + 0.02, 3), 'clear_width_m': round(width, 3)}
    out['floor_top_m'] = round(1.0 - ray(tree, site(9.0, 2.6, 1.0), down), 3)
    out['ceiling_m'] = round(1.5 + ray(tree, site(9.0, 2.6, 1.5), up), 3)
    a = P.APRON
    out['apron_top_m'] = round(1.0 - ray(tree, site(a[1] - .05, (a[2] + a[3]) / 2, 1.0), down), 3)
    out['apron_edge_x_m'] = round(18.3 + ray(tree, site(18.3, 4.2, -0.3), site(1, 0, 0) - site(0, 0, 0), 5) , 3)
    # aisles at 0.9 m: across from furniture to furniture
    yax = site(0, 1, 0) - site(0, 0, 0)
    xax = site(1, 0, 0) - site(0, 0, 0)
    # (x 5.7: on a window-booth bench and a mid-row bench; the counter's lip at 0.97 m is its nearest face)
    out['front_aisle_m'] = round(ray(tree, site(5.7, 2.6, .3), -yax, 5) + ray(tree, site(5.7, 2.6, .3), yax, 5), 3)
    out['counter_aisle_m'] = round(ray(tree, site(5.7, 5.7, .3), -yax, 5) + ray(tree, site(5.7, 5.7, .97), yax, 5), 3)
    out['east_cross_m'] = round(ray(tree, site(15.8, 4.2, .3), -xax, 5) + 1.07, 3)   # to the jukebox's west face (16.87, not in this kit)
    out['mid_booth_back_m'] = round(1.6 - ray(tree, site(8.90, 4.2, 1.6), down, 2), 3)
    out['end_panel_m'] = round(1.6 - ray(tree, site(3.05, 4.2, 1.6), down, 2), 3)
    co = []
    for o in objs:
        if o.name == 'SM_MesaV2_Shell':
            co = np.array([tuple(o.matrix_world @ v.co) for v in o.data.vertices])
    if len(co):
        out['shell_site_lo'] = [round(float(v), 3) for v in co.min(0)]
        out['shell_site_hi'] = [round(float(v), 3) for v in co.max(0)]
        out['eave_m'] = round(float(co[:, 2].max()), 3)
        # the walls' outer faces at mid height, from outside in
        out['outer_faces_plan'] = {
            'front_y': round(-1.0 + ray(tree, site(7.9, -1.0, 1.6), yax), 3),
            'back_y': round(11.0 - ray(tree, site(5.0, 11.0, 1.6), -yax), 3),
            'west_x': round(-1.0 + ray(tree, site(-1.0, 4.0, 1.6), xax), 3),
            'east_x': round(19.0 - ray(tree, site(19.0, 2.0, 1.6), -xax), 3),
        }
    return out


# ---------------------------------------------------------------- main
def export(obj, hulls, name, pivot_note):
    bpy.ops.object.select_all(action='DESELECT')
    for o in [obj] + hulls:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obj
    tri = obj.modifiers.new('StaticTriangles', 'TRIANGULATE')
    bpy.ops.object.modifier_apply(modifier=tri.name)
    fbx = OUT / (name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z', bake_anim=False,
                             mesh_smooth_type='FACE', use_tspace=True, path_mode='STRIP', embed_textures=False)
    co = np.array([v.co[:] for v in obj.data.vertices])
    return {'name': name, 'fbx': fbx.name, 'pivot': pivot_note, 'triangles': len(obj.data.polygons), 'ucx': len(hulls),
            'bounds_blender_m': [[round(float(v), 4) for v in co.min(0)], [round(float(v), 4) for v in co.max(0)]],
            'size_m': [round(float(v), 4) for v in (co.max(0) - co.min(0))],
            'slots': [m.name for m in obj.data.materials]}


def main():
    bad = P.check()
    if bad:
        raise RuntimeError('plan: ' + '; '.join(bad))
    fbx = SRC / FBX_NAME
    if not fbx.is_file():
        raise RuntimeError('missing source %s (S47_MESA_DINER_V2_SRC)' % fbx)
    sources = [fbx] + sorted((SRC / (fbx.stem + '.fbm')).glob('*'))
    before = {p.name: sha(p) for p in sources}
    OUT.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    shell, shell_hulls, image, shell_info = build_shell(fbx)
    tex_size = save_texture(image, OUT / 'shell_base_color.png')
    parts = [(shell, shell_hulls, 'site origin')]
    for b in (build_walls, build_floor, build_counter, build_booths, build_kitchen):
        k = b()
        parts.append(k.object() + ('site origin',))
    staff = Kit('SM_MesaV2_DoorsStaff')
    hinged = []
    for o in P.OPENINGS:
        if o['id'] in ('D04', 'D05', 'D06'):
            leaf(staff, o)
        elif o['id'] in ('D02', 'D03'):
            k = Kit('SM_MesaV2_Door' + o['id'])
            leaf(k, o, k if o['id'] == 'D02' else None)   # D02's glass panel is in its own leaf (a second slot)
            piv = tuple(site(o['hinge'][0], o['hinge'][1], 0.0))
            obj, hulls = k.object(pivot=piv)
            obj.location = piv
            for hh in hulls:
                hh.location = piv
            hinged.append((obj, hulls, o))
    parts.append(staff.object() + ('site origin',))
    gk = build_glass()
    parts.append(gk.object() + ('site origin',))
    bpy.context.view_layer.update()
    measures = read_back([p[0] for p in parts] + [h[0] for h in hinged])
    rows = []
    for obj, hulls, note in parts:
        rows.append(export(obj, hulls, obj.name, note))
    for obj, hulls, o in hinged:
        loc = tuple(obj.location)
        obj.location = (0, 0, 0)
        for hh in hulls:
            hh.location = (0, 0, 0)
        r = export(obj, hulls, obj.name, 'hinge')
        r['hinge_plan'] = list(o['hinge'])
        r['hinge_site_m'] = [round(v, 4) for v in loc]
        rows.append(r)
        obj.location = loc
        for hh in hulls:
            hh.location = loc
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'MesaDinerV2.blend'), copy=True)
    after = {p.name: sha(p) for p in sources}
    if before != after:
        raise RuntimeError('the Tripo source changed while it was read')
    materials = []
    for name in sorted({s for r in rows for s in r['slots']}):
        if name == 'M_MesaV2_Tripo':
            materials.append({'slot': name, 'name': name, 'roughness': .85, 'metallic': 0, 'specular': .35,
                              'textures': {'base_color': 'shell_base_color.png'}})
        else:
            materials.append({'slot': name, 'name': name.replace('M_Mesa_', 'M_MesaV2_'), 'reuse': REUSE + name + '.' + name,
                              'base_color': list(COLOURS.get(name, (.5, .5, .5))) + [1], 'roughness': .7, 'metallic': .8 if name == 'M_Mesa_Chrome' else 0,
                              'specular': .4, 'two_sided': name == 'M_Mesa_FacadeGlass'})
    manifest = {'version': 1, 'source': "Tom's Tripo export of 15 November 2026 (paid plan, private; never in Git)", 'dest': DEST,
                'frame': 'old Mesa kit site frame: bx = 2 - y, by = x - 9, bz = h (plan.py); Unreal (100x, -100y, 100z)',
                'source_sha256': before, 'texture_size': tex_size, 'shell': shell_info, 'parts': rows, 'materials': materials,
                'measures': measures, 'plan_check': 'OK'}
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + '\n')
    print('MESADINERV2 MEASURES ' + json.dumps(measures), flush=True)
    print('MESADINERV2 PREPARED %d parts' % len(rows), flush=True)


if __name__ == '__main__':
    main()
