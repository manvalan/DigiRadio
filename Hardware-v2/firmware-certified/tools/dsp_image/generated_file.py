# uses-cert: stamp-file GOLD E8C4-D450-E1BA-105E
"""Compares a generated source file with the committed one."""

import export_reader

# Certification stamps are added to the committed file after generation.
STAMP_MARK = "uses-cert: stamp"


# uses-cert: stamp GOLD E51D-3BE7-B8C0-1284
def _without_stamps(text):
    """Drops the certification stamp lines."""
    lines = text.splitlines()
    return [line for line in lines if STAMP_MARK not in line]


# uses-cert: stamp GOLD F1C1-F1D8-6F00-193C
def require_equal(generated, committed):
    """Refuses a committed file that the export no longer gives."""
    found = committed.read_text(encoding="utf-8")
    if _without_stamps(generated) != _without_stamps(found):
        raise export_reader.ExportError(
            f"{committed} differs from the export; generate it again")
