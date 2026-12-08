# Bilheisen i verkstedet: selve modellen, bygget fra tall. Brukes av build_car_lift.py, lift_paint.py og make_config.py.
#
# En overflatemontert tostolpers hydraulisk heis slik de saa ut midt paa 1980-tallet (symmetrisk, fire like svingarmer, overliggende
# kanal for slange og utjevningsvaiere, kraftenhet paa den ene stolpen). Oppdiktet merke: VANTREL HOIST CO., modell TWIN-POST 7.
# Stolpene staar der dagens heis staar (gs_interior.py:343-357): byens x -22.6, z 2080.95 og 2085.05, gulv FLB.
#
# Heisens origo (alle "lift"-koordinater): gulvet midt mellom stolpene. Lift (x, y, z) = (byens x + 22.6, 2083.0 - byens z, hoyde over gulv).
import math
import lift_geo as G
from lift_geo import box, lathe, cyl, tube, prof, quad, slab, X, Y, Z

# ---------------------------------------------------------------- stedet (Toms kilde og spillkoden)
TOWN_X, TOWN_Z = -22.6, 2083.0            # byens meter; tre-verden X = byens x + 8000
WORLD = (7977.4, 6.158, 2083.0)           # tre-verden (X, hoyde, Z); 6.158 er Bay i S47MidnightBackrooms.cpp
COL_Y = 2.05                              # stolpe A i lift y = +2.05 (byens z 2080.95), stolpe B i -2.05 (byens z 2085.05)
CEILING = 4.142                           # himlingen i hallen over gulvet (CEB - FLB)

# ---------------------------------------------------------------- hovedmaal
COL_HX, COL_HY, COL_H = 0.17, 0.18, 3.70  # stolpens halve bredde (x), halve dybde (y) og hoyde
WALL = 0.008
BASE_T = 0.019
RAISE_MAX = 1.80                          # vognas vandring
PIN = (0.19, -0.325)                      # armbolt i vognas lokale koordinater (og speilet i x)
ARM_Z0, ARM_Z1 = 0.045, 0.115             # ytterarmens roer, vogna nede
EXT_MAX = 0.55                            # innerarmens uttrekk
PAD_X = 0.95                              # bolt -> putesenter, innerarmen helt inne
PAD_TOP = 0.140                           # putas topp over gulvet, vogna nede
PAD_R = 0.062
RAM_RATIO = 0.5                           # stempelet gaar halve vognveien (kjede over hjul)
LEVER_PIVOT = (0.378, COL_Y - 0.04, 1.215)
NAME = 'SM_CalicheLift_CarLift'
MESHES = ['Column', 'Carriage', 'Ram', 'Arm', 'ArmExt', 'Overhead', 'PowerUnit', 'Lever']

E, EB, ST, SD = 'enamel', 'enamel_black', 'steel', 'steel_dark'


def hexbolt(g, k, base, axis, r=0.011, h=0.008, mat=SD, washer=0.0):
    p = [(r, 0), (r, h), (0, h)]
    if washer:
        p = [(washer, 0), (washer, 0.003), (r, 0.003), (r, 0.003 + h), (0, 0.003 + h)]
    lathe(g, k, base, axis, p, 6, mat, dens=1.5)


def gus(g, k, a, b, c, n, t=0.010, mat=E, **meta):
    """Trekantet knekt med tykkelse t, sentrert paa planet gjennom a, b, c."""
    pts = [a, b, c]
    if G.dot(G.newell(pts), n) < 0:
        pts.reverse()
    slab(g, k, [G.add(p, G.mul(G.unit(n), t / 2)) for p in pts], n, t, mat, **meta)


def ferrule(g, k, a, d, r=0.0145, L=0.032, mat='zinc'):
    """Presshylse og mutter der en slange ender: fra a langs d."""
    lathe(g, k, a, d, [(r + 0.004, 0), (r + 0.004, 0.012), (r, 0.012), (r, L), (r - 0.003, L)], 6 if g.lod else 8, mat, dens=1.2)


# ---------------------------------------------------------------- stolpen (innsiden mot -y)
def build_column(g):
    c = 0.012
    hx, hy = COL_HX, COL_HY
    box(g, 'base', (-0.30, -0.30, 0), (0.30, 0.30, BASE_T), E, bev=0.003, skip=('-z',), wear=1.6, grime=1.6, base=1)
    for i, (bx, by) in enumerate([(sx * 0.245, y) for sx in (-1, 1) for y in (-0.235, 0.0, 0.235)]):
        if g.lod:
            lathe(g, 'anchorL%d' % i, (bx, by, BASE_T), Z, [(0.016, 0), (0.016, 0.02), (0, 0.02)], 6, 'anchor', dens=0.8)
        else:
            lathe(g, 'anchor%d' % i, (bx, by, BASE_T), Z, [(0.022, 0), (0.022, 0.004), (0.016, 0.004), (0.016, 0.019), (0.009, 0.019), (0.009, 0.031), (0, 0.031)], 6, 'anchor', dens=1.5)
    # stolpens C-profil: ytterhud og innerhud i hvert sitt utrullede kart
    outer = [(0.085, -hy + WALL), (0.085, -hy), (hx - c, -hy), (hx, -hy + c), (hx, hy - c), (hx - c, hy), (-hx + c, hy), (-hx, hy - c),
             (-hx, -hy + c), (-hx + c, -hy), (-0.085, -hy), (-0.085, -hy + WALL)]
    inner = [(-0.085, -hy + WALL), (-hx + WALL, -hy + WALL), (-hx + WALL, hy - WALL), (hx - WALL, hy - WALL), (hx - WALL, -hy + WALL), (0.085, -hy + WALL)]
    prof(g, 'skin', [(x, y, 0.0) for x, y in outer], Z, BASE_T, COL_H, E, hint=(-1, 0, 0), wear=1.0, grime=1.0, column=1,
         overlays=[('brand_v', 0.266, 2.60, 0.13, 1.05, '+s', '+t'), ('brand_v', 0.952, 2.60, 0.13, 1.05, '+s', '+t'),
                   ('slots', 0.0445, 1.95, 0.073, 2.9, '+s', '+t')])
    prof(g, 'inner', [(x, y, 0.0) for x, y in inner], Z, BASE_T, COL_H, E, dens=0.45, hint=(0, 1, 0), wear=0.5, grime=1.8, inner=1)
    # knekter mellom fotplate og stolpe, og en hylle med to hoydeadaptere paa -x-siden
    for i, (a, b, c2, n) in enumerate([((hx, -0.06, BASE_T), (0.285, -0.06, BASE_T), (hx, -0.06, 0.26), Y), ((hx, 0.10, BASE_T), (0.285, 0.10, BASE_T), (hx, 0.10, 0.26), Y),
                                      ((-hx, -0.06, BASE_T), (-0.285, -0.06, BASE_T), (-hx, -0.06, 0.26), Y), ((-hx, 0.10, BASE_T), (-0.285, 0.10, BASE_T), (-hx, 0.10, 0.26), Y),
                                      ((-0.09, hy, BASE_T), (-0.09, 0.285, BASE_T), (-0.09, hy, 0.26), X), ((0.09, hy, BASE_T), (0.09, 0.285, BASE_T), (0.09, hy, 0.26), X)]):
        gus(g, 'gus%d' % i, a, b, c2, n, 0.010, E, wear=1.6, grime=1.8, base=1)
    box(g, 'shelf', (-hx - 0.085, -0.10, 1.02), (-hx, 0.10, 1.028), E, bev=0.002, skip=('+x',), wear=1.6, grime=1.2)
    gus(g, 'shelfgus', (-hx, 0.0, 1.02), (-hx - 0.075, 0.0, 1.02), (-hx, 0.0, 0.94), Y, 0.006, E, wear=1.2, grime=1.2)
    for i, sy in enumerate((-1, 1)):
        lathe(g, 'adapter%d' % i, (-hx - 0.045, sy * 0.052, 1.028), Z, [(0.031, 0), (0.031, 0.012), (0.022, 0.012), (0.022, 0.078), (0.033, 0.078), (0.033, 0.088), (0, 0.088)], 12,
              mats=['steel_worn', 'steel_worn', 'steel_worn', 'steel_worn', 'steel_worn', 'adapter_top'], dens=1.3)
    box(g, 'cap', (-0.19, -0.20, COL_H), (0.19, 0.20, COL_H + 0.012), E, bev=0.002, wear=0.6, grime=0.8, dens=0.6)
    # sylinderroeret bak i kanalen
    lathe(g, 'barrel', (0, 0.06, BASE_T), Z, [(0.045, 0), (0.045, 1.88), (0.05, 1.88), (0.05, 1.93), (0.026, 1.93)], 14, EB, dens=0.6, grime=1.5)
    # merkeplate (+x) og varselmerke (-x), 1,2 mm foran lakken
    quad(g, 'plate', (hx + 0.0012, 0.0, 1.72), X, Z, 0.17, 0.11, 'plate_cap', dens=3.0)
    quad(g, 'warn', (-hx - 0.0012, 0.0, 1.56), (-1, 0, 0), Z, 0.15, 0.20, 'decal_warn', dens=3.0)
    quad(g, 'latchnote', (0.128, -hy - 0.0012, 1.50), (0, -1, 0), Z, 0.06, 0.09, 'decal_latch', dens=3.0)
    g.ucx.append(((-hx, -hy, 0.0), (hx, hy, COL_H)))


# ---------------------------------------------------------------- vogna (samme lokale akser som stolpen; loftes 0..RAISE_MAX i z)
def build_carriage(g):
    hy = COL_HY
    box(g, 'body', (-0.155, -hy + 0.014, 0.06), (0.155, -0.03, 1.01), E, dens=0.5, wear=0.8, grime=2.0, inner=1)
    for i, (sx, z) in enumerate([(sx, z) for sx in (-1, 1) for z in (0.07, 0.94)]):
        if not g.lod:
            box(g, 'slide%d' % i, (sx * 0.1575 - 0.0035, -0.12, z), (sx * 0.1575 + 0.0035, -0.06, z + 0.06), 'nylon', dens=0.5)
    box(g, 'neck', (-0.08, -hy - 0.006, 0.06), (0.08, -hy + 0.014, 0.60), E, skip=('+y', '-y'), dens=0.5, wear=0.6, grime=2.0, inner=1)
    box(g, 'plate', (-0.24, -hy - 0.056, 0.025), (0.24, -hy - 0.006, 0.58), E, bev=0.004, wear=1.4, grime=1.2,
        fm={'-y': dict(overlays=[('stencil_no', 0.24, 0.47, 0.20, 0.05, '+s', '+t')])})
    for i, sx in enumerate((-1, 1)):
        box(g, 'rib%d' % i, (sx * 0.10 - 0.005, -hy - 0.096, 0.15), (sx * 0.10 + 0.005, -hy - 0.056, 0.56), E, skip=('+y',), wear=1.2, grime=1.3)
        x0, x1 = sorted((sx * 0.115, sx * 0.265))
        xp, yb, na = sx * PIN[0], -hy - 0.056, (4 if g.lod else 10)
        ear = [(xp - 0.075, yb), (xp - 0.075, PIN[1])] + [(xp + 0.075 * math.cos(math.pi + math.pi * q / na), PIN[1] + 0.075 * math.sin(math.pi + math.pi * q / na)) for q in range(1, na)] + [(xp + 0.075, PIN[1]), (xp + 0.075, yb)]
        for j, (z0, z1) in enumerate(((0.027, 0.043), (0.117, 0.133))):
            slab(g, 'ear%d%d' % (i, j), [(x, y, z1) for x, y in ear], Z, z1 - z0, E, wear=2.2, grime=1.6, dens=1.2)
        if not g.lod:      # armlaas: fjaerbelastet tapp med ring oppaa det ovre oret
            lathe(g, 'lockpin%d' % i, (xp + sx * 0.048, yb - 0.03, 0.133), Z, [(0.012, 0), (0.012, 0.022), (0.006, 0.022), (0.006, 0.05), (0.013, 0.052), (0.013, 0.062), (0, 0.064)], 8, 'steel_worn', dens=1.5)
        lathe(g, 'pin%d' % i, (sx * PIN[0], PIN[1], 0.020), Z, [(0, 0), (0.019, 0), (0.019, 0.119), (0.029, 0.119), (0.029, 0.127), (0.024, 0.131), (0, 0.131)], 14, 'steel', dens=1.5, pin=1)
        xg = sx * PIN[0]
        tri = [(xg + 0.005, -hy - 0.056, 0.133), (xg + 0.005, -0.375, 0.133), (xg + 0.005, -hy - 0.056, 0.34)]
        slab(g, 'gusset%d' % i, tri, X, 0.010, E, wear=1.5, grime=1.2)
    box(g, 'topbar', (-0.24, -hy - 0.080, 0.545), (0.24, -hy - 0.056, 0.58), E, bev=0.003, skip=('+y',), wear=1.6, grime=1.0)
    # sperrehake: hus paa platas +x-side med utloserstang og kule
    box(g, 'latch', (0.10, -hy - 0.106, 0.40), (0.22, -hy - 0.056, 0.55), E, bev=0.003, skip=('+y',), wear=1.6, grime=1.0)
    cyl(g, 'latchrod', (0.22, -hy - 0.082, 0.50), (0.30, -hy - 0.082, 0.50), 0.006, 6, 'steel', caps=(False, False))
    lathe(g, 'latchknob', (0.30, -hy - 0.082, 0.50), X, [(0.006, 0), (0.014, 0.004), (0.016, 0.014), (0.010, 0.026), (0, 0.028)], 8, 'knob_red', dens=1.5)
    if not g.lod:
        for i, (bx, bz) in enumerate([(sx * 0.21, z) for sx in (-1, 1) for z in (0.20, 0.52)]):
            hexbolt(g, 'pbolt%d' % i, (bx, -hy - 0.056, bz), (0, -1, 0), 0.011, 0.008)


# ---------------------------------------------------------------- stempel, kjedehjul og kjede (loftes 0..RAISE_MAX * RAM_RATIO)
def build_ram(g):
    cyl(g, 'rod', (0, 0.06, 1.00), (0, 0.06, 1.975), 0.024, 8, 'chrome', caps=(False, False), dens=0.6)
    box(g, 'yoke', (-0.03, 0.03, 1.955), (0.03, 0.09, 1.99), SD, dens=0.6)
    for i, sx in enumerate((-1, 1)):
        x0, x1 = sorted((sx * 0.02, sx * 0.028))
        box(g, 'cheek%d' % i, (x0, 0.015, 1.99), (x1, 0.085, 2.11), SD, dens=0.6)
    lathe(g, 'sheave', (-0.016, 0.05, 2.07), X, [(0, 0), (0.092, 0), (0.104, 0.004), (0.104, 0.028), (0.092, 0.032), (0, 0.032)], 16,
          mats=[SD, SD, 'chain', SD, SD], dens=0.7)
    box(g, 'chainf', (-0.014, -0.058, 1.02), (0.014, -0.050, 2.07), 'chain', skip=('+z', '-z'), dens=0.8)
    box(g, 'chainb', (-0.014, 0.150, 0.35), (0.014, 0.158, 2.07), 'chain', skip=('+z', '-z'), dens=0.5)


# ---------------------------------------------------------------- armen (origo i boltaksen, +x langs armen, z = 0 er gulvet med vogna nede)
def build_arm(g):
    lathe(g, 'knuckle', (0, 0, ARM_Z0), Z, [(0, 0), (0.055, 0), (0.058, 0.003), (0.058, ARM_Z1 - ARM_Z0 - 0.003), (0.055, ARM_Z1 - ARM_Z0), (0, ARM_Z1 - ARM_Z0)], 20, E, wear=2.2, grime=1.6, pinhole=(0.0, 0.0), dens=1.2)
    box(g, 'tube', (0.03, -0.05, ARM_Z0), (0.86, 0.05, ARM_Z1), E, bev=0.005, skip=('-x', '+x'), dens=1.2, wear=1.6, grime=1.4, arm=1,
        fm={'+z': dict(overlays=[('stencil_arm', 0.50, 0.05, 0.22, 0.035, '+s', '+t')])})
    box(g, 'doubler', (0.05, -0.04, ARM_Z1), (0.30, 0.04, ARM_Z1 + 0.006), E, bev=0.002, skip=('-z',), dens=1.2, wear=1.8, grime=1.4)
    box(g, 'collar', (0.812, -0.057, ARM_Z0 - 0.007), (0.864, 0.057, ARM_Z1 + 0.007), E, bev=0.003, dens=1.2, wear=2.2, grime=1.4, mats={'+x': 'tube_end'})
    for i, sy in enumerate((-1, 1)):   # knekter fra leddet ut paa roeret
        gus(g, 'web%d' % i, (0.04, sy * 0.05, 0.08), (0.20, sy * 0.05, 0.08), (0.04, sy * 0.075, 0.08), Z, 0.05, E, wear=1.8, grime=1.5)
    if not g.lod:
        hexbolt(g, 'stop', (0.76, 0, ARM_Z1), Z, 0.010, 0.008, washer=0.014)
        # laaseskrue med T-haandtak paa siden ved munningen
        lathe(g, 'tee', (0.838, -0.057, 0.08), (0, -1, 0), [(0.011, 0), (0.011, 0.006), (0.006, 0.006), (0.006, 0.03), (0, 0.03)], 6, 'steel_worn', dens=1.5)
        cyl(g, 'teebar', (0.838, -0.085, 0.05), (0.838, -0.085, 0.11), 0.005, 6, 'steel_worn', dens=1.5)


# ---------------------------------------------------------------- innerarmen med pute (samme origo; skyves 0..EXT_MAX langs +x)
def build_arm_ext(g):
    box(g, 'tube', (0.12, -0.0425, 0.0525), (1.00, 0.0425, 0.1075), 'steel_slide', bev=0.003, skip=('-x',), wear=1.0, grime=1.2)
    box(g, 'plug', (1.00, -0.036, 0.059), (1.004, 0.036, 0.101), SD, skip=('-x',), dens=1.2)
    lathe(g, 'pad', (PAD_X, 0, 0.1075), Z, [(0.034, 0), (0.034, 0.0085), (PAD_R, 0.0085), (PAD_R, 0.0195), (0.057, 0.0195), (0.057, PAD_TOP - 0.1075), (0, PAD_TOP - 0.1075)],
          20, mats=[SD, SD, 'steel', 'pad_rim', 'rubber', 'pad_top'], densf=[1.2, 1.2, 1.5, 1.5, 1.5, 2.2])


# ---------------------------------------------------------------- overliggeren (heisens origo): kanal, slange, vaiere, stoppboyle
def build_overhead(g):
    z0, z1, hw, c, yl = COL_H + 0.012, COL_H + 0.172, 0.10, 0.012, 2.24
    outer = [(-0.07, z0), (-hw, z0), (-hw, z1 - c), (-hw + c, z1), (hw - c, z1), (hw, z1 - c), (hw, z0), (0.07, z0)]
    inner = [(0.07, z0), (0.07, z0 + 0.006), (hw - 0.006, z0 + 0.006), (hw - 0.006, z1 - 0.006), (-hw + 0.006, z1 - 0.006), (-hw + 0.006, z0 + 0.006), (-0.07, z0 + 0.006), (-0.07, z0)]
    prof(g, 'skin', [(x, 0.0, z) for x, z in outer], Y, -yl, yl, E, dens=0.62, hint=(0, 0, -1), wear=0.5, grime=0.9, high=1,
         overlays=[('beam_brand', 0.104, yl + 0.95, 1.2, 0.10, '-t', '+s'), ('beam_cap', 0.104, yl - 0.95, 1.2, 0.10, '-t', '+s'),
                   ('beam_brand', 0.462, yl - 0.95, 1.2, 0.10, '+t', '-s'), ('beam_cap', 0.462, yl + 0.95, 1.2, 0.10, '+t', '-s')])
    prof(g, 'inner', [(x, 0.0, z) for x, z in inner], Y, -yl, yl, E, dens=0.3, hint=(-1, 0, 0), wear=0.2, grime=1.6, inner=1)
    for i, sy in enumerate((-1, 1)):
        y0, y1 = sorted((sy * yl, sy * (yl + 0.006)))
        box(g, 'end%d' % i, (-hw, y0, z0), (hw, y1, z1), E, skip=('-y' if sy > 0 else '+y',), dens=0.6, wear=0.6, grime=0.9)
    tube(g, 'hose', [(-0.045, -2.02, z0 + 0.045), (-0.045, 2.02, z0 + 0.045)], 0.012, 6, 'hose', dens=0.4)
    for i, x in enumerate((0.02, 0.05)):
        tube(g, 'wire%d' % i, [(x, -2.02, z0 + 0.03), (x, 2.02, z0 + 0.03)], 0.005, 4, 'wire', dens=0.4)
    # stoppboyle: polstret stang som bryter motoren naar et tak treffer den
    cyl(g, 'bar', (0, -1.45, 3.52), (0, 1.45, 3.52), 0.019, 10, 'hazard_bar', dens=0.7)
    for i, sx in enumerate((-1, 1)):     # skjoteplate midt paa, boltet
        x0, x1 = sorted((sx * hw, sx * (hw + 0.006)))
        box(g, 'splice%d' % i, (x0, -0.13, z0 + 0.025), (x1, 0.13, z1 - 0.03), E, bev=0.002, skip=('-x' if sx > 0 else '+x',), dens=0.62, wear=0.6, grime=0.9)
        if not g.lod:
            for j, (by, bz) in enumerate([(sy * 0.09, z) for sy in (-1, 1) for z in (z0 + 0.05, z1 - 0.055)]):
                hexbolt(g, 'sbolt%d%d' % (i, j), (sx * (hw + 0.006), by, bz), (sx, 0, 0), 0.011, 0.008, mat='anchor')
            for j, (by, bz) in enumerate([(sy * yy, z0 + 0.03) for sy in (-1, 1) for yy in (1.93, 2.17)]):
                hexbolt(g, 'ebolt%d%d' % (i, j), (sx * hw, by, bz), (sx, 0, 0), 0.011, 0.008, mat='anchor')
    for i, sy in enumerate((-1, 1)):
        box(g, 'hang%d' % i, (-0.004, sy * 1.35 - 0.012, 3.52), (0.004, sy * 1.35 + 0.012, z0), SD, skip=('+z', '-z'), dens=0.6)
    box(g, 'switch', (-0.035, 1.48, 3.60), (0.035, 1.60, z0), 'galv', bev=0.003, skip=('+z',), dens=0.8)
    tube(g, 'conduit', [(0.035, 1.54, 3.66), (0.112, 1.54, 3.66), (0.112, 1.56, 3.78), (0.112, 1.91, 3.78), (0.201, 1.93, 3.78)], 0.009, 6, 'galv', dens=0.6)
    g.ucx.append(((-hw, -yl, z0), (hw, yl, z1)))


# ---------------------------------------------------------------- kraftenheten paa stolpe A (heisens origo)
def build_power_unit(g):
    xf, yc = COL_HX, COL_Y
    box(g, 'bracket', (xf, yc - 0.14, 0.84), (xf + 0.008, yc + 0.14, 1.50), E, bev=0.002, skip=('-x',), wear=1.2, grime=1.5)
    cx = 0.285
    lathe(g, 'tank', (cx, yc, 0.80), Z, [(0, 0), (0.072, 0), (0.092, 0.02), (0.092, 0.36), (0, 0.36)], 20, EB, mats=[EB, EB, 'tank', None], dens=1.0, wear=1.2, grime=1.6)
    lathe(g, 'fill', (cx, yc - 0.090, 1.11), (0, -1, 0), [(0.014, 0), (0.014, 0.02), (0.019, 0.02), (0.019, 0.034), (0, 0.034)], 8, 'knob_red', mats=[SD, SD, 'knob_red', 'knob_red'], dens=1.5)
    box(g, 'manifold', (0.20, yc - 0.075, 1.16), (0.37, yc + 0.075, 1.27), 'alu_cast', bev=0.004, skip=('-z',), dens=1.2,
        fm={'+x': dict(overlays=[('raise_lower', 0.105, 0.055, 0.075, 0.09, '+s', '+t')])})
    if g.lod:
        lathe(g, 'motorL', (cx, yc, 1.27), Z, [(0.06, 0), (0.085, 0.012), (0.085, 0.25), (0.078, 0.262), (0.078, 0.30), (0.03, 0.31), (0, 0.31)], 14,
              mats=['motor', 'motor_fins', 'motor', 'motor_fan', 'motor', 'motor'], dens=0.5)
    else:
        p, mm = [(0.06, 0), (0.080, 0.012), (0.080, 0.028)], ['motor', 'motor']
        for q in range(10):
            z = 0.028 + q * 0.021
            p += [(0.088, z + 0.002), (0.088, z + 0.008), (0.080, z + 0.010), (0.080, z + 0.021)]
            mm += ['motor', 'motor', 'motor', 'motor']
        p += [(0.085, 0.244), (0.085, 0.262), (0.079, 0.266), (0.079, 0.302), (0.070, 0.31), (0, 0.31)]
        mm += ['motor', 'motor', 'motor', 'motor_fan', 'motor', 'motor_top']
        lathe(g, 'motor', (cx, yc, 1.27), Z, p, 20, mats=mm, dens=1.0)
    for i, z in enumerate((0.86, 1.10)):       # spennbaand rundt tanken
        lathe(g, 'strap%d' % i, (cx, yc, z), Z, [(0.092, 0), (0.0945, 0.001), (0.0945, 0.017), (0.092, 0.018)], 20, 'zinc', dens=1.0)
    cyl(g, 'capacitor', (cx - 0.02, yc - 0.098, 1.33), (cx - 0.02, yc - 0.098, 1.44), 0.021, 10, 'knob_black', dens=1.2)
    hexbolt(g, 'drain', (cx, yc, 0.80), (0, 0, -1), 0.012, 0.010, mat='zinc')
    ferrule(g, 'f_dn0', (cx, yc + 0.075, 1.215), Y)
    ferrule(g, 'f_up0', (0.33, yc + 0.075, 1.24), Y)
    ferrule(g, 'f_dn1', (xf, yc + 0.09, 0.30), X)
    ferrule(g, 'f_up1', (xf, yc + 0.135, 3.61), X)
    box(g, 'jbox', (0.352, yc - 0.05, 1.37), (0.402, yc + 0.05, 1.48), 'galv', bev=0.003, skip=('-x',), dens=1.3,
        fm={'+x': dict(overlays=[('motor_plate', 0.05, 0.062, 0.085, 0.07, '+s', '+t')])})
    lathe(g, 'button', (0.402, yc, 1.395), X, [(0.013, 0), (0.013, 0.006), (0.009, 0.006), (0.009, 0.014), (0, 0.014)], 8, 'knob_green', mats=[SD, SD, 'knob_green', 'knob_green'], dens=1.5)
    # spakfeste paa manifolden (spaken er eget nett)
    lathe(g, 'boss', (0.37, LEVER_PIVOT[1], LEVER_PIVOT[2]), X, [(0.016, 0), (0.016, 0.008), (0, 0.008)], 8, SD, dens=1.5)
    if not g.lod:
        for i, (by, bz) in enumerate([(yc + sy * 0.115, z) for sy in (-1, 1) for z in (0.88, 1.46)]):
            hexbolt(g, 'bbolt%d' % i, (xf + 0.008, by, bz), X, 0.010, 0.007)
    # trykkslange ned til stolpens sylinder, slange opp til overliggeren, ror med stroem til stoppbryteren
    tube(g, 'hose_dn', [(cx, yc + 0.075, 1.215), (cx, yc + 0.125, 1.21), (0.26, yc + 0.15, 1.08), (0.215, yc + 0.135, 0.80), (0.200, yc + 0.11, 0.48), (0.188, yc + 0.09, 0.33), (xf, yc + 0.09, 0.30)],
         0.011, 10, 'hose', smooth=3, dens=0.9)
    tube(g, 'hose_up', [(0.33, yc + 0.075, 1.24), (0.33, yc + 0.12, 1.27), (0.25, yc + 0.135, 1.42), (0.185, yc + 0.135, 1.62), (0.185, yc + 0.135, 2.6), (0.185, yc + 0.135, 3.56), (xf, yc + 0.135, 3.61)],
         0.011, 10, 'hose', smooth=3, dens=0.7)
    tube(g, 'conduit', [(0.377, yc - 0.05, 1.43), (0.377, yc - 0.105, 1.43), (0.31, yc - 0.125, 1.50), (0.21, yc - 0.125, 1.60), (0.181, yc - 0.125, 1.72), (0.181, yc - 0.12, 3.54), (0.201, yc - 0.12, 3.60), (0.201, yc - 0.12, 3.78)],
         0.009, 8, 'galv', smooth=2, dens=0.6)
    for i, z in enumerate((2.05, 2.75, 3.40)):
        box(g, 'clip%d' % i, (xf, yc + 0.11, z - 0.009), (xf + 0.028, yc + 0.16, z + 0.009), 'galv', skip=('-x',), dens=0.8)
        box(g, 'clipc%d' % i, (xf, yc - 0.14, z - 0.008 + 0.2), (xf + 0.022, yc - 0.10, z + 0.008 + 0.2), 'galv', skip=('-x',), dens=0.8)
    g.ucx.append(((xf, yc - 0.14, 0.80), (0.402, yc + 0.14, 1.58)))


# ---------------------------------------------------------------- spaken (origo i hengselet; dreies om lokal y)
def build_lever(g):
    cyl(g, 'hub', (0, -0.012, 0), (0, 0.012, 0), 0.011, 8, SD, dens=1.5)
    tube(g, 'rod', [(0.004, 0, 0.0), (0.035, 0, 0.07), (0.075, 0, 0.17)], 0.0075, 8, 'chrome', dens=1.5)
    lathe(g, 'knob', (0.075, 0, 0.17), (0.37, 0, 0.93), [(0.0075, 0), (0.018, 0.006), (0.024, 0.022), (0.019, 0.040), (0, 0.046)], 12, 'knob_black', dens=1.5)


BUILDERS = {'Column': build_column, 'Carriage': build_carriage, 'Ram': build_ram, 'Arm': build_arm, 'ArmExt': build_arm_ext,
            'Overhead': build_overhead, 'PowerUnit': build_power_unit, 'Lever': build_lever}
LOD1 = {'Column', 'Carriage', 'Ram', 'Arm', 'ArmExt', 'Overhead', 'PowerUnit'}
_cache = None


def all_geo():
    """Bygger alle nett (LOD0 og LOD1) og pakker kartene. Gir {'geos': {navn: Geo}, 'charts': [...], 'px_per_m': D}."""
    global _cache
    if _cache:
        return _cache
    G.CH.clear()
    geos = {}
    for m in MESHES:
        g = G.Geo(NAME + m, 0); BUILDERS[m](g); geos[g.name] = g
        if m in LOD1:
            g1 = G.Geo(NAME + m, 1); BUILDERS[m](g1); geos[g1.name] = g1; g1.ucx = []
    charts = list(G.CH.values())
    D = G.pack(charts)
    _cache = dict(geos=geos, charts=charts, px_per_m=D)
    return _cache


# ---------------------------------------------------------------- plassering og stillinger (lift-koordinater, meter og grader)
def yaw_of(dx, dy):
    """Blender-yaw (om +z, mot klokka sett ovenfra) for en arm som peker (dx, dy) i lift-koordinater."""
    return math.atan2(dy, dx)


def pins():
    """De fire armboltene i lift-koordinater (vogna nede: z = 0). A er stolpen i +y (byens z 2080.95)."""
    out = {}
    for col, sy, yaw in (('A', 1, 0.0), ('B', -1, math.pi)):
        for side in (1, -1):
            c, s = math.cos(yaw), math.sin(yaw)
            lx, ly = side * PIN[0], PIN[1]
            x, y = c * lx - s * ly, s * lx + c * ly + sy * COL_Y
            out[col + ('E' if x > 0 else 'W')] = (round(x, 4), round(y, 4))
    return out


def pose(name, car=None):
    """Armstillinger. 'home': armene trukket inn og svingt 20 grader inn fra kjoreretningen. 'car': putene under loftepunktene
    car = (halv avstand langs bilen, halv avstand paa tvers). Gir {arm: (yaw_rad, ext_m, pad_xy)}."""
    out = {}
    for k, (px, py) in pins().items():
        sx, sy = (1 if px > 0 else -1), (1 if py > 0 else -1)
        if name == 'home':
            a = math.radians(20)
            dx, dy, reach = sx * math.cos(a), -sy * math.sin(a), PAD_X
        else:
            tx, ty = sx * car[0], sy * car[1]
            reach = math.hypot(tx - px, ty - py)
            dx, dy = (tx - px) / reach, (ty - py) / reach
        ext = min(max(reach - PAD_X, 0.0), EXT_MAX)
        r = PAD_X + ext
        out[k] = (yaw_of(dx, dy), ext, (px + dx * r, py + dy * r))
    return out


if __name__ == '__main__':
    A = all_geo()
    tot = 0
    for n, g in A['geos'].items():
        print('%-36s %6d tris' % (n, G.tri_count(g)))
    inst = {'Column': 2, 'Carriage': 2, 'Ram': 2, 'Arm': 4, 'ArmExt': 4, 'Overhead': 1, 'PowerUnit': 1, 'Lever': 1}
    for lod in (0, 1):
        print('LOD%d scene' % lod, sum(G.tri_count(A['geos'][NAME + m + ('_LOD1' if lod and m in LOD1 else '')]) * k for m, k in inst.items()))
    print('charts', len(A['charts']), 'px/m', round(A['px_per_m'], 1))
    area = sum(c.W * c.H for c in A['charts'])
    print('fill %.3f' % (area / G.TEX ** 2))
    print(pins()); print(pose('home')); print(pose('car', (1.10, 0.68)))
