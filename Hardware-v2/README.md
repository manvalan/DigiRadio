# DigiRadio v2: firmware and DSP

The v2 board files (KiCad project, schematic PDF, 3D model, BOM, case)
moved to [`../Hardware/final/v2/`](../Hardware/final/v2/). The board in
design is in [`../Hardware/experimental/v2/`](../Hardware/experimental/v2/).

This folder keeps what the build and the open pull requests still use
here; it moves in a later step:

| Folder | Contents |
|---|---|
| `firmware/` | First v2 firmware port (uses `../../Software`) |
| `firmware-tools/` | Helper tools for the v2 firmware |
| `dsp/` | ADAU1452 SigmaStudio+ project and DSP chain description |
