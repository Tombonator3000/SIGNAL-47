"""Brusautomaten ved kassevinduet (soda_machine): geometrien som tall. Ren Python (liftkit), ingen bpy.

Staaende boks-/flaskeautomat fra 1970- og 80-tallet, oppdiktet merke FIZZ COLA (Toms eget fra gs_labels.py).
Objektrom: x = front mot +x (ut paa forplassen), y = minus tre-Z (betrakterens hoeyre naar han staar foran), z = opp.
Pivot: midt i fotavtrykket, paa hoeyeste bakkepunkt under automaten (tre 7983.43, 5.135, 2076.5). Plata heller 9 cm
under fotavtrykket; sokkelen og beina gaar derfor ned til -0.11.
"""
import math
import numpy as np
import liftkit as K

NAME = 'soda_machine'
TSET = 'T_CalicheLift_SodaMachine'
TEX = 2048
TARGET = 512.0
BODY = 'SM_CalicheLift_SodaMachine'
FLAP = 'SM_CalicheLift_SodaFlap'
MAT = 'M_CalicheLift_SodaMachine'
PANEL = 'M_SodaPanel'
PIVOT_THREE = (7983.43, 5.135, 2076.5)      # tre-verdenens meter (X, Y opp, Z)
FLAP_PIVOT = (0.382, -0.12, 0.396)          # hengselaksen (langs y), midt paa klaffen
MESHES = [
    dict(mesh=BODY, slots=[MAT, PANEL], origin=(0, 0, 0), ucx=[((-0.41, -0.49, -0.10), (0.42, 0.49, 1.86))], moves=False),
    dict(mesh=FLAP, slots=[MAT], origin=FLAP_PIVOT, ucx=[], moves=True),
]
# maal brukt av malerskriptet
DOOR = dict(y0=-0.478, y1=0.478, z0=0.035, z1=1.825, x=0.41)
SIGN = dict(y0=-0.402, y1=0.142, z0=0.628, z1=1.712)
HOLE = dict(y0=-0.38, y1=0.14, z0=0.17, z1=0.40)
COL = dict(y0=0.20, y1=0.44, z0=0.60, z1=1.74)
BUTTONS = [(0.235, 0.405, 1.60 - k * 0.105, 1.68 - k * 0.105) for k in range(6)]
VENT = dict(y0=-0.38, y1=0.38, z0=0.12, z1=0.70)
SELECT = ['FIZZ COLA', 'FIZZ COLA', 'LIME RICKY', 'SUNNY ORANGE', 'DR. PECOS', 'OLD CORRAL']


def build(lod=0):
    k = K.Kit(lod, MAT)
    k.mesh(BODY)
    X = (1, 0, 0)
    # sokkel og bein
    k.cbox('plinth', (-0.33, -0.40, -0.10), (0.29, 0.40, 0.03), 0.003, kind='black', dens=0.5, skip=('+z', '-z'))
    for n, (x, y) in enumerate(((-0.365, -0.44), (-0.365, 0.44), (0.345, -0.44), (0.345, 0.44))):
        k.cyl('leg%d' % n, (x, y, -0.10), (x, y, 0.03), 0.019, 8, 'steel', 0.6, caps=(False, False))
        k.cyl('foot%d' % n, (x, y, -0.11), (x, y, -0.097), 0.036, 10, 'steel', 0.6, caps=(False, True))
    # skap, pakning, doer, topp
    k.cbox('cab', (-0.395, -0.48, 0.03), (0.265, 0.48, 1.83), 0.006, kind='red', skip=('+x', '-z', '+z'), denss={'-x': 0.7})
    k.cbox('gasket', (0.262, -0.468, 0.042), (0.273, 0.468, 1.818), 0.0, kind='rubber', dens=0.3, skip=('+x', '-x'))
    d = k.cbox('door', (0.27, DOOR['y0'], DOOR['z0']), (0.41, DOOR['y1'], DOOR['z1']), 0.005, kind='red', skip=('+x', '-x'), denss={'-z': 0.4, '+z': 0.4})
    k.cbox('cap', (-0.405, -0.487, 1.83), (0.416, 0.487, 1.862), 0.004, kind='galv', skip=('-z',), denss={'+z': 0.7})
    # doerfronten med hull for uttaket
    fr = k.island('door.front', [(0.41, DOOR['y0'], DOOR['z0']), (0.41, DOOR['y1'], DOOR['z0']), (0.41, DOOR['y1'], DOOR['z1']), (0.41, DOOR['y0'], DOOR['z1'])], X, 'red', 1.5)
    ya, yb, za, zb = DOOR['y0'] + 0.005, DOOR['y1'] - 0.005, DOOR['z0'] + 0.005, DOOR['z1'] - 0.005
    H = HOLE
    for (y0, y1, z0, z1) in ((ya, H['y0'], za, zb), (H['y1'], yb, za, zb), (H['y0'], H['y1'], za, H['z0']), (H['y0'], H['y1'], H['z1'], zb)):
        k.quad([(0.41, y0, z0), (0.41, y1, z0), (0.41, y1, z1), (0.41, y0, z1)], [X] * 4, fr)
    xb = 0.285
    k.plane('chute.left', [(0.41, H['y0'], H['z0']), (xb, H['y0'], H['z0']), (xb, H['y0'], H['z1']), (0.41, H['y0'], H['z1'])], (0, 1, 0), 'dark')
    k.plane('chute.right', [(0.41, H['y1'], H['z0']), (xb, H['y1'], H['z0']), (xb, H['y1'], H['z1']), (0.41, H['y1'], H['z1'])], (0, -1, 0), 'dark')
    k.plane('chute.top', [(0.41, H['y0'], H['z1']), (xb, H['y0'], H['z1']), (xb, H['y1'], H['z1']), (0.41, H['y1'], H['z1'])], (0, 0, -1), 'dark', 0.6)
    k.plane('chute.tray', [(0.41, H['y0'], H['z0']), (xb, H['y0'], H['z0']), (xb, H['y1'], H['z0']), (0.41, H['y1'], H['z0'])], (0, 0, 1), 'steel')
    k.plane('chute.back', [(xb, H['y0'], H['z0']), (xb, H['y1'], H['z0']), (xb, H['y1'], H['z1']), (xb, H['y0'], H['z1'])], X, 'dark')
    # ramme rundt uttaket
    t = 0.02
    for nm, lo, hi in (('ct', (0.41, H['y0'] - t, H['z1']), (0.417, H['y1'] + t, H['z1'] + t)), ('cb', (0.41, H['y0'] - t, H['z0'] - t), (0.417, H['y1'] + t, H['z0'])),
                       ('cl', (0.41, H['y0'] - t, H['z0']), (0.417, H['y0'], H['z1'])), ('cr', (0.41, H['y1'], H['z0']), (0.417, H['y1'] + t, H['z1']))):
        k.cbox('chutetrim.' + nm, lo, hi, 0.002, kind='alu', skip=('-x',))
    k.cyl('flaprod', (0.382, H['y0'], 0.399), (0.382, H['y1'], 0.399), 0.005, 6, 'steel', 0.6, caps=(False, False))
    # lysskiltet: ramme og plate
    S, t = SIGN, 0.028
    for nm, lo, hi in (('st', (0.41, S['y0'] - t, S['z1']), (0.419, S['y1'] + t, S['z1'] + t)), ('sb', (0.41, S['y0'] - t, S['z0'] - t), (0.419, S['y1'] + t, S['z0'])),
                       ('sl', (0.41, S['y0'] - t, S['z0']), (0.419, S['y0'], S['z1'])), ('sr', (0.41, S['y1'], S['z0']), (0.419, S['y1'] + t, S['z1']))):
        k.cbox('bezel.' + nm, lo, hi, 0.0025, kind='alu', skip=('-x',))
    k.plane('sign', [(0.4125, S['y0'], S['z0']), (0.4125, S['y1'], S['z0']), (0.4125, S['y1'], S['z1']), (0.4125, S['y0'], S['z1'])], X, 'panel', 1.5, PANEL)
    # valgsoeylen: staalplate, seks knapper, myntinnkast, returspak, returskaal, laas
    C = COL
    k.cbox('colplate', (0.41, C['y0'], C['z0']), (0.414, C['y1'], C['z1']), 0.0015, kind='steel', skip=('-x',), denss={'+x': 1.5})
    for n, (y0, y1, z0, z1) in enumerate(BUTTONS):
        k.cbox('btn%d' % n, (0.414, y0, z0), (0.426, y1, z1), 0.003, kind='black', skip=('-x',), kinds={'+x': 'button'}, denss={'+x': 1.6}, slots={'+x': PANEL})
    k.cbox('coinslot', (0.414, 0.335, 0.875), (0.427, 0.395, 0.965), 0.003, kind='chrome', skip=('-x',), denss={'+x': 1.6})
    k.cbox('retlever', (0.414, 0.245, 0.885), (0.434, 0.285, 0.955), 0.004, kind='chrome', skip=('-x',), denss={'+x': 1.6})
    for nm, lo, hi in (('rt', (0.414, 0.25, 0.755), (0.424, 0.39, 0.77)), ('rb', (0.414, 0.25, 0.655), (0.424, 0.39, 0.67)),
                       ('rl', (0.414, 0.25, 0.67), (0.424, 0.265, 0.755)), ('rr', (0.414, 0.375, 0.67), (0.424, 0.39, 0.755))):
        k.cbox('retcup.' + nm, lo, hi, 0.002, kind='chrome', skip=('-x',))
    k.cyl('lock', (0.414, 0.32, 0.815), (0.428, 0.32, 0.815), 0.017, 14, 'chrome', 1.6, caps=(False, True))
    k.cyl('lockrim', (0.414, 0.32, 0.815), (0.418, 0.32, 0.815), 0.024, 14, 'chrome', 1.0, caps=(False, True))
    # halvrunde aluminiumslister langs doerkantene, skruehoder i skiltrammens hjoerner
    for n, y in enumerate((DOOR['y0'] + 0.022, DOOR['y1'] - 0.022)):
        k.cyl('trim%d' % n, (0.408, y, 0.135), (0.408, y, DOOR['z1'] - 0.004), 0.013, 10, 'alu', 1.0, caps=(True, True))
    if lod == 0:
        n = 0
        for y in (S['y0'] - 0.014, S['y1'] + 0.014):
            for z in (S['z0'] - 0.014, (S['z0'] + S['z1']) / 2, S['z1'] + 0.014):
                k.cyl('bscrew%d' % n, (0.419, y, z), (0.4215, y, z), 0.0065, 8, 'steel', 1.5, caps=(False, True), r1=0.0045)
                n += 1
    # hasp og hengelaas paa laassiden (mot soer): eieren stoler ikke paa sylinderlaasen
    zh = 1.02
    k.cbox('hasp.cab', (0.15, 0.48, zh - 0.03), (0.262, 0.486, zh + 0.03), 0.0015, kind='steel', skip=('-y',))
    k.cbox('hasp.door', (0.275, 0.478, zh - 0.03), (0.36, 0.484, zh + 0.03), 0.0015, kind='steel', skip=('-y',))
    k.cbox('hasp.leaf', (0.235, 0.486, zh - 0.022), (0.345, 0.4905, zh + 0.022), 0.0015, kind='steel')
    k.cyl('hasp.knuckle', (0.238, 0.4885, zh - 0.034), (0.238, 0.4885, zh + 0.034), 0.006, 8, 'steel', 0.8)
    k.cbox('hasp.staple', (0.318, 0.484, zh - 0.008), (0.326, 0.512, zh + 0.008), 0.002, kind='steel')
    k.cbox('padlock', (0.300, 0.4925, zh - 0.085), (0.345, 0.5125, zh - 0.03), 0.004, kind='brass', dens=1.5)
    for n, (p0, p1) in enumerate((((0.309, 0.5025, zh - 0.03), (0.309, 0.5025, zh + 0.012)), ((0.336, 0.5025, zh - 0.03), (0.336, 0.5025, zh + 0.012)),
                                  ((0.309, 0.5025, zh + 0.012), (0.3225, 0.5025, zh + 0.024)), ((0.3225, 0.5025, zh + 0.024), (0.336, 0.5025, zh + 0.012)))):
        k.cyl('shackle%d' % n, p0, p1, 0.004, 8, 'chrome', 1.0, caps=(False, False))
    # sparkeplate, hengsler
    k.cbox('kick', (0.41, -0.47, 0.042), (0.4135, 0.47, 0.125), 0.0015, kind='black', skip=('-x',), denss={'+x': 1.2})
    for n, z in enumerate((0.22, 0.93, 1.62)):
        k.cyl('hinge%d' % n, (0.268, -0.489, z), (0.268, -0.489, z + 0.085), 0.011, 8, 'steel', 0.8)
    # bak: luftrist med ramme og lameller
    V = VENT
    t = 0.025
    for nm, lo, hi in (('vt', (-0.404, V['y0'] - t, V['z1']), (-0.395, V['y1'] + t, V['z1'] + t)), ('vb', (-0.404, V['y0'] - t, V['z0'] - t), (-0.395, V['y1'] + t, V['z0'])),
                       ('vl', (-0.404, V['y0'] - t, V['z0']), (-0.395, V['y0'], V['z1'])), ('vr', (-0.404, V['y1'], V['z0']), (-0.395, V['y1'] + t, V['z1']))):
        k.cbox('ventframe.' + nm, lo, hi, 0.002, kind='black', dens=0.6, skip=('+x',))
    if lod == 0:
        for n in range(10):
            k.frame(K.rot_y(35), (-0.411, 0, V['z0'] + 0.03 + n * 0.058))
            k.cbox('slat%d' % n, (-0.002, V['y0'], -0.026), (0.002, V['y1'], 0.026), 0.0, kind='black', dens=0.5)
        k.frame()
    # klaffen i uttaket: egen del, pivot paa hengselaksen
    k.mesh(FLAP, FLAP_PIVOT)
    k.cbox('flap', (0.378, H['y0'] + 0.004, 0.215), (0.386, H['y1'] - 0.004, 0.396), 0.002, kind='smoke')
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


# (navn, oeye, se mot, synsfelt, positur) i objektrom. Spillerens oeyehoeyde 1,6 m over bakken (bakken ligger ca. 0,05 under pivot).
VIEWS = [
    ('front', (4.0, 0.0, 1.55), (0.0, 0.0, 0.95), 52, {}),
    ('trekvart', (3.3, 2.3, 1.55), (0.0, 0.0, 0.95), 52, {}),
    ('nord', (1.3, -1.3, 1.55), (0.0, 0.0, 0.85), 80, {}),
    ('naer', (1.45, 0.75, 1.55), (0.41, 0.2, 1.05), 50, {}),
    ('uttak', (1.2, -0.5, 0.9), (0.41, -0.1, 0.3), 50, {FLAP: ((0, 1, 0), 18)}),
    ('bak', (-2.6, -1.6, 1.55), (0.0, 0.0, 0.8), 40, {}),
    ('natt', (2.9, -1.5, 1.55), (0.0, 0.0, 0.95), 40, {}),
]

G = -0.05
SOFT_ENV = [([(-0.43, -3, G), (6, -3, G), (6, 3, G), (-0.43, 3, G)], (0.62, 0.60, 0.55)),
            ([(-0.43, -3, G), (-0.43, 3, G), (-0.43, 3, 3.2), (-0.43, -3, 3.2)], (0.72, 0.52, 0.36))]

NO_ENV = ('bak',)
NIGHT_LAMP = (0.6, 2.9, 3.55)     # lysroeret under markisen ved nattluka (tre z 2073.6)
