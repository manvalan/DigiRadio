# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

DigiRadio is an ESP32-S3 embedded Hi-Fi DAB+/FM radio firmware. Hardware companion chips:
- **Si4684** — DAB+/FM tuner over SPI (AN649 boot sequence)
- **ADAU1701** — SigmaDSP audio processor over I2C (safeload for click-free live updates)
- **FSC-BT1035** (QCC3056) — Bluetooth A2DP module over UART + AT commands, I2S slave from ADAU1701
- **24AA025E48** — EEPROM with factory EUI-48 for device identity

**Read AGENTS.md first** — it is the definitive coding rules and Definition of Done.

---

## Build & Development Commands

### Device Firmware (ESP-IDF v5.5.x)

```bash
idf.py set-target esp32s3          # first time only
idf.py build
idf.py erase-flash flash monitor   # first flash
idf.py flash monitor               # subsequent flashes
idf.py monitor                     # monitor only
```

Serial port: `/dev/cu.usbmodem1101`

### Host Unit Tests (no hardware required)

```bash
# Configure (once, or after CMakeLists changes)
cmake -S components/core/test -B build-host \
      -DCMAKE_CXX_COMPILER="$(brew --prefix llvm)/bin/clang++"

# Build and run all tests
cmake --build build-host
ctest --test-dir build-host --output-on-failure

# Run a single test
ctest --test-dir build-host -R bt1035_at_test --output-on-failure
```

### Quality Gates (must all pass before commit)

```bash
ctest --test-dir build-host --output-on-failure
doxygen Doxyfile                        # Doxyfile has WARN_AS_ERROR = FAIL_ON_WARNINGS
python3 tools/check-manual-sync.py      # public classes must have manual sections
python3 tools/check_si4684_blobs.py     # blob checksums
```

### Other Tools

```bash
tools/gzip-www.sh                       # regenerate index.html.gz after editing the web UI
python3 tools/fetch_si4684_firmware.py  # download Si4684 firmware blobs (not in git)
```

---

## Architecture

### Layered Design

```
Imperative Shell   →  drivers/, services/, net/, main/
                              ↓ dependency injection
Application Services  →  TunerService, AudioService, BluetoothService, etc.
                              ↓ interface references
Pure Domain Core   →  components/core/   (zero ESP-IDF headers, host-testable)
```

The split is strict: **never add ESP-IDF includes to `components/core/`**. Domain logic lives there as pure C++23 with `std::expected<T,E>` for errors, no exceptions (`CONFIG_COMPILER_CXX_EXCEPTIONS=n`).

### Boot Flow

1. **`app_main()`** → `HardwareBootstrap::boot()`
   - Si4684: POWER_UP → stream ROM patch + image → BOOT
   - ADAU1701: RESET# → replay I2C cell writes from SigmaStudio export
   - BT1035: `AT+RESET` → `AT+AUXCFG=3` → `AT+I2SCFG=67` (I2S slave from ADAU) — **must appear in boot log**
   - 24AA025E48: read EUI-48 → derive serial number

2. **`secure_store::initEncryptedStorage()`** — encrypted NVS (dev mode: encryption off)

3. **`IntegrationService::bootLoadLastPreset()`** — restore saved frequency + audio profile + mixer

4. **`NetBootstrap::start()`** — STA (if creds saved) or SoftAP (`DigiRadio-<serial>`), HTTP server port 80

### GPIO Pinout (`main/board_pins.hpp` — single source of truth)

| Chip | Pins |
|------|------|
| Si4684 | SPI: SCLK=13 MOSI=12 MISO=9 CS=8, RSTB#=38, INTB#=39 |
| ADAU1701 | I2C SDA=4 SCL=5 RSTB#=47 addr=0x34 |
| BT1035 | UART TX=40 RX=41 RTS=14 CTS=21, RESET=17, SYS_CTL=15 |
| I2S | BCLK=6 (slave in), LRCLK=7 (slave in), DATA_OUT=16 |
| 24AA025E48 | I2C addr=0x52 (shared bus with ADAU1701) |

### Key Abstractions in `components/core/`

**Interfaces** (injected into services):
- `ITuner` — boot, tuneFm, tuneDab, seek, readRsq, readServices, playService
- `IDsp` — applyProfile, applyMixer, applyEq, setInputVolume, setMasterVolume (all safeload)
- `ISecureStore` — hasWifi, loadWifi, saveWifi, stations CRUD, audio profile
- `IFirmwareBlobReader` — stream blob chunks without heap allocation

**Value types**: `FrequencyKHz`, `GainDb`, `AudioProfile` (mixer + 6-band EQ + enhancements), `Station`, `StationList`, `DeviceIdentity`, `Secret` (no-log, zeroed on destruction)

**DSP math**: `BiquadDesign` converts Hz/Q/dB → ADAU1701 fixed-point coefficients (pure math, tested)

### Error Handling

All fallible operations return `std::expected<T, ErrorType>`. Core error types: `TunerError`, `DspError`, `Bt1035Error`, `StoreError`, `NetError`, `OtaError`. Never swallow errors.

### HTTP REST API

Served at port 80. Key routes:
- `GET /api/health` — chip status + serial number; `system` object (0.10.0+): reset reason, heap, task stack low-water marks, OTA probation flag
- `POST /api/tuner/tune` — `{"band":"fm","frequency":100900}`
- `POST /api/tuner/seek` — `{"direction":"up"/"down"}`
- `GET /api/tuner/signal` — level (dBµV), SNR/CNR, quality 0–100 and grade for FM or DAB
- `GET|POST /api/tuner/af` — `{"enabled":bool}` RDS alternate-frequency follow (firmware-side, `AfFollowService`)
- `GET|PUT /api/audio/profile` — full mixer + EQ JSON
- `POST /api/bluetooth/pair`, `GET /api/bluetooth/paired`, `POST /api/bluetooth/disconnect`
- `POST /api/bluetooth/enable`, `POST /api/bluetooth/disable` — power the BT1035 module on/off
- `GET|POST /api/stations`, `POST /api/stations/tune`
- `POST /api/wifi` — STA provisioning (triggers reboot)
- `POST /api/wifi/reset` — forget Wi-Fi credentials, reboot into setup SoftAP (reachable at `<hostname>.local`, default AP IP 192.168.4.1)
- `POST /api/system/ota` — firmware image upload (reboot); the new image is confirmed only after 60 s of running AND once a client has read `GET /api/health` after that with the heap never below 4 KB (`main/system_diag.cpp`, 0.12.4+); until then a reset (task watchdog panics since 0.12.4) rolls back, and a web radio left on is not resumed at boot. Tag `vX.Y.Z` → `.github/workflows/firmware-release.yml` publishes a build without Si4684 images (`sdkconfig.release`, `CONFIG_SI4684_EMBEDDED_IMAGES=n`); the radio reads them from the flash store at 0x860000 (`Si4684ImageStore`) that a full build (0.11.1+) fills once; health reports `system.si4684_store`
- `GET|POST /api/streaming` — web radio `{"enabled","url"}` plus live status; only with `CONFIG_DIGIRADIO_WEB_RADIO=y`, off by default since 0.14.0 to free memory (404 otherwise; alarm rows with a web source then wake to the last station)
- `GET|PUT /api/dsp/features` — 0.14.0, `main/dsp_features.cpp`, same keys as the v2 firmware where the ADAU1701 can do them: `width` 0..1, `night_mode` (Notte EQ written to the DSP only + compressor curve 12 dB lower), `bass_enhancer`/`bass_intensity` 0..1 (Bass enhance level), `test` `"off"|"tone"` with `test_hz` (Beep1 at −20 dB, source switched to Beep), `adaptive`/`adaptive_strength` stored, `adaptive_available` false until the DSP program has analysis bands. `GET /api/dsp/vu` → `{"radio":[L,R],"esp32":[L,R],"out_bt":[L,R]}` dB
- TCP port 5005 (`_digiradio-pcm._tcp`) — raw 48 kHz s16le stereo PCM from the phone (replaces chunked `PUT /api/stream/phone`)
- `GET|POST /api/system/power` — `{"state":"on"|"standby"}` soft standby (master mute)
- `GET|PUT /api/alarms` — alarm table (0.11.0+, `main/alarm_clock.cpp`): up to 8 rows `{"enabled","action":"on"|"off","hour","minute","days"(bit0=Mon),"source":"preset"|"web","preset","url","volume_db","duration_min"}`; GET adds `time_valid`, `local_time`, `next`. Clock from SNTP, Europe/Rome
- `GET|POST /api/system/sleep` — sleep timer `{"minutes":N}` (0 cancels) → `{"active","seconds_left"}`; since 0.14.0 the volume fades out by 40 dB over the last minute and comes back after standby
- `POST /api/dsp/program` — ADAU1701 DRAD blob upload (reboot)

### Dual OTA & Partitions (`partitions.csv`)

Slots: `nvs`, `otadata`, `ota_0` (4 MB), `ota_1` (4 MB), `dsp` (40 KB blob), `nvs_keys`. `OtaService` streams to inactive slot, validates app descriptor, selects new boot slot.

---

## Important Files

| Path | Purpose |
|------|---------|
| `AGENTS.md` | Coding rules, DoD, subsystem specs — read first |
| `instructions.md` | Task roadmap |
| `main/board_pins.hpp` | GPIO pinout (single source of truth) |
| `main/hardware_bootstrap.cpp` | Driver boot orchestration |
| `sdkconfig.defaults` | C++23, exceptions off, dev encryption settings |
| `sdkconfig.defaults.production` | Flash encryption RELEASE mode |
| `partitions.csv` | Flash layout |
| `docs/security-flash-nvs.md` | NVS/flash encryption setup + HIL checklist |
| `.cursor/rules/` | Per-subsystem Cursor AI rules |
| `components/net/www/index.html` | Web UI source (gzip with `tools/gzip-www.sh` after edits) |

---

## Hard Rules

- **Never invent** register addresses, opcodes, or boot sequences. Cite the datasheet section (AN649 for Si4684; Feasycom guide §5.1 for BT1035).
- **No virtual calls** in IRAM ISRs (vtables in flash, inaccessible during cache disable).
- **No dynamic allocation** in audio hot paths.
- **No ESP-IDF includes** in `components/core/` — this breaks host tests.
- **Complexity ≤ 7** per method; method body fits an 80×24 terminal.
- Every public class needs a Doxygen block with `@dname`, `@param`, `@return`, `@pubstate`.
- Every file needs an Apache-2.0 license header.
