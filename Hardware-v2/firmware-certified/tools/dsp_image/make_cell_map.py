# uses-cert: stamp-file GOLD 895D-034A-A20C-AFF7
"""Writes the C++ header of the DSP parameter cells from the PARAM header of
the SigmaStudio+ export.

Usage: make_cell_map.py [--program NAME] [--export FOLDER] [--output FILE]
    [--compare FILE] [--groups FOLDER] [--compare-groups FOLDER]
The program (map_program_constants) names the cells that must exist and what
the other options leave out.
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

import bank_maps  # noqa: E402
import cell_map_constants as cells  # noqa: E402
import eq_stage_map  # noqa: E402
import export_reader  # noqa: E402
import generated_file  # noqa: E402
import group_maps  # noqa: E402
import image_constants as const  # noqa: E402
import map_program_constants as maps  # noqa: E402
import program_constants as programs  # noqa: E402

V5 = maps.CELL_PROGRAMS[programs.DEFAULT_PROGRAM]


# uses-cert: stamp GOLD 2B87-CAD1-3FD3-3305
def _eq_section(tokens):
    """Returns the C++ constants of the parametric EQ."""
    bases, order = eq_stage_map.block_layout(
        tokens, cells.EQ_BLOCK, cells.EQ_STAGE_COUNT)
    head = cells.EQ_COUNTS_TEMPLATE.format(
        stages=len(bases), coefficients=len(order))
    head += eq_stage_map.slot_lines(order)
    tables = cells.EQ_TABLES_TEMPLATE.format(
        bases=", ".join(str(base) for base in bases),
        rows=eq_stage_map.shipped_rows(
            tokens, cells.EQ_BLOCK, order, len(bases)))
    return head + tables


# uses-cert: stamp GOLD 1ACC-0D0E-4F19-B38C
def build_header(text, program=V5):
    """Returns the main C++ header of a program from its PARAM header."""
    defines = dict(re.findall(const.DEFINE_PATTERN, text, flags=re.M))
    body = "".join(
        cells.CELL_TEMPLATE.format(
            doc=doc, cpp_name=cpp_name,
            address=eq_stage_map.address(defines, name))
        for name, cpp_name, doc in program.cells)
    head = cells.HEADER_HEAD.format(
        release=program.release, space=program.namespace)
    tail = cells.HEADER_TAIL.format(space=program.namespace)
    return head + body + _stages(text, program) + tail


# uses-cert: stamp GOLD DC12-2344-FF66-6848
def _stages(text, program):
    """Returns the banks of the program, or its single equalizer."""
    tokens = dict(re.findall(cells.TOKEN_PATTERN, text, flags=re.M))
    if program.banks:
        return bank_maps.section(tokens, program.banks)
    return _eq_section(tokens)


# uses-cert: stamp GOLD B937-9BAC-AE8A-DDEC
def _options(argv):
    """Reads the command line."""
    parser = argparse.ArgumentParser(description="Build the DSP cell map.")
    parser.add_argument(
        "--program", choices=sorted(maps.CELL_PROGRAMS),
        default=programs.DEFAULT_PROGRAM)
    for name in ("--export", "--output", "--compare", "--groups",
                 "--compare-groups"):
        parser.add_argument(name, type=Path)
    parser.add_argument(
        "--curve", type=Path, default=HERE / cells.DEFAULT_CURVE)
    return _completed(parser.parse_args(argv))


# uses-cert: stamp GOLD 7D48-13AF-2B4D-833B
def _completed(options):
    """Takes from the program what the command line did not name."""
    program = maps.CELL_PROGRAMS[options.program]
    options.export = (
        options.export or HERE / programs.PROGRAMS[options.program].export)
    if program.cell_map:
        options.output = options.output or HERE / program.cell_map
    return options


# uses-cert: stamp GOLD 79C8-C9D2-2536-9825
def _write_groups(options, text):
    """Writes the headers of the groups and compares them if asked."""
    script = options.curve.read_text(encoding="utf-8")
    program = maps.CELL_PROGRAMS[options.program]
    for name, header in group_maps.build_groups(text, script, program):
        (options.groups / name).write_text(
            header, encoding="utf-8", newline="\n")
        if options.compare_groups:
            generated_file.require_equal(
                header, options.compare_groups / name)


# uses-cert: stamp GOLD DCDF-FD97-9DA9-CB22
def main(argv=None):
    """Writes the header; returns 1 on a bad export or a difference."""
    options = _options(argv)
    if options.output is None:
        print("make_cell_map: the firmware keeps no cell map of this "
              "program: name --output", file=sys.stderr)
        return 1
    stem = programs.PROGRAMS[options.program].stem
    source = options.export / (stem + cells.PARAM_SUFFIX)
    try:
        text = source.read_text(encoding="utf-8")
        header = build_header(text, maps.CELL_PROGRAMS[options.program])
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
