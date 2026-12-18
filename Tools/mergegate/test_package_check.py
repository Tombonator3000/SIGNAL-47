import tempfile, unittest
from pathlib import Path
import package_check as pc


class PackageCheck(unittest.TestCase):
    def run_log(self, lines, base):
        d = Path(tempfile.mkdtemp())
        (d / 'l.log').write_text('\n'.join('LogStreaming: Warning: LoadPackage: SkipPackage: %s (0x1) - gone' % n for n in lines))
        (d / 'b.txt').write_text('# c\n' + '\n'.join(base) + '\n')
        a = pc.argparse.Namespace(logs=[str(d / 'l.log')], baseline=str(d / 'b.txt'), content=None, write_baseline=False)
        return pc.cmd_log(a)

    def test_same_passes_and_duplicates_count_once(self):
        self.assertEqual(self.run_log(['/Game/A/x', '/Game/A/x'], ['/Game/A/x']), 0)

    def test_fewer_passes(self):
        self.assertEqual(self.run_log([], ['/Game/A/x']), 0)

    def test_new_fails(self):
        self.assertEqual(self.run_log(['/Game/A/x', '/Game/B/y'], ['/Game/A/x']), 1)

    def test_under(self):
        self.assertTrue(pc.under('/Game/Web/a', '/Game/Web'))
        self.assertFalse(pc.under('/Game/WebX/a', '/Game/Web'))


if __name__ == '__main__':
    unittest.main()
