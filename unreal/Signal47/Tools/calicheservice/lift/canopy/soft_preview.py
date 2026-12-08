"""A small software rasteriser (numpy, no Blender) to look at the canopy's geometry and UVs while Blender is not allowed:
back faces are culled, so a face wound the wrong way shows as a hole.
  venv/bin/python soft_preview.py OUTDIR DESTDIR [view ...]"""
import math, os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import canopy_spec as SP
import canopy_geo as G

OUT, DEST = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(DEST, exist_ok=True)
W, H = 960, 540
TEX = {k: np.asarray(Image.open(os.path.join(OUT, 'T_CalicheLift_%s_BC.png' % k)).convert('RGB'), np.float32) / 255.0 for k in ('Canopy', 'CanopyColumn', 'CanopyFixture')}
SETS = {SP.M_DECK: 'Canopy', SP.M_SIGN: 'Canopy', SP.M_COL: 'CanopyColumn', SP.M_FIX: 'CanopyFixture'}
GLOW = {'M_TubeLens': (1.0, 0.95, 0.8), 'M_TubeFlicker': (1.0, 0.9, 0.7), 'M_TubeDead': (0.3, 0.3, 0.3), 'M_TubeBody': (0.85, 0.75, 0.55),
        'M_TubeFlickerBody': (0.8, 0.7, 0.5), 'M_TubeDeadBody': (0.25, 0.24, 0.22)}
GROUND = 4.35 - SP.SOF
EYE = GROUND + 1.7


def scene(lod=0):
    meshes = G.build(lod)
    sfx = '_LOD1' if lod else ''
    tris = []           # (3x3 points, 3x2 uvs, slot name)

    def put(name, at, yaw=0.0):
        M = meshes[name + sfx]
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        for pts, uvs, slot in M.faces:
            q = [(p[0] * c - p[1] * s + at[0], p[0] * s + p[1] * c + at[1], p[2] + at[2]) for p in pts]
            for k in range(1, len(q) - 1):
                tris.append(([q[0], q[k], q[k + 1]], [uvs[0], uvs[k], uvs[k + 1]], M.slots[slot]))
    put('SM_CalicheLift_CanopyDeck', (0, 0, 0))
    for col in SP.COLUMNS:
        put('SM_CalicheLift_CanopyColumn', SP.to_blender(col['town'], SP.DECK_PIVOT_TOWN), col['yaw_blender_deg'])
    for f in SP.FIXTURES:
        at = SP.to_blender(f['town'], SP.DECK_PIVOT_TOWN)
        put('SM_CalicheLift_CanopyFixture', at)
        put(f['lamp'], at)
    return tris


def render(tris, eye, to, fov_deg, path, light=(0.4, -0.5, 0.75), up_light=0.55):
    eye, to = np.array(eye, float), np.array(to, float)
    f = to - eye; f /= np.linalg.norm(f)
    r = np.cross(f, (0, 0, 1.0)); r /= np.linalg.norm(r)
    u = np.cross(r, f)
    foc = (W / 2) / math.tan(math.radians(fov_deg) / 2)
    img = np.zeros((H, W, 3), np.float32) + np.array((0.02, 0.025, 0.05), np.float32)
    zb = np.full((H, W), 1e9, np.float32)
    L = np.array(light, float); L /= np.linalg.norm(L)
    for pts, uvs, slot in tris:
        P = np.array(pts, float)
        n = np.cross(P[1] - P[0], P[2] - P[0])
        ln = np.linalg.norm(n)
        if ln < 1e-12 or np.dot(n, P[0] - eye) >= 0:
            continue                                        # back face
        n /= ln
        V = P - eye
        z = V @ f
        if z.min() < 0.1:
            continue
        x = W / 2 + foc * (V @ r) / z
        y = H / 2 - foc * (V @ u) / z
        x0, x1 = int(max(0, math.floor(x.min()))), int(min(W - 1, math.ceil(x.max())))
        y0, y1 = int(max(0, math.floor(y.min()))), int(min(H - 1, math.ceil(y.max())))
        if x1 < x0 or y1 < y0:
            continue
        X, Y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
        if abs(d) < 1e-9:
            continue
        w1 = ((X - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (Y - y[0])) / d
        w2 = ((x[1] - x[0]) * (Y - y[0]) - (X - x[0]) * (y[1] - y[0])) / d
        w0 = 1 - w1 - w2
        inside = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
        if not inside.any():
            continue
        iz = w0 / z[0] + w1 / z[1] + w2 / z[2]
        depth = 1 / iz
        sub = zb[y0:y1 + 1, x0:x1 + 1]
        vis = inside & (depth < sub)
        if not vis.any():
            continue
        if slot in GLOW:
            c = np.array(GLOW[slot], np.float32)[None, :] * np.ones((vis.sum(), 1), np.float32)
        else:
            T = TEX[SETS[slot]]
            uu = (w0 * uvs[0][0] / z[0] + w1 * uvs[1][0] / z[1] + w2 * uvs[2][0] / z[2]) / iz
            vv = (w0 * uvs[0][1] / z[0] + w1 * uvs[1][1] / z[1] + w2 * uvs[2][1] / z[2]) / iz
            tx = np.clip((uu[vis] * T.shape[1]).astype(int), 0, T.shape[1] - 1)
            ty = np.clip(((1 - vv[vis]) * T.shape[0]).astype(int), 0, T.shape[0] - 1)
            shade = 0.38 + 0.5 * max(0.0, float(n @ L)) + up_light * max(0.0, -float(n[2])) * 0.6
            c = T[ty, tx] * shade * (1.6 if slot == SP.M_SIGN else 1.0)
        img[y0:y1 + 1, x0:x1 + 1][vis] = c
        sub[vis] = depth[vis]
    Image.fromarray((np.clip(img, 0, 1) ** (1 / 1.0) * 255).astype(np.uint8)).save(path)


VIEWS = {
    'forecourt_eye': ((2.9, -8.3, EYE), (-0.6, 1.5, -1.0), 84),
    'road': ((17.0, -21.0, EYE - 0.25), (0.5, -0.5, -1.6), 62),
    'soffit_up': ((0.9, -3.6, EYE), (1.7, -6.4, 0.0), 78),
    'column_base': ((1.45, -7.0, EYE), (0.05, -6.0, GROUND + 0.75), 54),
    'column_eye': ((1.6, -6.3, EYE), (0.0, -6.0, GROUND + 1.45), 50),
    'fascia_sign': ((10.5, -2.5, EYE), (4.0, -0.2, 0.25), 48),
    'north_end': ((1.0, 19.0, EYE), (0.0, 9.4, 0.2), 48),
    'fixture_close': ((-1.5, 5.6, -1.6), (-2.1, 6.9, -0.1), 60),
    'top': ((9.0, -14.0, 9.0), (0.0, 0.0, 0.3), 60),
}
if __name__ == '__main__':
    lod = 1 if 'lod1' in sys.argv else 0
    T = scene(lod)
    for name, (eye, to, fov) in VIEWS.items():
        if len([a for a in sys.argv[3:] if a != 'lod1']) and name not in sys.argv[3:]:
            continue
        render(T, eye, to, fov, os.path.join(DEST, name + ('_lod1' if lod else '') + '.png'))
        print('soft', name)
