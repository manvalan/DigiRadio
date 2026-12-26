# uses-cert: stamp-file GOLD CA94-4114-6C40-506B
"""Cells of program v6 beyond those of the main map, one C++ header per
group. The entries have the shape of group_map_constants. Values only, no
function."""

import group_map_constants as groups

HEADER_FILE = "cell_map_v6_{group}_constants.hpp"

# Entries of v5.1 whose cells v6 no longer has, or says differently.
REPLACED = (
    "BassEnhancerSwitch", "BassEnhancerIntensity", "ChainSelect",
    "TestSelect")

SIDES = groups.SIDES
OUTPUTS = (("BT", "Bluetooth"), ("ESP", "Esp32"), ("TOS", "Toslink"))
# The Bluetooth output keeps the volume and mute cells of the main map.
LINE_OUTPUTS = (("ESP", "Esp32"), ("TOS", "Toslink"))
LIMITERS = (("BT", "Bluetooth"), ("LINE", "Esp32"), ("TOS", "Toslink"))
MIX_INPUTS = 6
CHIME_POINTS = 5
SPECTRUM = (31, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000)

DYNAMICS = tuple(
    entry for entry in groups.DYNAMICS if entry[1] not in REPLACED)

PATHS = tuple(
    entry for entry in groups.PATHS if entry[1] not in REPLACED
) + (
    (groups.WHOLE, "TestSelect",
     "0 programme, 1 tone, 2 pink noise, 3 sweep.",
     ("TEST_SELECT_INDEX",), 1),
)

METER_CELLS = groups.METER_CELLS + tuple(
    (groups.WORD, f"MeterOutToslink{side_word}",
     f"Level of OutToslink, {side_word}.",
     (f"METER_OUTTOS_{side}_VALUE",), 1)
    for side, side_word in SIDES)

INPUTS = tuple(
    (groups.WORD, f"{cpp}{word}{side_word}", f"{doc} {word}, {side_word}.",
     (f"{block}_{name}_{side}_{cell}",), 1)
    for cpp, block, cell, doc in (
        ("InVol", "INVOL", "GAIN", "Input volume of"),
        ("InMute", "INMUTE", "MUTE", "Input mute of"))
    for name, word in groups.TRIMS for side, side_word in SIDES
) + tuple(
    (groups.BLOCK, f"InputMix{side_word}",
     f"Mix of the six input channels into the bus, {side_word}.",
     tuple(f"INPUTMIX_{side}_VOL_00_{at:02}" for at in range(MIX_INPUTS)), 1)
    for side, side_word in SIDES
) + tuple(
    (groups.WORD, f"MixHeadroom{side_word}",
     f"Headroom of the mixed bus, {side_word}.",
     (f"MIXHEADROOM_{side}_GAIN",), 1)
    for side, side_word in SIDES
)

PROGRAM_BUS = tuple(
    (groups.WORD, f"EqFade{bank}{side_word}",
     f"Level of equalizer bank {bank}, {side_word}.",
     (f"EQFADE_{bank}_{side}_GAIN",), 1)
    for bank in ("A", "B") for side, side_word in SIDES
) + tuple(
    (groups.BLOCK, f"EqSum{side_word}",
     f"Sum of the banks A and B, {side_word}.",
     (f"EQSUM_{side}_VOL_00_00", f"EQSUM_{side}_VOL_00_01"), 1)
    for side, side_word in SIDES
) + tuple(
    (groups.WHOLE, f"Bypass{word}", f"0 leaves out the {word} section, 1 in.",
     (f"BYPASS_{word.upper()}_INDEX",), 1)
    for word in ("Bass", "Spread")
) + tuple(
    (groups.WORD, f"Bass{cpp}{side_word}", f"Bass {cpp}, {side_word}.",
     (f"BASS{cpp.upper()}_{side}_GAIN",), 1)
    for cpp in ("Pad", "Makeup") for side, side_word in SIDES
)

STRIPS = tuple(
    (groups.BLOCK, f"OutMatrix{word}",
     f"Output matrix of {word}: LL, LR, RL, RR.",
     tuple(f"OUTMATRIX_{name}_VOL_{cell}"
           for cell in ("00_00", "00_01", "01_00", "01_01")), 1)
    for name, word in OUTPUTS
) + tuple(
    (groups.WORD, f"{cpp}{word}{side_word}", f"{doc} {word}, {side_word}.",
     (f"{block}_{name}_{side}_{cell}",), 1)
    for cpp, block, cell, doc in (
        ("OutVol", "OUTVOL", "GAIN", "Output volume of"),
        ("OutMute", "OUTMUTE", "MUTE", "Output mute of"))
    for name, word in LINE_OUTPUTS for side, side_word in SIDES
) + tuple(
    (groups.WORD, f"LimiterThreshold{word}{side_word}",
     f"Limiter threshold of {word}, {side_word}.",
     (f"LIMITER_{name}_{side}_THRESHOLD",), 1)
    for name, word in LIMITERS for side, side_word in SIDES
)

GENERATORS = (
    (groups.WORD, "ChimeTrigger", "8.24: 1.0 rings the chime.",
     ("CHIMETRIGGER_DCVALUE",), 1),
    (groups.WORD, "ChimeStartFrequency", "First frequency of the chime.",
     ("CHIME_STARTFREQ",), 1),
    (groups.WORD, "ChimeLowestFrequency", "Lowest frequency of the chime.",
     ("CHIME_LOWESTFREQ",), 1),
    (groups.WHOLE, "ChimePoints", "Points of the chime curve.",
     ("CHIME_NUMBEROFPOINTS",), 1),
    (groups.WHOLE_TABLE, "ChimeTable", "Table of the chime curve.",
     ("CHIME_TABLE",), CHIME_POINTS),
    (groups.TABLE, "ChimeIncrements", "Frequency steps of the chime curve.",
     ("CHIME_FREQINCREMENT",), CHIME_POINTS),
) + tuple(
    (groups.WORD, f"TestSweep{cpp}", f"Test sweep, {cpp}.",
     (f"TESTSWEEP_{cpp.upper()}",), 1)
    for cpp in ("Increment1", "Increment2", "Step", "Slope", "IsOn")
)

WATCH_METERS = tuple(
    (groups.WORD, f"Meter{cpp}{word}{side_word}",
     f"{doc} of {word}, {side_word}.",
     (f"METER_{block}_{name}_{side}_VALUE",), 1)
    for cpp, block, doc in (
        ("Dc", "DC", "Steady offset"), ("Peak", "PEAK", "Held peak"))
    for name, word in OUTPUTS for side, side_word in SIDES
)

ANALYSIS_METERS = tuple(
    (groups.WORD, f"MeterLufs{side_word}",
     f"K-weighted level for loudness, {side_word}.",
     (f"METER_LUFS_{side}_VALUE",), 1)
    for side, side_word in SIDES
) + tuple(
    (groups.WORD, f"MeterSpectrum{hertz}",
     f"Level of the {hertz} Hz band of the spectrum.",
     (f"METER_SPEC_{hertz}_VALUE",), 1)
    for hertz in SPECTRUM
)

GROUPS = (
    ("dynamics", DYNAMICS),
    ("bass_boost", groups.BASS_BOOST),
    ("image", groups.IMAGE),
    ("paths", PATHS),
    (groups.CURVE_GROUP, groups.COMPRESSOR),
    ("meters", METER_CELLS),
    ("adaptive", groups.ADAPTIVE),
    ("inputs", INPUTS),
    ("program_bus", PROGRAM_BUS),
    ("strips", STRIPS),
    ("generators", GENERATORS),
    ("watch_meters", WATCH_METERS),
    ("spectrum", ANALYSIS_METERS),
)
