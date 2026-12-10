#!/usr/bin/env python3
"""Turn a SigmaStudio+ "Export System Files" folder into what the v2 firmware embeds.

  adau1452_program.bin  RAM download, DRAD format (core::parseDspProgramBlob)
  adau1452_cells.inc    parameter addresses and compiled values, from *_PARAM.h

Usage:
  tools/sigma_export.py EXPORT_DIR [-o dsp]

Rerun after every compilation: SigmaStudio+ moves the addresses each time.
"""

from __future__ import annotations

import argparse
import re
import struct
import sys
import zlib
from pathlib import Path

MAGIC = b"DRAD"
VERSION = 1
EQ_BANDS = 10
ADAPTIVE_STAGES = 4
BASS_TABLE_POINTS = 40
# Cell order the driver writes in one safeload; the addresses must be contiguous.
EQ_ORDER = ["B2", "B1", "B0", "A2", "A1"]
BASS_ORDER = ["FILTERB0", "FILTERB2", "FILTERB1", "FILTERA2", "FILTERA1"]
# core::AudioLevels order; "bluetooth" there means the ESP32 input, as on v1,
# and the output is the one that goes to the BT1058.
METERS = ["RADIO_L", "RADIO_R", "ESP32_L", "ESP32_R", "OUTBT_L", "OUTBT_R"]
# Every meter, in adau1452::VuLevels order.
VU = ["RADIO_L", "RADIO_R", "BT_L", "BT_R", "ESP32_L", "ESP32_R",
      "OUTBT_L", "OUTBT_R", "OUTLINE_L", "OUTLINE_R"]
BANDS = ["60", "200", "800", "3000", "10000"]
TRIMS = ["RADIO_L", "RADIO_R", "BT_L", "BT_R", "ESP32_L", "ESP32_R"]
# NxM mixer cells are VOL_<output>_<input>.
MATRIX = ["VOL_00_00", "VOL_00_01", "VOL_01_00", "VOL_01_01"]


def one_file(export: Path, pattern: str) -> Path:
    found = sorted(export.glob(pattern))
    if len(found) != 1:
        raise ValueError(f"expected one {pattern}, found {len(found)}")
    return found[0]


def read_writes(export: Path) -> list[tuple[int, bytes]]:
    """TxBuffer holds each transaction as address + data, NumBytes its data length.

    Steps named "... Delay" are not writes: the driver waits after the
    registers that need it (Adau1452Driver::download), so they are dropped.
    """
    raw = one_file(export, "*_TxBuffer.dat").read_text()
    names = re.findall(r"/\*\s*\(\d+\)\s*(.*?)\s*\*/", raw)
    tx = bytes(int(x, 16) for x in
               re.findall(r"0x[0-9a-fA-F]{1,2}", re.sub(r"/\*.*?\*/", "", raw)))
    counts = [int(x) for x in
              re.findall(r"\d+", one_file(export, "*_NumBytes.dat").read_text())]
    if len(names) != len(counts) or sum(counts) + 2 * len(counts) != len(tx):
        raise ValueError("TxBuffer and NumBytes do not match")
    writes, at = [], 0
    for name, count in zip(names, counts):
        address = (tx[at] << 8) | tx[at + 1]
        if "delay" not in name.lower():
            writes.append((address, tx[at + 2:at + 2 + count]))
        at += 2 + count
    return writes


def pack(writes: list[tuple[int, bytes]]) -> bytes:
    payload = bytearray()
    for address, data in writes:
        payload += struct.pack("<HH", address, len(data)) + data
    header = MAGIC + struct.pack("<HHI", VERSION, len(writes),
                                 zlib.crc32(payload) & 0xFFFFFFFF)
    return header + bytes(payload)


class Params:
    def __init__(self, header: Path) -> None:
        text = header.read_text()
        self.addr = {m: int(v, 0) for m, v in
                     re.findall(r"#define\s+(\w+)_ADDR\s+(\d+)\b", text)}
        self.fix = dict(re.findall(r"#define\s+(\w+)_FIXPT\s+0x([0-9a-fA-F]+)", text))

    def contiguous(self, names: list[str]) -> int:
        first = self.addr[names[0]]
        for offset, name in enumerate(names):
            if self.addr[name] != first + offset:
                raise ValueError(f"{name} is not at {first + offset}: the "
                                 "block's cell order changed, fix the driver")
        return first

    def word(self, name: str) -> int:
        return int(self.fix[name], 16)

    def table(self, name: str, points: int) -> list[int]:
        digits = self.fix[name]
        if len(digits) != points * 8:
            raise ValueError(f"{name} is not {points} words")
        return [int(digits[i:i + 8], 16) for i in range(0, len(digits), 8)]


def scalar(name: str, value: int) -> str:
    return f"inline constexpr std::uint16_t {name} = 0x{value:04X}U;"


def word(name: str, value: int) -> str:
    return f"inline constexpr std::uint32_t {name} = 0x{value:08X}U;"


def array(kind: str, name: str, values: list[int], digits: int) -> str:
    items = ", ".join(f"0x{v:0{digits}X}U" for v in values)
    return f"inline constexpr std::array<{kind}, {len(values)}> {name} = {{{items}}};"


def bass_values(p: Params, ch: str) -> tuple[list[int], list[int]]:
    filt = [p.word(f"MOD_BASSBOOST_{ch}_{c}") for c in BASS_ORDER]
    return filt, p.table(f"MOD_BASSBOOST_{ch}_TABLE", BASS_TABLE_POINTS)


def pair(p: Params, block: str, cell: str) -> list[int]:
    return [p.addr[f"MOD_{block}_{ch}_{cell}"] for ch in "LR"]


def nested(kind: str, name: str, rows: list[list[int]], digits: int) -> str:
    inner = ", ".join("{" + ", ".join(f"0x{v:0{digits}X}U" for v in row) + "}"
                      for row in rows)
    return (f"inline constexpr std::array<std::array<{kind}, {len(rows[0])}>, "
            f"{len(rows)}> {name} = {{{{{inner}}}}};")


def cells_inc(p: Params) -> str:
    eq = [p.contiguous([f"MOD_EQ_STAGE{b}_{c}" for c in EQ_ORDER])
          for b in range(EQ_BANDS)]
    adaptive = [p.contiguous([f"MOD_ADAPTIVEEQ_STAGE{b}_{c}" for c in EQ_ORDER])
                for b in range(ADAPTIVE_STAGES)]
    bass = [p.contiguous([f"MOD_BASSBOOST_{ch}_{c}" for c in BASS_ORDER])
            for ch in "LR"]
    curves = [bass_values(p, ch) for ch in "LR"]
    matrix = p.contiguous([f"MOD_STEREOMATRIX_{c}" for c in MATRIX])
    duckmix = [p.contiguous([f"MOD_DUCKMIX_{ch}_{c}" for c in MATRIX[:2]])
               for ch in "LR"]
    lines = [
        "// Generated by tools/sigma_export.py. Do not edit.",
        scalar("kSourceSelect", p.addr["MOD_SOURCE_SELECT_INDEX"]),
        array("std::uint16_t", "kSourceMute", pair(p, "SOURCEMUTE", "MUTE"), 4),
        array("std::uint16_t", "kTrim",
              [p.addr[f"MOD_TRIM_{t}_GAIN"] for t in TRIMS], 4),
        scalar("kMasterLeft", p.addr["MOD_MASTERVOL_L_GAIN"]),
        scalar("kMasterRight", p.addr["MOD_MASTERVOL_R_GAIN"]),
        array("std::uint16_t", "kMute", pair(p, "MUTE", "MUTE"), 4),
        scalar("kLoudnessLevel", p.addr["MOD_LOUDNESSLEVEL_DCVALUE"]),
        scalar("kBeepEnable", p.addr["MOD_BEEP_BEEPPRESSED"]),
        scalar("kSpreadLevel", p.addr["MOD_STEREOSPREAD_SPREADLEVEL"]),
        scalar("kAlphaSpread", p.addr["MOD_STEREOSPREAD_ALPHASPREAD"]),
        word("kSpreadLevelValue", p.word("MOD_STEREOSPREAD_SPREADLEVEL")),
        word("kAlphaSpreadValue", p.word("MOD_STEREOSPREAD_ALPHASPREAD")),
        array("std::uint16_t", "kEqBand", eq, 4),
        array("std::uint16_t", "kAdaptiveEq", adaptive, 4),
        array("std::uint16_t", "kLevel",
              [p.addr[f"MOD_METER_{m}_VALUE"] for m in METERS], 4),
        array("std::uint16_t", "kVu",
              [p.addr[f"MOD_METER_{m}_VALUE"] for m in VU], 4),
        array("std::uint16_t", "kBand",
              [p.addr[f"MOD_METER_BAND_{b}_VALUE"] for b in BANDS], 4),
        array("std::uint16_t", "kBassFilter", bass, 4),
        array("std::uint16_t", "kBassTable",
              [p.addr[f"MOD_BASSBOOST_{ch}_TABLE"] for ch in "LR"], 4),
        nested("std::uint32_t", "kBassFilterValues", [c[0] for c in curves], 8),
        nested("std::uint32_t", "kBassTableValues", [c[1] for c in curves], 8),
        scalar("kBassEnhancerBypass", p.addr["MOD_BASSENHANCER_BYPASS_ON"]),
        scalar("kBassEnhancerIntensity", p.addr["MOD_BASSENHANCER_INTENSITY"]),
        word("kBassEnhancerIntensityValue", p.word("MOD_BASSENHANCER_INTENSITY")),
        scalar("kAutoLevelMaxGain", p.addr["MOD_AUTOLEVEL_MAX_GAIN_DB"]),
        word("kAutoLevelMaxGainValue", p.word("MOD_AUTOLEVEL_MAX_GAIN_DB")),
        scalar("kStereoMatrix", matrix),
        array("std::uint16_t", "kDuck", pair(p, "DUCK", "GAIN"), 4),
        array("std::uint16_t", "kDuckMix", duckmix, 4),
        scalar("kTestSelect", p.addr["MOD_TEST_SELECT_INDEX"]),
        scalar("kTestToneGain", p.addr["MOD_TESTTONE_GAIN_CHANNEL0"]),
        scalar("kTestNoiseEnable", p.addr["MOD_TESTNOISE_WHITENOISE_ENABLED"]),
        array("std::uint16_t", "kToslinkDelay",
              pair(p, "TOSLINKDELAY", "DELAY"), 4),
    ]
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("export", type=Path)
    parser.add_argument("--name", default="adau1452_program.bin")
    parser.add_argument("--no-cells", action="store_true",
                        help="only the program, as for the EEPROM writer")
    parser.add_argument("-o", "--out", type=Path, default=Path("dsp"))
    args = parser.parse_args()

    writes = read_writes(args.export)
    blob = pack(writes)
    (args.out / args.name).write_bytes(blob)
    print(f"{args.name}: {len(writes)} writes, {len(blob)} bytes")

    if not args.no_cells:
        inc = cells_inc(Params(one_file(args.export, "*_PARAM.h")))
        (args.out / "adau1452_cells.inc").write_text(inc)
        print("adau1452_cells.inc written")
    return 0


if __name__ == "__main__":
    sys.exit(main())
