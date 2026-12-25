# uses-cert: stamp-file GOLD 92F8-0650-2FDF-783E
"""Writes one C++ header of cells for each group of the DSP program."""

import re

import cell_map_constants as cells
import export_reader
import group_map_constants as groups
import image_constants as const
import map_program_constants as maps
import program_constants as programs

V5 = maps.CELL_PROGRAMS[programs.DEFAULT_PROGRAM]
# Hexadecimal digits of one 4-byte word.
WORD_DIGITS = 2 * const.U16_BYTES * 2


# uses-cert: stamp GOLD A7FE-4450-D36B-E6B6
def _define(tokens, template, name):
    """Returns the value of one #define of a cell."""
    define = template.format(name=name)
    if define not in tokens:
        raise export_reader.ExportError(f"the export does not define {define}")
    return tokens[define]


# uses-cert: stamp GOLD A650-DFC5-BD52-D2EF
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


# uses-cert: stamp GOLD 07C2-5166-1E3A-634B
def _address(tokens, name):
    """Returns the address of a cell, which must fit in 16 bits."""
    address = int(_define(tokens, groups.ADDRESS_DEFINE, name))
    if address > const.U16_MAX:
        raise export_reader.ExportError(f"{name} is not a 16-bit address")
    return address


# uses-cert: stamp GOLD BC93-A95A-61FD-5748
def _first_address(tokens, names):
    """Returns the address of the first cell; the others must follow it."""
    found = [_address(tokens, name) for name in names]
    if found != list(range(found[0], found[0] + len(found))):
        raise export_reader.ExportError(
            f"{', '.join(names)} are not consecutive cells")
    return found[0]


# uses-cert: stamp GOLD 7CB2-A6D9-9545-60A9
def _rows(words):
    """Returns the initializer lines of a list of words."""
    items = [groups.WORD_TEMPLATE.format(value=word) for word in words]
    size = groups.WORDS_PER_ROW
    return "".join(
        "    " + ", ".join(items[at:at + size]) + ",\n"
        for at in range(0, len(items), size))


# uses-cert: stamp GOLD A4B6-C73B-B491-4A4E
def _type_of(kind):
    """Returns the export's type of the cells of an entry of this kind."""
    if kind in (groups.WHOLE, groups.WHOLE_TABLE):
        return groups.INTEGER_TYPE
    return cells.FIXPT_TYPE


# uses-cert: stamp GOLD BFA0-F037-41B3-449E
def _shipped(tokens, entry):
    """Returns the words of all the cells of one entry, in order."""
    kind, _, _, names, count = entry
    return [word for name in names
            for word in _words(tokens, name, count, _type_of(kind))]


# uses-cert: stamp GOLD 8CC3-FD83-5F73-EA0A
def _constant(kind, name, words):
    """Returns the C++ constant of the shipped words."""
    if kind in (groups.WORD, groups.WHOLE):
        return groups.SHIPPED_TEMPLATE.format(name=name, word=words[0])
    return groups.ARRAY_TEMPLATE.format(
        name=name, count=len(words), rows=_rows(words))


# uses-cert: stamp GOLD 0E8A-E88E-AD46-826B
def _location(tokens, entry):
    """Returns the C++ constant of the first cell of an entry."""
    _, name, doc, names, _ = entry
    return groups.ADDRESS_TEMPLATE.format(
        doc=doc, name=name, address=_first_address(tokens, names))


# uses-cert: stamp GOLD 7EB4-0B28-125F-EE46
def _entry(tokens, entry):
    """Returns the C++ constants of one entry of a group."""
    words = _shipped(tokens, entry)
    return _location(tokens, entry) + _constant(entry[0], entry[1], words)


# uses-cert: stamp GOLD 63C3-86AC-8C7B-8EA2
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


# uses-cert: stamp GOLD 9588-FED8-F326-85A0
def _curve(tokens, entry, script):
    """Returns the constant of the v1 compressor curve."""
    shipped = _shipped(tokens, entry)
    words = curve_words(script, shipped[-1])
    if len(words) != len(shipped):
        raise export_reader.ExportError("the curve does not fill the table")
    return groups.CURVE_TEMPLATE.format(count=len(words), rows=_rows(words))


# uses-cert: stamp GOLD B3B5-F267-640B-1EED
def _body(tokens, named_group, script):
    """Returns the constants of one group."""
    group, entries = named_group
    body = "".join(_entry(tokens, entry) for entry in entries)
    if group == groups.CURVE_GROUP:
        body += _curve(tokens, entries[0], script)
    return body


# uses-cert: stamp GOLD 794F-3467-B7F2-CCF7
def build_group(tokens, named_group, script, program):
    """Returns the header of one (name, entries) group of a program."""
    head = groups.GROUP_HEAD.format(
        group=named_group[0], release=program.release,
        space=program.namespace)
    tail = cells.HEADER_TAIL.format(space=program.namespace)
    return head + _body(tokens, named_group, script) + tail


# uses-cert: stamp GOLD DEDB-7710-EE31-8631
def build_groups(text, script, program=V5):
    """Returns (file name, header) for every group of a program, from the
    text of its PARAM header and of the project builder."""
    tokens = dict(re.findall(cells.TOKEN_PATTERN, text, flags=re.M))
    return [(program.group_file.format(group=group),
             build_group(tokens, (group, entries), script, program))
            for group, entries in program.groups]
