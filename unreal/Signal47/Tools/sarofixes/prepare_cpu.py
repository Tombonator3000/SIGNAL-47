"""Editor-only preparation for S47SaroFixes (Tom's test of d36, PT-STOP), run in a reserved editor slot like Tools/streetlamps/prepare_cpu.py.
Keeps the CPU copy of the generated web batch that holds the stop sign's pole by SARO (g436, the pole material's batch of the grounds'
signs: the stop sign, the radio quiet zone's two posts and the rest), so the runtime can clone it without the stop sign's pole; and
of the control room's desk-top and cabinet batches (g55, g60) for the field camera's old shelf by the yard door (Tom's test of d37).
Changes nothing else: no reimport, no geometry, no material. /Game/Web is generated and not in Git; run this again after a new web import
(Tools/webexport/import.sh does). Without it the stop sign and the shelf stay and LogS47SaroFixes says why.
"""
import json
from pathlib import Path
import unreal

# SARO-GEN-RAMP-20261109: g55 (the control room's desk tops) and g60 (its cabinets) for the field camera's old shelf by the yard door.
# SARO-TOILET-20261116: g455 (the site's wear) has grime on the annex's east face across the restroom's new doorway (S47SaroToilet cuts it).
# SARO-V2-E3-20261209: g376 (corridor crooked ceiling tile), g435/g448 (legacy propane tank/piers), g446/g450 (legacy dumpster).
BATCHES = (
    (436, 288, 'geo_003'), (55, 72, 'geo_000'), (60, 36, 'geo_000'), (455, 1712, 'geo_003'),
    (376, 2634, 'geo_003'), (435, 240, 'geo_003'), (446, 236, 'geo_003'), (448, 448, 'geo_003'), (450, 12, 'geo_003'),
)


def prepare(shelf_only=False, verify_only=False):
    """Preflight the entire selection before saving. A verification run never sets flags."""
    pending = []
    for geo, tris, folder in BATCHES:
        if shelf_only and geo not in (55, 60):
            continue
        path = f'/Game/Web/Geo/{folder}/StaticMeshes/g{geo}.g{geo}'
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.StaticMesh) or mesh.get_path_name() != path:
            raise RuntimeError('Missing or redirected web batch ' + path)
        if mesh.get_num_triangles(0) != tris:
            raise RuntimeError('Unexpected triangle count ' + path)
        pending.append((mesh, path, tris, bool(mesh.get_editor_property('allow_cpu_access'))))
    if len(pending) != (2 if shelf_only else len(BATCHES)):
        raise RuntimeError('Incomplete batch selection')
    rows = []
    for mesh, path, tris, before in pending:
        if not before and not verify_only:
            mesh.set_editor_property('allow_cpu_access', True)
            if not unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
                raise RuntimeError('Failed to retain CPU buffer ' + path)
        if not mesh.get_editor_property('allow_cpu_access'):
            raise RuntimeError('No retained CPU data ' + path)
        rows.append({'asset': path, 'triangles': tris, 'before': before, 'allow_cpu_access': True})
    report = {'status': 'PASS', 'scope': 'CPU data preservation only; no geometry or material modification',
              'assets': rows, 'shelf_only': shelf_only, 'verify_only': verify_only}
    out = Path(unreal.Paths.project_saved_dir()) / ('sarofixes-shelf.json' if shelf_only else 'sarofixes-cpu.json')
    out.write_text(json.dumps(report, indent=2) + '\n')
    marker = 'S47_SAROFIXES_SHELF_PARTIAL_PASS ' if shelf_only else 'S47_SAROFIXES_CPU_PASS '
    unreal.log(marker + json.dumps(report))


if __name__ == '__main__':
    prepare()
