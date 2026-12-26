# uses-cert: stamp-file GOLD F399-E609-CFBE-D4EF
"""Reads the biquad stages of a block of the export: the cells of each stage,
the order of their coefficients in memory and the words they ship with."""

import re

import cell_map_constants as cells
import export_reader
import image_constants as const


# uses-cert: stamp GOLD 448B-BE33-B9BE-AE47
def address(defines, name):
    """Returns the address of one cell, which must fit in 16 bits."""
    define = cells.ADDRESS_PATTERN.format(name=name)
    if define not in defines:
        raise export_reader.ExportError(f"the export does not define {define}")
    found = int(defines[define])
    if found > const.U16_MAX:
        raise export_reader.ExportError(f"{define} is not a 16-bit address")
    return found


# uses-cert: stamp GOLD 7C50-2118-0659-839A
def _fixed_word(tokens, name):
    """Returns the shipped 8.24 word of a cell as a signed 32-bit number."""
    if tokens.get(cells.TYPE_DEFINE.format(name=name)) != cells.FIXPT_TYPE:
        raise export_reader.ExportError(f"{name} is not an 8.24 cell")
    token = tokens.get(cells.FIXPT_DEFINE.format(name=name), "")
    if not re.fullmatch(cells.FIXPT_PATTERN, token):
        raise export_reader.ExportError(f"{name} has no 32-bit FIXPT word")
    raw = bytes.fromhex(token[2:])
    return int.from_bytes(raw, const.BYTE_ORDER, signed=True)


# uses-cert: stamp GOLD 18F2-A41E-4608-0B21
def _stage_cells(defines, block, stage):
    """Returns the coefficient held at each address of a stage."""
    found = {}
    for coefficient in cells.EQ_COEFFICIENTS:
        name = cells.EQ_CELL.format(
            block=block, stage=stage, coefficient=coefficient)
        found[address(defines, name)] = coefficient
    return found


# uses-cert: stamp GOLD B197-04C1-E60B-55E4
def _stage_layout(defines, block, stage):
    """Returns the first address of a stage and its coefficients in memory
    order; its cells must be consecutive."""
    found = _stage_cells(defines, block, stage)
    addresses = sorted(found)
    first = addresses[0]
    if addresses != list(range(first, first + len(cells.EQ_COEFFICIENTS))):
        raise export_reader.ExportError(
            f"{block} stage {stage} is not {len(cells.EQ_COEFFICIENTS)} "
            "consecutive cells")
    return first, tuple(found[at] for at in addresses)


# uses-cert: stamp GOLD 8E45-1E97-459D-931E
def block_layout(defines, block, count):
    """Returns the base of every stage and the one order they all share."""
    layouts = [
        _stage_layout(defines, block, stage) for stage in range(count)]
    orders = {order for _, order in layouts}
    if len(orders) != 1:
        raise export_reader.ExportError(
            f"the {block} stages do not share one coefficient order")
    return [base for base, _ in layouts], orders.pop()


# uses-cert: stamp GOLD E752-E208-EC23-E722
def slot_lines(order):
    """Returns the constants of the place of every coefficient."""
    return "".join(
        cells.EQ_SLOT_TEMPLATE.format(name=name, slot=slot)
        for slot, name in enumerate(order))


# uses-cert: stamp GOLD EB3B-2F33-1EE8-27D7
def _row(tokens, block, stage, order):
    """Returns the line of the shipped words of one stage."""
    names = [
        cells.EQ_CELL.format(
            block=block, stage=stage, coefficient=coefficient)
        for coefficient in order]
    words = ", ".join(str(_fixed_word(tokens, name)) for name in names)
    return cells.EQ_ROW_TEMPLATE.format(words=words)


# uses-cert: stamp GOLD E4FB-C128-0FD1-6F32
def shipped_rows(tokens, block, order, count):
    """Returns the lines of the shipped words of every stage."""
    return "".join(
        _row(tokens, block, stage, order) for stage in range(count))
