"""CPU-only tests. No Unreal process, imports or project assets."""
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


class TestSlopePlantGuard(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()

    def test_preflight(self):
        assets = set()
        content = self.root / 'Content'
        folder = content / 'FreeformTerrain/SlopePlants'
        folder.mkdir(parents=True)
        unreal = NS(Paths=NS(project_content_dir=lambda: str(content), convert_relative_path_to_full=str),
                    EditorAssetLibrary=NS(does_asset_exist=assets.__contains__), find_object=lambda *_: None,
                    AssetToolsHelpers=NS(get_asset_tools=lambda: None), MaterialEditingLibrary=None,
                    StaticMeshEditorSubsystem=object, get_editor_subsystem=lambda _: object(),
                    CustomMaterialOutputType=NS(CMOT_FLOAT1=1, CMOT_FLOAT3=3))
        with patch.dict(sys.modules, unreal=unreal), patch.dict(os.environ, S47_SP_APPLY='0'):
            api = runpy.run_path(str(HERE / 'import_slopeplants.py'))
        meshes = {}
        for stem in ('Juniper_A', 'Juniper_B', 'Creosote_A', 'Creosote_B', 'MormonTea_A', 'Yucca_A', 'Yucca_B', 'Grama_A'):
            name = 'SM_SP_' + stem
            levels = []
            for suffix in ('', '_LOD1', '_LOD2'):
                part = name + suffix
                (self.root / (part + '.fbx')).write_bytes(b'fixture')
                levels.append(dict(name=part, fbx=part + '.fbx', triangles=5))
            meshes[name] = dict(lods=levels, lod_m=[20, 80], material='M_S47_SlopePlant')
        check = lambda: api['preflight'](self.root, dict(meshes=meshes))
        check()
        for name in (*meshes, 'M_S47_SlopePlant', 'M_S47_SlopePlant2S'):
            assets.add(api['DEST'] + '/' + name)
            self.assertRaises(RuntimeError, check)
            assets.clear()
        for value in (None, False, 0, -1, 1.5, '5'):
            levels[-1]['triangles'] = value
            self.assertRaises(RuntimeError, check)
        del levels[-1]['triangles']
        self.assertRaises(RuntimeError, check)
        levels[-1]['triangles'] = 5
        (folder / 'sm_sp_yucca_b.uasset').touch()
        self.assertRaises(RuntimeError, check)

    def test_publication(self):
        api = runpy.run_path(str(HERE / 'run_import_slopeplants.py'))
        dest = self.root / 'Content/FreeformTerrain'
        dest.mkdir(parents=True)
        src = self.root / 'slope_plants.bin'
        metadata = self.root / 'slope_plants.json'
        src.write_bytes(b'123')
        plan = lambda: api['data_plan'](self.root, self.root)
        self.assertRaises(RuntimeError, plan)
        metadata.write_text(json.dumps({'version': 1}))
        initial = plan()
        publish = lambda: api['publish_data'](self.root, self.root, initial)
        src.write_bytes(b'456')
        self.assertRaises(RuntimeError, publish)
        src.write_bytes(b'123')
        link = os.link

        def interrupt(a, b):
            link(a, b)
            raise KeyboardInterrupt

        with patch.object(os, 'link', interrupt):
            self.assertRaises(KeyboardInterrupt, publish)
        self.assertFalse(list(dest.iterdir()))
        publish()
        self.assertEqual((dest / src.name).read_bytes(), src.read_bytes())
        self.assertEqual((dest / metadata.name).read_bytes(), metadata.read_bytes())
        src.write_bytes(b'456')
        self.assertRaises(RuntimeError, plan)


if __name__ == '__main__':
    unittest.main()
