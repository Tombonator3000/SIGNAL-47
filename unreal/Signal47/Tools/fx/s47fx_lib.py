"""Shared authoring and readback for the Niagara pass (import_storm.py, import_glow.py, import_ground.py).

The same toolset calls as import_night.py and import_station.py, gathered so each new script only says what it draws.
Everything starts from Niagara's Minimal emitter; engine modules are used by reference with our own values. No template
effect, no Epic sample and no bought asset is copied. Materials are made here from material expressions, without textures.

Rules kept from the earlier scripts (README):
  * a system that already exists is never deleted and remade in the same run (that crashed the editor on 5 November):
    it is kept, verified and reported as kept. Delete it in the editor (or with a one-line script) and run again to rebuild.
  * S47_FX_VERIFY_ONLY=1 reads back without writing anything but the forced save that drains a fresh-load compile.
  * every check is written to the report at once; a pending, stale or failed compile is never PASS.
"""
import json
import os
import traceback
from pathlib import Path

import unreal

E = unreal.EditorAssetLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
M = unreal.MaterialEditingLibrary
TS = 'NiagaraToolsets.NiagaraToolset_System'
FOLDER = '/Game/Signal47/FX'
SEED = 4747
VERIFY_ONLY = os.environ.get('S47_FX_VERIFY_ONLY') == '1'
TYPE = {'float': '/Script/Niagara.NiagaraFloat', 'int': '/Script/Niagara.NiagaraInt32', 'bool': '/Script/Niagara.NiagaraBool',
        'position': '/Script/Niagara.NiagaraPosition', 'vec3': '/Script/CoreUObject.Vector3f', 'vec2': '/Script/CoreUObject.Vector2f',
        'color': '/Script/CoreUObject.LinearColor'}
SPRITE = '/Script/Niagara.NiagaraSpriteRendererProperties'
RIBBON = '/Script/Niagara.NiagaraRibbonRendererProperties'
MINIMAL = '/Niagara/DefaultAssets/Templates/Emitters/Minimal.Minimal'
SPAWN_RATE = '/Niagara/Modules/Emitter/SpawnRate.SpawnRate'
SPAWN_BURST = '/Niagara/Modules/Emitter/SpawnBurst_Instantaneous.SpawnBurst_Instantaneous'
SHAPE = '/Niagara/Modules/Spawn/Location/V2/ShapeLocation.ShapeLocation'
SOLVER = '/Niagara/Modules/Solvers/SolveForcesAndVelocity.SolveForcesAndVelocity'
# soft in and out over the first and last sixth of a life: nothing pops on or off
FADE = 'saturate(min(Particles.NormalizedAge * 6.0, (1.0 - Particles.NormalizedAge) * 6.0))'
# HLSL the CPU Vector VM cannot compile (16 Nov: smoothstep in NS_S47_Rift/Glints left the scripts 'Unknown' and the
# commandlet exited 1). check_contract.py lints the scripts for the same list without the engine.
VM_UNSUPPORTED = ('smoothstep(',)
CLEAN = ('UpToDate', 'UpToDateWithWarnings')

report = {'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'steps': [], 'systems': {}}
REPORT = Path(os.environ.get('S47_FX_REPORT', '/tmp/s47-fx-pass.json'))
SYS = ''
EM = ''
WRITTEN = []   # (system, emitter, script, parameter, expression) written this run, read back after the save
BUILT = set()  # systems built (not kept) this run


def save():
    REPORT.write_text(json.dumps(report, indent=1, default=str) + '\n')


def check(name, condition, detail=None):
    report['checks'].append({'name': name, 'pass': bool(condition), 'detail': detail})
    save()
    if not condition:
        raise AssertionError((name, detail))


def step(text, detail=None):
    report['steps'].append({'step': text, 'detail': detail})
    unreal.log('S47 FX: ' + text)
    save()


def prop(obj, name):
    try:
        return getattr(obj, name)
    except Exception:
        return obj.get_editor_property(name)


def tool(name, payload):
    r = unreal.ToolsetRegistry.execute_tool(TS, name, json.dumps(payload))
    if not prop(r, 'is_complete'):
        raise RuntimeError(name + ' did not complete synchronously')
    err = prop(r, 'error')
    if err:
        raise RuntimeError(name + ': ' + str(err)[:1500])
    v = prop(r, 'value')
    return json.loads(v).get('returnValue') if v else None


def ref(emitter='', script='', module='', inputs=(), renderer=-1):
    return {'system': {'refPath': SYS}, 'emitterName': emitter, 'scriptName': script, 'moduleName': module,
            'rendererIndex': renderer, 'inputNameStack': list(inputs)}


def val(kind, v):
    t = TYPE[kind]
    if kind in ('float', 'int'):
        return {'struct': {'refPath': t}, 'value': {'value': float(v) if kind == 'float' else int(v)}}
    if kind == 'vec2':
        return {'struct': {'refPath': t}, 'value': {'x': float(v[0]), 'y': float(v[1])}}
    if kind in ('vec3', 'position'):
        return {'struct': {'refPath': t}, 'value': {'x': float(v[0]), 'y': float(v[1]), 'z': float(v[2])}}
    if kind == 'color':
        return {'struct': {'refPath': t}, 'value': dict(zip('rgba', map(float, v)))}
    raise ValueError(kind)


def link(name, kind):
    return {'struct': {'refPath': '/Script/NiagaraEditor.NiagaraExt_StackInputData_Linked'},
            'value': {'linkedVariable': {'name': name, 'type': {'classStructOrEnum': {'refPath': TYPE[kind]}}}}}


def hlsl(expr):
    return {'struct': {'refPath': '/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression'}, 'value': {'hlslExpression': expr}}


def pick(script, module, names):
    topo = tool('GetModuleTopology', {'moduleRef': ref(EM, script, module)})
    inputs = {i['name'] for i in topo['inputs']}
    for n in names:
        if n in inputs:
            return n
    raise KeyError('%s/%s has none of %s; inputs: %s' % (script, module, names, sorted(inputs)))


def set_input(script, module, names, data):
    name = pick(script, module, names)
    tool('SetStackInputData', {'stackInputRef': ref(EM, script, module, (name,)), 'inputData': data})
    return name


def set_enum(script, module, names, display):
    name = pick(script, module, names)
    r = ref(EM, script, module, (name,))
    current = tool('GetStackInputData', {'stackInputRef': r})
    if current['value']['displayName'] == display:
        return
    enum_path = current['value']['enum']['refPath']
    short = enum_path.split('.')[-1]
    seen = []
    for n in range(12):
        data = {'struct': {'refPath': '/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum'},
                'value': {'enum': {'refPath': enum_path}, 'enumName': '%s::NewEnumerator%d' % (short, n), 'displayName': display}}
        try:
            tool('SetStackInputData', {'stackInputRef': r, 'inputData': data})
        except Exception as e:
            seen.append(str(e)[:60])
            continue
        got = tool('GetStackInputData', {'stackInputRef': r})['value']
        seen.append(got.get('displayName'))
        if got.get('displayName') == display:
            return
    raise KeyError('enum %s has no %r; saw %s' % (name, display, seen))


def add_module(script, path):
    return tool('AddModule', {'moduleLocationRef': ref(EM, script), 'moduleAsset': {'refPath': path}})['moduleName']


def assign(script, name, kind, expr):
    """One SetParameters module per assignment, so a later expression sees the earlier one's output."""
    bad = [f for f in VM_UNSUPPORTED if f in expr]
    if bad:
        raise ValueError('%s %s: the Vector VM has no %s; write it out' % (EM, name, bad))
    default = {'vec2': [0., 0.], 'vec3': [0., 0., 0.], 'position': [0., 0., 0.], 'color': [0., 0., 0., 0.]}.get(kind, 0.)
    topo = tool('AddSetParametersModule', {
        'moduleLocationRef': ref(EM, script),
        'parameters': [{'variable': {'name': name, 'type': {'classStructOrEnum': {'refPath': TYPE[kind]}}},
                        'defaultValue': val(kind, default)}]})
    set_input(script, topo['moduleName'], [name, name.split('.')[-1]], hlsl(expr))
    WRITTEN.append((SYS, EM, script, name, expr))


def spawn(name, kind, expr):
    assign('ParticleSpawnScript', name, kind, expr)


def update(name, kind, expr):
    assign('ParticleUpdateScript', name, kind, expr)


# ---------- materials ----------

def expression(mat, cls, x, y, **values):
    node = M.create_material_expression(mat, cls, x, y)
    for key, value in values.items():
        node.set_editor_property(key, value)
    return node


def radial(mat, exponent, x=-1400):
    """saturate(1 - 2|uv - .5|)^exponent: 1 at the sprite's centre, 0 at its rim."""
    uv = expression(mat, unreal.MaterialExpressionTextureCoordinate, x, 0)
    centre = expression(mat, unreal.MaterialExpressionConstant2Vector, x, 120, r=.5, g=.5)
    dist = expression(mat, unreal.MaterialExpressionDistance, x + 200, 40)
    M.connect_material_expressions(uv, '', dist, 'A')
    M.connect_material_expressions(centre, '', dist, 'B')
    radius = expression(mat, unreal.MaterialExpressionMultiply, x + 350, 40, const_b=2.0)
    M.connect_material_expressions(dist, '', radius, 'A')
    edge = expression(mat, unreal.MaterialExpressionOneMinus, x + 500, 40)
    M.connect_material_expressions(radius, '', edge, '')
    clamp = expression(mat, unreal.MaterialExpressionSaturate, x + 620, 40)
    M.connect_material_expressions(edge, '', clamp, '')
    shape = expression(mat, unreal.MaterialExpressionPower, x + 760, 40, const_exponent=float(exponent))
    M.connect_material_expressions(clamp, '', shape, 'Base')
    return shape, clamp


def fresh_material(name, blend, shading):
    path = FOLDER + '/' + name
    mat = unreal.load_asset(path) if E.does_asset_exist(path) else T.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    M.delete_all_material_expressions(mat)
    mat.set_editor_property('blend_mode', blend)
    mat.set_editor_property('shading_model', shading)
    return mat, path


def finish_additive(mat, path, shape, usages):
    """Emissive = shape * ParticleColor.rgb * ParticleColor.a (HDR colour drives the bloom; keep it under about 10)."""
    X = unreal.MaterialExpressionMultiply
    pc = expression(mat, unreal.MaterialExpressionParticleColor, -500, 200)
    rgb = expression(mat, X, -300, 100)
    M.connect_material_expressions(shape, '', rgb, 'A')
    M.connect_material_expressions(pc, '', rgb, 'B')
    em = expression(mat, X, -120, 100)
    M.connect_material_expressions(rgb, '', em, 'A')
    check(path + ' alpha connected', M.connect_material_expressions(pc, 'A', em, 'B'))
    M.connect_material_property(em, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    _done(mat, path, usages)


def _done(mat, path, usages):
    for usage in usages:
        M.set_base_material_usage(mat, usage, True)
    M.recompile_material(mat)
    check(path + ' saved', E.save_loaded_asset(mat), path)
    report.setdefault('materials', []).append(path)


def additive_radial(name, exponent, tail=0.0, usages=None):
    """A soft additive dot. tail > 0 adds a long faint skirt (glow reads as light in the air, not as a disc)."""
    mat, path = fresh_material(name, unreal.BlendMode.BLEND_ADDITIVE, unreal.MaterialShadingModel.MSM_UNLIT)
    shape, clamp = radial(mat, exponent)
    if tail > 0:
        skirt = expression(mat, unreal.MaterialExpressionPower, -640, 200, const_exponent=1.4)
        M.connect_material_expressions(clamp, '', skirt, 'Base')
        faint = expression(mat, unreal.MaterialExpressionMultiply, -560, 200, const_b=float(tail))
        M.connect_material_expressions(skirt, '', faint, 'A')
        both = expression(mat, unreal.MaterialExpressionAdd, -520, 80)
        M.connect_material_expressions(shape, '', both, 'A')
        M.connect_material_expressions(faint, '', both, 'B')
        shape = both
    finish_additive(mat, path, shape, usages or [unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES])
    return path + '.' + name


def additive_streak(name):
    """A thin line along the sprite's V (velocity-aligned: V runs along the motion), soft across U and at both ends."""
    mat, path = fresh_material(name, unreal.BlendMode.BLEND_ADDITIVE, unreal.MaterialShadingModel.MSM_UNLIT)
    uv = expression(mat, unreal.MaterialExpressionTextureCoordinate, -1500, 0)
    parts = []
    for i, (r, g) in enumerate(((True, False), (False, True))):
        mask = expression(mat, unreal.MaterialExpressionComponentMask, -1350, 160 * i, r=r, g=g, b=False, a=False)
        M.connect_material_expressions(uv, '', mask, '')
        twice = expression(mat, unreal.MaterialExpressionMultiply, -1200, 160 * i, const_b=2.0)
        M.connect_material_expressions(mask, '', twice, 'A')
        centred = expression(mat, unreal.MaterialExpressionSubtract, -1050, 160 * i, const_b=1.0)
        M.connect_material_expressions(twice, '', centred, 'A')
        dist = expression(mat, unreal.MaterialExpressionAbs, -900, 160 * i)
        M.connect_material_expressions(centred, '', dist, '')
        edge = expression(mat, unreal.MaterialExpressionOneMinus, -780, 160 * i)
        M.connect_material_expressions(dist, '', edge, '')
        p = expression(mat, unreal.MaterialExpressionPower, -640, 160 * i, const_exponent=2.2 if i == 0 else .7)
        M.connect_material_expressions(edge, '', p, 'Base')
        parts.append(p)
    shape = expression(mat, unreal.MaterialExpressionMultiply, -500, 60)
    M.connect_material_expressions(parts[0], '', shape, 'A')
    M.connect_material_expressions(parts[1], '', shape, 'B')
    finish_additive(mat, path, shape, [unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES])
    return path + '.' + name


def lit_dust(name):
    """Smoke and dust that the scene lights: translucent, default lit, volumetric non-directional lighting (cheap, no
    normals), base colour from ParticleColor.rgb, opacity = soft puff * ParticleColor.a * near-camera fade."""
    mat, path = fresh_material(name, unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    try:
        mat.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    except Exception as e:
        step(name + ': translucency lighting mode left at default', str(e)[:200])
    shape, _ = radial(mat, 1.3)
    pc = expression(mat, unreal.MaterialExpressionParticleColor, -500, 200)
    M.connect_material_property(pc, '', unreal.MaterialProperty.MP_BASE_COLOR)
    pdepth = expression(mat, unreal.MaterialExpressionPixelDepth, -760, 260)
    near_sub = expression(mat, unreal.MaterialExpressionSubtract, -600, 260, const_b=95.0)
    M.connect_material_expressions(pdepth, '', near_sub, 'A')
    near_div = expression(mat, unreal.MaterialExpressionDivide, -460, 260, const_b=145.0)
    M.connect_material_expressions(near_sub, '', near_div, 'A')
    near_fade = expression(mat, unreal.MaterialExpressionSaturate, -330, 260)
    M.connect_material_expressions(near_div, '', near_fade, '')
    op0 = expression(mat, unreal.MaterialExpressionMultiply, -220, 100)
    M.connect_material_expressions(shape, '', op0, 'A')
    check(path + ' alpha connected', M.connect_material_expressions(pc, 'A', op0, 'B'))
    op = expression(mat, unreal.MaterialExpressionMultiply, -100, 140)
    M.connect_material_expressions(op0, '', op, 'A')
    M.connect_material_expressions(near_fade, '', op, 'B')
    M.connect_material_property(op, '', unreal.MaterialProperty.MP_OPACITY)
    rough = expression(mat, unreal.MaterialExpressionConstant, -200, 300, r=1.0)
    M.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    _done(mat, path, [unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES])
    return path + '.' + name


def warp(name):
    """A short heat-shimmer: translucent unlit, no colour, a ring of refraction (IOR 1 + ring * ParticleColor.a * 0.06)."""
    mat, path = fresh_material(name, unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_UNLIT)
    _, clamp = radial(mat, 1.0)
    # ring: 4 * c * (1 - c), peaks half-way out
    inv = expression(mat, unreal.MaterialExpressionOneMinus, -640, 200)
    M.connect_material_expressions(clamp, '', inv, '')
    ring = expression(mat, unreal.MaterialExpressionMultiply, -520, 120)
    M.connect_material_expressions(clamp, '', ring, 'A')
    M.connect_material_expressions(inv, '', ring, 'B')
    four = expression(mat, unreal.MaterialExpressionMultiply, -420, 120, const_b=4.0)
    M.connect_material_expressions(ring, '', four, 'A')
    pc = expression(mat, unreal.MaterialExpressionParticleColor, -500, 300)
    k = expression(mat, unreal.MaterialExpressionMultiply, -320, 160)
    M.connect_material_expressions(four, '', k, 'A')
    check(path + ' alpha connected', M.connect_material_expressions(pc, 'A', k, 'B'))
    bend = expression(mat, unreal.MaterialExpressionMultiply, -220, 160, const_b=.06)
    M.connect_material_expressions(k, '', bend, 'A')
    ior = expression(mat, unreal.MaterialExpressionAdd, -120, 160, const_b=1.0)
    M.connect_material_expressions(bend, '', ior, 'A')
    M.connect_material_property(ior, '', unreal.MaterialProperty.MP_REFRACTION)
    zero = expression(mat, unreal.MaterialExpressionConstant, -120, 320, r=0.0)
    M.connect_material_property(zero, '', unreal.MaterialProperty.MP_OPACITY)
    M.connect_material_property(zero, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    _done(mat, path, [unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES])
    return path + '.' + name


# ---------- systems and emitters ----------

def box(lo, hi):
    return {'min': dict(zip('xyz', map(float, lo))), 'max': dict(zip('xyz', map(float, hi))), 'isValid': True}


def cube(half):
    return box((-half,) * 3, (half,) * 3)


def system(name, users):
    """Returns True when the system is to be built now; False when it exists (kept) or this is a verify-only run."""
    global SYS
    path = FOLDER + '/' + name
    SYS = path + '.' + name
    exists = E.does_asset_exist(path)
    report['systems'][name] = {'path': path, 'users': [u[0] for u in users]}
    if VERIFY_ONLY:
        check(path + ' exists for a verify-only run', exists, path)
        return False
    if exists:
        step(name + ' exists and is kept (delete it first to rebuild; never deleted and remade in one run)')
        report['systems'][name]['kept'] = True
        return False
    made = tool('CreateNiagaraSystem', {'assetName': name, 'assetPath': FOLDER, 'templateSystem': None})
    check(name + ' created', made and made.get('refPath') == SYS, made)
    tool('AddUserVariables', {'system': {'refPath': SYS}, 'variablesToAdd': [
        {'name': 'User.' + n, 'type': {'classStructOrEnum': {'refPath': TYPE[k]}}, 'defaultValue': val(k, d), 'description': 'S47 niagara pass'}
        for n, k, d in users]})
    BUILT.add(name)
    return True


def emitter(name, bounds, local=True, sim='CPUSim', persistent=True):
    global EM
    EM = name
    tool('AddEmitter', {'system': {'refPath': SYS}, 'templateEmitter': {'refPath': MINIMAL}, 'emitterName': name})
    ed = json.loads(tool('GetEmitterData', {'emitterRef': ref(name)})['propertyValues'])
    ed.update({'SimTarget': sim, 'bLocalSpace': local, 'bDeterminism': True, 'RandomSeed': SEED,
               'CalculateBoundsMode': 'Fixed', 'FixedBounds': bounds, 'bRequiresPersistentIDs': persistent})
    tool('SetEmitterData', {'emitter': ref(name), 'emitterData': {'propertyValues': json.dumps(ed)}})


def once(count):
    """One burst when C++ (re)activates the component, then the emitter idles; count: an int or a User.* int link."""
    set_enum('EmitterUpdateScript', 'EmitterState', ['Life Cycle Mode'], 'Self')
    set_enum('EmitterUpdateScript', 'EmitterState', ['Loop Behavior'], 'Once')
    set_input('EmitterUpdateScript', 'EmitterState', ['Loop Duration'], val('float', 100000.))
    burst = add_module('EmitterUpdateScript', SPAWN_BURST)
    set_input('EmitterUpdateScript', burst, ['Spawn Count'], link(count, 'int') if isinstance(count, str) else val('int', count))


def rate(user):
    """Spawned at a rate C++ sets (0: none, and the ones out live their life out), forever."""
    set_enum('EmitterUpdateScript', 'EmitterState', ['Life Cycle Mode'], 'Self')
    set_enum('EmitterUpdateScript', 'EmitterState', ['Loop Behavior'], 'Infinite')
    r = add_module('EmitterUpdateScript', SPAWN_RATE)
    set_input('EmitterUpdateScript', r, ['SpawnRate'], link(user, 'float'))


def life(lo, hi=None):
    if hi is None:
        set_enum('ParticleSpawnScript', 'InitializeParticle', ['Lifetime Mode'], 'Direct Set')
        set_input('ParticleSpawnScript', 'InitializeParticle', ['Lifetime'], val('float', lo))
    else:
        set_enum('ParticleSpawnScript', 'InitializeParticle', ['Lifetime Mode'], 'Random')
        set_input('ParticleSpawnScript', 'InitializeParticle', ['Lifetime Min'], val('float', lo))
        set_input('ParticleSpawnScript', 'InitializeParticle', ['Lifetime Max'], val('float', hi))


def sphere(radius):
    """Engine ShapeLocation (its default primitive, a sphere): random on CPU and GPU alike, so it doubles as the seed."""
    s = add_module('ParticleSpawnScript', SHAPE)
    set_input('ParticleSpawnScript', s, ['Sphere Radius'], val('float', radius))


def solver():
    add_module('ParticleUpdateScript', SOLVER)


def seeds(prefix, modulo=4096.0):
    """Three numbers in [0, 1) from the particle's persistent id (modulo, so a long night keeps float precision)."""
    n = '(float(Particles.UniqueID) - %.1f * floor(float(Particles.UniqueID) / %.1f))' % (modulo, modulo)
    spawn('Particles.%sSeed' % prefix, 'vec3', 'frac(sin(float3(%s * 12.9898 + 1.7, %s * 78.233 + 4.1, %s * 37.719 + 9.3)) * 43758.5453)' % (n, n, n))
    return 'Particles.%sSeed' % prefix


def renderer(want, cls=None):
    """Every renderer here casts no shadow. A new ribbon renderer defaults to bCastShadows true (16 Nov: NS_S47_Strike)."""
    want = dict({'bCastShadows': False}, **want)
    if cls and cls != SPRITE:
        tool('RemoveRenderer', {'rendererToRemove': ref(EM, renderer=0)})
        tool('AddRenderer', {'newRendererLocation': ref(EM), 'rendererClass': cls})
    r = ref(EM, renderer=0)
    rd = json.loads(tool('GetRendererData', {'rendererRef': r})['propertyValues'])
    keys = {k.lower(): k for k in rd}
    for k, v in want.items():
        rd[keys.get(k.lower(), k)] = v
    tool('SetRendererData', {'renderer': r, 'rendererData': {'propertyValues': json.dumps(rd)}})


def sprites(material, **extra):
    renderer(dict({'material': {'refPath': material}, 'sortMode': 'None', 'bCastShadows': False}, **extra))


def compiled(path, state):
    """Pending, stale, unknown or failed is never PASS, also per script: the aggregate said UpToDate on 16 Nov while
    NS_S47_Rift/Glints had two scripts at 'Unknown' after a Vector VM error."""
    scripts = state.get('scripts', []) if isinstance(state, dict) else []
    bad = [(s.get('emitterName'), str(s.get('scriptName')).split('::')[-1], s.get('lastCompileStatus'), s.get('errorSummary'))
           for s in scripts if s.get('lastCompileStatus') not in CLEAN or s.get('errorSummary')]
    check(path + ' compiled without errors', isinstance(state, dict) and state.get('aggregateStatus') in CLEAN and
          not state.get('bHasErrors') and not state.get('bIsCompiling') and not state.get('bIsStale') and scripts and not bad,
          bad or state)


def finish(bounds):
    sysref = {'refPath': SYS}
    sd = json.loads(tool('GetSystemData', {'system': sysref})['propertyValues'])
    sd.update({'bFixedBounds': True, 'FixedBounds': bounds, 'bDeterminism': True, 'RandomSeed': SEED, 'bCastShadow': False, 'bOverrideCastShadow': True})
    tool('SetSystemData', {'system': sysref, 'systemData': {'propertyValues': json.dumps(sd)}})


# ---------- readback ----------

def verify(name, users, emitters):
    """emitters: {emitter name: (sim target, renderer class, material path prefix, local space, rate link or None)}.
    A save first: UNiagaraSystem::PreSave waits for the compile (README)."""
    global SYS, EM
    path = FOLDER + '/' + name
    SYS = path + '.' + name
    sysref = {'refPath': SYS}
    system_asset = unreal.load_asset(path)
    check(path + ' is a Niagara system', isinstance(system_asset, unreal.NiagaraSystem), path)
    check(path + ' saved', E.save_loaded_asset(system_asset, only_if_is_dirty=False), path)
    state = tool('GetSystemCompileState', {'system': sysref})
    report['systems'][name]['compile'] = state
    compiled(path, state)
    summary = tool('GetSystemSummary', {'system': sysref})
    ems = {e['emitterName']: e for e in summary['emitters']}
    check(name + ' emitters are ' + ', '.join(sorted(emitters)), sorted(ems) == sorted(emitters), sorted(ems))
    names = {u['name'] for u in tool('GetUserVariables', {'system': sysref})['userVariables']}
    check(name + ' user parameters match the C++ contract', names == {'User.' + u[0] for u in users}, sorted(names))
    for em, (sim, cls, mat, local, linked) in emitters.items():
        EM = em
        e = ems[em]
        check('%s/%s enabled %s with one %s' % (name, em, sim, cls.split('.')[-1]),
              e['bEnabled'] and e['simTarget'] == sim and [r['refPath'] for r in e['rendererClasses']] == [cls], e)
        ed = json.loads(tool('GetEmitterData', {'emitterRef': ref(em)})['propertyValues'])
        check('%s/%s deterministic, fixed bounds, %s space' % (name, em, 'local' if local else 'world'),
              ed['bDeterminism'] and ed['CalculateBoundsMode'] == 'Fixed' and bool(ed['bLocalSpace']) == local and ed['RandomSeed'] == SEED,
              {k: ed.get(k) for k in ('bDeterminism', 'bLocalSpace', 'CalculateBoundsMode', 'RandomSeed', 'FixedBounds')})
        if linked:
            got = tool('GetStackInputData', {'stackInputRef': ref(em, 'EmitterUpdateScript', 'SpawnRate', ('SpawnRate',))})
            check('%s/%s spawn rate linked to %s' % (name, em, linked), got.get('value', {}).get('linkedVariable', {}).get('name') == linked, got)
        rd = {k.lower(): v for k, v in json.loads(tool('GetRendererData', {'rendererRef': ref(em, renderer=0)})['propertyValues']).items()}
        mref = (rd.get('material') or {}).get('refPath', '')
        check('%s/%s renderer uses %s, no shadows' % (name, em, mat.split('.')[-1]), mref.startswith(mat.split('.')[0]) and not rd.get('bcastshadows'),
              {k: rd.get(k) for k in ('material', 'bcastshadows')})
        topo = tool('GetEmitterTopology', {'emitterRef': ref(em)})
        up = [m['moduleName'] for m in topo['particleUpdateScript']['modules'] if m['enabled']]
        check('%s/%s has no collision module' % (name, em), not any('Collision' in n for n in up), up)
    sd = json.loads(tool('GetSystemData', {'system': sysref})['propertyValues'])
    check(name + ' has fixed bounds and casts no shadow', sd['bFixedBounds'] and not sd['bCastShadow'], {k: sd.get(k) for k in ('bFixedBounds', 'FixedBounds', 'bCastShadow')})
    for sysp, em, script, param, expr in WRITTEN:
        if sysp != SYS:
            continue
        EM = em
        topo = tool('GetEmitterTopology', {'emitterRef': ref(em)})
        key = {'ParticleSpawnScript': 'particleSpawnScript', 'ParticleUpdateScript': 'particleUpdateScript'}[script]
        found = []
        for module in topo[key]['modules']:
            detail = tool('GetModuleTopology', {'moduleRef': ref(em, script, module['moduleName'])})
            for inp in detail['inputs']:
                if inp['name'] in (param, param.split('.')[-1]):
                    found.append(tool('GetStackInputData', {'stackInputRef': ref(em, script, module['moduleName'], (inp['name'],))}).get('value', {}).get('hlslExpression'))
        check('%s/%s %s %s stored' % (name, em, script, param), expr in found, found)


SHARED = ('M_S47_FxGlow', 'M_S47_FxStreak', 'M_S47_FxDust', 'M_S47_FxWarp')
_MADE = {}


def shared_materials():
    """The pass's own materials, made once per run (verify-only: only looked up). Every script calls this, so any one of
    them can run first. Returns {name: object path}."""
    if not _MADE:
        if VERIFY_ONLY:
            for n in SHARED:
                check(n + ' exists', E.does_asset_exist(FOLDER + '/' + n))
                _MADE[n] = FOLDER + '/%s.%s' % (n, n)
        else:
            _MADE['M_S47_FxGlow'] = additive_radial('M_S47_FxGlow', 3.2, tail=.12)
            _MADE['M_S47_FxStreak'] = additive_streak('M_S47_FxStreak')
            _MADE['M_S47_FxDust'] = lit_dust('M_S47_FxDust')
            _MADE['M_S47_FxWarp'] = warp('M_S47_FxWarp')
    return _MADE


def run(label, build):
    """build(): makes materials and systems and returns [(name, users, emitters)] to verify."""
    try:
        check('toolset registry available', unreal.ToolsetRegistry.is_available())
        check('niagara system toolset registered', unreal.ToolsetRegistry.is_toolset_registered(TS))
        report['mode'] = 'verify-only' if VERIFY_ONLY else 'author-and-verify'
        for name, users, emitters in build():
            verify(name, users, emitters)
        report['built'] = sorted(BUILT)
        report['status'] = 'PASS'
        save()
    except Exception:
        report['status'] = 'FAIL'
        report['error'] = traceback.format_exc()
        save()
        unreal.log_error('S47 FX %s FAIL: %s' % (label, report['error']))
        raise
