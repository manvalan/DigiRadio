# uses-cert: stamp-file GOLD D2E0-EFDD-5447-4CFB
"""A synthetic export for the group map tests, and the ways it is damaged.
Values only, no function."""

# One cell of the synthetic export.
CELL_LINES = (
    "#define MOD_{name}_ADDR {address}\n"
    "#define MOD_{name}_FIXPT 0x{digits}\n"
    "#define MOD_{name}_TYPE {type}\n")
WORD_DIGITS = "00000001"
FIRST_ADDRESS = 100

# A builder whose V1_TABLE holds 32 points, and one that holds one less.
SCRIPT = ("V1_TABLE = [x / 2**23 for x in (\n"
          + "    0x800000,\n" * 32 + ")]\n")
SHORT_SCRIPT = SCRIPT.replace("    0x800000,\n", "", 1)

# (what goes wrong, text of the export to replace, replacement, message)
DAMAGES = (
    ("missing", "MOD_TRIM_BT_L_GAIN_ADDR", "MOD_TRIM_BT_L_OTHER",
     "does not define"),
    ("type", "MOD_TOSLINKDELAY_L_DELAY_TYPE SIGMASTUDIOTYPE_INTEGER",
     "MOD_TOSLINKDELAY_L_DELAY_TYPE SIGMASTUDIOTYPE_8_24", "not of"),
    ("short", "MOD_BASSBOOST_L_TABLE_FIXPT 0x00000001",
     "MOD_BASSBOOST_L_TABLE_FIXPT 0x", "does not hold"),
    ("address", "MOD_AUTOLEVEL_MAX_GAIN_DB_ADDR ",
     "MOD_AUTOLEVEL_MAX_GAIN_DB_ADDR 7000", "16-bit"),
)

# A cell of a block moved away from its neighbours.
BLOCK_CELL = "STEREOMATRIX_VOL_01_01"
FAR_ADDRESS = 9999

# The most lines a generated header may have.
MAX_HEADER_LINES = 300

# A compressor table line the header must hold.
CURVE_HEAD = "constexpr std::array<ParamWord, 54> kCompressorCurveV1{"
