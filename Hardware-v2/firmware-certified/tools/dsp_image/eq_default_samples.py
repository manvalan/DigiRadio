# uses-cert: stamp-file GOLD 5541-4C47-BA00-4BCC
"""A synthetic PARAM header and what it must give, for the equalizer default
tests. Values only, no function.

The stages were designed with the RBJ formulas at 48 kHz: a high pass at
50 Hz with Q 1, then peaks at 250/500/1000/2000/4000 Hz."""

# Words of each stage, in the order B0 B1 B2 A1 A2.
STAGES = (
    ("00FF2989", "FE01ACEE", "00FF2989", "01FE51AC", "FF01AB88"),
    ("0100B8CD", "FE03C5A0", "00FBC746", "01FC3A60", "FF037FED"),
    ("00FD33EF", "FE1435C8", "00EFA46C", "01EBCA38", "FF1327A5"),
    ("01158D5C", "FE2F51BC", "00BF2365", "01D0AE44", "FF2B4F3F"),
    ("00F54E65", "FE3ADCA2", "00DFD120", "01C5235E", "FF2AE07B"),
    ("010C13F7", "FE9563A8", "0096A0F9", "016A9C58", "FF5D4B10"),
)

# (centre in Hz, Q) of the high pass, then (centre, Q, gain in dB).
HIGH_PASS = (50, 1)
PEAKS = ((250, 2, 3), (500, 1, -3), (1000, 0.5, 6), (2000, 2, -6),
         (4000, 1, 2))

SPREAD_CELLS = ("STEREOSPREAD_SPREADLEVEL", "STEREOSPREAD_ALPHASPREAD")
SPREAD_WORD = "001018C9"
ZERO_WORD = "00000000"

TABLE_CELLS = ("BASSBOOST_L_TABLE", "BASSBOOST_R_TABLE")
TABLE_WORDS = 3
BOOST_WORD = "00817DBA"
UNITY_WORD = "01000000"

# A stage that is not there, and one that is no longer the asked filter.
MISSING_STAGE = ("MOD_EQ_STAGE3_B1_FIXPT", "MOD_EQ_STAGE3_B9_FIXPT")
FLAT_PEAK = ("FE1435C8", "00000000")
NOT_A_HIGH_PASS = ("FE01ACEE", "FD000000")

STAMP_LINE = "// uses-cert: stamp-file GOLD 0000\n"
