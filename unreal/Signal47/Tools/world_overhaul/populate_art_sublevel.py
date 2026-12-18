#!/usr/bin/env python3
"""Etappe 2: Check CPU access on g874/g664 and populate CalicheWorld_Art.umap
with verified Megascans mesas/cliffs, sandstone boulders, New Mexico desert flora,
weathered fences, and grounding/road decals around all 6 hero locations.

Bootstrap only, immediately after build_art_sublevel creates a fresh map.
Run via q.py + UnrealEditor-Cmd against /home/tom/SIGNAL-47/unreal/Signal47/Signal47.uproject.
"""
import json
import math
import random
import sys
from pathlib import Path
import unreal

MAP_PKG = '/Game/Signal47/Maps/CalicheWorld_Art'
ROAD_STRIP_ASSETS = [
    '/Game/Web/Geo/geo_007/StaticMeshes/g874',
    '/Game/Web/Geo/geo_005/StaticMeshes/g664',
]

MANAGED_FOLDERS = {
    '01_SARO',
    '02_Caliche',
    '03_Motel',
    '04_AldereteFarm',
    '05_Station01',
    '06_HighwayCorridor',
}

# Verified asset catalog from Content/
ASSETS_MESAS = [
    '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL02',
    '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL06',
    '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14',
    '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1',
    '/Game/Northwood/EpicContent/Megascans/Meshes/Canyon_Sandstone_Cliff_Base_LOD0_ulqtdgx',
    '/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_Formation',
]

ASSETS_BOULDERS = [
    '/Game/Northwood/EpicContent/Megascans/Meshes/Canyon_Sandstone_Boulder_LOD0_ulcuajx',
    '/Game/Northwood/EpicContent/Megascans/Meshes/Canyon_Sandstone_Boulder_LOD0_vbhtdixga',
    '/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock',
    '/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_PileRock',
    '/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_Mound',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Outcrop_A',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Boulder_A',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Boulder_B',
]

ASSETS_FLORA = [
    '/Game/DesertPlants/SM_DP_Yucca_A',
    '/Game/DesertPlants/SM_DP_Yucca_B',
    '/Game/DesertPlants/SM_DP_Creosote_A',
    '/Game/DesertPlants/SM_DP_Creosote_B',
    '/Game/DesertPlants/SM_DP_Mesquite_A',
    '/Game/DesertPlants/SM_DP_Cholla_A',
    '/Game/CalicheStreet/NatureVegetation/SM_CN_Sage_A',
    '/Game/CalicheStreet/NatureVegetation/SM_CN_Sage_B',
    '/Game/CalicheStreet/NatureVegetation/SM_CN_Grass_A',
    '/Game/CalicheStreet/NatureVegetation/SM_CN_Grass_B',
    '/Game/CalicheStreet/NatureVegetation/SM_CN_Yucca_A',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_DryScrub_A',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_DryGrass_A',
]

ASSETS_FENCE = [
    '/Game/Lived/Farmyard/SM_Yard_FencePost',
    '/Game/Lived/Farmyard/SM_Yard_BarbedSpan',
    '/Game/Lived/Farmyard/SM_Yard_PipePanel',
]

ASSETS_DECALS = [
    '/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_AsphaltPatch',
    '/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris',
    '/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain',
    '/Game/FarmBuildings/Materials/M_Farm_TrackDecal',
    '/Game/FarmBuildings/Materials/M_Farm_GroundBand',
]


def smooth(a, b, x):
    if x <= a:
        return 0.0
    if x >= b:
        return 1.0
    t = (x - a) / (b - a)
    return t * t * (3.0 - 2.0 * t)


def gauss_hill(z, center, sigma):
    d = (z - center) / sigma
    return math.exp(-0.5 * d * d)


# Exact replica of S47RoadTerrain Catmull-Rom LUT & hills for clean offline corridor placement
def _build_hwy_lut():
    pts = [
        (0.0, 645.0), (0.0, 675.0), (-18.0, 820.0), (-30.0, 980.0),
        (4.0, 1180.0), (32.0, 1380.0), (20.0, 1580.0), (-15.0, 1740.0),
        (0.0, 1890.0), (0.0, 1915.0),
    ]
    dense = []
    segs = len(pts) - 1
    samples_per_seg = 120
    for i in range(segs):
        p0 = pts[max(0, i - 1)]
        p1 = pts[i]
        p2 = pts[i + 1]
        p3 = pts[min(segs, i + 2)]
        for s in range(samples_per_seg):
            t = s / samples_per_seg
            t2, t3 = t * t, t * t * t
            x = 0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * t + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2 + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3)
            z = 0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * t + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
            dense.append((x, z))
    dense.append(pts[-1])
    z_min, z_max, step = 645.0, 1915.0, 4.0
    n = int((z_max - z_min) / step) + 1
    xs = [0.0] * n
    k = 0
    for i in range(n):
        z = z_min + i * step
        while k + 2 < len(dense) and dense[k + 1][1] < z:
            k += 1
        z0, z1 = dense[k][1], dense[k + 1][1]
        t = max(0.0, min(1.0, (z - z0) / (z1 - z0))) if z1 > z0 + 1e-6 else 0.0
        env = smooth(645.0, 685.0, z) * (1.0 - smooth(1875.0, 1915.0, z))
        xs[i] = (dense[k][0] * (1.0 - t) + dense[k + 1][0] * t) * env
    slopes = [0.0] * n
    for i in range(n):
        i0, i1 = max(0, i - 1), min(n - 1, i + 1)
        dz = (i1 - i0) * step
        slopes[i] = (xs[i1] - xs[i0]) / dz if dz > 1e-6 else 0.0
    return z_min, step, xs, slopes


_ZMIN, _ZSTEP, _HWY_XS, _HWY_SLOPES = _build_hwy_lut()


def highway_sample(z):
    cx, dx = 0.0, 0.0
    if 60.0 < z < 165.0:
        u = (z - 60.0) / 105.0
        s, c = math.sin(math.pi * u), math.cos(math.pi * u)
        cx = 6.5 * s * s
        dx = 6.5 * 2.0 * s * c * (math.pi / 105.0)
    elif 225.0 < z < 335.0:
        u = (z - 225.0) / 110.0
        s, c = math.sin(math.pi * u), math.cos(math.pi * u)
        cx = -8.5 * s * s
        dx = -8.5 * 2.0 * s * c * (math.pi / 110.0)
    elif _ZMIN <= z <= 1915.0:
        f = max(0.0, min(len(_HWY_XS) - 1.0001, (z - _ZMIN) / _ZSTEP))
        idx = int(f)
        a = f - idx
        cx = _HWY_XS[idx] * (1.0 - a) + _HWY_XS[idx + 1] * a
        dx = _HWY_SLOPES[idx] * (1.0 - a) + _HWY_SLOPES[idx + 1] * a
    inv = 1.0 / math.sqrt(dx * dx + 1.0)
    tx, tz = dx * inv, inv
    nx, nz = tz, -tx
    yaw_deg = -math.degrees(math.atan2(tx, tz))
    return cx, nx, nz, yaw_deg


def profile_raw_z(z):
    if 60.0 < z < 165.0:
        env = smooth(60.0, 82.0, z) * (1.0 - smooth(143.0, 165.0, z))
        return env * (0.35 + 2.4 * gauss_hill(z, 112.0, 18.0))
    if 225.0 < z < 335.0:
        env = smooth(225.0, 247.0, z) * (1.0 - smooth(313.0, 335.0, z))
        return env * (0.35 + 2.2 * gauss_hill(z, 280.0, 19.0))
    if 645.0 < z < 1915.0:
        env = smooth(645.0, 685.0, z) * (1.0 - smooth(1875.0, 1915.0, z))
        hills = 0.45 + 5.4 * gauss_hill(z, 840.0, 85.0) + 6.8 * gauss_hill(z, 1360.0, 105.0) + 3.8 * gauss_hill(z, 1780.0, 65.0)
        return env * hills
    return 0.0


def _road_base(x, z):
    return (
        1.1 * math.sin(x * 0.0061 + 0.7) * math.cos(z * 0.0047 + 0.3)
        + 0.7 * math.sin((x + z) * 0.0032 + 1.9)
        + 0.4 * math.sin(z * 0.011 - x * 0.004 + 0.4)
    )


_B0 = _road_base(-1.8, 0.0)


def road_shape_raw_y(x, z):
    w = x + 330.0 + 0.25 * (z - 500.0)
    wash = math.exp(-w * w / 520.0) * smooth(-150.0, 60.0, z)
    dx, dz = x + 250.0, z - 300.0
    a = math.atan2(dz, dx)
    hills = smooth(1300.0, 2400.0, math.hypot(dx, dz)) * (12.0 + 9.0 * math.sin(a * 5.0 + 1.3) + 5.0 * math.sin(a * 13.0))
    return _road_base(x, z) - _B0 - 1.3 * wash + hills


def hwy_delta_y(local_off, z):
    d = abs(local_off)
    if d >= 110.0:
        return 0.0
    return profile_raw_z(z) * (1.0 - smooth(24.0, 110.0, d))


def corridor_ground_y(wx, wz, local_off):
    return road_shape_raw_y(wx, wz) + hwy_delta_y(local_off, wz)


def to_ue(three_x, three_y_up, three_z, origin=(0.0, 0.0, 0.0)):
    return unreal.Vector(
        (origin[0] + three_x) * 100.0,
        (origin[2] + three_z) * 100.0,
        (origin[1] + three_y_up) * 100.0,
    )


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    try:
        import build_art_sublevel as art
    finally:
        sys.path.pop(0)
    check = art.require
    check(Path(art.__file__).resolve() == Path(__file__).resolve().with_name('build_art_sublevel.py')
          and MAP_PKG == art.MAP_PKG, 'Unexpected seed helper')
    map_path = art.target()
    before = art.fingerprint(map_path)
    receipt = art.seed_report(before)
    check(receipt.is_file() and not receipt.is_symlink(), 'Protected art level. Only a fresh anchor seed may be populated.')
    seed = json.loads(receipt.read_bytes())
    check(seed.get('sha256') == before and seed.get('map') == MAP_PKG and seed.get('created') == 6,
          'Art seed mismatch')
    eal = unreal.EditorAssetLibrary
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    check(les.load_level(MAP_PKG), 'Cannot load art seed')
    actors = art.current(eas)
    check(len(actors) == 6 and art.identities(actors) == seed['anchors'] and art.anchor_set(actors) == seed['verified_anchors'], 'Not a six-anchor seed')

    # Part A: Check CPU access on g874 / g664 for runtime curved-road warping & physics cooking
    cpu_access_results = {}
    for asset_path in ROAD_STRIP_ASSETS:
        check(eal.does_asset_exist(asset_path), f'Missing road strip asset {asset_path}')
        mesh = unreal.load_asset(asset_path)
        check(mesh and mesh.get_editor_property('allow_cpu_access'), 'Road requires CPU access: ' + asset_path)
        bounds = mesh.get_bounding_box()
        cpu_access_results[asset_path] = {
            'allow_cpu_access': bool(mesh.get_editor_property('allow_cpu_access')),
            'bounds_min': [round(bounds.min.x, 1), round(bounds.min.y, 1), round(bounds.min.z, 1)],
            'bounds_max': [round(bounds.max.x, 1), round(bounds.max.y, 1), round(bounds.max.z, 1)],
        }

    # Verify & preload all curated assets
    all_asset_paths = ASSETS_MESAS + ASSETS_BOULDERS + ASSETS_FLORA + ASSETS_FENCE + ASSETS_DECALS
    loaded_assets = {}
    missing_assets = []
    for path in all_asset_paths:
        if not eal.does_asset_exist(path):
            missing_assets.append(path)
            continue
        obj = unreal.load_asset(path)
        if obj is None:
            missing_assets.append(path)
        else:
            loaded_assets[path] = obj
    check(not missing_assets, f'Missing art sublevel assets: {missing_assets}')

    # Folder names describe the scene. They never grant permission to remove actors.
    counts = {f: 0 for f in MANAGED_FOLDERS}
    expected_assets = {}

    def record(actor, folder, asset):
        guid = actor.get_editor_property('actor_guid').to_string()
        check(guid not in expected_assets, 'Duplicate art actor')
        expected_assets[guid] = (folder, asset.get_path_name())
        counts[folder] += 1

    def verify(placed):
        check(len(placed) == 449 and art.anchor_set(placed) == seed['verified_anchors'], 'Art actor count or anchors')
        check(art.identities(placed) == seed['anchors'], 'Art anchor placements changed')
        actual = {}
        for actor in placed:
            if isinstance(actor, unreal.TargetPoint):
                continue
            if isinstance(actor, unreal.StaticMeshActor):
                asset = actor.static_mesh_component.static_mesh
            else:
                check(isinstance(actor, unreal.DecalActor), 'Unexpected art actor')
                asset = actor.decal.get_decal_material()
            check(asset, 'Unassigned art asset')
            guid = actor.get_editor_property('actor_guid').to_string()
            actual[guid] = (str(actor.get_folder_path()), asset.get_path_name())
        check(actual == expected_assets, 'Art placements changed')

    def spawn_mesh(folder, label, asset_path, loc, rot_deg, scale_xyz, cast_shadow=False, collision_profile='NoCollision'):
        mesh = loaded_assets[asset_path]
        # UE5 Python Rotator positional args are (roll, pitch, yaw); always pass by keyword.
        actor = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.Rotator(roll=rot_deg[0], pitch=rot_deg[2], yaw=rot_deg[1]))
        check(actor is not None, f'Failed to spawn {label}')
        smc = actor.static_mesh_component
        smc.set_static_mesh(mesh)
        smc.set_cast_shadow(cast_shadow)
        smc.set_collision_profile_name(collision_profile)
        actor.set_actor_scale3d(unreal.Vector(scale_xyz[0], scale_xyz[1], scale_xyz[2]))
        actor.set_actor_label(label)
        actor.set_folder_path(folder)
        record(actor, folder, mesh)
        return actor

    def spawn_decal(folder, label, mat_path, loc, yaw_deg, size_cm):
        mat = loaded_assets[mat_path]
        actor = eas.spawn_actor_from_class(unreal.DecalActor, loc, unreal.Rotator(roll=0.0, pitch=-90.0, yaw=yaw_deg))
        check(actor is not None, f'Failed to spawn decal {label}')
        dc = actor.decal
        dc.set_decal_material(mat)
        base = dc.decal_size
        actor.set_actor_scale3d(unreal.Vector(
            size_cm[0] / max(1.0, base.x),
            size_cm[1] / max(1.0, base.y),
            size_cm[2] / max(1.0, base.z),
        ))
        actor.set_actor_label(label)
        actor.set_folder_path(folder)
        record(actor, folder, mat)
        return actor

    def add_fence_run(folder, prefix, pts_three, base_y_fn, origin=(0.0, 0.0, 0.0)):
        span_mesh = loaded_assets['/Game/Lived/Farmyard/SM_Yard_BarbedSpan']
        bb = span_mesh.get_bounding_box()
        span_w_m = max(0.5, (bb.max.x - bb.min.x) / 100.0)
        span_cx_m = 0.5 * (bb.max.x + bb.min.x) / 100.0
        for i in range(len(pts_three) - 1):
            x0, z0 = pts_three[i]
            x1, z1 = pts_three[i + 1]
            y0 = base_y_fn(x0, z0)
            y1 = base_y_fn(x1, z1)
            dx, dz = x1 - x0, z1 - z0
            dist = math.hypot(dx, dz)
            if dist < 1.0:
                continue
            yaw = math.degrees(math.atan2(dz, dx))
            spawn_mesh(
                folder, f'{prefix}_Post_{i}',
                '/Game/Lived/Farmyard/SM_Yard_FencePost',
                to_ue(x0, y0, z0, origin), (0.0, yaw, 0.0), (1.0, 1.0, 1.0),
                cast_shadow=False, collision_profile='NoCollision',
            )
            scale_x = max(0.5, dist / span_w_m)
            # Align local mesh center cleanly to midpoint between post i and post i+1
            ux, uz = dx / dist, dz / dist
            mid_x = 0.5 * (x0 + x1) - ux * (span_cx_m * scale_x)
            mid_z = 0.5 * (z0 + z1) - uz * (span_cx_m * scale_x)
            mid_y = 0.5 * (y0 + y1)
            spawn_mesh(
                folder, f'{prefix}_Span_{i}',
                '/Game/Lived/Farmyard/SM_Yard_BarbedSpan',
                to_ue(mid_x, mid_y, mid_z, origin), (0.0, yaw, 0.0), (scale_x, 1.0, 1.0),
                cast_shadow=False, collision_profile='NoCollision',
            )
        lx, lz = pts_three[-1]
        spawn_mesh(
            folder, f'{prefix}_Post_End',
            '/Game/Lived/Farmyard/SM_Yard_FencePost',
            to_ue(lx, base_y_fn(lx, lz), lz, origin), (0.0, 0.0, 0.0), (1.0, 1.0, 1.0),
            cast_shadow=False, collision_profile='NoCollision',
        )

    rng = random.Random(198602)

    # ------------------------------------------------------------------
    # 01_SARO (saro frame origin (0,0,0); view 01 is at (-14, 22) looking toward (0, -2))
    # ------------------------------------------------------------------
    saro_mesas = [
        (-135.0, -4.0, -110.0, 28.0, (1.45, 1.35, 1.15), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (-45.0,  -4.5, -135.0, 12.0, (1.70, 1.50, 1.25), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (65.0,   -4.5, -130.0, -15.0, (1.50, 1.40, 1.20), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
        (150.0,  -4.0, -90.0, -45.0, (1.40, 1.35, 1.10), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
        (170.0,  -3.5,  30.0, -82.0, (1.15, 1.10, 0.95), '/Game/Northwood/EpicContent/Megascans/Meshes/Canyon_Sandstone_Cliff_Base_LOD0_ulqtdgx'),
    ]
    for idx, (mx, my, mz, yaw, sc, asset) in enumerate(saro_mesas):
        spawn_mesh('01_SARO', f'SARO_Mesa_{idx}', asset, to_ue(mx, my, mz), (0.0, yaw, 0.0), sc, cast_shadow=False, collision_profile='NoCollision')

    saro_boulders = [
        (-36.0, -0.70, -24.0, 1.3), (-44.0, -0.60, 12.0, 1.5), (38.0, -0.70, -16.0, 1.4),
        (46.0, -0.60, 22.0, 1.6), (-29.0, -0.65, 42.0, 1.2), (34.0, -0.55, 48.0, 1.4),
    ]
    for idx, (bx, by, bz, bs) in enumerate(saro_boulders):
        asset = ASSETS_BOULDERS[idx % 4]
        spawn_mesh('01_SARO', f'SARO_Boulder_{idx}', asset, to_ue(bx, by, bz), (0.0, rng.uniform(0, 360), 0.0), (bs, bs * rng.uniform(0.85, 1.2), bs * 0.9), cast_shadow=True, collision_profile='BlockAll')

    for i in range(28):
        ang = (i / 28.0) * 2.0 * math.pi + rng.uniform(-0.08, 0.08)
        rad = rng.uniform(28.0, 56.0)
        fx, fz = math.cos(ang) * rad, math.sin(ang) * rad
        if abs(fx + 14.0) < 7.0 and abs(fz - 22.0) < 7.0:
            continue  # Keep camera sightline clear
        if abs(fx) < 22.0 and -12.0 < fz < 28.0:
            continue  # Keep main SARO yard/road clear
        # Keep the seeded yucca out of the garage and the service truck. Consume the
        # original draws above so later props keep their positions. Fresh seeds only.
        if i == 0 and 31.85 <= fx <= 38.35 and -5.25 <= fz <= 5.50:
            fx, fz = 42.0, -3.0
        asset = ASSETS_FLORA[i % len(ASSETS_FLORA)]
        sc = rng.uniform(0.85, 1.35)
        spawn_mesh('01_SARO', f'SARO_Flora_{i}', asset, to_ue(fx, -0.58, fz), (0.0, rng.uniform(0, 360), 0.0), (sc, sc, sc), cast_shadow=False, collision_profile='NoCollision')

    add_fence_run('01_SARO', 'SARO_NWFence', [(-48.0, -28.0), (-48.0, -14.0), (-48.0, 0.0), (-48.0, 14.0), (-48.0, 28.0)], lambda _x, _z: -0.45)

    # ------------------------------------------------------------------
    # 02_Caliche (road frame origin (8000,0,0); view 04 camera at (8004, 2036, 7.6) -> (7986, 2110, 6.8))
    # Anchor/pad base Y = 4.7; frame west/southwest mesa backdrop like ref_01
    # ------------------------------------------------------------------
    ROAD_ORIGIN = (8000.0, 0.0, 0.0)
    caliche_mesas = [
        (-175.0, 1.5, 2130.0,  62.0, (1.45, 1.35, 1.15), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
        (-145.0, 1.5, 2245.0,  34.0, (1.60, 1.45, 1.25), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (-95.0,  1.8, 2340.0,  12.0, (1.45, 1.35, 1.15), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (165.0,  1.5, 2230.0, -48.0, (1.35, 1.25, 1.05), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
    ]
    for idx, (mx, my, mz, yaw, sc, asset) in enumerate(caliche_mesas):
        spawn_mesh('02_Caliche', f'Caliche_Mesa_{idx}', asset, to_ue(mx, my, mz, ROAD_ORIGIN), (0.0, yaw, 0.0), sc, cast_shadow=False, collision_profile='NoCollision')

    # Outer desert perimeter rocks & shrubs strictly clear of street/Night Shift station (-30..+30) and buildings
    caliche_boulders = [
        (-48.0, 4.2, 2020.0, 1.3), (-54.0, 4.2, 2165.0, 1.5), (42.0, 4.2, 2030.0, 1.2),
        (50.0, 4.2, 2140.0, 1.4), (-44.0, 4.2, 2230.0, 1.3), (46.0, 4.2, 2245.0, 1.4),
    ]
    for idx, (bx, by, bz, bs) in enumerate(caliche_boulders):
        spawn_mesh('02_Caliche', f'Caliche_Boulder_{idx}', ASSETS_BOULDERS[idx % len(ASSETS_BOULDERS)], to_ue(bx, by, bz, ROAD_ORIGIN), (0.0, rng.uniform(0, 360), 0.0), (bs, bs, bs * 0.85), cast_shadow=True, collision_profile='NoCollision')

    for i in range(24):
        side = -1.0 if i % 2 == 0 else 1.0
        fx = side * rng.uniform(36.0, 68.0)
        fz = 1985.0 + (i // 2) * 24.0 + rng.uniform(-6.0, 6.0)
        if 2055.0 <= fz <= 2145.0 and -60.0 < fx < -20.0:
            fx = -68.0  # Keep behind Night Shift gas station & workshop apron
        asset = ASSETS_FLORA[i % len(ASSETS_FLORA)]
        sc = rng.uniform(0.85, 1.30)
        spawn_mesh('02_Caliche', f'Caliche_Flora_{i}', asset, to_ue(fx, 4.55, fz, ROAD_ORIGIN), (0.0, rng.uniform(0, 360), 0.0), (sc, sc, sc), cast_shadow=False, collision_profile='NoCollision')

    # ------------------------------------------------------------------
    # 03_Motel (saro frame origin (0,0,0), motel around (-2.5, -2.18, 650), cam (-6, 636) -> (-36, 682))
    # Keep closed 360-deg canyon cliff/mesa meshes pushed far back into NW background so zero shell backs show.
    # Ground sits around Y = -2.18 m in SARO frame (MOTEL_AT.Y = -2.1786; S47RoadShape road frame (-14.75, 386)).
    # ------------------------------------------------------------------
    _motel_raw0 = road_shape_raw_y(-14.75, 386.0)
    def motel_ground_y(sx, sz):
        rx, rz = sx + 24.0, sz - 300.0
        d = math.hypot(rx + 14.75, rz - 386.0)
        return -2.18 + (road_shape_raw_y(rx, rz) - _motel_raw0) * smooth(45.0, 110.0, d)

    motel_mesas = [
        (-185.0, -3.5, 765.0, 42.0, (1.45, 1.35, 1.15), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (-115.0, -3.5, 835.0, 18.0, (1.55, 1.40, 1.20), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (-220.0, -3.5, 695.0, 65.0, (1.30, 1.20, 1.00), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
    ]
    for idx, (mx, my, mz, yaw, sc, asset) in enumerate(motel_mesas):
        spawn_mesh('03_Motel', f'Motel_Mesa_{idx}', asset, to_ue(mx, my, mz), (0.0, yaw, 0.0), sc, cast_shadow=False, collision_profile='NoCollision')

    # Strictly clear of MOTEL_RECT + pool + apron (X [-66.5,-29.0], Z [649.5,724.0]) and SARO_HWY (X [-30.5,-17.5])
    motel_perimeter = [
        (-68.5, 658.0, 1.15, ASSETS_BOULDERS[2]), (-70.0, 682.0, 1.25, ASSETS_BOULDERS[3]),
        (-69.0, 710.0, 1.15, ASSETS_BOULDERS[6]), (-54.0, 645.5, 0.90, ASSETS_BOULDERS[2]),
        (-43.5, 646.5, 0.85, ASSETS_BOULDERS[3]), (-58.0, 726.0, 1.10, ASSETS_BOULDERS[2]),
        (-46.5, 726.5, 1.00, ASSETS_BOULDERS[6]), (-36.0, 725.5, 1.05, ASSETS_BOULDERS[3]),
        (-15.5, 696.0, 1.05, ASSETS_BOULDERS[6]), (-14.5, 714.0, 0.95, ASSETS_BOULDERS[2]),
    ]
    for idx, (bx, bz, bs, b_asset) in enumerate(motel_perimeter):
        by = motel_ground_y(bx, bz) - 0.22
        spawn_mesh('03_Motel', f'Motel_Boulder_{idx}', b_asset, to_ue(bx, by, bz), (0.0, rng.uniform(0, 360), 0.0), (bs, bs, bs * 0.85), cast_shadow=True, collision_profile='BlockAll')

    for i in range(28):
        if i < 10:
            fx = -67.5 - rng.uniform(0.0, 10.0)
            fz = 648.0 + i * 7.8
        elif i < 19:
            fx = -34.0 - (i - 10) * 3.2 - rng.uniform(-0.6, 0.6)
            fz = 725.5 + rng.uniform(0.0, 6.0)
        elif i < 24:
            fx = -54.0 + (i - 19) * 4.8 + rng.uniform(-0.5, 0.5)
            fz = 648.0 - rng.uniform(0.0, 6.0)
        else:
            fx = -15.5 + rng.uniform(0.0, 4.5)
            fz = 670.0 + (i - 24) * 12.0
        fy = motel_ground_y(fx, fz) - 0.05
        asset = ASSETS_FLORA[(i + 3) % len(ASSETS_FLORA)]
        sc = rng.uniform(0.85, 1.30)
        spawn_mesh('03_Motel', f'Motel_Flora_{i}', asset, to_ue(fx, fy, fz), (0.0, rng.uniform(0, 360), 0.0), (sc, sc, sc), cast_shadow=False, collision_profile='NoCollision')

    # ------------------------------------------------------------------
    # 04_AldereteFarm (saro frame origin (0,0,0), farm around (112, 0.0, 505), cam (82, 476) -> (120, 514))
    # ------------------------------------------------------------------
    farm_mesas = [
        (225.0, -3.5, 570.0, -48.0, (1.40, 1.30, 1.10), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (175.0, -3.5, 640.0, -18.0, (1.50, 1.35, 1.15), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (260.0, -3.5, 490.0, -78.0, (1.25, 1.20, 1.00), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
    ]
    for idx, (mx, my, mz, yaw, sc, asset) in enumerate(farm_mesas):
        spawn_mesh('04_AldereteFarm', f'Farm_Mesa_{idx}', asset, to_ue(mx, my, mz), (0.0, yaw, 0.0), sc, cast_shadow=False, collision_profile='NoCollision')

    add_fence_run('04_AldereteFarm', 'Farm_SouthFence', [(78.0, 534.0), (90.0, 534.0), (102.0, 534.0), (114.0, 534.0)], lambda _x, _z: 0.0)
    farm_boulders = [(146.0, -0.45, 486.0, 1.3), (154.0, -0.45, 524.0, 1.4), (92.0, -0.45, 538.0, 1.1)]
    for idx, (bx, by, bz, bs) in enumerate(farm_boulders):
        spawn_mesh('04_AldereteFarm', f'Farm_Boulder_{idx}', ASSETS_BOULDERS[(idx + 4) % len(ASSETS_BOULDERS)], to_ue(bx, by, bz), (0.0, rng.uniform(0, 360), 0.0), (bs, bs, bs * 0.9), cast_shadow=True, collision_profile='BlockAll')

    for i in range(20):
        ang = (i / 20.0) * 2.0 * math.pi
        rad = rng.uniform(32.0, 52.0)
        fx, fz = 116.0 + math.cos(ang) * rad, 508.0 + math.sin(ang) * rad
        if math.hypot(fx - 82.0, fz - 476.0) < 14.0:
            continue  # Keep camera foreground clear
        if abs(fz - 492.0) < 6.0 and fx < 115.0:
            continue  # Keep ranch road clear
        sc = rng.uniform(0.85, 1.25)
        spawn_mesh('04_AldereteFarm', f'Farm_Flora_{i}', ASSETS_FLORA[(i + 5) % len(ASSETS_FLORA)], to_ue(fx, -0.10, fz), (0.0, rng.uniform(0, 360), 0.0), (sc, sc, sc), cast_shadow=False, collision_profile='NoCollision')

    # ------------------------------------------------------------------
    # 05_Station01 (station01 origin (0,0,8000), cam (-20, 8034, 2.2) -> (2, 7998, 1.6))
    # ------------------------------------------------------------------
    st01_mesas = [
        (82.0,  -3.5, 7925.0, -42.0, (1.35, 1.25, 1.05), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
        (12.0,  -3.5, 7905.0,  10.0, (1.45, 1.35, 1.15), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (-68.0, -3.5, 7920.0,  55.0, (1.30, 1.25, 1.05), '/Game/Northwood/EpicContent/Megascans/Meshes/Canyon_Sandstone_Cliff_Base_LOD0_ulqtdgx'),
    ]
    for idx, (mx, my, mz, yaw, sc, asset) in enumerate(st01_mesas):
        spawn_mesh('05_Station01', f'Station01_Mesa_{idx}', asset, to_ue(mx, my, mz), (0.0, yaw, 0.0), sc, cast_shadow=False, collision_profile='NoCollision')

    st01_boulders = [(-32.0, -0.50, 7992.0, 1.3), (30.0, -0.50, 7988.0, 1.4), (26.0, -0.50, 8026.0, 1.2), (-34.0, -0.50, 8014.0, 1.2)]
    for idx, (bx, by, bz, bs) in enumerate(st01_boulders):
        spawn_mesh('05_Station01', f'Station01_Boulder_{idx}', ASSETS_BOULDERS[idx % len(ASSETS_BOULDERS)], to_ue(bx, by, bz), (0.0, rng.uniform(0, 360), 0.0), (bs, bs, bs * 0.9), cast_shadow=True, collision_profile='BlockAll')

    for i in range(20):
        ang = (i / 20.0) * 2.0 * math.pi
        rad = rng.uniform(24.0, 44.0)
        fx, fz = math.cos(ang) * rad, 8000.0 + math.sin(ang) * rad
        if abs(fx + 20.0) < 8.0 and abs(fz - 8034.0) < 8.0:
            continue
        if fx < -10.0 and 7994.0 < fz < 8018.0:
            continue  # Keep access track clear
        sc = rng.uniform(0.85, 1.25)
        spawn_mesh('05_Station01', f'Station01_Flora_{i}', ASSETS_FLORA[(i + 7) % len(ASSETS_FLORA)], to_ue(fx, -0.25, fz), (0.0, rng.uniform(0, 360), 0.0), (sc, sc, sc), cast_shadow=False, collision_profile='NoCollision')

    # ------------------------------------------------------------------
    # 06_HighwayCorridor (road frame origin (8000,0,0), Z=720..1860 following curves & hills)
    # Cam 08 is at (8014, 1180, 3.6) -> (7994, 1080, 5.2), matching ref_02
    # ------------------------------------------------------------------
    corridor_mesas = [
        (-165.0, -3.5,  760.0,  38.0, (1.55, 1.40, 1.20), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
        (-155.0, -3.0,  940.0,  58.0, (1.50, 1.40, 1.20), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (-185.0, -3.5, 1140.0,  72.0, (1.40, 1.30, 1.10), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
        (145.0,  -3.5,  820.0, -52.0, (1.45, 1.35, 1.15), '/Game/Northwood/EpicContent/Megascans/Meshes/S_Huge_Canyon_Sandstone_Cliff_vcepbapga_high_Var1'),
        (170.0,  -3.0, 1020.0, -68.0, (1.35, 1.30, 1.10), '/Game/Northwood/EpicContent/Megascans/Meshes/Canyon_Sandstone_Cliff_Base_LOD0_ulqtdgx'),
        (-150.0, -3.0, 1540.0,  45.0, (1.50, 1.40, 1.15), '/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14'),
    ]
    for idx, (mx, my, mz, yaw, sc, asset) in enumerate(corridor_mesas):
        spawn_mesh('06_HighwayCorridor', f'Hwy_Mesa_{idx}', asset, to_ue(mx, my, mz, ROAD_ORIGIN), (0.0, yaw, 0.0), sc, cast_shadow=False, collision_profile='NoCollision')

    for k, z in enumerate(range(720, 1880, 40)):
        cx, nx, nz, yaw_hwy = highway_sample(float(z))
        for side in (-1.0, 1.0):
            # Grounded shoulder rocks strictly clear of 12 m road, +15 m poles, -21.5 m west fence, and camera (8014, 1180)
            lat_b = side * rng.uniform(24.0, 36.0)
            bx, bz = cx + lat_b * nx, z + lat_b * nz
            by = corridor_ground_y(bx, bz, lat_b) - 0.55
            if k % 2 == 0 and not (abs(bx - 14.0) < 9.0 and abs(bz - 1180.0) < 14.0):
                b_asset = ASSETS_BOULDERS[(k + (0 if side < 0 else 3)) % len(ASSETS_BOULDERS)]
                bs = rng.uniform(0.75, 1.35)
                spawn_mesh('06_HighwayCorridor', f'Hwy_Boulder_{k}_{int(side > 0)}', b_asset, to_ue(bx, by, bz, ROAD_ORIGIN), (0.0, rng.uniform(0, 360), 0.0), (bs, bs * rng.uniform(0.85, 1.15), bs * 0.8), cast_shadow=False, collision_profile='NoCollision')
            for sub in range(3):
                # Dense desert scrub/yucca/sage right from 8.5..12.5 m roadside shoulder out to 34 m
                lat_off = rng.uniform(8.5, 12.2) if sub == 0 else rng.uniform(17.5, 34.0)
                if side < 0 and abs(lat_off - 21.5) < 1.8:
                    lat_off += 3.0
                lat_f = side * lat_off
                fz_j = z + rng.uniform(-16.0, 16.0)
                fx, fz = cx + lat_f * nx, fz_j + lat_f * nz
                if abs(fx - 14.0) < 7.0 and abs(fz - 1180.0) < 10.0:
                    continue
                fy = corridor_ground_y(fx, fz, lat_f) - 0.08
                f_asset = ASSETS_FLORA[(k * 3 + sub + (1 if side > 0 else 0)) % len(ASSETS_FLORA)]
                f_sc = rng.uniform(0.85, 1.35)
                spawn_mesh('06_HighwayCorridor', f'Hwy_Flora_{k}_{int(side > 0)}_{sub}', f_asset, to_ue(fx, fy, fz, ROAD_ORIGIN), (0.0, rng.uniform(0, 360), 0.0), (f_sc, f_sc, f_sc), cast_shadow=False, collision_profile='NoCollision')

    # West ranch fence segments curved cleanly along 21.5 m offset near ref_02 foreground (Z=920..1240)
    fence_west_pts = []
    for z in range(900, 1260, 12):
        cx, nx, nz, _ = highway_sample(float(z))
        fence_west_pts.append((cx - 21.5 * nx, z - 21.5 * nz))
    add_fence_run('06_HighwayCorridor', 'Hwy_WestFence', fence_west_pts, lambda px, pz: corridor_ground_y(px, pz, -21.5), ROAD_ORIGIN)

    check([counts[k] for k in sorted(counts)] == [47, 34, 41, 30, 22, 269], 'Unexpected area totals')
    verify(art.current(eas))
    check(art.fingerprint(map_path) == before, 'Art seed changed')
    check(les.save_current_level(), 'Could not save new art')
    saved = art.fingerprint(map_path)
    check(les.load_level('/Engine/Maps/Entry') and les.load_level(MAP_PKG), 'Reload failed')
    reloaded = art.current(eas)
    total_actors = len(reloaded)
    verify(reloaded)
    check(art.fingerprint(map_path) == saved, 'Art file changed during reload')

    report = {
        'status': 'PASS',
        'map': MAP_PKG,
        'cpu_access_meshes': cpu_access_results,
        'missing_assets': missing_assets,
        'removed_previous_actors': 0,
        'spawned_by_folder': counts,
        'total_spawned': sum(counts.values()),
        'total_actors_in_level': total_actors,
    }
    with receipt.with_name('art_populated_' + saved + '.json').open('x') as f:
        json.dump(report, f, indent=2)
    print('CALICHE_WORLD_ART_POPULATED', json.dumps(report))


if __name__ == '__main__':
    main()
