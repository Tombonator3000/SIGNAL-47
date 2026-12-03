"""SHADE-NEW-20261203: grey Workbench previews of the prepared low mesh (no textures, flat studio light), to judge the silhouette, the
hands and fingers, the eye sockets and the smile line by eye.

    blender -b --python-exit-code 1 --python preview.py -- [--dir ~/scratch-bm/shade-new-20261203] [--size 1024]

Writes previews/front.png, three_quarter.png, head.png, hand.png and a contact sheet previews/sheet.png. He faces -Y in the .blend.
"""
from pathlib import Path
import argparse
import math
import sys

import bpy
from mathutils import Vector

NAME = 'SM_Tripo_shadow_man_v2'


def args():
    p = argparse.ArgumentParser()
    p.add_argument('--dir', default=str(Path.home() / 'scratch-bm/shade-new-20261203'))
    p.add_argument('--size', type=int, default=1024)
    return p.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])


def shot(scene, cam, name, centre, direction, ortho, out, size):
    direction = Vector(direction).normalized()
    cam.location = Vector(centre) - direction * 10
    cam.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()
    cam.data.ortho_scale = ortho
    scene.render.filepath = str(out / (name + '.png'))
    scene.render.resolution_x = scene.render.resolution_y = size
    bpy.ops.render.render(write_still=True)
    return scene.render.filepath


def main():
    a = args()
    root = Path(a.dir)
    out = root / 'previews'
    out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.open_mainfile(filepath=str(root / (NAME + '.blend')))
    scene = bpy.context.scene
    body = bpy.data.objects[NAME]
    for obj in list(scene.objects):
        if obj is not body:
            bpy.data.objects.remove(obj, do_unlink=True)
    scene.render.engine = 'BLENDER_WORKBENCH'
    shading = scene.display.shading
    shading.light = 'STUDIO'
    shading.color_type = 'SINGLE'
    shading.single_color = (.55, .55, .55)
    shading.show_cavity = True
    shading.cavity_type = 'BOTH'
    shading.background_type = 'VIEWPORT'
    shading.background_color = (.18, .18, .2)
    scene.display.render_aa = '8'
    scene.render.film_transparent = False
    scene.view_settings.view_transform = 'Standard'
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam'))
    cam.data.type = 'ORTHO'
    scene.collection.objects.link(cam)
    scene.camera = cam
    pts = [body.matrix_world @ v.co for v in body.data.vertices]
    top = max(p.z for p in pts)
    # the left hand (his right: +X... either; the lowest point out at the side), for the close-up of the fingers
    side = [p for p in pts if abs(p.x) > .25 and .3 * top < p.z < .65 * top]
    tip = min(side, key=lambda p: p.z) if side else Vector((.4, 0, .8))
    files = [
        shot(scene, cam, 'front', (0, 0, top / 2), (0, 1, 0), top * 1.08, out, a.size),
        shot(scene, cam, 'three_quarter', (0, 0, top / 2), (-math.sin(math.radians(35)), math.cos(math.radians(35)), 0), top * 1.08, out, a.size),
        shot(scene, cam, 'head', (0, 0, top - .14), (0, 1, -.08), .42, out, a.size),
        shot(scene, cam, 'hand', (tip.x, tip.y, tip.z + .11), (0, 1, 0), .34, out, a.size),
    ]
    # one sheet of the four, side by side, for a single look
    images = [bpy.data.images.load(f) for f in files]
    w = a.size
    sheet = bpy.data.images.new('sheet', w * len(images), w)
    pixels = [0.] * (w * len(images) * w * 4)
    for i, im in enumerate(images):
        src = list(im.pixels)
        for row in range(w):
            start = (row * w * len(images) + i * w) * 4
            pixels[start:start + w * 4] = src[row * w * 4:(row + 1) * w * 4]
    sheet.pixels = pixels
    sheet.filepath_raw = str(out / 'sheet.png')
    sheet.file_format = 'PNG'
    sheet.save()
    print('SHADE NEW PREVIEW', out, flush=True)


if __name__ == '__main__':
    main()
