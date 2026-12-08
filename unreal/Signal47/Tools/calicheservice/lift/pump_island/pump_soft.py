# Kontrollbilder uten Blender: en liten z-buffer-tegner (numpy) som viser nettene fra pump_geo.py med de malte BC-kartene.
#   <venv>/bin/python pump_soft.py UTMAPPE BILDEMAPPE [visning ...]
# Bare til forfatterens egen kontroll av form, UV og tekst mens Blender er stengt; de ordentlige bildene kommer fra preview_pump_island.py.
import math, os, sys
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pump_geo as G
OUT, DST = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(DST, exist_ok=True)
S = G.all_geo()
W, H = 960, 540
TEX = {k: np.asarray(Image.open(os.path.join(OUT, s['tex'] + '_BC.png')).convert('RGB'), np.float32) / 255 for k, s in S.items()}


def tris_of(name, lod=False):
    for k, s in S.items():
        for g in (s['lods'] if lod else s['geos']):
            if g.name.startswith(name):
                out = []
                for pts, fuv, ch, mat in g.faces:
                    uv = [ch.uv(u, v, *s['size']) for u, v in fuv]
                    for i in range(1, len(pts) - 1):
                        out.append((pts[0], pts[i], pts[i + 1], uv[0], uv[i], uv[i + 1]))
                return k, out
    raise KeyError(name)


def place(tris, at=(0, 0, 0), yaw=0.0):
    c, s = math.cos(yaw), math.sin(yaw)
    def T(p): return (at[0] + c * p[0] - s * p[1], at[1] + s * p[0] + c * p[1], at[2] + p[2])
    return [(T(a), T(b), T(cc), ua, ub, uc) for a, b, cc, ua, ub, uc in tris]


def scene():
    """Hele oya i oyas koordinater, slik JSON-fila plasserer delene."""
    items = [tris_of('SM_CalicheLift_PumpIsland')]
    for z in G.PUMP_Z:
        y = G.ISL_ZC - z
        at = (0, y, G.isl(z) - G.ISL_Y0)
        k, t = tris_of('SM_CalicheLift_Dispenser'); items.append((k, place(t, at)))
        for yaw in (0.0, math.pi):
            k, t = tris_of('SM_CalicheLift_PumpHose'); items.append((k, place(t, at, yaw)))
            k, t = tris_of('SM_CalicheLift_PumpNozzle')
            n = G.NOZ_PIVOT
            c, s = math.cos(yaw), math.sin(yaw)
            items.append((k, place(t, (at[0] + c * n[0] - s * n[1], at[1] + s * n[0] + c * n[1], at[2] + n[2]), yaw)))
    for name, x, zt, yaw in KIT:
        y = G.ISL_ZC - zt
        base = G.isl(zt) - G.ISL_Y0 if name != 'SM_CalicheLift_TrashDrum' else G.ground(G.IX_TOWN, zt) - G.ISL_Y0
        k, t = tris_of(name)
        dz = {'SM_CalicheLift_SqueegeeBucket': 0.60, 'SM_CalicheLift_TowelBox': 0.74}.get(name, 0.0)
        items.append((k, place(t, (x, y, base + dz), yaw)))
    return items


KIT = [('SM_CalicheLift_IslandBollard', 0, 2047.45, 0), ('SM_CalicheLift_IslandBollard', 0, 2050.85, 0), ('SM_CalicheLift_IslandBollard', 0, 2059.6, 0),
       ('SM_CalicheLift_IslandBollard', 0, 2063.0, 0), ('SM_CalicheLift_TrashDrum', 0, 2046.0, 0.6),
       ('SM_CalicheLift_WasherStand', -0.55, 2053.55, 0), ('SM_CalicheLift_SqueegeeBucket', -0.55, 2053.725, 0.4), ('SM_CalicheLift_TowelBox', -0.528, 2053.55, 0)]


def render(items, eye, at, fov, path, sun=(0.45, -0.5, 0.75)):
    eye, at = np.array(eye, float), np.array(at, float)
    f = at - eye; f /= np.linalg.norm(f)
    r = np.cross(f, [0, 0, 1]); r /= np.linalg.norm(r)
    u = np.cross(r, f)
    foc = (W / 2) / math.tan(math.radians(fov) / 2)
    img = np.zeros((H, W, 3), np.float32) + np.array([0.55, 0.62, 0.70], np.float32)
    zb = np.full((H, W), 1e9, np.float32)
    sun = np.array(sun) / np.linalg.norm(sun)
    for k, tris in items:
        tex = TEX[k]
        th, tw = tex.shape[:2]
        for a, b, c, ua, ub, uc in tris:
            P = np.array([a, b, c], float)
            n = np.cross(P[1] - P[0], P[2] - P[0])
            ln = np.linalg.norm(n)
            if ln < 1e-12 or np.dot(n, P[0] - eye) > 0:
                continue
            n /= ln
            V = P - eye
            zc = V @ f
            if (zc < 0.05).any():
                continue
            xs, ys = W / 2 + (V @ r) / zc * foc, H / 2 - (V @ u) / zc * foc
            x0, x1, y0, y1 = int(max(xs.min(), 0)), int(min(xs.max() + 1, W)), int(max(ys.min(), 0)), int(min(ys.max() + 1, H))
            if x1 <= x0 or y1 <= y0:
                continue
            xx, yy = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
            d = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
            if abs(d) < 1e-9:
                continue
            w0 = ((ys[1] - ys[2]) * (xx - xs[2]) + (xs[2] - xs[1]) * (yy - ys[2])) / d
            w1 = ((ys[2] - ys[0]) * (xx - xs[2]) + (xs[0] - xs[2]) * (yy - ys[2])) / d
            w2 = 1 - w0 - w1
            m = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
            if not m.any():
                continue
            iz = w0 / zc[0] + w1 / zc[1] + w2 / zc[2]
            z = 1 / np.maximum(iz, 1e-9)
            m &= z < zb[y0:y1, x0:x1]
            if not m.any():
                continue
            tu = (w0 * ua[0] / zc[0] + w1 * ub[0] / zc[1] + w2 * uc[0] / zc[2]) * z
            tv = (w0 * ua[1] / zc[0] + w1 * ub[1] / zc[1] + w2 * uc[1] / zc[2]) * z
            col = tex[np.clip(((1 - tv) * th).astype(int), 0, th - 1), np.clip((tu * tw).astype(int), 0, tw - 1)]
            shade = 0.45 + 0.55 * max(0.0, float(n @ sun)) + 0.12 * n[2]
            sub = img[y0:y1, x0:x1]
            sub[m] = (col * shade)[m]
            zb[y0:y1, x0:x1][m] = z[m]
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(path)
    print('  soft', os.path.basename(path), flush=True)


yp = G.ISL_ZC - G.PUMP_Z[0]
zt = G.isl(G.PUMP_Z[0]) - G.ISL_Y0
VIEWS = {
    'soft_front': ((2.6, yp + 0.1, 1.6), (0.2, yp, zt + 1.05), 42),            # fra PumpService-merket, oyehoyde
    'soft_34': ((3.4, yp + 3.4, 1.9), (0.0, yp - 0.6, zt + 0.8), 46),
    'soft_face': ((1.15, yp + 0.05, zt + 1.6), (0.3, yp, zt + 1.5), 40),       # naerbilde: telleverket
    'soft_boot': ((1.0, yp + 0.75, zt + 1.1), (0.33, yp + 0.25, zt + 0.85), 45),
    'soft_west': ((-2.8, yp + 1.6, 1.6), (0.0, yp + 0.6, zt + 0.8), 46),       # vestsiden med stativet
    'soft_island': ((6.0, 11.0, 3.0), (0.0, 1.0, 0.5), 60),
    'soft_south': ((1.8, -10.6, 1.6), (0.0, -8.3, 0.5), 50),
    'soft_north': ((2.2, 10.9, 1.5), (0.0, 8.3, 0.3), 50),
    'soft_kit': ((-2.0, yp - 2.3, 1.3), (-0.5, yp - 1.25, zt + 0.75), 45),
    'soft_edge': ((2.0, yp - 0.3, 0.9), (0.6, yp + 0.4, 0.15), 50),
}
if __name__ == '__main__':
    items = scene()
    for name, (eye, at, fov) in VIEWS.items():
        if sys.argv[3:] and name not in sys.argv[3:]:
            continue
        render(items, eye, at, fov, os.path.join(DST, name + '.png'))
