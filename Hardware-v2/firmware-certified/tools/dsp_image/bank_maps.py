# uses-cert: stamp-file GOLD EABE-5DC9-161E-185F
"""Writes the constants of the banks of biquad stages of a program."""

import cell_map_constants as cells
import cell_map_v6_table_constants as tables
import eq_stage_map
import export_reader


# uses-cert: stamp GOLD 1459-AAFB-EA98-2C0B
def _bank(tokens, bank):
    """Returns the constants of one bank and the order of its stages."""
    bases, order = eq_stage_map.block_layout(tokens, bank.block, bank.stages)
    rows = eq_stage_map.shipped_rows(tokens, bank.block, order, bank.stages)
    text = tables.BANK_TEMPLATE.format(
        name=bank.name, stages=bank.stages, doc=bank.doc, rows=rows,
        bases=", ".join(str(base) for base in bases))
    return text, order


# uses-cert: stamp GOLD 4B31-0796-09CA-6247
def section(tokens, banks):
    """Returns the constants of every bank; one order serves them all."""
    built = [_bank(tokens, bank) for bank in banks]
    orders = {order for _, order in built}
    if len(orders) != 1:
        raise export_reader.ExportError(
            "the banks do not share one coefficient order")
    order = orders.pop()
    head = cells.EQ_COUNTS_TEMPLATE.format(
        stages=banks[0].stages, coefficients=len(order))
    head += eq_stage_map.slot_lines(order) + tables.WORDS_TEMPLATE
    return head + "".join(text for text, _ in built)
