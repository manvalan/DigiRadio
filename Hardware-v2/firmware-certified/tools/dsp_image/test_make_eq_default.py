# uses-cert: stamp-file GOLD 3A03-B3EB-6F10-1728
"""Tests of the equalizer default generator, on a synthetic export and on
the export of program v5."""

import contextlib
import io
import re
import sys
import tempfile
import unittest
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import eq_biquad  # noqa: E402
import eq_default_constants as eq  # noqa: E402
import eq_default_samples as samples  # noqa: E402
import image_constants as const  # noqa: E402
import make_eq_default  # noqa: E402


# uses-cert: stamp GOLD B2EE-CEB6-FD03-E312
def _define(name, word):
    """One FIXPT line of a PARAM header."""
    return f"#define MOD_{name}_FIXPT          0x{word}\n"


# uses-cert: stamp GOLD BFEA-2EF8-268B-1CA0
def sample_header(spread=samples.SPREAD_WORD, table=samples.BOOST_WORD):
    """The synthetic PARAM header with these enhancement words."""
    lines = [
        _define(f"EQ_STAGE{stage}_{cell}", word)
        for stage, words in enumerate(samples.STAGES)
        for cell, word in zip(eq.STAGE_CELLS, words)]
    lines += [_define(name, spread) for name in samples.SPREAD_CELLS]
    lines += [
        _define(name, table * samples.TABLE_WORDS)
        for name in samples.TABLE_CELLS]
    return "".join(lines)


# uses-cert: stamp GOLD AB91-51D9-4D07-76C7
def numbers(text, cpp_type):
    """The values the generated header gives to this type, in order."""
    return [float(v) for v in re.findall(cpp_type + r"\{([-0-9.]+)\}", text)]


# uses-cert: stamp GOLD D057-A26B-D90D-F10E
class EqDefaultTest(unittest.TestCase):
    """The generator goes through its command line."""

    # uses-cert: stamp GOLD 22D6-BFE2-A8B7-3C36
    def setUp(self):
        """Creates an empty export folder."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.output = self.folder / "eq.hpp"

    # uses-cert: stamp GOLD E08F-8C0D-8216-A1A0
    def _run(self, text=None, extra=()):
        """Generates from the header text; returns status and errors."""
        name = const.EXPORT_STEM + eq.PARAM_SUFFIX
        (self.folder / name).write_text(
            text or sample_header(), encoding="utf-8")
        return self._main(["--export", str(self.folder), *extra])

    # uses-cert: stamp GOLD 3FEE-ED34-98FD-2C31
    def _main(self, arguments):
        """Runs the generator into the output of the test."""
        with contextlib.redirect_stderr(io.StringIO()) as errors:
            status = make_eq_default.main(
                arguments + ["--output", str(self.output)])
        return status, errors.getvalue()

    # uses-cert: stamp GOLD 273C-C908-A633-29E1
    def _text(self):
        """The generated header."""
        return self.output.read_text(encoding="utf-8")

    # uses-cert: stamp GOLD A7B5-9325-01D7-A0B2
    def _assert_close(self, found, wanted):
        """Compares lists within the tolerance of the synthetic words."""
        self.assertEqual(len(found), len(wanted))
        for value, target in zip(found, wanted):
            self.assertAlmostEqual(
                value, target, delta=eq.SAMPLE_TOLERANCE)

    # uses-cert: stamp GOLD FE56-CA30-28BD-8DA5
    def test_sample_export_gives_the_designed_filters(self):
        """Centres, Q and gains come back from the words."""
        self.assertEqual(self._run()[0], 0)
        text = self._text()
        peaks = list(zip(*samples.PEAKS))
        high_hz, high_q = samples.HIGH_PASS
        self._assert_close(
            numbers(text, "EqCentre"), [high_hz, *peaks[0]])
        self._assert_close(numbers(text, "EqQuality"), [high_q, *peaks[1]])
        self._assert_close(numbers(text, "EqBoost"), list(peaks[2]))

    # uses-cert: stamp GOLD E884-DF5D-C8CC-8817
    def test_levels_follow_the_enhancement_cells(self):
        """Compiled words are level 100, neutral words are level 0."""
        cases = (
            (sample_header(), ["100", "100"]),
            (sample_header(samples.ZERO_WORD, samples.UNITY_WORD),
             ["0", "0"]),
        )
        for text, levels in cases:
            with self.subTest(levels=levels):
                self.assertEqual(self._run(text)[0], 0)
                self.assertEqual(
                    re.findall(r"Level\{(\d+)\}", self._text()),
                    levels)

    # uses-cert: stamp GOLD F64A-1D4B-33E7-AD19
    def test_missing_or_foreign_stage_is_refused(self):
        """Nothing is written and the reason is printed."""
        damages = (samples.MISSING_STAGE, samples.FLAT_PEAK,
                   samples.NOT_A_HIGH_PASS)
        for old, new in damages:
            with self.subTest(new=new):
                status, message = self._run(sample_header().replace(old, new))
                self.assertEqual(status, 1)
                self.assertIn("make_eq_default:", message)
                self.assertFalse(self.output.exists())

    # uses-cert: stamp GOLD C6CE-D609-19C6-BF25
    def test_comparison_ignores_only_certification_stamps(self):
        """A stamped copy passes; a changed value does not."""
        self._run()
        committed = self.folder / "committed.hpp"
        compare = ("--compare", str(committed))
        text = self._text()
        committed.write_text(samples.STAMP_LINE + text, encoding="utf-8")
        self.assertEqual(self._run(extra=compare)[0], 0)
        committed.write_text(
            text.replace("Level{100}", "Level{0}"),
            encoding="utf-8")
        status, message = self._run(extra=compare)
        self.assertEqual(status, 1)
        self.assertIn("differs", message)


# uses-cert: stamp GOLD 88D2-37F3-DEAB-7E0C
class V5ExportTest(unittest.TestCase):
    """The header made from the export of program v5."""

    # uses-cert: stamp GOLD AE93-6B03-C7D9-2322
    def setUp(self):
        """Generates from the real export."""
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        output = Path(folder.name) / "eq.hpp"
        self.assertEqual(make_eq_default.main(["--output", str(output)]), 0)
        self.text = output.read_text(encoding="utf-8")
        source = HERE / const.DEFAULT_EXPORT
        source = source / (const.EXPORT_STEM + eq.PARAM_SUFFIX)
        self.words = dict(re.findall(
            eq.FIXPT_PATTERN, source.read_text(encoding="utf-8"), re.M))

    # uses-cert: stamp GOLD 8F5C-B96F-6540-C935
    def _rebuilt(self):
        """Biquads designed from the printed values, stage by stage."""
        centres = numbers(self.text, "EqCentre")
        qualities = numbers(self.text, "EqQuality")
        first = eq_biquad.high_pass(centres[0], qualities[0])
        gains = numbers(self.text, "EqBoost")
        return [first] + [
            eq_biquad.peaking(*band)
            for band in zip(centres[1:], qualities[1:], gains)]

    # uses-cert: stamp GOLD CCEC-DCC7-28CF-B847
    def _exported(self, stage, cell):
        """One signed coefficient word of the export."""
        word = self.words[f"MOD_EQ_STAGE{stage}_{cell}_FIXPT"]
        return eq_biquad.signed(int(word, eq.HEX_BASE))

    # uses-cert: stamp GOLD EE32-476E-74D6-75C2
    def test_printed_values_give_the_thirty_coefficients(self):
        """Every coefficient is within two steps of the export."""
        stages = self._rebuilt()
        self.assertEqual(len(stages), eq.STAGES)
        for stage, biquad in enumerate(stages):
            for cell, value in zip(eq.STAGE_CELLS, biquad):
                steps = eq_biquad.word_of(value) - self._exported(stage, cell)
                self.assertLessEqual(
                    abs(steps), eq.MAX_STEPS, f"stage {stage} {cell}")


if __name__ == "__main__":
    unittest.main()
