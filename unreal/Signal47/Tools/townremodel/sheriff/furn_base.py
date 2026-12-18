"""Lensmannskontoret: felles møbler og småting, hentet fra 1420 AM-settet (Tools/townremodel/radio/rooms.py, prosjektets egne
prosedyrale modeller) og brukt uendret der ikke annet står. Ren Python (kit.py).

Hvert møbel bygges i lokal ramme: origo midt i møbelrektangelet på gulvet, fronten mot -y, bredden w langs x.
Lysende flater (instrumenter, pilotlamper) legges i armaturdelen g, så spillet kan styre dem.
"""
import math
import random

import plan as P
from kit import Mesh, place, seg, add, mul, unit, YAW

U = .0445   # rackenhet

def phone(a, x, y, z, big=False):
    with a.only(1):
        a.prism('Phone_base', [(y - .10, z), (y + .10, z), (y + .10, z + .07), (y - .10, z + .03)], x - .09, x + .09, 'Bakelite', 'x')
        a.bx('Phone_handset', x - .105, x + .105, y + .02, y + .065, z + .078, z + .105, 'Bakelite')
        for dx in (-.085, .085):
            a.bx('Phone_cup', x + dx - .03, x + dx + .03, y + .012, y + .073, z + .06, z + .08, 'Bakelite')
    with a.only(0):
        a.lathe('Phone_dial', (x, y - .04, z + .045), [(0, .045), (.006, .045), (.008, .02)], 'Ivory', 10, axis=unit((0, -.19, 1)))
        if big:
            for k in range(5):
                a.bx('Phone_line_key', x - .08 + k * .034, x - .055 + k * .034, y - .098, y - .08, z + .03, z + .042, 'Ivory')


def papers(a, x, y, z, rng, n=3, mat='Paper'):
    with a.only(0):
        for k in range(n):
            dx, dy = rng.uniform(-.03, .03), rng.uniform(-.03, .03)
            a.bx('Paper_sheet', x - .105 + dx, x + .105 + dx, y - .148 + dy, y + .148 + dy, z + k * .002, z + k * .002 + .0018, mat, zn=False)


def mug(a, x, y, z):
    with a.only(0):
        a.lathe('Mug', (x, y, z), [(0, .032), (.09, .038)], 'Ivory', 8)


def ashtray(a, x, y, z):
    with a.only(0):
        a.lathe('Ashtray', (x, y, z), [(0, .06), (.02, .075), (.028, .06)], 'Metal', 8)


def typewriter(a, x, y, z):
    with a.only(1):
        a.bx('Typewriter_body', x - .19, x + .19, y - .05, y + .17, z, z + .09, 'TxEnamel')
        a.prism('Typewriter_keys', [(y - .19, z), (y - .05, z), (y - .05, z + .08), (y - .19, z + .025)], x - .17, x + .17, 'Bakelite', 'x')
        a.bx('Typewriter_carriage', x - .23, x + .23, y + .09, y + .17, z + .09, z + .14, 'DarkMetal')
    with a.only(0):
        a.tube('Typewriter_platen', (x - .24, y + .13, z + .15), (x + .24, y + .13, z + .15), .02, 'Bakelite', 8)
        a.quad('Typewriter_paper', [(x - .105, y + .15, z + .14), (x + .105, y + .15, z + .14), (x + .105, y + .19, z + .36), (x - .105, y + .19, z + .36)], 'Paper', two=True)


def reel(a, c, axis, r=.13, pack=.095, n=12):
    axis = unit(axis)
    a.lathe('Reel_flange', c, [(0, r), (.002, r)], 'Aluminium', n, axis=axis)
    a.lathe('Reel_flange', add(c, mul(axis, .016)), [(0, r), (.002, r)], 'Aluminium', n, axis=axis)
    a.lathe('Reel_tape_pack', add(c, mul(axis, .002)), [(0, pack), (.014, pack)], 'TapeBrown', n, axis=axis, caps=False)
    with a.only(0):
        a.lathe('Reel_hub', add(c, mul(axis, .018)), [(0, .028), (.01, .022)], 'DarkMetal', 8, axis=axis)



def wall_clock(a):
    n = seg(a.lod, 16)
    a.lathe('Clock_rim', (0, 0, 0), [(0, .178), (.04, .178), (.04, .158)], 'DarkMetal', n, axis=(0, -1, 0), caps=False)
    a.lathe('Clock_face', (0, -.03, 0), [(0, .16), (.002, .16)], 'ClockFace', n, axis=(0, -1, 0))
    with a.only(1):
        a.bx('Clock_hand_minute', 0, .13, -.037, -.035, -.006, .006, 'Bakelite')
        a.bx('Clock_hand_hour', -.008, .008, -.039, -.037, 0, .085, 'Bakelite')
    with a.only(0):
        for k in range(12):
            ang = k * math.pi / 6
            a.cb('Clock_tick', (.138 * math.cos(ang), -.0335, .138 * math.sin(ang)), (.012, .002, .012), 'Bakelite')



def frame_picture(a, w=.32, h=.42, cell=1, frame=True):
    """Innrammet trykk fra T_Sheriff_Prints (2 x 2): 0 kalender november 1986, 1 diplom, 2 ti-koder, 3 vaktliste."""
    if frame:
        a.bx('Frame', -w / 2, w / 2, -.02, 0, -h / 2, h / 2, 'DarkWood', yp=False)
    b = .025 if frame else 0
    u0, v0 = (cell % 2) * .5 + .01, (1 - cell // 2) * .5 + .01      # endret her: rute 0 er øverst til venstre i arket
    y = -.0215 if frame else -.003
    a.quad('Print', [(-w / 2 + b, y, -h / 2 + b), (w / 2 - b, y, -h / 2 + b), (w / 2 - b, y, h / 2 - b), (-w / 2 + b, y, h / 2 - b)], 'Prints',
           [(u0, v0), (u0 + .48, v0), (u0 + .48, v0 + .48), (u0, v0 + .48)])


def blind(a, w=2.0, h=1.1, drop=.6):
    """Persienne: toppkasse og lameller ned til drop av høyden."""
    a.bx('Blind_head', -w / 2, w / 2, -.05, 0, -.04, 0, 'Blind')
    with a.only(1):
        z = -.06
        while z > -h * drop:
            a.bx('Blind_slat', -w / 2 + .01, w / 2 - .01, -.045, -.008, z, z + .004, 'Blind', xn=False, xp=False)
            z -= .032
        a.bx('Blind_bottom', -w / 2 + .01, w / 2 - .01, -.045, -.008, -h * drop - .02, -h * drop, 'Blind')
        for x in (-w / 2 + .15, w / 2 - .15):
            a.tube('Blind_cord', (x, -.026, 0), (x, -.026, -h * drop), .002, 'Ivory', 3, caps=False)



def extinguisher(a):
    n = seg(a.lod, 8)
    a.cyl('Extinguisher', (0, -.085, -.2), .065, .4, 'LabelRed', n)
    with a.only(1):
        a.lathe('Extinguisher_neck', (0, -.085, .2), [(0, .065), (.03, .025), (.07, .02)], 'LabelRed', n)
        a.bx('Extinguisher_head', -.03, .05, -.11, -.06, .27, .31, 'Metal')
        a.tube('Extinguisher_hose', (.04, -.085, .29), (.09, -.085, -.05), .012, 'Bakelite', 5)
        a.bx('Extinguisher_bracket', -.05, .05, -.02, 0, -.1, .2, 'DarkMetal')
        a.bx('Extinguisher_tag', -.03, .02, -.153, -.15, 0, .08, 'Paper', yp=False)


def wallitem(m, fn, x, y, z, facing, **kw):
    a = Mesh('wallitem', m.lod)
    a.keep = m.keep
    fn(a, **kw)
    m.merge(a, (x, y, z), YAW[facing])


# ---------- møbler ----------
def swivel_chair(a, g, w, d, arms=False, mat='VinylSeat', tall=False):
    n = seg(a.lod, 10)
    with a.only(1):
        for k in range(5):
            ang = 2 * math.pi * k / 5 + .3
            a.tube('Chair_spoke', (0, 0, .075), (.27 * math.cos(ang), .27 * math.sin(ang), .05), .016, 'Metal', 6)
        a.tube('Chair_column', (0, 0, .07), (0, 0, .43), .024, 'Metal', n)
        a.bx('Chair_back_post', -.03, .03, .195, .225, .43, .74, 'Metal')
    a.rounded_box('Chair_seat', (0, -.01, .47), (.46, .46, .08), .06, mat, 2)
    bh = .46 if tall else .34
    a.rounded_box('Chair_back', (0, .225, .68 + bh / 2), (.42, .07, bh), .03, mat, 2)
    if arms:
        with a.only(1):
            for s in (-1, 1):
                a.bx('Chair_arm', s * .25 - .025, s * .25 + .025, -.14, .16, .66, .69, 'DarkWood')
                a.bx('Chair_arm_post', s * .25 - .012, s * .25 + .012, 0, .03, .45, .66, 'Metal')


def wait_chair(a, g, w, d):
    for sx in (-1, 1):
        x = sx * (w / 2 - .03)
        a.bx('Wait_chair_leg', x - .022, x + .022, -d / 2 + .02, -d / 2 + .065, 0, .6, 'DarkWood')
        a.bx('Wait_chair_leg', x - .022, x + .022, d / 2 - .065, d / 2 - .02, 0, .82, 'DarkWood')
        with a.only(1):
            a.bx('Wait_chair_arm', x - .03, x + .03, -d / 2 + .01, d / 2 - .02, .6, .63, 'DarkWood')
    a.rounded_box('Wait_chair_seat', (0, -.02, .41), (w - .09, d - .12, .11), .04, 'Upholstery', 2)
    a.rounded_box('Wait_chair_back', (0, d / 2 - .075, .64), (w - .09, .08, .30), .03, 'Upholstery', 2)


def file_cabinet(a, g, w, d, h=1.35, drawers=4, mat='ShelfMetal'):
    a.bx('File_cabinet', -w / 2, w / 2, -d / 2 + .02, d / 2, 0, h, mat)
    dh = (h - .06) / drawers
    for k in range(drawers):
        z = .04 + k * dh
        a.bx('File_drawer', -w / 2 + .012, w / 2 - .012, -d / 2, -d / 2 + .02, z + .008, z + dh - .008, mat, yp=False)
        with a.only(1):
            a.bx('File_pull', -.06, .06, -d / 2 - .016, -d / 2, z + dh * .55, z + dh * .55 + .02, 'Metal', yp=False)
        with a.only(0):
            a.bx('File_label', -.05, .05, -d / 2 - .003, -d / 2, z + dh * .72, z + dh * .72 + .045, 'Paper', yp=False)


def plant(a, g, w, d):
    n = seg(a.lod, 10)
    a.lathe('Plant_pot', (0, 0, 0), [(0, .12), (.26, .17), (.28, .18)], 'Terracotta', n)
    with a.only(1):
        a.tube('Plant_stem', (0, 0, .26), (.02, .01, 1.05), .012, 'DarkWood', 5)
        rng = random.Random(8)
        for k in range(11):
            z = .4 + k * .07
            ang = k * 2.4
            dx, dy = math.cos(ang), math.sin(ang)
            px, py = -dy, dx
            L, Wd = rng.uniform(.2, .3), rng.uniform(.05, .08)
            base = (dx * .02, dy * .02, z)
            mid = (dx * L * .5, dy * L * .5, z + .09)
            tip = (dx * L, dy * L, z + .05)
            a.quad('Plant_leaf', [base, (mid[0] + px * Wd, mid[1] + py * Wd, mid[2]), tip, (mid[0] - px * Wd, mid[1] - py * Wd, mid[2])], 'Leaf', two=True)



def desk(a, g, w, d, h=.76, mat='DeskWood', ped='right'):
    a.bx('Desk_top', -w / 2, w / 2, -d / 2, d / 2, h - .04, h, mat)
    px = (w / 2 - .42, w / 2 - .02) if ped == 'right' else (-w / 2 + .02, -w / 2 + .42)
    a.bx('Desk_pedestal', px[0], px[1], -d / 2 + .03, d / 2 - .02, .06, h - .04, mat, zp=False)
    with a.only(1):
        for k in range(3):
            z = .1 + k * .2
            a.bx('Desk_drawer', px[0] + .015, px[1] - .015, -d / 2 + .015, -d / 2 + .03, z, z + .18, mat, yp=False)
            a.bx('Desk_drawer_pull', (px[0] + px[1]) / 2 - .05, (px[0] + px[1]) / 2 + .05, -d / 2, -d / 2 + .015, z + .08, z + .1, 'Brass', yp=False)
    ox = -w / 2 + .05 if ped == 'right' else w / 2 - .05
    for y in (-d / 2 + .06, d / 2 - .06):
        a.cb('Desk_leg', (ox, y, (h - .04) / 2), (.05, .05, h - .04), mat)
    a.bx('Desk_modesty', -w / 2 + .05, w / 2 - .05, d / 2 - .04, d / 2 - .02, .25, h - .04, mat, zp=False)



def teletype(a, g, w, d):
    """Fjernskriver for nyhetstjenesten med papirremse ned i en trådkurv."""
    bx0, bx1 = -w / 2, w / 2 - .26
    for sx in (bx0 + .04, bx1 - .04):
        for sy in (-d / 2 + .05, d / 2 - .05):
            a.cb('Teletype_leg', (sx, sy, .3), (.035, .035, .6), 'DarkMetal')
    a.bx('Teletype_body', bx0, bx1, -d / 2 + .02, d / 2, .6, .9, 'TxEnamel')
    a.prism('Teletype_keys', [(-d / 2 - .1, .66), (-d / 2 + .02, .66), (-d / 2 + .02, .76), (-d / 2 - .1, .7)], bx0 + .04, bx1 - .04, 'Bakelite', 'x')
    a.bx('Teletype_cover', bx0 + .03, bx1 - .03, -.1, d / 2 - .02, .9, .98, 'TxEnamel', zn=False)
    with a.only(1):
        xm = (bx0 + bx1) / 2
        a.tube('Teletype_platen', (bx0 + .05, -.12, .92), (bx1 - .05, -.12, .92), .022, 'Bakelite', 8)
        pts = [(-.12, .94), (-.2, 1.1), (-.34, 1.0), (-.36, .5), (-.3, .2)]
        for (ya, za), (yb, zb) in zip(pts, pts[1:]):
            a.quad('Teletype_paper', [(xm - .1, ya, za), (xm + .1, ya, za), (xm + .1, yb, zb), (xm - .1, yb, zb)], 'Paper', two=True)
        # trådkurv med avrevne meldinger
        for x0, x1, y0, y1 in ((bx1 + .04, w / 2, -.1, -.09), (bx1 + .04, w / 2, .17, .18), (bx1 + .04, bx1 + .05, -.1, .18), (w / 2 - .01, w / 2, -.1, .18)):
            a.bx('Wire_basket', x0, x1, y0, y1, 0, .32, 'DarkMetal', zn=False)
        a.bx('Basket_paper', bx1 + .06, w / 2 - .02, -.08, .16, 0, .2, 'Paper', zn=False)
        a.quad('Basket_sheet', [(bx1 + .05, -.14, .26), (w / 2 - .02, -.1, .3), (w / 2 - .0, .1, .22), (bx1 + .07, .12, .21)], 'Paper', two=True)



def rack(a, g, w, d, h=2.05, panels=(), closed=False, seed=1):
    rng = random.Random(seed)
    a.bx('Rack_cabinet', -w / 2, w / 2, -d / 2 + .02, d / 2, 0, h, 'RackGrey', zn=False)
    yf = -d / 2 + .02
    n = seg(a.lod, 8)
    if closed:
        a.bx('Rack_door', -w / 2 + .02, w / 2 - .02, -d / 2, yf, .06, h - .04, 'RackGrey', yp=False)
        with a.only(1):
            a.bx('Rack_door_handle', w / 2 - .07, w / 2 - .05, -d / 2 - .03, -d / 2, .95, 1.15, 'Metal', yp=False)
            for z0 in (.2, 1.25):
                for k in range(7):
                    z = z0 + k * .05
                    a.bx('Rack_door_louvre', -w / 2 + .08, w / 2 - .12, -d / 2 - .006, -d / 2, z, z + .018, 'DarkMetal', yp=False)
            a.bx('Rack_meter_bezel', -.1, .1, -d / 2 - .01, -d / 2, h - .32, h - .16, 'PanelBlack', yp=False)
        g.quad('Rack_meter', [(-.08, -d / 2 - .011, h - .3), (.08, -d / 2 - .011, h - .3), (.08, -d / 2 - .011, h - .18), (-.08, -d / 2 - .011, h - .18)], 'MeterGlow', [(0, 0), (1, 0), (1, 1), (0, 1)])
        if seed % 2:
            with a.only(0):
                g.cb('Rack_pilot', (-.2, -d / 2 - .006, h - .24), (.025, .012, .025), 'PilotGlow')
        return
    z = h - .06
    pw = .483 / 2
    for units, style in panels:
        ph = units * U
        z0, z1 = z - ph + .002, z - .002
        mat = 'PanelBlack' if style in ('patch', 'vent', 'speaker') else 'PanelGrey'
        a.bx('Rack_panel', -pw, pw, yf - .006, yf, z0, z1, mat, yp=False)
        y = yf - .006
        zc = (z0 + z1) / 2
        if style == 'meters':
            for i in range(3):
                x = -.15 + i * .15
                g.quad('Rack_VU', [(x - .055, y - .001, zc - .04), (x + .055, y - .001, zc - .04), (x + .055, y - .001, zc + .04), (x - .055, y - .001, zc + .04)], 'MeterGlow', [(0, 0), (1, 0), (1, 1), (0, 1)])
        elif style == 'knobs':
            with a.only(1):
                for i in range(6):
                    a.lathe('Rack_knob', (-.19 + i * .076, y, zc), [(0, .017), (.016, .015), (.02, .009)], 'Bakelite', n, axis=(0, -1, 0))
        elif style == 'patch':
            with a.only(0):
                rows = max(1, units // 2)
                for r in range(rows * 2):
                    zz = z0 + (r + .5) * (z1 - z0) / (rows * 2)
                    for i in range(24):
                        x = -.215 + i * .0187
                        a.quad('Patch_jack', [(x - .005, y - .0015, zz - .005), (x + .005, y - .0015, zz - .005), (x + .005, y - .0015, zz + .005), (x - .005, y - .0015, zz + .005)], 'Metal')
                for k in range(3):
                    xa, xb = rng.uniform(-.2, .2), rng.uniform(-.2, .2)
                    mid = ((xa + xb) / 2, y - .09, z0 - .12)
                    a.tube('Patch_cord', (xa, y, zc), mid, .005, 'LabelRed', 5, caps=False)
                    a.tube('Patch_cord', mid, (xb, y, zc - .03), .005, 'LabelRed', 5, caps=False)
        elif style == 'vent':
            with a.only(0):
                for k in range(max(1, units * 2 - 1)):
                    zz = z0 + .012 + k * .02
                    a.bx('Rack_vent_slot', -.2, .2, y - .002, y, zz, zz + .008, 'DarkMetal', yp=False)
        elif style == 'speaker':
            a.bx('Rack_speaker_cloth', -.17, .17, y - .004, y, z0 + .02, z1 - .02, 'GrilleCloth', yp=False)
        elif style == 'ebs':   # EBS-mottaker: høyttaler, to brytere, varsellampe
            a.bx('EBS_grille', -.2, -.02, y - .004, y, z0 + .02, z1 - .02, 'GrilleCloth', yp=False)
            with a.only(1):
                for i in range(2):
                    a.lathe('EBS_knob', (.06 + i * .07, y, zc - .02), [(0, .016), (.016, .014), (.02, .009)], 'Bakelite', n, axis=(0, -1, 0))
                a.bx('EBS_plate', .03, .21, y - .002, y, z1 - .05, z1 - .02, 'Ivory', yp=False)
            g.cb('EBS_alert_lamp', (.19, y - .008, zc - .02), (.03, .016, .03), 'PilotGlow')
        elif style == 'tuner':
            g.quad('Tuner_dial', [(-.18, y - .001, zc - .03), (.06, y - .001, zc - .03), (.06, y - .001, zc + .03), (-.18, y - .001, zc + .03)], 'MeterGlow', [(0, 0), (1, 0), (1, 1), (0, 1)])
            with a.only(1):
                a.lathe('Tuner_knob', (.15, y, zc), [(0, .028), (.016, .026), (.022, .014)], 'Bakelite', n, axis=(0, -1, 0))
        z -= ph
    a.bx('Rack_kick', -w / 2, w / 2, -d / 2 + .01, yf, 0, .08, 'DarkMetal', yp=False)



def shelf_unit(a, g, w, d, h=2.0, shelves=6, content='TapeSpines', double=False, seed=1, mat='ShelfMetal', bay=.95, fill=.9):
    rng = random.Random(seed)
    bays = max(1, round(w / bay))
    bw = w / bays
    for i in range(bays + 1):
        x = -w / 2 + i * bw
        x0, x1 = max(-w / 2, x - .012), min(w / 2, x + .012)
        a.bx('Shelf_upright', x0, x1, -d / 2, d / 2, 0, h, mat, zn=False)
    a.bx('Shelf_top', -w / 2, w / 2, -d / 2, d / 2, h - .02, h, mat)
    if not double:
        a.bx('Shelf_back', -w / 2, w / 2, d / 2 - .012, d / 2, .06, h - .02, mat, zn=False, zp=False, xn=False, xp=False, yp=False)
    else:
        a.bx('Shelf_divider', -w / 2, w / 2, -.008, .008, .06, h - .02, mat, zn=False, zp=False, xn=False, xp=False)
    step = (h - .1) / shelves
    for k in range(shelves):
        z = .06 + k * step
        a.bx('Shelf_board', -w / 2 + .012, w / 2 - .012, -d / 2 + .005, d / 2 - .005, z, z + .02, mat, xn=False, xp=False)
        clear = step - .04
        faces = ((-1, -d / 2 + .02, (-.012 if double else d / 2 - .02)),) + (((1, .012, d / 2 - .02),) if double else ())
        for side, ya, yb in faces:
            depth = min(abs(yb - ya), .30)
            y0, y1 = (ya, ya + depth) if side < 0 else (yb - depth, yb)
            front = dict(yn=content) if side < 0 else dict(yp=content)
            for i in range(bays):
                bx0, bx1 = -w / 2 + i * bw + .02, -w / 2 + (i + 1) * bw - .02
                if a.lod >= 1:
                    if rng.random() < fill:
                        a.bx('Shelf_contents', bx0, bx0 + (bx1 - bx0) * rng.uniform(.6, 1), y0, y1, z + .02, z + .02 + clear * .85, 'Cardboard', zn=False, **front)
                    continue
                x = bx0
                tape = content in ('TapeSpines', 'CartSpines')
                while x < bx1 - .08:
                    L = min(rng.uniform(.14, .5), bx1 - x)
                    if tape and rng.random() < .16:      # liggende stabel av esker, av og til med en løs spole oppå
                        nlay = rng.randint(2, 5)
                        sz = rng.choice([.18, .27]) if clear >= .2 else .18
                        sz = min(sz, depth)
                        a.bx('Tape_stack', x, x + sz, y0 if side < 0 else y1 - sz, y0 + sz if side < 0 else y1, z + .02, z + .02 + nlay * (.015 if sz < .2 else .02), 'Cardboard', zn=False, **front)
                        if rng.random() < .5:
                            reel(a, (x + sz / 2, (y0 + y1) / 2, z + .022 + nlay * .02), (0, 0, 1), sz * .45, sz * .3, 10)
                        x += sz + rng.uniform(.03, .1)
                        continue
                    if rng.random() < fill:
                        ch = (min(clear - .01, rng.choice([.18, .18, .27])) if tape else clear * rng.uniform(.62, .95))
                        if content == 'CartSpines':
                            ch = min(clear - .01, .135)
                        dd = (min(depth, ch) if tape else depth * rng.uniform(.82, 1.0))
                        yy = (y0, y0 + dd) if side < 0 else (y1 - dd, y1)
                        if content == 'Cardboard':
                            a.bx('Shelf_carton', x, x + L, yy[0], yy[1], z + .02, z + .02 + ch * rng.uniform(.5, 1), 'Cardboard', zn=False)
                        else:
                            a.bx('Shelf_contents', x, x + L, yy[0], yy[1], z + .02, z + .02 + ch, 'Cardboard', zn=False, **front)
                    x += L + rng.uniform(.0, .06)



def kitchenette(a, g, w, d, h=.9):
    a.bx('Kitchen_base', -w / 2, w / 2, -d / 2 + .04, d / 2, .1, h - .04, 'CreamEnamel', zp=False)
    a.bx('Kitchen_kick', -w / 2, w / 2, -d / 2 + .09, d / 2, 0, .1, 'DarkMetal', zn=False, zp=False)
    a.bx('Kitchen_top', -w / 2, w / 2, -d / 2, d / 2, h - .04, h, 'Laminate')
    a.bx('Kitchen_splash', -w / 2, w / 2, d / 2 - .012, d / 2, h, 1.45, 'WallTile', yp=False, zn=False)
    a.bx('Kitchen_upper', -w / 2, w / 2, d / 2 - .32, d / 2, 1.45, 2.1, 'CreamEnamel', yp=False)
    with a.only(1):
        for k in range(3):
            x0, x1 = -w / 2 + k * w / 3 + .012, -w / 2 + (k + 1) * w / 3 - .012
            a.bx('Kitchen_door', x0, x1, -d / 2 + .025, -d / 2 + .04, .13, h - .07, 'CreamEnamel', yp=False)
            a.bx('Kitchen_door', x0, x1, d / 2 - .335, d / 2 - .32, 1.47, 2.08, 'CreamEnamel', yp=False)
            for z, y in ((h - .16, -d / 2 + .025), (1.52, d / 2 - .335)):
                a.bx('Kitchen_pull', (x0 + x1) / 2 - .04, (x0 + x1) / 2 + .04, y - .015, y, z, z + .015, 'Metal', yp=False)
        # vask med kran
        a.bx('Sink_rim', -.5, -.08, -.2, .16, h, h + .006, 'Metal', zn=False)
        a.bx('Sink_basin', -.47, -.11, -.17, .13, h + .0065, h + .007, 'DarkMetal', zn=False, xn=False, xp=False, yn=False, yp=False)
        a.tube('Faucet', (-.29, .2, h), (-.29, .2, h + .2), .012, 'Metal', 6)
        a.tube('Faucet', (-.29, .2, h + .2), (-.29, .05, h + .17), .01, 'Metal', 6)
        # kaffetrakter og kokeplate
        a.bx('Coffee_maker', .2, .42, .0, .22, h, h + .32, 'PanelBlack', zn=False)
        a.bx('Coffee_warmer', .2, .42, -.16, .0, h, h + .03, 'PanelBlack', zn=False)
        a.lathe('Coffee_pot', (.31, -.08, h + .03), [(0, .06), (.06, .075), (.12, .06), (.14, .045)], 'Glass', seg(a.lod, 10))
        a.lathe('Hot_plate', (.02, -.02, h), [(0, .1), (.03, .1), (.035, .08)], 'DarkMetal', seg(a.lod, 10))
    mug(a, .5, -.15, h)
    mug(a, .52, .02, h)
    mug(a, -.02, .18, h)


def fridge(a, g, w, d, h=1.5):
    a.rounded_box('Fridge_body', (0, .03, h / 2 + .02), (w - .02, d - .08, h - .04), .04, 'CreamEnamel', 3)
    a.rounded_box('Fridge_freezer_door', (0, -d / 2 + .05, h - .22), (w - .03, .06, .38), .025, 'CreamEnamel', 2)
    a.rounded_box('Fridge_door', (0, -d / 2 + .05, (h - .44) / 2 + .04), (w - .03, .06, h - .5), .025, 'CreamEnamel', 2)
    with a.only(1):
        a.tube('Fridge_handle', (w / 2 - .07, -d / 2 - .02, h - .32), (w / 2 - .07, -d / 2 - .02, h - .12), .011, 'Metal', 6)
        a.tube('Fridge_handle', (w / 2 - .07, -d / 2 - .02, .7), (w / 2 - .07, -d / 2 - .02, 1.0), .011, 'Metal', 6)
        a.bx('Fridge_radio', -.15, .15, -.05, .12, h, h + .16, 'WoodPanel', zn=False, yn='GrilleCloth')


def lockers(a, g, w, d, h=1.8):
    k = max(1, round(w / .3))
    a.bx('Locker_body', -w / 2, w / 2, -d / 2 + .015, d / 2, .08, h, 'LockerGreen')
    with a.only(1):
        for sx in (-1, 1):
            a.bx('Locker_foot', sx * (w / 2 - .04) - .02, sx * (w / 2 - .04) + .02, -d / 2 + .03, d / 2 - .02, 0, .08, 'DarkMetal', zn=False, zp=False)
    for i in range(k):
        x0, x1 = -w / 2 + i * w / k + .008, -w / 2 + (i + 1) * w / k - .008
        a.bx('Locker_door', x0, x1, -d / 2, -d / 2 + .015, .1, h - .02, 'LockerGreen', yp=False)
        with a.only(1):
            a.bx('Locker_handle', x1 - .05, x1 - .03, -d / 2 - .02, -d / 2, .95, 1.07, 'Metal', yp=False)
        with a.only(0):
            for z0 in (1.5, .25):
                for j in range(4):
                    a.bx('Locker_vent', x0 + .05, x1 - .07, -d / 2 - .003, -d / 2, z0 + j * .035, z0 + j * .035 + .012, 'DarkMetal', yp=False)
            a.bx('Locker_number', (x0 + x1) / 2 - .03, (x0 + x1) / 2 + .03, -d / 2 - .002, -d / 2, 1.68, 1.72, 'Brass', yp=False)


def staff_table(a, g, w, d, h=.74):
    a.bx('Table_top', -w / 2, w / 2, -d / 2, d / 2, h - .035, h, 'Laminate')
    with a.only(1):
        a.bx('Table_edge', -w / 2 - .004, w / 2 + .004, -d / 2 - .004, d / 2 + .004, h - .03, h - .005, 'Metal', zn=False, zp=False)
    n = seg(a.lod, 8)
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.tube('Table_leg', (sx * (w / 2 - .07), sy * (d / 2 - .07), 0), (sx * (w / 2 - .07), sy * (d / 2 - .07), h - .035), .018, 'Metal', n)
    rng = random.Random(21)
    papers(a, -.2, 0, h, rng, 3)
    mug(a, .25, .1, h)
    mug(a, .1, -.2, h)
    ashtray(a, 0, .2, h)


def tube_chair(a, g, w, d):
    n = seg(a.lod, 6)
    a.rounded_box('Staff_chair_seat', (0, -.01, .45), (.4, .4, .06), .05, 'Upholstery', 2)
    a.rounded_box('Staff_chair_back', (0, .19, .78), (.38, .05, .22), .02, 'Upholstery', 2)
    with a.only(1):
        for sx in (-.16, .16):
            a.tube('Staff_chair_leg', (sx, -.16, 0), (sx, -.16, .43), .011, 'Metal', n)
            a.tube('Staff_chair_leg', (sx, .17, 0), (sx, .19, .88), .011, 'Metal', n)


def toilet(a, g, w, d):
    n = seg(a.lod, 12)
    a.bx('Toilet_tank', -.19, .19, d / 2 - .19, d / 2, .4, .8, 'Porcelain')
    a.lathe('Toilet_bowl', (0, -.03, 0), [(0, .11), (.12, .12), (.3, .18), (.39, .2), (.41, .19)], 'Porcelain', n)
    a.lathe('Toilet_lid', (0, -.03, .41), [(0, .2), (.02, .2)], 'Ivory', n)
    with a.only(1):
        a.bx('Toilet_neck', -.12, .12, .1, d / 2 - .19, .2, .41, 'Porcelain', zn=False)
        a.cb('Toilet_flush', (-.14, d / 2 - .2, .72), (.06, .02, .02), 'Metal')


def wc_sink(a, g, w, d):
    a.rounded_box('WC_basin', (0, .0, .8), (w, d, .14), .07, 'Porcelain', 2)
    with a.only(1):
        a.bx('WC_basin_bowl', -w / 2 + .07, w / 2 - .07, -d / 2 + .06, d / 2 - .1, .8705, .871, 'CreamEnamel', zn=False, xn=False, xp=False, yn=False, yp=False)
        a.tube('WC_trap', (0, .05, .73), (0, d / 2, .55), .02, 'Metal', 6)
        for s in (-1, 1):
            a.lathe('WC_tap', (s * .09, d / 2 - .06, .87), [(0, .015), (.04, .012), (.045, .025), (.055, .025)], 'Metal', 6)
        a.tube('WC_spout', (0, d / 2 - .06, .87), (0, d / 2 - .14, .93), .01, 'Metal', 6)
        a.bx('WC_mirror', -.2, .2, d / 2 - .015, d / 2, 1.25, 1.75, 'DarkWood', yp=False, yn='Mirror')
        a.bx('WC_towel', -w / 2 - .32, -w / 2 - .06, d / 2 - .1, d / 2, 1.1, 1.4, 'FixtureWhite', yp=False)



def card_cabinet(a, g, w, d, h=1.3):
    a.bx('Card_cabinet', -w / 2, w / 2, -d / 2 + .012, d / 2, .25, h, 'DeskWood')
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.cb('Card_cabinet_leg', (sx * (w / 2 - .04), sy * (d / 2 - .05), .125), (.045, .045, .25), 'DarkWood')
    cols, rows = max(2, round(w / .16)), 7
    with a.only(1):
        for r in range(rows):
            for c in range(cols):
                x0 = -w / 2 + .02 + c * (w - .04) / cols
                z0 = .28 + r * (h - .32) / rows
                a.bx('Card_drawer', x0 + .006, x0 + (w - .04) / cols - .006, -d / 2, -d / 2 + .012, z0 + .006, z0 + (h - .32) / rows - .006, 'DeskWood', yp=False)
                with a.only(0):
                    xm = x0 + (w - .04) / cols / 2
                    a.bx('Card_pull', xm - .025, xm + .025, -d / 2 - .008, -d / 2, z0 + .03, z0 + .06, 'Brass', yp=False)


