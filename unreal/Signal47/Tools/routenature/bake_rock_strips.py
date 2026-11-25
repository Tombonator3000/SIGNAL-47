"""ROCK-STRIPS-BAKED-20261125 (Looks M6: SARO walks 468 boxes in the editor and 417 in the package): read-only in the project.

A cooked mesh without CPU access gives the game no vertices (S47SaroClip::Vertices), so in the package every rock of S47RouteNature
kept one coarse box, an invisible wall round it; only the editor cut a rock's foot into strips (BLOCKERS-20261109). This bakes, in
the editor, what the game needs for that cut: for each rock mesh, in its own centimetres, at heights over its lowest point in steps,
the outline (convex hull, at most HULL_MAX corners, cut inward) of every vertex of the drawn LOD0 at or under that height. The rocks
are turned only about the vertical and scaled evenly (S47RouteNature Place), so the game turns and scales the outline at the step
nearest under its walking height (1.5 m) and cuts it as it cuts the exact vertices (RockFoot, SliceFoot). Coarse outlines only,
16 heights of 16 corners at most: numbers derived from the meshes, no mesh data.

UnrealEditor-Cmd <project with the private kit>/Signal47.uproject -run=pythonscript -script=<this> -unattended -nullrhi -nosplash -NoSound
S47_ROCK_STRIPS_OUT: the JSON (default <this checkout>/Config/Walk/rock_strips.json, staged by Signal47.Build.cs).
S47_RN_WORK: folder for the exported OBJ (default ~/scratch-bm/Signal47-rockstrips-20261125), never in Git.
"""
import json
import math
import os
from pathlib import Path

import unreal

HERE = Path(__file__).resolve().parent
OUT = Path(os.environ.get('S47_ROCK_STRIPS_OUT', str(HERE.parents[1] / 'Config' / 'Walk' / 'rock_strips.json')))
WORK = Path(os.environ.get('S47_RN_WORK', str(Path.home() / 'scratch-bm' / 'Signal47-rockstrips-20261125')))
# (object path; the game finds the entry by the mesh's name)
MESHES = [
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Cliff_A',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Boulder_A',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Boulder_B',
    '/Game/Licensed/RouteNature/Meshes/SM_RN_Outcrop_A',
    '/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock',
]
BANDS = 16        # heights per mesh
STEP_MAX = 25.0   # cm between them at most (a cliff: 16 x 25 cm covers the 1.5 m walk at scales from 0.4)
HULL_MAX = 16     # corners per outline
E = unreal.EditorAssetLibrary


def export_obj(mesh, path):
    task = unreal.AssetExportTask()
    task.set_editor_property('object', mesh)
    task.set_editor_property('filename', str(path))
    task.set_editor_property('automated', True)
    task.set_editor_property('prompt', False)
    task.set_editor_property('replace_identical', True)
    task.set_editor_property('exporter', unreal.StaticMeshExporterOBJ())
    if not unreal.Exporter.run_asset_export_task(task) or not path.exists():
        raise RuntimeError('OBJ export failed: ' + str(path))


def read_obj(path):
    verts = []
    with open(path) as f:
        for line in f:
            if line.startswith('v '):
                # the exporter writes Unreal's X, Z, Y (as Tools/routenature/cut_faces.py reads it): back to Unreal's, Z up
                _, x, z, y = line.split()[:4]
                verts.append((float(x), float(y), float(z)))
    return verts


def hull(points):
    """Andrew's monotone chain, anticlockwise, as S47RouteNature's SliceFoot."""
    p = sorted(set(points))
    if len(p) < 3:
        return p
    def turn(o, a, b): return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for q in p:
        while len(lower) >= 2 and turn(lower[-2], lower[-1], q) <= 0:
            lower.pop()
        lower.append(q)
    for q in reversed(p):
        while len(upper) >= 2 and turn(upper[-2], upper[-1], q) <= 0:
            upper.pop()
        upper.append(q)
    return lower[:-1] + upper[:-1]


def simplify(h, most):
    """Drop the corner that cuts the least area until `most` are left: each cut goes inward, so the outline only shrinks."""
    h = list(h)
    def area(i):
        a, b, c = h[i - 1], h[i], h[(i + 1) % len(h)]
        return abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * .5
    while len(h) > most:
        del h[min(range(len(h)), key=area)]
    return h


def matches(verts, lo, hi):
    """The export in the mesh's own axes: its vertices' box within 5 cm (or 3 % of the size: a Nanite fallback is simplified)."""
    vx = [v[0] for v in verts]; vy = [v[1] for v in verts]; vz = [v[2] for v in verts]
    got = ((min(vx), min(vy), min(vz)), (max(vx), max(vy), max(vz)))
    tol = [max(5.0, .03 * (hi[k] - lo[k])) for k in range(3)]
    return all(abs(got[0][k] - lo[k]) <= tol[k] and abs(got[1][k] - hi[k]) <= tol[k] for k in range(3)), got


def bake(path):
    mesh = E.load_asset(path)
    if mesh is None:
        return None, 'missing'
    name = mesh.get_name()
    b = mesh.get_bounding_box()
    lo, hi = (b.min.x, b.min.y, b.min.z), (b.max.x, b.max.y, b.max.z)
    obj = WORK / (name + '.obj')
    export_obj(mesh, obj)
    verts = read_obj(obj)
    if len(verts) < 3:
        return None, 'no vertices in the export'
    ok, got = matches(verts, lo, hi)
    if not ok:
        # (an exporter that mirrors Y: the mesh's own bounds say which way round)
        flipped = [(x, -y, z) for x, y, z in verts]
        ok2, got2 = matches(flipped, lo, hi)
        if not ok2:
            return None, 'the export\'s bounds %s are not the mesh\'s %s' % (got, (lo, hi))
        verts = flipped
    height = hi[2] - lo[2]
    step = min(height / BANDS, STEP_MAX)
    order = sorted(verts, key=lambda v: v[2])
    bands, i, acc, last = [], 0, [], None
    for k in range(1, BANDS + 1):
        z = lo[2] + k * step
        while i < len(order) and order[i][2] <= z + 1e-6:
            acc.append((round(order[i][0], 1), round(order[i][1], 1)))
            i += 1
        if len(acc) < 3:
            continue
        acc = hull(acc)  # (only the outline so far matters for the next height)
        out = simplify(acc, HULL_MAX)
        if len(out) < 3 or out == last:
            continue
        last = out
        bands.append({'z': round(z, 1), 'hull': [c for p in out for c in (round(p[0], 1), round(p[1], 1))]})
    if not bands:
        return None, 'no outline'
    return name, {'asset': path, 'bounds_min': [round(v, 2) for v in lo], 'bounds_max': [round(v, 2) for v in hi],
                  'vertices': len(verts), 'step_cm': round(step, 2), 'bands': bands}


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    meshes, bad = {}, []
    for path in MESHES:
        name, r = bake(path)
        if name is None:
            bad.append('%s: %s' % (path, r))
            unreal.log_error('S47 ROCK STRIPS FAIL %s: %s' % (path, r))
            continue
        meshes[name] = r
        unreal.log_warning('S47 ROCK STRIPS %s: %d vertices, %d heights every %.1f cm, bounds %s..%s' % (
            name, r['vertices'], len(r['bands']), r['step_cm'], r['bounds_min'], r['bounds_max']))
    doc = {'what': 'ROCK-STRIPS-BAKED-20261125: rock feet outlines for S47RouteNature (Tools/routenature/bake_rock_strips.py); '
                   'mesh-local cm; per height z the convex outline [x0,y0,x1,y1,...] of every vertex at or under z',
           'version': 1, 'meshes': meshes}
    OUT.write_text(json.dumps(doc, indent=1, sort_keys=True) + '\n')
    if bad:
        unreal.log_error('S47 ROCK STRIPS INCOMPLETE (%d of %d) -> %s' % (len(meshes), len(MESHES), OUT))
    else:
        unreal.log_warning('S47 ROCK STRIPS -> %s (%d meshes)' % (OUT, len(meshes)))


main()
