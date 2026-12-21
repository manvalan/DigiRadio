# uses-cert: stamp-file GOLD 2E53-3123-3FB9-4DF9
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
"""

EXPECTED_LINES = (
    "constexpr std::uint16_t kCellSourceSelectIndex = 11;",
    "constexpr std::uint16_t kCellSourceMuteLeft = 12;",
    "constexpr std::uint16_t kCellSourceMuteRight = 13;",
    "constexpr std::uint16_t kCellMasterVolLeft = 14;",
    "constexpr std::uint16_t kCellMasterVolRight = 15;",
    "constexpr std::uint16_t kCellLoudnessLevel = 16;",
    "constexpr std::uint16_t kCellOutputMuteLeft = 17;",
    "constexpr std::uint16_t kCellOutputMuteRight = 18;",
)

# A cell that goes missing, and one whose address leaves the 16-bit range.
MISSING_NAME = "MOD_MASTERVOL_R_GAIN_ADDR"
RENAMED = "MOD_MASTERVOL_R_OTHER_ADDR"
IN_RANGE = "_ADDR                18\n"
OUT_OF_RANGE = "_ADDR                65536\n"

STAMP_LINE = "// uses-cert: stamp-file GOLD 0000\n"
