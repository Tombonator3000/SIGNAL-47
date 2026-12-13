"""Only generated fixtures. No game or supplier recordings are processed."""
from pathlib import Path
import json
import math
import os
import struct
import sys
import tempfile
import unittest
from unittest import mock
import wave

sys.path.insert(0, str(Path(__file__).resolve().parent))
import preflight
import register


class Checks(unittest.TestCase):
    def test_take_pool_gaps(self):
        keys = {f'lic:{name}_dirt_{i}' for name in ['step', 'stepc', 'land'] for i in [0, 2, 8]}
        keys.update(f'stepGravel{i}' for i in range(4))
        self.assertEqual(set(register.take_groups(keys)), {'lic:step_dirt_0', 'lic:step_dirt_2'})
        keys.update(['lic:stepc_dirt_1', 'stepGravel4'])
        groups = register.take_groups(keys)
        self.assertEqual(len(groups), 10)
        self.assertIn('3 indeksvalg', groups['lic:stepc_dirt_2'])
        self.assertNotIn('lic:stepc_dirt_8', groups)

    def test_declared_loops_are_contextual(self):
        rows = [dict(file='unreal/Signal47/Content/Audio/Raw/sound_design/a.wav', keys=[]),
                dict(file='Audio/Sfx/a.uasset', object='/Game/Audio/Sfx/a.a', keys=[]),
                dict(file='a.wav', keys=['tone']), dict(file='b.wav', keys=['noise'])]
        bank = dict(sources={'x': dict(file='a.wav')},
                    recipes=[dict(name='test', layers=[dict(source='x', loop=True)])])
        calls = {'sample.cpp': '// A->LoopSfx(Key, TEXT("noise"), O);\nA->LoopSfx(Key, TEXT("tone"), O);'}
        register.annotate(rows, bank, calls, {'a'})
        self.assertEqual([r['loop'] for r in rows], [['Oppskrift · test'],
                         ['Importregel · import-audio.py'], ['LoopSfx · sample.cpp:2'], None])
        self.assertTrue(all(r['variations'] is None for r in rows))
        bank['recipes'][0]['layers'][0]['loop'] = False
        register.annotate(rows, bank, {}, set())
        self.assertTrue(all(r['loop'] is None for r in rows))

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.source = self.root/'Sfx/crickets.wav'
        self.source.parent.mkdir()
        self.content = self.root/'Content'
        self.content.mkdir()
        with wave.open(str(self.source), 'wb') as w:
            w.setparams((1, 2, 48000, 0, 'NONE', ''))
            w.writeframes(struct.pack('<48000h', *(round(8192*math.sin(i*math.tau/200)) for i in range(48000))))
        self.entry = dict(file='Sfx/crickets.wav', rights='SYNTHETIC_TEST', sha256=register.digest(self.source),
                          event='fixture.loop', spatial=True, loop=True)

    def plan(self, **changes):
        return preflight.plan([{**self.entry, **changes}], self.root, self.content)

    def test_repeat(self):
        a = self.plan()
        self.assertEqual(a, self.plan())
        self.assertEqual(register.digest(self.source), self.entry['sha256'])
        self.assertEqual(a[0]['target'], '/Game/Audio/Sfx/crickets.crickets')
        self.assertLess(a[0]['seam_jump'], .01)
        self.assertAlmostEqual(a[0]['true_peak_dbtp'], -12., delta=.2)
        self.assertLess(a[0]['integrated_lufs'], -12.)
        self.assertEqual(a[0]['frames'], 48000)
        self.assertEqual(a[0]['listening'], 'UNVERIFIED')

    def test_refuse(self):
        for bad in (dict(file='../Sfx/crickets.wav'), dict(rights='UNKNOWN'), dict(loop=False),
                    dict(file='Sfx/AudioHero.wav'), dict(event=''), dict(sha256='0'*64)):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                self.plan(**bad)
        with self.assertRaises(ValueError):
            preflight.plan([self.entry, self.entry], self.root, self.content)
        with self.assertRaises(ValueError):
            preflight.loop_jump(self.source, 1, 48001)
        asset = self.content/'Licensed/Sfx/Crickets.uasset'
        asset.parent.mkdir(parents=True)
        asset.touch()
        with self.assertRaises(ValueError):
            self.plan()

    def test_resolve(self):
        rel = Path('Sfx/crickets.wav')
        self.assertEqual(register.select_media(self.root, rel), rel)
        ogg = self.source.with_suffix('.ogg')
        ogg.touch()
        for newer, answer in [(1, rel), (0, rel.with_suffix('.ogg')), (-1, rel.with_suffix('.ogg'))]:
            os.utime(self.source, (20+newer, 20+newer))
            os.utime(ogg, (20, 20))
            self.assertEqual(register.select_media(self.root, rel), answer)
        os.utime(self.source, ns=(20999999999, 20999999999))
        self.assertEqual(register.select_media(self.root, rel), rel.with_suffix('.ogg'))
        link = self.root/'Sfx/linked.ogg'
        link.symlink_to(ogg)
        with self.assertRaises(ValueError):
            register.select_media(self.root, Path('Sfx/linked.wav'))

    def test_private(self):
        with self.assertRaises(ValueError):
            json.loads('{"a": 1, "a": 2}', object_pairs_hook=register.unique)
        with mock.patch.object(register, 'PRIVATE', self.root):
            with mock.patch.object(register, 'PRIVATE', self.content):
                self.content.chmod(0o755)
                with self.assertRaises(ValueError):
                    register.private_root()
            out = self.root/'report.json'
            register.write_private(out, {})
            self.assertEqual(out.stat().st_mode & 0o777, 0o600)
            with self.assertRaises(FileExistsError):
                register.write_private(out, {})
            with self.assertRaises(ValueError):
                register.write_private(self.root.parent/'neighbor.json', {})
            link = self.root/'other.json'
            link.symlink_to(out)
            with self.assertRaises(ValueError):
                register.write_private(link, {})

    def test_meter_boundaries(self):
        def impulse(n, at, value):
            samples = [0] * n
            samples[at] = value
            with wave.open(str(self.source), 'wb') as w:
                w.setparams((1, 2, 48000, 0, 'NONE', ''))
                w.writeframes(struct.pack('<%dh' % n, *samples))
        for n in (1, 16, 64, 4800, 48000):
            for at in (0, n//2, n-1):
                impulse(n, at, -32768)
                with self.assertRaisesRegex(ValueError, 'full-scale'):
                    preflight.level(self.source, loop=True)
            impulse(n, n-1, 15000)
            lufs, peak = preflight.level(self.source, loop=True)
            self.assertGreaterEqual(peak, 20 * math.log10(15000/32768))
            if n < 19200:
                self.assertIsNone(lufs)
            if n > 1:
                self.assertAlmostEqual(preflight.loop_jump(self.source, 0, n), 15000/32768)
        impulse(48000, 0, 0)
        with self.assertRaisesRegex(ValueError, 'digital silence'):
            preflight.level(self.source)

    def test_join_overshoot(self):
        for rate in (22050, 24000, 44100, 48000):
            edge = struct.pack('<h', 30000)
            clip = edge + bytes(2 * (rate-2)) + edge
            def put(samples):
                with wave.open(str(self.source), 'wb') as w:
                    w.setparams((1, 2, rate, 0, 'NONE', ''))
                    w.writeframes(samples)
            put(clip)
            self.assertLess(preflight.level(self.source)[1], 0)
            peak = preflight.level(self.source, loop=True)[1]
            self.assertGreater(peak, 0)
            with self.assertRaisesRegex(ValueError, 'nonnegative'):
                self.plan(sha256=register.digest(self.source))
            put(clip * 2)
            self.assertEqual(preflight.level(self.source)[1], peak)

    def test_incomplete(self):
        with self.source.open('r+b') as f:
            f.truncate(500)
        with self.assertRaises(ValueError):
            register.shape(self.source)


if __name__ == '__main__':
    unittest.main()
