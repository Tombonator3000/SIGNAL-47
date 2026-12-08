"""Maal for stempelur og kortstativ (meter). Brukes av paint_clock.py (Pillow) og build_time_clock.py (Blender).

Akser: x = hoeyre sett forfra, veggen er y = 0, fronten vender mot -y, z = opp.
Urets pivot: i veggplanet rett bak urskivas sentrum. Stativets pivot: i veggplanet, midt i bredden, nederst.
"""
import math
NAME = 'time_clock'
MAT = 'M_CalicheLift_TimeClock'
TEX = 'T_CalicheLift_TimeClock'
BRAND = 'TALLYMAN'

CASE = dict(w=0.260, z0=-0.230, z1=0.130, d=0.165, r=0.010)          # hoyde 0,360
BACKPLATE = dict(w=0.284, z0=-0.246, z1=0.146, t=0.003)
DIAL_R = 0.087
BEZEL_R = 0.100
BEZEL_H = 0.012
HAND_Y = dict(hour=-0.1685, minute=-0.1710)                           # viserens plan (lokal y i urets ramme)
GLASS_Y = -0.175
THROAT = dict(y=-0.085, w=0.094, gap=0.006, top=0.148)                # kortspalten paa toppen
CARD_IN_Z = 0.030                                                     # kortets underkant naar det staar i bunnen av uret
LEVER = dict(x=0.130, y=-0.085, z=-0.110, arm=0.100, knob_r=0.014, rest_deg=-25.0, pulled_deg=30.0)
SELECT = dict(z=-0.160, x0=-0.0775, step=0.025, n=6)                  # inn/ut-velgeren (knott i stilling 0)
LOCK = (0.092, -0.160)

CARD = dict(w=0.086, h=0.229, t=0.0004, clip=0.006)
RACK = dict(w=0.112, h=0.800, d=0.034, slots=20, pitch=0.026, lip_top0=0.725, lip_h=0.022, expose=0.028, c=0.020,
            header_z=0.760)
TILT = math.atan(0.0016 / RACK['pitch'])                              # 3,52 grader: kortets topp heller ut fra veggen
DRESS = {0: ('R. ORTEGA', '03'), 1: ('B. WHITLOCK', '05'), 2: ('T. SANDOVAL', '08'), 4: ('J. PRUITT', '11'),
         5: ('L. BACA', '12'), 8: ('E. KOWALSKI', '16'), 11: ('M. TRUJILLO', '19')}
PLAYER_SLOT = 3


def slot_pose(i):
    """Kortets pivot (nederst, midt i bredden og tykkelsen) i stativets ramme, og hellingen om x."""
    t = math.tan(TILT)
    zl = RACK['lip_top0'] - i * RACK['pitch']
    drop = CARD['h'] - RACK['expose']
    return (0.0, -RACK['c'] + drop * t, zl - drop), math.degrees(TILT)
