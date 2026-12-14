"""Regresjonsprøver for visninger av den felles arbeidskøen."""
import contextlib
import io
import unittest

import runpy
from pathlib import Path

status = runpy.run_path(str(Path(__file__).with_name("status.py")))


def row(key, state, scope="READ", deps="-", priority="P0"):
    return f"| {key} | farm | {priority} | {state} | Flytt | {deps} | {scope} | Åpne | Utestående |"


class QueueTest(unittest.TestCase):
    def view(self, *rows, **options):
        text = "\n".join([status["TITLE"], status["HEADER"], "---|" * 9, *rows])
        with contextlib.redirect_stdout(io.StringIO()) as out:
            errors = status["check"](text, **options)
        return errors, out.getvalue()

    def test_ready(self):
        errors, output = self.view(
            row("old", "VERIFIED"), row("deferred", "READY", priority="P3"), row("busy", "REVIEW", "Maps/Town.umap"),
            row("blocked", "BLOCKED"), row("parent", "READY", "Maps"),
            row("wrong", "READY", deps="old, blocked"),
            row("later", "READY", priority="P2"), row("first", "READY", deps="old"),
            row("second", "READY", "Maps/Main.umap"), ready=True)
        self.assertFalse(errors)
        self.assertEqual([line.split()[1] for line in output.splitlines()], ["first", "second", "later"])

    def test_conflict_even_if_filtered(self):
        for path in ("Maps", "Maps/Town.umap", "`Maps/./Town.umap`"):
            errors, output = self.view(row("a", "TESTING", "Maps/Town.umap"),
                                       row("b", "IN_PROGRESS", path), order="a")
            self.assertIn("skrivekonflikt", str(errors))
            self.assertFalse(output)

    def test_bad_inputs(self):
        for bad in (row("b", "READY", deps="x"), row("a", "VERIFIED"),
                    row("b", "READY", "READ, Maps"), row("b", "READY", "../maps"), row("b", "READY", priority="P4"),
                    row("b", "IN_PROGRESS", deps="a")):
            self.assertTrue(self.view(row("a", "BLOCKED"), bad, active=True)[0])
        self.assertTrue(self.view(row("a", "READY"), order="missing")[0])

    def test_single_order_and_active(self):
        rows = [row("a", "READY"), row("b", "TESTING")]
        self.assertIn("Aksept og test: Åpne", self.view(*rows, order="a")[1])
        self.assertNotIn("READY", self.view(*rows, active=True)[1])
        self.assertEqual(len(self.view(*rows)[1].splitlines()), 2)


if __name__ == "__main__":
    unittest.main()
