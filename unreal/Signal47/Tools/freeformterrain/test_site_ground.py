"""CPU regression for the split between a building pad and its untouched neighbour."""
import sys
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import site_ground as ground


class BankTest(unittest.TestCase):
    def setUp(self):
        # The first triangle alone asks to split the common diagonal.
        self.v = dict(x=np.array([0., 2., 2., 0.]), z=np.array([0., 0., 2., 2.]),
                      y=np.array([1., 2., 3., 4.]))
        self.t = np.array([[0, 1, 2], [0, 2, 3]], dtype=np.int64)

    @staticmethod
    def mark(x, z, a, b, c, longest):
        return (longest > 2.1) & (x[a] + x[b] + x[c] > z[a] + z[b] + z[c])

    def test_frontier(self):
        for mask in ([True, False], [True, True]):
            with self.subTest(mask=mask):
                v, t = ground.refine_banks(self.v, self.t, np.array(mask), self.mark)
                self.assertEqual(len(self.v['x']), 4)
                self.assertEqual(len(t), 4)
                np.testing.assert_equal(v['y'], [1., 2., 3., 4., 2.])
                # Both halves must have two faces before the midpoint is raised.
                edges, inv = ground.BM.edge_table(t, 5)
                counts = dict(zip(edges, np.bincount(inv.ravel())))
                self.assertNotIn(2, counts)  # 0 -> 2
                self.assertEqual(counts[4], 2)  # 0 -> 4
                self.assertEqual(counts[2 * 5 + 4], 2)  # 2 -> 4

    def test_no_bank(self):
        v, t = ground.refine_banks(self.v, self.t, np.zeros(2, bool), self.mark)
        np.testing.assert_equal(t, self.t)
        np.testing.assert_equal(v['y'], self.v['y'])


class SavedGrangeTest(unittest.TestCase):
    def test_preview_or_missing_receipt_cannot_stage(self):
        import tempfile
        from unittest.mock import patch

        with tempfile.TemporaryDirectory(prefix='GrangeDraft-') as tmp:
            root = Path(tmp).resolve()
            (root/'mesh').mkdir()
            for name in ('Road','Road_Col'):
                (root/'mesh'/('SM_FF_Ground_'+name+'.base.glb')).touch()
            edits = root/'site_ground.json'
            edits.write_text('{"sites":{"grange":{}}}')
            args = ['site_ground.py','--edits',str(edits),'--root',str(root),'--stage',str(root/'new')]
            for extra, why in [([], 'Save and reopen'), (['--placement-sha','a'*64], 'regular file')]:
                with self.subTest(extra=extra), patch.object(sys,'argv',args+extra), \
                        patch.object(ground,'private_path',side_effect=AssertionError('premature staging')):
                    with self.assertRaisesRegex(ValueError,why):
                        ground.main()
                    self.assertFalse((root/'new').exists())


if __name__ == '__main__':
    unittest.main()
