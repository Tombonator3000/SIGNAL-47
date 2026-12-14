"""Offline regression tests for re-running the two art bootstrap commands."""
import importlib
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch


class Anchor:
    def __init__(self, name):
        self.name = name

    def get_editor_property(self, name):
        return SimpleNamespace(to_string=lambda: f'{id(self):032X}')

    def get_actor_label(self):
        return self.name


class ProtectedArt(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        content = Path(temp.name)
        self.path = content / 'Signal47/Maps/CalicheWorld_Art.umap'
        self.path.parent.mkdir(parents=True)
        self.path.write_bytes(b'manual edit')
        self.ue = Mock(TargetPoint=Anchor)
        with patch.dict(sys.modules, unreal=self.ue), patch.object(sys, 'path', [str(Path(__file__).parent), *sys.path]):
            for name in ('build_art_sublevel', 'populate_art_sublevel'):
                sys.modules.pop(name, None)
            self.build = importlib.import_module('build_art_sublevel')
            self.populate = importlib.import_module('populate_art_sublevel')
        self.build.OUT_REPORT = str(content / 'test.json')
        self.ue.Paths.convert_relative_path_to_full.return_value = str(content)
        self.ue.SystemLibrary.get_command_line.return_value = '-run=PythonScript'
        self.ue.EditorAssetLibrary.does_asset_exist.return_value = True
        self.files = self.ue.EditorLoadingAndSavingUtils
        self.files.get_dirty_map_packages.return_value = []
        self.files.get_dirty_content_packages.return_value = []
        self.editor = self.ue.get_editor_subsystem.return_value
        self.actors = [Anchor(k) for k, _ in self.build.ANCHORS]
        self.build.current = lambda _: self.actors

    def tearDown(self):
        for call in (self.editor.new_level, self.editor.save_current_level, self.editor.destroy_actor,
                     self.editor.spawn_actor_from_class, self.ue.EditorAssetLibrary.save_loaded_asset):
            call.assert_not_called()
        self.assertEqual(self.path.read_bytes(), b'manual edit')

    def test_existing_map_is_read_only(self):
        self.actors.append(Anchor('Hand-placed prop'))
        self.build.main()
        self.assertFalse(list(self.path.parents[2].glob('art_seed*')))
        with patch.dict(sys.modules, build_art_sublevel=self.build):
            with self.assertRaisesRegex(RuntimeError, 'Protected art level'):
                self.populate.main()
        self.ue.load_asset.assert_not_called()

    def test_no_anchor_recreation(self):
        self.actors.pop()
        with self.assertRaisesRegex(RuntimeError, 'anchors'):
            self.build.main()
        self.actors.append(self.actors[0])
        with self.assertRaisesRegex(RuntimeError, 'anchors'):
            self.build.main()

    def test_unsaved_dirty_level_and_force(self):
        self.files.get_dirty_map_packages.return_value = ['Other']
        with self.assertRaisesRegex(RuntimeError, 'Unsaved'):
            self.build.main()
        self.files.get_dirty_map_packages.return_value = []
        with patch.object(sys, 'argv', ['tool', '--force']):
            with self.assertRaisesRegex(RuntimeError, 'without --force'):
                self.build.main()
        self.editor.load_level.assert_not_called()

    def test_registry_disagreement_does_not_create(self):
        self.ue.EditorAssetLibrary.does_asset_exist.return_value = False
        with self.assertRaisesRegex(RuntimeError, 'registry'):
            self.build.main()

    def test_edited_seed_or_forged_digest(self):
        digest = self.build.fingerprint(self.path)
        self.assertNotEqual(self.build.seed_report(digest), self.build.seed_report('0' * 64))
        self.build.seed_report(digest).write_text('{"sha256":"stale"}')
        with patch.dict(sys.modules, build_art_sublevel=self.build):
            with self.assertRaisesRegex(RuntimeError, 'seed mismatch'):
                self.populate.main()
        self.editor.load_level.assert_not_called()


if __name__ == '__main__':
    unittest.main()
