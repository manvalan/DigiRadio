# uses-cert: stamp-file GOLD A179-0BCC-C9FF-0388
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

import export_reader  # noqa: E402
import make_dsp_image  # noqa: E402
import program_constants as programs  # noqa: E402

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


if __name__ == "__main__":
    unittest.main()
