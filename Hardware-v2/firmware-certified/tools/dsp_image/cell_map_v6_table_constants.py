# uses-cert: stamp-file GOLD 8E83-FCEA-D4B1-B24F
"""Cells of the main map of program v6 and its banks of biquad stages.
Values only, no function."""

from typing import NamedTuple

import cell_map_constants as cells

DEFAULT_OUTPUT = (
    "../../components/dsp_core/include/dsp/cell_map_v6_constants.hpp")

# Cells of v5.1 that v6 no longer has.
REMOVED_CELLS = ("SOURCE_SELECT_INDEX",)

CELLS = tuple(
    entry for entry in cells.CELLS if entry[0] not in REMOVED_CELLS)


# uses-cert: stamp GOLD 2867-862F-DFA4-1CF7
class Bank(NamedTuple):
    """Biquad stages of one block: export name, C++ name, stages, what."""

    block: str
    name: str
    stages: int
    doc: str


BANKS = (
    Bank("EQ_A", "EqA", 10, "equalizer bank A"),
    Bank("EQ_B", "EqB", 10, "equalizer bank B"),
    Bank("SUBSONIC", "Subsonic", 2, "the subsonic high pass"),
    Bank("OUTEQ_BT", "OutEqBluetooth", 8, "the Bluetooth output EQ"),
    Bank("OUTEQ_ESP", "OutEqEsp32", 4, "the ESP32 output EQ"),
    Bank("OUTEQ_TOS", "OutEqToslink", 4, "the TOSLINK output EQ"),
)

WORDS_TEMPLATE = """
/// Words of one stage (8.24), in the memory order of its cells.
using EqWords = std::array<std::int32_t, kEqCoefficientCount>;
"""

BANK_TEMPLATE = """
/// Biquad stages of {doc}.
constexpr std::size_t k{name}StageCount = {stages};

/// First cell of each stage of {doc}.
constexpr std::array<std::uint16_t, k{name}StageCount>
    k{name}Base{{
        {bases},
}};

/// Words the program ships with in {doc}.
constexpr std::array<EqWords, k{name}StageCount>
    k{name}Defaults{{{{
{rows}}}}};
"""
