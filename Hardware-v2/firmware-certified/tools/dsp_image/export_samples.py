# uses-cert: stamp-file GOLD 8FF6-FF5E-AB9B-5789
"""A tiny synthetic export and its expected image, for the converter tests.
Values only, no function."""

HEADER = """
#define A_SIZE 2
#define A_ADDR 61440
ADI_REG_TYPE A_Data[A_SIZE] = {
0x00, 0x60,
};
#define D_SIZE 2
#define D_ADDR 0
ADI_REG_TYPE D_Data[D_SIZE] = {
0x00, 0xFF,
};
void default_download_X()
{
    SIGMA_WRITE_REGISTER_BLOCK(DEV, A_ADDR , A_SIZE , A_Data);
    SIGMA_WRITE_DELAY(DEV, D_ADDR , D_SIZE , D_Data);
}
"""

TX_BUFFER = """0xF0, 0x00, /* (0) PLL */
0x00, 0x60,
0x00, 0x00, /* (1) Delay */
0x00, 0xFF,
"""

NUM_BYTES = "2,\n2,\n"

IMAGE = (b"ADSP\x01\x00\x02"
         b"\x01\xf0\x00\x00\x02\x00\x60"
         b"\x02\x00\x00\x00\x02\x00\xff")

# (file that is damaged, text to replace, replacement)
DAMAGES = (
    ("NumBytes", "2,\n2,", "2,\n4,"),
    ("NumBytes", "2,\n2,", "2,\nx,"),
    ("TxBuffer", "0x00, 0x60", "0x00, 0x61"),
    ("TxBuffer", "0x00, 0x60", "0x00, zz"),
    ("Header", "SIGMA_WRITE_DELAY", "SIGMA_WRITE_MYSTERY"),
    ("Header", "#define D_ADDR 0", "#define D_ADDR 1"),
    ("Header", "#define A_SIZE 2", "#define A_SIZE 1"),
    ("Header", "A_ADDR , A_SIZE", "B_ADDR , A_SIZE"),
    ("Header", "D_SIZE , D_Data", "D_SIZE , E_Data"),
    ("Header", "default_download_X", "other_download_X"),
)
