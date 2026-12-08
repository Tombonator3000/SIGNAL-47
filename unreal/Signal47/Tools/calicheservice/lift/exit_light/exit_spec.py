"""Maal for noedlys og EXIT-skilt (meter). Brukes av baade paint_exit.py (Pillow) og build_exit_light.py (Blender).

Akser: x = hoeyre sett forfra, veggen er y = 0, fronten vender mot -y, z = opp. Pivot staar under hvert mesh.
"""
NAME = 'exit_light'
MAT = 'M_CalicheLift_ExitLight'
TEX = 'T_CalicheLift_ExitLight'
BRAND = 'TRU-BEACON'

# EXIT-bokstaver etter amerikansk regel: 6 tommer hoye, strek 3/4 tomme.
LET_H, LET_S = 0.152, 0.019
LET_W = dict(E=0.056, X=0.064, I=0.019, T=0.056)
LET_GAP = 0.016
WORD_W = sum(LET_W.values()) + 3 * LET_GAP          # 0.243

SIGN = dict(w=0.330, h=0.210, d=0.070, r=0.005)     # veggskilt, en side
CEIL = dict(w=0.330, h=0.210, d=0.070, r=0.005, canopy=(0.300, 0.075, 0.022), stem=0.028, stem_x=0.090)
COMBO = dict(w=0.330, h=0.245, d=0.095, r=0.005, word_z=0.0175, head_x=0.110, btn=(0.100, -0.0985), pilot=(0.130, -0.0985))
UNIT = dict(w=0.320, h=0.190, d=0.115, r=0.005, head_x=0.095, btn=(0.105, -0.055), pilot=(0.135, -0.055))
KNUCKLE_H = 0.030                                   # kulas sentrum over husets topp
HEAD = dict(lens_r=0.052, lens_z=0.058, lens_y=-0.041, body_r=0.062, rear_y=0.030, front_y=-0.045)
CONDUIT = dict(r=0.0089, wall=0.030, stub=0.100, piece=0.500)
SEAM = 0.007                                        # malt fuge rundt frontplata


def letters(cx=0.0, cz=0.0, mirror=False):
    """Polygoner (x, z) for E, X, I, T, sentrert om (cx, cz)."""
    H, s = LET_H, LET_S
    out = {}
    x = -WORD_W / 2
    for ch in 'EXIT':
        w = LET_W[ch]
        if ch == 'E':
            m0, m1, wm = (H - s) / 2, (H + s) / 2, w * .86
            p = [(0, 0), (w, 0), (w, s), (s, s), (s, m0), (wm, m0), (wm, m1), (s, m1), (s, H - s), (w, H - s), (w, H), (0, H)]
        elif ch == 'X':
            a = s * 1.18
            c1 = H * (w / 2 - a) / (w - a)
            p = [(0, 0), (a, 0), (w / 2, c1), (w - a, 0), (w, 0), ((w + a) / 2, H / 2), (w, H), (w - a, H), (w / 2, H - c1),
                 (a, H), (0, H), ((w - a) / 2, H / 2)]
        elif ch == 'I':
            p = [(0, 0), (w, 0), (w, H), (0, H)]
        else:
            p = [(w / 2 - s / 2, 0), (w / 2 + s / 2, 0), (w / 2 + s / 2, H - s), (w, H - s), (w, H), (0, H), (0, H - s),
                 (w / 2 - s / 2, H - s)]
        q = [(x + px, pz - H / 2) for px, pz in p]
        if mirror:
            q = [(-px, pz) for px, pz in reversed(q)]
        out[ch] = [(cx + px, cz + pz) for px, pz in q]
        x += w + LET_GAP
    return out
