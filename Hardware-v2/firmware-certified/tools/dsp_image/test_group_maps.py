# uses-cert: stamp-file GOLD 0A55-521E-C2F1-83F6
"""Tests of the group cell maps on a synthetic export."""

import re
import sys
import unittest
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))

import cell_map_constants as cells  # noqa: E402
import export_reader  # noqa: E402
import group_map_constants as groups  # noqa: E402
import group_map_samples as samples  # noqa: E402
import group_maps  # noqa: E402


# uses-cert: stamp GOLD 66A4-3278-F349-86D3
def _cells():
    """Returns (name, type, words) of every cell of every group."""
    return [
        (name,
         groups.INTEGER_TYPE if kind == groups.WHOLE else cells.FIXPT_TYPE,
         count)
        for _, entries in groups.GROUPS
        for kind, _, _, names, count in entries
        for name in names]


# uses-cert: stamp GOLD 0A03-26D9-B9B9-D8AA
def _export():
    """Returns a PARAM header with every cell of every group."""
    return "".join(
        samples.CELL_LINES.format(
            name=name, address=samples.FIRST_ADDRESS + at, type=wanted,
            digits=samples.WORD_DIGITS * count)
        for at, (name, wanted, count) in enumerate(_cells()))


# uses-cert: stamp GOLD A57C-58FF-46CE-2F0D
class GroupMapTest(unittest.TestCase):
    """The group headers come from the export and the builder."""

    # uses-cert: stamp GOLD D94D-FAA5-261B-2CDD
    def _refused(self, text, script=samples.SCRIPT):
        """Returns the message the generator refuses with."""
        with self.assertRaises(export_reader.ExportError) as caught:
            group_maps.build_groups(text, script)
        return str(caught.exception)

    # uses-cert: stamp GOLD 6DED-DCD7-1061-7EE0
    def test_one_header_per_group(self):
        """Every group becomes a header of at most 300 lines."""
        built = group_maps.build_groups(_export(), samples.SCRIPT)
        self.assertEqual(len(built), len(groups.GROUPS))
        for name, header in built:
            self.assertLessEqual(
                header.count("\n"), samples.MAX_HEADER_LINES, name)
            self.assertIn("GENERATED", header)
        self.assertTrue(any(samples.CURVE_HEAD in h for _, h in built))

    # uses-cert: stamp GOLD 39DE-16E5-587C-6988
    def test_damaged_export_is_refused(self):
        """A cell missing, mistyped, short or out of range stops it."""
        for what, old, new, message in samples.DAMAGES:
            with self.subTest(what=what):
                text = _export()
                self.assertIn(old, text)
                self.assertIn(message, self._refused(
                    text.replace(old, new, 1)))

    # uses-cert: stamp GOLD B190-07AA-6F8E-6522
    def test_block_that_is_not_consecutive_is_refused(self):
        """The cells of one safeload must follow one another."""
        pattern = f"(MOD_{samples.BLOCK_CELL}_ADDR) \\d+"
        text = re.sub(pattern, f"\\1 {samples.FAR_ADDRESS}", _export())
        self.assertIn("consecutive", self._refused(text))

    # uses-cert: stamp GOLD 5EC7-42EE-3056-8AA8
    def test_builder_without_the_curve_is_refused(self):
        """The v1 table must hold its 32 points."""
        self.assertIn("32", self._refused(_export(), samples.SHORT_SCRIPT))


if __name__ == "__main__":
    unittest.main()
