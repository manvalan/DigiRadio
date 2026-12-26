# uses-cert: stamp-file GOLD A4C7-FDFD-EA5D-7565
"""The DSP programs the tools know, and where each one is read from and
written to. Values only, no function."""

from typing import NamedTuple

import image_constants as const


# uses-cert: stamp GOLD 6CB0-ECCE-06B4-A2FA
class Program(NamedTuple):
    """The files of one program, relative to the folder of the tools."""

    export: str
    stem: str
    image: str


DEFAULT_PROGRAM = "v5_1"

PROGRAMS = {
    DEFAULT_PROGRAM: Program(
        export=const.DEFAULT_EXPORT,
        stem=const.EXPORT_STEM,
        image=const.DEFAULT_OUTPUT),
    "v6": Program(
        export="../../../dsp/v6/export",
        stem="DigiRadio_ADAU1452_v6_ADAU145xSchematic_0",
        image="../../components/dsp_core/data/dsp_program_v6.bin"),
}
