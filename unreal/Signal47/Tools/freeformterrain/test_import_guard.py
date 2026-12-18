"""Linux, synthetic files only, no Unreal. python3 -IB test_import_guard.py <private scratch outside /tmp>"""
from pathlib import Path
import ast
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import run_import as guard


def inside(project, output, only):
    content = project / 'Content'
    terrain = content / 'FreeformTerrain'
    guard.check_mounts(content, output, only)
    for name in guard.candidates(only):
        if name not in guard.TABLE:
            with (terrain / name).open('xb') as f:
                f.write(b'private')
    guard.export_candidate(output.parent.parent, output, terrain, only)


SCRATCH = None


class TerrainPair(unittest.TestCase):
    def test_either_surface_can_invalidate_the_pair(self):
        for kind in ('Road', 'Saro'):
            visual = 'SM_FF_Ground_' + kind
            col = visual + '_Col'
            prefix = '/Game/FreeformTerrain/'
            material = 'M_S47_FreeformGround'
            pair = {name: dict(path=prefix + name + '.' + name, complex=True, nanite=name == visual,
                               collision_mesh=prefix + col + '.' + col if name == visual else None,
                               slots=[prefix + material + '.' + material], uv_channels=2, lod_count=1,
                               generate_lightmap_uvs=False, source_vertices=3, source_triangles=1,
                               has_vertex_colors=True, vertex_color_stats={'n': 3},
                               vertex_samples=[[0, 0, 0, [0, 0], [0, 0]]])
                    for name in (visual, col)}
            guard.validate_pair(visual, pair)
            for name in pair:
                for key, value in [('slots', []), ('collision_mesh', pair[name]['path']), ('complex', False),
                                   ('nanite', name == col), ('uv_channels', 1), ('generate_lightmap_uvs', True),
                                   ('source_triangles', 0), ('vertex_samples', [[0, 0, 0]]), ('uv_read_error', 'bad'),
                                   ('vertex_color_read_error', 'bad'), ('vertex_color_stats', {'n': 2})]:
                    bad = {**pair, name: {**pair[name], key: value}}
                    with self.subTest(name=name, key=key), self.assertRaises(ValueError):
                        guard.validate_pair(visual, bad)


class Staging(unittest.TestCase):
    def setUp(self):
        if SCRATCH is None:
            self.skipTest('Pass a private scratch directory outside /tmp')
        folder = tempfile.TemporaryDirectory(dir=SCRATCH)
        self.addCleanup(folder.cleanup)
        self.project = Path(folder.name) / 'Project'
        self.root = Path(folder.name) / 'Input'
        self.out = self.root / 'report/ue-test'
        self.content = self.project / 'Content'
        self.terrain = self.content / 'FreeformTerrain'
        for d in ('Saved', 'Intermediate', 'DerivedDataCache', 'Content/Existing'):
            (self.project / d).mkdir(parents=True)
        for n in guard.candidates(''):
            if n.startswith('SM_'):
                source = self.root / 'mesh' / Path(n).with_suffix('.glb')
            elif n.startswith('T_'):
                source = self.root / 'textures/out' / Path(n).with_suffix('.png')
            elif n in guard.TABLE:
                source = self.root / n
            else:
                continue
            source.parent.mkdir(exist_ok=True, parents=True)
            source.write_bytes(b'source')

    def fake_live(self):
        self.terrain.mkdir()
        for n in guard.candidates(''):
            (self.terrain / n).write_bytes(b'original')
        (self.terrain / 'Plants').mkdir()

    def plan(self, only):
        cmd = [sys.executable, '-IB', __file__, 'inside', self.project, self.out, only]
        return guard.stage(cmd, self.project, self.out, only)

    def exercise(self, only):
        guard.inputs(self.root, only)
        cmd, before = self.plan(only)
        (self.out / 'OriginalContent').mkdir(parents=True)
        subprocess.run(cmd, check=True)
        self.assertEqual(guard.live(self.terrain, only), before)
        result = guard.hashes(self.out, only)
        self.assertEqual(len(result), 2 if only else 17)
        for n in result:
            self.assertEqual((self.out / 'Candidate' / n).read_bytes(), b'source' if n in guard.TABLE else b'private')
        with self.assertRaises(FileExistsError):
            guard.export_candidate(self.root, self.out, self.terrain, only)
        (self.out / 'Candidate/extra').touch()
        with self.assertRaises(RuntimeError):
            guard.hashes(self.out, only)

    def test_full_without_directory(self):
        self.exercise('')
        self.assertFalse(self.terrain.exists())

    def test_full_empty(self):
        self.terrain.mkdir()
        self.exercise('')
        self.assertFalse(list(self.terrain.iterdir()))

    def test_road(self):
        self.fake_live()
        site = self.terrain / 'site_ground.json'
        self.assertEqual(guard.live(self.terrain, 'Road')[str(site)], 'absent')
        self.exercise('Road')
        self.assertFalse(site.exists())

    def test_draft_is_distinct(self):
        self.fake_live()
        draft = self.root / 'site_ground.json'
        installed = self.terrain / draft.name
        installed.write_bytes(b'installed')
        before = guard.live(self.terrain, 'Road')
        missing = guard.inputs(self.root, 'Road')
        self.assertEqual(missing[str(draft)], 'absent')
        draft.write_bytes(b'draft')
        recorded = guard.inputs(self.root, 'Road')
        self.assertNotEqual(recorded[str(draft)], before[str(installed)])
        self.assertNotEqual(missing, recorded)
        self.assertNotIn(str(draft), guard.inputs(self.root, 'Saro'))
        draft.write_bytes(b'changed')
        self.assertNotEqual(recorded, guard.inputs(self.root, 'Road'))
        draft.unlink()
        draft.symlink_to(installed)
        with self.assertRaises(ValueError):
            guard.inputs(self.root, 'Road')

    def test_saro(self):
        self.fake_live()
        site = self.terrain / 'site_ground.json'
        site.write_bytes(b'actual')
        self.assertEqual(guard.live(self.terrain, 'Saro')[str(site)], guard.digest(site))
        self.exercise('Saro')

    def test_modified_mounts(self):
        self.fake_live()
        cmd, _ = self.plan('Road')
        (self.out / 'OriginalContent').mkdir(parents=True)
        for target in (self.content / 'Existing', self.terrain / guard.MATERIAL):
            bad = cmd.copy()
            index = bad.index(str(target))
            self.assertEqual(bad[index-1], '--ro-bind')
            writable = bad.copy()
            writable[index-1] = '--bind'
            del bad[index-1:index+2]
            for argv, message in [(bad, 'Unexpected staging contents'), (writable, 'Unprotected mount')]:
                run = subprocess.run(argv, capture_output=True, text=True)
                self.assertNotEqual(run.returncode, 0)
                self.assertIn(message, run.stderr)
                self.assertFalse((self.out / 'Candidate').exists())

    def test_refuse(self):
        self.fake_live()
        with self.assertRaises(RuntimeError):
            self.plan('')
        with self.assertRaises(ValueError):
            self.plan('road')
        with self.assertRaises(RuntimeError):
            guard.check_mounts(self.content, self.out, 'Saro')
        with self.assertRaises(ValueError):
            guard.stage([], self.project, self.project / 'report', 'Road')
        with self.assertRaises(ValueError):
            guard.stage([], self.project, Path('/tmp/ue-test'), 'Road')
        (self.root / 'report').symlink_to(self.content)
        with self.assertRaises(ValueError):
            self.plan('Road')
        (self.root / 'report').unlink()
        (self.terrain / 'site_ground.json').symlink_to(self.root / 'relief.bin')
        with self.assertRaises(ValueError):
            self.plan('Saro')
        (self.terrain / 'site_ground.json').unlink()
        (self.content / 'unsafe').symlink_to(self.root)
        with self.assertRaises(ValueError):
            self.plan('Saro')
        (self.root / 'relief.bin').unlink()
        with self.assertRaises(FileNotFoundError):
            guard.inputs(self.root, '')

    def test_output_and_sources(self):
        self.fake_live()
        self.out.mkdir(parents=True)
        with self.assertRaises(ValueError):
            self.plan('Road')
        source = self.root / 'mesh/SM_FF_Ground_Road.glb'
        source.unlink()
        source.symlink_to(self.root / 'relief.bin')
        with self.assertRaises(ValueError):
            guard.inputs(self.root, 'Road')
        (self.out / 'Candidate').symlink_to(self.terrain)
        with self.assertRaises(RuntimeError):
            guard.hashes(self.out, '')

    def test_texture_list(self):
        tree = ast.parse((HERE / 'import_ground_relief.py').read_text())
        textures, = [ast.literal_eval(n.value) for n in tree.body if isinstance(n, ast.Assign)
                     and getattr(n.targets[0], 'id', '') == 'GROUND_TEXTURES']
        self.assertEqual(guard.TEXTURES, tuple(name for name, _ in textures))


if __name__ == '__main__':
    if sys.argv[1:2] == ['inside']:
        inside(Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4])
    else:
        SCRATCH = Path(sys.argv[1]).resolve(strict=True)
        unittest.main(argv=[sys.argv[0]], verbosity=2)
