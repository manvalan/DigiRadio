# uses-cert: stamp-file GOLD 41E3-A3EB-75A3-E23E
"""Tests of the DSP image converter on a tiny synthetic export."""

import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))

import export_samples as samples  # noqa: E402
import image_constants as const  # noqa: E402
import make_dsp_image  # noqa: E402

FILES = {
    "Header": (const.HEADER_SUFFIX, samples.HEADER),
    "TxBuffer": (const.TX_SUFFIX, samples.TX_BUFFER),
    "NumBytes": (const.NUM_BYTES_SUFFIX, samples.NUM_BYTES),
}


# uses-cert: stamp GOLD 5556-6605-5FDD-A79C
class ConverterTest(unittest.TestCase):
    """Good and damaged exports go through the command line."""

    # uses-cert: stamp GOLD F033-ABD1-5762-EB51
    def setUp(self):
        """Creates an empty export folder."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.output = self.folder / "image.bin"

    # uses-cert: stamp GOLD E291-AD14-A884-F560
    def _damaged(self, name, text, damage):
        """Returns text, with the damage applied when it targets name."""
        target, old, new = damage
        if name != target:
            return text
        self.assertIn(old, text)
        return text.replace(old, new)

    # uses-cert: stamp GOLD 0C68-0F89-A069-7170
    def _write_export(self, damage):
        """Writes the sample export, damaged as asked."""
        for name, (suffix, text) in FILES.items():
            path = self.folder / (const.EXPORT_STEM + suffix)
            path.write_text(
                self._damaged(name, text, damage), encoding="utf-8")

    # uses-cert: stamp GOLD 475F-F254-05ED-C43E
    def _convert(self, damage=("", "", "")):
        """Converts the sample export; returns exit status and errors."""
        self._write_export(damage)
        arguments = [
            "--export", str(self.folder), "--output", str(self.output)]
        with contextlib.redirect_stderr(io.StringIO()) as errors:
            status = make_dsp_image.main(arguments)
        return status, errors.getvalue()

    # uses-cert: stamp GOLD BC13-864D-F1A7-7C4F
    def test_good_export_gives_the_expected_bytes(self):
        """A write and a delay become two records."""
        status, _ = self._convert()
        self.assertEqual(status, 0)
        self.assertEqual(self.output.read_bytes(), samples.IMAGE)

    # uses-cert: stamp GOLD 2008-F690-C173-8CCD
    def test_damaged_export_is_refused_with_a_message(self):
        """No image is written and the reason is printed."""
        for damage in samples.DAMAGES:
            with self.subTest(damage=damage):
                status, message = self._convert(damage)
                self.assertEqual(status, 1)
                self.assertIn("make_dsp_image:", message)
                self.assertFalse(self.output.exists())

    # uses-cert: stamp GOLD A9D7-18E2-4AC1-5EDA
    def test_stem_names_the_export_of_another_project(self):
        """The files of a project with another name are read with --stem."""
        self._write_export(("", "", ""))
        for suffix, _ in FILES.values():
            path = self.folder / (const.EXPORT_STEM + suffix)
            path.rename(self.folder / ("Other" + suffix))
        status = make_dsp_image.main([
            "--export", str(self.folder), "--output", str(self.output),
            "--stem", "Other"])
        self.assertEqual(status, 0)
        self.assertEqual(self.output.read_bytes(), samples.IMAGE)


if __name__ == "__main__":
    unittest.main()
