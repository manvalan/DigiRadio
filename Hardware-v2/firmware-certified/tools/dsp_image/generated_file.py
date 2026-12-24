# uses-cert: stamp-file GOLD CE46-31E3-7D27-6735
"""Compares a generated source file with the committed one."""

import export_reader

# Certification stamps are added to the committed file after generation.
STAMP_MARK = "uses-cert: stamp"


# uses-cert: stamp GOLD 9003-41F3-6A4F-6DFC
def _without_stamps(text):
    """Drops the certification stamp lines."""
    lines = text.splitlines()
    return [line for line in lines if STAMP_MARK not in line]


# uses-cert: stamp GOLD 9C51-CE74-B25B-E142
def require_equal(generated, committed):
    """Refuses a committed file that the export no longer gives."""
    found = committed.read_text(encoding="utf-8")
    if _without_stamps(generated) != _without_stamps(found):
        raise export_reader.ExportError(
            f"{committed} differs from the export; generate it again")
