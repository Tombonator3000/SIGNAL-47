"""Build the original Caliche sale props. Blender: -b -P prepare_goods.py -- OUTPUT_DIR."""
from math import cos, pi, sin
from pathlib import Path
import sys

import bpy


class GoodsMesh:
    """Coordinates are centimetres, centred on the bottom of a package."""

    def __init__(self):
        self.vertices = []
        self.faces = []
        self.surface = []
        self.uv = []
        self.smooth = []

    def face(self, vertices, material, uv=None, smooth=False):
        self.faces.append(tuple(vertices))
        self.surface.append(material)
        # Plain surfaces still get a non-degenerate tangent space on import.
        self.uv.append(uv or [(.5+.45*cos(2*pi*i/len(vertices)), .5+.45*sin(2*pi*i/len(vertices)))
                              for i in range(len(vertices))])
        self.smooth.append(smooth)

    def rings(self, profile, sides, material, sample, smooth=True):
        """Each row is (height, x radius, y radius, x offset, y offset)."""
        start = len(self.vertices)
        for z, rx, ry, x, y in profile:
            for j in range(sides):
                u = j / sides
                sx, sy = sample(u)
                self.vertices.append((x + rx * sx, y + ry * sy, z))
        for i in range(len(profile) - 1):
            for j in range(sides):
                k = (j + 1) % sides
                a = start + i * sides
                mat, uv = material(i, j, self.vertices[a+j], self.vertices[a+k])
                self.face((a+j, a+k, a+k+sides, a+j+sides), mat, uv, smooth)
        return start, start + (len(profile) - 1) * sides

    def cap(self, start, sides, material, reverse, width, depth, tile=0):
        ids = list(range(start, start + sides))
        if reverse:
            ids.reverse()
        uv = [(0.5 + self.vertices[j][0] / width,
               tile + 0.5 + self.vertices[j][1] / depth) for j in ids]
        self.face(ids, material, uv)

    def finish(self, name):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata([tuple(v * 0.01 for v in p) for p in self.vertices], [], self.faces)
        assert not mesh.validate(), name
        for mat in dict.fromkeys(self.surface):
            if mat not in bpy.data.materials:
                bpy.data.materials.new(mat)
            mesh.materials.append(bpy.data.materials[mat])
        layer = mesh.uv_layers.new(name="Packaging")
        for polygon, material, uv, smooth in zip(mesh.polygons, self.surface, self.uv, self.smooth):
            polygon.material_index = mesh.materials.find(material)
            polygon.use_smooth = smooth
            for index, coord in zip(polygon.loop_indices, uv):
                layer.data[index].uv = coord
        mesh.update()
        mesh.calc_loop_triangles()
        assert 10 < len(mesh.loop_triangles) <= 3200, (name, len(mesh.loop_triangles))
        assert all(p.area > 1e-12 for p in mesh.polygons), name
        assert abs(min(v.co.z for v in mesh.vertices)) < 0.00001, name
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.collection.objects.link(obj)
        # Irregular cartons keep flat printed panels even where adjacent edges are rounded.
        mod = obj.modifiers.new("Weighted normals", "WEIGHTED_NORMAL")
        mod.keep_sharp = True
        return obj


PRINT, CARD, PAPER = "Print", "Card", "Paper"
SILVER, DARK, BRASS = "Aluminium", "Recess", "Brass"
RED, PLASTIC, CANVAS, STITCH, RUBBER = "CellRed", "Blister", "Canvas", "Stitch", "Rubber"


def circle(u):
    return cos(2 * pi * u), sin(2 * pi * u)


def corners(u):
    # Half-width/depth coordinates of an eight-sided, bevelled carton.
    return ((1, .93), (.93, 1), (-.93, 1), (-1, .93),
            (-1, -.93), (-.93, -1), (.93, -1), (1, -.93))[int(u * 8)]


def carton(mesh, w, d, h, *, cover=False, flex=False, offset=(0, 0, 0),
           material=PRINT, print_edge=False):
    x, y, z = offset
    edge = min(.24, h*.20)
    if flex:
        profile = [(0, .90, .22), (.26, .98, .28), (.66, 1, .72), (.99, .97, .99),
                   (h*.49, .98, 1), (h-1.0, 1, .94), (h-.48, 1, .35), (h, .94, .24)]
    else:
        profile = [(0, .97, .94), (edge, 1, 1), (h-edge, 1, 1), (h, .97, .94)]

    def panels(i, j, a, b):
        if material != PRINT:
            return material, None
        if cover:
            return (PRINT, [(0, 1.72), (1, 1.72), (1, 1.28), (0, 1.28)]) if print_edge and j == 3 else (PAPER, None)
        if j not in (1, 3, 5, 7):
            return CARD, None
        tile = 0 if j == 1 else 1
        along = 0 if j in (1, 5) else 1
        sign = -1 if j in (1, 7) else 1
        u0 = .5 + sign*(a[along]-offset[along])/(w if along == 0 else d)
        u1 = .5 + sign*(b[along]-offset[along])/(w if along == 0 else d)
        v0, v1 = [tile+.04+.92*profile[k][0]/h for k in (i, i+1)]
        return PRINT, [(u0,v0), (u1,v0), (u1,v1), (u0,v1)]

    radii = [(z+zz, w*sx/2, d*sy/2, x, y) for zz, sx, sy in profile]
    lo, hi = mesh.rings(radii, 8, panels, corners, smooth=False)
    top = PRINT if cover else (CARD if material == PRINT else material)
    mesh.cap(lo, 8, material if material != PRINT else CARD, True, w, d)
    mesh.cap(hi, 8, top, False, w, d)


def lathe(mesh, profile, material, sides=32, *, offset=(0, 0, 0), close=True):
    x, y, z = offset
    def bands(i, j, a, b):
        mat = material[i] if isinstance(material, list) else material
        if mat != PRINT:
            return mat, None
        # One legible label on each side and a seam between them.
        u0, u1 = 2*(j % (sides//2))/sides, 2*(j % (sides//2)+1)/sides
        h0, h1 = profile[1][0], profile[-3][0]
        v0 = min(.98, max(.02, (profile[i][0]-h0)/(h1-h0)))
        v1 = min(.98, max(.02, (profile[i+1][0]-h0)/(h1-h0)))
        return mat, [(u0,v0),(u1,v0),(u1,v1),(u0,v1)]

    lo, hi = mesh.rings([(z+zz,r,r,x,y) for zz,r in profile], sides, bands, circle)
    if close:
        end = material[-1] if isinstance(material, list) else material
        mesh.cap(lo, sides, end, True, 20, 20)
        mesh.cap(hi, sides, end, False, 20, 20)


def loop(mesh, center, outer, inner, thickness, material, *, sides=24, flatten=1):
    x, y, z = center
    profile = [(0,outer*.98), (.18,outer), (.82,outer), (1,outer*.98),
               (1,inner*1.035), (.86,inner), (.14,inner), (0,inner*1.035), (0,outer*.98)]
    def band(i, j, a, b):
        uv = None
        if i == 3 and material == PRINT:
            u0, u1 = circle(j/sides), circle((j+1)/sides)
            radii = (outer*.98, outer*.98, inner*1.035, inner*1.035)
            uv = [(.5+ux*r/(2*outer), .5+uy*r/(2*outer))
                  for (ux,uy),r in zip((u0,u1,u1,u0),radii)]
        return material if i == 3 else (RUBBER if material == PRINT else material), uv
    mesh.rings([(z+t*thickness,r,r*flatten,x,y) for t,r in profile], sides, band, circle)


def drink_can(mesh, radius, h, tab):
    r = radius
    profile = [(0,.79*r), (.15,.91*r), (.48,.96*r), (.82,r), (h-1.48,r),
               (h-.77,.95*r), (h-.43,.86*r), (h-.15,.86*r), (h,.82*r),
               (h-.07,.77*r), (h-.31,.74*r), (h-.32,.68*r)]
    mats = [SILVER,SILVER,SILVER,PRINT,PRINT,(PRINT if tab else SILVER),
            SILVER,SILVER,SILVER,SILVER,SILVER]
    lathe(mesh, profile, mats, sides=48)
    # Stamped rings catch light across the lid and separate it from the rolled rim.
    loop(mesh, (0,0,h-.305), r*.595, r*.575, .052, SILVER, sides=32)
    loop(mesh, (0,0,h-.296), r*.535, r*.518, .025, DARK, sides=32)
    if tab:
        loop(mesh, (0,-.52,h-.27), .67, .33, .11, SILVER, sides=16, flatten=1.24)
        lathe(mesh, [(0,.23),(.045,.23),(.063,.18)], DARK, 16, offset=(0,.18,h-.32))
        loop(mesh, (0,.98,h-.31), .66, .61, .03, DARK, sides=20, flatten=.64)
    else:
        # Embossed seam and recessed centre on a period steel quart oil can.
        loop(mesh, (0,0,h-.32), r*.49, r*.475, .06, DARK)


def batteries(mesh):
    carton(mesh, 11, .20, 8, offset=(0,-.35,0))
    for x in (-1.06,1.06):
        y = .84
        # Top-button, nickel collars and red cell jackets.
        lathe(mesh, [(0,.65),(.16,.73),(.45,.74),(4.85,.74),(5.08,.68),
                     (5.08,.32),(5.31,.30)], [SILVER,SILVER,RED,SILVER,SILVER,BRASS],
              24, offset=(x,y,1))
        # Clear thermoformed dome, with straight sides and an enlarged radius at each end.
        first=len(mesh.vertices)
        z_centre=3.64
        def blister_outline(u):
            a,b=circle(u)
            return a, .69*max(-1.,min(1.,b*4.))+.31*b

        profile=[(0.,.91,2.84,x,0.),(.38,.91,2.84,x,0.),(1.41,.83,2.77,x,0.),
                 (1.76,.67,2.61,x,0.),(1.88,.51,2.42,x,0.)]
        lo,hi=mesh.rings(profile,24,lambda *unused:(PLASTIC,None),blister_outline)
        mesh.cap(lo,24,PLASTIC,True,2,6)
        mesh.cap(hi,24,PLASTIC,False,2,6)
        mesh.vertices[first:]=[(vx,vz-.10,z_centre-vy) for vx,vy,vz in mesh.vertices[first:]]
    # Punched hang-slot edge and dark recess on the card.
    carton(mesh, 1.74,.06,.40, material=DARK, offset=(0,-.20,7.15))


def booklet(mesh, w, d, h):
    carton(mesh,w-.24,d-.28,h-.23,material=PAPER,offset=(.035,.01,.12))
    carton(mesh,w,d,.11,material=PAPER)
    carton(mesh,w,d,.12,cover=True,offset=(0,0,h-.12))
    carton(mesh,.36,d,h-.22,material=CARD,offset=(-w/2+.18,0,.105))
    for z in (h*.26,h*.46,h*.66):
        carton(mesh,w-.65,.035,.035,material=CARD,offset=(.10,d/2-.13,z))


def postcards(mesh):
    booklet(mesh, 14.5, 9.8, 1.15)
    carton(mesh, 14.6, 2.3, .14, cover=False,material=CARD,offset=(0,-3.55,1.15))


def gloves(mesh):
    carton(mesh,14,10,.22,cover=True)
    # Palm and separate fingers form a recognisable folded pair inside the paper band.
    for dx,dy,z in ((-.25,-.25,.21),(1.45,.72,1.32)):
        carton(mesh,7.2,6,1.1,material=CANVAS,offset=(dx,dy,z))
        for i, reach in enumerate((2.0,2.6,3.0,2.3)):
            carton(mesh,1.44,reach, .87, material=CANVAS,
                   offset=(dx+(i-1.5)*1.57,dy+3+reach*.29,z+.12))
        carton(mesh,2.3,2.6,.83,material=CANVAS,offset=(dx-3.25,dy+.95,z+.10))
        carton(mesh,6.4,.08,.075,material=STITCH,offset=(dx,dy-2.45,z+1.07))
    carton(mesh,9.1,4.6,.17,cover=True,offset=(.62,-.65,2.415))


def folded_box(mesh,w,d,h):
    carton(mesh,w,d,h)
    # The two tucked paperboard flaps meet at the centre seam.
    for direction in (-1,1):
        carton(mesh,w*.93,d*.449,.068,material=PAPER,offset=(0,direction*d*.227,h-.027))
    carton(mesh,.046,.034,h*.90,material=CARD,offset=(w*.452,d*.499,h*.048))


def peanut_bag(mesh):
    carton(mesh,10.2,3.8,14.6,flex=True)
    for z in (.16,14.28):
        for j in range(21):
            carton(mesh,.18,.14,.2,material=CARD,offset=((j-10)*.42,.52,z))


def hose_tape(mesh):
    loop(mesh,(0,0,0),5.1,2.24,3.2,PRINT,sides=40)
    loop(mesh,(0,0,.13),2.39,2.20,3.0,PAPER,sides=32)
    for z in (.24, .43, 2.84):
        loop(mesh,(0,0,z),5.135,5.07,.047,RUBBER,sides=32)


def spark_plug(mesh: GoodsMesh) -> None:
    # A clear service-parts blister shows the ceramic ribs, steel hex and threaded base.
    carton(mesh, 9.8, 3.8, .31, cover=True)
    first = len(mesh.vertices)
    thread = [(0,.25),(.22,.31),(.24,.47)]
    for z in (.37,.62,.87,1.12,1.37,1.62,1.87):
        thread.extend([(z,.47),(z+.035,.51),(z+.085,.47)])
    lathe(mesh, [*thread,(2.1,.56)], SILVER, 16)
    lathe(mesh, [(2.04,.57),(2.17,.75),(2.66,.75),(2.80,.56)], SILVER, 6)
    ceramic = [(2.75,.43),(3.25,.36)]
    for z in (3.38,3.72,4.06,4.40,4.74):
        ceramic.extend([(z,.36),(z+.045,.47),(z+.125,.36)])
    lathe(mesh, [*ceramic,(5.9,.29),(6.08,.25)], PAPER, 16)
    lathe(mesh, [(6.02,.24),(6.32,.24),(6.39,.17),(6.61,.17)], BRASS, 16)
    # Lay the plug lengthwise, with the electrode at the open end of the package.
    for i in range(first, len(mesh.vertices)):
        x, y, z = mesh.vertices[i]
        mesh.vertices[i] = (z - 2.75, y, 1.19 - x)
    carton(mesh, .62, .16, .22, material=SILVER, offset=(-2.93,.24,1.07))
    carton(mesh, .15, .36, .22, material=SILVER, offset=(-3.18,.16,1.07))
    carton(mesh, 7.7, 2.27, 1.76, material=PLASTIC, offset=(.25,0,.29))


def mint_gum(mesh: GoodsMesh) -> None:
    # An overwrap with exposed folded foil at either end of the paper sleeve.
    carton(mesh, 7.61, 2.68, 1.24, material=PAPER)
    for direction in (-1, 1):
        carton(mesh, .69, 2.66, 1.25, material=SILVER, offset=(3.58*direction,0,.015))
        carton(mesh, .40, 1.97, .065, material=PAPER, offset=(3.75*direction,0,1.235))
    carton(mesh, 7.05, 2.82, 1.30, cover=True)
    carton(mesh, 6.82, .07, .16, material=PAPER, offset=(0,-1.39,.27))


def sunflower_seeds(mesh: GoodsMesh) -> None:
    # The heat seals remain narrow while the centre panel bulges around the kernels.
    carton(mesh, 10, 4, 13, flex=True)
    for z in (.19, 12.69):
        for j in range(18):
            carton(mesh, .17, .13, .15, material=PAPER, offset=((j-8.5)*.48,.48,z))


def saro_control_fuse(mesh: GoodsMesh) -> None:
    carton(mesh, 9.4, 4.3, .3, cover=True)
    for w, x, material in ((3.35, .45, PAPER), (.62, -1.48, SILVER), (.62, 2.38, SILVER)):
        carton(mesh, w, 1.15, 1.02, material=material, offset=(x,.25,.29))
    carton(mesh, 5.8, 1.65, 1.59, material=PLASTIC, offset=(.45,.25,.3))


def saro_film(mesh: GoodsMesh) -> None:
    folded_box(mesh, 4.2, 4.1, 6)


def saro_relay(mesh: GoodsMesh) -> None:
    carton(mesh, 7.5, 5.4, .44, cover=True)
    carton(mesh, 4.5, 3.4, 3.42, material=DARK, offset=(.5,0,.45))
    for y in (-.85, 0, .85):
        carton(mesh, .75, .37, .19, material=BRASS, offset=(-1.92,y,.45))
    carton(mesh, 5.65, 4.15, 3.87, material=PLASTIC, offset=(.25,0,.43))


def saro_foil(mesh: GoodsMesh) -> None:
    # The bright crease at the lid is the visible cut edge of the roll.
    folded_box(mesh, 18, 4, 4.11)
    carton(mesh, 16.55, .23, .09, material=SILVER, offset=(0,1.63,4.11))


PRODUCTS = {
    "ChileCrackers": lambda m: folded_box(m,12,5.8,17.5),
    "AABatteries": batteries,
    "RoadAtlas": lambda m: booklet(m,22.5,16.4,1.1),
    "WorkGloves": gloves,
    "MotorOil": lambda m: drink_can(m,5.1,15.3,False),
    "Cola": lambda m: drink_can(m,3.4,12.3,True),
    "LampFuse": lambda m: folded_box(m,9.2,4.4,3.6),
    "Postcards": postcards,
    "HoseTape": hose_tape,
    "Peanuts": peanut_bag,
    "FlashlightBulb": lambda m: folded_box(m,5.4,5.1,6.6),
    "SparkPlug": spark_plug,
    "OrangeSoda": lambda m: drink_can(m,3.4,12.3,True),
    "MintGum": mint_gum,
    "SunflowerSeeds": sunflower_seeds,
    "SaroControlFuse": saro_control_fuse,
    "SaroFilm": saro_film,
    "SaroRelay": saro_relay,
    "SaroFoil": saro_foil,
}


def main():
    output = Path(sys.argv[sys.argv.index("--") + 1])
    output.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # FBX carries local detail at 1 cm per Blender unit in Unreal's asset importer.
    bpy.context.scene.unit_settings.system = "METRIC"
    for suffix, build in PRODUCTS.items():
        name = "SM_CalicheGoods_" + suffix
        mesh = GoodsMesh()
        build(mesh)
        obj = mesh.finish(name)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=str(output / (name + ".fbx")),
                                 use_selection=True, object_types={"MESH"},
                                 axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE",
                                 bake_space_transform=False, global_scale=1.0)
        obj.select_set(False)
        print(name, len(obj.data.loop_triangles), tuple(round(v*100, 2) for v in obj.dimensions), flush=True)


if __name__ == "__main__":
    main()
