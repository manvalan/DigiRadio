# uses-cert: stamp-file GOLD 77DE-530B-7C28-0A47
"""Writes one C++ header of cells for each group of the DSP program."""

import re

import cell_map_constants as cells
import export_reader
import group_map_constants as groups
import image_constants as const

# Hexadecimal digits of one 4-byte word.
WORD_DIGITS = 2 * const.U16_BYTES * 2


# uses-cert: stamp GOLD 7838-50E8-A81B-BCE2
def _define(tokens, template, name):
    """Returns the value of one #define of a cell."""
    define = template.format(name=name)
    if define not in tokens:
        raise export_reader.ExportError(f"the export does not define {define}")
    return tokens[define]


# uses-cert: stamp GOLD 1769-90FE-B200-576B
def _words(tokens, name, count, wanted_type):
    """Returns the shipped words of a cell or table as signed numbers."""
    if _define(tokens, cells.TYPE_DEFINE, name) != wanted_type:
        raise export_reader.ExportError(f"{name} is not of {wanted_type}")
    token = _define(tokens, cells.FIXPT_DEFINE, name)
    digits = token[2:]
    if len(digits) != count * WORD_DIGITS:
        raise export_reader.ExportError(f"{name} does not hold {count} words")
    return [
        int.from_bytes(bytes.fromhex(digits[at:at + WORD_DIGITS]),
                       const.BYTE_ORDER, signed=True)
        for at in range(0, len(digits), WORD_DIGITS)]


# uses-cert: stamp GOLD 8F13-D948-B90A-471C
def _address(tokens, name):
    """Returns the address of a cell, which must fit in 16 bits."""
    address = int(_define(tokens, groups.ADDRESS_DEFINE, name))
    if address > const.U16_MAX:
        raise export_reader.ExportError(f"{name} is not a 16-bit address")
    return address


# uses-cert: stamp GOLD BA2B-4122-8B10-4D42
def _first_address(tokens, names):
    """Returns the address of the first cell; the others must follow it."""
    found = [_address(tokens, name) for name in names]
    if found != list(range(found[0], found[0] + len(found))):
        raise export_reader.ExportError(
            f"{', '.join(names)} are not consecutive cells")
    return found[0]


# uses-cert: stamp GOLD 4097-2965-618D-1B34
def _rows(words):
    """Returns the initializer lines of a list of words."""
    items = [groups.WORD_TEMPLATE.format(value=word) for word in words]
    size = groups.WORDS_PER_ROW
    return "".join(
        "    " + ", ".join(items[at:at + size]) + ",\n"
        for at in range(0, len(items), size))


# uses-cert: stamp GOLD F3CA-FED2-956C-2A0F
def _shipped(tokens, entry):
    """Returns the words of all the cells of one entry, in order."""
    kind, _, _, names, count = entry
    wanted = (groups.INTEGER_TYPE if kind == groups.WHOLE
              else cells.FIXPT_TYPE)
    return [word for name in names
            for word in _words(tokens, name, count, wanted)]


# uses-cert: stamp GOLD F010-B24C-287F-0D00
def _constant(kind, name, words):
    """Returns the C++ constant of the shipped words."""
    if kind in (groups.WORD, groups.WHOLE):
        return groups.SHIPPED_TEMPLATE.format(name=name, word=words[0])
    return groups.ARRAY_TEMPLATE.format(
        name=name, count=len(words), rows=_rows(words))


# uses-cert: stamp GOLD 8207-B621-A42E-3D8B
def _location(tokens, entry):
    """Returns the C++ constant of the first cell of an entry."""
    _, name, doc, names, _ = entry
    return groups.ADDRESS_TEMPLATE.format(
        doc=doc, name=name, address=_first_address(tokens, names))


# uses-cert: stamp GOLD BFAF-5428-01A9-BDFE
def _entry(tokens, entry):
    """Returns the C++ constants of one entry of a group."""
    words = _shipped(tokens, entry)
    return _location(tokens, entry) + _constant(entry[0], entry[1], words)


# uses-cert: stamp GOLD 08B4-B03F-9E92-3619
def curve_words(script, last_word):
    """Returns the v1 curve as the compressor table takes it, from the text
    of the project builder, ending with the export's extra word."""
    found = re.search(groups.CURVE_PATTERN, script, flags=re.S)
    if not found:
        raise export_reader.ExportError("the builder has no V1_TABLE")
    points = [int(token, const.HEX_BASE)
              for token in re.findall(groups.CURVE_TOKEN, found.group(1))]
    if len(points) != groups.CURVE_POINTS:
        raise export_reader.ExportError(
            f"V1_TABLE does not hold {groups.CURVE_POINTS} points")
    grid = [points[0]] * groups.CURVE_REPEATS + points
    return [point * groups.CURVE_SCALE for point in grid] + [last_word]


# uses-cert: stamp GOLD 411C-B7C9-AA1E-FFAF
def _curve(tokens, entry, script):
    """Returns the constant of the v1 compressor curve."""
    shipped = _shipped(tokens, entry)
    words = curve_words(script, shipped[-1])
    if len(words) != len(shipped):
        raise export_reader.ExportError("the curve does not fill the table")
    return groups.CURVE_TEMPLATE.format(count=len(words), rows=_rows(words))


# uses-cert: stamp GOLD 5CB3-5361-03B0-E143
def build_group(tokens, named_group, script):
    """Returns the header of one (name, entries) group."""
    group, entries = named_group
    body = "".join(_entry(tokens, entry) for entry in entries)
    if group == groups.CURVE_GROUP:
        body += _curve(tokens, entries[0], script)
    return groups.GROUP_HEAD.format(group=group) + body + cells.HEADER_TAIL


# uses-cert: stamp GOLD F05C-CA87-B35B-9F84
def build_groups(text, script):
    """Returns (file name, header) for every group, from the text of the
    PARAM header and of the project builder."""
    tokens = dict(re.findall(cells.TOKEN_PATTERN, text, flags=re.M))
    return [(groups.HEADER_FILE.format(group=group),
             build_group(tokens, (group, entries), script))
            for group, entries in groups.GROUPS]
