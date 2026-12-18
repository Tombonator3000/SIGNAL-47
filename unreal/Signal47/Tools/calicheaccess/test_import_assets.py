"""Exercise the actual importer without starting the editor or touching project assets."""
import copy
import json
import os
from pathlib import Path
import runpy
import sys
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
NAME = 'SM_Access_H01_Interior'


class Guard(unittest.TestCase):
    def setUp(self):
        root = tempfile.TemporaryDirectory()
        self.addCleanup(root.cleanup)
        self.base = Path(root.name)
        self.content = self.base / 'Content'
        self.dest = self.content / 'CalicheAccess'
        self.dest.mkdir(parents=True)
        self.plan = self.dest / 'assembly.json'
        self.asset = self.dest / (NAME+'.uasset')
        self.report = self.base / 'report.json'
        self.source = {'parts': {NAME: {'name': NAME, 'lod_triangles': [680, 616, 540]}}, 'buildings': []}
        native = copy.deepcopy(self.source)
        native['status'] = 'NATIVE_READY'
        native['parts'][NAME]['asset'] = '/Game/CalicheAccess/'+NAME+'.'+NAME
        self.native = native

    def invoke(self, resume=True, bad=False, found=True):
        (self.base/'source.json').write_text(json.dumps(self.source))
        class Mesh:
            def get_num_triangles(self, lod):
                return [680, 616, 540][lod]
            def get_editor_property(self, name):
                return {'nanite_settings': NS(enabled=False), 'static_materials': [], 'body_setup': None}[name]
            def get_path_name(self):
                return '/Game/CalicheAccess/'+NAME+'.'+NAME
        lib = NS(does_asset_exist=lambda _: self.asset.exists(), load_asset=lambda _: Mesh() if found else None)
        system = NS(get_console_variable_int_value=lambda _: 0, execute_console_command=lambda *a: None)
        settings = NS(get_editor_property={'use_full_precision_u_vs': True, 'build_scale3d': NS(x=1., y=1., z=1.)}.__getitem__)
        subsystem = NS(get_lod_count=lambda _: 3, get_lod_build_settings=lambda *_: settings)
        u = NS(EditorAssetLibrary=lib, StaticMesh=Mesh, StaticMeshEditorSubsystem=object,
               get_editor_subsystem=lambda _: subsystem, Paths=NS(project_content_dir=lambda: "../../../Content", convert_relative_path_to_full=lambda _: str(self.content)),
               AssetToolsHelpers=NS(get_asset_tools=lambda: object()), SystemLibrary=system, log=lambda _: None)
        self.trace = []
        def schedule(tasks):
            task, = tasks
            self.assertFalse(task.replace_existing or task.replace_existing_settings or task.save)
            self.trace.append('create')
        def save(mesh):
            self.assertEqual(self.trace, ['create', 0, 1, 2])
            self.asset.write_bytes(b'new')
            return True
        lib.save_loaded_asset = save
        u.AssetToolsHelpers = NS(get_asset_tools=lambda: NS(import_asset_tasks=schedule))
        u.FbxImportUI = lambda: NS(static_mesh_import_data=NS(set_editor_property=lambda *_: None))
        u.FBXImportType = NS(FBXIT_STATIC_MESH=1)
        u.CoordinateSystemPolicy = NS(MATCH_UP_FORWARD_AXES=2)
        u.FBXNormalImportMethod = NS(FBXNIM_IMPORT_NORMALS_AND_TANGENTS=3)
        u.FbxFactory = u.AssetImportTask = NS
        u.Vector = u.Rotator = lambda *a, **kw: None
        Mesh.set_editor_property = lambda *_: None
        Mesh.get_num_sections = lambda *_: 1
        subsystem.import_lod = lambda m, n, _: n
        subsystem.set_lod_build_settings = subsystem.enable_section_collision = lambda *_: None
        settings.set_editor_property = lambda *_: None
        def verify(*args):
            self.trace.append(args[1])
            if bad:
                raise AssertionError('mismatched position')
            return True
        env = dict(S47_ACCESS_RESUME=str(int(resume)), S47_ACCESS_SOURCE=str(self.base),
                   S47_ACCESS_REPORT=str(self.report))
        old_path = list(sys.path)
        try:
            with patch.dict(os.environ, env), patch.dict(sys.modules, unreal=u, lod_geometry=NS(verify_lod=verify)):
                runpy.run_path(str(HERE/'import_assets.py'))
        finally:
            sys.path[:] = old_path

    def guard(self, **kwargs):
        def inventory():
            return {p.name: (p.stat().st_mtime_ns, p.read_bytes()) for p in self.dest.iterdir()}
        before = inventory()
        with self.assertRaises(RuntimeError):
            self.invoke(**kwargs)
        self.assertEqual(before, inventory())

    def test_fresh_import(self):
        self.invoke(resume=False)
        self.assertEqual(self.asset.read_bytes(), b'new')
        self.assertEqual(json.loads(self.plan.read_text()), self.native)

    def test_incomplete_lod_is_not_saved(self):
        with self.assertRaisesRegex(AssertionError, 'mismatched position'):
            self.invoke(resume=False, bad=True)
        self.assertFalse(self.asset.exists() or self.plan.exists())

    def test_alias_and_manual_overrides(self):
        self.native['buildings'].append({'id': 'H06', 'furniture': [[1., 2., 3., 4.]]})
        self.plan.write_text(json.dumps(self.native))
        self.asset.write_bytes(b'owned')
        self.guard()

    def test_exact_resume_read_only(self):
        self.plan.write_text(json.dumps(self.native))
        prior = self.plan.stat().st_mtime_ns
        self.asset.write_bytes(b'owned')
        self.invoke()
        self.assertEqual(prior, self.plan.stat().st_mtime_ns)
        self.assertEqual(json.loads(self.report.read_text())['status'], 'PASS')

    def test_finish_partial_without_reimport(self):
        self.asset.write_bytes(b'verified')
        self.invoke()
        self.assertEqual(json.loads(self.plan.read_text()), self.native)

    def test_unknown_file(self):
        (self.dest/'unrecognized.txt').write_bytes(b'existing')
        self.guard(resume=False)

    def test_unknown_asset_on_resume(self):
        (self.dest/'unknown.uasset').write_bytes(b'existing')
        self.guard()

    def test_preexisting(self):
        self.asset.write_bytes(b'manual')
        self.guard(resume=False)

    def test_missing_mesh(self):
        self.plan.write_text(json.dumps(self.native))
        self.guard()

    def test_unloadable(self):
        self.asset.write_bytes(b'broken')
        self.guard(found=False)

    def test_changed_lod(self):
        self.asset.write_bytes(b'edited')
        self.guard(bad=True)

    def test_bad_name(self):
        self.source['parts']['../invalid'] = {'name': '../invalid'}
        self.guard()

    def test_stale_report(self):
        self.report.write_bytes(b'prior')
        self.guard()
        self.assertEqual(self.report.read_bytes(), b'prior')

    def test_inside_report(self):
        self.report = self.dest / 'ineligible.json'
        self.guard()


if __name__ == '__main__':
    unittest.main()
