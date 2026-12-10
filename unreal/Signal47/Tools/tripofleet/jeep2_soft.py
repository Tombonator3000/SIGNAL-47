"""Jeep 2: CPU-only layout preview (numpy z-buffer, no render engine, no GPU).

For checking layout and proportions while the game or a delivery holds the GPU:
  blender -b jeep2-cab.blend -P jeep2_soft.py -- <tag> [--ext]
Flat material colours, one light, label textures sampled; not a look-dev picture.
"""
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

W, H = 1280, 720
CULL = '--cull' in sys.argv   # paint back faces magenta (Unreal culls them)
BASE = {'DashBlack': (.24, .24, .235), 'Cream': (.86, .80, .62), 'Vinyl': (.17, .16, .15), 'Rubber': (.11, .11, .11),
        'Steel': (.50, .50, .49), 'Chrome': (.74, .74, .73), 'Plastic': (.13, .13, .14), 'MirrorGlass': (.55, .6, .65),
        'Tyre': (.07, .07, .07), 'Lamp': (.9, .88, .8), 'Amber': (.9, .5, .1), 'Red': (.7, .1, .08), 'Grey': (.35, .35, .35),
        'HeadLens': (.9, .9, .85), 'AuxLens': (.9, .9, .85), 'TailRed': (.7, .1, .08), 'Green': (.1, .35, .2),
        'BarGrey': (.22, .22, .23), 'RimWhite': (.78, .77, .72), 'Grille': (.10, .10, .11),
        'BakedDash': (.18, .18, .18), 'BakedFloor': (.16, .16, .16), 'BakedBody': (.84, .78, .60), 'BakedWheels': (.25, .25, .25), 'BakedExtras': (.25, .25, .25)}
SKIP = ('Glass', 'Lens', 'LampGlass')


def key_of(name):
    if name.startswith('MI_JeepMirrorGlass'): return 'MirrorGlass'
    return name.replace('M_Jeep2_', '')


def gather():
    tris = []; dg = bpy.context.evaluated_depsgraph_get()
    for obj in bpy.context.scene.objects:
        if obj.type != 'MESH' or obj.hide_render: continue
        me = obj.evaluated_get(dg).to_mesh(); me.calc_loop_triangles(); M = obj.matrix_world
        co = np.array([M @ v.co for v in me.vertices]); uv = me.uv_layers.active
        for t in me.loop_triangles:
            name = key_of(obj.material_slots[t.material_index].material.name) if obj.material_slots else 'Grey'
            if name in SKIP or (name == 'Glass'): continue
            uvs = [tuple(uv.data[i].uv) for i in t.loops] if uv else [(0, 0)] * 3
            tris.append((co[list(t.vertices)], name, uvs))
    return tris


def texture(path):
    im = bpy.data.images.load(str(path), check_existing=True); w, h = im.size
    px = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4); return px


def draw(tris, at, target, fov, out, tex):
    at, target = Vector(at), Vector(target); f = (target - at).normalized(); r = f.cross(Vector((0, 0, 1))).normalized(); u = r.cross(f)
    R = np.array([r, u, f]); k = (W / 2) / math.tan(math.radians(fov) / 2)
    color = np.tile(np.array([.56, .56, .57], dtype=np.float32), (H, W, 1)); zbuf = np.full((H, W), 1e9, dtype=np.float32)
    light = np.array(Vector((-.35, -.5, .8)).normalized())
    order = sorted(tris, key=lambda t: t[1] in ('Labels', 'LiveAtlas', 'LedRed', 'Decal'))
    for P, name, uvs in order:
        c = (P - np.array(at)) @ R.T
        if (c[:, 2] < .04).any(): continue
        sx = c[:, 0] / c[:, 2] * k + W / 2; sy = H / 2 - c[:, 1] / c[:, 2] * k
        x0, x1 = int(max(0, math.floor(sx.min()))), int(min(W - 1, math.ceil(sx.max())))
        y0, y1 = int(max(0, math.floor(sy.min()))), int(min(H - 1, math.ceil(sy.max())))
        if x0 > x1 or y0 > y1: continue
        den = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
        if abs(den) < 1e-9: continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5)
        a = ((sy[1] - sy[2]) * (xs - sx[2]) + (sx[2] - sx[1]) * (ys - sy[2])) / den
        b = ((sy[2] - sy[0]) * (xs - sx[2]) + (sx[0] - sx[2]) * (ys - sy[2])) / den
        g = 1 - a - b; inside = (a >= 0) & (b >= 0) & (g >= 0)
        if not inside.any(): continue
        iz = a / c[0, 2] + b / c[1, 2] + g / c[2, 2]; z = 1 / np.maximum(iz, 1e-9)
        textured = name in tex; bias = .004 if textured else 0
        sub_z = zbuf[y0:y1 + 1, x0:x1 + 1]; hit = inside & (z - bias < sub_z)
        if not hit.any(): continue
        sub_c = color[y0:y1 + 1, x0:x1 + 1]
        if textured:
            image = tex[name]; uv = np.array(uvs)
            uu = (a / c[0, 2] * uv[0, 0] + b / c[1, 2] * uv[1, 0] + g / c[2, 2] * uv[2, 0]) * z
            vv = (a / c[0, 2] * uv[0, 1] + b / c[1, 2] * uv[1, 1] + g / c[2, 2] * uv[2, 1]) * z
            px = image[np.clip((vv * image.shape[0]).astype(int), 0, image.shape[0] - 1), np.clip((uu * image.shape[1]).astype(int), 0, image.shape[1] - 1)]
            alpha = px[..., 3:4] if name in ('Labels', 'Decal') else np.ones_like(px[..., 3:4])
            sub_c[hit] = (sub_c * (1 - alpha) + px[..., :3] * alpha)[hit]
            if name not in ('Labels', 'Decal'): sub_z[hit] = z[hit]
        else:
            n = np.cross(P[1] - P[0], P[2] - P[0]); ln = np.linalg.norm(n)
            if ln < 1e-12: continue
            n = n / ln
            if np.dot(n, np.array(at) - P[0]) < 0:
                if CULL: sub_c[hit] = (1., 0., 1.); sub_z[hit] = z[hit]; continue   # back face: magenta
                n = -n
            shade = .42 + .58 * max(0., float(np.dot(n, light)))
            sub_c[hit] = np.array(BASE.get(name, (.5, .1, .5)), dtype=np.float32) * shade; sub_z[hit] = z[hit]
    image = bpy.data.images.new('soft', W, H); rgba = np.ones((H, W, 4), dtype=np.float32); rgba[..., :3] = np.clip(color, 0, 1)
    image.pixels.foreach_set(rgba[::-1].ravel()); image.filepath_raw = str(out); image.file_format = 'PNG'; image.save()
    bpy.data.images.remove(image)


def main():
    args = sys.argv[sys.argv.index('--') + 1:]; tag = args[0]; root = Path(bpy.data.filepath).parent
    tex = {'Labels': texture(root / 'textures/T_Jeep2_Labels.png'), 'LiveAtlas': texture(root / 'textures/T_Jeep2_LivePreview.png')}
    tex['LedRed'] = tex['Labels']; tex['Decal'] = texture(root / 'textures/T_Jeep2_Decal.png'); tris = gather(); (root / 'stills').mkdir(exist_ok=True)
    eye = (-.41, -.65, 1.70)
    shots = [('ref', (0, -1.3, 1.52), (0, .12, 1.12), 68), ('eye-dash', eye, (-.12, .12, 1.27), 75), ('eye-ahead', eye, (-.41, 3., 1.62), 75)]
    if '--ext' in args: shots = [('eye-ahead', eye, (-.41, 3., 1.62), 75), ('ext-34', (-4.2, 4.6, 2.5), (0, -.1, .95), 40), ('ext-side', (-9, -.1, 1.1), (0, -.1, 1.0), 28), ('ext-rear34', (3.9, -5.2, 2.3), (0, -.2, .95), 40)]
    for name, at, target, fov in shots:
        draw(tris, at, target, fov, root / 'stills' / ('%s-soft-%s.png' % (tag, name)), tex)
    print('S47_JEEP2_SOFT', tag, len(tris))


main()
