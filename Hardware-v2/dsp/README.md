# DigiRadio v2: ADAU1452 DSP chain

SigmaStudio+ 3.4 project for the ADAU1452 (U13) on the v2 board. It follows the
ADAU1701 program of v1 (`DigiRadioFinale-v2`) and adds what the larger DSP allows.

**Status:** compiles with 0 errors and 2 warnings (see below). 1659 instructions,
2223 of 8192 words of program memory (27%), DM0 1364 and DM1 15107 of 20480 words.
It has never run on a board: every block still has to be tried and listened to on
the prototype.

![DSP chain](dsp-chain.png)

Green names in the diagram are the parameter cells the firmware writes, with the
`MOD_` prefix, in [`export/*_PARAM.h`](export/). Addresses change at every compile.

## Files

| Path | Contents |
|---|---|
| `DigiRadio_ADAU1452_v5.ssprj` | The project; opens in SigmaStudio+ 3.4. |
| `build_digiradio_adau1452_v5.py` | Rebuilds and compiles the project from scratch through the SigmaStudio+ scripting server (port 9090). |
| `export/` | Export System Files: load sequence (`*_TxBuffer.dat`, `*_NumBytes.dat`, `*Schematic_0.h`) and cell addresses (`*_PARAM.h`). |
| `DigiRadio_ADAU1452_v5/` | Compiler output (`Program.bin`, `DMem0.dat`, `DMem1.dat`, log). |
| `firmware/` | Example ESP32 code for the adaptive sound. Not compiled, not tried on a board. |
| `dsp-chain.png`, `dsp-chain.svg` | The diagram above (labels in Italian). |

To rebuild: open SigmaStudio+ 3.4 with scripting enabled, `pip install thrift`, put
`Examples/ScriptingClient/Python` from the SigmaStudio+ install on `PYTHONPATH`, then
`python build_digiradio_adau1452_v5.py --ip <radio IP> --compile`. On Windows with an
Italian locale, numbers are passed as strings with a dot (see the comment in `setp`).

## Hardware connections

Checked pad by pad against `kicad/digiradio-batch2.kicad_pcb`.

| DSP port | Pins | Connected to | Clock |
|---|---|---|---|
| SDATA_IN0 | 57, 58, 59 | Si4684 DOUT | master, DSP drives DCLK and DFS |
| SDATA_IN1 | 60, 61, 62 | BT1058 I2S_OUT | slave of its own pins, driven by OUT0 |
| SDATA_IN2 | 65, 66, 67 | ESP32 GPIO48 | slave of its own pins, driven by OUT1 |
| SDATA_OUT0 | 39, 40, 41 | BT1058 I2S_IN | master |
| SDATA_OUT1 | 42, 43, 44 | ESP32 GPIO42 (BCLK GPIO46, WS GPIO47) | master |
| SPDIFOUT | 5 | TOSLINK J5 | internal |

48 kHz, I2S, 32-bit slots, 24-bit data, BCLK 64 fs. The DSP generates every clock;
Si4684, BT1058 and ESP32 run as slaves. IN1 and IN2 must stay slave: their BCLK and
LRCLK pins share a net with OUT0 and OUT1, so as masters two outputs would drive the
same wire. The bare chip defaults them to master; the project sets
0xF204 = 0x2400 and 0xF208 = 0x4800. IN3, OUT2, OUT3, the S/PDIF receiver, the
auxiliary ADC and PDM are powered down.

SigmaStudio+ talks to the board through the ESP32 over TCP port 8086 (block
`ESP32_Bridge`, default IP 192.168.4.1: set the radio's address). The firmware bridge
for the ESP32-S31 still has to be written. The chip sits inside the
EVAL-ADAU1452MINIZ platform block because the scripting API fails to wire the bare
chip's SPI slave port; the register defaults are identical.

## Signal chain

### Inputs
- DC blocking, then a per-source level trim (`TRIM_RADIO_*`, `TRIM_BT_*`,
  `TRIM_ESP32_*`, linear, 1.0 = 0 dB) so DAB, Bluetooth and web radio match.
- One level meter per channel (`METER_RADIO_*`, `METER_BT_*`, `METER_ESP32_*`).
- Beep, 440 Hz, through a +8 dB splitter.

### Selection
- `SOURCE_SELECT_INDEX`: 0 radio, 1 Bluetooth, 2 beep (as in v1), 3 ESP32.
- `SOURCEMUTE_*`: mute with hardware slew. Switch with mute, index, unmute to avoid clicks.

### Dynamics
- Automatic volume control `AUTOLEVEL_*`: output −18 dB, +12/−18 dB range,
  B-weighted side chain.
- Four-band RMS compressor `COMPRESSOR4B_*` (crossovers 150 Hz, 1.5 kHz, 6 kHz).
  Every band uses the v1 compressor curve: about +2 dB below −50 dB, +1.2 dB up to
  −18 dB, then roughly 3:1 (−12 dB at +3 dB in).
- Make-up gain +2 dB (`MAKEUP_*`), as v1.

### Equalisation
- `EQ`: ten double-precision biquads. Stages 0-5 hold the v1 `Param EQ1`
  coefficients (20 Hz high-pass plus corrections within ±1 dB); stages 6-9 are flat
  and free. Presets are written as direct coefficients with the v1 sign convention:
  `y = b0·x + b1·x1 + b2·x2 + a1·y1 + a2·y2`.
- `ADAPTIVEEQ`: four more biquads for the adaptive sound, flat unless the feature
  is on.

### Bass and stereo image
- Super Bass `BASSENHANCER_*`: crossover 500 Hz, intensity 1.3.
  `BASSENHANCER_BYPASS_ON` = 0 on (default), 1 off.
- Phat Stereo spread `STEREOSPREAD_*`; `STEREOSPREAD_SPREADLEVEL` sets the width.
- Dynamic Bass Boost, separate for L and R (`BASSBOOST_*`): 60 Hz, +5.9 dB,
  thresholds −25/−18 dB.

### Extra features
- Balance and mono, `STEREOMATRIX_VOL_*` (linear 2x2): stereo 1,0,0,1; mono 0.5
  everywhere; balance scales one side.
- Ducking: `DUCK_*` lowers the programme with a ramp and `DUCKMIX_*` adds the beep on
  top instead of replacing the source.
- Speaker test: `TEST_SELECT_INDEX` 0 programme, 1 sine tone (`TESTTONE_*`, 1 kHz,
  −20 dB), 2 pink noise (`TESTNOISE_WHITENOISE_ENABLED`, white noise through a
  −3 dB/octave filter, `PINKLEVEL_GAIN`). Both sources are off by default.
- Fading alarm and sleep timer, night mode, stereo width and VU meters are handled
  by the firmware with the cells above.

### Outputs
- Bluetooth (OUT0 ch 0/1): loudness tied to volume (`LOUDNESS_*`; write the linear
  volume to `LOUDNESSLEVEL_DCVALUE`), volume with hardware slew (`MASTERVOL_*`,
  default −6 dB), mute with slew (`MUTE_*`), limiter −1 dB (`LIMITER_BT_*`), meter
  `METER_OUTBT_*`.
- Line, fixed level: limiter −1 dB (`LIMITER_LINE_*`) to the ESP32 (OUT1 ch 16/17)
  and to TOSLINK, meter `METER_OUTLINE_*`. TOSLINK has a delay of up to 150 ms
  (`TOSLINKDELAY_*_DELAY`, in samples, 48 per ms, maximum 7200) to line up with a TV
  or soundbar.

## Adaptive sound

An optional feature, off by default.

1. **DSP, analysis:** `AnalyzerSum` averages L and R after the selector; five RBJ
   band-pass filters (Q 1.4) at 60, 200, 800, 3000 and 10000 Hz each feed a level
   meter, `METER_BAND_<f>_VALUE`.
2. **ESP32, decision** ([`firmware/AdaptiveSound.cpp`](firmware/AdaptiveSound.cpp)):
   reads the bands every 100 ms. Speech is recognised by the 3-6 Hz modulation of
   the mid band and by little energy below 100 Hz and above 8 kHz relative to the
   mids; the decision is smoothed over about 3 s.
3. **DSP, correction:** the four `ADAPTIVEEQ` stages are a 100 Hz low shelf, a
   300 Hz peak, a 3 kHz peak and an 8 kHz high shelf. On speech: −3 dB bass,
   −2 dB at 300 Hz, +3 dB presence. On music: half of the gap to a gentle reference
   (bass 3 dB above the mids, highs 8 dB below). Each gain is limited to ±6 dB,
   scaled by a user strength (0-1) and moves at most 1.5 dB/s. It also suggests
   turning Super Bass off and allowing more auto-volume gain on speech.

Switched off, the adaptive EQ ramps back to flat at the same rate. Presets are never
touched. To check on the first board: the scale of the level meter readback (dB in
8.24 or linear).

## Compared with v1

**Same:** DC blocking, beep, compressor curve, `Param EQ1` (stages 0-5), Super Bass
settings, stereo spread, Dynamic Bass Boost settings, −1 dB limiter, +2 dB make-up.

**Changed:** Super Bass is a different algorithm on the Sigma300 core and has to be
judged by ear. Bass boost now has independent detectors for L and R. The compressor
grid starts at −153 dB; below −90 dB it repeats the first v1 value.

**New:** per-source trims, ESP32 input, ramped source switching, auto volume, four
compression bands, four more EQ stages, loudness, ramped volume and mute, separate
outputs with their own limiters and meters, ducking, balance and mono, test signals,
TOSLINK delay, adaptive sound.

## Known warnings

`Immediate load value '9395240960' is out of range` in both four-band compressors.
The same warning appears with every RMS compressor in the ADI library, including
the one in the official ADAU1452 example, so it is treated as a library issue. Keep
an eye on it when the board first plays.

## Not done yet

- The self-boot EEPROM image is in [`selfboot/`](selfboot/), with the first-boot steps.
- Nothing has been downloaded to a DSP.
- The firmware has to be updated for the new cell names and features.

The exported files carry Analog Devices' notice about distribution; they are
published here as the v1 ADAU1701 exports are.
