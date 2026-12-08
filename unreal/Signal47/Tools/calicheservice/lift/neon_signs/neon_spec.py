"""neon_signs: neonskilt, lysskilt, prisliste, klistremerker og oppslag for Caliche Motor Service (8. des 2026).

Geometrien som tall. Eget arbeid, oppdiktede merker: ARROYO (lager), YUCCA LIGHT (lettoel), PALOMINO (Toms sigarettmerke
fra gs_labels.py), LUCKY MESA (Toms lodd), BLUE NORTHER (isboksens merke).

Hvert skilt er et eget mesh med pivot i opphengspunktet. Skiltets rom: d = +x (mot betrakteren), s = +y (betrakterens
hoeyre), t = +z (opp). Glassroerene er ekte boeyde roer med ett materialspor per farge (M_NeonRed, M_NeonBlue, M_NeonGreen,
M_NeonAmber, M_NeonWhite, M_NeonPink), svartmalte returer og krysninger, stoetter, trafo, GTO-ledere, trekkjede, svart
staalramme og kjetting eller sugekopper.
"""
import math
import numpy as np
import sfkit as K
from sfkit import v3

NAME = 'neon_signs'
MAT, LIT = 'M_CalicheLift_NeonSigns', 'M_SignLit'
TSET = 'T_CalicheLift_NeonSigns'
NEON = {'R': 'M_NeonRed', 'B': 'M_NeonBlue', 'G': 'M_NeonGreen', 'A': 'M_NeonAmber', 'W': 'M_NeonWhite', 'P': 'M_NeonPink'}
RT = 0.0055            # roerets radius (11 mm glass)
DZ = 0.032             # roerets senter foran rammeplanet
T_ = 0.3               # stram boey (multiplikator paa radius)

# ------------------------------------------------------------------ strekfont (versaler, hoeyde 1)
FONT = {
    'O': (0.62, [[(0.22, 0), (0.62, 0), (0.62, 1), (0, 1), (0, 0), (0.12, 0)]]),
    'C': (0.58, [[(0.58, 0.76), (0.58, 1), (0, 1), (0, 0), (0.58, 0), (0.58, 0.24)]]),
    'D': (0.60, [[(0, 0), (0, 1, T_), (0.6, 1), (0.6, 0), (0.07, 0)]]),
    'P': (0.56, [[(0, 0), (0, 1, T_), (0.56, 1), (0.56, 0.46), (0.07, 0.46)]]),
    'R': (0.58, [[(0, 0), (0, 1, T_), (0.56, 1), (0.56, 0.46), (0.07, 0.46)], [(0.27, 0.40), (0.58, 0)]]),
    'B': (0.58, [[(0, 0), (0, 1, T_), (0.50, 1), (0.50, 0.54), (0.07, 0.54)], [(0.14, 0.46), (0.58, 0.46), (0.58, 0), (0.07, 0)]]),
    'E': (0.52, [[(0.52, 1), (0, 1, T_), (0, 0, T_), (0.52, 0)], [(0.07, 0.5), (0.44, 0.5)]]),
    'N': (0.62, [[(0, 0), (0, 1, T_), (0.62, 0, T_), (0.62, 1)]]),
    'A': (0.66, [[(0, 0), (0.33, 1, T_), (0.66, 0)], [(0.17, 0.36), (0.49, 0.36)]]),
    'Y': (0.62, [[(0, 1), (0.31, 0.5, T_), (0.62, 1)], [(0.31, 0.43), (0.31, 0)]]),
    'L': (0.50, [[(0, 1), (0, 0, T_), (0.5, 0)]]),
    'G': (0.60, [[(0.6, 0.76), (0.6, 1), (0, 1), (0, 0), (0.6, 0), (0.6, 0.46, T_), (0.33, 0.46)]]),
    'U': (0.60, [[(0, 1), (0, 0), (0.6, 0), (0.6, 1)]]),
    'I': (0.06, [[(0.03, 0), (0.03, 1)]]),
    'H': (0.60, [[(0, 0), (0, 1)], [(0.6, 0), (0.6, 1)], [(0.07, 0.5), (0.53, 0.5)]]),
    'T': (0.60, [[(0, 1), (0.6, 1)], [(0.3, 0.93), (0.3, 0)]]),
    'M': (0.72, [[(0, 0), (0, 1, T_), (0.36, 0.3, T_), (0.72, 1, T_), (0.72, 0)]]),
}
TRACK = 0.24


def word_width(text, h):
    return (sum(FONT[c][0] for c in text) + TRACK * (len(text) - 1)) * h


def word(text, h, cx, base, slant=0.0, r=0.2):
    """Strekene til et ord, sentrert om cx med grunnlinje base. Gir [(punkter [(s, t, rad)], ...)]."""
    x = cx - word_width(text, h) / 2 - slant * h / 2
    out = []
    for c in text:
        w, strokes = FONT[c]
        for st in strokes:
            out.append([(x + (p[0] + slant * p[1]) * h, base + p[1] * h, r * h * (p[2] if len(p) > 2 else 1.0)) for p in st])
        x += (w + TRACK) * h
    return out


def rr(w, h, r, gap=0.06, cx=0.0, cy=0.0):
    """Avrundet rektangel som ett roer med en aapning nederst."""
    return [(cx + gap / 2, cy - h / 2, r), (cx + w / 2, cy - h / 2, r), (cx + w / 2, cy + h / 2, r), (cx - w / 2, cy + h / 2, r), (cx - w / 2, cy - h / 2, r), (cx - gap / 2, cy - h / 2, r)]


def fillet2(pts, step):
    """Polylinje i (s, t) med radius per punkt -> avrundet liste av (s, t)."""
    P3 = [v3(0, p[0], p[1]) for p in pts]
    n = len(P3)
    out = [P3[0]]
    for i in range(1, n - 1):
        seg = K.fillet([P3[i - 1], P3[i], P3[i + 1]], pts[i][2] if len(pts[i]) > 2 else 0.02, step)
        # begrens til halve nabosegmentene gjoeres i K.fillet; ta bare buen
        out.extend(seg[1:-1])
    out.append(P3[-1])
    res = [out[0]]
    for p in out[1:]:
        if np.linalg.norm(p - res[-1]) > 1e-5:
            res.append(p)
    return res


class Sign:
    """Bygger ett skilt. cy = rammens senter i t (negativt: skiltet henger under pivot). d0 = rammeplanets d."""

    def __init__(s, name, A, lod, W, H, cy, d0=0.0, slots=()):
        s.A, s.lod, s.W, s.H, s.cy, s.d0 = A, lod, W, H, cy, d0
        s.P = K.Part(name, v3(0, 0, 0), [MAT] + list(slots), {})
        s.sw = dict(frame=A.get('sw_frame', 0.30, 0.03, 'blackmetal'), black=A.get('sw_black', 0.06, 0.03, 'blackout'), post=A.get('sw_post', 0.03, 0.03, 'post'),
                    xfmr=A.get('sw_xfmr', 0.16, 0.20, 'crinkle'), label=A.get('xfmr_label', 0.13, 0.045, 'xfmr_label', dens=1400), chain=A.get('sw_chain', 0.40, 0.012, 'chain'),
                    cord=A.get('sw_cord', 0.20, 0.012, 'cord'), cup=A.get('sw_cup', 0.05, 0.05, 'cup'), gto=A.get('sw_gto', 0.20, 0.008, 'gto'))
        s.ends = []          # (punkt, retning ut) for hver roerende, i rekkefoelge
        s.bars = []
        s.tris_tube = 0

    def p(s, a, b, d=0.0):
        return v3(s.d0 + d, a, s.cy + b)

    def frame(s, bars_t=(), bar=0.008):
        W, H, P = s.W, s.H, s.P
        c = 0 if s.lod else 0.0015
        for (a0, a1, b0, b1) in ((-W / 2, W / 2, H / 2 - bar, H / 2), (-W / 2, W / 2, -H / 2, -H / 2 + bar), (-W / 2, -W / 2 + bar, -H / 2 + bar, H / 2 - bar), (W / 2 - bar, W / 2, -H / 2 + bar, H / 2 - bar)):
            K.box(P, s.p(a0, b0, -bar), s.p(a1, b1, 0), s.sw['frame'], MAT, c=c)
        for t in bars_t:
            K.box(P, s.p(-W / 2 + bar, t - 0.003, -0.007), s.p(W / 2 - bar, t + 0.003, -0.001), s.sw['frame'], MAT, caps=(False, False))
        s.bars = list(bars_t) + [H / 2 - bar / 2, -H / 2 + bar / 2]

    def tube(s, col, pts, r=RT, closed=False):
        """Ett glassroer. pts: [(s, t, radius)] i rammens rom (t relativt til rammens senter)."""
        P, lod = s.P, s.lod
        path2 = fillet2(pts, 60 if lod else 30)
        path = [s.p(q[1], q[2], DZ) for q in path2]
        before = P.tris()
        K.tube(P, path, r, 4 if lod else 6, NEON[col], None, caps=(True, True), phase=math.pi / 4 if lod else 0)
        s.tris_tube += P.tris() - before
        back = v3(-1, 0, 0)
        for (e, n) in ((path[0], K.unit(path[0] - path[1])), (path[-1], K.unit(path[-1] - path[-2]))):
            # svartmalt retur: roeret boeyer bakover inn i elektrodehylsa
            ret = [e, e + n * 0.006 + back * 0.005, e + n * 0.008 + back * 0.016, e + n * 0.008 + back * (DZ - 0.002)]
            K.tube(P, ret, r * 1.02, 4 if lod else 5, MAT, s.sw['black'], caps=(False, False), phase=math.pi / 4 if lod else 0)
            if not lod:
                K.tube(P, [e + n * 0.008 + back * (DZ - 0.014), e + n * 0.008 + back * (DZ - 0.001)], r * 1.45, 5, MAT, s.sw['cord'], caps=(True, False))
            s.ends.append(e + n * 0.008 + back * (DZ - 0.004))
        if not lod:
            # stoetter: glasspinner fra rammestaget til roeret, der roeret krysser et stag
            done = []
            for tb in s.bars:
                best = None
                for q in path2:
                    dd = abs(q[2] - tb)
                    if dd < 0.010 and abs(q[1]) < s.W / 2 - 0.012 and (best is None or dd < best[0]):
                        best = (dd, q)
                if best is not None and all(np.linalg.norm(best[1] - o) > 0.05 for o in done):
                    done.append(best[1])
                    q = best[1]
                    K.tube(P, [s.p(q[1], q[2], -0.001), s.p(q[1], q[2], DZ - r * 0.7)], 0.0026, 4, MAT, s.sw['post'], caps=(False, False))

    def strokes(s, col, ss, r=RT):
        for st in ss:
            s.tube(col, st, r)

    def wiring(s, xs=0.0):
        """Trafo nederst bak ramma, GTO-ledere til foerste og siste elektrode, krysninger mellom roerene, trekkjede, ledning."""
        P, lod, H = s.P, s.lod, s.H
        x0, x1, b0, b1 = xs - 0.075, xs + 0.075, -H / 2 + 0.010, -H / 2 + 0.062
        K.box(P, s.p(x0, b0, -0.058), s.p(x1, b1, -0.009), s.sw['xfmr'], MAT, axis='y', c=0 if lod else 0.003)
        K.quad(P, s.p(xs, (b0 + b1) / 2, -0.0585), v3(0, -1, 0), v3(0, 0, 1), 0.13, 0.045, s.sw['label'], MAT)
        if lod:
            return
        # krysninger: svartmalt roer bak, fra slutten av ett roer til starten av neste. Lange krysninger legges langs naermeste rammestag.
        def at(pnt, t=None, d=0.003):
            return v3(s.d0 + d, pnt[1], pnt[2] if t is None else s.cy + t)
        for i in range(1, len(s.ends) - 1, 2):
            a, b = s.ends[i], s.ends[i + 1]
            if np.linalg.norm(a - b) < 0.004:
                continue
            if np.linalg.norm(a - b) < 0.05:
                K.tube(P, [a, b], RT * 0.85, 4, MAT, s.sw['black'], caps=(False, False))
                continue
            tm = (a[2] + b[2]) / 2 - s.cy
            bar = min(s.bars, key=lambda t: abs(t - tm))
            K.tube(P, [a, at(a, bar), at(b, bar), b], RT * 0.85, 4, MAT, s.sw['black'], caps=(False, False))
        # GTO-ledere: fra trafoen langs bunnstaget og opp langs sidestaget til foerste og siste elektrode
        for (e, sx, sg) in ((s.ends[0], x0 + 0.02, -1), (s.ends[-1], x1 - 0.02, 1)):
            top = s.p(sx, b1, -0.02)
            side = sg * (s.W / 2 - 0.004)
            if abs(e[1] - sx) < 0.12:
                pts = [top, top + v3(0, 0, 0.01), v3(s.d0 - 0.003, e[1], e[2] - 0.02), e]
            else:
                pts = [top, top + v3(0, 0, 0.008), s.p(sx + sg * 0.02, -H / 2 + 0.004, -0.011), s.p(side, -H / 2 + 0.004, -0.011), v3(s.d0 - 0.011, side, e[2]), v3(s.d0 - 0.003, e[1] + sg * 0.01, e[2]), e]
            K.tube(P, K.fillet(pts, 0.008, 45), 0.0022, 4, MAT, s.sw['gto'], caps=(False, False))
        # trekkjede med kule
        cb = s.p(x1 - 0.02, b0, -0.03)
        # 5 cm kjede: kula skal ikke henge ned i siktsonen i vinduet eller ned i kjoeleveggens tak (7.6855)
        K.tube(P, [cb, cb - v3(0, 0, 0.05)], 0.0011, 3, MAT, s.sw['chain'], caps=(False, False))
        K.lathe(P, [(0.0005, -0.006), (0.0045, -0.003), (0.0045, 0.003), (0.0005, 0.006)], cb - v3(0, 0, 0.055), v3(0, 0, 1), 6, s.sw['chain'], MAT)

    def cord(s, to, xs=0.0):
        """Ledning fra trafoen til et punkt (i skiltets rom, absolutt)."""
        if s.lod:
            return
        a = s.p(xs - 0.075, -s.H / 2 + 0.035, -0.035)
        K.tube(s.P, K.fillet([a, a - v3(0, 0.03, 0), a - v3(0, 0.05, 0.05), v3(to[0], to[1], a[2] - 0.02), v3(*to)], 0.02, 45), 0.003, 4, MAT, s.sw['cord'], caps=(True, True))

    def chains(s, hs, up_to=0.0):
        """To kjettinger fra rammas topp til pivothoeyden (t = up_to i skiltets rom, absolutt)."""
        P = s.P
        for sg in (-1, 1):
            a = s.p(sg * hs, s.H / 2 - 0.004, -0.004)
            b = v3(a[0], a[1], up_to)
            K.tube(P, [a, b], 0.0024, 3 if s.lod else 4, MAT, s.sw['chain'], caps=(False, False))
            if not s.lod:
                K.tube(P, K.fillet([b + v3(0, 0, -0.004), b + v3(0, 0, 0.0), b + v3(0.012, 0, 0.0), b + v3(0.012, 0, -0.014)], 0.005, 45), 0.0018, 4, MAT, s.sw['chain'])

    def cups(s, hs, glass_d):
        """To sugekopper paa glasset foran skiltet (glass_d = glassets d i skiltets rom), med kroker ned til ramma."""
        P = s.P
        for sg in (-1, 1):
            c = v3(glass_d, sg * hs, 0.0)
            n = 6 if s.lod else 12
            K.lathe(P, [(0.004, -0.018), (0.006, -0.010), (0.016, -0.004), (0.021, 0.0)], c, v3(1, 0, 0), n, s.sw['cup'], MAT, cap0=True, cap1=True)
            a = s.p(sg * hs, s.H / 2 - 0.004, -0.004)
            K.tube(P, [c + v3(-0.016, 0, 0), c + v3(-0.02, 0, -0.012), a], 0.0016, 3, MAT, s.sw['chain'], caps=(False, False))

    def brackets(s, hs):
        """Veggfester: to vinkler fra veggplanet (d = 0 i skiltets rom) til ramma."""
        for sg in (-1, 1):
            K.box(s.P, v3(0, sg * hs - 0.01, -0.03), v3(s.d0 - 0.008, sg * hs + 0.01, -0.027), s.sw['frame'], MAT)


def build(lod, A):
    parts = []
    CH = 0.39          # kjetting i vinduet: fra smygets overkant ned forbi overlyset
    # 1 OPEN: roed skrift i blaa ramme, sugekopper paa glasset
    W, H = 0.62, 0.30
    s = Sign('SM_CalicheLift_NeonOpen', A, lod, W, H, -(0.03 + H / 2), d0=-0.06, slots=[NEON['R'], NEON['B']])
    s.frame([-0.075, 0.075])
    s.tube('B', rr(0.56, 0.245, 0.035, gap=0.05), r=0.006)
    s.strokes('R', word('OPEN', 0.15, 0.0, -0.075))
    s.wiring()
    s.cord((-0.10, -W / 2 - 0.02, -H - 0.05))
    s.cups(0.24, 0.0)
    s.P.notes = dict(hang='to sugekopper paa glassets innside; pivot midt mellom koppene, i glassplanet', size=[W, H])
    parts.append(s.P)
    # 2 ARROYO lager
    W, H = 0.74, 0.40
    s = Sign('SM_CalicheLift_NeonLager', A, lod, W, H, -(CH + H / 2), slots=[NEON['A'], NEON['W'], NEON['R']])
    s.frame([0.005, 0.145, -0.135, -0.065])
    s.strokes('A', word('ARROYO', 0.14, 0.0, 0.005, slant=0.14))
    s.tube('R', [(-0.33, -0.035, 0.02), (-0.20, -0.028, 0.06), (-0.05, -0.045, 0.08), (0.12, -0.022, 0.08), (0.26, -0.04, 0.05), (0.33, -0.025, 0.02)], r=0.005)
    s.strokes('W', word('LAGER', 0.07, 0.0, -0.135), r=0.0045)
    s.wiring()
    s.cord((-0.04, W / 2 - 0.05, 0.0))
    s.chains(W / 2 - 0.05)
    s.P.notes = dict(hang='to kjettinger (0,39 m) fra kroker i smygets overkant; pivot midt mellom krokene', size=[W, H])
    parts.append(s.P)
    # 3 YUCCA LIGHT
    W, H = 0.66, 0.41
    s = Sign('SM_CalicheLift_NeonLight', A, lod, W, H, -(CH + H / 2), slots=[NEON['B'], NEON['W'], NEON['G']])
    s.frame([0.025, 0.155, -0.155, -0.065])
    s.strokes('B', word('YUCCA', 0.13, 0.0, 0.025))
    s.strokes('W', word('LIGHT', 0.09, -0.115, -0.155), r=0.005)
    yb = (0.228, -0.168)
    tips = [(0.118, -0.105), (0.160, -0.040), (0.228, -0.012), (0.292, -0.040), (0.312, -0.110)]
    yp = []
    for i, tp in enumerate(tips):
        yp.append((tp[0], tp[1], 0.003))
        if i < len(tips) - 1:
            yp.append((yb[0] - 0.014 + i * 0.0095, yb[1], 0.004))
    s.tube('G', yp, r=0.0045)
    s.wiring()
    s.cord((-0.04, W / 2 - 0.05, 0.0))
    s.chains(W / 2 - 0.05)
    s.P.notes = dict(hang='to kjettinger (0,39 m); pivot midt mellom krokene', size=[W, H])
    parts.append(s.P)
    # 4 PALOMINO (sigaretter)
    W, H = 0.78, 0.28
    s = Sign('SM_CalicheLift_NeonSmokes', A, lod, W, H, -(CH + H / 2), slots=[NEON['R'], NEON['A']])
    s.frame([-0.015, 0.095, -0.055])
    s.strokes('R', word('PALOMINO', 0.11, 0.0, -0.015))
    s.tube('A', [(-0.34, -0.055, 0.01), (0.34, -0.055, 0.01)], r=0.005)
    K.quad(s.P, s.p(0.12, -0.100, 0.001), v3(0, 1, 0), v3(0, 0, 1), 0.34, 0.05, A.get('plq_smokes', 0.34, 0.05, 'plq_smokes', dens=1300), MAT, back=s.sw['frame'])
    s.wiring(xs=-0.22)
    s.cord((-0.04, W / 2 - 0.05, 0.0), xs=-0.22)
    s.chains(W / 2 - 0.05)
    s.P.notes = dict(hang='to kjettinger (0,39 m); pivot midt mellom krokene', size=[W, H])
    parts.append(s.P)
    # 5 COLD BEER (over kjoeleveggen)
    W, H = 0.50, 0.41
    s = Sign('SM_CalicheLift_NeonColdBeer', A, lod, W, H, -(0.25 + H / 2), slots=[NEON['B'], NEON['R'], NEON['P']])
    s.frame([0.03, 0.16, -0.16, -0.03])
    s.tube('P', rr(0.455, 0.365, 0.04, gap=0.05), r=0.006)
    s.strokes('B', word('COLD', 0.13, 0.0, 0.03))
    s.strokes('R', word('BEER', 0.13, 0.0, -0.16))
    s.wiring()
    s.cord((-0.04, W / 2 - 0.05, 0.0))
    s.chains(W / 2 - 0.05)
    s.P.notes = dict(hang='to kjettinger (0,25 m) fra kroker i himlingen; pivot midt mellom krokene', size=[W, H])
    parts.append(s.P)
    # 6 ICE
    W, H = 0.40, 0.28
    s = Sign('SM_CalicheLift_NeonIce', A, lod, W, H, -(0.25 + H / 2), slots=[NEON['W'], NEON['B']])
    s.frame([-0.03, 0.11, -0.085])
    s.strokes('W', word('ICE', 0.14, 0.0, -0.03))
    zz = [(-0.165, -0.060, 0.004)]
    for i in range(6):
        zz += [(-0.140 + i * 0.055, -0.115 + (0.02 if i % 2 else 0), 0.004), (-0.110 + i * 0.055, -0.060, 0.004)]
    s.tube('B', zz, r=0.0045)
    s.wiring()
    s.cord((-0.04, W / 2 - 0.04, 0.0))
    s.chains(W / 2 - 0.04)
    s.P.notes = dict(hang='to kjettinger (0,25 m) fra himlingen; pivot midt mellom krokene', size=[W, H])
    parts.append(s.P)
    # 7 KAKTUS: saguaro, bakkelinje, maane og stjerne
    W, H = 0.50, 0.74
    s = Sign('SM_CalicheLift_NeonCactus', A, lod, W, H, -(0.06 + H / 2), slots=[NEON['G'], NEON['P'], NEON['A'], NEON['W']])
    s.frame([-0.33, -0.12, 0.10, 0.33])
    b = -0.33
    cz = [(-0.055, 0.00), (-0.055, 0.19), (-0.185, 0.19), (-0.185, 0.45), (-0.115, 0.45), (-0.115, 0.26), (-0.055, 0.26), (-0.055, 0.66), (0.055, 0.66), (0.055, 0.35), (0.115, 0.35),
          (0.115, 0.54), (0.185, 0.54), (0.185, 0.28), (0.055, 0.28), (0.055, 0.00)]
    s.tube('G', [(x, b + y, 0.034) for (x, y) in cz], r=0.006)
    s.tube('P', [(-0.225, b + 0.0, 0.01), (-0.16, b + 0.0, 0.012), (-0.135, b + 0.035, 0.012), (-0.085, b + 0.035, 0.01)], r=0.005)
    s.tube('P', [(0.085, b + 0.02, 0.01), (0.14, b + 0.02, 0.012), (0.165, b - 0.005, 0.012), (0.225, b - 0.005, 0.01)], r=0.005)
    mc = (0.150, 0.295)
    moon = [(mc[0] + 0.050 * math.cos(math.radians(a)), mc[1] + 0.050 * math.sin(math.radians(a)), 0.03) for a in range(70, 291, 22 if not lod else 44)]
    moon += [(mc[0] + 0.025 + 0.040 * math.cos(math.radians(a)), mc[1] + 0.040 * math.sin(math.radians(a)), 0.02) for a in range(250, 109, -28 if not lod else -70)]
    s.tube('A', moon, r=0.005)
    st = (-0.150, 0.285)
    s.tube('W', [(st[0], st[1] + 0.045, 0.003), (st[0] + 0.012, st[1] + 0.012, 0.003), (st[0] + 0.045, st[1], 0.003), (st[0] + 0.012, st[1] - 0.012, 0.003), (st[0], st[1] - 0.045, 0.003),
                 (st[0] - 0.012, st[1] - 0.012, 0.003), (st[0] - 0.045, st[1], 0.003), (st[0] - 0.012, st[1] + 0.012, 0.003), (st[0] - 0.004, st[1] + 0.036, 0.003)], r=0.004)
    s.wiring()
    s.cord((-0.04, W / 2 - 0.05, 0.0))
    s.chains(W / 2 - 0.05)
    s.P.notes = dict(hang='to korte kjettinger (0,06 m) fra himlingen; pivot midt mellom krokene', size=[W, H])
    parts.append(s.P)

    # 8 KLOKKA: reklameklokke med neonring. Viserne er egne mesh.
    R0 = 0.20
    ck = K.Part('SM_CalicheLift_NeonClock', v3(0, 0, 0), [MAT, LIT, NEON['P'], NEON['B']], {})
    cc = v3(0, 0, -R0)                 # urskivas senter under spikeren
    n = 16 if lod else 40
    body = A.get('clock_body', 1.2, 0.14, 'clock_body', dens=600)
    K.lathe(ck, [(R0 - 0.02, 0.0), (R0, 0.004), (R0, 0.058), (R0 - 0.006, 0.066), (R0 - 0.016, 0.066), (R0 - 0.022, 0.050), (R0 - 0.045, 0.026)], cc, v3(1, 0, 0), n, body, MAT)
    K.disc(ck, cc + v3(0.026, 0, 0), v3(0, 1, 0), v3(0, 0, 1), R0 - 0.045, n, A.get('clock_face', 0.31, 0.31, 'clock_face', dens=1700), LIT)
    ring = lambda rad, k: [cc + v3(0.040, rad * math.sin(2 * math.pi * i / k), rad * math.cos(2 * math.pi * i / k)) for i in range(k)]
    K.tube(ck, ring(R0 - 0.031, n), 0.0055, 4 if lod else 6, NEON['P'], None, closed=True)
    K.tube(ck, ring(R0 - 0.019, n), 0.0045, 4 if lod else 6, NEON['B'], None, closed=True)
    if not lod:
        K.lathe(ck, [(0.008, 0.026), (0.008, 0.036), (0.004, 0.040)], cc, v3(1, 0, 0), 8, A.get('sw_frame', 0.3, 0.03), MAT, cap1=True)
        K.tube(ck, K.fillet([cc + v3(0.02, 0.05, -R0 + 0.01), cc + v3(0.02, 0.07, -R0 - 0.06), cc + v3(0.01, 0.06, -R0 - 0.30)], 0.03, 45), 0.003, 4, MAT, A.get('sw_cord', 0.2, 0.012))
    ck.notes = dict(hang='spiker i veggen; pivot oeverst paa bakkanten, urskivas senter 0,20 m under', size=[2 * R0, 2 * R0], centre_local_m=[0.0, 0.0, -R0])
    parts.append(ck)
    hand = A.get('hand', 0.16, 0.03, 'hand')
    for (nm, L, wd) in (('SM_CalicheLift_NeonClockHandH', 0.085, 0.011), ('SM_CalicheLift_NeonClockHandM', 0.130, 0.008)):
        h = K.Part(nm, v3(0, 0, 0), [MAT], {})
        d = 0.031 if 'HandH' in nm else 0.034
        h.poly([v3(d, -wd / 2, -0.02), v3(d, wd / 2, -0.02), v3(d, wd / 3, L), v3(d, -wd / 3, L)], [(hand, 0, 0), (hand, 0, 1), (hand, 1, 1), (hand, 1, 0)], MAT)
        h.notes = dict(moves=True, pivot='urskivas senter; viseren peker opp (+Z) i hvile og dreies om lokal X (ut av skiva)')
        parts.append(h)

    # 9 LYSSKILT i plast med motivpanel (ARROYO)
    W, H, Dp = 0.80, 0.34, 0.11
    ls = K.Part('SM_CalicheLift_LitBeerSign', v3(0, 0, 0), [MAT, LIT], {})
    side = A.get('lit_side', 0.80, 0.12, 'woodplastic')
    fr = 0.028
    c = 0 if lod else 0.004
    for (a0, a1, b0, b1) in ((-W / 2, W / 2, -fr, 0.0), (-W / 2, W / 2, -H, -H + fr)):
        K.box(ls, v3(0.004, a0, b0), v3(Dp, a1, b1), side, MAT, axis='y', c=c)
    for (a0, a1) in ((-W / 2, -W / 2 + fr), (W / 2 - fr, W / 2)):
        K.box(ls, v3(0.004, a0, -H + fr), v3(Dp, a1, -fr), side, MAT, axis='z', c=c, caps=(False, False))
    K.quad(ls, v3(Dp - 0.008, 0, -H / 2), v3(0, 1, 0), v3(0, 0, 1), W - 2 * fr, H - 2 * fr, A.get('lit_front', W - 2 * fr, H - 2 * fr, 'lit_front', dens=1600), LIT)
    K.quad(ls, v3(0.004, 0, -H / 2), v3(0, -1, 0), v3(0, 0, 1), W - 2 * fr, H - 2 * fr, A.get('lit_back', 0.3, 0.12, 'crinkle'), MAT)
    if not lod:
        K.tube(ls, K.fillet([v3(0.05, W / 2 - 0.10, -H), v3(0.05, W / 2 - 0.10, -H - 0.05), v3(0.012, W / 2 - 0.06, -H - 0.12), v3(0.008, W / 2 - 0.06, -H - 0.40)], 0.03, 45), 0.003, 4, MAT, A.get('sw_cord', 0.2, 0.012))
        cb = v3(0.07, -W / 2 + 0.10, -H)
        K.tube(ls, [cb, cb - v3(0, 0, 0.08)], 0.0011, 3, MAT, A.get('sw_chain', 0.4, 0.012), caps=(False, False))
        K.lathe(ls, [(0.0005, -0.006), (0.0045, -0.003), (0.0045, 0.003), (0.0005, 0.006)], cb - v3(0, 0, 0.085), v3(0, 0, 1), 6, A.get('sw_chain', 0.4, 0.012), MAT)
    ls.notes = dict(hang='to noekkelhull bak; pivot oeverst midt paa bakkanten (veggplanet)', size=[W, H, Dp])
    parts.append(ls)

    # 10 SIGARETTPRISLISTE
    W, H = 0.56, 0.72
    pb = K.Part('SM_CalicheLift_CigPriceBoard', v3(0, 0, 0), [MAT], {})
    rim = A.get('board_rim', 0.72, 0.09, 'alurim')
    fr = 0.022
    c = 0 if lod else 0.003
    for (a0, a1, b0, b1) in ((-W / 2, W / 2, -fr, 0.0), (-W / 2, W / 2, -H, -H + fr)):
        K.box(pb, v3(0.0, a0, b0), v3(0.028, a1, b1), rim, MAT, axis='y', c=c, u1=W / 0.72)
    for (a0, a1) in ((-W / 2, -W / 2 + fr), (W / 2 - fr, W / 2)):
        K.box(pb, v3(0.0, a0, -H + fr), v3(0.028, a1, -fr), rim, MAT, axis='z', c=c, caps=(False, False), u1=(H - 2 * fr) / 0.72)
    K.quad(pb, v3(0.016, 0, -H / 2), v3(0, 1, 0), v3(0, 0, 1), W - 2 * fr, H - 2 * fr, A.get('board_front', W - 2 * fr, H - 2 * fr, 'board_front', dens=1500), MAT)
    pb.notes = dict(hang='to skruer i veggen; pivot oeverst midt paa bakkanten (veggplanet)', size=[W, H, 0.028])
    parts.append(pb)

    # klistremerker paa inngangsdoeras nedre rute (foelger bladet; pivot i hengselet som SM_CalicheLift_DoorFrontLeaf)
    dd = K.Part('SM_CalicheLift_DoorDecals', v3(0, 0, 0), [MAT], {})
    bk = A.get('dec_back', 0.06, 0.06, 'dec_back')
    for (nm, w_, h_, yl, zl, rot) in (('dec_lotto', 0.17, 0.115, -0.26, 0.80, 2.0), ('dec_id', 0.115, 0.115, -0.47, 0.82, -3.0), ('dec_safe', 0.20, 0.075, -0.80, 0.84, 1.0),
                                       ('dec_ice', 0.12, 0.12, -0.90, 0.66, -4.0), ('dec_loiter', 0.21, 0.07, -0.30, 0.62, -1.5), ('dec_cash', 0.19, 0.06, -0.62, 0.66, 2.5)):
        a = math.radians(rot)
        Rv, Uv = v3(0, math.cos(a), math.sin(a)), v3(0, -math.sin(a), math.cos(a))
        K.quad(dd, v3(-0.004, yl, zl), Rv, Uv, w_, h_, A.get(nm, w_, h_, nm, dens=2000), MAT, back=bk)
    dd.notes = dict(moves=True, follows='SM_CalicheLift_DoorFrontLeaf', hang='limt paa innsiden av doerglasset, leses utenfra; pivot = bladets hengselpunkt paa gulvet')
    parts.append(dd)
    # oppslag om legitimasjon (innrammet) og hoeydestripe ved doera
    nt = K.Part('SM_CalicheLift_IdNotice', v3(0, 0, 0), [MAT], {})
    W, H = 0.30, 0.38
    K.box(nt, v3(0.0, -W / 2, -H), v3(0.012, W / 2, 0.0), A.get('notice_rim', 0.4, 0.05, 'blackmetal'), MAT, axis='z', c=0 if lod else 0.002)
    K.quad(nt, v3(0.0125, 0, -H / 2), v3(0, 1, 0), v3(0, 0, 1), W - 0.03, H - 0.03, A.get('notice', W - 0.03, H - 0.03, 'notice', dens=2000), MAT)
    nt.notes = dict(hang='en skrue i veggen; pivot oeverst midt paa bakkanten', size=[W, H])
    parts.append(nt)
    hs = K.Part('SM_CalicheLift_HeightStrip', v3(0, 0, 0), [MAT], {})
    K.quad(hs, v3(0.001, 0, 1.675), v3(0, 1, 0), v3(0, 0, 1), 0.05, 0.75, A.get('height_strip', 0.05, 0.75, 'height_strip', dens=1300), MAT)
    hs.notes = dict(hang='teip paa doerkarmens innside; pivot paa gulvet under stripa. Stripa dekker 1,30 til 2,05 m over gulvet (4 ft 6 in til 6 ft 6 in).', size=[0.05, 0.75])
    parts.append(hs)
    return parts


F1 = 5.4175
FLO = F1 + 0.028
FX = -16.975
WY0, WY1 = F1 + 0.675, F1 + 2.425
# Foreslaatte plasser: by-koordinat (x, hoeyde, z) for pivot, og dreining om loddlinja i Blender (grader mot klokka sett ovenfra;
# 0 = skiltet vender mot +x, ut mot forplassen). Unreal-yaw = minus denne.
PLACE = {
    'SM_CalicheLift_NeonOpen': dict(town=[-16.971, WY0 + 1.36, 2071.175], yaw=0, where='soerfaget i frontvinduet (naermest doera), vendt ut; sugekopper paa glasset'),
    'SM_CalicheLift_NeonLager': dict(town=[-17.075, WY1, 2072.0875], yaw=0, where='faget soer for betalingsluka, vendt ut; kjetting fra smygets overkant'),
    'SM_CalicheLift_NeonLight': dict(town=[-17.075, WY1, 2073.9125], yaw=0, where='faget nord for betalingsluka, vendt ut'),
    'SM_CalicheLift_NeonSmokes': dict(town=[-17.075, WY1, 2074.825], yaw=0, where='nordfaget i frontvinduet, vendt ut'),
    'SM_CalicheLift_NeonColdBeer': dict(town=[-26.15, 8.55, 2068.8], yaw=0, where='over kjoeleveggen, fra himlingen, vendt mot butikken'),
    'SM_CalicheLift_NeonCactus': dict(town=[-26.15, 8.55, 2069.75], yaw=0, where='over kjoeleveggen, midt paa'),
    'SM_CalicheLift_NeonIce': dict(town=[-26.15, 8.55, 2070.7], yaw=0, where='over kjoeleveggen, mot nord'),
    'SM_CalicheLift_NeonClock': dict(town=[-17.205, 8.47, 2071.9], yaw=180, where='bak disken: oestveggen over frontvinduet, vendt inn'),
    'SM_CalicheLift_NeonClockHandH': dict(town=[-17.205, 8.27, 2071.9], yaw=180, where='klokkas senter', roll=-55),
    'SM_CalicheLift_NeonClockHandM': dict(town=[-17.205, 8.27, 2071.9], yaw=180, where='klokkas senter', roll=60),
    'SM_CalicheLift_LitBeerSign': dict(town=[-17.205, 8.47, 2074.3], yaw=180, where='bak disken: oestveggen over frontvinduet, vendt inn'),
    'SM_CalicheLift_CigPriceBoard': dict(town=[-18.7, 8.45, 2077.775], yaw=90, where='bak disken: nordveggen over sigaretthylla, vendt mot soer'),
    'SM_CalicheLift_DoorDecals': dict(town=[FX + 0.0525, FLO, 2066.65], yaw=0, where='paa inngangsdoeras blad (samme transform som SM_CalicheLift_DoorFrontLeaf)'),
    'SM_CalicheLift_IdNotice': dict(town=[-20.806, FLO + 2.06, 2072.7], yaw=180, where='paa sigarettkassas front over disken, ved Toms MUST BE 18-kort, vendt mot kunden'),
    'SM_CalicheLift_HeightStrip': dict(town=[-17.221, FLO, 2067.785], yaw=180, where='paa listverket ved inngangsdoeras laaskant, inne, vendt inn i butikken'),
}


def make():
    A = K.Atlas(TSET, 2048, 2048, 1024.0)
    p0 = build(0, A)
    p1 = build(1, A)
    A.pack()
    return A, p0, p1
