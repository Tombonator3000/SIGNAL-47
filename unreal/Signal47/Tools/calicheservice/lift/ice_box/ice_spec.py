"""Isboksen paa frontveggen (ice_box): geometrien som tall. Ren Python (liftkit), ingen bpy.

Klassisk utendoers fryseskap for poseis med to skraa, isolerte doerer. Oppdiktet merke BLUE NORTHER ICE CO.
Objektrom: x = front mot +x (ut paa forplassen), y = minus tre-Z (betrakterens hoeyre), z = opp.
Pivot: midt i fotavtrykket paa hoeyeste bakkepunkt under boksen (tre 7983.41, 4.78, 2069.0). Plata faller 10 cm
under fotavtrykket; sokkel og bein gaar derfor ned til -0.12.
"""
import math
import numpy as np
import liftkit as K

NAME = 'ice_box'
TSET = 'T_CalicheLift_IceBox'
TEX = 2048
TARGET = 512.0
CAB = 'SM_CalicheLift_IceBox'
DOORL = 'SM_CalicheLift_IceDoorL'       # betrakterens venstre (mot nord, tre +Z)
DOORR = 'SM_CalicheLift_IceDoorR'
BAGS = 'SM_CalicheLift_IceBags'
BAG = 'SM_CalicheLift_IceBag'
MAT = 'M_CalicheLift_IceBox'
PIVOT_THREE = (7983.41, 4.78, 2069.0)

W = 0.685                               # halv bredde (1,37 m)
PROF = [(-0.39, 0.04), (0.39, 0.04), (0.39, 0.82), (0.07, 1.60), (-0.39, 1.60)]
P2 = np.array((0.39, 0.0, 0.82))        # kneet: her starter skraaflaten
ES = K.unit((-0.32, 0.0, 0.78))         # opp langs skraaflaten (hengselaksens retning)
NS = np.array((ES[2], 0.0, -ES[0]))     # skraaflatens normal
RS = np.array([NS, (0, 1, 0), ES]).T    # skraarammen: lokal x = ut, y = y, z = opp langs flaten
LS = float(np.hypot(0.32, 0.78))        # 0,843 m
OY0, OY1, OZ0, OZ1, JD = 0.035, 0.62, 0.07, 0.775, 0.06     # doeraapningene i skraarammen, karmdybde
DY0, DY1, DZ0, DZ1, DX0, DX1 = 0.01, 0.645, 0.045, 0.80, 0.006, 0.058   # doerbladene
HY, HX = 0.652, 0.03                    # hengselaksen: lokal (HX, +-HY, z)
FLOOR = 0.62                            # gulvet i fryserommet
BAG_SIZE = (0.24, 0.40, 0.105)
BAG_SPOT = (0.80, 0.35, -0.045)         # der loesposen ligger i forhaandsvisningen (fri rekvisitt, pivot midt under)


def sl(p):
    return P2 + RS @ np.array(p, float)


HINGE = {DOORL: sl((HX, -HY, DZ0)), DOORR: sl((HX, HY, DZ0))}
MESHES = [
    dict(mesh=CAB, slots=[MAT], origin=(0, 0, 0), moves=False,
         ucx=[((-0.39, -W, -0.12), (0.39, W, 0.82)), ((-0.39, -W, 0.82), (0.07, W, 1.82)), ((0.07, -W, 0.82), (0.23, W, 1.21))]),
    dict(mesh=DOORL, slots=[MAT], origin=tuple(HINGE[DOORL]), ucx=[], moves=True),
    dict(mesh=DOORR, slots=[MAT], origin=tuple(HINGE[DOORR]), ucx=[], moves=True),
    dict(mesh=BAGS, slots=[MAT], origin=(0, 0, 0), ucx=[], moves=False, shared_uv=True),
    dict(mesh=BAG, slots=[MAT], origin=BAG_SPOT, ucx=[], moves=True, shared_uv=True),
]
# poser i fryserommet: (senter x, y, z, dreining om z, vipp om y, vipp om x)
BAG_LAYOUT = [
    (0.10, -0.46, FLOOR + 0.035, 4, 0, 0), (0.08, -0.16, FLOOR + 0.035, -6, 0, 0), (0.11, 0.15, FLOOR + 0.035, 3, 0, 0), (0.07, 0.45, FLOOR + 0.035, -3, 0, 0),
    (0.06, -0.33, FLOOR + 0.118, 82, 0, 4), (0.10, 0.06, FLOOR + 0.122, 8, 3, 0), (0.07, 0.38, FLOOR + 0.120, -11, 0, -4),
    (0.10, -0.02, FLOOR + 0.205, 95, 0, 3), (-0.20, 0.42, FLOOR + 0.125, 0, 74, 0), (-0.21, -0.20, FLOOR + 0.125, 4, 70, 0),
]


def build(lod=0):
    k = K.Kit(lod, MAT)
    k.mesh(CAB)
    k.cbox('plinth', (-0.33, -0.62, -0.11), (0.33, 0.62, 0.04), 0.003, kind='black', dens=0.4, skip=('+z', '-z'))
    for n, (x, y) in enumerate(((-0.35, -0.645), (-0.35, 0.645), (0.35, -0.645), (0.35, 0.645))):
        k.cyl('leg%d' % n, (x, y, -0.11), (x, y, 0.04), 0.02, 8, 'steel', 0.6, caps=(False, False))
        k.cyl('foot%d' % n, (x, y, -0.12), (x, y, -0.106), 0.038, 10, 'steel', 0.6, caps=(False, True))
    k.cprism('cab', PROF, -W, W, 0.006, kind='white', names=['bottom', 'front', 'slope', 'top', 'back'], skip=('bottom', 'slope'), denss={'back': 0.5, 'top': 0.6})
    # skraaflaten med to aapninger, karmer og innsiden av frontplata
    k.frame(RS, P2)
    b, Wb = 0.006, W - 0.006
    so = k.island('cab.slope', [k.L(p) for p in ((0, -W, 0), (0, W, 0), (0, W, LS), (0, -W, LS))], k.Ln((1, 0, 0)), 'white', 1.0)
    for (y0, y1, z0, z1) in ((-Wb, Wb, b, OZ0), (-Wb, Wb, OZ1, LS - b), (-Wb, -OY1, OZ0, OZ1), (-OY0, OY0, OZ0, OZ1), (OY1, Wb, OZ0, OZ1)):
        k.quad([k.L((0, y0, z0)), k.L((0, y1, z0)), k.L((0, y1, z1)), k.L((0, y0, z1))], [k.Ln((1, 0, 0))] * 4, so)
    si = k.island('liner.slope', [k.L(p) for p in ((-JD, -0.63, 0.012), (-JD, 0.63, 0.012), (-JD, 0.63, 0.803), (-JD, -0.63, 0.803))], k.Ln((-1, 0, 0)), 'liner', 0.6)
    for (y0, y1, z0, z1) in ((-0.63, 0.63, 0.012, OZ0), (-0.63, 0.63, OZ1, 0.803), (-0.63, -OY1, OZ0, OZ1), (-OY0, OY0, OZ0, OZ1), (OY1, 0.63, OZ0, OZ1)):
        k.quad([k.L((-JD, y0, z0)), k.L((-JD, y1, z0)), k.L((-JD, y1, z1)), k.L((-JD, y0, z1))], [k.Ln((-1, 0, 0))] * 4, si)
    for nm, (ya, yb) in (('L', (-OY1, -OY0)), ('R', (OY0, OY1))):
        k.plane('jamb%s.a' % nm, [(0, ya, OZ0), (-JD, ya, OZ0), (-JD, ya, OZ1), (0, ya, OZ1)], (0, 1, 0), 'jamb', 0.8)
        k.plane('jamb%s.b' % nm, [(0, yb, OZ0), (-JD, yb, OZ0), (-JD, yb, OZ1), (0, yb, OZ1)], (0, -1, 0), 'jamb', 0.8)
        k.plane('jamb%s.lo' % nm, [(0, ya, OZ0), (0, yb, OZ0), (-JD, yb, OZ0), (-JD, ya, OZ0)], (0, 0, 1), 'jamb', 0.8)
        k.plane('jamb%s.hi' % nm, [(0, ya, OZ1), (0, yb, OZ1), (-JD, yb, OZ1), (-JD, ya, OZ1)], (0, 0, -1), 'jamb', 0.8)
    k.cbox('driprail', (0.0, -0.66, 0.806), (0.022, 0.66, 0.816), 0.002, kind='alu', skip=('-x',))
    k.frame()
    k.cprism('liner', [(-0.33, FLOOR), (0.33, FLOOR), (0.33, 0.808), (0.0297, 1.54), (-0.33, 1.54)], -0.63, 0.63, 0, kind='liner', dens=0.6,
             names=['floor', 'front', 'slope', 'ceil', 'back'], skip=('slope',), inside=True)
    # skiltkassa paa toppen, koblingsboks og roer til veggen, termometer, avloep
    k.cbox('header', (-0.12, -W, 1.60), (0.06, W, 1.82), 0.005, kind='blue', skip=('-z',), denss={'-x': 0.5, '+z': 0.6, '+x': 1.2})
    k.cbox('jbox', (-0.35, 0.38, 1.60), (-0.23, 0.50, 1.665), 0.003, kind='galv', skip=('-z',), dens=0.8)
    k.cyl('conduit', (-0.35, 0.44, 1.632), (-0.41, 0.44, 1.632), 0.011, 8, 'galv', 0.8, caps=(False, False))
    k.cyl('thermo', (0.39, 0.585, 0.745), (0.402, 0.585, 0.745), 0.032, 16, 'chrome', 2.0, caps=(False, True))
    k.cyl('drain', (0.22, -W, 0.10), (0.22, -W - 0.035, 0.10), 0.012, 8, 'galv', 0.8, caps=(False, True))
    # kompressorrist nederst i fronten
    G = dict(y0=-0.60, y1=0.60, z0=0.085, z1=0.295)
    t = 0.022
    for nm, lo, hi in (('gt', (0.39, G['y0'] - t, G['z1']), (0.398, G['y1'] + t, G['z1'] + t)), ('gb', (0.39, G['y0'] - t, G['z0'] - t), (0.398, G['y1'] + t, G['z0'])),
                       ('gl', (0.39, G['y0'] - t, G['z0']), (0.398, G['y0'], G['z1'])), ('gr', (0.39, G['y1'], G['z0']), (0.398, G['y1'] + t, G['z1'])),
                       ('gm', (0.39, -0.011, G['z0']), (0.398, 0.011, G['z1']))):
        k.cbox('grille.' + nm, lo, hi, 0.002, kind='alu', skip=('-x',))
    if lod == 0:
        for n in range(7):
            k.frame(K.rot_y(-40), (0.3975, 0, G['z0'] + 0.016 + n * 0.030))
            k.cbox('gslat%d' % n, (-0.0012, G['y0'], -0.013), (0.0012, G['y1'], 0.013), 0.0, kind='black', dens=0.5)
        k.frame()
    # doerene: egne deler, pivot nederst paa hengselaksen
    for name, sg in ((DOORL, -1), (DOORR, 1)):
        k.mesh(name, HINGE[name])
        k.frame(RS, P2)
        ya, yb = (-DY1, -DY0) if sg < 0 else (DY0, DY1)
        key = 'door' + ('L' if sg < 0 else 'R')
        k.cbox(key, (DX0, ya, DZ0), (DX1, yb, DZ1), 0.006, kind='white', kinds={'-x': 'liner'}, denss={'+x': 1.2})
        g0, g1, h0, h1, gw = ya + 0.012, yb - 0.012, DZ0 + 0.012, DZ1 - 0.012, 0.016     # pakningen: en ring mot karmen
        for gn, lo, hi in (('ga', (0.0, g0, h0), (DX0, g1, h0 + gw)), ('gb', (0.0, g0, h1 - gw), (DX0, g1, h1)),
                           ('gc', (0.0, g0, h0 + gw), (DX0, g0 + gw, h1 - gw)), ('gd', (0.0, g1 - gw, h0 + gw), (DX0, g1, h1 - gw))):
            k.cbox('%s.%s' % (key, gn), lo, hi, 0.0, kind='rubber', dens=0.4, skip=('+x',))
        yh = sg * 0.085
        for j, z in enumerate((0.325, 0.515)):
            k.cbox('%s.post%d' % (key, j), (DX1, yh - 0.011, z), (DX1 + 0.034, yh + 0.011, z + 0.022), 0.002, kind='chrome', skip=('-x',))
        k.cbox(key + '.bar', (DX1 + 0.026, yh - 0.014, 0.285), (DX1 + 0.047, yh + 0.014, 0.575), 0.005, kind='chrome', denss={'+x': 1.5})
        for j, z in enumerate((0.11, 0.62)):
            k.cyl('%s.hinge%d' % (key, j), (HX, sg * HY, z), (HX, sg * HY, z + 0.09), 0.011, 8, 'steel', 0.8)
            y0, y1 = sorted((sg * HY, sg * (HY - 0.05)))
            k.cbox('%s.leaf%d' % (key, j), (DX1, y0, z + 0.005), (DX1 + 0.004, y1, z + 0.085), 0.001, kind='steel', skip=('-x',))
        k.frame()
    # posene i fryserommet (ett trykk, delt UV) og en loes pose
    k.mesh(BAGS)
    share = None
    for n, (x, y, z, rz, ry, rx) in enumerate(BAG_LAYOUT):
        k.frame(K.rot_z(rz) @ K.rot_y(ry) @ K.rot_x(rx), (x, y, z))
        got = k.pillow('bag', BAG_SIZE, 'bag', 1.0, seed=11 + n, share=share)
        share = share or got
    k.mesh(BAG, BAG_SPOT)
    k.frame(K.rot_z(-25), (BAG_SPOT[0], BAG_SPOT[1], BAG_SPOT[2] + 0.033))
    k.pillow('bag', BAG_SIZE, 'bag', 1.0, seed=5, share=share)
    k.frame()
    return k


def kits(layout=None, repack=False):
    """LOD0 og LOD1 med samme UV. layout = sti til layout.json i utmappa: malerskriptet pakker og skriver den (repack),
    Blender og forhaandsvisningen leser den."""
    import os
    k0 = build(0)
    if layout and os.path.exists(layout) and not repack:
        k0.load_layout(layout)
    else:
        k0.pack(TEX, TARGET)
        if layout:
            k0.save_layout(layout)
    k1 = build(1)
    k1.adopt(k0)
    return k0, k1


OPEN = {DOORL: (tuple(ES), -105), DOORR: (tuple(ES), 105)}
HIDE1 = {BAG: 'hide'}
VIEWS = [
    ('front', (4.0, 0.0, 1.55), (0.0, 0.0, 0.9), 50, dict(HIDE1)),
    ('trekvart', (3.2, 2.4, 1.55), (0.0, 0.0, 0.9), 52, {}),
    ('naer', (1.75, 0.55, 1.55), (0.25, 0.1, 1.0), 62, dict(HIDE1)),
    ('aapen', (1.7, -0.35, 1.55), (0.0, 0.0, 0.95), 68, dict(OPEN, **HIDE1)),
    ('nord', (1.9, -2.3, 1.55), (0.0, 0.0, 0.85), 55, dict(HIDE1)),
    ('pose', (1.45, 0.75, 0.75), (0.80, 0.35, 0.0), 45, {}),
    ('bak', (-2.6, 1.9, 1.7), (0.0, 0.0, 0.9), 52, dict(HIDE1)),
    ('natt', (3.0, 1.6, 1.55), (0.0, 0.0, 0.95), 52, {DOORR: (tuple(ES), 105)}),
]
G = -0.05
SOFT_ENV = [([(-0.41, -3, G), (6, -3, G), (6, 3, G), (-0.41, 3, G)], (0.62, 0.60, 0.55)),
            ([(-0.41, -3, G), (-0.41, 3, G), (-0.41, 3, 3.6), (-0.41, -3, 3.6)], (0.72, 0.52, 0.36))]
NO_ENV = ('bak',)
NIGHT_LAMP = (-0.03, 0.1, 3.9)          # lysroeret under markisen rett over (tre z 2068.9)
