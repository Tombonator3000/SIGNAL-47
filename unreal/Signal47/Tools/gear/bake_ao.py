"""GEAR-MODELS-20261115: the web's lit master has no AO input (read 22 Nov, as d177 found for the trailer park). Writes a staged
copy of each gear texture set's BaseColor with the ORM's AO (R) multiplied in, for import_gear.py to import instead of the
delivered BaseColor. System python with PIL (no numpy); import_gear.py runs it by itself when the master has no AOMap.

    /usr/bin/python3 -I bake_ao.py --src ~/Assets/gear-20261122 --out ~/Assets/gear-20261122-unreal/stage [--total 0.75]

The build already darkened each BaseColor with a share of its AO (build.json: ao_in_basecolor, 0.35 to 0.4: the cavity dirt).
This tops it up so that full occlusion ends at the trailer park's strength (bake_ao.py S = 0.75) and no further:
  base * (1 - S + S * ao),  S = 1 - (1 - total) / (1 - ao_in_basecolor)
Writes <out>/<Prop>/Textures/T_<Set>_BaseColor.png and <out>/stage.json (per set: S, the sources' and outputs' sha256).
Only <out> is written; the delivery in --src is read only.
"""
import argparse
import hashlib
import json
import os
import sys

from PIL import Image, ImageChops


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def sets_of(src, prop):
    """(set name, ao_in_basecolor) from the prop's build.json; the first rounds' build.json had one set named as the prop."""
    with open(os.path.join(src, prop, 'build.json')) as f:
        b = json.load(f)
    if b.get('sets'):
        return [(s['set'], float(s.get('bake', {}).get('ao_in_basecolor', 0.0))) for s in b['sets']]
    return [(prop, float(b.get('bake', {}).get('ao_in_basecolor', 0.0)))]


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--src', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--total', type=float, default=0.75)
    p.add_argument('--props', default='Lantern,Cup,Cigarette,Floodlight')
    a = p.parse_args()
    src, out = os.path.abspath(os.path.expanduser(a.src)), os.path.abspath(os.path.expanduser(a.out))
    if os.path.commonpath([src, out]) == src:
        sys.exit('bake_ao: --out must not be inside --src (the delivery is read only)')
    rows = []
    for prop in [x for x in a.props.split(',') if x]:
        for tset, ao_in in sets_of(src, prop):
            base = os.path.join(src, prop, 'Textures', 'T_%s_BaseColor.png' % tset)
            orm = os.path.join(src, prop, 'Textures', 'T_%s_ORM.png' % tset)
            if not (os.path.isfile(base) and os.path.isfile(orm)):
                sys.exit('bake_ao: missing %s or %s' % (base, orm))
            s = max(0.0, min(1.0, 1.0 - (1.0 - a.total) / max(1e-6, 1.0 - ao_in)))
            im = Image.open(base).convert('RGB')
            ao = Image.open(orm).convert('RGB').getchannel('R')
            if ao.size != im.size:
                ao = ao.resize(im.size, Image.BILINEAR)
            k = ao.point(lambda v: int(round(255 * (1 - s) + s * v)))
            baked = ImageChops.multiply(im, Image.merge('RGB', (k, k, k)))
            dst_dir = os.path.join(out, prop, 'Textures')
            os.makedirs(dst_dir, exist_ok=True)
            dst = os.path.join(dst_dir, 'T_%s_BaseColor.png' % tset)
            baked.save(dst)
            rows.append({'prop': prop, 'set': tset, 'ao_in_basecolor': ao_in, 'S': round(s, 4), 'total': a.total,
                         'source': base, 'source_sha256': sha(base), 'orm_sha256': sha(orm), 'out': dst, 'out_sha256': sha(dst)})
            print('bake_ao: %s/%s S=%.3f (ao_in %.2f) -> %s' % (prop, tset, s, ao_in, dst))
    with open(os.path.join(out, 'stage.json'), 'w') as f:
        json.dump({'total': a.total, 'sets': rows}, f, indent=1)
    print('bake_ao: %d BaseColor maps staged in %s' % (len(rows), out))


if __name__ == '__main__':
    main()
