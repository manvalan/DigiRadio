# uses-cert: stamp-file GOLD EF54-82CD-F6C6-4883
"""Writes the C++ header of the DSP parameter cells from the PARAM header of
the SigmaStudio+ export.

Usage: make_cell_map.py [--export FOLDER] [--output FILE] [--compare FILE]
With --compare the generated header must equal that file, apart from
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
import export_reader  # noqa: E402
import image_constants as const  # noqa: E402


# uses-cert: stamp GOLD B9F7-21BC-C402-ED3B
def _address(defines, name):
    """Returns the address of one cell, which must fit in 16 bits."""
    define = cells.ADDRESS_PATTERN.format(name=name)
    if define not in defines:
        raise export_reader.ExportError(f"the export does not define {define}")
    address = int(defines[define])
    if address > const.U16_MAX:
        raise export_reader.ExportError(f"{define} is not a 16-bit address")
    return address


# uses-cert: stamp GOLD E327-6BD7-E0B7-874C
def build_header(text):
    """Returns the C++ header made from the text of the PARAM header."""
    defines = dict(re.findall(const.DEFINE_PATTERN, text, flags=re.M))
    body = "".join(
        cells.CELL_TEMPLATE.format(
            doc=doc, cpp_name=cpp_name, address=_address(defines, name))
        for name, cpp_name, doc in cells.CELLS)
    return cells.HEADER_HEAD + body + cells.HEADER_TAIL


# uses-cert: stamp GOLD C7B7-2C55-170A-5B68
def _without_stamps(text):
    """Drops the certification stamp lines."""
    lines = text.splitlines()
    return [line for line in lines if cells.STAMP_MARK not in line]


# uses-cert: stamp GOLD 8CFC-F6E3-600D-E977
def _require_equal(generated, committed):
    """Refuses a committed header that the export no longer gives."""
    found = committed.read_text(encoding="utf-8")
    if _without_stamps(generated) != _without_stamps(found):
        raise export_reader.ExportError(
            f"{committed} differs from the export; generate it again")


# uses-cert: stamp GOLD B3BA-B754-5603-5434
def _options(argv):
    """Reads the command line."""
    parser = argparse.ArgumentParser(description="Build the DSP cell map.")
    parser.add_argument(
        "--export", type=Path, default=HERE / const.DEFAULT_EXPORT)
    parser.add_argument(
        "--output", type=Path, default=HERE / cells.DEFAULT_OUTPUT)
    parser.add_argument("--compare", type=Path)
    return parser.parse_args(argv)


# uses-cert: stamp GOLD 1F00-2EDE-B343-06EC
def main(argv=None):
    """Writes the header; returns 1 on a bad export or a difference."""
    options = _options(argv)
    source = options.export / (const.EXPORT_STEM + cells.PARAM_SUFFIX)
    try:
        header = build_header(source.read_text(encoding="utf-8"))
        options.output.write_text(header, encoding="utf-8", newline="\n")
        if options.compare:
            _require_equal(header, options.compare)
    except (export_reader.ExportError, OSError, UnicodeError) as error:
        print(f"make_cell_map: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
