"""d177: the web's lit master (M_Web_Lit_Opaque) has no AO input. Copy Codex's trailer park textures to <out> with each set's AO
multiplied into its BaseColor(s): base * (1 - S + S * ao), S = 0.75. Run with the system python (PIL), before import_textures.py.
Usage: python3 bake_ao.py <src TrailerPark dir> <out dir>"""
import os, shutil, sys
from PIL import Image, ImageChops
S = 0.75
src, out = sys.argv[1], sys.argv[2]
shutil.rmtree(out, ignore_errors=True)
shutil.copytree(src, out)
n = 0
tex = os.path.join(out, 'Textures')
for d in sorted(os.listdir(tex)):
    ao = os.path.join(tex, d, d + '_AO.png')
    if not os.path.exists(ao):
        continue
    a = Image.open(ao).convert('L').point(lambda v: int(255 * (1 - S) + S * v))
    for f in sorted(os.listdir(os.path.join(tex, d))):
        if '_BaseColor' in f and f.endswith('.png'):
            p = os.path.join(tex, d, f)
            im = Image.open(p)
            mode = im.mode
            rgb = im.convert('RGB')
            aa = a.resize(rgb.size) if a.size != rgb.size else a
            baked = ImageChops.multiply(rgb, Image.merge('RGB', (aa, aa, aa)))
            if mode == 'RGBA':
                baked.putalpha(im.getchannel('A'))
            baked.save(p)
            n += 1
import hashlib, json
mp = os.path.join(out, 'texture_manifest.json')
if os.path.exists(mp):
    man = json.load(open(mp))
    def walk(o):
        if isinstance(o, dict):
            f = o.get('file') or o.get('path')
            if isinstance(f, str) and '_BaseColor' in f and o.get('sha256') and os.path.exists(os.path.join(out, f)):
                o['sha256'] = hashlib.sha256(open(os.path.join(out, f), 'rb').read()).hexdigest(); o['ao_baked'] = S
            for v in o.values(): walk(v)
        elif isinstance(o, list):
            for v in o: walk(v)
    walk(man)
    json.dump(man, open(mp, 'w'), ensure_ascii=False, indent=2)
print('bake_ao: %d BaseColor maps baked with AO (S=%.2f) into %s' % (n, S, out))
