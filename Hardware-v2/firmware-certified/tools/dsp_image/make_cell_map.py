# uses-cert: stamp-file GOLD D030-EC78-6282-C14C
"""Writes the C++ header of the DSP parameter cells from the PARAM header of
the SigmaStudio+ export.

Usage: make_cell_map.py [--export FOLDER] [--output FILE] [--compare FILE]
    [--groups FOLDER] [--compare-groups FOLDER]
--groups also writes one header per group of the other cells; with
--compare-groups each must equal the file of that name. With --compare the
generated header must equal that file, apart from
certification stamps. Exit status is non-zero, with a message, when a cell
is missing or the files differ.
"""

import argparse
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
# Isolated mode (python3 -I) does not put the script's folder on the path.
sys.path.insert(0, str(HERE))

import cell_map_constants as cells  # noqa: E402
import eq_stage_map  # noqa: E402
import export_reader  # noqa: E402
import generated_file  # noqa: E402
import group_maps  # noqa: E402
import image_constants as const  # noqa: E402


# uses-cert: stamp GOLD 111D-04AA-3237-B2C1
def _eq_section(defines, tokens):
    """Returns the C++ constants of the parametric EQ."""
    bases, order = eq_stage_map.block_layout(
        defines, cells.EQ_BLOCK, cells.EQ_STAGE_COUNT)
    head = cells.EQ_COUNTS_TEMPLATE.format(
        stages=len(bases), coefficients=len(order))
    head += eq_stage_map.slot_lines(order)
    tables = cells.EQ_TABLES_TEMPLATE.format(
        bases=", ".join(str(base) for base in bases),
        rows=eq_stage_map.shipped_rows(
            tokens, cells.EQ_BLOCK, order, len(bases)))
    return head + tables


# uses-cert: stamp GOLD 01E0-E63C-2940-EED2
def build_header(text):
    """Returns the C++ header made from the text of the PARAM header."""
    defines = dict(re.findall(const.DEFINE_PATTERN, text, flags=re.M))
    body = "".join(
        cells.CELL_TEMPLATE.format(
            doc=doc, cpp_name=cpp_name,
            address=eq_stage_map.address(defines, name))
        for name, cpp_name, doc in cells.CELLS)
    tokens = dict(re.findall(cells.TOKEN_PATTERN, text, flags=re.M))
    body += _eq_section(defines, tokens)
    return cells.HEADER_HEAD + body + cells.HEADER_TAIL


# uses-cert: stamp GOLD D176-8CC9-71EE-07DF
def _options(argv):
    """Reads the command line."""
    parser = argparse.ArgumentParser(description="Build the DSP cell map.")
    parser.add_argument(
        "--export", type=Path, default=HERE / const.DEFAULT_EXPORT)
    parser.add_argument(
        "--output", type=Path, default=HERE / cells.DEFAULT_OUTPUT)
    parser.add_argument("--compare", type=Path)
    parser.add_argument("--groups", type=Path)
    parser.add_argument("--compare-groups", type=Path)
    parser.add_argument(
        "--curve", type=Path, default=HERE / cells.DEFAULT_CURVE)
    return parser.parse_args(argv)


# uses-cert: stamp GOLD 3B42-CF12-30AA-FC49
def _write_groups(options, text):
    """Writes the headers of the groups and compares them if asked."""
    script = options.curve.read_text(encoding="utf-8")
    for name, header in group_maps.build_groups(text, script):
        (options.groups / name).write_text(
            header, encoding="utf-8", newline="\n")
        if options.compare_groups:
            generated_file.require_equal(
                header, options.compare_groups / name)


# uses-cert: stamp GOLD 9F2A-FD7F-5A1A-0E3B
def main(argv=None):
    """Writes the header; returns 1 on a bad export or a difference."""
    options = _options(argv)
    source = options.export / (const.EXPORT_STEM + cells.PARAM_SUFFIX)
    try:
        text = source.read_text(encoding="utf-8")
        header = build_header(text)
        options.output.write_text(header, encoding="utf-8", newline="\n")
        if options.compare:
            generated_file.require_equal(header, options.compare)
        if options.groups:
            _write_groups(options, text)
    except (export_reader.ExportError, OSError, UnicodeError) as error:
        print(f"make_cell_map: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
