# DSP outputs linked into the firmware

These files come from SigmaStudio+ and are picked up at build time. Each one is
optional: the firmware builds and boots without them and says what is missing.
The Si4684 images never go in this repo: they are proprietary and stay local.

The audio program is the **v5 chain** in [`../../dsp`](../../dsp) (project, exports,
self boot image; branch `claude/adau1452-dsp-chain` until it is merged).
`sigmastudio/program/` is the earlier program, kept for reference only; the EEPROM
writer project is still in `sigmastudio/eeprom_writer/`.

Regenerate after a recompile, from `Hardware-v2/firmware`:

```bash
python3 tools/sigma_export.py ../dsp/export -o dsp
```

```bash
cp ../dsp/selfboot/adau1452_selfboot_v5.bin dsp/adau1452_selfboot.bin
```

```bash
python3 tools/sigma_export.py dsp/sigmastudio/eeprom_writer/export --no-cells --name adau1452_eeprom_writer.bin -o dsp
```

| File | Made with | Used for |
|---|---|---|
| `adau1452_program.bin` | `tools/sigma_export.py` on Export System Files | RAM download over SPI when the EEPROM is blank or self boot panics |
| `adau1452_cells.inc` | `tools/sigma_export.py` | Parameter addresses. Without it, no audio setting can be applied |
| `adau1452_selfboot.bin` | `../dsp/selfboot/adau1452_selfboot_v5.bin` (SHA-256 `37d79cf6…a008d9f`, 15360 bytes), captured from SigmaStudio+ writing to a fake TCP target; raw bytes from address 0 | Written to the 25AA1024 at first boot through the writer program. Never read by a real chip; if it fails to boot, the SPI download takes over |
| `adau1452_eeprom_writer.bin` | `tools/sigma_export.py --no-cells --name ...` on the writer project | Program that lets the ESP32 reach the 25AA1024 |
| `adau1452_eeprom_writer_cells.inc` | By hand from its `_PARAM.h` | `kCellSs`, `kCellMosi`, `kCellSclk`, `kCellMiso` |

## Writer program

The ESP32 cannot drive the DSP's master SPI pins through registers. The data
sheet says an MPx output carries what the DSP program sends it, updated once per
sample. So the writer is a SigmaStudio+ project (MP0-MP2 outputs fed from DC cells, MP3
input copied to a readable cell, at 48 kHz). It compiles but has not been tested.
Its cells are 8.24: high is 0x01000000.

## Self boot image

Regenerate it whenever the program is recompiled, or the EEPROM keeps the old one:
see `../../dsp/selfboot/`. The firmware rewrites the EEPROM by itself when the image
in the app changes (it keeps the CRC of the last one written in NVS).

## Program contract (v5)

- Source mux: 0 radio, 1 BT1058, 2 beep, 3 ESP32. `core::ActiveSource::Bluetooth`
  means the ESP32 stream, as on v1, so it maps to 3. Nothing selects input 1 yet:
  with it the audio would go back to the BT1058 through OUT0. A switch is
  `SOURCEMUTE` to 0, wait 40 ms, index, `SOURCEMUTE` to 1.
- EQ: ten stages. Stage 0 is the fixed high-pass the firmware does not touch;
  stages 1-5 follow `core::EqProfile`, as on v1; stages 6-9 are the extra bands of
  `/api/dsp/features`. Cell order per stage is b2 b1 b0 a2 a1.
- Bass boost: L and R have their own cells and compiled curves.
- `tools/sigma_export.py` stops if a block's cells are no longer contiguous in the
  order the driver writes them (EQ, adaptive EQ, bass boost, stereo matrix, duck mix).
