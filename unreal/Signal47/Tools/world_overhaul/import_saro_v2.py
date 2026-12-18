"""Import SARO V2 Blender meshes, 1986 PBR textures/materials, and upgrade Control Room CMU wall paint.

Run via q.py + UnrealEditor-Cmd with Interchange FBX disabled:
  python3 /home/tom/SIGNAL-47/Tools/harness/q.py run -- \
    /home/tom/.local/opt/UnrealEngine-5.8.4/Engine/Binaries/Linux/UnrealEditor-Cmd \
    /home/tom/SIGNAL-47/unreal/Signal47/Signal47.uproject \
    -run=pythonscript -script=/home/tom/SIGNAL-47/unreal/Signal47/Tools/world_overhaul/import_saro_v2.py \
    -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 \
    -unattended -nop4 -nosplash -nullrhi
"""
import os
from pathlib import Path
import sys
import unreal

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[1]
SOURCE = Path(os.environ.get('S47_SARO_V2_SRC') or str(PROJECT.parent / 'ArtSource/SaroV2'))
TEX_SRC = SOURCE / 'textures'
EXPORT_DIR = SOURCE / 'Export'
DEST = '/Game/Signal47/Art/Saro1986/V2'
MAT_DEST = DEST + '/Materials'
TEX_DEST = DEST + '/Textures'

sys.path.insert(0, str(HERE.parent / 'fieldintegration'))
import import_recipe as R

R.REPORT = Path(unreal.Paths.project_saved_dir()) / 'saro-v2-import.json'
R.report = {'engine': unreal.SystemLibrary.get_engine_version(), 'checks': [], 'meshes': []}
R.flush()

E = R.E
T = R.T
M = R.M
S = R.S


def import_tex(src_file: Path, dest_name: str, srgb: bool, compression):
    R.check('texture file exists ' + src_file.name, src_file.is_file(), str(src_file))
    task = unreal.AssetImportTask()
    task.filename = str(src_file)
    task.destination_path = TEX_DEST
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    T.import_asset_tasks([task])
    tex = E.load_asset(TEX_DEST + '/' + dest_name)
    R.check('imported texture ' + dest_name, isinstance(tex, unreal.Texture2D))
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    if compression == unreal.TextureCompressionSettings.TC_NORMALMAP:
        tex.set_editor_property('flip_green_channel', False)
    E.save_loaded_asset(tex)
    return tex


def create_or_clear_material(pkg_dir: str, name: str):
    path = pkg_dir + '/' + name
    mat = E.load_asset(path) if E.does_asset_exist(path) else T.create_asset(
        name, pkg_dir, unreal.Material, unreal.MaterialFactoryNew())
    R.check('material object ' + path, isinstance(mat, unreal.Material))
    for previous in list(M.get_material_expressions(mat)):
        M.delete_material_expression(mat, previous)
    R.check(name + ' cleared cleanly', M.get_num_material_expressions(mat) == 0)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property('two_sided', False)
    return mat


def build_pbr_material(
    pkg_dir: str,
    name: str,
    bc_tex=None,
    n_tex=None,
    r_tex=None,
    m_tex=None,
    e_tex=None,
    tint=(1.0, 1.0, 1.0),
    roughness=0.5,
    metallic=0.0,
    specular=0.45,
    normal_strength=0.85,
    uv_scale=1.0,
    emissive_factor=(0.0, 0.0, 0.0),
):
    mat = create_or_clear_material(pkg_dir, name)
    uv = None
    if abs(uv_scale - 1.0) > 1e-5:
        uv = R.expression(mat, unreal.MaterialExpressionTextureCoordinate, u_tiling=uv_scale, v_tiling=uv_scale)

    if bc_tex is not None:
        bs = R.expression(mat, unreal.MaterialExpressionTextureSample, texture=bc_tex,
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if uv is not None:
            M.connect_material_expressions(uv, '', bs, 'UVs')
        tp = R.expression(mat, unreal.MaterialExpressionVectorParameter, parameter_name='TextureTint',
                          default_value=unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
        mul = R.expression(mat, unreal.MaterialExpressionMultiply)
        M.connect_material_expressions(bs, 'RGB', mul, 'A')
        M.connect_material_expressions(tp, 'RGB', mul, 'B')
        M.connect_material_property(mul, '', unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        cp = R.expression(mat, unreal.MaterialExpressionVectorParameter, parameter_name='Color',
                          default_value=unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
        M.connect_material_property(cp, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)

    if r_tex is not None:
        rs = R.expression(mat, unreal.MaterialExpressionTextureSample, texture=r_tex,
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        if uv is not None:
            M.connect_material_expressions(uv, '', rs, 'UVs')
        M.connect_material_property(rs, 'R', unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        rp = R.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name='Roughness', default_value=float(roughness))
        M.connect_material_property(rp, '', unreal.MaterialProperty.MP_ROUGHNESS)

    if m_tex is not None:
        ms = R.expression(mat, unreal.MaterialExpressionTextureSample, texture=m_tex,
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        if uv is not None:
            M.connect_material_expressions(uv, '', ms, 'UVs')
        M.connect_material_property(ms, 'R', unreal.MaterialProperty.MP_METALLIC)
    else:
        mp = R.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name='Metallic', default_value=float(metallic))
        M.connect_material_property(mp, '', unreal.MaterialProperty.MP_METALLIC)

    sp = R.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name='Specular', default_value=float(specular))
    M.connect_material_property(sp, '', unreal.MaterialProperty.MP_SPECULAR)

    if n_tex is not None:
        ns = R.expression(mat, unreal.MaterialExpressionTextureSample, texture=n_tex,
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        if uv is not None:
            M.connect_material_expressions(uv, '', ns, 'UVs')
        neut = R.expression(mat, unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.0, 0.0, 1.0))
        nst = R.expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name='NormalStrength', default_value=float(normal_strength))
        lerp = R.expression(mat, unreal.MaterialExpressionLinearInterpolate)
        M.connect_material_expressions(neut, '', lerp, 'A')
        M.connect_material_expressions(ns, 'RGB', lerp, 'B')
        M.connect_material_expressions(nst, '', lerp, 'Alpha')
        norm = R.expression(mat, unreal.MaterialExpressionNormalize)
        M.connect_material_expressions(lerp, '', norm, 'VectorInput')
        M.connect_material_property(norm, '', unreal.MaterialProperty.MP_NORMAL)

    ef = R.expression(mat, unreal.MaterialExpressionVectorParameter, parameter_name='EmissiveFactor',
                      default_value=unreal.LinearColor(emissive_factor[0], emissive_factor[1], emissive_factor[2], 1.0))
    if e_tex is not None:
        es = R.expression(mat, unreal.MaterialExpressionTextureSample, texture=e_tex,
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if uv is not None:
            M.connect_material_expressions(uv, '', es, 'UVs')
        emul = R.expression(mat, unreal.MaterialExpressionMultiply)
        M.connect_material_expressions(es, 'RGB', emul, 'A')
        M.connect_material_expressions(ef, 'RGB', emul, 'B')
        M.connect_material_property(emul, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        M.connect_material_property(ef, 'RGB', unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    errors = list(M.recompile_material(mat))
    R.check(name + ' compiles', not errors, errors)
    R.check('save material ' + name, E.save_loaded_asset(mat))
    return mat


def main():
    TC = unreal.TextureCompressionSettings

    # 1. Import SARO V2 Textures
    t_cmu_bc = import_tex(TEX_SRC / 'T_SaroV2_CMU_Painted_BC.png', 'T_SaroV2_CMU_Painted_BC', True, TC.TC_DEFAULT)
    t_cmu_n = import_tex(TEX_SRC / 'T_SaroV2_CMU_Painted_N.png', 'T_SaroV2_CMU_Painted_N', False, TC.TC_NORMALMAP)
    t_cmu_r = import_tex(TEX_SRC / 'T_SaroV2_CMU_Painted_R.png', 'T_SaroV2_CMU_Painted_R', False, TC.TC_DEFAULT)

    t_mon_bc = import_tex(TEX_SRC / 'T_SaroV2_MonumentPlaque_BC.png', 'T_SaroV2_MonumentPlaque_BC', True, TC.TC_DEFAULT)
    t_mon_n = import_tex(TEX_SRC / 'T_SaroV2_MonumentPlaque_N.png', 'T_SaroV2_MonumentPlaque_N', False, TC.TC_NORMALMAP)
    t_mon_r = import_tex(TEX_SRC / 'T_SaroV2_MonumentPlaque_R.png', 'T_SaroV2_MonumentPlaque_R', False, TC.TC_DEFAULT)
    t_mon_m = import_tex(TEX_SRC / 'T_SaroV2_MonumentPlaque_M.png', 'T_SaroV2_MonumentPlaque_M', False, TC.TC_DEFAULT)

    t_ven_bc = import_tex(TEX_SRC / 'T_SaroV2_VendingFront_BC.png', 'T_SaroV2_VendingFront_BC', True, TC.TC_DEFAULT)
    t_ven_n = import_tex(TEX_SRC / 'T_SaroV2_VendingFront_N.png', 'T_SaroV2_VendingFront_N', False, TC.TC_NORMALMAP)
    t_ven_r = import_tex(TEX_SRC / 'T_SaroV2_VendingFront_R.png', 'T_SaroV2_VendingFront_R', False, TC.TC_DEFAULT)
    t_ven_e = import_tex(TEX_SRC / 'T_SaroV2_VendingFront_E.png', 'T_SaroV2_VendingFront_E', True, TC.TC_DEFAULT)

    # 2. Build / Reuse SARO V2 Materials
    mats = {}
    mats['M_SaroV2_MonumentPlaque'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_MonumentPlaque',
        bc_tex=t_mon_bc, n_tex=t_mon_n, r_tex=t_mon_r, m_tex=t_mon_m,
        tint=(1.0, 1.0, 1.0), normal_strength=0.95, specular=0.28)

    mats['M_SaroV2_VendingFront'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_VendingFront',
        bc_tex=t_ven_bc, n_tex=t_ven_n, r_tex=t_ven_r, e_tex=t_ven_e,
        tint=(1.0, 1.0, 1.0), metallic=0.10, normal_strength=0.75, specular=0.55,
        emissive_factor=(1.85, 1.50, 1.05))

    # Flat / calibrated V2 PBR metals & institutional finishes
    mats['M_SaroV2_DarkSteel'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_DarkSteel', tint=(0.050, 0.060, 0.064), roughness=0.44, metallic=0.68, specular=0.50)
    mats['M_SaroV2_BrushedSteel'] = E.load_asset('/Game/Signal47/Art/Office/Materials/M_Office_BrushedMetal')
    mats['M_SaroV2_Galv'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_Galv', tint=(0.40, 0.42, 0.41), roughness=0.42, metallic=0.82, specular=0.55)
    mats['M_SaroV2_RubberBase'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_RubberBase', tint=(0.025, 0.026, 0.028), roughness=0.76, metallic=0.0, specular=0.35)
    mats['M_SaroV2_BeigeEnamel'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_BeigeEnamel', tint=(0.48, 0.44, 0.36), roughness=0.46, metallic=0.08, specular=0.45)
    mats['M_SaroV2_CabinetGrey'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_CabinetGrey', tint=(0.16, 0.19, 0.19), roughness=0.48, metallic=0.30, specular=0.48)
    mats['M_SaroV2_BeaconRed'] = build_pbr_material(
        MAT_DEST, 'M_SaroV2_BeaconRed', tint=(0.35, 0.03, 0.02), roughness=0.26, metallic=0.05, specular=0.60)
    mats['M_SaroV2_TankerGreen'] = E.load_asset('/Game/Signal47/Art/Office/Materials/M_Office_TankerGreen')
    mats['M_SaroV2_Walnut'] = E.load_asset('/Game/Signal47/Art/Office/Materials/M_Office_Walnut')
    mats['M_SaroV2_CreamTrim'] = E.load_asset('/Game/Signal47/Art/Office/Materials/M_Office_CreamEnamel')
    mats['M_SaroV2_AcousticTile'] = E.load_asset('/Game/Signal47/Art/SaroInteriors/Materials/M_Saro_Control_Acoustic')
    mats['M_SaroV2_ExtCinder'] = E.load_asset('/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_CinderBlocks')
    mats['M_SaroV2_ExtConcrete'] = E.load_asset('/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_ConcreteSlab')

    for k, m in mats.items():
        R.check('valid material slot target ' + k, isinstance(m, unreal.MaterialInterface))

    # 3. Upgrade Existing Control Room Wall Materials to True Painted CMU Block Courses
    # Preserves SM_Saro_ControlRoomFinishes UVs (metres) cleanly: 1.25 tiles/m -> ~0.80m tile width (20cm block courses!)
    saro_int_mats = '/Game/Signal47/Art/SaroInteriors/Materials'
    build_pbr_material(
        saro_int_mats, 'M_Saro_Control_UpperPaint',
        bc_tex=t_cmu_bc, n_tex=t_cmu_n, r_tex=t_cmu_r,
        tint=(0.44, 0.49, 0.49), metallic=0.0, specular=0.40, normal_strength=1.50, uv_scale=1.25)
    build_pbr_material(
        saro_int_mats, 'M_Saro_Control_LowerPaint',
        bc_tex=t_cmu_bc, n_tex=t_cmu_n, r_tex=t_cmu_r,
        tint=(0.085, 0.145, 0.165), metallic=0.0, specular=0.45, normal_strength=1.50, uv_scale=1.25)

    # 4. Import all 6 SARO V2 Static Meshes
    mesh_names = [
        'SM_SaroV2_MonumentSign',
        'SM_SaroV2_ExteriorArch',
        'SM_SaroV2_ControlShell',
        'SM_SaroV2_HeroConsoles',
        'SM_SaroV2_VendingMachine',
        'SM_SaroV2_CorridorDetail',
    ]
    for name in mesh_names:
        fbx = EXPORT_DIR / f'{name}.fbx'
        R.check('fbx exists ' + name, fbx.is_file(), str(fbx))
        dest_path = DEST + '/' + name
        if E.does_asset_exist(dest_path):
            R.check('replace existing ' + name, E.delete_asset(dest_path))
        mesh = R.import_mesh(fbx, DEST)
        bound = []
        for idx, slot in enumerate(mesh.get_editor_property('static_materials')):
            sname = str(slot.material_slot_name)
            R.check(f'{name} slot {sname}', sname in mats, sname)
            mesh.set_material(idx, mats[sname])
            bound.append(sname)
        nanite = mesh.get_editor_property('nanite_settings')
        nanite.enabled = False
        mesh.set_editor_property('nanite_settings', nanite)
        mesh.set_editor_property('support_ray_tracing', True)
        body = mesh.get_editor_property('body_setup')
        if body:
            inst = body.get_editor_property('default_instance')
            inst.set_editor_property('collision_enabled', unreal.CollisionEnabled.NO_COLLISION)
            inst.set_editor_property('collision_profile_name', 'NoCollision')
            body.set_editor_property('default_instance', inst)
        for lod in range(S.get_lod_count(mesh)):
            for sec in range(mesh.get_num_sections(lod)):
                S.enable_section_collision(mesh, False, lod, sec)
            bs = S.get_lod_build_settings(mesh, lod)
            bs.set_editor_property('use_full_precision_u_vs', True)
            S.set_lod_build_settings(mesh, lod, bs)
        tris = mesh.get_num_triangles(0)
        R.check(name + ' non-zero tris', tris > 0, tris)
        R.check('save mesh ' + name, E.save_loaded_asset(mesh))
        box = mesh.get_bounding_box()
        R.report['meshes'].append({
            'asset': mesh.get_path_name(),
            'triangles': tris,
            'materials': bound,
            'bounds_cm': [[round(box.min.x, 1), round(box.min.y, 1), round(box.min.z, 1)],
                          [round(box.max.x, 1), round(box.max.y, 1), round(box.max.z, 1)]],
        })

    R.report['status'] = 'PASS'
    R.flush()
    unreal.log('S47 SARO V2 IMPORT PASS: %d meshes imported' % len(mesh_names))


if __name__ == '__main__':
    main()
