#!/usr/bin/env python3
"""LAND-PLACES-MINE runde 4 (Tom 14 Nov: «Gruven må jo faktisk gå inn i et fjell»): the Cosmos meshes and textures the mountain and
the mine inside it are dressed with, out of Tom's zips into a git-ignored folder of the project (Content/Rocket/MineCave), as the
records room's two props lie (Tools/recordsroom/cosmos_props.py).

  python3 -I cosmos_cave.py [zip dir] [unpack dir] [content dir]
Defaults: ~/Desktop/SIGNAL 47/Content from Cosmos/Cosmos assets, ~/scratch-bm/cosmos/MerlinsCave, the main checkout's Content.

Each zip is unsafe data: only the named .uasset members are written (names checked, sizes capped), first into the unpack folder, then
copied (reflink where the disk can) to Content/Rocket/MineCave/<Pack>/<file>. Nothing in them is run and no picture is opened
(Cosmos licence: never in Git, never fed to an AI tool). Stops before writing when Git would see the folder, or when the copy
would leave under 100 GB free. The editor step (cave_import.py) gives every mesh a material of our own; the zips' material
instances are not copied (their masters and paths would not resolve under /Game/Rocket).
"""
import shutil, subprocess, sys, zipfile
from pathlib import Path

ZIPS = Path(sys.argv[1] if len(sys.argv) > 1 else '/home/tom/Desktop/SIGNAL 47/Content from Cosmos/Cosmos assets')
UNPACK = Path(sys.argv[2] if len(sys.argv) > 2 else '/home/tom/scratch-bm/cosmos/MerlinsCave')
CONTENT = Path(sys.argv[3] if len(sys.argv) > 3 else '/home/tom/SIGNAL-47/unreal/Signal47/Content')
DEST = CONTENT / 'Rocket' / 'MineCave'
RESERVE = 100 * 1024 ** 3

# pack -> (zip, member prefix, [members under it])
PACKS = {
 'MerlinsCave': ('MerlinsCave.zip', 'Merlins_Cave_5.0/Content/MerlinsCave/', [
  'Models/Rocks/Meshes/SM_BasaltCliff01', 'Models/Rocks/Meshes/SM_BasaltRock01', 'Models/Rocks/Meshes/SM_BasaltPebbles01',
  'Materials/Textures/Rocks/CliffLayered/CliffLayered_baseColor', 'Materials/Textures/Rocks/CliffLayered/CliffLayered_normal',
  'Materials/Textures/Rocks/CliffLayered/CliffLayered_ambientOcclusion', 'Materials/Textures/Rocks/CliffLayered/CliffLayered_roughness',
  'Materials/Textures/Rocks/LayeredRockWall01/T_LayeredRockWall_color', 'Materials/Textures/Rocks/LayeredRockWall01/T_LayeredRockWall_normal',
  'Materials/Textures/Rocks/LayeredRockWall01/T_LayeredRockWall_mrao',
  'Materials/Textures/Dirt/T_Dirt01_color', 'Materials/Textures/Dirt/T_Dirt01_normal', 'Materials/Textures/Dirt/T_Dirt01_mrao']),
 'AbandonedVillage': ('AbandonedVillage.zip', 'Abandoned_Village_5.0/Content/Abandoned_Village/', [
  'Meshes/Structure/SM_Cliff_01', 'Meshes/Structure/SM_Cliff_02', 'Meshes/Structure/SM_Cliff_03', 'Meshes/Structure/SM_Rock',
  'Meshes/Structure/SM_Wood_Planks_01_SetA', 'Meshes/Structure/SM_Wood_Planks_01_SetB', 'Meshes/Props/SM_Shovel', 'Meshes/Props/SM_Lantern',
  'Texture/T_Wood_Albedo', 'Texture/T_Wood_Normal', 'Texture/T_Wood_ORM', 'Texture/T_Shovel_01_BC', 'Texture/T_Shovel_01_N',
  'Texture/T_Shovel_01_ROHM', 'Texture/T_Lantern_BC', 'Texture/T_Lantern_N', 'Texture/T_Lantern_ROHM']),
 'SpanishCottage': ('SpanishCottage.zip', 'Spanish_Cottage/Spanish_Cottage/Spanish_Cottage/Content/Village_House/', [
  'Mesh/SM_Beam_A', 'Mesh/SM_Beam_B', 'Mesh/SM_Beam_C', 'Mesh/SM_Beam_D', 'Mesh/SM_Beam_E', 'Mesh/SM_Beam_F', 'Mesh/SM_Beam_G',
  'Mesh/SM_Beam_H', 'Mesh/SM_Beam_Round_A', 'Mesh/SM_Beam_Round_B',
  'Texture/T_WoodTrim_BC', 'Texture/T_WoodTrim_N', 'Texture/T_WoodTrim_ORM']),
}


def ignored(path):
    return subprocess.run(['git', '-C', str(CONTENT), 'check-ignore', '-q', str(path)]).returncode == 0


probe = DEST / 'MerlinsCave' / 'SM_BasaltCliff01.uasset'
if not ignored(probe):
    raise SystemExit('S47 MINE CAVE: %s is not ignored by Git; stop' % DEST)
need = 0
for pack, (zname, prefix, members) in PACKS.items():
    z = ZIPS / zname
    if not z.is_file():
        print('absent', z)
        continue
    with zipfile.ZipFile(z) as f:
        names = {i.filename: i for i in f.infolist()}
        out = UNPACK / pack
        out.mkdir(parents=True, exist_ok=True)
        for m in members:
            i = names.get(prefix + m + '.uasset')
            if i is None:
                raise SystemExit('missing in %s: %s' % (zname, m))
            if i.file_size > 128 * 1024 ** 2:
                raise SystemExit('too large: ' + i.filename)
            leaf = m.split('/')[-1] + '.uasset'
            if '..' in leaf or '/' in leaf or '\\' in leaf:
                raise SystemExit('bad name: ' + leaf)
            target = out / leaf
            if not target.is_file() or target.stat().st_size != i.file_size:
                target.write_bytes(f.read(i))
            need += i.file_size
print('unpacked', round(need / 1e6), 'MB to', UNPACK)
free = shutil.disk_usage(CONTENT).free
if free < need + RESERVE:
    raise SystemExit('S47 MINE CAVE: copying would leave under 100 GB free (%.1f GB free); stop' % (free / 1024 ** 3))
n = 0
for pack in PACKS:
    src = UNPACK / pack
    if not src.is_dir():
        continue
    dst = DEST / pack
    dst.mkdir(parents=True, exist_ok=True)
    for f in sorted(src.glob('*.uasset')):
        t = dst / f.name
        if t.is_file() and t.stat().st_size == f.stat().st_size:
            continue
        subprocess.run(['cp', '--reflink=auto', str(f), str(t)], check=True)
        n += 1
print('copied', n, 'files to', DEST, '; free', round(shutil.disk_usage(CONTENT).free / 1024 ** 3, 1), 'GB')
