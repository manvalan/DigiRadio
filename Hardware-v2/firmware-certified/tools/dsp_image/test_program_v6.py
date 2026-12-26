# uses-cert: stamp-file GOLD BE2F-D996-E43A-F780
"""Tests of the tools run for program v6 on the committed export."""

import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import cell_map_constants as cells  # noqa: E402
import export_reader  # noqa: E402
import make_cell_map  # noqa: E402
import make_dsp_image  # noqa: E402
import map_program_constants as maps  # noqa: E402
import program_constants as programs  # noqa: E402
import program_v6_samples as samples  # noqa: E402

V6 = programs.PROGRAMS["v6"]


# uses-cert: stamp GOLD 47F2-D383-9700-055E
class ProgramImageV6Test(unittest.TestCase):
    """The converter takes the program as a parameter."""

    # uses-cert: stamp GOLD ED24-F5BF-5916-3734
    def setUp(self):
        """Creates an empty output folder."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)

    # uses-cert: stamp GOLD 0FF2-8CA9-991E-4360
    def test_program_names_the_export_and_its_image(self):
        """The image of v6 comes from the export of v6."""
        output = self.folder / "image.bin"
        status = make_dsp_image.main(
            ["--program", "v6", "--output", str(output)])
        self.assertEqual(status, 0)
        steps = export_reader.read_export(HERE / V6.export, V6.stem)
        self.assertEqual(
            output.read_bytes(), make_dsp_image.build_image(steps))

    # uses-cert: stamp GOLD D15B-7BA3-01AB-FA6C
    def test_unknown_program_is_refused(self):
        """Only the programs of the table can be asked for."""
        with contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaises(SystemExit):
                make_dsp_image.main(["--program", "v7"])


# uses-cert: stamp GOLD 7F7F-9396-F4A6-3A70
class CellMapV6Test(unittest.TestCase):
    """The cell maps of v6, and what stops them."""

    # uses-cert: stamp GOLD D08F-D044-755D-9473
    def setUp(self):
        """Creates an empty folder for a copy of the export."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.output = self.folder / "cells.hpp"
        source = HERE / V6.export / (V6.stem + cells.PARAM_SUFFIX)
        self.text = source.read_text(encoding="utf-8")

    # uses-cert: stamp GOLD 7A26-C378-35F9-24F3
    def _run(self, text):
        """Generates every header from the text; returns status, errors."""
        source = self.folder / (V6.stem + cells.PARAM_SUFFIX)
        source.write_text(text, encoding="utf-8")
        arguments = [
            "--program", "v6", "--export", str(self.folder),
            "--output", str(self.output), "--groups", str(self.folder)]
        with contextlib.redirect_stderr(io.StringIO()) as errors:
            status = make_cell_map.main(arguments)
        return status, errors.getvalue()

    # uses-cert: stamp GOLD 84D4-E67A-0DD9-80C1
    def test_export_gives_headers_within_the_size_rules(self):
        """Every header has its namespace and stays short and narrow."""
        self.assertEqual(self._run(self.text)[0], 0)
        headers = list(self.folder.glob("*.hpp"))
        self.assertEqual(
            len(headers), 1 + len(maps.CELL_PROGRAMS["v6"].groups))
        for path in headers:
            lines = path.read_text(encoding="utf-8").splitlines()
            self.assertIn("namespace dsp::v6 {", lines, path.name)
            self.assertLessEqual(len(lines), samples.MAX_FILE_LINES)
            self.assertLessEqual(
                max(map(len, lines)), samples.MAX_LINE_WIDTH, path.name)

    # uses-cert: stamp GOLD B5AE-FEE2-5C1F-908A
    def test_missing_required_name_is_named(self):
        """A cell of the main map, a group or a bank cannot go missing."""
        for name in samples.REQUIRED_SAMPLES:
            with self.subTest(name=name):
                self.assertIn(name, self.text)
                status, message = self._run(
                    self.text.replace(name, name + "_GONE"))
                self.assertEqual(status, 1)
                self.assertIn(f"does not define {name}", message)


if __name__ == "__main__":
    unittest.main()
