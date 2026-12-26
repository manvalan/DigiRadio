# uses-cert: stamp-file GOLD 9217-24B0-96BB-8B77
"""Converts the SigmaStudio+ export of the DSP program into a binary image.

Format, version 1, all numbers big-endian:
    "ADSP" (4 bytes), version (u8), record count (u16),
    then per record: kind (u8: 1 write, 2 delay), address (u16),
    length (u16), data (length bytes).
A delay record keeps the export's form: address 0 and the 2-byte delay
count as data. The same export always gives the same bytes.

Usage: make_dsp_image.py [--program NAME] [--export FOLDER] [--output FILE]
    [--stem NAME]
The program (program_constants) names what the other options leave out.
Exit status is non-zero, with a message, when the export is malformed.
"""

import argparse
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
# Isolated mode (python3 -I) does not put the script's folder on the path.
sys.path.insert(0, str(HERE))

import export_reader  # noqa: E402
import image_constants as const  # noqa: E402
import program_constants as programs  # noqa: E402


# uses-cert: stamp GOLD 15A0-55C6-5D40-E3A2
def _u16(value):
    """Encodes a number that must fit in 16 bits."""
    if not 0 <= value <= const.U16_MAX:
        raise export_reader.ExportError(f"{value} does not fit in 16 bits")
    return value.to_bytes(const.U16_BYTES, const.BYTE_ORDER)


# uses-cert: stamp GOLD 29D3-2EF4-F941-698D
def _record(step):
    """Encodes one step, refusing a shape the format does not allow."""
    if not step.data:
        raise export_reader.ExportError("a step has no data")
    delay_shape = (const.DELAY_ADDRESS, const.DELAY_BYTES)
    if step.kind == const.KIND_DELAY:
        if (step.address, len(step.data)) != delay_shape:
            raise export_reader.ExportError("a delay step has a wrong shape")
    kind = step.kind.to_bytes(const.KIND_BYTES, const.BYTE_ORDER)
    return kind + _u16(step.address) + _u16(len(step.data)) + step.data


# uses-cert: stamp GOLD 0DCC-81DD-3347-CC7B
def build_image(steps):
    """Returns the image bytes of the given download steps."""
    if not steps:
        raise export_reader.ExportError("the export has no step")
    version = const.VERSION.to_bytes(const.KIND_BYTES, const.BYTE_ORDER)
    head = const.MAGIC + version + _u16(len(steps))
    return head + b"".join(_record(step) for step in steps)


# uses-cert: stamp GOLD 8C05-D155-8BBA-47C6
def _arguments(argv):
    """Reads the command line."""
    parser = argparse.ArgumentParser(description="Build the DSP image.")
    parser.add_argument(
        "--program", choices=sorted(programs.PROGRAMS),
        default=programs.DEFAULT_PROGRAM)
    parser.add_argument("--export", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--stem")
    return _completed(parser.parse_args(argv))


# uses-cert: stamp GOLD 46DA-E96C-4240-FCA9
def _completed(options):
    """Takes from the program what the command line did not name."""
    program = programs.PROGRAMS[options.program]
    options.export = options.export or HERE / program.export
    options.output = options.output or HERE / program.image
    options.stem = options.stem or program.stem
    return options


# uses-cert: stamp GOLD 2383-6246-2428-4328
def main(argv=None):
    """Writes the image; returns 1, writing nothing, on a bad export."""
    options = _arguments(argv)
    try:
        image = build_image(
            export_reader.read_export(options.export, options.stem))
        options.output.write_bytes(image)
    except (export_reader.ExportError, OSError, UnicodeError) as error:
        print(f"make_dsp_image: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
