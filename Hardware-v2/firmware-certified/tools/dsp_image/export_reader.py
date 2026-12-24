# uses-cert: stamp-file GOLD A6CE-5F8D-D291-4B2C
"""Reads the SigmaStudio+ "Export System Files" of the DSP program.

The export states the download sequence twice: as the calls of
default_download in the C header, and as flat bytes in TxBuffer.dat cut by
NumBytes.dat (each entry is a 2-byte address followed by its data). Both
are read and must agree, so a damaged or half-updated export is refused.
"""

import re
from dataclasses import dataclass

import image_constants as const


# uses-cert: stamp GOLD FC80-6341-0BDD-8076
class ExportError(Exception):
    """The export is malformed or inconsistent."""


# uses-cert: stamp GOLD 5029-D0E8-ECD9-5C6A
@dataclass(frozen=True)
class Step:
    """One step of the download: a memory or register write, or a delay."""

    kind: int
    address: int
    data: bytes


# uses-cert: stamp GOLD 0BBC-F9CF-ABC4-8AA1
def _parse_bytes(text):
    """Turns a comma-separated list of 0xHH tokens into bytes."""
    tokens = [token.strip() for token in text.split(",") if token.strip()]
    for token in tokens:
        if not re.fullmatch(const.BYTE_PATTERN, token):
            raise ExportError(f"unknown entry where a byte belongs: {token!r}")
    return bytes(int(token, const.HEX_BASE) for token in tokens)


# uses-cert: stamp GOLD AE32-0C47-755B-B50E
def _parse_counts(text):
    """Reads the data length of every entry from NumBytes.dat."""
    tokens = [token.strip() for token in text.split(",") if token.strip()]
    for token in tokens:
        if not re.fullmatch(const.COUNT_PATTERN, token):
            raise ExportError(f"unknown entry in NumBytes: {token!r}")
    return [int(token) for token in tokens]


# uses-cert: stamp GOLD 9E25-8733-79C2-5886
def _cut(flat, counts):
    """Cuts the flat bytes into one (address, data) pair per count."""
    entries, start = [], 0
    for count in counts:
        body = start + const.U16_BYTES
        address = int.from_bytes(flat[start:body], const.BYTE_ORDER)
        entries.append((address, flat[body:body + count]))
        start = body + count
    return entries


# uses-cert: stamp GOLD 30C6-4E13-37CA-85B7
def split_entries(tx_text, counts_text):
    """Cuts the TxBuffer bytes into (address, data) pairs."""
    flat = _parse_bytes(re.sub(const.COMMENT_PATTERN, "", tx_text, flags=re.S))
    counts = _parse_counts(counts_text)
    wanted = sum(counts) + const.U16_BYTES * len(counts)
    if wanted != len(flat):
        raise ExportError(
            f"NumBytes asks for {wanted} bytes, TxBuffer holds {len(flat)}")
    return _cut(flat, counts)


# uses-cert: stamp GOLD EE88-E5BF-0612-B9EA
class HeaderExport:
    """The C header of the export: named values, arrays and the sequence."""

    # uses-cert: stamp GOLD 67D5-E289-D98D-5430
    def __init__(self, text):
        """Indexes the #define values and the data arrays of the header."""
        self._text = re.sub(const.COMMENT_PATTERN, "", text, flags=re.S)
        self._values = dict(
            re.findall(const.DEFINE_PATTERN, self._text, flags=re.M))
        self._arrays = dict(
            re.findall(const.ARRAY_PATTERN, self._text, flags=re.S))

    # uses-cert: stamp GOLD 4741-5019-D6E6-3A6F
    def steps(self):
        """Returns the steps of default_download, in order."""
        found = re.search(const.DOWNLOAD_PATTERN, self._text, flags=re.S)
        if not found:
            raise ExportError("the header has no default_download")
        calls = found.group(1).split(";")
        return [self._step(call.strip()) for call in calls if call.strip()]

    # uses-cert: stamp GOLD 82E8-33AE-2545-5009
    def _step(self, call):
        """Resolves one call of default_download into a step."""
        found = re.fullmatch(const.CALL_PATTERN, call)
        if not found or found.group(1) not in const.CALL_KINDS:
            raise ExportError(f"unknown entry in default_download: {call!r}")
        name, address, size, array = found.groups()
        data = self._data(array, self._value(size))
        return Step(const.CALL_KINDS[name], self._value(address), data)

    # uses-cert: stamp GOLD EB70-F30A-E7CB-427B
    def _value(self, name):
        """Returns the number behind a #define name."""
        if name not in self._values:
            raise ExportError(f"the header does not define {name}")
        return int(self._values[name])

    # uses-cert: stamp GOLD 44A3-D998-FB51-252D
    def _data(self, name, size):
        """Returns an array of the header, checked against its size."""
        if name not in self._arrays:
            raise ExportError(f"the header has no array {name}")
        data = _parse_bytes(self._arrays[name])
        if len(data) != size:
            raise ExportError(f"{name} holds {len(data)} bytes, not {size}")
        return data


# uses-cert: stamp GOLD 4C85-F881-6E8B-B839
def cross_check(steps, entries):
    """Refuses header steps that differ from the TxBuffer entries."""
    if len(steps) != len(entries):
        raise ExportError(
            f"header has {len(steps)} steps, TxBuffer {len(entries)}")
    for index, (step, entry) in enumerate(zip(steps, entries)):
        if (step.address, step.data) != entry:
            raise ExportError(f"header and TxBuffer differ at step {index}")


# uses-cert: stamp GOLD 3C0E-5D1F-4582-D804
def read_export(folder, stem=const.EXPORT_STEM):
    """Returns the steps of the export named stem in folder (a Path)."""
    def text(suffix):
        path = folder / (stem + suffix)
        return path.read_text(encoding="utf-8")

    steps = HeaderExport(text(const.HEADER_SUFFIX)).steps()
    entries = split_entries(
        text(const.TX_SUFFIX), text(const.NUM_BYTES_SUFFIX))
    cross_check(steps, entries)
    return steps
