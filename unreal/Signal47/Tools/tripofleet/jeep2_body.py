"""Jeep 2, milestone 2 (first pass): exterior body, wheels, roll bar and rack to Tom's four-view.

Blender 5.2 headless:  blender -b --factory-startup -P jeep2_body.py -- [--render tag] [--no-export]
Builds the cab from jeep2_cab.py too, so the saved jeep2-full.blend is the complete truck.
The cab anchors stay where S47Truck.cpp has them. Wheel hubs keep the drive code's length
positions and rolling radius; only their X becomes symmetric (see anchors-body.json).
Invented design, no real brands. Output is private (never Git).
"""
from pathlib import Path
import argparse
import json
import math
import sys

import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import jeep2_cab as K
from jeep2_cab import Part, box, cyl, lathe, plate, quad, rivet, rrect, tube, PREFIX

LEGACY = '--legacy-axles' in sys.argv    # keep the drive code's 2.61 m wheelbase (long bonnet, not the four-view)
HUB_Y = {'F': 1.364 if LEGACY else .95, 'R': -1.249}   # four-view: 2.2 m wheelbase; rear axle line unchanged
HUB_X, HUB_Z, TYRE_R = .75, .445, .445
SIDE_X = .825                           # outer face of the tub sides
NOSE_Y, TAIL_Y = HUB_Y['F'] + .66, -1.93
BELT_Z = 1.38
FY, RY = HUB_Y['F'], HUB_Y['R']
SIDE_PIECES = [   # convex pieces of the side profile (y, z), counter-clockwise seen from the right
    [(NOSE_Y, 1.03), (NOSE_Y, 1.22), (NOSE_Y - .10, 1.275), (.36, 1.44), (.30, 1.44), (.176, 1.03)],
    [(-1.93, 1.03), (-1.001, 1.03), (-1.10, BELT_Z), (TAIL_Y, BELT_Z)],
    [(FY + .56, .62), (NOSE_Y, .62), (NOSE_Y, 1.03), (FY + .32, 1.03), (FY + .50, .90)],
    [(.10, .56), (FY - .55, .56), (FY - .49, .90), (FY - .31, 1.03), (.176, 1.03), (.10, .78)],
    [(-.93, .56), (.10, .56), (.10, .78), (-.93, .78)],
    [(RY + .55, .56), (RY + .49, .90), (RY + .31, 1.03), (-1.001, 1.03), (-.93, .78), (-.93, .56)] if RY + .55 > -.93 else
    [(-.93, .56), (-.93, .78), (-1.001, 1.03), (RY + .31, 1.03), (RY + .49, .90), (RY + .55, .56)],
    [(TAIL_Y, .66), (TAIL_Y + .09, .62), (RY - .55, .62), (RY - .49, .90), (RY - .31, 1.03), (TAIL_Y, 1.03)],
]
ARCHES = [[(c - .55, .58), (c - .49, .90), (c - .31, 1.03), (c + .31, 1.03), (c + .49, .90), (c + .55, .60)] for c in (FY, RY)]
DOOR = [(.30, 1.44), (.10, .78), (-.93, .78), (-1.10, BELT_Z), (TAIL_Y, BELT_Z)]
WHEELS = {'FL': (-1, 'F'), 'FR': (1, 'F'), 'RL': (-1, 'R'), 'RR': (1, 'R')}
SPARE = Vector((.33, TAIL_Y - .145, 1.06))


def wheel(part, M):
    """Road wheel about local X, outer face +X, hub at the origin."""
    R = TYRE_R
    lathe(part, [(.25, -.11), (.36, -.13), (.42, -.125), (R - .012, -.10), (R, -.07), (R, .07), (R - .012, .10), (.42, .125), (.36, .13), (.25, .11)],
          (0, 0, 0), (1, 0, 0), 32, 'Tyre', wear=.2)
    for i in range(32):                                                   # staggered shoulder lugs
        a = 2 * math.pi * i / 32; side = 1 if i % 2 else -1
        box(part, (side * .062, (R + .004) * math.cos(a), (R + .004) * math.sin(a)), (.105, .022, .052), 'Tyre', .004, rot=Euler((a, 0, 0)))
    lathe(part, [(.25, .11), (.243, .095), (.225, .075), (.20, .062), (.10, .05), (.085, .058), (.07, .082), (.045, .09), (0, .09)], (0, 0, 0), (1, 0, 0), 32, 'Cream', wear=.3)
    lathe(part, [(0, -.06), (.25, -.11)], (0, 0, 0), (1, 0, 0), 16, 'DashBlack')
    for i in range(8):                                                    # the rim's round openings, dark insets
        a = 2 * math.pi * (i + .5) / 8
        lathe(part, [(.023, 0), (.021, .003), (0, .003)], (.0565, .155 * math.cos(a), .155 * math.sin(a)), (1, 0, 0), 10, 'Plastic')
    for i in range(5):
        a = 2 * math.pi * i / 5
        lathe(part, [(.011, 0), (.011, .012), (.007, .016), (0, .016)], (.055, .062 * math.cos(a), .062 * math.sin(a)), (1, 0, 0), 6, 'Steel', wear=.4)
    bmesh.ops.transform(part.bm, matrix=M, verts=part.bm.verts)


def build_wheels():
    for name, (side, end) in WHEELS.items():
        hub = Vector((side * HUB_X, HUB_Y[end], HUB_Z)); p = Part(PREFIX + 'Wheel' + name, hub)
        wheel(p, Matrix.Translation(hub) @ (Matrix.Rotation(math.pi, 4, 'Z') if side < 0 else Matrix.Identity(4)))
    p = Part(PREFIX + 'SpareWheel', SPARE)
    wheel(p, Matrix.Translation(SPARE) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))


def build_body():
    b = K.build_shell(provisional=False, nose=NOSE_Y - .02, tilt=-5.5)
    del Part.all[b.name]; b.name = PREFIX + 'Body'; Part.all[b.name] = b
    # tub sides from the side profile, with angular wheel arches and the door cut-outs
    for side in (-1, 1):
        Y = Vector((-side, 0, 0)); X = Y.cross(Vector((0, 0, 1))); M = Matrix((X, Y, Vector((0, 0, 1)))).transposed().to_4x4()
        for piece in SIDE_PIECES:
            outline = [(y * side, z) for y, z in (piece if side > 0 else reversed(piece))]
            plate(b, outline, None, .03, 'Cream', 0, M=Matrix.Translation((side * SIDE_X, 0, 0)) @ M)
        for arch in ARCHES:                                                # angular bolt-on flares
            for (y0, z0), (y1, z1) in zip(arch, arch[1:]):
                length = math.hypot(y1 - y0, z1 - z0); a = math.atan2(z1 - z0, y1 - y0)
                up = Vector((0, -math.sin(a), math.cos(a))) * .016
                box(b, Vector((side * (SIDE_X + .032), (y0 + y1) / 2, (z0 + z1) / 2)) + up, (.075, length + .03, .034), 'Cream', .008, 2, rot=Euler((a, 0, 0)))
            for y, z in arch[1:-1]: rivet(b, (side * (SIDE_X + .072), y, z + .016), (side, 0, 0), .006, 'Steel')
        tube(b, [(side * (SIDE_X - .015), y, z + .012) for y, z in DOOR], .016, 8, 'Cream')          # door and belt rail
        quad(b, None, .58, .145, 'Decal', (0, 0, 1, 1), M=Matrix.Translation((side * (SIDE_X + .0008), -1.42, 1.215)) @ M)
        box(b, (side * (SIDE_X + .004), NOSE_Y - .22, 1.12), (.012, .11, .05), 'Amber', .003)          # front side marker
        box(b, (side * (SIDE_X + .004), -1.80, 1.16), (.012, .11, .05), 'TailRed', .003)       # rear side marker
        box(b, (side * .62, -1.25, .98), (.36, 1.16, .12), 'Cream', .02, 2)                    # rear wheel housing
        box(b, (side * .62, FY, .98), (.36, 1.16, .12), 'DashBlack', .02, 2)                 # front inner wing
        # door-hinge mirror on the existing live-mirror anchor
        c = Vector((-.876064, .121253, 1.665) if side < 0 else (.864905, .125946, 1.665)); n = Vector((.2749, -.9615, 0) if side < 0 else (-.495, -.869, 0)).normalized()
        Ym = -n; Xm = Ym.cross(Vector((0, 0, 1))).normalized(); Zm = Xm.cross(Ym); R = Matrix((Xm, Ym, Zm)).transposed().to_4x4()
        plate(b, rrect(.165, .225, .02), None, .028, 'Plastic', .005, M=Matrix.Translation(c + n * .004) @ R)
        quad(b, None, .140, .198, 'MirrorL' if side < 0 else 'MirrorR', M=Matrix.Translation(c + n * .0046) @ R)
        tube(b, [c - n * .026, (side * .86, .24, 1.56), (side * .79, .30, 1.50)], .009, 8, 'Steel')
        box(b, (side * .775, .34, 1.50), (.03, .07, .06), 'Steel', .004)                       # screen hinge
        box(b, (side * (SIDE_X + .006), NOSE_Y - .55, 1.30), (.012, .035, .11), 'Rubber', .004) # bonnet strap
        box(b, (side * (SIDE_X - .01), -.41, .792), (.05, 1.0, .006), 'Steel', .002)           # sill tread plate
    # nose: panel, grille bar, lamps, bumper
    box(b, (0, NOSE_Y - .02, .945), (1.66, .06, .65), 'Cream', .012, 2)
    box(b, (0, NOSE_Y + .012, 1.09), (1.36, .02, .215), 'Plastic', .004)
    for i in range(3): box(b, (0, NOSE_Y + .024, 1.03 + i * .06), (.82, .012, .022), 'DashBlack', .003)
    for side in (-1, 1):
        plate(b, rrect(.215, .16, .03), (side * .555, NOSE_Y + .034, 1.09), .03, 'Steel', .004, rot=Euler((0, 0, math.pi)))
        plate(b, rrect(.19, .135, .024), (side * .555, NOSE_Y + .038, 1.09), .004, 'HeadLens', .002, rot=Euler((0, 0, math.pi)), back=False)
        box(b, (side * .79, NOSE_Y + .012, 1.10), (.06, .02, .09), 'Amber', .004)
        box(b, (side * .45, NOSE_Y + .05, .72), (.07, .10, .09), 'DashBlack', .004)            # bumper irons
    box(b, (0, NOSE_Y + .12, .72), (1.80, .075, .15), 'Steel', .012, 2)
    for x in (-.62, -.45, .45, .62): rivet(b, (x, NOSE_Y + .158, .72), (0, 1, 0), .012, 'Steel')
    plate(b, rrect(1.40, .25, .03), (0, NOSE_Y + .03, 1.09), .02, 'Cream', .004, rot=Euler((0, 0, math.pi)), inner=rrect(1.36, .215, .02), back=False)
    box(b, (0, NOSE_Y - .01, .60), (1.20, .05, .10), 'DashBlack', .01, rot=Euler((math.radians(-30), 0, 0)))   # skid plate
    for x in (-.30, .30): box(b, (x, NOSE_Y + .17, .70), (.03, .05, .09), 'Steel', .006)       # tow hooks
    # tail: gate, lamps, bumper, spare carrier
    box(b, (0, TAIL_Y + .02, 1.01), (1.66, .05, .74), 'Cream', .012, 2)
    plate(b, rrect(1.30, .50, .03), (-.02, TAIL_Y - .008, 1.03), .006, 'Cream', .003, rot=Euler((0, 0, 0)))
    box(b, (-.30, TAIL_Y - .016, 1.21), (.12, .014, .03), 'Steel', .003)
    for x in (-.55, .05): box(b, (x, TAIL_Y - .012, .665), (.09, .016, .05), 'Steel', .003)   # gate hinges
    lathe(b, [(.045, 0), (.045, .012), (.038, .02), (0, .02)], (-SIDE_X, -1.85, 1.28), (-1, 0, 0), 16, 'Steel', wear=.4)   # fuel filler
    tube(b, [(.30, -1.2, .42), (.30, -1.9, .42), (.34, TAIL_Y - .12, .44)], .028, 8, 'Steel')   # exhaust
    lathe(b, [(.022, 0), (.022, .03), (.012, .04), (.012, .10), (.006, .11), (0, .11)], (.76, -1.80, BELT_Z), (0, 0, 1), 10, 'Steel', wear=.3)  # CB whip base
    tube(b, [(.76, -1.80, BELT_Z + .10), (.76, -1.81, BELT_Z + .7), (.76, -1.84, BELT_Z + 1.45)], .003, 5, 'Steel', radii=[.004, .003, .002])
    for side in (-1, 1):
        box(b, (side * .755, TAIL_Y - .012, 1.18), (.085, .02, .10), 'Amber', .004)
        box(b, (side * .755, TAIL_Y - .012, 1.07), (.085, .02, .11), 'TailRed', .004)
    box(b, (0, TAIL_Y - .10, .72), (1.80, .07, .14), 'Steel', .012, 2)
    box(b, (SPARE.x, TAIL_Y - .05, SPARE.z - .2), (.20, .10, .52), 'Steel', .006)
    # load bed with pressed ribs
    box(b, (0, -1.54, .955), (1.60, .80, .03), 'Cream', .004)
    for i in range(9): box(b, (-.56 + i * .14, -1.54, .974), (.045, .74, .008), 'Cream', .003)
    box(b, (0, -1.15, .78), (1.60, .03, .38), 'Cream', .004)
    # roll bar, braces and the rear rack
    r, y, x = .036, -1.19, .735; hoop = [(-x, y, BELT_Z - .02), (-x, y, 2.10)]
    for i in range(1, 6):
        a = math.pi * i / 12; hoop.append((-x + .15 * (1 - math.cos(a)), y, 2.10 + .15 * math.sin(a)))
    for i in range(5, -1, -1):
        a = math.pi * i / 12; hoop.append((x - .15 * (1 - math.cos(a)), y, 2.10 + .15 * math.sin(a)))
    hoop.append((x, y, BELT_Z - .02))
    tube(b, hoop, r, 12, 'Steel')
    for side in (-1, 1):
        tube(b, [(side * .71, y - .01, 2.06), (side * .74, -1.52, 1.72), (side * .755, -1.88, BELT_Z)], .028, 10, 'Steel')
        box(b, (side * x, y, BELT_Z - .02), (.11, .11, .012), 'Steel', .003)
        tube(b, [(side * .76, y, 1.58), (side * .76, -1.90, 1.58)], .016, 8, 'Steel')
        for py in (-1.44, -1.68, -1.90): tube(b, [(side * .76, py, BELT_Z), (side * .76, py, 1.58)], .014, 8, 'Steel')
    tube(b, [(-.76, -1.90, 1.58), (.76, -1.90, 1.58)], .016, 8, 'Steel')
    # chassis, axles
    for side in (-1, 1): box(b, (side * .40, (NOSE_Y + TAIL_Y) / 2, .50), (.07, NOSE_Y - TAIL_Y - .1, .11), 'DashBlack', .01)
    for end in ('F', 'R'):
        cyl(b, (-.66, HUB_Y[end], HUB_Z), (.66, HUB_Y[end], HUB_Z), .045, 12, 'DashBlack')
        lathe(b, [(0, -.11), (.07, -.10), (.125, -.04), (.125, .04), (.07, .10), (0, .11)], (.16, HUB_Y[end], HUB_Z), (0, 1, 0), 14, 'DashBlack')
        for side in (-1, 1):                                              # leaf springs
            box(b, (side * .52, HUB_Y[end], HUB_Z + .08), (.06, 1.0, .03), 'DashBlack', .004)
    return b


def render(tag):
    """The three cab stills from jeep2_cab.py plus one three-quarter exterior (four stills, EEVEE)."""
    bpy.ops.mesh.primitive_plane_add(size=60, location=(0, 0, 0))
    K.render(tag, extra=[('ext-34', (-4.2, 4.6, 2.5), (0, -.1, .95), 40)])


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--out', type=Path, default=K.OUT); ap.add_argument('--render', default='')
    ap.add_argument('--no-export', action='store_true'); ap.add_argument('--bake', action='store_true')
    ap.add_argument('--bake-preview', type=int, default=0, help='small bake size for a pipeline test')
    ap.add_argument('--bake-group', default='', help='bake only this group and stop (keeps each Blender run short)')
    ap.add_argument('--bake-reuse', action='store_true', help='use the group textures already baked; no baking')
    ap.add_argument('--bake-pass', default='', help='with --bake-group: comma list of base,rough,metal,normal,ao (one short run each for 4K)')
    opt = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
    K.OUT = opt.out; K.LABELS.update(json.loads((K.OUT / 'labels.json').read_text()))
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    mats = K.materials()
    K.build_dash(); K.build_controls(); K.build_steering(); K.build_faces(); K.build_seats(); build_body(); build_wheels()
    rows = K.emit(mats); K.anchors(rows)
    K.GROUPS.pop('Shell'); K.GROUPS['Body'] = (4096, ('Body',)); K.GROUPS['Wheels'] = (2048, ('WheelFR',), ('WheelFL', 'WheelRL', 'WheelRR', 'SpareWheel'))
    K.unwrap(); baked = {}
    if opt.bake_group:
        K.bake(opt.bake_preview, only=opt.bake_group, kinds=opt.bake_pass.split(',') if opt.bake_pass else None); return
    if opt.bake or opt.bake_preview or opt.bake_reuse:
        baked = K.bake(opt.bake_preview, reuse=opt.bake_reuse)
        for name, row in rows.items(): row['materials'] = [s.material.name for s in bpy.data.objects[name].material_slots]
    body = dict(wheels={name: dict(part=PREFIX + 'Wheel' + name, hub_three_m=K.three((side * HUB_X, HUB_Y[end], HUB_Z)), rolling_radius_m=TYRE_R,
                                   spin_axis_three=[1, 0, 0], mesh_pivot='hub') for name, (side, end) in WHEELS.items()},
                headlamps_three_m=[K.three((s * .555, NOSE_Y + .04, 1.09)) for s in (-1, 1)],
                tail_lamps_three_m=[K.three((s * .755, TAIL_Y - .02, 1.07)) for s in (-1, 1)],
                side_mirrors=dict(slots=['MI_JeepMirrorGlass_L', 'MI_JeepMirrorGlass_R'], centres_three_m=[[-.876, 1.665, -.12], [.876, 1.665, -.12]]),
                lamp_slots=['M_Jeep2_HeadLens', 'M_Jeep2_Amber', 'M_Jeep2_TailRed'], decal='textures/T_Jeep2_Decal.png',
                bounds_blender_m=dict(length=[TAIL_Y - .29, NOSE_Y + .16], half_width=.90, roll_bar_top=2.29))
    (K.OUT / 'anchors-body.json').write_text(json.dumps(body, indent=1))
    bpy.ops.wm.save_as_mainfile(filepath=str(K.OUT / 'jeep2-full.blend'))
    if not opt.no_export:
        data = json.loads((K.OUT / 'anchors.json').read_text()); data['body'] = body; data['parts'] = rows
        (K.OUT / 'anchors.json').write_text(json.dumps(data, indent=1)); K.deliver(rows, baked)
    ext = sum(r['triangles'] for n, r in rows.items() if 'Wheel' in n or n.endswith('Body'))
    print('S47_JEEP2_BODY', json.dumps({n: r['triangles'] for n, r in rows.items() if 'Wheel' in n or n.endswith('Body')}), 'exterior_total', ext,
          'all', sum(r['triangles'] for r in rows.values()), flush=True)
    if opt.render: render(opt.render)


if __name__ == '__main__':
    main()
