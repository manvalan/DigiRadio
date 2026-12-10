# DigiRadio v2 (batch 2)

Hardware files for the second DigiRadio board. The first board lives on the
[`v1`](https://github.com/manvalan/DigiRadio/tree/v1) branch.

The v2 board adds an ADAU1452 DSP. The KiCad project is in [`kicad/`](kicad/) and the
firmware for this board in [`firmware/`](firmware/). The DSP audio chain (SigmaStudio+
project and its description) is in [`dsp/`](dsp/).

Planned layout, matching `Hardware/`:

| Folder | Contents |
|---|---|
| `kicad/` | KiCad project (`.kicad_pro`, `.kicad_sch`, `.kicad_pcb`, `.kicad_dru`) |
| `firmware/` | Firmware for the v2 board |
| `dsp/` | ADAU1452 SigmaStudio+ project and DSP chain description |
| `schematics/` | Exported schematic PDF, netlist, 3D STEP |
| `gerber/` | Fabrication outputs |
| `bom/` | Bill of materials |
| `pick-and-place/` | Assembly positions |
| `3D/` | Renders |
| `DATASHEET/` | Datasheets for parts new to v2 |
