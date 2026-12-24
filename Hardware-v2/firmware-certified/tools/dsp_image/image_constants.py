# uses-cert: stamp-file GOLD F05B-8232-D31E-35EB
"""Values of the DSP program image converter. Values only, no function."""

MAGIC = b"ADSP"
VERSION = 1
KIND_WRITE = 1
KIND_DELAY = 2

BYTE_ORDER = "big"
U16_BYTES = 2
KIND_BYTES = 1
U16_MAX = 0xFFFF
HEX_BASE = 16

# A delay step is written by the export at this address with this many bytes.
DELAY_ADDRESS = 0
DELAY_BYTES = 2

EXPORT_STEM = "DigiRadio_ADAU1452_v5_1_ADAU145xSchematic_0"
HEADER_SUFFIX = ".h"
TX_SUFFIX = "_TxBuffer.dat"
NUM_BYTES_SUFFIX = "_NumBytes.dat"

# Relative to the folder that holds the converter.
DEFAULT_EXPORT = "../../../dsp/v5_1/export"
DEFAULT_OUTPUT = "../../components/dsp_core/data/dsp_program_v5.bin"

# Calls of default_download in the export header, by record kind.
CALL_KINDS = {
    "SIGMA_WRITE_REGISTER_BLOCK": KIND_WRITE,
    "SIGMA_WRITE_DELAY": KIND_DELAY,
}

COMMENT_PATTERN = r"/\*.*?\*/"
BYTE_PATTERN = r"0x[0-9A-Fa-f]{2}"
COUNT_PATTERN = r"[0-9]+"
DEFINE_PATTERN = r"^#define\s+(\w+)\s+([0-9]+)\s*$"
ARRAY_PATTERN = r"ADI_REG_TYPE\s+(\w+)\[\w+\]\s*=\s*\{(.*?)\};"
DOWNLOAD_PATTERN = r"void default_download_\w+\(\)\s*\{(.*?)\}"
CALL_PATTERN = r"(\w+)\(\s*\w+\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*\)"
