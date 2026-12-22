# uses-cert: stamp-file GOLD 3871-B16B-FB3E-75D4
"""Reads the SigmaStudio+ "Export System Files" of the DSP program.

The export states the download sequence twice: as the calls of
default_download in the C header, and as flat bytes in TxBuffer.dat cut by
NumBytes.dat (each entry is a 2-byte address followed by its data). Both
are read and must agree, so a damaged or half-updated export is refused.
"""

import re
from dataclasses import dataclass

import image_constants as const


# uses-cert: stamp GOLD 00C2-3A3A-0E96-727E
class ExportError(Exception):
    """The export is malformed or inconsistent."""


# uses-cert: stamp GOLD 905D-4C2C-45F5-1E45
@dataclass(frozen=True)
class Step:
    """One step of the download: a memory or register write, or a delay."""

    kind: int
    address: int
    data: bytes


# uses-cert: stamp GOLD B60F-C905-0293-4A03
def _parse_bytes(text):
    """Turns a comma-separated list of 0xHH tokens into bytes."""
    tokens = [token.strip() for token in text.split(",") if token.strip()]
    for token in tokens:
        if not re.fullmatch(const.BYTE_PATTERN, token):
            raise ExportError(f"unknown entry where a byte belongs: {token!r}")
    return bytes(int(token, const.HEX_BASE) for token in tokens)


# uses-cert: stamp GOLD D59F-5984-E6D3-5A25
def _parse_counts(text):
    """Reads the data length of every entry from NumBytes.dat."""
    tokens = [token.strip() for token in text.split(",") if token.strip()]
    for token in tokens:
        if not re.fullmatch(const.COUNT_PATTERN, token):
            raise ExportError(f"unknown entry in NumBytes: {token!r}")
    return [int(token) for token in tokens]


# uses-cert: stamp GOLD 8EDA-91AE-9674-698F
def _cut(flat, counts):
    """Cuts the flat bytes into one (address, data) pair per count."""
    entries, start = [], 0
    for count in counts:
        body = start + const.U16_BYTES
        address = int.from_bytes(flat[start:body], const.BYTE_ORDER)
        entries.append((address, flat[body:body + count]))
        start = body + count
    return entries


# uses-cert: stamp GOLD 40E8-D7A4-E317-71ED
def split_entries(tx_text, counts_text):
    """Cuts the TxBuffer bytes into (address, data) pairs."""
    flat = _parse_bytes(re.sub(const.COMMENT_PATTERN, "", tx_text, flags=re.S))
    counts = _parse_counts(counts_text)
    wanted = sum(counts) + const.U16_BYTES * len(counts)
    if wanted != len(flat):
        raise ExportError(
            f"NumBytes asks for {wanted} bytes, TxBuffer holds {len(flat)}")
    return _cut(flat, counts)


# uses-cert: stamp GOLD 7C7C-1BAE-ADFE-A0A9
class HeaderExport:
    """The C header of the export: named values, arrays and the sequence."""

    # uses-cert: stamp GOLD E6F6-BB09-694E-F0BB
    def __init__(self, text):
        """Indexes the #define values and the data arrays of the header."""
        self._text = re.sub(const.COMMENT_PATTERN, "", text, flags=re.S)
        self._values = dict(
            re.findall(const.DEFINE_PATTERN, self._text, flags=re.M))
        self._arrays = dict(
            re.findall(const.ARRAY_PATTERN, self._text, flags=re.S))

    # uses-cert: stamp GOLD C33D-6B28-88C2-85E7
    def steps(self):
        """Returns the steps of default_download, in order."""
        found = re.search(const.DOWNLOAD_PATTERN, self._text, flags=re.S)
        if not found:
            raise ExportError("the header has no default_download")
        calls = found.group(1).split(";")
        return [self._step(call.strip()) for call in calls if call.strip()]

    # uses-cert: stamp GOLD 72D2-E70F-E94A-547A
    def _step(self, call):
        """Resolves one call of default_download into a step."""
        found = re.fullmatch(const.CALL_PATTERN, call)
        if not found or found.group(1) not in const.CALL_KINDS:
            raise ExportError(f"unknown entry in default_download: {call!r}")
        name, address, size, array = found.groups()
        data = self._data(array, self._value(size))
        return Step(const.CALL_KINDS[name], self._value(address), data)

    # uses-cert: stamp GOLD 9EFA-DBF5-3BD5-4B35
    def _value(self, name):
        """Returns the number behind a #define name."""
        if name not in self._values:
            raise ExportError(f"the header does not define {name}")
        return int(self._values[name])

    # uses-cert: stamp GOLD 3392-00B8-803D-46EB
    def _data(self, name, size):
        """Returns an array of the header, checked against its size."""
        if name not in self._arrays:
            raise ExportError(f"the header has no array {name}")
        data = _parse_bytes(self._arrays[name])
        if len(data) != size:
            raise ExportError(f"{name} holds {len(data)} bytes, not {size}")
        return data


# uses-cert: stamp GOLD 9DEF-9230-683D-FBB3
def cross_check(steps, entries):
    """Refuses header steps that differ from the TxBuffer entries."""
    if len(steps) != len(entries):
        raise ExportError(
            f"header has {len(steps)} steps, TxBuffer {len(entries)}")
    for index, (step, entry) in enumerate(zip(steps, entries)):
        if (step.address, step.data) != entry:
            raise ExportError(f"header and TxBuffer differ at step {index}")


# uses-cert: stamp GOLD 6BD8-E11F-53C9-8F53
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
