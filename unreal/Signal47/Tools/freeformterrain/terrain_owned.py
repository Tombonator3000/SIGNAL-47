"""UnrealEditor-Cmd Python: T16-02 and T16-03 with what we already own (S47TerrainOwned.h; s47.look.RangeOwned, s47.look.FarmGround).

Tom 22 Nov: «Har vi ikke masse fjell og bakke texturer fra fab, Cosmos assets, og gratis Unreal assets?» Two materials, both in
/Game/Licensed/TerrainOwned (Content/Licensed is ignored by Git; /Game/Licensed is cooked whole). Only this script is in Git.

- M_S47_FarmGroundPatch (T16-03, part 'farm'): FAB's ground (M_Fab1116_FreeformGround, its graph untouched) made into a decal, the way
  roadedge/import_assets.py makes the road edge: the ground's own colour and roughness, laid straight down over the flats round the
  Alderete farm by S47TerrainOwned in 30 m tiles. The MID gives it much more crust and gravel than the ground has; where it shows is
  PATCH_HLSL: a field of PatchSpanM (170 m) from T_FF_Noise, turned off the axes and torn by a small one, inside PatchRegion and outside
  PatchYard (road-local metres from the world's by PatchOrigin), and none on a face that stands (the surface's slope from its screen
  derivatives: a post, a stem, a wall). A projected decal has no vertex colour (DeferredDecal.usf: 1): the ground's vertex shade is made
  here instead (SHADE_HLSL), the road's land's (roadTerrain.ts tint without its per-metre noise) or SARO's ring's (ShadeRing 1), as the
  corridor's PlainMesh already does. Run it again when M_Fab1116_FreeformGround changes, as the road edge.
- M_S47_FreeformRangeOwned (T16-02, part 'range'; used only with s47.look.RangeOwned 3): M_S47_FreeformRange's own graph
  (import_range.build_material, untouched), with the cliff's pattern on the rock's sides from the owned 8K sandstone (RouteNature's
  T_Huge_Canyon_Sandstone_Cliff_vcepbapga_8K_D) as the texture parameter OwnedCliffD. That texture is the scan's own UV atlas, made for
  SM_RN_Cliff_A, not a tiling surface: it is read through a mirrored window of its UV (OwnedWindowLo-OwnedWindowHi, .3-.7, the middle of
  the cliff's face; see it once in a picture and move the window if it falls on a seam), and the graph's fixed cliff mean is the
  texture's own last mip. The normals stay the range's (T_FF_RangeRock_N). The default (1) uses the sandstone where its UVs hold, on the
  scanned rocks S47TerrainOwned stands on the range's foot, and needs nothing from here.

Why d181's cook rejected M_S47_FarmGroundPatch ("vector swizzle 'w' / 'zw' is out of bounds", Material.ush, also in the ray-tracing decal
shaders): a VectorParameter's unnamed output pin is RGB, a float3. PatchRegion and PatchYard went into PATCH_HLSL on it and the code reads
Region.w and Yard.zw. They now go through an AppendVector of the colour and its 'A' pin (vec4 below), a real float4. M_S47_FreeformRangeOwned
was checked the same way: every vector-parameter input there is read .rgb only, its textures' alpha comes on the 'RGBA' pin; unchanged.
The material stays a deferred decal (the patch is projected, it needs the domain); there is no per-material switch for the ray-tracing
decal permutations, and they compile fine now that the swizzle is right.
L.recompile_material returns nothing (the old script's 'errors' was always empty), so finish() now fails loudly in two ways: lint() reads
every Custom node's code against the channel count of what is wired into each input (from the connections made in this run), and the
editor log is read from where the run began for 'Failed to compile Material' / errors on the material, after the shaders are finished.
(With -NullRHI the shader compile may not run; the lint is then what catches it. The cook is the final proof.)

Run it (the editor closed, no game, no other engine job), exact command:
  cd ~/SIGNAL-47/unreal/Signal47/Tools/freeformterrain   # or the same folder in the worktree that holds this script
  python3 ~/.claude/skills/signal47-nattskift/scripts/q.py ~/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \\
    ~/SIGNAL-47/unreal/Signal47/Signal47.uproject -run=pythonscript -script=$PWD/terrain_owned.py \\
    -unattended -nop4 -nosplash -NullRHI -NoSound
S47_TO_ONLY=farm or =range builds one; S47_TO_REPORT is the JSON report (default ~/scratch-bm/terrain-owned-report.json). Look for status
PASS_TERRAIN_OWNED and no 'Failed to compile Material' in the log. Touches nothing outside /Game/Licensed/TerrainOwned.
"""
import json
import os
from pathlib import Path
import re
import sys
import traceback

import unreal

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import import_ground_relief as G   # node, wire, custom, shared: the ground's own helpers
import import_range as R           # build_material (its main runs only with S47_FF_APPLY=1)

DEST = '/Game/Licensed/TerrainOwned'
OWNER = 'S47TerrainOwned_v1'
E = unreal.EditorAssetLibrary
L = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
F1, F2, F3 = (getattr(unreal.CustomMaterialOutputType, 'CMOT_FLOAT%d' % i) for i in (1, 2, 3))

GROUND = '/Game/Licensed/Fab20261116/Ground/M_Fab1116_FreeformGround'
PATCH = 'M_S47_FarmGroundPatch'
NOISE = '/Game/FreeformTerrain/T_FF_Noise'
CLIFF = '/Game/Licensed/RouteNature/Textures/T_Huge_Canyon_Sandstone_Cliff_vcepbapga_8K_D'
SKIN = 'M_S47_FreeformRangeOwned'
# make_range_rock.py's range_rock.json (linear means of the range's own scans), for build_material's format; the cliff's is replaced below
RANGE_MEANS = {'Cliff': [0.21328, 0.09148, 0.03364], 'Basalt': [0.04311, 0.0341, 0.02545]}

# The ground's vertex shade, for a decal that has none: the road's land (roadTerrain.ts: .8 + .12 sin cos, in road-local metres, its
# channels .98 and .95) or SARO's ring and corridor (Exterior.ts: .81 + .25 sin cos in SARO's own metres, the world's there).
SHADE_HLSL = """
float2 p = World.xy * 0.01;
float ring = 0.81 + 0.25 * sin(p.x * 0.013) * cos(p.y * 0.011);
float2 r = p - Origin.xy;
float road = 0.8 + 0.12 * sin(r.x * 0.013) * cos(r.y * 0.011);
float3 s = lerp(float3(road, road * 0.98, road * 0.95), float3(ring, ring, ring), Ring);
return lerp(VC.rgb, s, Plain);
"""

# Where the patch lies (0-1). No early return: the samples and the derivatives below must run on every pixel.
PATCH_HLSL = """
float2 p = World.xy * 0.01;
float2 r = p - Origin.xy;
float keep = smoothstep(0.0, max(Fade, 0.01), min(min(r.x - Region.x, Region.z - r.x), min(r.y - Region.y, Region.w - r.y)));
float2 d = max(max(Yard.xy - r, r - Yard.zw), float2(0.0, 0.0));
keep *= smoothstep(0.0, max(YardFade, 0.01), length(d));
float a = 0.61 + Seed * 1.7;
float2 q = float2(r.x * cos(a) - r.y * sin(a), r.x * sin(a) + r.y * cos(a));
float span = max(Span, 1.0);
float n1 = Texture2DSample(Noise, NoiseSampler, q / span + Seed * 0.37).g;
float n2 = Texture2DSample(Noise, NoiseSampler, float2(q.y, -q.x) / (span * 0.41) + Seed * 0.71).r;
float n3 = Texture2DSample(Noise, NoiseSampler, q / max(span * 0.07, 1.0) + Seed * 0.13).b;
float m = n1 * 0.6 + n2 * 0.3 + n3 * 0.1;
float o = smoothstep(Threshold - Soft, Threshold + Soft, m);
float3 n = cross(ddx(World), ddy(World));
float up = abs(n.z) / max(length(n), 0.000001);
o *= smoothstep(0.55, 0.85, up);
return saturate(o * keep * Opacity);
"""

# The atlas through a mirrored window: one pass of the window per tile of the range's own span, no seam where tiles meet.
WINDOW_HLSL = 'float2 m = abs(frac(UV * 0.5) * 2.0 - 1.0); return float2(Lo, Lo) + m * (Hi - Lo);'


def need(thing, what):
    if thing is None:
        raise RuntimeError('missing: ' + what)
    return thing


def owned_or_new(path):
    if E.does_asset_exist(path):
        if E.get_metadata_tag(E.load_asset(path), 'S47Owner') != OWNER:
            raise RuntimeError('not owned: ' + path)
        if not E.delete_asset(path):
            raise RuntimeError('could not replace ' + path)


def reachable(mat, start):
    """Every expression the given one reads from, itself included."""
    seen, stack, out = set(), [start], []
    while stack:
        n = stack.pop()
        if n is None or n.get_name() in seen:
            continue
        seen.add(n.get_name())
        out.append(n)
        stack.extend(i for i in L.get_inputs_for_material_expression(mat, n) if i is not None)
    return out


def scalar(mat, name, value, x, y):
    return G.node(mat, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=value)


def vector(mat, name, value, x, y):
    return G.node(mat, unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name, default_value=unreal.LinearColor(*value))


CONN = {}        # (destination expression name, input pin) -> (source expression, output pin), for what this run wired
LOG_START = {}
DEST_NODES = {}  # destination expression name -> expression
_connect0 = L.connect_material_expressions


def _recording_connect(a, out, b, pin):
    ok = _connect0(a, out, b, pin)
    if ok:
        CONN[(b.get_name(), str(pin))] = (a, str(out))
        DEST_NODES[b.get_name()] = b
    return ok


try:
    L.connect_material_expressions = staticmethod(_recording_connect)
except Exception:   # the lint then reports 'unavailable'; the log check still runs
    pass

CUSTOM_WIDTH = {F1: 1, F2: 2, F3: 3}
SWIZZLE = re.compile(r'\b([A-Za-z_]\w*)\.([xyzwrgba]{1,4})\b')


def width(expr, out):
    """How many channels the given output pin carries; None when not known (then it is not checked)."""
    t, out = type(expr).__name__, str(out)
    if out in ('R', 'G', 'B', 'A'):
        return 1
    if out == 'RGB':
        return 3
    if out == 'RGBA':
        return 4
    if t in ('MaterialExpressionScalarParameter', 'MaterialExpressionConstant'):
        return 1
    if t == 'MaterialExpressionVectorParameter':
        return 3                 # the unnamed pin is RGB
    if t.startswith('MaterialExpressionTextureSample'):
        return 3 if out == '' else None
    if t == 'MaterialExpressionVertexColor':
        return 4 if out == '' else None
    if t in ('MaterialExpressionWorldPosition', 'MaterialExpressionCameraPositionWS'):
        return 3
    if t == 'MaterialExpressionTextureCoordinate':
        return 2
    if t == 'MaterialExpressionCustom':
        return CUSTOM_WIDTH.get(expr.get_editor_property('output_type'))
    if t == 'MaterialExpressionAppendVector':
        a, b = (CONN.get((expr.get_name(), p)) for p in ('A', 'B'))
        wa, wb = (width(*x) if x else None for x in (a, b))
        return wa + wb if wa and wb else None
    return None


def lint(mat):
    """Every .xyzw/.rgba a Custom node's code reads on an input, against the channels wired into it. Returns the problems."""
    problems = []
    for n in list(DEST_NODES.values()):
        if not isinstance(n, unreal.MaterialExpressionCustom):
            continue
        code = str(n.get_editor_property('code'))
        for name, sw in SWIZZLE.findall(code):
            src = CONN.get((n.get_name(), name))
            w = width(*src) if src else None
            if w is None:
                continue
            top = max('xyzw'.find(c) if c in 'xyzw' else 'rgba'.find(c) for c in sw)
            if top >= w:
                problems.append('%s: %s.%s reads channel %d of a %d-channel input (%s)' % (n.get_name(), name, sw, top, w, type(src[0]).__name__))
    return problems


def log_errors(mat, path):
    log = Path(unreal.Paths.project_log_dir()) / (unreal.SystemLibrary.get_game_name() + '.log')
    if not log.exists():
        return []
    with log.open('rb') as f:
        f.seek(LOG_START.get('pos', 0))
        text = f.read().decode('utf-8', 'replace')
    short = path.rsplit('/', 1)[-1]
    return [l.strip() for l in text.splitlines()
            if short in l and ('Failed to compile Material' in l or ': error' in l or 'out of bounds' in l)]


def finish(mat, path, out):
    L.recompile_material(mat)    # returns nothing: the checks below are what fail
    try:
        unreal.AssetCompilingManager.get().finish_all_compilation()
    except Exception:
        pass
    errors = lint(mat)
    out['lint_connections'] = len(CONN)   # 0 means the recorder did not attach: only the log check ran
    CONN.clear()
    DEST_NODES.clear()   # the next material starts clean
    errors += log_errors(mat, path)
    out['compile_errors'] = errors
    if errors:
        raise RuntimeError(path + ' failed to compile: ' + '; '.join(errors))
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mat):
        raise RuntimeError('could not save ' + path)
    out['path'] = mat.get_path_name()
    out['status'] = 'PASS'


def vec4(mat, vec, x, y):
    """A VectorParameter as a float4: its unnamed output pin is RGB only, so Custom code reading .w would not compile."""
    a = G.node(mat, unreal.MaterialExpressionAppendVector, x, y)
    G.wire(vec, '', a, 'A')
    G.wire(vec, 'A', a, 'B')
    return a


def build_farm(report):
    out = report.setdefault('farm', {'status': 'RUNNING'})
    path = DEST + '/' + PATCH
    owned_or_new(path)
    need(E.does_asset_exist(GROUND) or None, GROUND)
    noise = need(E.load_asset(NOISE), NOISE)
    mat = need(E.duplicate_asset(GROUND, path), 'a copy of ' + GROUND)
    # what the ground gives, from its connections (as the road edge: the ground agent may rebuild its graph)
    attrs = L.get_material_property_input_node(mat, unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
    if attrs is None:
        raise RuntimeError('the ground no longer goes through Make Material Attributes')
    pins = dict(zip([str(n) for n in L.get_material_expression_input_names(attrs)], list(L.get_inputs_for_material_expression(mat, attrs))))
    soil, rough = pins.get('BaseColor'), pins.get('Roughness')
    if soil is None or rough is None:
        raise RuntimeError('the ground has no BaseColor or Roughness on its attributes')
    # the vertex shade: the node that reads the vertex colour against PlainMesh, and what it goes into
    nodes = reachable(mat, soil)
    shade = [n for n in nodes if isinstance(n, unreal.MaterialExpressionCustom) and '0.81 + 0.25 * sin(p.x * 0.013)' in str(n.get_editor_property('code'))]
    if len(shade) != 1:
        raise RuntimeError('the ground graph changed: %d vertex shade nodes, 1 expected' % len(shade))
    old = shade[0]
    users = []
    for n in nodes:
        names = [str(x) for x in L.get_material_expression_input_names(n)]
        for k, i in enumerate(L.get_inputs_for_material_expression(mat, n)):
            if i is not None and i.get_name() == old.get_name():
                if k >= len(names):
                    raise RuntimeError('an input of %s has no name' % n.get_name())
                users.append((n, names[k]))
    if not users:
        raise RuntimeError('the vertex shade feeds nothing')
    plain = [n for n in nodes if isinstance(n, unreal.MaterialExpressionScalarParameter) and str(n.get_editor_property('parameter_name')) == 'PlainMesh']
    plain = plain[0] if plain else scalar(mat, 'PlainMesh', 0., 200, -900)
    L.delete_material_expression(mat, attrs)
    mat.set_editor_property('use_material_attributes', False)
    mat.set_editor_property('enable_tessellation', False)
    mat.set_editor_property('used_with_nanite', False)
    mat.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)

    wp = G.node(mat, unreal.MaterialExpressionWorldPosition, 200, -1000)
    origin = vector(mat, 'PatchOrigin', (8000., 0., 0., 0.), 200, -800)
    ring = scalar(mat, 'ShadeRing', 0., 200, -700)
    vc = G.node(mat, unreal.MaterialExpressionVertexColor, 200, -600)
    new_shade = G.custom(mat, SHADE_HLSL, dict(World=wp, VC=vc, Plain=plain, Origin=origin, Ring=ring), F3, 500, -800)
    for n, pin in users:
        G.wire(new_shade, '', n, pin)
    L.delete_material_expression(mat, old)

    tex = G.node(mat, unreal.MaterialExpressionTextureObject, 200, -400, texture=noise, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    opacity = G.custom(mat, PATCH_HLSL, dict(
        World=wp, Noise=tex, Origin=origin,
        Region=vec4(mat, vector(mat, 'PatchRegion', (30., 80., 330., 400.), 0, -300), 200, -300),
        Yard=vec4(mat, vector(mat, 'PatchYard', (104., 128., 204., 292.), 0, -200), 200, -200),
        Fade=scalar(mat, 'PatchFade', 40., 200, -100), YardFade=scalar(mat, 'PatchYardFade', 16., 200, 0),
        Span=scalar(mat, 'PatchSpanM', 170., 200, 100), Seed=scalar(mat, 'PatchSeed', 1., 200, 200),
        Threshold=scalar(mat, 'PatchThreshold', .5, 200, 300), Soft=scalar(mat, 'PatchSoft', .06, 200, 400),
        Opacity=scalar(mat, 'PatchOpacity', .85, 200, 500)), F1, 500, -200)
    for expr, prop in ((soil, unreal.MaterialProperty.MP_BASE_COLOR), (rough, unreal.MaterialProperty.MP_ROUGHNESS), (opacity, unreal.MaterialProperty.MP_OPACITY)):
        if not L.connect_material_property(expr, '', prop):
            raise RuntimeError('could not connect ' + str(prop))
    out['vertex_shade_users'] = [p for _, p in users]
    finish(mat, path, out)
    out['domain'] = str(mat.get_editor_property('material_domain'))


def build_range(report):
    out = report.setdefault('range', {'status': 'RUNNING'})
    path = DEST + '/' + SKIN
    cliff = need(E.load_asset(CLIFF), CLIFF)
    cliff_path = cliff.get_path_name()
    ff = lambda name: need(E.load_asset('/Game/FreeformTerrain/' + name), name)
    tex = {(layer, role): need(E.load_asset('/Game/Backdrop/Textures/T_Ground%s_%s' % (layer, role)), 'T_Ground%s_%s' % (layer, role))
           for layer in ('Sand', 'Crust', 'Gravel') for role in ('D', 'H')}
    macro = need(unreal.load_asset('/Game/Web/Tex/T4.T4'), 'T4')
    means = dict(RANGE_MEANS)
    rock_json = Path(os.environ.get('S47_FF_ROOT', str(Path.home() / 'Documents/ChatGPT/Signal 47/modeller/terreng-2026-11-07/freeformterrain'))) / 'range' / 'range_rock.json'
    if rock_json.exists():
        means.update(json.loads(rock_json.read_text())['means_linear'])
    rock = {'Cliff': cliff, 'Basalt': ff('T_FF_RangeBasalt_D'), 'N': ff('T_FF_RangeRock_N'), 'means': means}
    owned_or_new(path)
    mat = T.create_asset(SKIN, DEST, unreal.Material, unreal.MaterialFactoryNew())
    lo = scalar(mat, 'OwnedWindowLo', .3, -2900, -60)
    hi = scalar(mat, 'OwnedWindowHi', .7, -2900, 20)

    def owned(m, x, y):
        s = G.node(m, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        s.set_editor_property('parameter_name', 'OwnedCliffD')
        s.set_editor_property('texture', cliff)
        G.shared(s)
        return s
    seen = {'cliff': 0, 'mean': 0}
    sample0, custom0 = G.sample, G.custom

    def sample(m, texture, uv, x, y, sampler=None):
        if texture is None or texture.get_path_name() != cliff_path:
            return sample0(m, texture, uv, x, y, sampler)
        s = owned(m, x, y)
        G.wire(custom0(m, WINDOW_HLSL, dict(UV=uv, Lo=lo, Hi=hi), F2, x - 140, y), '', s, 'UVs')
        seen['cliff'] += 1
        return s

    def custom(m, code, inputs, output, x, y):
        if 'float kNear' in code:
            code, n = re.subn(r'float3 cm = float3\([^;]*\);', 'float3 cm = max(CM.rgb, float3(0.005, 0.005, 0.005));', code)
            if n != 1:
                raise RuntimeError('the range graph changed: no fixed cliff mean in its stone')
            mean = owned(m, x - 300, y - 220)
            mean.set_editor_property('mip_value_mode', unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
            mean.set_editor_property('const_mip_value', 16)   # past the last mip: the whole texture's mean
            G.wire(G.node(m, unreal.MaterialExpressionTextureCoordinate, x - 450, y - 220), '', mean, 'UVs')
            inputs = dict(inputs)
            inputs['CM'] = (mean, 'RGB')
            seen['mean'] += 1
        return custom0(m, code, inputs, output, x, y)
    G.sample, G.custom = sample, custom
    try:
        R.build_material(mat, tex, rock, macro, ff('T_FF_Range_N'), ff('T_FF_Range_M'), ff('T_FF_Noise'), ff('T_FF_Range_C'), ff('T_FF_Range_B'), out)
    finally:
        G.sample, G.custom = sample0, custom0
    out.update(owned_cliff_samples=seen['cliff'], owned_cliff_mean=seen['mean'])
    if seen['cliff'] != 6 or seen['mean'] != 1:
        raise RuntimeError('the range graph changed: %d cliff samples (6 expected), %d means (1)' % (seen['cliff'], seen['mean']))
    finish(mat, path, out)


def main():
    report = {'status': 'RUNNING'}
    path = Path(os.environ.get('S47_TO_REPORT', str(Path.home() / 'scratch-bm/terrain-owned-report.json')))
    only = os.environ.get('S47_TO_ONLY', '')
    try:
        log = Path(unreal.Paths.project_log_dir()) / (unreal.SystemLibrary.get_game_name() + '.log')
        LOG_START['pos'] = log.stat().st_size if log.exists() else 0
        if not E.does_directory_exist(DEST):
            E.make_directory(DEST)
        if only in ('', 'farm'):
            build_farm(report)
        if only in ('', 'range'):
            build_range(report)
        report['status'] = 'PASS_TERRAIN_OWNED'
    except Exception:
        report['status'] = 'FAIL'
        report['error'] = traceback.format_exc()
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=1, default=str) + '\n')
    print(json.dumps(report, indent=1, default=str))


main()
