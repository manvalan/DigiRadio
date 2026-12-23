# uses-cert: stamp-file GOLD 7BFB-0DFF-ABA9-016A
"""A synthetic PARAM header and the lines it must give, for the cell map
tests. Values only, no function."""

PARAM_HEADER = """
#define MOD_SOURCE_SELECT_INDEX_ADDR           11
#define MOD_SOURCEMUTE_L_MUTE_ADDR                12
#define MOD_SOURCEMUTE_R_MUTE_ADDR                13
#define MOD_MASTERVOL_L_GAIN_ADDR                14
#define MOD_MASTERVOL_R_GAIN_ADDR                15
#define MOD_LOUDNESSLEVEL_DCVALUE_ADDR           16
#define MOD_MUTE_L_MUTE_ADDR                17
#define MOD_MUTE_R_MUTE_ADDR                18
#define MOD_BEEP_BEEPPRESSED_ADDR           19
"""

# Ten EQ stages of five consecutive cells each, B2 first, as in the export.
EQ_ORDER = ("B2", "B1", "B0", "A2", "A1")
EQ_DEFINE = "#define MOD_EQ_STAGE{stage}_{name}_"
EQ_CELL_LINES = (
    EQ_DEFINE + "ADDR {address}\n"
    + EQ_DEFINE + "FIXPT 0x{word:08X}\n"
    + EQ_DEFINE + "TYPE SIGMASTUDIOTYPE_8_24\n")
EQ_DEFINES = "".join(
    EQ_CELL_LINES.format(
        stage=stage, name=name, address=100 + 5 * stage + slot,
        word=0xFFFFFFF0 + slot)
    for stage in range(10)
    for slot, name in enumerate(EQ_ORDER))
PARAM_HEADER += EQ_DEFINES

EXPECTED_EQ_LINES = (
    "constexpr std::size_t kEqSlotB2 = 0;",
    "constexpr std::size_t kEqSlotB0 = 2;",
    "constexpr std::size_t kEqSlotA1 = 4;",
    "    100, 105, 110, 115, 120, 125, 130, 135, 140, 145,",
    "    {-16, -15, -14, -13, -12},",
)

# Damages of the EQ cells: a hole, a repeated address, a type that is not
# 8.24, a word that is not 32 bits and a missing word.
EQ_DAMAGES = (
    ("STAGE3_A1_ADDR 119\n", "STAGE3_A1_ADDR 130\n"),
    ("STAGE3_A1_ADDR 119\n", "STAGE3_A1_ADDR 118\n"),
    ("STAGE2_B0_TYPE SIGMASTUDIOTYPE_8_24",
     "STAGE2_B0_TYPE SIGMASTUDIOTYPE_5_23"),
    ("STAGE2_B0_FIXPT 0xFFFFFFF2", "STAGE2_B0_FIXPT 0x1FFFFFFF2"),
    ("MOD_EQ_STAGE9_A1_FIXPT", "MOD_EQ_STAGE9_A1_OTHER"),
)

# Two cells of one stage swapped: consecutive, but another order.
EQ_SWAP = (
    ("STAGE5_B2_ADDR 125\n", "STAGE5_B2_ADDR 126\n"),
    ("STAGE5_B1_ADDR 126\n", "STAGE5_B1_ADDR 125\n"),
)

EXPECTED_LINES = (
    "constexpr std::uint16_t kCellSourceSelectIndex = 11;",
    "constexpr std::uint16_t kCellSourceMuteLeft = 12;",
    "constexpr std::uint16_t kCellSourceMuteRight = 13;",
    "constexpr std::uint16_t kCellMasterVolLeft = 14;",
    "constexpr std::uint16_t kCellMasterVolRight = 15;",
    "constexpr std::uint16_t kCellLoudnessLevel = 16;",
    "constexpr std::uint16_t kCellOutputMuteLeft = 17;",
    "constexpr std::uint16_t kCellOutputMuteRight = 18;",
    "constexpr std::uint16_t kCellBeepPressed = 19;",
)

# A cell that goes missing, and one whose address leaves the 16-bit range.
MISSING_NAME = "MOD_MASTERVOL_R_GAIN_ADDR"
RENAMED = "MOD_MASTERVOL_R_OTHER_ADDR"
IN_RANGE = "_ADDR                18\n"
OUT_OF_RANGE = "_ADDR                65536\n"

STAMP_LINE = "// uses-cert: stamp-file GOLD 0000\n"
