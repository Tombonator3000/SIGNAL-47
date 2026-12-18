"""Import Etappe 7 First Slice textures, materials, SM_SaroV2_HeroConsoles, and SM_SaroE7_OperatorDeskKit into UE 5.9.

Run with:
  UnrealEditor-Cmd ... -ExecutePythonScript=.../import_saro_e7.py -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0 -unattended -nop4 -nosplash -nullrhi

NOTE: Never call E.delete_asset() on assets referenced by CalicheWorld_Art.umap; always use replace_existing=True.
"""
import json
import os
from pathlib import Path
import sys
import unreal

HERE = Path(__file__).resolve().parent
FIELD_DIR = HERE.parent / 'fieldintegration'
for p in (HERE, FIELD_DIR):
    if str(p) not in sys.path:
        sys.path.insert(0, str(p))

import import_recipe as R
import import_saro_v2 as v2

ROOT_GAME = '/Game/Signal47/Art/Saro1986/V2'
MAT_PKG = f'{ROOT_GAME}/Materials'
OFFICE_MAT_PKG = '/Game/Signal47/Art/Office/Materials'
TEX_SRC = Path('/home/tom/SIGNAL-47/unreal/ArtSource/SaroV2/textures_e7')
FBX_SRC = Path('/home/tom/SIGNAL-47/unreal/ArtSource/SaroV2/Export')
REPORT_OUT = Path('/home/tom/SIGNAL-47/unreal/Signal47/Saved/UE59/Etappe7/saro_e7_import_report.json')

E = unreal.EditorAssetLibrary
S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
TC = unreal.TextureCompressionSettings


def load_or_build_e7_materials():
    e7_names = (
        'M_SaroE7_ConsoleWalnut',
        'M_SaroE7_BeigeChassis',
        'M_SaroE7_ShiftLog',
        'M_SaroE7_Cable',
        'M_SaroE7_BrassTag',
        'M_SaroE7_BulbGlow',
    )
    mats = {}
    reimport_tex = os.environ.get('S47_E7_REIMPORT_TEX') == '1'
    rebuild_brass = os.environ.get('S47_E7_REBUILD_BRASS') == '1'
    missing = [m for m in e7_names if not E.does_asset_exist(f'{MAT_PKG}/{m}')]
    if not missing and not reimport_tex:
        for m in e7_names:
            if m == 'M_SaroE7_BrassTag' and rebuild_brass:
                mats[m] = v2.build_pbr_material(
                    MAT_PKG, 'M_SaroE7_BrassTag',
                    tint=(0.74, 0.55, 0.20), roughness=0.26, metallic=0.88, specular=0.55,
                )
            else:
                obj = E.load_asset(f'{MAT_PKG}/{m}')
                R.check(f'e7 material loaded {m}', isinstance(obj, unreal.MaterialInterface), f'{MAT_PKG}/{m}')
                mats[m] = obj
        return mats
    if not missing and reimport_tex:
        for m in e7_names:
            if m != 'M_SaroE7_ShiftLog':
                obj = E.load_asset(f'{MAT_PKG}/{m}')
                R.check(f'e7 material loaded {m}', isinstance(obj, unreal.MaterialInterface), f'{MAT_PKG}/{m}')
                mats[m] = obj
        t_log_bc = v2.import_tex(TEX_SRC / 'T_SaroE7_ShiftLog_BC.png', 'T_SaroE7_ShiftLog_BC', True, TC.TC_DEFAULT)
        t_log_n = v2.import_tex(TEX_SRC / 'T_SaroE7_ShiftLog_N.png', 'T_SaroE7_ShiftLog_N', False, TC.TC_NORMALMAP)
        t_log_r = v2.import_tex(TEX_SRC / 'T_SaroE7_ShiftLog_R.png', 'T_SaroE7_ShiftLog_R', False, TC.TC_DEFAULT)
        mats['M_SaroE7_ShiftLog'] = v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_ShiftLog',
            bc_tex=t_log_bc, n_tex=t_log_n, r_tex=t_log_r,
            tint=(1.0, 1.0, 1.0), specular=0.20, normal_strength=0.45,
        )
        return mats

    t_wal_bc = v2.import_tex(TEX_SRC / 'T_SaroE7_ConsoleWalnut_BC.png', 'T_SaroE7_ConsoleWalnut_BC', True, TC.TC_DEFAULT)
    t_wal_n = v2.import_tex(TEX_SRC / 'T_SaroE7_ConsoleWalnut_N.png', 'T_SaroE7_ConsoleWalnut_N', False, TC.TC_NORMALMAP)
    t_wal_r = v2.import_tex(TEX_SRC / 'T_SaroE7_ConsoleWalnut_R.png', 'T_SaroE7_ConsoleWalnut_R', False, TC.TC_DEFAULT)

    t_bge_bc = v2.import_tex(TEX_SRC / 'T_SaroE7_BeigeChassis_BC.png', 'T_SaroE7_BeigeChassis_BC', True, TC.TC_DEFAULT)
    t_bge_n = v2.import_tex(TEX_SRC / 'T_SaroE7_BeigeChassis_N.png', 'T_SaroE7_BeigeChassis_N', False, TC.TC_NORMALMAP)
    t_bge_r = v2.import_tex(TEX_SRC / 'T_SaroE7_BeigeChassis_R.png', 'T_SaroE7_BeigeChassis_R', False, TC.TC_DEFAULT)

    t_log_bc = v2.import_tex(TEX_SRC / 'T_SaroE7_ShiftLog_BC.png', 'T_SaroE7_ShiftLog_BC', True, TC.TC_DEFAULT)
    t_log_n = v2.import_tex(TEX_SRC / 'T_SaroE7_ShiftLog_N.png', 'T_SaroE7_ShiftLog_N', False, TC.TC_NORMALMAP)
    t_log_r = v2.import_tex(TEX_SRC / 'T_SaroE7_ShiftLog_R.png', 'T_SaroE7_ShiftLog_R', False, TC.TC_DEFAULT)

    t_cab_bc = v2.import_tex(TEX_SRC / 'T_SaroE7_Cable_BC.png', 'T_SaroE7_Cable_BC', True, TC.TC_DEFAULT)
    t_cab_n = v2.import_tex(TEX_SRC / 'T_SaroE7_Cable_N.png', 'T_SaroE7_Cable_N', False, TC.TC_NORMALMAP)
    t_cab_r = v2.import_tex(TEX_SRC / 'T_SaroE7_Cable_R.png', 'T_SaroE7_Cable_R', False, TC.TC_DEFAULT)
    t_cab_m = v2.import_tex(TEX_SRC / 'T_SaroE7_Cable_M.png', 'T_SaroE7_Cable_M', False, TC.TC_DEFAULT)

    builders = {
        'M_SaroE7_ConsoleWalnut': lambda: v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_ConsoleWalnut',
            bc_tex=t_wal_bc, n_tex=t_wal_n, r_tex=t_wal_r,
            tint=(1.0, 1.0, 1.0), specular=0.45, normal_strength=0.65,
        ),
        'M_SaroE7_BeigeChassis': lambda: v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_BeigeChassis',
            bc_tex=t_bge_bc, n_tex=t_bge_n, r_tex=t_bge_r,
            tint=(1.0, 1.0, 1.0), specular=0.42, normal_strength=0.55,
        ),
        'M_SaroE7_ShiftLog': lambda: v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_ShiftLog',
            bc_tex=t_log_bc, n_tex=t_log_n, r_tex=t_log_r,
            tint=(1.0, 1.0, 1.0), specular=0.28, normal_strength=0.45,
        ),
        'M_SaroE7_Cable': lambda: v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_Cable',
            bc_tex=t_cab_bc, n_tex=t_cab_n, r_tex=t_cab_r, m_tex=t_cab_m,
            tint=(1.0, 1.0, 1.0), metallic=0.05, specular=0.40, normal_strength=0.60,
        ),
        'M_SaroE7_BrassTag': lambda: v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_BrassTag',
            tint=(0.74, 0.55, 0.20), roughness=0.26, metallic=0.88, specular=0.55,
        ),
        'M_SaroE7_BulbGlow': lambda: v2.build_pbr_material(
            MAT_PKG, 'M_SaroE7_BulbGlow',
            tint=(1.0, 0.86, 0.64), roughness=0.20, metallic=0.0, specular=0.35,
            emissive_factor=(2.4, 1.85, 1.15),
        ),
    }
    for m in e7_names:
        mats[m] = E.load_asset(f'{MAT_PKG}/{m}') if m not in missing else builders[m]()
    return mats


def import_all():
    mats = load_or_build_e7_materials()

    existing_map = {
        'M_SaroV2_BrushedSteel': f'{OFFICE_MAT_PKG}/M_Office_BrushedMetal',
        'M_SaroV2_TankerGreen': f'{OFFICE_MAT_PKG}/M_Office_TankerGreen',
        'M_SaroV2_Walnut': f'{OFFICE_MAT_PKG}/M_Office_Walnut',
        'M_SaroV2_RubberBase': f'{MAT_PKG}/M_SaroV2_RubberBase',
        'M_SaroV2_DarkSteel': f'{MAT_PKG}/M_SaroV2_DarkSteel',
        'M_SaroV2_BeigeEnamel': f'{MAT_PKG}/M_SaroV2_BeigeEnamel',
        'M_SaroV2_CabinetGrey': f'{MAT_PKG}/M_SaroV2_CabinetGrey',
    }
    for slot_alias, asset_path in existing_map.items():
        mat_obj = E.load_asset(asset_path)
        R.check(f'existing material loaded {slot_alias}', isinstance(mat_obj, unreal.MaterialInterface), asset_path)
        mats[slot_alias] = mat_obj

    imported = {}
    stems = ('SM_SaroE7_OperatorDeskKit',) if os.environ.get('S47_E7_ONLY_DESK_KIT') == '1' else ('SM_SaroV2_HeroConsoles', 'SM_SaroE7_OperatorDeskKit')
    for stem in stems:
        fbx = FBX_SRC / f'{stem}.fbx'
        R.check(f'fbx exists {stem}', fbx.is_file(), str(fbx))
        mesh = R.import_mesh(fbx, ROOT_GAME)

        slots = list(mesh.get_editor_property('static_materials'))
        bound_slots = []
        for idx, slot in enumerate(slots):
            sname = str(slot.get_editor_property('material_slot_name'))
            target = mats.get(sname)
            R.check(f'{stem} slot {sname} resolved', target is not None, f'slot={idx} name={sname}')
            mesh.set_material(idx, target)
            bound_slots.append(f'{idx}:{sname}')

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
        R.check(f'{stem} non-zero tris', tris > 0, tris)
        R.check(f'save mesh {stem}', E.save_loaded_asset(mesh))
        box = mesh.get_bounding_box()
        imported[stem] = {
            'path': mesh.get_path_name(),
            'tris': tris,
            'slots': bound_slots,
            'bounds_min': [round(box.min.x, 2), round(box.min.y, 2), round(box.min.z, 2)],
            'bounds_max': [round(box.max.x, 2), round(box.max.y, 2), round(box.max.z, 2)],
        }
        print(f'SARO_E7_IMPORTED {stem} tris={tris} slots={len(bound_slots)}')

    REPORT_OUT.parent.mkdir(parents=True, exist_ok=True)
    REPORT_OUT.write_text(json.dumps({'status': 'PASS', 'meshes': imported}, indent=2) + '\n')
    print('SARO_E7_IMPORT_COMPLETE')


if __name__ == '__main__':
    import_all()
