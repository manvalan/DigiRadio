# uses-cert: stamp-file GOLD F2F4-801E-CC45-F895
"""Writes the C++ header of the sound of the DSP program, as downloaded,
from the PARAM header of the SigmaStudio+ export.

Stage 0 of the equalizer is read as a high pass, stages 1 to 5 as peaking
filters. A stage is accepted only when the filter built from the values
found gives its five coefficients back.

Usage: make_eq_default.py [--export FOLDER] [--output FILE]
                          [--compare FILE]
With --compare the generated header must equal that file, apart from
certification stamps. Exit status is non-zero, with a message, when the
export does not hold that sound or the files differ.
"""

import argparse
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
# Isolated mode (python3 -I) does not put the script's folder on the path.
sys.path.insert(0, str(HERE))

import eq_biquad  # noqa: E402
import eq_default_constants as eq  # noqa: E402
import export_reader  # noqa: E402
import generated_file  # noqa: E402
import image_constants as const  # noqa: E402


# uses-cert: stamp GOLD 1A09-F239-BDC2-3616
def _words(defines, name):
    """Returns the 8.24 words of one cell or table of the export."""
    if name not in defines:
        raise export_reader.ExportError(f"the export does not define {name}")
    text = defines[name]
    if len(text) % eq.WORD_HEX_DIGITS:
        raise export_reader.ExportError(f"{name} is not made of words")
    return [
        int(text[start:start + eq.WORD_HEX_DIGITS], eq.HEX_BASE)
        for start in range(0, len(text), eq.WORD_HEX_DIGITS)]


# uses-cert: stamp GOLD C605-37FE-69AB-501A
def _stage(defines, stage):
    """Returns the five coefficient words of one stage, signed."""
    names = [f"MOD_EQ_STAGE{stage}_{cell}_FIXPT" for cell in eq.STAGE_CELLS]
    return [eq_biquad.signed(_words(defines, name)[0]) for name in names]


# uses-cert: stamp GOLD 3FB6-73F1-E96C-FE6D
def _fit(words, read, build):
    """Returns the values read from a stage, if they give it back."""
    coefficients = [word / (1 << eq.FRACTION_BITS) for word in words]
    values = read(coefficients)
    rebuilt = [eq_biquad.word_of(value) for value in build(*values)]
    worst = max(abs(new - old) for new, old in zip(rebuilt, words))
    if worst > eq.MAX_STEPS:
        raise ValueError(f"coefficients are {worst} steps away")
    return values


# uses-cert: stamp GOLD 53D9-4DDE-03C4-4B07
def _filter(defines, stage, design):
    """Reads one stage as the designed filter, (read, build)."""
    words = _stage(defines, stage)
    try:
        return _fit(words, *design)
    except (ArithmeticError, ValueError) as error:
        raise export_reader.ExportError(
            f"EQ stage {stage} is not the expected filter: {error}"
        ) from error


# uses-cert: stamp GOLD 8331-89C9-FFAE-B1A0
def _print(value):
    """Formats one value of the header."""
    return eq.VALUE_FORMAT.format(value)


# uses-cert: stamp GOLD 72EB-DD8E-8235-72E6
def _high_pass_text(defines):
    """Returns the lines of stage 0."""
    centre, quality = _filter(
        defines, 0, (eq_biquad.high_pass_of, eq_biquad.high_pass))
    return eq.HIGH_PASS_TEMPLATE.format(
        centre=_print(centre), quality=_print(quality))


# uses-cert: stamp GOLD 403B-5C5C-1836-B310
def _peak_text(defines, stage):
    """Returns the lines of one peaking stage."""
    centre, quality, gain = _filter(
        defines, stage, (eq_biquad.peaking_of, eq_biquad.peaking))
    return eq.PEAK_TEMPLATE.format(
        centre=_print(centre), quality=_print(quality), gain=_print(gain))


# uses-cert: stamp GOLD 3A6E-6EEB-13BD-3ACE
def _peaks_text(defines):
    """Returns the array of the peaking stages."""
    body = "".join(
        _peak_text(defines, stage) for stage in range(1, eq.STAGES))
    head = eq.PEAKS_HEAD.format(count=eq.STAGES - 1)
    return head + body + eq.PEAKS_TAIL


# uses-cert: stamp GOLD 91AB-C57C-8259-067F
def _level(defines, names, neutral):
    """Level of an enhancement: neutral cells are 0, compiled ones 100."""
    found = [_words(defines, name) for name in names]
    idle = [all(word == neutral for word in words) for words in found]
    if all(idle):
        return eq.NEUTRAL_LEVEL
    if any(idle):
        raise export_reader.ExportError(f"{names} are only half neutral")
    return eq.COMPILED_LEVEL


# uses-cert: stamp GOLD F1D1-3F57-1CF5-1BC0
def build_header(text):
    """Returns the C++ header made from the text of the PARAM header."""
    defines = dict(re.findall(eq.FIXPT_PATTERN, text, flags=re.M))
    levels = eq.LEVELS_TEMPLATE.format(
        stereo=_level(defines, eq.SPREAD_CELLS, 0),
        bass=_level(defines, eq.BOOST_CELLS, eq.UNITY_WORD))
    return (eq.HEADER_HEAD + _high_pass_text(defines)
            + _peaks_text(defines) + levels + eq.HEADER_TAIL)


# uses-cert: stamp GOLD 56AE-63CC-9494-CA58
def _options(argv):
    """Reads the command line."""
    parser = argparse.ArgumentParser(description="Build the EQ defaults.")
    parser.add_argument(
        "--export", type=Path, default=HERE / const.DEFAULT_EXPORT)
    parser.add_argument(
        "--output", type=Path, default=HERE / eq.DEFAULT_OUTPUT)
    parser.add_argument("--compare", type=Path)
    return parser.parse_args(argv)


# uses-cert: stamp GOLD 26D9-7974-FF46-66F5
def main(argv=None):
    """Writes the header; returns 1 on a bad export or a difference."""
    options = _options(argv)
    source = options.export / (const.EXPORT_STEM + eq.PARAM_SUFFIX)
    try:
        header = build_header(source.read_text(encoding="utf-8"))
        options.output.write_text(header, encoding="utf-8", newline="\n")
        if options.compare:
            generated_file.require_equal(header, options.compare)
    except (export_reader.ExportError, OSError, UnicodeError) as error:
        print(f"make_eq_default: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
