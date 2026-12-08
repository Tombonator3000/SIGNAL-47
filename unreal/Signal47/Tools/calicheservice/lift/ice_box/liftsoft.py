"""liftsoft: forhaandsvisning uten Blender (liten z-buffer i numpy), for raske rettingsrunder utenfor Blender-koeen.

Viser form, UV, maling og en enkel relieffskygge fra normalkartet. Lyset er ett retningslys pluss omgivelseslys;
flater sett fra baksiden blir roede (feil vinding). Blender-bildene fra build-skriptet er de som gjelder.
Samme fil ligger i lift/soda_machine/ og lift/ice_box/.
"""
import numpy as np
from PIL import Image


def load_maps(out, tset):
    import os
    bc = np.asarray(Image.open(os.path.join(out, tset + '_BC.png')).convert('RGB'), np.float32) / 255.0
    n = np.asarray(Image.open(os.path.join(out, tset + '_N.png')).convert('RGB'), np.float32) / 255.0 * 2 - 1
    lt = np.array([-0.35, 0.55, 0.76], np.float32)
    rel = np.clip((n @ lt) / lt[2], 0.45, 1.5)
    return bc * rel[..., None], bc


def render(objs, eye, look, fov=50.0, W=960, H=540, ss=2, sun=(0.55, -0.45, 0.7), amb=0.42, sun_i=0.75, bg=(0.50, 0.56, 0.66), glow=1.25):
    """objs: liste av dict(V, N, UV, F, tex (HxWx3) eller color, emis (bool per trekant) valgfri)."""
    w, h = W * ss, H * ss
    eye, look = np.array(eye, float), np.array(look, float)
    f = look - eye; f /= np.linalg.norm(f)
    r = np.cross(f, [0, 0, 1.0]); r /= np.linalg.norm(r)
    u = np.cross(r, f)
    Fk = (w / 2) / np.tan(np.radians(fov) / 2)
    img = np.empty((h, w, 3), np.float32); img[:] = bg
    zb = np.full((h, w), 1e9, np.float32)
    L = np.array(sun, float); L /= np.linalg.norm(L)
    for o in objs:
        V, N, UV, F = o['V'], o['N'], o.get('UV'), o['F']
        tex = o.get('tex')
        emis = o.get('emis')
        d = V - eye
        cx, cy, cz = d @ r, d @ u, d @ f
        for ti, tri in enumerate(F):
            z = cz[tri]
            if z.min() < 0.05:
                continue
            sx = w / 2 + cx[tri] / z * Fk
            sy = h / 2 - cy[tri] / z * Fk
            x0, x1 = int(max(0, np.floor(sx.min()))), int(min(w, np.ceil(sx.max()) + 1))
            y0, y1 = int(max(0, np.floor(sy.min()))), int(min(h, np.ceil(sy.max()) + 1))
            if x1 <= x0 or y1 <= y0:
                continue
            den = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
            if abs(den) < 1e-9:
                continue
            xs, ys = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
            a = ((sy[1] - sy[2]) * (xs - sx[2]) + (sx[2] - sx[1]) * (ys - sy[2])) / den
            b = ((sy[2] - sy[0]) * (xs - sx[2]) + (sx[0] - sx[2]) * (ys - sy[2])) / den
            c = 1 - a - b
            m = (a >= -1e-5) & (b >= -1e-5) & (c >= -1e-5)
            if not m.any():
                continue
            iz = a / z[0] + b / z[1] + c / z[2]
            zz = 1.0 / np.maximum(iz, 1e-9)
            sub = zb[y0:y1, x0:x1]
            m &= zz < sub
            if not m.any():
                continue
            wa, wb, wc = a / z[0] * zz, b / z[1] * zz, c / z[2] * zz
            nn = N[tri[0]] * wa[..., None] + N[tri[1]] * wb[..., None] + N[tri[2]] * wc[..., None]
            lam = np.clip(nn @ L, 0, 1) * sun_i + amb + 0.12 * np.clip(nn[..., 2], 0, 1)
            if tex is not None:
                uu = UV[tri[0], 0] * wa + UV[tri[1], 0] * wb + UV[tri[2], 0] * wc
                vv = UV[tri[0], 1] * wa + UV[tri[1], 1] * wb + UV[tri[2], 1] * wc
                th, tw = tex.shape[:2]
                px = np.clip((uu * tw).astype(int), 0, tw - 1)
                py = np.clip(((1 - vv) * th).astype(int), 0, th - 1)
                colr = tex[py, px]
            else:
                colr = np.broadcast_to(np.array(o['color'], np.float32), m.shape + (3,))
            if emis is not None and emis[ti]:
                shade = colr * glow
            else:
                shade = colr * lam[..., None]
            g = np.cross(V[tri[1]] - V[tri[0]], V[tri[2]] - V[tri[0]])
            if g @ (V[tri[0]] - eye) > 0 and not o.get('two_sided'):
                shade = shade * 0.3 + np.array([0.7, 0, 0], np.float32)
            sub[m] = zz[m]
            img[y0:y1, x0:x1][m] = shade[m]
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
    return im.resize((W, H), Image.LANCZOS) if ss > 1 else im


def quad_obj(pts, color):
    V = np.array(pts, float)
    n = np.cross(V[1] - V[0], V[2] - V[0]); n /= np.linalg.norm(n)
    return dict(V=V, N=np.tile(n, (4, 1)), F=np.array([[0, 1, 2], [0, 2, 3]]), color=color, two_sided=True)
