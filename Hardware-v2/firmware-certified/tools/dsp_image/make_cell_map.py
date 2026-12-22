# uses-cert: stamp-file GOLD CAFE-1B5E-AB8B-92E7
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
import export_reader  # noqa: E402
import generated_file  # noqa: E402
import group_maps  # noqa: E402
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


# uses-cert: stamp GOLD AACD-5E8B-1D88-371A
def _fixed_word(tokens, name):
    """Returns the shipped 8.24 word of a cell as a signed 32-bit number."""
    if tokens.get(cells.TYPE_DEFINE.format(name=name)) != cells.FIXPT_TYPE:
        raise export_reader.ExportError(f"{name} is not an 8.24 cell")
    token = tokens.get(cells.FIXPT_DEFINE.format(name=name), "")
    if not re.fullmatch(cells.FIXPT_PATTERN, token):
        raise export_reader.ExportError(f"{name} has no 32-bit FIXPT word")
    raw = bytes.fromhex(token[2:])
    return int.from_bytes(raw, const.BYTE_ORDER, signed=True)


# uses-cert: stamp GOLD FB35-3CAA-7110-F090
def _stage_layout(defines, stage):
    """Returns the first address of a stage and its coefficients in memory
    order; its cells must be consecutive."""
    found = {}
    for coefficient in cells.EQ_COEFFICIENTS:
        name = cells.EQ_CELL.format(stage=stage, coefficient=coefficient)
        found[_address(defines, name)] = coefficient
    addresses = sorted(found)
    first = addresses[0]
    if addresses != list(range(first, first + len(cells.EQ_COEFFICIENTS))):
        raise export_reader.ExportError(
            f"EQ stage {stage} is not {len(cells.EQ_COEFFICIENTS)} "
            "consecutive cells")
    return first, tuple(found[address] for address in addresses)


# uses-cert: stamp GOLD 7D3D-77A6-B251-175A
def _eq_layout(defines):
    """Returns the base of every stage and the one order they all share."""
    layouts = [
        _stage_layout(defines, stage)
        for stage in range(cells.EQ_STAGE_COUNT)]
    orders = {order for _, order in layouts}
    if len(orders) != 1:
        raise export_reader.ExportError(
            "the EQ stages do not share one coefficient order")
    return [base for base, _ in layouts], orders.pop()


# uses-cert: stamp GOLD 4750-F9F2-0637-78B5
def _eq_row(tokens, stage, order):
    """Returns the line of the shipped words of one stage."""
    names = [
        cells.EQ_CELL.format(stage=stage, coefficient=coefficient)
        for coefficient in order]
    words = ", ".join(str(_fixed_word(tokens, name)) for name in names)
    return cells.EQ_ROW_TEMPLATE.format(words=words)


# uses-cert: stamp GOLD 3A97-E57D-7BFA-75DA
def _eq_section(defines, tokens):
    """Returns the C++ constants of the parametric EQ."""
    bases, order = _eq_layout(defines)
    head = cells.EQ_COUNTS_TEMPLATE.format(
        stages=len(bases), coefficients=len(order))
    head += "".join(
        cells.EQ_SLOT_TEMPLATE.format(name=name, slot=slot)
        for slot, name in enumerate(order))
    rows = "".join(
        _eq_row(tokens, stage, order) for stage in range(len(bases)))
    tables = cells.EQ_TABLES_TEMPLATE.format(
        bases=", ".join(str(base) for base in bases), rows=rows)
    return head + tables


# uses-cert: stamp GOLD E628-FC7E-8EC6-8A28
def build_header(text):
    """Returns the C++ header made from the text of the PARAM header."""
    defines = dict(re.findall(const.DEFINE_PATTERN, text, flags=re.M))
    body = "".join(
        cells.CELL_TEMPLATE.format(
            doc=doc, cpp_name=cpp_name, address=_address(defines, name))
        for name, cpp_name, doc in cells.CELLS)
    tokens = dict(re.findall(cells.TOKEN_PATTERN, text, flags=re.M))
    body += _eq_section(defines, tokens)
    return cells.HEADER_HEAD + body + cells.HEADER_TAIL


# uses-cert: stamp GOLD 1B0C-C4D7-EC99-9104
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


# uses-cert: stamp GOLD 506D-EC91-49E1-7261
def _write_groups(options, text):
    """Writes the headers of the groups and compares them if asked."""
    script = options.curve.read_text(encoding="utf-8")
    for name, header in group_maps.build_groups(text, script):
        (options.groups / name).write_text(
            header, encoding="utf-8", newline="\n")
        if options.compare_groups:
            generated_file.require_equal(
                header, options.compare_groups / name)


# uses-cert: stamp GOLD 67CF-69B2-64FE-6C40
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
