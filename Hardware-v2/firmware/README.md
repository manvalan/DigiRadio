# DigiRadio v2 firmware

Firmware for the second DigiRadio board ([`../kicad`](../kicad)). Everything
without a board difference is shared with the v1 firmware in
[`../../Software`](../../Software): tuner, Bluetooth and audio services, web
server, web radio, alarms, OTA. This folder holds only what differs.

**Status:** it compiles; it has never run. There is no v2 hardware yet, so
nothing below has been tested on a board.

## Build

ESP-IDF 6.1 is needed, because the ESP32-S31 is a preview target there. The v1
firmware stays on its own IDF.

```bash
source ~/.espressif/tools/activate_idf_v6.1.sh
```

```bash
idf.py --preview set-target esp32s31
```

```bash
idf.py build
```

The Si4684 images must be in `../../Software/Firmware/Si4684-Firmware`. They are proprietary and not in this repo: see the README in that folder. The ADAU1452 program is in [`dsp/`](dsp/): the v5 chain of [`../dsp`](../dsp).

## What differs from v1

| | v1 | v2 |
|---|---|---|
| Module | ESP32-S3-WROOM-1 | ESP32-S31-WROOM-3-N16R16V (RISC-V, 16 MB flash, 16 MB PSRAM) |
| DSP | ADAU1701 on I2C, program sent at each boot | ADAU1452 on SPI, self boot from 25AA1024, SPI download if that fails |
| Bluetooth | FSC-BT1035 | FSC-BT1058, UART without CTS/RTS, I2S 24 bit |
| Tuner images | Sent by the ESP32 at each boot | Stored once in the W25Q16 behind the Si4684, then `FLASH_LOAD` |
| Identity EEPROM | 24AA025E48 at 0x52 | 24AA025E64 at 0x50 |
| Power | Always on | 3V3_AUDIO switched by ENABLE_ANALOG; MAX17048 and BQ25896 on I2C |
| Audio outputs | Bluetooth | Bluetooth and TOSLINK (S/PDIF comes straight from the DSP program) |

The pin map is in [`main/board_pins.hpp`](main/board_pins.hpp), taken from the
netlist.

## Boot order

1. ENABLE_ANALOG goes high with every audio pin floating, then SMODE goes low.
2. ADAU1452: reset with SELFBOOT released, three dummy writes to enter SPI mode, then check CORE_STATUS and PANIC_FLAG. This comes first because it would otherwise read Si4684 traffic as I2C. Without a self boot, a second reset with SELFBOOT low (GPIO22) and an SPI download.
3. If the image in the app has not been written yet, write and verify it (about half a minute, as a rough estimate), then reboot the DSP.
4. Si4684: load the patch, check both images with `FLASH_CHECK_CRC32`, rewrite them if different.
5. Si4684 boots with `FLASH_LOAD`. If the flash step failed, it uses `HOST_LOAD` as on v1.
6. BT1058 starts in the background, as on v1.

A DSP failure does not stop the boot, so the web server and OTA stay reachable.

## Updating the DSP without reflashing

| Request | Effect at next boot |
|---|---|
| `POST /api/dsp/program`, DRAD blob from `tools/sigma_export.py` | Runs this program over SPI with SELFBOOT low, ignoring the EEPROM. To try a program, or to recover |
| `DELETE /api/dsp/program` | Back to the EEPROM, or to the program in the app |
| `POST /api/dsp/eeprom`, raw self boot image | Writes it to the 25AA1024 with the writer program and verifies it, then boots from it. Takes a while: keep the power on |

Each request reboots the radio. Uploads stay in the `dsp` partition. An image already written is not written again even if it fails to boot; upload another one.

## SigmaStudio+ over the network

The firmware serves the SigmaStudio+ TCP/IP channel on port 8086, as v1 did with SigmaStudio, so no USBi is needed. In the hardware tab use the TCP/IP adaptor in place of the USBi (in the v5 project, block `ESP32_Bridge`), with the radio's IP. Then SigmaStudio+ can download and tune live.

The bridge and the firmware share one lock on the DSP's SPI, so a SigmaStudio+ write never lands inside a safeload of the firmware. Once SigmaStudio+ writes program memory or SOFT_RESET, the firmware stops writing its own audio settings until the next boot, since the cell addresses may no longer match; `foreign_program` in `/api/dsp/features` says so. Tuning cells of the same program does not trigger it.

## DSP features (v5 chain)

`GET /api/dsp/features` returns the settings below, `PUT` takes any subset of them, applies it and keeps it in NVS. `GET /api/dsp/vu` returns every meter in dB and the five analyser bands.

| Key | Range | Effect |
|---|---|---|
| `balance` | −1 to 1 | Stereo matrix, scales one side |
| `width`, `mono` | 0 to 1.5, bool | Stereo matrix: 0 or `mono` is mono, 1 as recorded |
| `loudness` | bool | Writes the linear volume to `LOUDNESSLEVEL` at every volume change |
| `night_mode` | bool | Volume ceiling −12 dB, auto volume up to +18 dB, Super Bass off |
| `bass_enhancer`, `bass_intensity` | bool, 0 to 2 | Super Bass on/off and scale of the compiled intensity 1.3 |
| `duck_db` | −40 to 0 | Programme drop while the beep plays (`DUCK`, hardware ramp) |
| `toslink_delay_ms` | 0 to 150 | TOSLINK delay, 48 samples per ms |
| `adaptive`, `adaptive_strength` | bool, 0 to 1 | Adaptive sound; `adaptive_content` and `adaptive_gains_db` report its state |
| `autolevel_max_gain_db` | 0 to 18 | Most the auto volume may add |
| `trim_radio_db`, `trim_bt_db`, `trim_esp32_db` | −24 to 12 | Per-source level |
| `eq6_*` to `eq9_*` | `_gain_db` ±12, `_hz`, `_q` | Peaking EQ on the four stages the v1 profile does not reach; 0 dB is flat |
| `test` | `off`, `tone`, `pink` | Speaker test: 1 kHz at −20 dB or pink noise in place of the programme |

Also: the source switch mutes, changes index and unmutes; the master volume uses the program's hardware slew, so the alarm fade-in (shared with v1) has no steps; over the last minute of the sleep timer the volume fades down by 40 dB before standby.

Night mode and the sleep fade depth are firmware choices, to judge by ear.

## Updating the BT1058

Over the air with the FeasyBlue app, as [Feasycom documents](https://document.feasycom.com/docs/fsc-audio/EN/latest/bt1058/8-firmware-upgrade.html). The firmware needs no part in it, but do not restart or update the ESP32 meanwhile: a restart turns off 3V3_AUDIO and the module with it. To check at bring-up: that the app finds the module in source mode.

## First power-on

1. **Without the battery**, on USB only: flash the `hwtest` of [`../firmware-tools`](../firmware-tools) (branch `claude/project-thread-9t4vtw`, PR 11) and read its report, among others the DSP SPI, PLL lock and core status with and without self boot. It also sets the charger to 256 mA.
2. Flash this firmware with the Si4684 images in place (`idf.py --preview build`, then the `write-flash` line it prints). At first boot it writes the W25Q16 behind the Si4684 and the DSP's self boot EEPROM: keep the power on, it takes a while. Check in the log: `BQ25896 REG04` set, self boot or SPI download of the DSP, `FLASH_LOAD` of the Si4684.
3. Join the `DigiRadio-<serial>` network, give it the Wi-Fi, then run the crystal calibration (below).
4. Only then connect the battery: the charge current is already at the firmware's value from the first lines of the boot.
5. Listen; tune the DSP with SigmaStudio+ over port 8086 and the settings of `/api/dsp/features`.

## Store filler

A one-shot image that writes the Si4684 ROM patch, DAB and FM images into the ESP32's own flash at `0x860000` (2 MB, outside the partition table), in the format the certified firmware reads, and does nothing else. It builds only `main/store_filler*.cpp`: no chip is started, U7, U14 and U3 are not touched, ENABLE_ANALOG stays low, no NVS key or otadata record is written and the image is never confirmed. Charging is switched off in the BQ25896 while it runs.

**The `.bin` contains the proprietary images: never commit or publish it.**

### 1. Build on the Mac

With the three images in `../../Software/Firmware/Si4684-Firmware`, check first that the certified reader accepts them (needs a C++23 compiler; `CXX=g++-14` to choose one):

```bash
tools/store_check/check.sh
```

Note the three sizes and CRC32 it prints. Then build in a folder and with an `sdkconfig` of its own, so the normal build is left alone:

```bash
idf.py -B build-filler -D SDKCONFIG=build-filler/sdkconfig -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.filler' --preview set-target esp32s31
```

```bash
idf.py -B build-filler -D SDKCONFIG=build-filler/sdkconfig -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.filler' --preview build
```

The image is `build-filler/digiradio_v2.bin`.

### 2. Emulate

Run that exact file in esp-emu, with the board's partition table and the safe image in the other slot, before any board. Expected: the safe image accepts the OTA; `GET /api/store/state` goes to `"ready"`, `"written"`; the restart returns to the safe image, whose slot is unchanged.

### 3. Install from the safe image

1. The board runs the safe image (`GET /` shows it and its slot). Use a good USB supply.
2. One upload; the safe image writes it to the *other* slot, replacing what was there, and reboots:

```bash
curl -m 180 -X POST --data-binary @build-filler/digiradio_v2.bin http://<IP>/api/system/ota
```

Never confirm it. It has no confirm and no OTA route.

### 4. Read the state

```bash
curl http://<IP>/api/store/state
```

The filler joins the home network the safe image saved; otherwise join `DigiRadio-FILL-xxxx` (password `digiradio`) and use `192.168.4.1`. The fill starts when an address arrives, or after 30 s.

| Field | Meaning |
|---|---|
| `state` | `waiting`, `writing`, `ready`, `failed` |
| `result` | `written`, `already_present`, `bad_image_size` (empty or not a multiple of 4), `write_failed` |
| `images` | size and CRC32 of each image as verified in flash; must equal what `check.sh` printed |
| `pending_verify` | must be `true`: it is what makes the restart return to the safe image |
| `restart_in_s` | time left before the automatic restart (10 minutes after the fill) |

### 5. Back to the safe image

Wait for the restart, or power cycle the board: the unconfirmed image is rolled back by the bootloader. Check that `GET /` is the safe image again. If the power fails mid-write the board also returns to the safe image and the store has no valid header: upload the filler again.

## To check at bring-up

These were written from documents or by analogy, and only a board can confirm them.

- **Self boot image and writer.** `dsp/adau1452_selfboot.bin` matches the program word for word and its checksum holds, but no chip has read it, and the writer has never driven a real EEPROM. If it does not boot, the firmware downloads the program over SPI at every boot and logs a warning. To read back what is in the EEPROM, enable `CONFIG_DIGIRADIO_DUMP_DSP_EEPROM` and use `tools/eeprom_log_to_bin.py`.

- **SigmaStudio+ TCP/IP channel.** Written from the ADI wiki and sigma_tcp, never connected to SigmaStudio+.
- **v5 cells.** Meter readback is read as linear 8.24 and turned into dB; if the level detector writes dB, `meterDb()` in the driver changes. `BASSENHANCER_BYPASS_ON` is taken as 0 = on, as the v5 README says, though the compiled default is 1.0: the firmware always writes it. The 40 ms source mute wait and the hardware slew are to be measured.

- **BT1058.** The driver follows the [AT Command Set](https://document.feasycom.com/docs/audio/BT1058_EN/latest/at-cmd-set.html): source mode, `AT+AUXCFG=3`, `AT+I2SCFG=35`, one reboot when a setting changed. Still open: that 24 bit data works with the DSP's 64 BCLK per frame (32 bit slots), and the exact reply format of `AT+MODCFG`. If that format differs, the module reboots at every boot. The scan and pairing replies come from the BT1035 parser. Feasycom has not answered about I2S slave clocking.
- **CRC of `FLASH_CHECK_CRC32`.** AN649 does not name the polynomial; the code uses CRC-32 IEEE. A wrong guess would rewrite the flash at every boot, and the log would show it.
- **Self boot timing.** `waitForSelfBoot()` reads the status during the attempt. If that misbehaves, the timeout still ends in a reset with SELFBOOT low and an SPI download.
- **MAX17048 and BQ25896 registers.** Their data sheets are not in the repo. The firmware writes two BQ25896 registers, the same as the hwtest: watchdog off (REG07) and the charge current (REG04, `CONFIG_DIGIRADIO_CHARGE_CURRENT_MA`, default 1024 mA in place of 2048 mA). The log shows each write.
- **Si4684 crystal.** Run `../../Software/tools/si4684_xtal_calibration.py --host <IP> --frequency-khz <strong FM station>`. The defaults are nominal frequency and CTUN 0, not the v1 trim; the result is kept in the identity EEPROM.
- **PMIC_INT and MAX17048_ALERT.** One open-drain line to GPIO7, per Michele's schematic change. The firmware polls as well, so a late edge only delays a reading.

## Not done

- **Published builds without Si4684 images.** The app must carry them, since it fills U7 and sends the patch.
- **DSP to ESP32 audio (GPIO42) and the second flash (U3).** Wired, but unused.
