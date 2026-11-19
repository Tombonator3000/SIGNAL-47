"""Mesa Diner V2: clean exterior materials for the Tripo shell (Tom 19 Nov 2026: "imprints of windows and a door on the building
that don't line up with the real windows and doors"). Unreal Python, editor only.

The Tripo shell (SM_MesaV2_Shell, one slot, M_MesaV2_Tripo) carries a baked albedo with painted windows and doors that the
measured plan (plan.py) put elsewhere, and prepare.py cut the shell's recessed openings away as "inside" faces, so where the Tripo
had a recess the walls' inner leaf (SM_MesaV2_Walls, M_Mesa_WallCream) shows through from outside as a cream door or window.

  M_MesaV2_ShellClean  replaces the shell's slot (S47MesaDinerV2::Apply): no baked openings. Every surface is projected from the
                       mesh's own frame (its local position, metres; the shell is never rotated or scaled), three ways by its
                       normal, so the atlas UVs do not matter and nothing stretches. By height: a darker wainscot under the teal
                       band (the band itself is the shell's own relief), warm tan stucco up to the roof's underside, the diner's red
                       paint on the fascia and soffit above it, tar and gravel on the roof's top faces.
  M_MesaV2_LeafClean   replaces the walls' M_Mesa_WallCream slot: M_Mesa_WallCream's own flat cream (Tools/mesadiner/materials.py)
                       inside, and the same stucco only on the inner leaf's outward faces at the outer walls (the faces seen
                       through the shell's holes); the kitchen wall and the toilet partition stay cream on both sides.

Textures: the town look set's stucco_tan (3 m) and stucco_ext ORH (Content/TownRemodel/_Look/Textures, CC0 and Tom's), roof_tar,
and the old diner's own T_M_Mesa_PaintRed.

    python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
      <project>/Signal47.uproject -run=pythonscript -script=$PWD/shell_material.py -unattended -nop4 -nosplash -NullRHI -NoSound

Writes /Game/MesaDiner/Materials/M_MesaV2_ShellClean and M_MesaV2_LeafClean; a FAIL is logged as "S47 SHELL MATERIAL FAIL".
"""
import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
S = unreal.MaterialSamplerType
DEST = '/Game/MesaDiner/Materials'
LOOK = '/Game/TownRemodel/_Look/Textures/'
MESA = '/Game/MesaDiner/Materials/Textures/'
FAILS = []


def check(what, ok):
    if not ok:
        FAILS.append(what)
        unreal.log_error('S47 SHELL MATERIAL FAIL ' + what)
    return ok


def linear(rgb):
    return [((c / 255) / 12.92 if c / 255 <= .04045 else ((c / 255 + .055) / 1.055) ** 2.4) for c in rgb]


class G:
    def __init__(self, name):
        self.path = DEST + '/' + name
        self.mat = E.load_asset(self.path) if E.does_asset_exist(self.path) else T.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
        for old in list(M.get_material_expressions(self.mat)):
            M.delete_material_expression(self.mat, old)
        self.mat.set_editor_property('used_with_nanite', True)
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


def exterior(g):
    """The clean exterior: (base colour, roughness, ambient occlusion) nodes, and the mesh's own position (metres) and normal."""
    # (LocalPosition: the mesh's own frame, from its pivot at the site origin; ObjectPositionWS would be the bounds' centre)
    p = g.div(g.node(unreal.MaterialExpressionLocalPosition), g.const(100.0))
    px, py, pz = g.mask(p, r=True), g.mask(p, g=True), g.mask(p, b=True)
    n = g.node(unreal.MaterialExpressionVertexNormalWS)
    an = g.one(unreal.MaterialExpressionAbs, n)
    w = g.mul(an, an)
    w = g.mul(w, w)
    w = g.div(w, g.add(g.add(g.mask(w, r=True), g.mask(w, g=True)), g.mask(w, b=True)))
    wx, wy, wz = g.mask(w, r=True), g.mask(w, g=True), g.mask(w, b=True)

    def tri(asset, tile_m, sampler):
        """Three projections from the mesh's frame, blended by the normal: no atlas UVs, no stretch."""
        k = g.const(1.0 / tile_m)
        sx = g.tex(asset, g.mul(g.op(unreal.MaterialExpressionAppendVector, py, pz), k), sampler)
        sy = g.tex(asset, g.mul(g.op(unreal.MaterialExpressionAppendVector, px, pz), k), sampler)
        sz = g.tex(asset, g.mul(g.op(unreal.MaterialExpressionAppendVector, px, py), k), sampler)
        return g.add(g.add(g.mul(sx, wx, 'RGB'), g.mul(sy, wy, 'RGB')), g.mul(sz, wz, 'RGB'))

    h = pz
    stucco = g.mul(tri(LOOK + 'T_TRL_stucco_tan_BC', 3.0, S.SAMPLERTYPE_COLOR), g.vector('WallTint', (0.90, 0.82, 0.72)))
    orh = tri(LOOK + 'T_TRL_stucco_ext_orh_ORH', 2.0, S.SAMPLERTYPE_MASKS)
    red = g.mul(tri(MESA + 'T_M_Mesa_PaintRed_base_color', 2.0, S.SAMPLERTYPE_COLOR), g.vector('FasciaTint', (1.0, 1.0, 1.0)))
    tar = tri(LOOK + 'T_TRL_roof_tar_BC', 4.0, S.SAMPLERTYPE_COLOR)
    # wainscot: the stucco a shade darker under the shell's own teal band (dust and splash off the lot)
    under = g.sat(g.div(g.sub(g.scalar('WainscotTop', 1.0), h), g.const(0.02)))
    col = g.lerp(stucco, g.mul(stucco, g.scalar('WainscotShade', 0.82)), under)
    fascia = g.sat(g.div(g.sub(h, g.scalar('FasciaFrom', 3.18)), g.const(0.02)))
    col = g.lerp(col, red, fascia)
    nz = g.mask(n, b=True)
    top = g.mul(g.sat(g.div(g.sub(nz, g.const(0.70)), g.const(0.10))), fascia)   # the roof's top: faces looking up above the fascia's foot
    col = g.lerp(col, tar, top)
    rough = g.add(g.mul(g.mask(orh, g=True), g.const(0.35)), g.const(0.58))
    rough = g.lerp(rough, g.const(0.62), fascia)
    rough = g.lerp(rough, g.const(0.92), top)
    ao = g.lerp(g.mask(orh, r=True), g.const(1.0), fascia)
    return col, rough, ao, px, py, n


# the shell
g = G('M_MesaV2_ShellClean')
col, rough, ao, _, _, _ = exterior(g)
g.out(col, MP.MP_BASE_COLOR)
g.out(rough, MP.MP_ROUGHNESS)
g.out(ao, MP.MP_AMBIENT_OCCLUSION)
g.out(g.const(0.4), MP.MP_SPECULAR)
g.finish()

# the walls' inner leaf: cream inside, the exterior only on its outward faces at the outer walls
g = G('M_MesaV2_LeafClean')
col, rough, ao, px, py, n = exterior(g)
# the plan's centre (x 9, y 5) in the mesh's frame: local x = 2 - y, local y = 9 - x (metres)
dx, dy = g.sub(px, g.const(-3.0)), py
outward = g.sat(g.mul(g.add(g.mul(g.mask(n, r=True), dx), g.mul(g.mask(n, g=True), dy)), g.const(10.0)))
far = g.max(g.sat(g.mul(g.sub(g.one(unreal.MaterialExpressionAbs, dx), g.const(4.6)), g.const(20.0))),
            g.sat(g.mul(g.sub(g.one(unreal.MaterialExpressionAbs, dy), g.const(8.6)), g.const(20.0))))
ext = g.mul(outward, far)
cream = g.vector('Color', linear([190, 178, 147]))   # M_Mesa_WallCream (Tools/mesadiner/materials.py)
g.out(g.lerp(cream, col, ext), MP.MP_BASE_COLOR)
g.out(g.lerp(g.const(0.85), rough, ext), MP.MP_ROUGHNESS)
g.out(g.lerp(g.const(1.0), ao, ext), MP.MP_AMBIENT_OCCLUSION)
g.out(g.lerp(g.const(0.32), g.const(0.4), ext), MP.MP_SPECULAR)
g.finish()
unreal.log_warning('S47 SHELL MATERIAL %s (%d checks failed)' % ('PASS' if not FAILS else 'FAIL', len(FAILS)))
