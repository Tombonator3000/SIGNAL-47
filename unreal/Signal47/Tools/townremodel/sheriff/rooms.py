"""Lensmannskontoret: innredning og utstyr per rom. Ren Python (kit.py). Plassering og mål kommer fra plan.FURNITURE.

Hvert møbel bygges i lokal ramme: origo midt i møbelrektangelet på gulvet, fronten mot -y, bredden w langs x.
Lysende flater (instrumenter, pilotlamper) legges i armaturdelen g, så spillet kan styre dem.
"""
import math
import random

import plan as P
import shell as S
from kit import Mesh, place, seg, add, mul, unit, YAW
from furn_base import (phone, papers, mug, ashtray, typewriter, reel, wall_clock, frame_picture, blind, extinguisher, wallitem, swivel_chair,
                       wait_chair, file_cabinet, plant, desk, teletype, rack, shelf_unit, kitchenette, fridge, lockers, staff_table, tube_chair,
                       toilet, wc_sink, card_cabinet)

ROOMS = ['reception', 'corridor', 'dispatch', 'office', 'records']      # WC ligger i kontorets del
TEXTS = {'reception': [dict(body='WANTED  -  PUBLIC NOTICES', height=.05, depth=.004, slot='SignPaint', pos=(-1.6, 7.044, 2.155), normal=(0, -1), max_lod=0)]}
UV1 = [(0, 0), (1, 0), (1, 1), (0, 1)]


def cellq(a, tag, ps, mat, cell):
    """Flate med én rute av et 2 x 2-ark."""
    u0, v0 = (cell % 2) * .5 + .01, (1 - cell // 2) * .5 + .01
    a.quad(tag, ps, mat, [(u0, v0), (u0 + .48, v0), (u0 + .48, v0 + .48), (u0, v0 + .48)])


def bin_(a, x, y):
    a.lathe('Waste_bin', (x, y, 0), [(0, .11), (.3, .14)], 'ShelfMetal', seg(a.lod, 10), caps=False)
    with a.only(0):
        a.lathe('Waste_bin_paper', (x, y, .2), [(0, .10), (.04, .09)], 'Paper', 6)


def switch(a, x, y, facing):
    b = Mesh('sw', a.lod)
    b.keep = a.keep
    with b.only(0):
        b.bx('Switch_plate', -.038, .038, -.008, 0, -.058, .058, 'Ivory', yp=False)
        b.bx('Switch_toggle', -.006, .006, -.02, -.008, -.004, .02, 'Bakelite', yp=False)
    a.merge(b, (x, y, 1.25), YAW[facing])


def typewriter(a, x, y, z):
    """Kontorskrivemaskin: fire tasterader, mellomromstast, vogn med valse, knotter og linjeskiftarm, ark i valsen."""
    with a.only(1):
        a.bx('Typewriter_base', x - .2, x + .2, y - .18, y + .17, z, z + .05, 'TxEnamel')
        a.prism('Typewriter_key_bed', [(y - .18, z + .05), (y - .04, z + .05), (y - .04, z + .10)], x - .18, x + .18, 'Bakelite', 'x')
        a.prism('Typewriter_hood', [(y - .04, z + .05), (y + .17, z + .05), (y + .17, z + .11), (y + .02, z + .13), (y - .04, z + .10)], x - .2, x + .2, 'TxEnamel', 'x')
        a.bx('Typewriter_carriage', x - .24, x + .24, y + .08, y + .17, z + .11, z + .15, 'DarkMetal')
        a.tube('Typewriter_platen', (x - .25, y + .125, z + .165), (x + .25, y + .125, z + .165), .021, 'Bakelite', 8)
    with a.only(0):
        for s in (-1, 1):
            a.lathe('Typewriter_knob', (x + s * .25, y + .125, z + .165), [(0, .028), (.02, .028)], 'Bakelite', 8, axis=(s, 0, 0))
        a.tube('Typewriter_lever', (x - .24, y + .09, z + .15), (x - .30, y, z + .19), .004, 'Metal', 4)
        for r in range(4):
            yy = y - .165 + r * .032
            zz = z + .05 + (yy - (y - .18)) * .357
            for k in range(11 - (r % 2)):
                xx = x - .15 + (k + (.5 if r % 2 else 0)) * .03
                a.cyl('Typewriter_key', (xx, yy, zz), .0095, .008, 'Ivory', 6)
        a.bx('Typewriter_space_bar', x - .09, x + .09, y - .198, y - .182, z + .04, z + .052, 'Ivory')
        a.quad('Typewriter_paper', [(x - .105, y + .14, z + .16), (x + .105, y + .14, z + .16), (x + .105, y + .19, z + .40), (x - .105, y + .19, z + .40)], 'Paper', two=True)


def hat(a, c, mat='KhakiCloth'):
    n = seg(a.lod, 12)
    a.lathe('Hat', c, [(0, .19), (.012, .19), (.016, .095), (.11, .085), (.135, .04)], mat, n)
    with a.only(0):
        a.lathe('Hat_band', add(c, (0, 0, .016)), [(0, .097), (.022, .095)], 'DarkWood', n, caps=False)


# ---------- resepsjon ----------
def counter(a, g, w, d, h=1.08):
    f = -d / 2
    a.bx('Counter_front', -w / 2, w / 2, f, f + .04, .09, h - .04, 'WoodPanel')
    a.bx('Counter_plinth', -w / 2 + .02, w / 2 - .02, f + .03, f + .08, 0, .09, 'DarkWood', zn=False)
    a.bx('Counter_top', -w / 2 - .02, w / 2 + .02, f - .07, f + .30, h - .04, h, 'DeskWood')
    a.bx('Counter_work_top', -w / 2, w / 2, f + .04, d / 2, .72, .76, 'Laminate')
    a.bx('Counter_riser', -w / 2, w / 2, f + .26, f + .30, .76, h - .04, 'WoodPanel', zn=False, zp=False)
    for x in (-w / 2, w / 2 - .04):
        a.bx('Counter_end', x, x + .04, f + .04, d / 2, 0, .72, 'WoodPanel', zn=False)
    a.bx('Counter_pedestal', w / 2 - .80, w / 2 - .04, f + .04, d / 2 - .02, .08, .72, 'WoodPanel', zp=False)
    with a.only(1):
        k = max(2, round(w / .55))
        for i in range(k + 1):
            x = -w / 2 + .03 + i * (w - .06) / k
            a.bx('Counter_batten', x - .022, x + .022, f - .012, f, .19, h - .06, 'DarkWood', yp=False)
        a.bx('Counter_kick_strip', -w / 2, w / 2, f - .004, f, .09, .19, 'Brass', yp=False)
        for k in range(3):
            z = .12 + k * .2
            a.bx('Counter_drawer', w / 2 - .78, w / 2 - .06, d / 2 - .02, d / 2 - .005, z, z + .18, 'WoodPanel', yn=False)
            a.bx('Counter_drawer_pull', w / 2 - .47, w / 2 - .37, d / 2 - .005, d / 2 + .012, z + .08, z + .1, 'Brass', yn=False)
        a.lathe('Counter_bell', (-w / 2 + .35, f + .08, h), [(0, .045), (.02, .04), (.035, .012)], 'Brass', 8)
        a.bx('Counter_ledger', -.25, .07, f - .03, f + .2, h, h + .022, 'DarkWood')
        a.bx('Counter_ledger_page', -.24, .06, f - .02, f + .19, h + .022, h + .026, 'Paper', zn=False)
        a.prism('Counter_plaque', [(f + .02, h), (f + .10, h), (f + .06, h + .07)], .45, .85, 'Brass', 'x')
        a.bx('Counter_tray', -1.2, -.88, f + .34, d / 2 - .02, .76, .80, 'Metal', zn=False)
        a.bx('Counter_tray_paper', -1.19, -.89, f + .35, d / 2 - .03, .80, .815, 'Paper', zn=False)
    with a.only(0):
        a.tube('Counter_pen', (.12, f + .05, h + .006), (.24, f + .12, h + .006), .004, 'Bakelite', 4)
        a.tube('Counter_pen_chain', (.24, f + .12, h + .004), (.36, f + .02, h + .004), .0015, 'Metal', 3, caps=False)
    phone(a, w / 2 - 1.15, f + .42, .76, big=True)
    rng = random.Random(4)
    papers(a, -.5, f + .43, .76, rng, 3)
    papers(a, .5, f + .44, .76, rng, 2, 'Manila')
    mug(a, .1, f + .47, .76)
    ashtray(a, -w / 2 + .9, f + .1, h)


def counter_stub(a, g, w, d, h=1.08):
    f = -d / 2
    a.bx('Counter_stub', -w / 2, w / 2, f, d / 2, .09, h - .04, 'WoodPanel')
    a.bx('Counter_stub_plinth', -w / 2 + .02, w / 2 - .02, f + .03, d / 2 - .03, 0, .09, 'DarkWood', zn=False)
    a.bx('Counter_stub_top', -w / 2 - .02, w / 2 + .02, f - .07, d / 2 + .03, h - .04, h, 'DeskWood')
    with a.only(1):
        a.bx('Counter_kick_strip', -w / 2, w / 2, f - .004, f, .09, .19, 'Brass', yp=False)


def gate(a, g, w, d, h=.92):
    """Svingport i to like halvblad, stående åpne mot publikumssiden (ganglinja er fri, 1,34 m mellom bladene)."""
    for s in (-1, 1):
        x = s * (w / 2 - .018)
        a.bx('Gate_leaf', x - .016, x + .016, -.70, -.04, .16, h - .04, 'WoodPanel')
        a.bx('Gate_leaf_rail', x - .022, x + .022, -.71, -.03, h - .04, h, 'DarkWood')
        with a.only(1):
            a.bx('Gate_kick', x - .019, x + .019, -.69, -.05, .16, .30, 'Brass', zn=False, zp=False, yn=False, yp=False)
            for z in (.3, .74):
                a.cyl('Gate_hinge', (s * (w / 2 - .004), -.02, z), .011, .09, 'Brass', 6)


def lobby_bench(a, g, w, d, h=.86):
    for k in range(4):
        y = -d / 2 + .03 + k * .105
        a.bx('Bench_slat', -w / 2 + .03, w / 2 - .03, y, y + .085, .42, .45, 'DeskWood')
    for k in range(3):
        z = .55 + k * .105
        a.bx('Bench_back_slat', -w / 2 + .03, w / 2 - .03, d / 2 - .05, d / 2 - .02, z, z + .085, 'DeskWood')
    for sx in (-1, 0, 1):
        x = sx * (w / 2 - .05)
        a.bx('Bench_leg', x - .025, x + .025, -d / 2 + .03, -d / 2 + .08, 0, .42, 'DarkWood', zn=False)
        a.bx('Bench_leg', x - .025, x + .025, d / 2 - .06, d / 2 - .01, 0, h, 'DarkWood', zn=False)
        a.bx('Bench_rail', x - .025, x + .025, -d / 2 + .08, d / 2 - .06, .37, .42, 'DarkWood')
        if sx:
            with a.only(1):
                a.bx('Bench_arm', x - .035, x + .035, -d / 2 + .01, d / 2 - .06, .62, .65, 'DarkWood')
                a.bx('Bench_arm_post', x - .02, x + .02, -d / 2 + .03, -d / 2 + .08, .45, .62, 'DarkWood')
    with a.only(1):   # en glemt avis og en hatt
        a.bx('Bench_newspaper', -.5, -.18, -.14, .1, .45, .458, 'Paper', zn=False)
    hat(a, (.55, -.02, .45), 'CoatCloth')


def ash_stand(a, g, w, d):
    n = seg(a.lod, 10)
    a.lathe('Ash_stand', (0, 0, 0), [(0, .12), (.02, .12), (.03, .02), (.5, .02), (.52, .1), (.62, .11)], 'DarkMetal', n)
    with a.only(1):
        a.lathe('Ash_stand_sand', (0, 0, .6), [(0, .1), (.005, .1)], 'Paper', n)


def flag_stand(a, g, w, d, h=2.25):
    n = seg(a.lod, 10)
    a.lathe('Flag_base', (0, 0, 0), [(0, .17), (.03, .17), (.06, .05), (.1, .03)], 'Brass', n)
    a.tube('Flag_staff', (0, 0, .1), (0, 0, h - .08), .015, 'DarkWood', seg(a.lod, 8))
    a.lathe('Flag_finial', (0, 0, h - .08), [(0, .015), (.02, .035), (.05, .035), (.08, .0)], 'Brass', n, caps=False)
    for k in range(5):   # duken henger i folder langs stanga
        ang = k * 1.2566
        r0, r1 = .03, .10 + .02 * (k % 2)
        p0, p1 = (r0 * math.cos(ang), r0 * math.sin(ang)), (r1 * math.cos(ang + .5), r1 * math.sin(ang + .5))
        a.quad('Flag_fold', [(p0[0], p0[1], .95), (p1[0], p1[1], .9 + .05 * k), (p1[0], p1[1], h - .16), (p0[0], p0[1], h - .12)], 'FlagCloth',
               [(k / 5, 0), (k / 5 + .2, 0), (k / 5 + .2, 1), (k / 5, 1)], two=True)


def notice_board(a, g, w, d, z0=1.02, h=2.12):
    y0, y1 = -d / 2, d / 2
    a.bx('Board_cork', -w / 2 + .04, w / 2 - .04, y0 + .02, y1, z0 + .04, h - .14, 'Cork', yp=False)
    for x0, x1, za, zb in ((-w / 2, w / 2, z0, z0 + .04), (-w / 2, w / 2, h - .14, h - .11), (-w / 2, -w / 2 + .04, z0 + .04, h - .14), (w / 2 - .04, w / 2, z0 + .04, h - .14)):
        a.bx('Board_frame', x0, x1, y0, y1, za, zb, 'DarkWood', yp=False)
    a.bx('Board_header', -w / 2, w / 2, y0 + .006, y1, h - .11, h, 'ClockFace', yp=False)
    y = y0 + .0185
    for k, (x, z, cell) in enumerate(((-w / 2 + .10, z0 + .46, 0), (-w / 2 + .52, z0 + .50, 2), (-w / 2 + .94, z0 + .44, 1), (w / 2 - .50, z0 + .08, 3))):
        yy = y - k * .0006
        cellq(a, 'Wanted_poster', [(x, yy, z), (x + .36, yy, z), (x + .36, yy, z + .44), (x, yy, z + .44)], 'Wanted', cell)
        with a.only(0):
            for dx in (.04, .32):
                a.cb('Board_pin', (x + dx, yy - .004, z + .42), (.01, .008, .01), 'LabelRed')
    rng = random.Random(1986)
    with a.only(1):
        for k in range(9):
            cw, ch = rng.uniform(.10, .2), rng.uniform(.08, .16)
            x, z = rng.uniform(-w / 2 + .08, w / 2 - .62 - cw), rng.uniform(z0 + .08, z0 + .40 - ch)
            yy = y - .004 - k * .0005
            a.quad('Board_card', [(x, yy, z), (x + cw, yy, z), (x + cw, yy, z + ch), (x, yy, z + ch)], rng.choice(['Paper', 'Paper', 'Ivory', 'Manila']))
            with a.only(0):
                a.cb('Board_pin', (x + cw / 2, yy - .004, z + ch - .012), (.01, .008, .01), 'Brass')


def leaflet_rack(a, g, w, d, z0=.95, h=1.75):
    y1 = d / 2
    a.bx('Leaflet_back', -w / 2, w / 2, y1 - .012, y1, z0, h, 'DarkWood', yp=False)
    with a.only(1):
        for r in range(3):
            z = z0 + .04 + r * .26
            a.bx('Leaflet_pocket', -w / 2 + .02, w / 2 - .02, y1 - .07, y1 - .058, z, z + .12, 'DarkWood')
            for c in range(4):
                x = -w / 2 + .05 + c * (w - .1) / 4
                a.bx('Leaflet', x, x + .14, y1 - .055, y1 - .02 - c * .004, z + .01, z + .21, ('Paper', 'Ivory', 'Manila', 'Paper')[(c + r) % 4])


def clerk_desk(a, g, w, d):
    desk(a, g, w, d, ped='left')
    rng = random.Random(7)
    typewriter(a, .15, .02, .76)
    phone(a, w / 2 - .22, .18, .76)
    papers(a, -.45, -.08, .76, rng, 5)
    mug(a, .5, -.22, .76)
    with a.only(1):
        a.bx('Desk_tray', -.72, -.42, .12, .34, .76, .80, 'Metal', zn=False)
        a.bx('Desk_tray_paper', -.71, -.43, .13, .33, .80, .82, 'Manila', zn=False)
        a.prism('Desk_calendar', [(.26, .76), (.36, .76), (.31, .88)], .42, .62, 'Ivory', 'x')


def cabinet_row(a, g, w, d, h=1.35, n=3, drawers=4, mat='CabinetGrey', top='', seed=1):
    for i in range(n):
        b = Mesh('cab', a.lod)
        b.keep = a.keep
        file_cabinet(b, None, w / n - .012, d, h, drawers, mat)
        with b.only(0):
            b.cyl('File_lock', (w / n / 2 - .06, -d / 2, h - .07), .009, .008, 'Metal', 6, axis=(0, -1, 0))
        a.merge(b, (-w / 2 + (i + .5) * w / n, 0, 0))
    rng = random.Random(seed)
    with a.only(1):
        if 'cartons' in top:
            for i in range(n):
                if rng.random() < .75:
                    x = -w / 2 + (i + .5) * w / n + rng.uniform(-.05, .05)
                    cw, cd, ch = rng.uniform(.3, .4), rng.uniform(.26, d - .1), rng.uniform(.2, .3)
                    a.bx('Top_carton', x - cw / 2, x + cw / 2, d / 2 - cd - .03, d / 2 - .03, h, h + ch, 'Cardboard', zn=False)
                    a.bx('Top_carton_label', x - .08, x + .06, d / 2 - cd - .033, d / 2 - cd - .03, h + ch * .3, h + ch * .7, 'Paper', yp=False)
        if 'binders' in top:
            a.bx('Top_binders', -w / 2 + .05, -w / 2 + .05 + min(.7, w * .5), d / 2 - .30, d / 2 - .03, h, h + .31, 'Cardboard', zn=False, yn='BinderSpines')
        if 'tray' in top:
            a.bx('Top_tray', w / 2 - .42, w / 2 - .1, -.1, .16, h, h + .05, 'Metal', zn=False)
            a.bx('Top_tray_paper', w / 2 - .41, w / 2 - .11, -.09, .15, h + .05, h + .07, 'Manila', zn=False)
    if 'plant' in top:
        b = Mesh('pl', a.lod)
        b.keep = min(a.keep, 1)
        plant(b, None, .4, .4)
        a.merge(b, (w / 2 - .25, 0, h))
    if 'fan' in top:
        with a.only(1):
            n_ = seg(a.lod, 12)
            a.lathe('Fan_base', (w / 2 - .3, .02, h), [(0, .09), (.02, .09), (.04, .025), (.2, .025)], 'DarkMetal', n_)
            a.lathe('Fan_cage', (w / 2 - .3, -.05, h + .24), [(0, .16), (.09, .16), (.11, .04)], 'Metal', n_, axis=(0, -1, 0), caps=False)
            a.lathe('Fan_motor', (w / 2 - .3, .06, h + .24), [(0, .05), (-.1, .06), (-.12, .0)], 'DarkMetal', 8, axis=(0, -1, 0), caps=False)


def key_board(a, g, w, d, z0=1.25, h=1.95):
    y1 = d / 2
    a.bx('Key_board', -w / 2, w / 2, y1 - .02, y1, z0, h, 'DarkWood', yp=False)
    with a.only(1):
        for x0, x1, za, zb in ((-w / 2, w / 2, z0, z0 + .025), (-w / 2, w / 2, h - .025, h), (-w / 2, -w / 2 + .025, z0, h), (w / 2 - .025, w / 2, z0, h)):
            a.bx('Key_board_frame', x0, x1, y1 - .05, y1 - .02, za, zb, 'DarkWood', yp=False)
    rng = random.Random(12)
    with a.only(0):
        for r in range(3):
            for c in range(7):
                x, z = -w / 2 + .08 + c * (w - .16) / 6, h - .14 - r * .2
                a.cb('Key_hook', (x, y1 - .028, z), (.008, .016, .008), 'Brass')
                if rng.random() < .8:
                    a.bx('Key_tag', x - .014, x + .014, y1 - .034, y1 - .03, z - .085, z - .02, rng.choice(['Brass', 'Paper', 'LabelRed', 'Ivory']))
                    a.bx('Key', x - .006, x + .006, y1 - .038, y1 - .034, z - .10, z - .03, 'Metal')


# ---------- korridor ----------
def hold_bench(a, g, w, d, h=.46):
    """Holdebenk: tung trebenk boltet til gulvet med håndjernsbøyle langs veggen. Kontoret har ingen celler (spesifikasjonen)."""
    a.bx('Hold_bench_seat', -w / 2, w / 2, -d / 2, d / 2 - .02, h - .06, h, 'DarkWood')
    for sx in (-1, 0, 1):
        x = sx * (w / 2 - .12)
        a.bx('Hold_bench_leg', x - .03, x + .03, -d / 2 + .04, d / 2 - .04, .012, h - .06, 'DarkMetal', zp=False)
        with a.only(1):
            a.bx('Hold_bench_foot', x - .07, x + .07, -d / 2 + .02, d / 2 - .02, 0, .012, 'DarkMetal', zn=False)
    a.bx('Hold_bench_backboard', -w / 2, w / 2, d / 2 - .03, d / 2, .56, 1.02, 'DarkWood', yp=False)
    with a.only(1):
        a.tube('Cuff_rail', (-w / 2 + .12, d / 2 - .085, .80), (w / 2 - .12, d / 2 - .085, .80), .014, 'Metal', seg(a.lod, 8))
        for x in (-w / 2 + .12, 0, w / 2 - .12):
            a.bx('Cuff_rail_bracket', x - .02, x + .02, d / 2 - .10, d / 2 - .03, .77, .83, 'DarkMetal')
        for x in (-.45, .5):
            a.torus('Cuff_ring', (x, d / 2 - .085, .745), .038, .005, 'Metal', 10, 4, axis=(1, 0, 0))
            a.torus('Cuff_ring', (x + .012, d / 2 - .10, .68), .034, .005, 'Metal', 10, 4, axis=(0, 1, 0))
        for k in range(11):   # høydemål på veggen ved benkens østre ende
            z = 1.1 + k * .1
            a.bx('Height_mark', w / 2 + .14, w / 2 + (.34 if k % 5 == 0 else .26), d / 2 - .002, d / 2, z, z + .008, 'Bakelite', yp=False)
        a.bx('Height_chart', w / 2 + .12, w / 2 + .36, d / 2 - .001, d / 2, 1.05, 2.15, 'Ivory', yp=False)


def water_cooler(a, g, w, d, h=1.05):
    n = seg(a.lod, 12)
    a.bx('Cooler_body', -w / 2 + .02, w / 2 - .02, -d / 2 + .03, d / 2 - .03, .04, h - .05, 'CreamEnamel')
    a.lathe('Cooler_bottle', (0, 0, h - .05), [(0, .05), (.06, .13), (.34, .13), (.38, .09)], 'Glass', n)
    with a.only(1):
        a.bx('Cooler_recess', -.11, .11, -d / 2 + .02, -d / 2 + .03, .62, .86, 'DarkMetal', yp=False)
        for sx, mat in ((-.05, 'LabelRed'), (.05, 'PanelGrey')):
            a.bx('Cooler_tap', sx - .015, sx + .015, -d / 2 - .02, -d / 2 + .03, .80, .83, mat)
        a.bx('Cooler_drip_tray', -.11, .11, -d / 2 - .05, -d / 2 + .03, .60, .62, 'Metal')
        a.tube('Cup_dispenser', (w / 2 - .03, -d / 2 + .08, .65), (w / 2 - .03, -d / 2 + .08, 1.0), .04, 'Ivory', 8)
        for sx in (-1, 1):
            a.bx('Cooler_foot', sx * (w / 2 - .06) - .03, sx * (w / 2 - .06) + .03, -d / 2 + .04, d / 2 - .04, 0, .04, 'DarkMetal', zn=False)


def supply_cabinet(a, g, w, d, h=1.95, mat='CabinetGrey', label=True, top=True):
    a.bx('Supply_cabinet', -w / 2, w / 2, -d / 2 + .018, d / 2, .08, h, mat)
    a.bx('Supply_cabinet_base', -w / 2 + .02, w / 2 - .02, -d / 2 + .05, d / 2 - .02, 0, .08, 'DarkMetal', zn=False, zp=False)
    for s in (-1, 1):
        x0, x1 = (-w / 2 + .01, -.004) if s < 0 else (.004, w / 2 - .01)
        a.bx('Supply_door', x0, x1, -d / 2, -d / 2 + .018, .10, h - .02, mat, yp=False)
        with a.only(1):
            a.bx('Supply_handle', s * .05 - .008, s * .05 + .008, -d / 2 - .03, -d / 2, 1.0, 1.14, 'Metal', yp=False)
            if label and s > 0:
                a.bx('Supply_label', x0 + .12, x0 + .30, -d / 2 - .002, -d / 2, 1.5, 1.57, 'Paper', yp=False)
        with a.only(0):
            for z in (.3, 1.0, 1.7):
                a.cyl('Supply_hinge', (s * (w / 2 - .012), -d / 2 - .004, z), .006, .07, 'Metal', 5)
    with a.only(0):
        a.cyl('Supply_lock', (.03, -d / 2, 1.2), .009, .008, 'Brass', 6, axis=(0, -1, 0))
    if top:
        with a.only(1):
            a.bx('First_aid_box', -w / 2 + .06, -w / 2 + .40, -.12, .14, h, h + .16, 'Ivory', zn=False)
            a.bx('First_aid_cross', -w / 2 + .20, -w / 2 + .26, -.123, -.12, h + .03, h + .13, 'LabelRed', yp=False)
            a.bx('First_aid_cross', -w / 2 + .18, -w / 2 + .28, -.1235, -.12, h + .065, h + .095, 'LabelRed', yp=False)
            a.bx('Flare_carton', .02, w / 2 - .06, -.1, .18, h, h + .2, 'Cardboard', zn=False)


def store_shelf(a, g, w, d, h=2.0):
    shelf_unit(a, g, w, d, h, shelves=5, content='Cardboard', seed=31, mat='ShelfMetal', bay=.6, fill=.85)
    with a.only(1):   # trafikkjegler og en bøtte nederst foran, mopp mot veggen
        n = seg(a.lod, 8)
        for k in range(2):
            a.lathe('Traffic_cone', (-w / 2 + .22 + k * .04, -d / 2 - .22, k * .06), [(0, .15), (.02, .15), (.03, .09), (.45, .025)], 'LabelRed', n)
        a.lathe('Mop_bucket', (w / 2 + .28, -.05, 0), [(0, .13), (.28, .16)], 'Galvanized', seg(a.lod, 10), caps=False)
        a.tube('Mop_handle', (w / 2 + .3, -.05, .05), (w / 2 + .22, d / 2 - .02, 1.45), .012, 'DeskWood', 5)


def boot_bench(a, g, w, d, h=.45):
    for k in range(3):
        y = -d / 2 + .02 + k * .115
        a.bx('Boot_bench_slat', -w / 2, w / 2, y, y + .095, h - .03, h, 'DeskWood')
    for sx in (-1, 1):
        x = sx * (w / 2 - .06)
        a.bx('Boot_bench_leg', x - .02, x + .02, -d / 2 + .02, d / 2 - .02, 0, h - .03, 'DarkMetal', zn=False, zp=False)
    with a.only(1):
        for k, x in enumerate((-.35, -.18, .22)):
            a.bx('Boot', x - .05, x + .05, -.12, .12, 0, .09, 'Rubber', zn=False)
            a.bx('Boot_shaft', x - .045, x + .045, .02, .12, .09, .30, 'Rubber', zn=False)
        y1 = d / 2
        a.bx('Coat_rail', -w / 2, w / 2, y1 - .02, y1, 1.70, 1.76, 'DarkWood', yp=False)
        for k in range(5):
            x = -w / 2 + .14 + k * (w - .28) / 4
            a.tube('Coat_hook', (x, y1 - .02, 1.73), (x, y1 - .08, 1.75), .006, 'Brass', 5)
        coat(a, (-w / 2 + .14, y1 - .08, 1.74), .40, .95, 'CoatCloth')
        coat(a, (.3, y1 - .08, 1.74), .40, .72, 'KhakiCloth')
        a.bx('Hat_shelf', -w / 2, w / 2, y1 - .26, y1, 1.90, 1.92, 'DarkWood')
        for x in (-w / 2 + .1, w / 2 - .1):
            a.prism('Hat_shelf_bracket', [(y1 - .22, 1.90), (y1, 1.90), (y1, 1.72)], x - .01, x + .01, 'DarkMetal', 'x')
    hat(a, (-.3, d / 2 - .13, 1.92))
    with a.only(1):
        a.bx('Flashlight', .1, .42, d / 2 - .16, d / 2 - .10, 1.92, 1.98, 'DarkMetal')


def duty_board(a, g, w, d, z0=1.10, h=2.0):
    y1 = d / 2
    a.bx('Duty_board', -w / 2, w / 2, y1 - .018, y1, z0, h, 'Cork', yp=False)
    with a.only(1):
        for x0, x1, za, zb in ((-w / 2, w / 2, z0, z0 + .03), (-w / 2, w / 2, h - .03, h), (-w / 2, -w / 2 + .03, z0, h), (w / 2 - .03, w / 2, z0, h)):
            a.bx('Duty_board_frame', x0, x1, y1 - .03, y1 - .018, za, zb, 'DarkWood', yp=False)
    y = y1 - .0195
    cellq(a, 'Duty_roster', [(-w / 2 + .08, y, z0 + .22), (-w / 2 + .62, y, z0 + .22), (-w / 2 + .62, y, z0 + .78), (-w / 2 + .08, y, z0 + .78)], 'Prints', 3)
    cellq(a, 'Ten_codes', [(-w / 2 + .68, y, z0 + .30), (-w / 2 + 1.10, y, z0 + .30), (-w / 2 + 1.10, y, z0 + .74), (-w / 2 + .68, y, z0 + .74)], 'Prints', 2)
    with a.only(1):
        for k in range(2):
            x = w / 2 - .40 + k * .2
            a.bx('Clipboard', x - .08, x + .08, y1 - .028, y1 - .018, z0 + .12, z0 + .44, 'DarkWood', yp=False)
            a.bx('Clipboard_paper', x - .07, x + .07, y1 - .031, y1 - .028, z0 + .13, z0 + .40, 'Paper', yp=False)
        cellq(a, 'Small_wanted', [(w / 2 - .46, y, z0 + .50), (w / 2 - .14, y, z0 + .50), (w / 2 - .14, y, z0 + .84), (w / 2 - .46, y, z0 + .84)], 'Wanted', 2)


# ---------- dispatch ----------
def dispatch_desk(a, g, w, d, h=.78):
    """Sambandsbordet: benkeplate, to skap med et 1,10 m bredt knehull imellom (skjul), basestasjon, mikrofon, loggbok, telefonsentral."""
    T = h
    f, bk = -d / 2, d / 2
    a.bx('Dispatch_top', -w / 2, w / 2, f, bk, T - .04, T, 'Laminate')
    for s in (-1, 1):
        x0, x1 = (-w / 2 + .02, -.55) if s < 0 else (.55, w / 2 - .02)
        a.bx('Dispatch_pedestal', x0, x1, f + .05, bk - .02, .08, T - .04, 'ConsoleGrey', zp=False)
        a.bx('Dispatch_kick', x0 + .02, x1 - .02, f + .08, bk - .04, 0, .08, 'DarkMetal', zn=False, zp=False)
        with a.only(1):
            if s < 0:
                for k in range(3):
                    z = .11 + k * .205
                    a.bx('Dispatch_drawer', x0 + .015, x1 - .015, f + .035, f + .05, z, z + .19, 'ConsoleGrey', yp=False)
                    a.bx('Dispatch_drawer_pull', (x0 + x1) / 2 - .06, (x0 + x1) / 2 + .06, f + .02, f + .035, z + .09, z + .11, 'Metal', yp=False)
            else:
                a.bx('Dispatch_equipment_door', x0 + .015, x1 - .015, f + .035, f + .05, .11, T - .07, 'ConsoleGrey', yp=False)
                for k in range(8):
                    z = .2 + k * .035
                    a.bx('Dispatch_vent_slot', x0 + .08, x1 - .08, f + .032, f + .035, z, z + .014, 'DarkMetal', yp=False)
                g.cb('Dispatch_power_pilot', (x1 - .08, f + .03, T - .12), (.022, .012, .022), 'PilotGreen')
    a.bx('Dispatch_modesty', -.55, .55, bk - .04, bk - .02, 0, T - .04, 'ConsoleGrey', zp=False, xn=False, xp=False)
    with a.only(1):
        a.bx('Dispatch_top_edge', -w / 2 - .004, w / 2 + .004, f - .004, bk, T - .034, T - .006, 'Metal', zn=False, zp=False, yp=False)
    # basestasjon: skrå front, instrument, kanalvelger, høyttaler
    cx0, cx1 = .12, .86
    yb, yf = bk - .03, bk - .40
    prof = [(yf, T), (yf, T + .11), (yf + .13, T + .36), (yb, T + .36), (yb, T)]
    a.prism('Base_station', prof, cx0, cx1, 'ConsoleGrey', 'x')
    sv = (0.0, .13, .25)
    L = math.hypot(sv[1], sv[2])
    nrm = (0.0, -sv[2] / L, sv[1] / L)

    def sl(x, t, lift=0.0):
        return (x, yf + sv[1] * t + nrm[1] * lift, T + .11 + sv[2] * t + nrm[2] * lift)

    def slq(tag, xa, xb, ta, tb, mat, m=a, uv=None, lift=.002):
        m.quad(tag, [sl(xa, ta, lift), sl(xb, ta, lift), sl(xb, tb, lift), sl(xa, tb, lift)], mat, uv)
    slq('Base_panel', cx0 + .02, cx1 - .02, .05, .95, 'PanelBlack', lift=.0015)
    slq('Base_meter', cx0 + .05, cx0 + .21, .50, .90, 'MeterGlow', g, UV1, .003)
    slq('Base_speaker', cx1 - .26, cx1 - .05, .30, .90, 'GrilleCloth', lift=.003)
    slq('Base_channel_window', cx0 + .25, cx0 + .43, .62, .88, 'MeterGlow', g, [(.2, .3), (.8, .3), (.8, .6), (.2, .6)], .003)
    n = seg(a.lod, 8)
    with a.only(1):
        for i in range(5):
            a.lathe('Base_knob', sl(cx0 + .07 + i * .075, .22), [(0, .017), (.016, .015), (.02, .009)], 'Bakelite', n, axis=nrm)
        a.lathe('Base_channel_knob', sl(cx0 + .34, .40), [(0, .028), (.018, .026), (.024, .014)], 'Bakelite', n, axis=nrm)
        for i in range(4):
            p = sl(cx0 + .26 + i * .045, .12, .008)
            a.cb('Base_toggle', p, (.008, .012, .022), 'Metal')
        slq('Base_label', cx0 + .04, cx0 + .44, .30, .34, 'Ivory', lift=.0025)
        a.bx('Base_handle', cx0 - .012, cx0, yb - .22, yb - .08, T + .12, T + .30, 'Metal')
        a.bx('Base_handle', cx1, cx1 + .012, yb - .22, yb - .08, T + .12, T + .30, 'Metal')
    for i, mat in enumerate(('PilotGlow', 'PilotGreen', 'PilotGlow')):
        g.cb('Base_pilot', sl(cx1 - .30 - i * .045, .10, .006), (.016, .012, .016), mat)
    # skanner oppå basestasjonen med teleskopantenne
    a.bx('Scanner', cx0 + .08, cx0 + .44, yb - .22, yb - .02, T + .36, T + .45, 'PanelBlack')
    g.quad('Scanner_dial', [(cx0 + .10, yb - .222, T + .385), (cx0 + .30, yb - .222, T + .385), (cx0 + .30, yb - .222, T + .435), (cx0 + .10, yb - .222, T + .435)], 'MeterGlow',
           [(.15, .35), (.85, .35), (.85, .6), (.15, .6)])
    with a.only(1):
        a.lathe('Scanner_knob', (cx0 + .38, yb - .22, T + .405), [(0, .018), (.014, .016), (.018, .008)], 'Bakelite', n, axis=(0, -1, 0))
        a.tube('Scanner_antenna', (cx0 + .42, yb - .05, T + .45), (cx0 + .50, yb - .03, T + .95), .003, 'Metal', 4)
    # bordmikrofon på tung fot med talebryter
    mx, my = -.02, f + .30
    a.lathe('Mic_base', (mx, my, T), [(0, .075), (.02, .075), (.035, .03)], 'DarkMetal', seg(a.lod, 10))
    with a.only(1):
        a.bx('Mic_talk_bar', mx - .05, mx + .05, my - .085, my - .06, T + .012, T + .028, 'LabelRed')
        a.tube('Mic_neck', (mx, my, T + .03), (mx, my - .06, T + .26), .008, 'Metal', 6)
    aim = unit((0, -.8, .45))
    a.lathe('Mic_head', add((mx, my - .06, T + .26), mul(aim, -.03)), [(0, .016), (.01, .03), (.07, .03), (.085, .02)], 'Aluminium', n, axis=aim)
    # loggbok (oppslått), penn, stempelur og statuskort
    lx = -.52
    a.bx('Log_book', lx - .23, lx + .23, f + .10, f + .42, T, T + .022, 'DarkWood', zn=False)
    with a.only(1):
        for s in (-1, 1):
            a.bx('Log_book_page', lx + s * .115 - .105, lx + s * .115 + .105, f + .115, f + .405, T + .022, T + .03, 'Paper', zn=False)
        a.tube('Log_pen', (lx + .28, f + .16, T + .006), (lx + .33, f + .30, T + .006), .005, 'Bakelite', 4)
    with a.only(0):
        for k in range(9):
            y = f + .14 + k * .028
            a.bx('Log_line', lx - .21, lx - .02, y, y + .003, T + .0302, T + .0306, 'Bakelite', zn=False, xn=False, xp=False, yn=False, yp=False)
    with a.only(1):
        a.bx('Card_rack', w / 2 - .30, w / 2 - .06, f + .12, f + .34, T, T + .02, 'DarkWood', zn=False)
        for k in range(6):
            y = f + .14 + k * .033
            a.quad('Status_card', [(w / 2 - .28, y, T + .02), (w / 2 - .08, y, T + .02), (w / 2 - .08, y + .03, T + .14), (w / 2 - .28, y + .03, T + .14)], 'Manila' if k % 3 else 'Paper', two=True)
    # telefonsentral: nøkkelapparat med linjetaster og lamper, vanlig telefon ved siden av
    kx0, kx1 = -w / 2 + .10, -w / 2 + .46
    a.prism('Key_set', [(bk - .34, T), (bk - .34, T + .05), (bk - .06, T + .13), (bk - .06, T)], kx0, kx1, 'Bakelite', 'x')
    with a.only(1):
        for r in range(2):
            for c in range(6):
                x = kx0 + .035 + c * .052
                y = bk - .30 + r * .10
                z = T + .05 + (y - (bk - .34)) / .28 * .08
                a.cb('Key_set_button', (x, y, z + .008), (.03, .035, .012), 'Ivory')
                g.cb('Key_set_lamp', (x, y + .035, z + .016), (.02, .012, .008), 'LineLamp' if (r * 6 + c) % 4 == 0 else 'PilotGlow') if (r * 6 + c) % 4 in (0, 3) else None
    phone(a, -w / 2 + .62, bk - .22, T, big=True)
    rng = random.Random(10)
    papers(a, -.9, f + .22, T, rng, 3)
    mug(a, .34, f + .2, T)
    ashtray(a, -.3, bk - .18, T)
    with a.only(0):
        a.lathe('Pencil_cup', (.98, f + .5, T), [(0, .035), (.09, .035)], 'Metal', 8)


def credenza(a, g, w, d, h=.75, top='radios'):
    a.bx('Credenza', -w / 2, w / 2, -d / 2 + .02, d / 2, .12, h, 'DeskWood')
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.cb('Credenza_leg', (sx * (w / 2 - .06), sy * (d / 2 - .07), .06), (.04, .04, .12), 'DarkWood')
    with a.only(1):
        for k in range(2):
            x0, x1 = (-w / 2 + .02, .02) if k == 0 else (-.02, w / 2 - .02)
            a.bx('Credenza_door', x0, x1, -d / 2 + (.0 if k == 0 else .01), -d / 2 + .02, .15, h - .03, 'WoodPanel', yp=False)
            a.lathe('Credenza_finger_pull', ((x0 + x1) / 2 + (.3 if k == 0 else -.3), -d / 2 + (.0 if k == 0 else .01), .45), [(0, .022), (.004, .022)], 'Brass', 8, axis=(0, -1, 0))
    n = seg(a.lod, 8)
    if top == 'radios':   # lader med fire håndapparater, skanner, plante
        a.bx('Charger_rack', -w / 2 + .12, -w / 2 + .62, -.08, .12, h, h + .06, 'PanelBlack', zn=False)
        with a.only(1):
            for k in range(4):
                x = -w / 2 + .19 + k * .12
                if k == 2:
                    continue
                a.bx('Handheld', x - .032, x + .032, -.02, .025, h + .06, h + .25, 'PanelGrey')
                a.tube('Handheld_antenna', (x - .018, .0, h + .25), (x - .018, .0, h + .41), .005, 'Bakelite', 4)
                a.lathe('Handheld_knob', (x + .016, .0, h + .25), [(0, .009), (.018, .008)], 'Bakelite', 6)
                g.cb('Charger_pilot', (x, -.082, h + .03), (.012, .008, .012), 'PilotGlow')
        a.bx('Monitor_receiver', .1, .52, -.1, .14, h, h + .14, 'ConsoleGrey', zn=False)
        g.quad('Monitor_dial', [(.13, -.101, h + .05), (.33, -.101, h + .05), (.33, -.101, h + .11), (.13, -.101, h + .11)], 'MeterGlow', [(.15, .35), (.85, .35), (.85, .6), (.15, .6)])
        with a.only(1):
            a.lathe('Monitor_knob', (.44, -.1, h + .07), [(0, .022), (.014, .02), (.018, .01)], 'Bakelite', n, axis=(0, -1, 0))
        b = Mesh('pl', a.lod)
        b.keep = min(a.keep, 1)
        plant(b, None, .4, .4)
        a.merge(b, (w / 2 - .25, .02, h))
    else:   # kontoret: permer, innrammet bilde, pokal, skrivemaskin
        a.bx('Credenza_binders', -w / 2 + .08, -w / 2 + .70, .0, d / 2 - .03, h, h + .31, 'Cardboard', zn=False, yn='BinderSpines')
        typewriter(a, .15, -.02, h)
        with a.only(1):
            a.lathe('Trophy', (w / 2 - .22, .05, h), [(0, .05), (.02, .05), (.03, .012), (.12, .012), (.14, .05), (.24, .065), (.245, .0)], 'StarGold', n, caps=False)
            a.bx('Photo_frame', w / 2 - .52, w / 2 - .36, .06, .08, h, h + .2, 'DarkWood')
            cellq(a, 'Photo', [(w / 2 - .51, .058, h + .012), (w / 2 - .37, .058, h + .012), (w / 2 - .37, .058, h + .19), (w / 2 - .51, .058, h + .19)], 'Prints', 1)


def radio_rack(a, g, w, d, h=1.95):
    rack(a, g, w, d, h, panels=[(4, 'meters'), (3, 'knobs'), (3, 'tuner'), (2, 'vent'), (6, 'speaker'), (4, 'tuner'), (3, 'knobs'), (6, 'vent'), (5, 'meters')], seed=5)
    with a.only(1):
        a.tube('Rack_coax', (.2, d / 2 - .06, h), (.2, d / 2 - .06, P.HUNG), .012, 'Bakelite', 5, caps=False)
        a.tube('Rack_coax', (.12, d / 2 - .06, h), (.12, d / 2 - .06, P.HUNG), .009, 'Bakelite', 5, caps=False)
        a.bx('Rack_tag', -.2, -.02, -d / 2 + .012, -d / 2 + .014, h - .05, h - .012, 'Ivory', yp=False)


def logger(a, g, w, d, h=1.5):
    """Loggopptaker: to store spoler som går sakte døgnet rundt."""
    a.bx('Logger_cabinet', -w / 2 + .02, w / 2 - .02, -d / 2 + .02, d / 2, 0, h, 'RackGrey', zn=False)
    yf = -d / 2 + .02
    a.bx('Logger_deck', -w / 2 + .05, w / 2 - .05, yf - .008, yf, h - .62, h - .05, 'PanelGrey', yp=False)
    for sx in (-1, 1):
        reel(a, (sx * .16, yf - .03, h - .26), (0, -1, 0), .13, .10 if sx < 0 else .06, seg(a.lod, 12))
    with a.only(1):
        a.bx('Logger_head_block', -.07, .07, yf - .04, yf - .008, h - .52, h - .44, 'Metal')
        a.tube('Logger_tape', (-.16, yf - .03, h - .39), (-.06, yf - .03, h - .46), .002, 'TapeBrown', 3, caps=False)
        a.tube('Logger_tape', (.16, yf - .03, h - .32), (.06, yf - .03, h - .46), .002, 'TapeBrown', 3, caps=False)
        for i in range(4):
            a.lathe('Logger_knob', (-.2 + i * .13, yf - .008, h - .58), [(0, .016), (.016, .014), (.02, .008)], 'Bakelite', seg(a.lod, 8), axis=(0, -1, 0))
        a.bx('Logger_door', -w / 2 + .05, w / 2 - .05, yf - .008, yf, .08, h - .68, 'RackGrey', yp=False)
        for k in range(6):
            a.bx('Logger_louvre', -w / 2 + .12, w / 2 - .12, yf - .013, yf - .008, .2 + k * .05, .218 + k * .05, 'DarkMetal', yp=False)
    g.quad('Logger_meter', [(-.08, yf - .0095, h - .2), (.08, yf - .0095, h - .2), (.08, yf - .0095, h - .09), (-.08, yf - .0095, h - .09)], 'MeterGlow', UV1)
    g.cb('Logger_record_pilot', (.24, yf - .012, h - .58), (.02, .012, .02), 'PilotGlow')
    with a.only(1):   # esker med loggbånd oppå
        a.bx('Logger_tape_boxes', -.25, .1, -.05, .22, h, h + .16, 'Cardboard', zn=False)


def coat_stand(a, g, w, d, h=1.8, coat='CoatCloth', with_hat=True):
    n = seg(a.lod, 8)
    a.lathe('Coat_stand_base', (0, 0, 0), [(0, .17), (.025, .17), (.05, .03)], 'DarkWood', seg(a.lod, 10))
    a.tube('Coat_stand_pole', (0, 0, .05), (0, 0, h), .018, 'DarkWood', n)
    with a.only(1):
        for k in range(4):
            ang = k * math.pi / 2 + .4
            a.tube('Coat_stand_hook', (0, 0, h - .12), (.13 * math.cos(ang), .13 * math.sin(ang), h - .04), .008, 'DarkWood', 5)
        globals()['coat'](a, (.0, -.11, h - .06), .40, .85, coat)
    if with_hat:
        hat(a, (0, 0, h - .01))


def status_board(a, g, w, d, z0=1.05, h=2.05):
    y1 = d / 2
    a.bx('Status_board', -w / 2, w / 2, y1 - .02, y1, z0, h, 'PanelBlack', yp=False)
    for x0, x1, za, zb in ((-w / 2, w / 2, z0 - .03, z0), (-w / 2, w / 2, h, h + .03), (-w / 2 - .03, -w / 2, z0 - .03, h + .03), (w / 2, w / 2 + .03, z0 - .03, h + .03)):
        a.bx('Status_board_frame', x0, x1, y1 - .035, y1, za, zb, 'DarkWood', yp=False)
    with a.only(1):
        a.bx('Status_board_tray', -w / 2, w / 2, y1 - .08, y1, z0 - .05, z0 - .03, 'DarkWood')
    rng = random.Random(3)
    with a.only(0):
        for k in range(1, 6):
            z = z0 + k * (h - z0) / 6
            a.bx('Status_line', -w / 2 + .04, w / 2 - .04, y1 - .0215, y1 - .02, z, z + .006, 'Ivory', yp=False, zn=False, zp=False, xn=False, xp=False)
        for k in range(1, 5):
            x = -w / 2 + k * w / 5
            a.bx('Status_line', x, x + .006, y1 - .0215, y1 - .02, z0 + .04, h - .04, 'Ivory', yp=False, zn=False, zp=False, xn=False, xp=False)
        for r in range(5):
            for c in range(5):
                if rng.random() < .55:
                    x = -w / 2 + (c + .5) * w / 5 + rng.uniform(-.1, .1)
                    z = z0 + (r + .5) * (h - z0) / 6
                    a.bx('Status_magnet', x - .07, x + .07, y1 - .028, y1 - .02, z - .03, z + .03, rng.choice(['LabelRed', 'Ivory', 'Brass', 'LockerGreen']), yp=False)


def hatch_shelf(a, g, w, d, z0=1.01, h=1.05):
    with a.only(1):
        a.bx('Hatch_clipboard', -.36, -.12, -d / 2 + .02, d / 2 - .03, h, h + .012, 'DarkWood', zn=False)
        a.bx('Hatch_clipboard_paper', -.35, -.13, -d / 2 + .03, d / 2 - .06, h + .012, h + .016, 'Paper', zn=False)
        a.lathe('Hatch_bell', (.3, 0, h), [(0, .045), (.02, .04), (.035, .012)], 'Brass', 8)


def report_desk(a, g, w, d, h=.76):
    """Rapportbord for betjentene under sørvinduet: skrivemaskin, skjemabunker, kopp."""
    desk(a, g, w, d, h, mat='Laminate', ped='right')
    rng = random.Random(15)
    typewriter(a, -.35, .0, h)
    papers(a, .2, -.1, h, rng, 4)
    papers(a, .5, .12, h, rng, 3, 'Manila')
    mug(a, -.8, -.18, h)
    ashtray(a, .82, .14, h)
    with a.only(1):
        a.bx('Report_form_rack', -w / 2 + .04, -w / 2 + .40, d / 2 - .26, d / 2 - .04, h, h + .22, 'DarkWood', zn=False)
        for k in range(3):
            a.bx('Report_forms', -w / 2 + .06, -w / 2 + .38, d / 2 - .25, d / 2 - .06, h + .02 + k * .07, h + .05 + k * .07, ('Paper', 'Manila', 'Ivory')[k])


# ---------- kontoret ----------
def sheriff_desk(a, g, w, d, h=.78):
    """Stort skrivebord med to skuffeseksjoner; besøkssiden (+y) har tett forstykke."""
    a.bx('Desk_top', -w / 2, w / 2, -d / 2, d / 2, h - .045, h, 'DeskWood')
    with a.only(1):
        a.bx('Desk_top_edge', -w / 2 - .006, w / 2 + .006, -d / 2 - .006, d / 2 + .006, h - .04, h - .012, 'DarkWood', zn=False, zp=False)
    for s in (-1, 1):
        x0, x1 = (-w / 2 + .03, -w / 2 + .50) if s < 0 else (w / 2 - .50, w / 2 - .03)
        a.bx('Desk_pedestal', x0, x1, -d / 2 + .04, d / 2 - .03, .07, h - .045, 'DeskWood', zp=False)
        a.bx('Desk_plinth', x0 + .02, x1 - .02, -d / 2 + .06, d / 2 - .05, 0, .07, 'DarkWood', zn=False, zp=False)
        with a.only(1):
            for k in range(3):
                z = .10 + k * .205
                a.bx('Desk_drawer', x0 + .015, x1 - .015, -d / 2 + .025, -d / 2 + .04, z, z + .19, 'DeskWood', yp=False)
                a.bx('Desk_drawer_pull', (x0 + x1) / 2 - .05, (x0 + x1) / 2 + .05, -d / 2 + .008, -d / 2 + .025, z + .085, z + .105, 'Brass', yp=False)
    a.bx('Desk_modesty', -w / 2 + .50, w / 2 - .50, d / 2 - .05, d / 2 - .03, .16, h - .045, 'DeskWood', zp=False, xn=False, xp=False)
    with a.only(1):
        a.bx('Desk_pencil_drawer', -w / 2 + .52, w / 2 - .52, -d / 2 + .025, -d / 2 + .04, h - .13, h - .05, 'DeskWood', yp=False)
        a.bx('Desk_blotter', -.34, .34, -d / 2 + .06, -d / 2 + .52, h, h + .004, 'Felt', zn=False)
        a.prism('Desk_nameplate', [(d / 2 - .12, h), (d / 2 - .05, h), (d / 2 - .085, h + .055)], -.16, .16, 'Brass', 'x')
        # Reyes-mappa: åpen mappe med ark og et fotografi
        a.bx('Case_folder', -.30, .02, -d / 2 + .12, -d / 2 + .46, h + .004, h + .008, 'Manila', zn=False)
        a.bx('Case_folder_flap', -.02, .30, -d / 2 + .10, -d / 2 + .44, h + .004, h + .007, 'Manila', zn=False)
        a.bx('Case_sheet', -.27, -.03, -d / 2 + .14, -d / 2 + .43, h + .008, h + .011, 'Paper', zn=False)
        cellq(a, 'Case_photo', [(.03, -d / 2 + .22, h + .0085), (.17, -d / 2 + .2, h + .0085), (.19, -d / 2 + .38, h + .0085), (.05, -d / 2 + .40, h + .0085)], 'Wanted', 1)
        a.bx('Desk_tray', w / 2 - .46, w / 2 - .14, d / 2 - .34, d / 2 - .1, h, h + .045, 'Metal', zn=False)
        a.bx('Desk_tray_paper', w / 2 - .45, w / 2 - .15, d / 2 - .33, d / 2 - .11, h + .045, h + .06, 'Paper', zn=False)
        a.bx('Pen_stand', .1, .34, d / 2 - .2, d / 2 - .12, h, h + .025, 'DarkWood', zn=False)
        for x in (.16, .28):
            a.tube('Pen', (x, d / 2 - .16, h + .025), (x + .03, d / 2 - .1, h + .16), .004, 'Bakelite', 4)
    typewriter(a, -.58, -.02, h)
    phone(a, w / 2 - .26, -.12, h, big=True)
    ashtray(a, .42, .22, h)
    mug(a, .46, -.3, h)


def storage_screen(a, g, w, d, h=2.0):
    """Fast, tett oppbevaringsskjerm: tre stålskap med dører mot skrivebordet, trekledd rygg med knagger mot kroken bak."""
    k = 3
    for i in range(k):
        b = Mesh('sc', a.lod)
        b.keep = a.keep
        supply_cabinet(b, None, w / k - .004, d - .02, h, 'CabinetGrey', label=(i == 1), top=False)
        a.merge(b, (-w / 2 + (i + .5) * w / k, -.01, 0))
    a.bx('Screen_back', -w / 2, w / 2, d / 2 - .02, d / 2, 0, h, 'WoodPanel', yn=False)
    with a.only(1):
        a.bx('Screen_back_rail', -w / 2, w / 2, d / 2, d / 2 + .018, 1.62, 1.70, 'DarkWood', yn=False)
        for i in range(4):
            x = -w / 2 + .25 + i * (w - .5) / 3
            a.tube('Screen_hook', (x, d / 2 + .018, 1.66), (x, d / 2 + .07, 1.69), .006, 'Brass', 5)
        coat(a, (-w / 2 + .25, d / 2 + .075, 1.69), .40, .85, 'KhakiCloth')
        rng = random.Random(9)
        for i in range(3):
            x = -w / 2 + .12 + i * .52
            cw, ch = rng.uniform(.34, .44), rng.uniform(.18, .3)
            a.bx('Top_carton', x, x + cw, -d / 2 + .08, d / 2 - .08, h, h + ch, 'Cardboard', zn=False)
            a.bx('Top_carton_label', x + .08, x + .22, -d / 2 + .077, -d / 2 + .08, h + ch * .3, h + ch * .7, 'Paper', yp=False)
        for i in range(3):
            a.tube('Rolled_map', (w / 2 - .5, -.12 + i * .07, h + .035 + (i % 2) * .02), (w / 2 - .02, -.1 + i * .07, h + .035), .03, 'Paper', 6)


def gun_cabinet(a, g, w, d, h=1.9):
    """Låst våpenskap: trådglass i dørene, fire langvåpen på rekke, hengelås. Et skap, ikke et våpenrom."""
    f = -d / 2
    a.bx('Gun_cabinet_base', -w / 2, w / 2, f + .02, d / 2, 0, .62, 'DarkWood', zn=False)
    a.bx('Gun_cabinet_back', -w / 2, w / 2, d / 2 - .03, d / 2, .62, h - .08, 'DarkWood')
    a.bx('Gun_cabinet_felt', -w / 2 + .03, w / 2 - .03, d / 2 - .034, d / 2 - .03, .64, h - .1, 'Felt', yp=False)
    for x in (-w / 2, w / 2 - .03):
        a.bx('Gun_cabinet_side', x, x + .03, f + .02, d / 2 - .03, .62, h - .08, 'DarkWood')
    a.bx('Gun_cabinet_top', -w / 2 - .02, w / 2 + .02, f, d / 2, h - .08, h, 'DarkWood')
    a.bx('Gun_cabinet_shelf', -w / 2 + .03, w / 2 - .03, f + .04, d / 2 - .03, .62, .66, 'DarkWood', zn=False)
    for s in (-1, 1):   # dørrammer med trådglass
        x0, x1 = (-w / 2 + .03, -.003) if s < 0 else (.003, w / 2 - .03)
        for xa, xb, za, zb in ((x0, x0 + .05, .66, h - .08), (x1 - .05, x1, .66, h - .08), (x0 + .05, x1 - .05, .66, .72), (x0 + .05, x1 - .05, h - .14, h - .08)):
            a.bx('Gun_door_frame', xa, xb, f + .02, f + .045, za, zb, 'DarkWood')
        a.quad('Gun_door_glass', [(x0 + .05, f + .032, .72), (x1 - .05, f + .032, .72), (x1 - .05, f + .032, h - .14), (x0 + .05, f + .032, h - .14)], 'WireGlass', UV1, two=True)
        with a.only(1):
            a.bx('Gun_base_drawer', x0, x1, f + .005, f + .02, .08, .56, 'DarkWood', yp=False)
            a.lathe('Gun_base_knob', ((x0 + x1) / 2, f + .005, .34), [(0, .018), (.02, .014)], 'Brass', 6, axis=(0, -1, 0))
    with a.only(1):
        a.bx('Gun_hasp', -.05, .05, f + .012, f + .02, 1.22, 1.27, 'Metal', yp=False)
        a.bx('Gun_padlock', -.028, .028, f - .012, f + .012, 1.14, 1.21, 'Brass')
        a.torus('Gun_padlock_shackle', (0, f, 1.225), .02, .005, 'Metal', 8, 4, axis=(0, 1, 0))
        a.bx('Gun_rack_rail', -w / 2 + .03, w / 2 - .03, d / 2 - .10, d / 2 - .034, 1.36, 1.40, 'DarkWood')
        for i in range(4):
            x = -w / 2 + .16 + i * (w - .32) / 3
            a.bx('Long_gun_stock', x - .022, x + .022, d / 2 - .16, d / 2 - .06, .66, 1.02, 'DeskWood', zn=False)
            a.bx('Long_gun_receiver', x - .018, x + .018, d / 2 - .13, d / 2 - .07, 1.02, 1.2, 'DarkMetal')
            a.tube('Long_gun_barrel', (x, d / 2 - .09, 1.2), (x, d / 2 - .075, 1.72 if i % 2 else 1.64), .011, 'DarkMetal', 6)
        a.bx('Ammo_boxes', -w / 2 + .08, -w / 2 + .36, f + .08, f + .22, .66, .74, 'Cardboard', zn=False)


def evidence_safe(a, g, w, d, h=.92):
    a.bx('Safe_body', -w / 2, w / 2, -d / 2 + .03, d / 2, .05, h, 'ExitPaint')
    a.bx('Safe_door', -w / 2 + .04, w / 2 - .04, -d / 2, -d / 2 + .03, .09, h - .04, 'ExitPaint', yp=False)
    for sx in (-1, 1):
        a.bx('Safe_foot', sx * (w / 2 - .08) - .05, sx * (w / 2 - .08) + .05, -d / 2 + .06, d / 2 - .03, 0, .05, 'DarkMetal', zn=False, zp=False)
    with a.only(1):
        n = seg(a.lod, 12)
        a.lathe('Safe_dial', (-.06, -d / 2, .58), [(0, .05), (.012, .05), (.02, .03), (.035, .028)], 'Metal', n, axis=(0, -1, 0))
        a.tube('Safe_handle', (.12, -d / 2 - .03, .52), (.12, -d / 2 - .03, .64), .009, 'Metal', 6)
        a.tube('Safe_handle_stem', (.12, -d / 2, .58), (.12, -d / 2 - .03, .58), .008, 'Metal', 5, caps=False)
        for z in (.2, .72):
            a.cyl('Safe_hinge', (w / 2 - .03, -d / 2 - .008, z), .012, .09, 'DarkMetal', 6)
        a.bx('Evidence_bags', -.2, .12, -.1, .16, h, h + .07, 'Paper', zn=False)
        a.bx('Evidence_tag', -.08, .0, -.103, -.1, h + .015, h + .055, 'LabelRed', yp=False)
        a.bx('Print_kit', .14, w / 2 - .04, -.08, .14, h, h + .1, 'PanelBlack', zn=False)


def wall_map(a, g, w, d, z0=1.0, h=2.2):
    """Fylkeskartet med nåler (ankeret map): kart 1,5 x 1,1 m i ramme."""
    y1 = d / 2
    a.bx('Map_backing', -w / 2, w / 2, y1 - .02, y1, z0, h, 'DarkWood', yp=False)
    y = y1 - .0215
    a.quad('County_map', [(-w / 2 + .05, y, z0 + .05), (w / 2 - .05, y, z0 + .05), (w / 2 - .05, y, h - .05), (-w / 2 + .05, y, h - .05)], 'CountyMap', UV1)
    with a.only(1):
        for x0, x1, za, zb in ((-w / 2, w / 2, z0, z0 + .05), (-w / 2, w / 2, h - .05, h), (-w / 2, -w / 2 + .05, z0 + .05, h - .05), (w / 2 - .05, w / 2, z0 + .05, h - .05)):
            a.bx('Map_frame', x0, x1, y1 - .04, y1 - .02, za, zb, 'DarkWood', yp=False)
    rng = random.Random(47)
    with a.only(0):
        pins = [(.01, 0.0), (.45, .26), (-.5, -.28), (.3, -.32)] + [(rng.uniform(-.68, .68), rng.uniform(-.48, .48)) for _ in range(11)]
        for k, (px, pz) in enumerate(pins):
            a.cb('Map_pin', (px, y - .008, z0 + (h - z0) / 2 + pz), (.012, .016, .012), ('LabelRed', 'LabelRed', 'Ivory', 'Brass')[k % 4])
        a.tube('Map_string', (.01, y - .01, z0 + (h - z0) / 2), (.45, y - .01, z0 + (h - z0) / 2 + .26), .0015, 'LabelRed', 3, caps=False)
        a.tube('Map_string', (.45, y - .01, z0 + (h - z0) / 2 + .26), (.3, y - .01, z0 + (h - z0) / 2 - .32), .0015, 'LabelRed', 3, caps=False)


# ---------- arkiv ----------
def island(a, g, w, d, h=2.0, content='FolderTabs', seed=1, pull=None):
    shelf_unit(a, g, w, d, h, shelves=6, content=content, double=True, seed=seed, mat='ShelfMetal', bay=.9, fill=.95)
    for s in (-1, 1):   # tette endegavler med hylleskilt
        a.bx('Island_end', s * w / 2 - .008, s * w / 2 + .008, -d / 2, d / 2, 0, h, 'ShelfMetal', zn=False)
        with a.only(0):
            a.bx('Island_end_label', s * (w / 2 + .008) - .002, s * (w / 2 + .008) + .002, -.1, .1, 1.5, 1.62, 'Paper', **({'xn': False} if s > 0 else {'xp': False}))
    a.bx('Island_kick', -w / 2, w / 2, -d / 2 + .02, d / 2 - .02, 0, .06, 'DarkMetal', zn=False, zp=False)
    if pull is not None:   # én mappe trukket halvt ut (Reyes-saken)
        with a.only(1):
            a.bx('Pulled_folder', pull, pull + .012, -d / 2 - .09, -d / 2 + .16, 1.03, 1.27, 'Manila')
            a.bx('Pulled_folder_tab', pull - .001, pull + .013, -d / 2 - .092, -d / 2 - .06, 1.27, 1.29, 'LabelRed')


def evidence_shelf(a, g, w, d, h=2.1):
    shelf_unit(a, g, w, d, h, shelves=5, content='Cardboard', seed=86, mat='ShelfMetal', bay=.975, fill=.9)
    rng = random.Random(4)
    with a.only(0):
        for k in range(14):
            x, z = rng.uniform(-w / 2 + .1, w / 2 - .2), .08 + rng.randrange(5) * (h - .1) / 5 + .06
            a.bx('Evidence_tag', x, x + .07, -d / 2 + .012, -d / 2 + .016, z, z + .05, rng.choice(['Paper', 'Manila', 'LabelRed']), yp=False)


def reading_shelf(a, g, w, d, h=.92):
    a.bx('Reading_top', -w / 2, w / 2, -d / 2, d / 2, h - .04, h, 'DeskWood')
    for x in (-w / 2, w / 2 - .03):
        a.bx('Reading_end', x, x + .03, -d / 2 + .03, d / 2, 0, h - .04, 'DeskWood', zn=False, zp=False)
    a.bx('Reading_back', -w / 2 + .03, w / 2 - .03, d / 2 - .02, d / 2, .3, h - .04, 'DeskWood', zp=False, xn=False, xp=False)
    b = Mesh('cc', a.lod)
    b.keep = a.keep
    card_cabinet(b, None, .9, d - .06, h - .06)
    a.merge(b, (w / 2 - .5, .02, 0))
    with a.only(1):   # oppslått saksmappe, forstørrelsesglass, stempel
        a.bx('Open_folder', -.62, -.14, -.16, .14, h, h + .006, 'Manila', zn=False)
        a.bx('Open_folder_sheet', -.6, -.39, -.14, .12, h + .006, h + .009, 'Paper', zn=False)
        a.bx('Open_folder_sheet', -.37, -.16, -.13, .13, h + .006, h + .008, 'Paper', zn=False)
        a.lathe('Magnifier', (-.05, -.08, h), [(0, .04), (.008, .04)], 'Glass', 8)
        a.tube('Magnifier_handle', (-.02, -.1, h + .004), (.07, -.16, h + .004), .006, 'DarkWood', 4)
        a.bx('Stamp_pad', .2, .32, -.12, -.04, h, h + .02, 'DarkMetal', zn=False)
    with a.only(1):   # trinnkrakk under hylla
        a.bx('Step_stool', -w / 2 + .1, -w / 2 + .5, -.08, d / 2 - .04, 0, .24, 'ShelfMetal', zn=False)


def cartons(a, g, w, d, h=.7):
    a.bx('Carton', -w / 2, -.02, -d / 2 + .05, d / 2, 0, .34, 'Cardboard', zn=False)
    a.bx('Carton', .0, w / 2, -d / 2, d / 2 - .06, 0, .30, 'Cardboard', zn=False)
    a.bx('Carton', -w / 2 + .06, w / 2 - .14, -d / 2 + .08, d / 2 - .04, .34, h, 'Cardboard', zn=False)
    with a.only(1):
        a.bx('Carton_label', -w / 2 + .14, -w / 2 + .34, -d / 2 + .077, -d / 2 + .08, .44, .58, 'Paper', yp=False)
        a.bx('Carton_folders', -w / 2 + .09, w / 2 - .17, -d / 2 + .11, d / 2 - .07, h, h + .03, 'Cardboard', zn=False, zp='FolderTabs')


def exec_chair(a, g, w, d):
    swivel_chair(a, g, w, d, arms=True, mat='LeatherBrown', tall=True)


def office_chair(a, g, w, d):
    swivel_chair(a, g, w, d, arms=True)


# ====================== runde 2: heltegjenstander og utskiftede møbler (overstyrer funksjonene over) ======================
def coiled_cord(a, p0, p1, n=12, r=.012, mat='Bakelite', sag=.04):
    """Spiralledning som korte rørbiter i sikksakk med litt heng."""
    with a.only(0):
        prev = p0
        for i in range(1, n + 1):
            t = i / n
            q = (p0[0] + (p1[0] - p0[0]) * t + (r if i % 2 else -r) * (i < n), p0[1] + (p1[1] - p0[1]) * t,
                 p0[2] + (p1[2] - p0[2]) * t - sag * math.sin(math.pi * t) + (r * .6 if i % 2 else -r * .6) * (i < n))
            a.tube('Coiled_cord', prev, q, .004, mat, 4, caps=False)
            prev = q


def coat(a, c, w=.38, h=.85, mat='CoatCloth', t=.11, along='x'):
    """Jakke på knagg: kropp, skuldre og ermer. c = knaggen (øverst midt), along = aksen bredden går langs."""
    def rb(tag, off, wd, ht, zc):
        size = (wd, t, ht) if along == 'x' else (t, wd, ht)
        p = (c[0] + off, c[1], zc) if along == 'x' else (c[0], c[1] + off, zc)
        a.rounded_box(tag, p, size, .035, mat, 2)
    rb('Coat_body', 0, w, h - .12, c[2] - .12 - (h - .12) / 2)
    rb('Coat_shoulders', 0, w * .78, .13, c[2] - .065)
    with a.only(1):
        for s in (-1, 1):
            rb('Coat_sleeve', s * (w / 2 + .03), .10, h * .6, c[2] - .10 - h * .3)


def plant(a, g, w, d):
    """Svigermors tunge i leirpotte: stive, brettede blad i ulik høyde."""
    n = seg(a.lod, 10)
    a.lathe('Plant_pot', (0, 0, 0), [(0, .12), (.26, .17), (.28, .18)], 'Terracotta', n)
    with a.only(1):
        a.lathe('Plant_soil', (0, 0, .25), [(0, .16), (.004, .16)], 'DarkWood', 8)
        rng = random.Random(8)
        for k in range(16):
            ang = k * 2.4
            dx, dy = math.cos(ang), math.sin(ang)
            px, py = -dy, dx
            L, lean, wd, r0 = rng.uniform(.35, .85), rng.uniform(.03, .22), rng.uniform(.028, .045), rng.uniform(.02, .09)
            b0 = (dx * r0, dy * r0, .25)
            m0 = (dx * (r0 + lean * .45), dy * (r0 + lean * .45), .25 + L * .55)
            tp = (dx * (r0 + lean), dy * (r0 + lean), .25 + L)
            fold = .012
            for s in (-1, 1):
                e0 = (b0[0] + s * px * wd * .6 + dx * fold, b0[1] + s * py * wd * .6 + dy * fold, b0[2])
                e1 = (m0[0] + s * px * wd + dx * fold, m0[1] + s * py * wd + dy * fold, m0[2])
                a.quad('Plant_leaf', [b0, e0, e1, m0], 'Leaf', two=True)
                a.quad('Plant_leaf', [m0, e1, tp], 'Leaf', two=True)


def wc_sink(a, g, w, d):
    a.rounded_box('WC_basin', (0, .0, .8), (w, d, .14), .07, 'Porcelain', 2)
    with a.only(1):
        a.bx('WC_basin_bowl', -w / 2 + .07, w / 2 - .07, -d / 2 + .06, d / 2 - .1, .8705, .871, 'CreamEnamel', zn=False, xn=False, xp=False, yn=False, yp=False)
        a.tube('WC_trap', (0, .05, .73), (0, d / 2, .55), .02, 'Metal', 6)
        for s in (-1, 1):
            a.lathe('WC_tap', (s * .09, d / 2 - .06, .87), [(0, .015), (.04, .012), (.045, .025), (.055, .025)], 'Metal', 6)
        a.tube('WC_spout', (0, d / 2 - .06, .87), (0, d / 2 - .14, .93), .01, 'Metal', 6)
        # speil 105-165 cm og papirhåndkleautomat i 120 cm, begge flatt mot veggen
        a.bx('WC_mirror_frame', -.23, .23, d / 2 - .012, d / 2, 1.05, 1.65, 'Metal', yp=False)
        a.quad('WC_mirror', [(-.21, d / 2 - .0125, 1.07), (.21, d / 2 - .0125, 1.07), (.21, d / 2 - .0125, 1.63), (-.21, d / 2 - .0125, 1.63)], 'Mirror')
        a.bx('WC_shelf', -.23, .23, d / 2 - .09, d / 2, 1.01, 1.025, 'Metal')
        a.bx('WC_towel_dispenser', -w / 2 - .42, -w / 2 - .14, d / 2 - .11, d / 2, 1.20, 1.56, 'CreamEnamel', yp=False)
        a.bx('WC_towel_tongue', -w / 2 - .38, -w / 2 - .18, d / 2 - .09, d / 2 - .03, 1.13, 1.20, 'Paper', yp=False)
        a.lathe('WC_soap', (.16, d / 2 - .05, 1.025), [(0, .025), (.07, .025), (.09, .012)], 'Ivory', 6)


def keyphone(a, g, x, y, z):
    """Flerlinjet nøkkelapparat: kileformet kropp, seks lysende linjetaster, tallskive, rør med spiralledning."""
    a.prism('Keyphone_body', [(y - .13, z), (y - .13, z + .035), (y + .11, z + .10), (y + .11, z)], x - .13, x + .13, 'Bakelite', 'x')
    sl_ = lambda t, lift=0.0: (y - .13 + .24 * t - .26 * lift, z + .035 + .065 * t + .96 * lift)   # noqa: E731
    with a.only(1):
        for k in range(6):
            yy, zz = sl_(.12, .004)
            xx = x - .10 + k * .04
            a.cb('Keyphone_key_bezel', (xx, yy, zz), (.034, .03, .006), 'PanelGrey')
            g.cb('Keyphone_line_key', (xx, yy, zz + .005), (.026, .022, .008), 'PilotGlow' if k == 5 else 'LineLamp')
        yy, zz = sl_(.62, .0)
        a.lathe('Keyphone_dial', (x + .045, yy, zz), [(0, .048), (.008, .048), (.010, .02)], 'Ivory', seg(a.lod, 12), axis=unit((0, -.26, .96)))
        a.lathe('Keyphone_dial_hub', (x + .045, yy - .003, zz + .01), [(0, .018), (.004, .018)], 'Bakelite', 8, axis=unit((0, -.26, .96)))
        # røret ligger på tvers øverst til venstre
        a.bx('Keyphone_cradle', x - .125, x - .02, y + .03, y + .10, z + .09, z + .105, 'Bakelite')
        a.rounded_box('Keyphone_handset', (x - .072, y + .0, z + .125), (.045, .21, .03), .015, 'Bakelite', 2)
        for dy in (-.085, .085):
            a.lathe('Keyphone_cup', (x - .072, y + dy, z + .095), [(0, .027), (.022, .03)], 'Bakelite', 8)
    coiled_cord(a, (x - .072, y - .10, z + .10), (x - .15, y + .08, z + .02), 12, .011, sag=.05)


def desk_mic(a, x, y, z, toward=(0, -1)):
    """Bordmikrofon fra 1980-tallet: tung fot med bred talebryter, svanehals, 5 cm hode med gitter, spiralledning bakover."""
    n = seg(a.lod, 10)
    a.rounded_box('Mic_base', (x, y, z + .016), (.115, .15, .032), .02, 'ConsoleGrey', 2)
    with a.only(1):
        a.bx('Mic_talk_bar', x - .045, x + .045, y - .068, y - .03, z + .032, z + .044, 'PanelGrey')
        a.bx('Mic_lock_tab', x + .02, x + .045, y - .02, y - .0, z + .032, z + .04, 'LabelRed')
        pts = [(x, y + .04, z + .032), (x, y + .045, z + .12), (x, y + .02, z + .19), (x, y - .03, z + .235)]
        for p, q in zip(pts, pts[1:]):
            a.tube('Mic_gooseneck', p, q, .0065, 'Metal', 6, caps=False)
    aim = unit((0, -.75, .5))
    hp = (x, y - .03, z + .235)
    a.lathe('Mic_head', add(hp, mul(aim, -.02)), [(0, .014), (.02, .022), (.03, .026), (.075, .026), (.085, .018)], 'DarkMetal', n, axis=aim)
    with a.only(1):
        a.lathe('Mic_grille', add(hp, mul(aim, .012)), [(0, .0268), (.05, .0268)], 'Aluminium', n, axis=aim, caps=False)
    coiled_cord(a, (x, y + .075, z + .015), (x + .1, y + .34, z + .01), 10, .01, sag=.0)


def rolodex(a, x, y, z):
    with a.only(1):
        a.bx('Rolodex_base', x - .075, x + .075, y - .06, y + .06, z, z + .012, 'PanelBlack', zn=False)
        for s in (-1, 1):
            a.lathe('Rolodex_wheel', (x + s * .07, y, z + .075), [(0, .062), (.006, .062)], 'PanelBlack', seg(a.lod, 12), axis=(s, 0, 0))
        a.lathe('Rolodex_knob', (x + .076, y, z + .075), [(0, .02), (.018, .018)], 'Bakelite', 8, axis=(1, 0, 0))
    with a.only(0):
        for k in range(12):
            ang = math.radians(-20 + k * 20)
            r0, r1 = .02, .058
            a.quad('Rolodex_card', [(x - .062, y + r0 * math.cos(ang), z + .075 + r0 * math.sin(ang)), (x + .062, y + r0 * math.cos(ang), z + .075 + r0 * math.sin(ang)),
                                    (x + .062, y + r1 * math.cos(ang), z + .075 + r1 * math.sin(ang)), (x - .062, y + r1 * math.cos(ang), z + .075 + r1 * math.sin(ang))],
                   'Paper' if k % 3 else 'Ivory', two=True)


def clipboard(a, x, y, z, tilt=0.0):
    a.bx('Clipboard', x - .115, x + .115, y - .16, y + .16, z, z + .006, 'DarkWood', zn=False)
    with a.only(1):
        a.bx('Clipboard_sheet', x - .105, x + .105, y - .15, y + .13, z + .006, z + .010, 'Paper', zn=False)
        a.bx('Clipboard_clip', x - .05, x + .05, y + .12, y + .16, z + .010, z + .022, 'Metal')
    with a.only(0):
        for k in range(10):
            yy = y + .10 - k * .024
            a.bx('Clipboard_line', x - .09, x + (.08 if k % 3 else .03), yy, yy + .003, z + .0101, z + .0104, 'Bakelite', zn=False, xn=False, xp=False, yn=False, yp=False)
        a.tube('Clipboard_pen', (x + .13, y - .1, z + .005), (x + .16, y + .03, z + .005), .004, 'Bakelite', 4)


def dispatch_desk(a, g, w, d, h=.78):
    """Sambandsbordet med konsollen som heltegjenstand: 90 x 45 cm, to skrå flater (25 og 40 cm), lysende velgertaster,
    volumknott per kanal, VU-instrumenter, høyttaler; bordmikrofon, nøkkelapparat, loggklippebrett, rolodex, fotbryter, hodesett."""
    T = h
    f, bk = -d / 2, d / 2
    a.bx('Dispatch_top', -w / 2, w / 2, f, bk, T - .04, T, 'Laminate')
    for s in (-1, 1):
        x0, x1 = (-w / 2 + .02, -.55) if s < 0 else (.55, w / 2 - .02)
        a.bx('Dispatch_pedestal', x0, x1, f + .05, bk - .02, .08, T - .04, 'ConsoleGrey', zp=False)
        a.bx('Dispatch_kick', x0 + .02, x1 - .02, f + .08, bk - .04, 0, .08, 'DarkMetal', zn=False, zp=False)
        with a.only(1):
            if s < 0:
                for k in range(3):
                    z = .11 + k * .205
                    a.bx('Dispatch_drawer', x0 + .015, x1 - .015, f + .035, f + .05, z, z + .19, 'ConsoleGrey', yp=False)
                    a.bx('Dispatch_drawer_pull', (x0 + x1) / 2 - .06, (x0 + x1) / 2 + .06, f + .02, f + .035, z + .09, z + .11, 'Metal', yp=False)
            else:
                a.bx('Dispatch_equipment_door', x0 + .015, x1 - .015, f + .035, f + .05, .11, T - .07, 'ConsoleGrey', yp=False)
                for k in range(8):
                    z = .2 + k * .035
                    a.bx('Dispatch_vent_slot', x0 + .08, x1 - .08, f + .032, f + .035, z, z + .014, 'DarkMetal', yp=False)
                g.cb('Dispatch_power_pilot', (x1 - .08, f + .03, T - .12), (.022, .012, .022), 'PilotGreen')
    a.bx('Dispatch_modesty', -.55, .55, bk - .04, bk - .02, 0, T - .04, 'ConsoleGrey', zp=False, xn=False, xp=False)
    with a.only(1):
        a.bx('Dispatch_top_edge', -w / 2 - .004, w / 2 + .004, f - .004, bk, T - .034, T - .006, 'Metal', zn=False, zp=False, yp=False)
    # ---- konsollen
    cx0, cx1 = -.12, .78
    yb = bk - .03
    yf = yb - .45
    A, B, C = (yf, T + .07), (yf + .24, T + .25), (yf + .33, T + .40)
    a.prism('Console_body', [(yf, T), A, B, C, (yb, T + .40), (yb, T)], cx0, cx1, 'ConsoleGrey', 'x')
    for xx in (cx0 - .016, cx1):
        a.prism('Console_cheek', [(yf - .01, T), (yf - .01, T + .08), (yf + .235, T + .265), (yf + .325, T + .415), (yb + .005, T + .415), (yb + .005, T)], xx, xx + .016, 'DarkWood', 'x')

    def deck(P0, P1):
        vy, vz = P1[0] - P0[0], P1[1] - P0[1]
        L = math.hypot(vy, vz)
        nrm = (0.0, -vz / L, vy / L)

        def pt(x, t, lift=0.0):
            return (x, P0[0] + vy * t + nrm[1] * lift, P0[1] + vz * t + nrm[2] * lift)
        return pt, nrm
    lo, nl = deck(A, B)
    up, nu = deck(B, C)

    def q(pt, tag, xa, xb, ta, tb, mat, m=a, uv=None, lift=.0015):
        m.quad(tag, [pt(xa, ta, lift), pt(xb, ta, lift), pt(xb, tb, lift), pt(xa, tb, lift)], mat, uv)
    q(lo, 'Console_deck_plate', cx0 + .015, cx1 - .015, .04, .97, 'PanelBlack')
    q(up, 'Console_meter_plate', cx0 + .015, cx1 - .015, .05, .95, 'PanelBlack')
    n = seg(a.lod, 8)
    nch = 8
    for i in range(nch):
        xx = cx0 + .075 + i * .095
        cap = 'PilotGlow' if i == 0 else 'PilotGreen' if i in (2, 5) else 'LineLamp'
        with a.only(1):
            a.cb('Console_key_bezel', lo(xx, .78, .004), (.05, .05, .012), 'PanelGrey')
            a.lathe('Console_volume_knob', lo(xx, .44), [(0, .016), (.014, .0145), (.019, .009)], 'Bakelite', n, axis=nl)
        g.cb('Console_select_key', lo(xx, .78, .011), (.036, .036, .008), cap)
        with a.only(0):
            a.cb('Console_knob_pointer', lo(xx, .47, .0195), (.003, .012, .002), 'Ivory')
            q(lo, 'Console_channel_label', xx - .03, xx + .03, .585, .64, 'Ivory', lift=.002)
            a.cb('Console_mute_toggle', lo(xx, .26, .008), (.007, .010, .018), 'Metal')
    with a.only(1):
        a.cb('Console_transmit_bar', lo((cx0 + cx1) / 2, .10, .006), (.34, .035, .014), 'LabelRed')
        q(lo, 'Console_legend', cx0 + .03, cx1 - .03, .17, .19, 'Ivory', lift=.002)
    # øvre flate: to VU-instrumenter, klokke, høyttaler og kontrollamper
    for i in range(2):
        xa = cx0 + .05 + i * .19
        q(up, 'Console_VU', xa, xa + .16, .25, .85, 'MeterGlow', g, UV1, .003)
        with a.only(1):
            for (u0, u1, t0, t1) in ((xa - .008, xa + .168, .19, .25), (xa - .008, xa + .168, .85, .91), (xa - .008, xa, .25, .85), (xa + .16, xa + .168, .25, .85)):
                q(up, 'Console_VU_bezel', u0, u1, t0, t1, 'PanelGrey', lift=.004)
    with a.only(1):
        a.lathe('Console_clock', up(cx0 + .50, .55, .002), [(0, .05), (.006, .05)], 'ClockFace', seg(a.lod, 12), axis=nu)
        a.lathe('Console_clock_rim', up(cx0 + .50, .55, .002), [(0, .056), (.01, .056), (.01, .05)], 'Metal', seg(a.lod, 12), axis=nu, caps=False)
    q(up, 'Console_speaker', cx1 - .30, cx1 - .05, .15, .9, 'GrilleCloth', lift=.003)
    with a.only(0):
        for k in range(6):
            tt = .2 + k * .13
            q(up, 'Console_speaker_bar', cx1 - .30, cx1 - .05, tt, tt + .025, 'PanelGrey', lift=.0045)
    for i, mat in enumerate(('PilotGreen', 'PilotGlow')):
        g.cb('Console_status_lamp', up(cx0 + .435 + i * .13, .14, .006), (.016, .012, .016), mat)
    with a.only(1):   # skilt, håndtak og kabler ut bak
        a.bx('Console_nameplate', cx0 + .3, cx0 + .6, yf - .002, yf, T + .02, T + .05, 'Aluminium', yp=False)
        for k in range(3):
            a.tube('Console_cable', (cx0 + .2 + k * .2, yb, T + .1), (cx0 + .2 + k * .2, yb + .02, T - .5), .008, 'Bakelite', 4, caps=False)
    # skanner oppå konsollen
    a.bx('Scanner', cx0 + .40, cx0 + .76, yb - .22, yb - .02, T + .40, T + .49, 'PanelBlack')
    g.quad('Scanner_dial', [(cx0 + .42, yb - .222, T + .425), (cx0 + .62, yb - .222, T + .425), (cx0 + .62, yb - .222, T + .475), (cx0 + .42, yb - .222, T + .475)], 'MeterGlow',
           [(.15, .35), (.85, .35), (.85, .6), (.15, .6)])
    with a.only(1):
        a.lathe('Scanner_knob', (cx0 + .70, yb - .22, T + .445), [(0, .018), (.014, .016), (.018, .008)], 'Bakelite', n, axis=(0, -1, 0))
        a.tube('Scanner_antenna', (cx0 + .74, yb - .05, T + .49), (cx0 + .82, yb - .03, T + .99), .003, 'Metal', 4)
    # hodesett på krok på konsollens venstre vange
    hx = cx0 - .03
    with a.only(1):
        a.tube('Headset_hook', (cx0 - .016, yb - .15, T + .36), (hx - .03, yb - .15, T + .37), .006, 'Metal', 5)
        arc = [(hx - .02, yb - .15 + .085 * math.cos(math.radians(t_)), T + .29 + .085 * math.sin(math.radians(t_))) for t_ in range(0, 181, 30)]
        for p_, q_ in zip(arc, arc[1:]):
            a.tube('Headset_band', p_, q_, .007, 'Bakelite', 5, caps=False)
        for p_ in (arc[0], arc[-1]):
            a.lathe('Headset_cup', (p_[0] - .02, p_[1], p_[2] - .04), [(0, .035), (.03, .04), (.04, .03)], 'Bakelite', 8, axis=(1, 0, 0))
        a.tube('Headset_boom', (arc[0][0], arc[0][1], arc[0][2] - .05), (arc[0][0], arc[0][1] - .09, arc[0][2] - .12), .004, 'Metal', 4)
    # fotbryter på gulvet i knehullet med kabel bakover
    a.prism('Footswitch', [(f + .40, 0), (f + .40, .02), (f + .58, .055), (f + .58, 0)], .12, .30, 'DarkMetal', 'x')
    with a.only(1):
        a.prism('Footswitch_tread', [(f + .41, .022), (f + .57, .057), (f + .57, .062), (f + .41, .027)], .13, .29, 'Rubber', 'x')
        a.tube('Footswitch_cable', (.21, f + .58, .01), (.4, bk - .06, .01), .006, 'Bakelite', 4, caps=False)
    # på bordet
    desk_mic(a, -.36, f + .26, T)
    keyphone(a, g, -1.05, bk - .22, T)
    clipboard(a, -.78, f + .24, T)
    rolodex(a, .98, f + .40, T)
    with a.only(1):
        a.bx('Card_rack', w / 2 - .30, w / 2 - .06, f + .12, f + .30, T, T + .02, 'DarkWood', zn=False)
        for k in range(6):
            y = f + .135 + k * .028
            a.quad('Status_card', [(w / 2 - .28, y, T + .02), (w / 2 - .08, y, T + .02), (w / 2 - .08, y + .03, T + .14), (w / 2 - .28, y + .03, T + .14)], 'Manila' if k % 3 else 'Paper', two=True)
        a.bx('Ten_code_card', -.62, -.42, bk - .09, bk - .085, T, T + .16, 'Ivory')
    rng = random.Random(10)
    papers(a, -.6, bk - .3, T, rng, 3)
    mug(a, -.12, f + .55, T)
    ashtray(a, -1.12, f + .2, T)
    with a.only(0):
        a.lathe('Pencil_cup', (.90, f + .6, T), [(0, .035), (.09, .035)], 'Metal', 8)
        for k in range(3):
            a.tube('Pencil', (.90 + k * .012 - .012, f + .6, T + .02), (.90 + k * .03 - .03, f + .6 + k * .01, T + .17), .0035, ('LabelRed', 'Brass', 'Bakelite')[k], 4)
        for k in range(4):
            a.tube('Cigarette_butt', (-1.12 + k * .012 - .02, f + .19, T + .022), (-1.10 + k * .012, f + .22, T + .026), .004, 'Ivory', 4)


def teletype(a, g, w, d):
    """Fjernskriver på sokkel: tastatur i fire rader, valse bak glassluke, papirrull bak, listepapir ned i trådkurv."""
    bx0, bx1 = -w / 2 + .02, w / 2 - .30
    xm = (bx0 + bx1) / 2
    a.bx('Teletype_pedestal', bx0 + .05, bx1 - .05, -d / 2 + .10, d / 2 - .04, .06, .62, 'TxEnamel', zp=False)
    a.bx('Teletype_pedestal_foot', bx0, bx1, -d / 2 + .06, d / 2, 0, .06, 'DarkMetal', zn=False)
    a.prism('Teletype_body', [(-d / 2 + .02, .62), (-d / 2 + .02, .70), (-d / 2 + .20, .80), (-d / 2 + .26, .96), (d / 2 - .02, .96), (d / 2 - .02, .62)], bx0, bx1, 'TxEnamel', 'x')
    with a.only(1):
        a.prism('Teletype_key_bed', [(-d / 2 + .03, .702), (-d / 2 + .19, .792), (-d / 2 + .19, .797), (-d / 2 + .03, .707)], bx0 + .06, bx1 - .06, 'Bakelite', 'x')
        a.tube('Teletype_platen', (bx0 + .06, -d / 2 + .33, .975), (bx1 - .06, -d / 2 + .33, .975), .028, 'Bakelite', 8)
        for s in (-1, 1):
            a.lathe('Teletype_platen_knob', ((bx0 + .06) if s < 0 else (bx1 - .06), -d / 2 + .33, .975), [(0, .034), (.02, .034)], 'Bakelite', 8, axis=(s, 0, 0))
        a.quad('Teletype_window', [(bx0 + .08, -d / 2 + .27, .962), (bx1 - .08, -d / 2 + .27, .962), (bx1 - .08, -d / 2 + .40, 1.03), (bx0 + .08, -d / 2 + .40, 1.03)], 'Glass', two=True)
        a.bx('Teletype_hood', bx0 + .04, bx1 - .04, -d / 2 + .40, d / 2 - .06, .96, 1.04, 'TxEnamel', zn=False)
        # papirrull på braketter bak, banen opp over valsen og ut foran
        a.tube('Teletype_paper_roll', (xm - .12, d / 2 - .12, 1.12), (xm + .12, d / 2 - .12, 1.12), .075, 'Paper', seg(a.lod, 12))
        for s in (-1, 1):
            a.bx('Teletype_roll_bracket', xm + s * .13 - .006, xm + s * .13 + .006, d / 2 - .14, d / 2 - .10, 1.04, 1.14, 'DarkMetal')
        pts = [(d / 2 - .19, 1.14), (-d / 2 + .36, 1.01), (-d / 2 + .30, 1.0), (-d / 2 + .22, 1.10), (-d / 2 + .12, 1.16)]
        for (ya, za), (yb_, zb) in zip(pts, pts[1:]):
            a.quad('Teletype_paper', [(xm - .108, ya, za), (xm + .108, ya, za), (xm + .108, yb_, zb), (xm - .108, yb_, zb)], 'Paper', two=True)
        a.bx('Teletype_nameplate', xm - .09, xm + .09, -d / 2 + .018, -d / 2 + .02, .64, .68, 'Aluminium', yp=False)
        a.bx('Teletype_copy_holder', bx0 + .02, bx0 + .05, -d / 2 + .30, d / 2 - .1, 1.04, 1.25, 'DarkMetal')
        # trådkurv med listepapir i sikksakk
        kx0, kx1 = bx1 + .03, w / 2 - .01
        for x0, x1, y0, y1 in ((kx0, kx1, -.16, -.15), (kx0, kx1, .19, .20), (kx0, kx0 + .01, -.16, .20), (kx1 - .01, kx1, -.16, .20)):
            a.bx('Wire_basket', x0, x1, y0, y1, 0, .34, 'DarkMetal', zn=False)
        for k in range(7):
            z0, z1 = .02 + k * .03, .02 + (k + 1) * .03
            ya, yb_ = (-.13, .17) if k % 2 else (.17, -.13)
            a.quad('Fanfold_paper', [(kx0 + .02, ya, z0), (kx1 - .02, ya, z0), (kx1 - .02, yb_, z1), (kx0 + .02, yb_, z1)], 'Paper', two=True)
        a.quad('Fanfold_paper', [(kx0 + .02, -.13, .23), (kx1 - .02, -.13, .23), (kx1 - .02, -.2, .66), (kx0 + .02, -.2, .66)], 'Paper', two=True)
    g.cb('Teletype_pilot', (bx1 - .06, -d / 2 + .018, .66), (.018, .012, .018), 'PilotGreen')
    with a.only(0):
        for r in range(4):
            tt = .12 + r * .24
            yy, zz = -d / 2 + .03 + .16 * tt, .707 + .09 * tt
            for k in range(11 - (r % 2)):
                xx = xm - .16 + (k + (.5 if r % 2 else 0)) * .032
                a.cyl('Teletype_key', (xx, yy, zz), .0105, .009, 'Ivory' if (k + r) % 5 else 'TxEnamel', 6)
        a.bx('Teletype_space_bar', xm - .1, xm + .1, -d / 2 + .028, -d / 2 + .045, .70, .712, 'Ivory')


def counter(a, g, w, d, h=1.08):
    """Skranke med hevet ekspedisjonshylle (32 cm over arbeidsplata), trådglasskjerm med taleåpning og luke, klokke, innskrivingsbrett i kjede."""
    f = -d / 2
    a.bx('Counter_front', -w / 2, w / 2, f, f + .04, .09, h - .04, 'WoodPanel')
    a.bx('Counter_plinth', -w / 2 + .02, w / 2 - .02, f + .03, f + .08, 0, .09, 'DarkWood', zn=False)
    a.bx('Counter_top', -w / 2 - .02, w / 2 + .02, f - .09, f + .30, h - .04, h, 'DeskWood')
    a.bx('Counter_work_top', -w / 2, w / 2, f + .04, d / 2, .72, .76, 'Laminate')
    a.bx('Counter_riser', -w / 2, w / 2, f + .26, f + .30, .76, h - .04, 'WoodPanel', zn=False, zp=False)
    for x in (-w / 2, w / 2 - .04):
        a.bx('Counter_end', x, x + .04, f + .04, d / 2, 0, .72, 'WoodPanel', zn=False)
    a.bx('Counter_pedestal', w / 2 - .80, w / 2 - .04, f + .04, d / 2 - .02, .08, .72, 'WoodPanel', zp=False)
    # trådglasskjerm på hylla: stolper, overligger, tre felt; midtfeltet har taleåpning og luke nederst
    ys = f + .10
    bays = 3
    bw = w / bays
    a.bx('Screen_top_rail', -w / 2, w / 2, ys - .025, ys + .025, 1.90, 1.95, 'DarkWood')
    for i in range(bays + 1):
        x = -w / 2 + i * bw
        x0, x1 = max(-w / 2, x - .025), min(w / 2, x + .025)
        a.bx('Screen_post', x0, x1, ys - .025, ys + .025, h, 1.90, 'DarkWood', zn=False, zp=False)
    for i in range(bays):
        x0, x1 = -w / 2 + i * bw + .025, -w / 2 + (i + 1) * bw - .025
        z0 = h + (.12 if i == 1 else .02)
        a.bx('Screen_bottom_rail', x0, x1, ys - .018, ys + .018, z0 - .02, z0, 'DarkWood', xn=False, xp=False)
        a.quad('Screen_wire_glass', [(x0, ys, z0), (x1, ys, z0), (x1, ys, 1.90), (x0, ys, 1.90)], 'WireGlass', UV1, two=True)
        if i == 1:
            xc = (x0 + x1) / 2
            with a.only(1):
                a.lathe('Screen_speak_through', (xc, ys - .012, 1.48), [(0, .07), (.006, .07), (.012, .055), (.024, .055)], 'Brass', seg(a.lod, 12), axis=(0, 1, 0))
                a.bx('Screen_tray', xc - .2, xc + .2, ys - .12, ys + .12, h, h + .012, 'Brass', zn=False)
                a.prism('Screen_sign', [(ys - .07, 1.955), (ys + .0, 1.955), (ys - .035, 2.05)], xc - .3, xc + .3, 'Ivory', 'x')
    with a.only(1):
        k = max(2, round(w / .55))
        for i in range(k + 1):
            x = -w / 2 + .03 + i * (w - .06) / k
            a.bx('Counter_batten', x - .022, x + .022, f - .012, f, .19, h - .06, 'DarkWood', yp=False)
        a.bx('Counter_kick_strip', -w / 2, w / 2, f - .004, f, .09, .19, 'Brass', yp=False)
        for k in range(3):
            z = .12 + k * .2
            a.bx('Counter_drawer', w / 2 - .78, w / 2 - .06, d / 2 - .02, d / 2 - .005, z, z + .18, 'WoodPanel', yn=False)
            a.bx('Counter_drawer_pull', w / 2 - .47, w / 2 - .37, d / 2 - .005, d / 2 + .012, z + .08, z + .1, 'Brass', yn=False)
        a.lathe('Counter_bell', (-.42, f - .02, h), [(0, .045), (.02, .04), (.035, .012)], 'Brass', 8)
        a.lathe('Counter_bell_button', (-.42, f - .02, h + .035), [(0, .008), (.012, .008)], 'Metal', 6)
        a.bx('Counter_tray', -1.2, -.88, f + .34, d / 2 - .02, .76, .80, 'Metal', zn=False)
        a.bx('Counter_tray_paper', -1.19, -.89, f + .35, d / 2 - .03, .80, .815, 'Paper', zn=False)
        a.quad('Counter_wear', [(-.6, f - .085, h + .0012), (.6, f - .085, h + .0012), (.6, f + .09, h + .0012), (-.6, f + .09, h + .0012)], 'Scuff', [(.1, .3), (.9, .3), (.9, .7), (.1, .7)])
    # innskrivingsbrett med penn i kjede
    b = Mesh('cb', a.lod)
    b.keep = a.keep
    clipboard(b, 0, 0, 0)
    a.merge(b, (.42, f + .0, h), -.2)
    with a.only(0):
        a.tube('Counter_pen_chain', (.3, f - .06, h + .004), (.14, f + .06, h + .004), .0015, 'Metal', 3, caps=False)
        a.cyl('Counter_chain_eye', (.14, f + .06, h), .006, .008, 'Brass', 5)
    phone(a, w / 2 - 1.15, f + .46, .76, big=True)
    rng = random.Random(4)
    papers(a, -.5, f + .46, .76, rng, 3)
    papers(a, .5, f + .47, .76, rng, 2, 'Manila')
    mug(a, .1, f + .48, .76)
    ashtray(a, -w / 2 + .5, f - .0, h)


def gate(a, g, w, d, h=.92):
    """Svingport i to like halvblad, stående åpne mot publikumssiden, med hengselstolper og skåte (1,34 m fritt mellom bladene)."""
    for s in (-1, 1):
        x = s * (w / 2 - .018)
        a.bx('Gate_post', s * (w / 2 + .045) - .04, s * (w / 2 + .045) + .04, -.04, .04, 0, h + .12, 'DarkWood', zn=False)
        a.bx('Gate_post_cap', s * (w / 2 + .045) - .05, s * (w / 2 + .045) + .05, -.05, .05, h + .12, h + .145, 'DarkWood')
        a.bx('Gate_leaf', x - .016, x + .016, -.70, -.04, .16, h - .04, 'WoodPanel')
        a.bx('Gate_leaf_rail', x - .022, x + .022, -.71, -.03, h - .04, h, 'DarkWood')
        with a.only(1):
            a.bx('Gate_kick', x - .019, x + .019, -.69, -.05, .16, .30, 'Brass', zn=False, zp=False, yn=False, yp=False)
            for z in (.3, .74):
                a.cyl('Gate_hinge', (s * (w / 2 - .004), -.02, z), .011, .09, 'Brass', 6)
            a.bx('Gate_latch_plate', x - .02, x + .02, -.69, -.60, h - .16, h - .10, 'Brass')
            if s > 0:
                a.tube('Gate_latch_bolt', (x - .022, -.70, h - .13), (x - .022, -.60, h - .13), .006, 'Metal', 5)
                a.lathe('Gate_latch_knob', (x - .022, -.63, h - .13), [(0, .006), (.02, .01)], 'Brass', 6, axis=(-1, 0, 0))


def notice_board(a, g, w, d, z0=1.10, h=2.20):
    y0, y1 = -d / 2, d / 2
    a.bx('Board_cork', -w / 2 + .04, w / 2 - .04, y0 + .02, y1, z0 + .04, h - .14, 'Cork', yp=False)
    for x0, x1, za, zb in ((-w / 2, w / 2, z0, z0 + .04), (-w / 2, w / 2, h - .14, h - .11), (-w / 2, -w / 2 + .04, z0 + .04, h - .14), (w / 2 - .04, w / 2, z0 + .04, h - .14)):
        a.bx('Board_frame', x0, x1, y0, y1, za, zb, 'DarkWood', yp=False)
    a.bx('Board_header', -w / 2, w / 2, y0 + .006, y1, h - .11, h, 'ClockFace', yp=False)
    y = y0 + .0185
    rng = random.Random(1986)

    def sheet(x, z, sw, sh, mat, cell, k):
        yy = y - k * .0007
        tl = rng.uniform(-.015, .015)
        ps = [(x, yy, z + tl), (x + sw, yy, z - tl), (x + sw, yy, z + sh - tl), (x, yy, z + sh + tl)]
        cellq(a, 'Board_sheet', ps, mat, cell)
        with a.only(0):   # stift øverst og et hjørne som krøller seg ut fra tavla
            a.cb('Board_pin', (x + sw / 2, yy - .004, z + sh - .02), (.01, .008, .01), rng.choice(['LabelRed', 'Brass', 'Ivory']))
            c = (x + sw, yy, z - tl) if k % 2 else (x, yy, z + tl)
            sx = -1 if k % 2 else 1
            a.quad('Board_curl', [c, (c[0] + sx * .05, c[1] - .002, c[2]), (c[0] + sx * .012, c[1] - .022, c[2] + .014), (c[0], c[1] - .002, c[2] + .05)], 'Paper', two=True)
    top = z0 + .50
    for k, (x, cell) in enumerate(((-w / 2 + .08, 0), (-w / 2 + .46, 1), (-w / 2 + .84, 2), (-w / 2 + 1.22, 3))):
        sheet(x, top + rng.uniform(-.03, .03), .34, .40, 'Wanted', cell, k)
    xs = -w / 2 + .07
    k = 4
    while xs < w / 2 - .3:
        sw = rng.uniform(.20, .30)
        sheet(xs, z0 + .07 + rng.uniform(0, .06), sw, sw * rng.uniform(1.0, 1.25), 'Notices', k % 4, k)
        xs += sw + rng.uniform(.01, .06)
        k += 1
    with a.only(1):
        cellq(a, 'Board_calendar', [(w / 2 - .27, y - .009, z0 + .06), (w / 2 - .07, y - .009, z0 + .06), (w / 2 - .07, y - .009, z0 + .32), (w / 2 - .27, y - .009, z0 + .32)], 'Prints', 3)


def hold_bench(a, g, w, d, h=.46):
    """Holdebenk i stål: flatstål-lameller på vinkelramme, boltet til gulvet; sveisede D-ringer på en stålskinne i veggen, høydemål bak.
    Kontoret har ingen celler (spesifikasjonen)."""
    for k in range(5):
        y = -d / 2 + .01 + k * .085
        a.bx('Hold_bench_slat', -w / 2, w / 2, y, y + .065, h - .012, h, 'CabinetGrey')
    for sx in (-1, 0, 1):
        x = sx * (w / 2 - .10)
        a.bx('Hold_bench_frame', x - .02, x + .02, -d / 2 + .01, d / 2 - .04, h - .052, h - .012, 'CabinetGrey')
        for yy in (-d / 2 + .03, d / 2 - .08):
            a.bx('Hold_bench_leg', x - .02, x + .02, yy, yy + .04, .008, h - .052, 'CabinetGrey', zn=False, zp=False)
            with a.only(1):
                a.bx('Hold_bench_foot_plate', x - .06, x + .06, yy - .03, yy + .07, 0, .008, 'DarkMetal', zn=False)
                for bx_ in (-.04, .04):
                    a.cyl('Hold_bench_anchor_bolt', (x + bx_, yy + .02, .008), .008, .008, 'Metal', 6)
    a.bx('Hold_bench_wall_rail', -w / 2 + .05, w / 2 - .05, d / 2 - .012, d / 2, .70, .78, 'CabinetGrey', yp=False)
    with a.only(1):
        for x in (-w / 2 + .35, 0, w / 2 - .35):
            a.bx('D_ring_weld', x - .03, x + .03, d / 2 - .02, d / 2 - .012, .715, .765, 'DarkMetal', yp=False)
            a.torus('D_ring', (x, d / 2 - .03, .70), .032, .006, 'Metal', 10, 4, axis=(0, 1, 0))
        a.torus('Cuff', (.03, d / 2 - .045, .655), .034, .004, 'Metal', 10, 4, axis=(1, 0, 0))
        a.torus('Cuff', (.03, d / 2 - .06, .59), .034, .004, 'Metal', 10, 4, axis=(0, 1, 0))
        a.quad('Bench_wear', [(-w / 2 + .2, -d / 2, h + .0012), (w / 2 - .2, -d / 2, h + .0012), (w / 2 - .2, d / 2 - .06, h + .0012), (-w / 2 + .2, d / 2 - .06, h + .0012)], 'Scuff', [(0, .3), (1, .3), (1, .7), (0, .7)])
        for k in range(11):   # høydemål på veggen ved benkens østre ende
            z = 1.1 + k * .1
            a.bx('Height_mark', w / 2 + .14, w / 2 + (.34 if k % 5 == 0 else .26), d / 2 - .002, d / 2, z, z + .008, 'Bakelite', yp=False)
        a.bx('Height_chart', w / 2 + .12, w / 2 + .36, d / 2 - .001, d / 2, 1.05, 2.15, 'Ivory', yp=False)


def gun_cabinet2(a, g, w, d, h=1.9):
    gun_cabinet(a, g, w, d, h)
    f = -d / 2
    with a.only(1):   # kjetting på tvers gjennom to øyebolter, hengelås i midten
        for s in (-1, 1):
            a.torus('Gun_chain_eye', (s * (w / 2 - .06), f + .015, 1.32), .02, .005, 'Metal', 8, 4, axis=(0, 1, 0))
    coiled_cord(a, (-w / 2 + .06, f + .008, 1.32), (-.02, f - .004, 1.22), 12, .012, 'Metal', sag=.03)
    coiled_cord(a, (.02, f - .004, 1.22), (w / 2 - .06, f + .008, 1.32), 12, .012, 'Metal', sag=.03)


def sheriff_desk2(a, g, w, d, h=.78):
    sheriff_desk(a, g, w, d, h)
    with a.only(1):   # lader med håndapparat på bordhjørnet
        a.bx('Desk_charger', -w / 2 + .08, -w / 2 + .20, d / 2 - .24, d / 2 - .10, h, h + .05, 'PanelBlack', zn=False)
        a.bx('Desk_handheld', -w / 2 + .108, -w / 2 + .172, d / 2 - .20, d / 2 - .155, h + .05, h + .24, 'PanelGrey')
        a.tube('Desk_handheld_antenna', (-w / 2 + .125, d / 2 - .178, h + .24), (-w / 2 + .125, d / 2 - .178, h + .40), .005, 'Bakelite', 4)
    g.cb('Desk_charger_pilot', (-w / 2 + .14, d / 2 - .242, h + .025), (.012, .008, .012), 'PilotGlow')


def cabinet_island(a, g, w, d, h=2.0, open_idx=3, open_row=1):
    """Skapøy A: fem firskuffers arkivskap i stål (54 x 71 x 132 cm) med etikettholdere og nedfelte grep, én skuff halvt åpen med
    Reyes-mappa halvt oppe; tett stålrygg til 2,0 m og esker oppå skapene. Fronten vender mot midtgangen."""
    n = max(1, round(w / .54))
    cw = w / n
    f, cd, ch = -d / 2, .71, 1.32
    dh = (ch - .10) / 4
    for i in range(n):
        x0, x1 = -w / 2 + i * cw + .004, -w / 2 + (i + 1) * cw - .004
        xm = (x0 + x1) / 2
        a.bx('File_cabinet', x0, x1, f + .02, f + cd, 0, ch, 'CabinetGrey', zn=False)
        for r in range(4):
            z0, z1 = .06 + r * dh + .006, .06 + (r + 1) * dh - .006
            out = .34 if (i == open_idx and r == open_row) else 0.0
            yf = f - out
            a.bx('File_drawer_front', x0 + .01, x1 - .01, yf, yf + .02, z0, z1, 'CabinetGrey', **({} if out else {'yp': False}))
            with a.only(1):   # nedfelt grep, etikettholder med kort, tommelsperre
                a.bx('File_pull_recess', xm - .07, xm + .07, yf - .002, yf, z1 - .085, z1 - .045, 'PanelBlack', yp=False)
                a.bx('File_pull_lip', xm - .075, xm + .075, yf - .012, yf, z1 - .045, z1 - .037, 'Metal', yp=False)
                a.bx('File_label_holder', xm - .055, xm + .055, yf - .004, yf, z0 + .09, z0 + .145, 'Metal', yp=False)
                a.bx('File_label_card', xm - .048, xm + .048, yf - .005, yf - .004, z0 + .097, z0 + .138, 'Paper' if (i + r) % 4 else 'Manila', yp=False)
            with a.only(0):
                a.bx('File_thumb_latch', x1 - .05, x1 - .03, yf - .008, yf, z1 - .08, z1 - .05, 'Metal', yp=False)
            if out:
                a.bx('File_drawer_box', x0 + .025, x1 - .025, yf + .02, f + .04, z0 + .02, z0 + .03, 'CabinetGrey')
                for xs in (x0 + .025, x1 - .037):
                    a.bx('File_drawer_side', xs, xs + .012, yf + .02, f + .04, z0 + .03, z1 - .03, 'CabinetGrey')
                a.bx('File_drawer_folders', x0 + .04, x1 - .04, yf + .03, f + .03, z0 + .03, z1 - .045, 'Manila', zn=False, zp='FolderTabs')
                with a.only(1):
                    a.bx('Reyes_folder', xm - .15, xm + .15, yf + .12, yf + .132, z0 + .08, z1 + .11, 'Manila')
                    a.bx('Reyes_folder_tab', xm + .02, xm + .13, yf + .119, yf + .133, z1 + .11, z1 + .13, 'LabelRed')
                    a.bx('Reyes_folder_sheet', xm - .14, xm + .13, yf + .112, yf + .12, z0 + .10, z1 + .09, 'Paper')
        with a.only(0):
            a.cyl('File_lock', (x1 - .05, f + .02, ch - .04), .009, .008, 'Metal', 6, axis=(0, -1, 0))
    a.bx('Island_back', -w / 2, w / 2, f + cd, d / 2, 0, h, 'ShelfMetal', zn=False)
    for s in (-1, 1):
        a.bx('Island_end', s * w / 2 - (.012 if s > 0 else 0), s * w / 2 + (.012 if s < 0 else 0), f + .30, d / 2, ch, h, 'ShelfMetal')
    a.bx('Island_top_shelf', -w / 2, w / 2, f + .30, d / 2, h - .02, h, 'ShelfMetal')
    rng = random.Random(21)
    x = -w / 2 + .05
    with a.only(1):
        while x < w / 2 - .35:   # esker og permer oppå skapene, foran stålryggen
            bw_ = rng.uniform(.30, .46)
            if rng.random() < .3:
                a.bx('Island_binders', x, x + bw_, f + cd - .30, f + cd - .01, ch, ch + .31, 'Cardboard', zn=False, yn='BinderSpines')
            else:
                bh = rng.uniform(.22, .32)
                a.bx('Island_carton', x, x + bw_, f + cd - rng.uniform(.34, .42), f + cd - .01, ch, ch + bh, 'Cardboard', zn=False)
                a.bx('Island_carton_label', x + .06, x + .2, f + cd - .425, f + cd - .42, ch + bh * .3, ch + bh * .7, 'Paper', yp=False)
            x += bw_ + rng.uniform(.02, .1)
        for i in range(1, n):   # falser i stålryggen mot vestre gang, et par teipede lapper
            xx = -w / 2 + i * cw
            a.bx('Island_back_seam', xx - .004, xx + .004, d / 2, d / 2 + .002, .02, h - .02, 'DarkMetal', yn=False)
        cellq(a, 'Island_back_note', [(.5, d / 2 + .0025, 1.35), (.24, d / 2 + .0025, 1.35), (.24, d / 2 + .0025, 1.66), (.5, d / 2 + .0025, 1.66)], 'Notices', 1)
        cellq(a, 'Island_back_note', [(-.6, d / 2 + .0025, 1.42), (-.84, d / 2 + .0025, 1.42), (-.84, d / 2 + .0025, 1.70), (-.6, d / 2 + .0025, 1.70)], 'Prints', 2)
    a.bx('Island_kick', -w / 2, w / 2, f + .03, d / 2 - .02, 0, .0, 'DarkMetal')


def evidence_shelf(a, g, w, d, h=2.1):
    """Bevishyller: stålreol med snorbundne bevisesker, røde merkelapper og papirposer."""
    shelf_unit(a, g, w, d, h, shelves=5, content='Cardboard', seed=86, mat='ShelfMetal', bay=.975, fill=0.0)
    rng = random.Random(4)
    step = (h - .1) / 5
    for k in range(5):
        z = .06 + k * step + .02
        x = -w / 2 + .05
        while x < w / 2 - .3:
            if rng.random() < .14:
                x += rng.uniform(.2, .4)
                continue
            bw_, bh, bd = rng.uniform(.26, .42), rng.uniform(.16, min(.30, step - .08)), rng.uniform(.26, d - .06)
            y0 = -d / 2 + rng.uniform(.01, .04)
            if rng.random() < .2:
                a.bx('Evidence_bag', x, x + bw_ * .7, y0, y0 + bd * .7, z, z + bh * 1.1, 'Manila', zn=False)
            else:
                a.bx('Evidence_box', x, x + bw_, y0, y0 + bd, z, z + bh, 'Cardboard', zn=False)
                with a.only(1):
                    a.bx('Evidence_box_lid', x - .004, x + bw_ + .004, y0 - .004, y0 + bd + .004, z + bh - .05, z + bh + .004, 'Manila')
                with a.only(0):
                    xs = x + bw_ * rng.uniform(.35, .65)
                    a.bx('Evidence_string', xs - .003, xs + .003, y0 - .006, y0 - .004, z, z + bh + .004, 'Bakelite', yp=False)
                    a.bx('Evidence_string', x - .004, x + bw_ + .004, y0 - .006, y0 - .004, z + bh * .45, z + bh * .45 + .006, 'Bakelite', yp=False)
                    a.bx('Evidence_tag', xs + .01, xs + .065, y0 - .008, y0 - .006, z + bh * .45 - .075, z + bh * .45, 'LabelRed' if rng.random() < .7 else 'Paper', yp=False)
            x += bw_ + rng.uniform(.02, .12)


def plot_table(a, g, w, d, h=.95):
    """Kartbord i ståhøyde: fylkeskartet under glass, linjal og fettstifter, permer på hylla under."""
    a.bx('Plot_table_top', -w / 2, w / 2, -d / 2, d / 2, h - .04, h, 'DeskWood')
    n = seg(a.lod, 6)
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.cb('Plot_table_leg', (sx * (w / 2 - .05), sy * (d / 2 - .05), (h - .04) / 2), (.045, .045, h - .04), 'CabinetGrey')
    a.bx('Plot_table_shelf', -w / 2 + .05, w / 2 - .05, -d / 2 + .05, d / 2 - .05, .28, .30, 'DeskWood')
    a.quad('Plot_map', [(-w / 2 + .06, -d / 2 + .06, h + .001), (w / 2 - .34, -d / 2 + .06, h + .001), (w / 2 - .34, d / 2 - .06, h + .001), (-w / 2 + .06, d / 2 - .06, h + .001)], 'CountyMap', UV1)
    with a.only(1):
        a.quad('Plot_glass', [(-w / 2 + .05, -d / 2 + .05, h + .006), (w / 2 - .33, -d / 2 + .05, h + .006), (w / 2 - .33, d / 2 - .05, h + .006), (-w / 2 + .05, d / 2 - .05, h + .006)], 'Glass')
        a.bx('Plot_ruler', -.3, .3, -.05, -.01, h + .006, h + .010, 'Ivory', zn=False)
        a.bx('Plot_binders', -w / 2 + .1, -w / 2 + .75, -.2, .1, .30, .60, 'Cardboard', zn=False, yn='BinderSpines')
        a.bx('Plot_carton', .1, .55, -.25, .2, .30, .55, 'Cardboard', zn=False)
        a.bx('Plot_log_binder', w / 2 - .30, w / 2 - .04, -.2, .12, h, h + .06, 'DarkWood', zn=False)
        a.bx('Plot_log_pages', w / 2 - .29, w / 2 - .05, -.19, .11, h + .06, h + .066, 'Paper', zn=False)
    with a.only(0):
        for k in range(3):
            a.tube('Grease_pencil', (-.5 + k * .05, .18, h + .012), (-.42 + k * .05, .26, h + .012), .005, ('LabelRed', 'Bakelite', 'Brass')[k], 4)
    mug(a, .12, .22, h + .006)


def wait_row(a, g, w, d):
    k = 3
    for i in range(k):
        b = Mesh('wc', a.lod)
        b.keep = a.keep
        wait_chair(b, None, w / k, d)
        a.merge(b, (-w / 2 + (i + .5) * w / k, 0, 0))
    with a.only(1):
        a.bx('Wait_row_magazine', -.2, .05, -.12, .1, .465, .475, 'Paper', zn=False)


def duty_table(a, g, w, d, h=.76):
    """Vaktbordet under vakttavla: lader med håndapparater, skjemaer, lommelykter, patruljelogg."""
    a.bx('Duty_table_top', -w / 2, w / 2, -d / 2, d / 2, h - .035, h, 'Laminate')
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.tube('Duty_table_leg', (sx * (w / 2 - .06), sy * (d / 2 - .06), 0), (sx * (w / 2 - .06), sy * (d / 2 - .06), h - .035), .018, 'Metal', seg(a.lod, 8))
    a.bx('Charger_rack', -w / 2 + .1, -w / 2 + .7, .0, .2, h, h + .06, 'PanelBlack', zn=False)
    with a.only(1):
        for k in range(5):
            x = -w / 2 + .16 + k * .12
            g.cb('Charger_pilot', (x, -.002, h + .03), (.012, .008, .012), 'PilotGlow' if k != 1 else 'PilotGreen')
            if k in (1, 4):
                continue
            a.bx('Handheld', x - .032, x + .032, .07, .115, h + .06, h + .25, 'PanelGrey')
            a.tube('Handheld_antenna', (x - .018, .09, h + .25), (x - .018, .09, h + .41), .005, 'Bakelite', 4)
        a.bx('Form_trays', .0, .34, -.05, .2, h, h + .16, 'Metal', zn=False)
        for k in range(3):
            a.bx('Form_stack', .01, .33, -.07, .19, h + .012 + k * .05, h + .035 + k * .05, ('Paper', 'Manila', 'Ivory')[k])
        for k in range(2):
            a.tube('Flashlight', (.5 + k * .09, -.1, h + .025), (.5 + k * .09, .18, h + .025), .022, 'DarkMetal', 8)
        a.bx('Under_table_carton', -.5, -.05, -.15, .2, 0, .32, 'Cardboard', zn=False)
    b = Mesh('cb', a.lod)
    b.keep = a.keep
    clipboard(b, 0, 0, 0)
    a.merge(b, (w / 2 - .2, 0, h), .15)


def bookcase(a, g, w, d, h=1.9):
    shelf_unit(a, g, w, d, h, shelves=5, content='BinderSpines', seed=33, mat='DarkWood', bay=.64, fill=.9)


FN = {
    'counter': (counter, {}), 'counter_stub': (counter_stub, {}), 'gate': (gate, {}), 'lobby_bench': (lobby_bench, {}), 'ash_stand': (ash_stand, {}),
    'flag_stand': (flag_stand, {}), 'notice_board': (notice_board, {}), 'leaflet_rack': (leaflet_rack, {}), 'clerk_desk': (clerk_desk, {}),
    'clerk_chair': (swivel_chair, {}), 'lobby_files': (cabinet_row, dict(n=3, top='cartons plant', seed=2)),
    'corner_files': (cabinet_row, dict(n=2, top='binders', seed=3)), 'key_board': (key_board, {}),
    'kitchenette': (kitchenette, {}), 'fridge': (fridge, {}), 'break_table': (staff_table, {}), 'break_chair_w': (tube_chair, {}), 'break_chair_n': (tube_chair, {}),
    'hold_bench': (hold_bench, {}), 'water_cooler': (water_cooler, {}), 'lockers': (lockers, {}), 'supply_cabinet': (supply_cabinet, {}),
    'store_shelf': (store_shelf, {}), 'boot_bench': (boot_bench, {}), 'duty_board': (duty_board, {}),
    'dispatch_desk': (dispatch_desk, {}), 'dispatch_chair': (office_chair, {}), 'teletype': (teletype, {}), 'credenza': (credenza, {}),
    'radio_rack': (radio_rack, {}), 'logger': (logger, {}), 'log_files': (cabinet_row, dict(n=2, top='tray fan', seed=4)), 'coat_stand': (coat_stand, {}),
    'status_board': (status_board, {}), 'hatch_shelf': (hatch_shelf, {}), 'report_desk': (report_desk, {}), 'report_chair': (tube_chair, {}),
    'sheriff_desk': (sheriff_desk2, {}), 'sheriff_chair': (exec_chair, {}), 'visitor_chair_w': (wait_chair, {}), 'visitor_chair_e': (wait_chair, {}),
    'credenza_office': (credenza, dict(top='office')), 'office_files': (cabinet_row, dict(n=3, top='cartons tray', seed=6)),
    'storage_screen': (storage_screen, {}), 'gun_cabinet': (gun_cabinet2, {}), 'evidence_safe': (evidence_safe, {}),
    'hat_stand': (coat_stand, dict(coat='KhakiCloth')), 'wall_map': (wall_map, {}), 'toilet': (toilet, {}), 'wc_sink': (wc_sink, {}),
    'island_a': (cabinet_island, {}), 'island_b': (island, dict(content='FolderTabs', seed=12)),
    'evidence_shelf': (evidence_shelf, {}), 'reading_shelf': (reading_shelf, {}),
    'records_files_n': (cabinet_row, dict(h=1.6, n=2, drawers=5, top='cartons', seed=7)), 'records_files_s': (cabinet_row, dict(h=1.6, n=2, drawers=5, top='binders', seed=8)),
    'cartons': (cartons, {}), 'plot_table': (plot_table, {}), 'wait_row': (wait_row, {}), 'duty_table': (duty_table, {}), 'bookcase': (bookcase, {}),
    'wait_chair_1': (wait_chair, {}), 'wait_chair_2': (wait_chair, {}),
}


def blinds(room, m):
    """Persienner i vindussmyget for vinduene som har det i plan.WINDOWS."""
    for n, side, a, b, sill, head, r, barred, frac in P.WINDOWS:
        if r != room or not frac:
            continue
        w = S.WALLS[side]
        e = S.EXT_SIDE[side]
        inner = w['at'] + e * w['thick'] / 2 - e * .21
        facing = {'east': 'W', 'west': 'E', 'north': 'S', 'south': 'N'}[side]
        mid = (a + b) / 2
        pos = (mid, inner) if w['along'] == 'x' else (inner, mid)
        with m.only(1):
            wallitem(m, blind, pos[0], pos[1], head - .017, facing, w=b - a - .05, h=head - sill, drop=frac)


def extras(room, m, g):
    """Veggfaste ting og løst utstyr som ikke er egne møbelrektangler."""
    blinds(room, m)
    if room == 'reception':
        wallitem(m, wall_clock, -7.923, 2.95, 2.30, 'E')
        with m.only(1):
            wallitem(m, frame_picture, -7.923, 3.42, 1.62, 'E', w=.36, h=.46, cell=0, frame=False)
            wallitem(m, frame_picture, -5.05, 7.098, 1.72, 'S', w=.38, h=.48, cell=1)
            wallitem(m, frame_picture, -4.45, 7.098, 1.72, 'S', w=.38, h=.48, cell=1)
            wallitem(m, frame_picture, -1.05, 1.477, 1.70, 'N', w=.42, h=.52, cell=1)
            wallitem(m, extinguisher, -5.6, 1.477, 1.0, 'N')
            m.bx('Door_mat', -1.55, -.42, 3.72, 5.08, 0, .012, 'Rubber', zn=False)
            m.bx('Coat_rail', -7.925, -7.905, 2.25, 2.70, 1.70, 1.76, 'DarkWood', xn=False)
            for k in range(3):
                m.tube('Coat_hook', (-7.905, 2.32 + k * .15, 1.73), (-7.845, 2.32 + k * .15, 1.75), .006, 'Brass', 5)
            coat(m, (-7.85, 2.47, 1.73), .40, .80, 'CoatCloth', along='y')
            bin_(m, -5.65, 6.85)
        switch(m, -.302, 5.47, 'W')
    elif room == 'corridor':
        wallitem(m, wall_clock, -2.55, -2.523, 2.45, 'N')
        with m.only(1):
            wallitem(m, frame_picture, -.72, 1.323, 1.86, 'S', w=.36, h=.46, cell=0, frame=False)
            wallitem(m, extinguisher, -11.0, -2.523, 1.0, 'N')
            m.bx('Exit_sign', -15.698, -15.67, -.78, -.42, 2.36, 2.50, 'LabelRed', xn=False)
            bin_(m, -3.15, 1.13)
            # pauseplassen: perkolator, flekket benkeplate, vaktliste på veggen
            m.lathe('Percolator', (-1.30, 1.10, .90), [(0, .07), (.02, .075), (.20, .06), (.22, .05), (.23, .012), (.26, .016)], 'Aluminium', seg(m.lod, 12))
            m.tube('Percolator_spout', (-1.36, 1.10, .98), (-1.44, 1.10, 1.08), .012, 'Aluminium', 5)
            m.tube('Percolator_handle', (-1.23, 1.10, .96), (-1.20, 1.10, 1.08), .008, 'Bakelite', 5)
            m.quad('Counter_coffee_stain', [(-2.05, .78, .9012), (-1.15, .78, .9012), (-1.15, 1.25, .9012), (-2.05, 1.25, .9012)], 'Scuff', [(.1, .2), (.9, .2), (.9, .8), (.1, .8)])
            wallitem(m, frame_picture, -1.0, -2.523, 1.62, 'N', w=.40, h=.46, cell=3, frame=False)
            m.bx('Door_mat', -15.55, -14.6, -1.15, -.05, 0, .012, 'Rubber', zn=False)
            for x0, x1, z0, z1 in ((-10.3, -8.7, .50, 1.0), (-7.2, -6.2, .25, .9), (-13.6, -12.8, .2, .8)):   # slitemerker på veggen bak benken og ved dørene
                m.quad('Wall_scuff', [(x1, 1.3195, z0), (x0, 1.3195, z0), (x0, 1.3195, z1), (x1, 1.3195, z1)], 'Scuff', UV1)
            m.quad('Wall_scuff', [(-13.3, -2.5195, .2), (-12.7, -2.5195, .2), (-12.7, -2.5195, .9), (-13.3, -2.5195, .9)], 'Scuff', UV1)
        switch(m, -3.2, 1.323, 'S')
        switch(m, -15.698, .22, 'E')
    elif room == 'dispatch':
        wallitem(m, wall_clock, -2.6, -8.298, 2.32, 'N')
        with m.only(1):
            wallitem(m, frame_picture, -3.55, -8.298, 1.72, 'N', w=.42, h=.46, cell=2)
            b = Mesh('map', m.lod)
            b.keep = m.keep
            b.bx('Sector_map_frame', -.38, .38, -.018, 0, -.27, .27, 'DarkWood', yp=False)
            b.quad('Sector_map', [(-.36, -.019, -.25), (.36, -.019, -.25), (.36, -.019, .25), (-.36, -.019, .25)], 'CountyMap', UV1)
            m.merge(b, (-1.7, -8.298, 1.74), YAW['N'])
            wallitem(m, frame_picture, -7.923, -4.5, 1.66, 'E', w=.36, h=.46, cell=0, frame=False)
            bin_(m, -4.25, -8.02)
            m.bx('Floor_duct', -7.3, -3.9, -8.3, -8.255, .10, .16, 'DarkMetal')
        switch(m, -4.85, -2.677, 'S')
    elif room == 'office':
        wallitem(m, wall_clock, -9.4, -2.694, 2.02, 'S')
        with m.only(1):
            for k, x in enumerate((-13.3, -12.7, -12.1)):
                wallitem(m, frame_picture, x, -8.281, 1.72 + (.03 if k == 1 else 0), 'N', w=.40, h=.50, cell=1)
            wallitem(m, frame_picture, -10.6, -2.694, 1.66, 'S', w=.36, h=.46, cell=0, frame=False)
            m.bx('Office_rug', -13.1, -10.9, -7.2, -4.3, 0, .008, 'Upholstery', zn=False)
            bin_(m, -10.85, -6.1)
            m.bx('WC_paper', -15.7, -15.66, -7.75, -7.63, .6, .72, 'Paper')
            m.bx('WC_towel_bar', -14.6, -14.2, -6.69, -6.675, 1.1, 1.13, 'Metal')
            m.bx('WC_towel', -14.56, -14.26, -6.70, -6.675, .78, 1.12, 'FixtureWhite')
        switch(m, -12.85, -2.694, 'S')
    elif room == 'records':
        with m.only(1):
            wallitem(m, extinguisher, -10.6, 1.477, 1.0, 'N')
            wallitem(m, frame_picture, -8.077, 3.45, 1.66, 'W', w=.42, h=.46, cell=2, frame=False)
        switch(m, -11.15, 1.477, 'N')


PARTS = ROOMS + ['dispatch_hero']      # sambandsbordet med konsollen er egen del (Interior_Dispatch_Hero)


def part_name(key):
    return 'SM_TR_Sheriff_Interior_' + ('Dispatch_Hero' if key == 'dispatch_hero' else key.capitalize())


def build_all(lod, g):
    out = {r: Mesh(part_name(r), lod) for r in PARTS}
    for f in P.FURNITURE:
        m = out['dispatch_hero' if f['name'] == 'dispatch_desk' else 'office' if f['room'] == 'wc' else f['room']]
        fn, kw = FN[f['name']]
        if lod == 2 and (not f['solid'] or f['h'] < .6) and f['name'] not in ('notice_board', 'wall_map', 'status_board'):
            continue
        kw = dict(kw)
        if f['z0'] and f['name'] not in ('wc_sink',):
            kw.update(z0=f['z0'], h=f['h'])
        elif fn in (cabinet_row, island, cabinet_island, gun_cabinet2, bookcase, plot_table, supply_cabinet, radio_rack, logger, storage_screen, gun_cabinet, evidence_safe, evidence_shelf, reading_shelf, lockers, fridge,
                    store_shelf, coat_stand, flag_stand, counter, counter_stub) and 'h' not in kw:
            kw['h'] = f['h']
        place(m, g, fn, f['rect'], 'E' if f['facing'] == 'EW' else f['facing'], **kw)
    for r in ROOMS:
        if lod < 2:
            extras(r, out[r], g)
    return out
