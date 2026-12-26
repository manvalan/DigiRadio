# uses-cert: stamp-file GOLD FE70-0077-0BDC-C9C8
"""Tests of the cell map generator on a synthetic PARAM header."""

import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))

import cell_map_constants as cells  # noqa: E402
import cell_map_samples as samples  # noqa: E402
import image_constants as const  # noqa: E402
import make_cell_map  # noqa: E402


# uses-cert: stamp GOLD 636D-41A9-BE93-0E01
class CellMapTest(unittest.TestCase):
    """The generator goes through its command line."""

    # uses-cert: stamp GOLD 90F2-DF62-7700-137B
    def setUp(self):
        """Creates an empty export folder."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.output = self.folder / "cells.hpp"

    # uses-cert: stamp GOLD 8154-25CD-33E6-9426
    def _write_export(self, text):
        """Puts the text where the export keeps its PARAM header."""
        name = const.EXPORT_STEM + cells.PARAM_SUFFIX
        (self.folder / name).write_text(text, encoding="utf-8")

    # uses-cert: stamp GOLD 6039-EC42-A3A6-4B29
    def _run(self, text=samples.PARAM_HEADER, extra=()):
        """Generates from the header text; returns status and errors."""
        self._write_export(text)
        arguments = [
            "--export", str(self.folder), "--output", str(self.output)]
        with contextlib.redirect_stderr(io.StringIO()) as errors:
            status = make_cell_map.main(arguments + list(extra))
        return status, errors.getvalue()

    # uses-cert: stamp GOLD 8040-A3A3-A28F-E599
    def test_every_cell_becomes_a_constant(self):
        """The header holds a banner and one constant per cell."""
        status, _ = self._run()
        self.assertEqual(status, 0)
        text = self.output.read_text(encoding="utf-8")
        self.assertIn("GENERATED", text)
        for line in samples.EXPECTED_LINES:
            self.assertIn(line, text)

    # uses-cert: stamp GOLD 5E8B-5C10-F0A9-8733
    def test_a_program_without_a_committed_map_asks_for_the_output(self):
        """v5.1 has no header in the firmware: nothing is written."""
        self._write_export(samples.PARAM_HEADER)
        with contextlib.redirect_stderr(io.StringIO()) as errors:
            status = make_cell_map.main(["--export", str(self.folder)])
        self.assertEqual(status, 1)
        self.assertIn("--output", errors.getvalue())

    # uses-cert: stamp GOLD 1057-2D69-D769-F889
    def test_missing_or_oversized_cell_is_refused(self):
        """Nothing is written and the reason is printed."""
        damages = (
            (samples.MISSING_NAME, samples.RENAMED),
            (samples.IN_RANGE, samples.OUT_OF_RANGE),
        )
        for old, new in damages:
            with self.subTest(new=new):
                text = samples.PARAM_HEADER.replace(old, new)
                status, message = self._run(text)
                self.assertEqual(status, 1)
                self.assertIn("make_cell_map:", message)
                self.assertFalse(self.output.exists())

    # uses-cert: stamp GOLD FD37-CB8B-3FEF-F391
    def test_comparison_ignores_only_certification_stamps(self):
        """A stamped copy passes; a changed address does not."""
        self._run()
        text = self.output.read_text(encoding="utf-8")
        committed = self.folder / "committed.hpp"
        compare = ("--compare", str(committed))
        committed.write_text(samples.STAMP_LINE + text, encoding="utf-8")
        self.assertEqual(self._run(extra=compare)[0], 0)
        committed.write_text(text.replace("= 11;", "= 12;"), encoding="utf-8")
        status, message = self._run(extra=compare)
        self.assertEqual(status, 1)
        self.assertIn("differs", message)

    # uses-cert: stamp GOLD BAE6-C529-549F-459C
    def test_eq_stages_become_bases_order_and_defaults(self):
        """The header holds the order, the bases and the shipped words."""
        status, _ = self._run()
        self.assertEqual(status, 0)
        text = self.output.read_text(encoding="utf-8")
        for line in samples.EXPECTED_EQ_LINES:
            self.assertIn(line, text)

    # uses-cert: stamp GOLD B321-7503-5BBF-9BA4
    def test_bad_eq_stage_is_refused(self):
        """A stage that is not five consecutive 8.24 cells stops it all."""
        for old, new in samples.EQ_DAMAGES:
            with self.subTest(new=new):
                self.assertIn(old, samples.PARAM_HEADER)
                status, message = self._run(
                    samples.PARAM_HEADER.replace(old, new))
                self.assertEqual(status, 1)
                self.assertIn("make_cell_map:", message)
                self.assertFalse(self.output.exists())

    # uses-cert: stamp GOLD 76EC-D5AE-F569-54A1
    def test_stages_in_different_orders_are_refused(self):
        """One order serves every stage, so they must agree."""
        text = samples.PARAM_HEADER
        for old, new in samples.EQ_SWAP:
            text = text.replace(old, new)
        status, message = self._run(text)
        self.assertEqual(status, 1)
        self.assertIn("order", message)


if __name__ == "__main__":
    unittest.main()
