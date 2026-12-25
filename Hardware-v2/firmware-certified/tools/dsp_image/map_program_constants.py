# uses-cert: stamp-file GOLD 4CC0-2D6D-92D4-5410
"""What the cell maps of each DSP program hold: the names listed here must
all exist in its export. Values only, no function."""

from typing import NamedTuple

import cell_map_constants as cells
import cell_map_v6_table_constants as cells_v6
import group_map_constants as groups
import group_map_v6_constants as groups_v6
import program_constants as programs


# uses-cert: stamp GOLD 40AA-FE5A-45C9-D8A7
class CellProgram(NamedTuple):
    """The cell maps of one program. Without banks the main map holds the
    single equalizer of the block EQ."""

    release: str
    namespace: str
    cell_map: str
    group_file: str
    cells: tuple
    banks: tuple
    groups: tuple


CELL_PROGRAMS = {
    programs.DEFAULT_PROGRAM: CellProgram(
        release="v5", namespace="dsp",
        cell_map=cells.DEFAULT_OUTPUT, group_file=groups.HEADER_FILE,
        cells=cells.CELLS, banks=(), groups=groups.GROUPS),
    "v6": CellProgram(
        release="v6", namespace="dsp::v6",
        cell_map=cells_v6.DEFAULT_OUTPUT, group_file=groups_v6.HEADER_FILE,
        cells=cells_v6.CELLS, banks=cells_v6.BANKS, groups=groups_v6.GROUPS),
}
