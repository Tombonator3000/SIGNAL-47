"""Forhåndsvisning uten Blender: en liten z-buffer i numpy som tegner dørene rett fra doors_spec.py med de malte kartene.

  <venv>/bin/python soft_preview.py UTMAPPE BILDEMAPPE [navn ...]

Brukes mens Blender-vinduet er stengt, og til raske rettingsrunder på geometri og maling. Lyset er enkelt (én retning,
omgivelseslys, en glans etter ruhetskartet), så bildene viser form, UV og slitasje, ikke endelig lys. Rødt betyr at en
flate ses fra baksiden (feil vinding). Blender-bildene fra build_doors.py er de som gjelder når køen er åpen.
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import doors_spec as S

OUT, DEST = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
DEST.mkdir(parents=True, exist_ok=True)
ONLY = sys.argv[3:]
W, H = 960, 540
SS = 2      # overprøving
atlases, meshes = S.build_all()
TEX = {}


def tex(slot):
    if slot not in TEX:
        if slot == S.SLOT_GLASS_FRONT:
            TEX[slot] = None
        else:
            n = 'WireGlass' if slot == S.SLOT_GLASS_WIRE else slot.replace('M_CalicheLift_Door', '')
            bc = np.asarray(Image.open(OUT / ('T_CalicheLift_Door%s_BC.png' % n)).convert('RGBA'), np.float32) / 255.0
            if slot == S.SLOT_GLASS_WIRE:
                TEX[slot] = (bc, None, None)
            else:
                r = np.asarray(Image.open(OUT / ('T_CalicheLift_Door%s_R.png' % n)), np.float32) / 255.0
                mt = np.asarray(Image.open(OUT / ('T_CalicheLift_Door%s_M.png' % n)), np.float32) / 255.0
                TEX[slot] = (bc, r, mt)
    return TEX[slot]


class Scene:
    def __init__(self):
        self.tris = []      # (P[3,3], N[3,3], UV[3,2], slot eller farge)
        self.red = {}       # feltnavn -> antall piksler sett fra baksiden
        self.keys = {}

    def add_mesh(self, m, loc=(0, 0, 0), rot=0.0, piv_rot=0.0):
        V, F, N, UV, slots = m.data()
        V, N = np.array(V), np.array(N)

        def rz(a):
            c, s = math.cos(a), math.sin(a)
            return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
        R = rz(rot) @ rz(piv_rot)
        V, N = V @ R.T + np.array(loc), N @ R.T
        k = 0
        for fi, (f, slot) in enumerate(zip(F, slots)):
            idx = list(range(k, k + len(f)))
            k += len(f)
            for i in range(1, len(f) - 1):
                t = [idx[0], idx[i], idx[i + 1]]
                self.keys[len(self.tris)] = m.faces[fi][2].key
                self.tris.append((V[[f[0], f[i], f[i + 1]]], N[t], np.array([UV[j] for j in t]), slot))

    def add_box(self, lo, hi, col):
        v = np.array([(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])], float)
        for q, n in (((0, 1, 3, 2), (-1, 0, 0)), ((4, 6, 7, 5), (1, 0, 0)), ((0, 4, 5, 1), (0, -1, 0)), ((2, 3, 7, 6), (0, 1, 0)), ((0, 2, 6, 4), (0, 0, -1)), ((1, 5, 7, 3), (0, 0, 1))):
            for t in ((q[0], q[1], q[2]), (q[0], q[2], q[3])):
                self.tris.append((v[list(t)], np.array([n] * 3, float), np.zeros((3, 2)), np.array(col, np.float32)))

    def render(self, eye, target, lens=35, sun=(0.5, -0.35, 0.8), amb=0.42):
        w, h = W * SS, H * SS
        eye, target = np.array(eye, float), np.array(target, float)
        fwd = target - eye
        fwd /= np.linalg.norm(fwd)
        right = np.cross(fwd, (0, 0, 1.0))
        right /= np.linalg.norm(right)
        up = np.cross(right, fwd)
        f = lens / 36.0 * w
        sun = np.array(sun, float)
        sun /= np.linalg.norm(sun)
        zb = np.full((h, w), 1e9)
        img = np.zeros((h, w, 3), np.float32)
        img[:] = (0.20, 0.24, 0.30)
        glass = []
        ids = np.full((h, w), -1, np.int32)
        for ti, (P, N, UV, slot) in enumerate(self.tris):
            if isinstance(slot, str) and slot in (S.SLOT_GLASS_FRONT, S.SLOT_GLASS_WIRE):
                glass.append((P, N, UV, slot))
                continue
            self._tri(P, N, UV, slot, eye, right, up, fwd, f, zb, img, sun, amb, False, ids, ti)
        for ti in np.unique(ids[(img[..., 0] == 1.0) & (img[..., 1] == 0.0)]):
            if ti in self.keys:
                self.red[self.keys[ti]] = self.red.get(self.keys[ti], 0) + int((ids == ti).sum())
        if self.red:
            print('   sett fra baksiden:', sorted(self.red.items(), key=lambda kv: -kv[1])[:8], flush=True)
        glass.sort(key=lambda t: -np.dot(t[0].mean(0) - eye, fwd))
        for P, N, UV, slot in glass:
            self._tri(P, N, UV, slot, eye, right, up, fwd, f, zb, img, sun, amb, True)
        out = img.reshape(H, SS, W, SS, 3).mean((1, 3))
        return Image.fromarray((np.clip(out, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8))

    def _tri(self, P, N, UV, slot, eye, right, up, fwd, f, zb, img, sun, amb, blend, ids=None, ti=-1):
        h, w = zb.shape
        zc = (P - eye) @ fwd
        near = 0.05
        if (zc < near).all():
            return
        if (zc < near).any():      # klipp mot nærplanet og tegn bitene
            pts = []
            for i in range(3):
                a, b = i, (i + 1) % 3
                if zc[a] >= near:
                    pts.append((P[a], N[a], UV[a]))
                if (zc[a] >= near) != (zc[b] >= near):
                    t = (near + 1e-6 - zc[a]) / (zc[b] - zc[a])
                    pts.append((P[a] + t * (P[b] - P[a]), N[a] + t * (N[b] - N[a]), UV[a] + t * (UV[b] - UV[a])))
            for i in range(1, len(pts) - 1):
                tri = (pts[0], pts[i], pts[i + 1])
                self._tri(np.array([q[0] for q in tri]), np.array([q[1] for q in tri]), np.array([q[2] for q in tri]), slot, eye, right, up, fwd, f, zb, img, sun, amb, blend, ids, ti)
            return
        C = P - eye
        x, y, z = C @ right, C @ up, C @ fwd
        sx, sy = w / 2 + f * x / z, h / 2 - f * y / z
        x0, x1 = int(max(0, math.floor(sx.min()))), int(min(w - 1, math.ceil(sx.max())))
        y0, y1 = int(max(0, math.floor(sy.min()))), int(min(h - 1, math.ceil(sy.max())))
        if x1 < x0 or y1 < y0:
            return
        den = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
        if abs(den) < 1e-9:
            return
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        l0 = ((sy[1] - sy[2]) * (xs - sx[2]) + (sx[2] - sx[1]) * (ys - sy[2])) / den
        l1 = ((sy[2] - sy[0]) * (xs - sx[2]) + (sx[0] - sx[2]) * (ys - sy[2])) / den
        l2 = 1 - l0 - l1
        iz = l0 / z[0] + l1 / z[1] + l2 / z[2]
        with np.errstate(divide='ignore', invalid='ignore'):
            depth = 1.0 / iz
        m = (l0 >= 0) & (l1 >= 0) & (l2 >= 0) & (depth < zb[y0:y1 + 1, x0:x1 + 1])
        if not m.any():
            return
        b0, b1, b2 = (l0 / z[0] * depth)[m], (l1 / z[1] * depth)[m], (l2 / z[2] * depth)[m]
        n = b0[:, None] * N[0] + b1[:, None] * N[1] + b2[:, None] * N[2]
        n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-9
        g = np.cross(P[1] - P[0], P[2] - P[0])
        view = eye - P.mean(0)
        back = np.dot(g, view) < 0
        pos = b0[:, None] * P[0] + b1[:, None] * P[1] + b2[:, None] * P[2]
        rough, metal, alpha = 0.6, 0.0, 1.0
        if isinstance(slot, str):
            t = tex(slot)
            if t is None:
                col, alpha, rough = np.array([0.03, 0.04, 0.05], np.float32)[None, :], 0.30, 0.03
            else:
                uv = b0[:, None] * UV[0] + b1[:, None] * UV[1] + b2[:, None] * UV[2]
                th, tw = t[0].shape[:2]
                px = np.clip((uv[:, 0] * tw).astype(int), 0, tw - 1)
                py = np.clip(((1 - uv[:, 1]) * th).astype(int), 0, th - 1)
                texel = t[0][py, px]
                col = texel[:, :3] ** 2.2
                if t[1] is None:
                    alpha, rough = texel[:, 3:4], 0.1
                else:
                    rough, metal = t[1][py, px], t[2][py, px]
        else:
            col = slot[None, :] ** 2.2
        if back and not blend:
            shade = np.array([[1.0, 0.0, 0.0]], np.float32) * np.ones((n.shape[0], 1))
        else:
            diff = np.clip(n @ sun, 0, 1)[:, None]
            vdir = eye - pos
            vdir /= np.linalg.norm(vdir, axis=1, keepdims=True)
            hv = sun + vdir
            hv /= np.linalg.norm(hv, axis=1, keepdims=True)
            gloss = (1 - np.asarray(rough)) ** 2
            spec = (np.clip((n * hv).sum(1), 0, 1) ** (4 + 120 * gloss) * (0.08 + 0.9 * gloss))
            env = 0.35 + 0.65 * np.clip(n[:, 2] * 0.5 + 0.5, 0, 1)      # metall speiler et lyst tak og mørkt gulv
            mt = np.asarray(metal)
            mt = mt[:, None] if mt.ndim else mt
            shade = col * (1 - 0.75 * mt) * (amb + 0.9 * diff) + col * mt * 0.75 * env[:, None] + (spec[:, None] if np.ndim(spec) else spec) * (0.5 + 0.5 * col * mt)
        sub = img[y0:y1 + 1, x0:x1 + 1]
        if blend:
            a = alpha if np.ndim(alpha) else np.float32(alpha)
            sub[m] = sub[m] * (1 - a) + shade * a
        else:
            sub[m] = shade
            zb[y0:y1 + 1, x0:x1 + 1][m] = depth[m]
            if ids is not None:
                ids[y0:y1 + 1, x0:x1 + 1][m] = ti


def front_scene(open_deg=0.0):
    sc = Scene()
    leaf, frm = meshes['SM_CalicheLift_DoorFrontLeaf'][0], meshes['SM_CalicheLift_DoorFrontFrame'][0]
    sc.add_mesh(leaf, piv_rot=-math.radians(open_deg))
    sc.add_mesh(frm)
    Wd, top = S.F_OPEN_W, S.F_OPEN_TOP
    st = (0.80, 0.72, 0.58)
    sc.add_box((-0.2775, 0.0, -0.3), (-0.0525, 2.2, 3.4), st)
    sc.add_box((-0.2775, -4.0, -0.3), (-0.0525, -Wd, 3.4), st)
    sc.add_box((-0.2775, -Wd, top), (-0.0525, 0.0, 3.4), st)
    sc.add_box((-5.0, -4.0, -0.3), (0.95, 2.2, 0.0), (0.55, 0.54, 0.52))
    sc.add_box((-5.2, -4.0, 0.0), (-5.0, 2.2, 3.4), (0.35, 0.24, 0.16))
    return sc


def lineup(kinds, open_kind=None, open_deg=0.0):
    sc = Scene()
    x, edge, pos = 0.0, -0.6, {}
    wall = (0.62, 0.56, 0.46)
    for kind in kinds:
        k = S.KINDS[kind]
        Wd, hand, deep = k['W'], k['hand'], k['deep']
        loc, rot = ((x, 0.0, 0.0), 0.0) if hand > 0 else ((x + Wd, 0.0, 0.0), math.pi)
        sc.add_mesh(meshes['SM_CalicheLift_Door%sLeaf' % kind][0], loc, rot, -math.radians(open_deg * hand) if kind == open_kind else 0.0)
        sc.add_mesh(meshes['SM_CalicheLift_Door%sFrame' % kind][0], loc, rot)
        y0, y1 = (-0.035, 0.194) if deep else (-0.065, 0.065)
        sc.add_box((edge, y0, 0.0), (x, y1, 2.75), wall)
        sc.add_box((x, -0.085, 2.12), (x + Wd, 0.085, 2.75), wall)
        if deep:
            sc.add_box((x, y0, 2.18), (x + Wd, y1, 2.75), wall)
        pos[kind] = (x, Wd)
        edge = x + Wd
        x += Wd + 0.55
    sc.add_box((edge, -0.065, 0.0), (edge + 0.6, 0.065, 2.75), wall)
    sc.add_box((-3.0, -6.0, -0.2), (x + 3.0, 6.0, 0.0), (0.50, 0.36, 0.26))
    return sc, pos


WOOD, STEEL = ['Wood086', 'Wood096', 'Wood100', 'Wood135'], ['Steel125', 'Steel150']
SHOTS = {}


def shot(name):
    def deco(fn):
        SHOTS[name] = fn
        return fn
    return deco


@shot('inngang_front')
def _():
    return front_scene().render((3.3, -0.55, 1.6), (0.0, -0.55, 1.12), 40, sun=(0.8, 0.3, 0.6))


@shot('inngang_trekvart')
def _():
    return front_scene().render((2.3, 1.15, 1.6), (0.0, -0.55, 1.08), 40, sun=(0.8, 0.3, 0.6))


@shot('inngang_inne')
def _():
    return front_scene().render((-2.9, -1.45, 1.6), (0.0, -0.55, 1.15), 40, sun=(-0.7, -0.4, 0.6))


@shot('inngang_naer')
def _():
    return front_scene().render((0.85, -1.38, 1.38), (0.0, -0.93, 1.02), 50, sun=(0.8, -0.2, 0.6))


@shot('inngang_topp')
def _():
    return front_scene().render((1.0, 0.25, 1.75), (0.0, -0.25, 2.12), 50, sun=(0.8, 0.3, 0.2))


@shot('inngang_fot')
def _():
    return front_scene().render((1.25, -0.2, 0.95), (0.0, -0.6, 0.12), 45, sun=(0.8, 0.3, 0.6))


@shot('inngang_aapen')
def _():
    return front_scene(95).render((2.6, 0.5, 1.6), (-0.4, -0.5, 1.2), 32, sun=(0.8, 0.3, 0.6))


@shot('inner_tre_trekk')
def _():
    sc, pos = lineup(WOOD)
    c = (pos['Wood135'][0] + pos['Wood135'][1]) / 2
    return sc.render((c, -4.6, 1.6), (c, 0, 1.08), 26, sun=(0.3, -0.8, 0.5))


@shot('inner_tre_skyv')
def _():
    sc, pos = lineup(WOOD)
    c = (pos['Wood135'][0] + pos['Wood135'][1]) / 2
    return sc.render((c, 4.6, 1.6), (c, 0, 1.08), 26, sun=(-0.3, 0.8, 0.5))


@shot('inner_staal_trekk')
def _():
    sc, pos = lineup(STEEL)
    c = (pos['Steel150'][0] + pos['Steel150'][1]) / 2
    return sc.render((c, -3.4, 1.6), (c, 0, 1.08), 28, sun=(0.3, -0.8, 0.5))


@shot('inner_staal_skyv')
def _():
    sc, pos = lineup(STEEL)
    c = (pos['Steel150'][0] + pos['Steel150'][1]) / 2
    return sc.render((c, 3.4, 1.6), (c, 0, 1.08), 28, sun=(-0.3, 0.8, 0.5))


@shot('inner_naer_knott')
def _():
    sc, pos = lineup(['Wood086'], 'Wood086', 32)
    x0, Wd = pos['Wood086']
    return sc.render((x0 + Wd + 0.25, -1.05, 1.32), (x0 + Wd - 0.22, -0.2, 1.02), 50, sun=(0.5, -0.7, 0.5))


@shot('inner_aapen')
def _():
    sc, pos = lineup(['Wood096', 'Wood100'], 'Wood100', 90)
    return sc.render((1.6, -3.2, 1.6), (1.6, 0, 1.0), 30, sun=(0.3, -0.8, 0.5))


@shot('inner_naer_staal')
def _():
    sc, pos = lineup(['Steel125'])
    return sc.render((0.75, 1.0, 1.42), (1.12, 0, 1.15), 45, sun=(-0.4, 0.7, 0.5))


@shot('inner_naer_rist')
def _():
    sc, pos = lineup(['Wood086'])
    return sc.render((0.95, -1.1, 1.25), (0.43, 0, 0.36), 45, sun=(0.4, -0.7, 0.6))


@shot('inner_naer_panikk')
def _():
    sc, pos = lineup(['Steel150'])
    return sc.render((0.5, 1.5, 1.5), (0.6, 0, 1.2), 35, sun=(-0.4, 0.7, 0.5))


@shot('inner_naer_laaskant')
def _():
    sc, pos = lineup(['Wood100'], 'Wood100', 75)
    return sc.render((1.45, -0.9, 1.35), (0.9, -0.75, 1.05), 50, sun=(0.6, -0.5, 0.5))


@shot('inner_naer_hengsel')
def _():
    sc, pos = lineup(['Wood135'])
    return sc.render((0.45, -0.75, 1.25), (0.0, 0.0, 1.05), 60, sun=(0.5, -0.7, 0.5))


@shot('dbg_kick')
def _():
    return front_scene().render((1.6, -0.55, 0.3), (0.0, -0.55, 0.15), 50, sun=(0.8, 0.3, 0.6))


@shot('dbg_midrail')
def _():
    return front_scene().render((0.7, -0.3, 1.25), (0.0, -0.45, 1.03), 70, sun=(0.8, 0.3, 0.6))


@shot('dbg_closer')
def _():
    return front_scene().render((0.9, 0.5, 1.9), (0.0, -0.3, 2.12), 60, sun=(0.8, 0.3, 0.6))


for name, fn in SHOTS.items():
    if ONLY and name not in ONLY:
        continue
    fn().save(DEST / ('soft_' + name + '.png'))
    print('bilde', name, flush=True)
