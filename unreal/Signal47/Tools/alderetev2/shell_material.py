"""Alderete Farm V2: a clean wall material for the Tripo shell (ALDERETE-V2-20261119). Unreal Python, editor only.

Tom, 19 Nov 2026, on Mesa Diner V2: imprints of windows and doors on the building that are not where the real ones are. The Alderete
shell (SM_Alderete_Shell, one slot, M_Alderete_Tripo) has the same kind of baked albedo: pale door surrounds beside D01 and D02, a white
band under the eaves on the front, streaks where prepare.py stretched the atlas to 12 x 9 m. Its windows were matched to the plan
(the real ones are cut and framed), but the paint around them was not.

  M_Alderete_ShellClean  for the shell's slot (S47FarmWorld BuildBuildings swaps it in when it exists): on the four outer walls'
                         planes only (the shell's walls are flattened 5 mm outside the house's own, |x| 6.005 and |y| 4.505 m in the
                         mesh's frame, faces turned out along that axis; front and back 0.5 m either side up to the eaves, the sides
                         0.25 m up into the gables), plain stucco projected three ways from the mesh's own frame
                         (no atlas UVs, no stretch) with a darker wainscot under 0.35 m; everywhere else (roof, eaves, the veranda's
                         posts, beams and roof) the Tripo albedo as before. The albedo is not in this material: it is the texture
                         parameter TripoBC, which the game fills from /Game/Licensed (a dynamic instance), so nothing licensed is
                         referenced from a file in Git.

  M_Alderete_StructureClean  for the structure's M_Alderete_Plaster slot: the old house's worn plaster (T_M_House_Plaster,
                         projected from the mesh's frame) inside, and the same stucco on the outer walls'
                         outward faces (seen wherever the Tripo shell has no wall of its own: under the front eaves, beside D01).
                         Inner faces and reveals keep the plaster. Both test the normal in the mesh's own frame (a Transform node).

Textures: the town look set's stucco_tan (3 m) and stucco_ext ORH (Content/TownRemodel/_Look/Textures, CC0 and Tom's), as the diner.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
      <project>/Signal47.uproject -run=pythonscript -script=$PWD/shell_material.py -unattended -nop4 -nosplash -NullRHI -NoSound

Writes /Game/AldereteV2/Materials/M_Alderete_ShellClean and M_Alderete_StructureClean; a FAIL is logged as "S47 ALDERETE SHELL MATERIAL FAIL".
"""
import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
S = unreal.MaterialSamplerType
DEST = '/Game/AldereteV2/Materials'
LOOK = '/Game/TownRemodel/_Look/Textures/'
FAILS = []
# the shell's flattened walls in its own frame (metres): mesh (x, y) = plan (x - 6, -(y - 4.5)) after import, walls 5 mm proud
# (front and back: 0.5 m either side of the plane up to the eaves, where the Tripo upper storey stands proud; the sides 0.25 m, up into
# the gables)
WALL_X, WALL_Y, BAND_X, BAND_Y, TOP_X, TOP_Y = 6.005, 4.505, 0.25, 0.50, 6.70, 5.45
import os
FLOOR_TINT = tuple(float(v) for v in os.environ.get('S47_ALDERETE_FLOOR_TINT', '2.0,2.0,2.0').split(','))
ONLY = os.environ.get('S47_ALDERETE_ONLY', '')   # one material's name: leave the others as they are saved


def check(what, ok):
    if not ok:
        FAILS.append(what)
        unreal.log_error('S47 ALDERETE SHELL MATERIAL FAIL ' + what)
    return ok


class G:
    def __init__(self, name):
        self.path = DEST + '/' + name
        if not E.does_directory_exist(DEST):
            E.make_directory(DEST)
        self.mat = E.load_asset(self.path) if E.does_asset_exist(self.path) else T.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
        for old in list(M.get_material_expressions(self.mat)):
            M.delete_material_expression(self.mat, old)
        self.y = 0

    def node(self, cls, **props):
        self.y += 110
        n = M.create_material_expression(self.mat, cls, -1400, self.y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def link(self, a, out, b, pin):
        check('%s: %s.%s -> %s.%s' % (self.path, type(a).__name__, out, type(b).__name__, pin), M.connect_material_expressions(a, out, b, pin))
        return b

    def op(self, cls, a, b, aout='', bout=''):
        n = self.node(cls)
        self.link(a, aout, n, 'A')
        self.link(b, bout, n, 'B')
        return n

    def mul(self, a, b, aout='', bout=''): return self.op(unreal.MaterialExpressionMultiply, a, b, aout, bout)
    def add(self, a, b, aout='', bout=''): return self.op(unreal.MaterialExpressionAdd, a, b, aout, bout)
    def sub(self, a, b, aout='', bout=''): return self.op(unreal.MaterialExpressionSubtract, a, b, aout, bout)
    def div(self, a, b, aout='', bout=''): return self.op(unreal.MaterialExpressionDivide, a, b, aout, bout)
    def max(self, a, b): return self.op(unreal.MaterialExpressionMax, a, b)
    def const(self, v): return self.node(unreal.MaterialExpressionConstant, r=float(v))
    def scalar(self, name, v): return self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=float(v), group='Shell')
    def vector(self, name, rgb): return self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1), group='Shell')

    def lerp(self, a, b, alpha):
        n = self.node(unreal.MaterialExpressionLinearInterpolate)
        self.link(a, '', n, 'A')
        self.link(b, '', n, 'B')
        self.link(alpha, '', n, 'Alpha')
        return n

    def one(self, cls, a):
        n = self.node(cls)
        self.link(a, '', n, '')
        return n

    def sat(self, a): return self.one(unreal.MaterialExpressionSaturate, a)
    def abs(self, a): return self.one(unreal.MaterialExpressionAbs, a)

    def mask(self, a, r=False, g=False, b=False):
        n = self.node(unreal.MaterialExpressionComponentMask, r=r, g=g, b=b, a=False)
        self.link(a, '', n, '')
        return n

    def tex(self, asset, uv, sampler):
        t = E.load_asset(asset)
        check('texture ' + asset, isinstance(t, unreal.Texture2D))
        n = self.node(unreal.MaterialExpressionTextureSample, texture=t, sampler_type=sampler)
        self.link(uv, '', n, 'UVs')
        return n

    def out(self, a, prop):
        check('%s -> %s' % (self.path, prop), M.connect_material_property(a, '', prop))

    def finish(self):
        M.recompile_material(self.mat)
        check(self.path + ' saved', E.save_loaded_asset(self.mat))


g = px = py = pz = wx = wy = wz = None   # the material being built and its frame (clean() sets them)


def tri(asset, tile_m, sampler):
    """Three projections from the mesh's frame, blended by the normal: no atlas UVs, no stretch."""
    k = g.const(1.0 / tile_m)
    sx = g.tex(asset, g.mul(g.op(unreal.MaterialExpressionAppendVector, py, pz), k), sampler)
    sy = g.tex(asset, g.mul(g.op(unreal.MaterialExpressionAppendVector, px, pz), k), sampler)
    sz = g.tex(asset, g.mul(g.op(unreal.MaterialExpressionAppendVector, px, py), k), sampler)
    return g.add(g.add(g.mul(sx, wx, 'RGB'), g.mul(sy, wy, 'RGB')), g.mul(sz, wz, 'RGB'))


def near(c, plane, band):
    """1 within band of the plane |c| = plane, falling to 0 over 5 cm past it."""
    return g.sat(g.mul(g.sub(g.const(band), g.abs(g.sub(g.abs(c), g.const(plane)))), g.const(20.0)))


def below(top):
    """1 from 0.6 m under the floor up to top (metres), falling to 0 over 10 cm."""
    return g.mul(g.sat(g.mul(g.sub(g.const(top), pz), g.const(10.0))), g.sat(g.mul(g.add(pz, g.const(0.6)), g.const(10.0))))


def clean(name, base, base_rough, base_spec, band_x, band_y, top_x, top_y):
    """Stucco on the outward faces of the four outer walls' planes (the mesh's own frame), `base` (a node) everywhere else."""
    global g, px, py, pz, wx, wy, wz
    if ONLY and ONLY != name:
        return
    g = G(name)
    p = g.div(g.node(unreal.MaterialExpressionLocalPosition), g.const(100.0))
    px, py, pz = g.mask(p, r=True), g.mask(p, g=True), g.mask(p, b=True)
    # the normal in the mesh's own frame (the farm turns the house half round, and the Three-to-Unreal axes on top of that)
    n = g.node(unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
               transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    g.link(g.node(unreal.MaterialExpressionVertexNormalWS), '', n, '')
    an = g.abs(n)
    w = g.mul(an, an)
    w = g.mul(w, w)
    w = g.div(w, g.add(g.add(g.mask(w, r=True), g.mask(w, g=True)), g.mask(w, b=True)))
    wx, wy, wz = g.mask(w, r=True), g.mask(w, g=True), g.mask(w, b=True)
    nx, ny = g.mask(n, r=True), g.mask(n, g=True)
    facing_x = g.sat(g.mul(g.sub(g.mul(nx, g.one(unreal.MaterialExpressionSign, px)), g.const(0.6)), g.const(5.0)))   # out of the house along x
    facing_y = g.sat(g.mul(g.sub(g.mul(ny, g.one(unreal.MaterialExpressionSign, py)), g.const(0.6)), g.const(5.0)))
    wall = g.max(g.mul(g.mul(near(px, WALL_X, band_x), facing_x), below(top_x)), g.mul(g.mul(near(py, WALL_Y, band_y), facing_y), below(top_y)))
    stucco = g.mul(tri(LOOK + 'T_TRL_stucco_tan_BC', 3.0, S.SAMPLERTYPE_COLOR), g.vector('WallTint', (0.93, 0.87, 0.81)))
    orh = tri(LOOK + 'T_TRL_stucco_ext_orh_ORH', 2.0, S.SAMPLERTYPE_MASKS)
    under = g.sat(g.div(g.sub(g.scalar('WainscotTop', 0.35), pz), g.const(0.03)))
    stucco = g.lerp(stucco, g.mul(stucco, g.scalar('WainscotShade', 0.72)), under)
    g.out(g.lerp(base(), stucco, wall), MP.MP_BASE_COLOR)
    g.out(g.lerp(g.const(base_rough), g.add(g.mul(g.mask(orh, g=True), g.const(0.35)), g.const(0.58)), wall), MP.MP_ROUGHNESS)
    g.out(g.lerp(g.const(1.0), g.mask(orh, r=True), wall), MP.MP_AMBIENT_OCCLUSION)
    g.out(g.lerp(g.const(base_spec), g.const(0.4), wall), MP.MP_SPECULAR)
    g.finish()


def tripo():
    t = g.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name='TripoBC', group='Shell',
               texture=E.load_asset('/Engine/EngineResources/DefaultTexture'), sampler_type=S.SAMPLERTYPE_COLOR)
    g.link(g.node(unreal.MaterialExpressionTextureCoordinate), '', t, 'UVs')
    return g.mask(t, r=True, g=True, b=True)


# the shell: the Tripo albedo but on the walls
clean('M_Alderete_ShellClean', tripo, 0.88, 0.3, BAND_X, BAND_Y, TOP_X, TOP_Y)
# the structure's plaster (M_Alderete_Plaster: prepare.py MATS, 0.6 0.56 0.48 linear, roughness 0.9): its outer walls' outer faces are
# seen wherever the Tripo shell has no wall of its own (under the eaves at the front, beside the doors); they get the same stucco
# Inside, the one-storey house's own worn plaster (Lived/Farm, unreal/ArtSource/Lived/house), projected the same way at 2.5 m.
HOUSE = '/Game/Lived/Farm/Materials/Textures/'
clean('M_Alderete_StructureClean', lambda: g.mul(tri(HOUSE + 'T_M_House_Plaster_base_color', 2.5, S.SAMPLERTYPE_COLOR), g.vector('Plaster', (1.0, 1.0, 1.0))),
      0.9, 0.35, 0.06, 0.06, 5.60, 5.60)
# ALDERETE-V2-20261119 runde 2: the structure's floors and the deck's underside. M_House_Plank on the structure's UVs (a tile a metre)
# came out small and blotched; the same boards projected from the mesh's frame at the old house's 2 m, rougher, without the normal.
g = G('M_Alderete_PlankClean')
p = g.div(g.node(unreal.MaterialExpressionLocalPosition), g.const(100.0))
px, py, pz = g.mask(p, r=True), g.mask(p, g=True), g.mask(p, b=True)
n = g.node(unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
           transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
g.link(g.node(unreal.MaterialExpressionVertexNormalWS), '', n, '')
an = g.abs(n)
w = g.mul(an, an)
w = g.mul(w, w)
w = g.div(w, g.add(g.add(g.mask(w, r=True), g.mask(w, g=True)), g.mask(w, b=True)))
wx, wy, wz = g.mask(w, r=True), g.mask(w, g=True), g.mask(w, b=True)
# ALDERETE-V2-POLISH-20261120: the slot is the floors and the deck's underside, which is the ceiling downstairs. The boards are 3.5 %
# albedo (T_House_Plank_BC .205 sRGB), so overhead they took all the daylight and showed each fill lamp 30 cm under them as a streaked
# hot spot. Faces turned down get the one-storey house's ceiling instead: its plaster (64 %), dull. The floors keep the boards, lifted
# to worn wood (FloorTint).
board = g.mul(tri(HOUSE + 'T_M_House_Plank_base_color', 2.0, S.SAMPLERTYPE_COLOR), g.vector('FloorTint', FLOOR_TINT))
rough = tri(HOUSE + 'T_M_House_Plank_roughness', 2.0, S.SAMPLERTYPE_LINEAR_COLOR)
ceiling = g.mul(tri(HOUSE + 'T_M_House_Plaster_base_color', 2.5, S.SAMPLERTYPE_COLOR), g.vector('CeilingTint', (1.0, 1.0, 1.0)))
down = g.sat(g.mul(g.sub(g.mul(g.mask(n, b=True), g.const(-1.0)), g.const(0.5)), g.const(5.0)))   # the normal in the mesh's frame, z down
g.out(g.lerp(board, ceiling, down), MP.MP_BASE_COLOR)
g.out(g.lerp(g.add(g.mul(g.mask(rough, r=True), g.scalar('RoughScale', 0.3)), g.scalar('RoughFloor', 0.62)), g.const(0.92), down), MP.MP_ROUGHNESS)
g.out(g.lerp(g.const(0.25), g.const(0.3), down), MP.MP_SPECULAR)
g.finish()
unreal.log_warning('S47 ALDERETE SHELL MATERIAL %s (%d checks failed)' % ('PASS' if not FAILS else 'FAIL', len(FAILS)))
