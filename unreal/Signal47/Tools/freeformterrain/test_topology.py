"""Small generated test fixtures. No production meshes, engine or baking."""
import json
import runpy
import struct
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
topology = runpy.run_path(str(here/'terrain_topology.py'))['topology']
sites = {'square': {'pads': [dict(x=0, z=0, hx=1, hz=1, bank=.5)], 'cuts': []}}


def tiny(path, height=0., reverse=False, index=5, accessor=0, count=6, view=1):
    # Two independent triangles meet at a diagonal. Exact XYZ welding must
    # distinguish duplicate vertices from a real discontinuity.
    points = [-4,0,-4, 4,0,-4, 4,0,4, -4,height,-4, 4,height,4, -4,0,4]
    order = (0,1,2,3,4,index) if reverse else (0,2,1,3,index,4)
    payload = struct.pack('<18f6H', *points, *order)
    doc = dict(asset={'version':'2.0'}, buffers=[dict(byteLength=len(payload))],
               meshes=[dict(primitives=[dict(attributes=dict(POSITION=accessor), indices=1)])],
               bufferViews=[dict(buffer=0, byteLength=72),
                            dict(buffer=0, byteOffset=72, byteLength=12)],
               accessors=[dict(bufferView=0, type='VEC3', componentType=5126, count=6),
                          dict(bufferView=view, type='SCALAR', componentType=5123, count=count)])
    meta = json.dumps(doc).encode()
    meta += b' ' * (-len(meta) % 4)
    path.write_bytes(struct.pack('<4sIII4s', b'glTF', 2, 28+len(meta)+len(payload), len(meta), b'JSON')
                     + meta + struct.pack('<I4s', len(payload), b'BIN\0') + payload)


def test_pair():
    with tempfile.TemporaryDirectory() as root:
        path = Path(root)/'tiny.glb'
        tiny(path)
        assert topology(path, sites, False)['square']['ok']
        tiny(path, reverse=True)
        row = topology(path, sites, False)['square']
        assert not row['ok'] and row['flipped'] == 2
        tiny(path, height=.5)
        row = topology(path, sites, False)['square']
        assert not row['ok'] and row['vertical_m'] == .5
        for changes in [dict(index=6), dict(accessor=-1), dict(view=-1), dict(count=7),
                        dict(count=9), dict(height=float('inf')), dict(height=float('nan'))]:
            tiny(path, **changes)
            try:
                topology(path, sites, False)
            except ValueError:
                continue
            raise AssertionError(changes)


if __name__ == '__main__':
    test_pair()
    print('OK: welded, inverted, gap, seven malformed inputs')
