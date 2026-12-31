# firmware-certified

Skeleton of the certified DigiRadio v2 firmware (chapter 0). Every source
file is certified **Gold** with [uses-certifier](https://github.com/manvalan/uses-certifier)
against the rules of [uses-rules](https://github.com/manvalan/uses-rules);
the build (ESP-IDF and host tests) fails when the code and the certificate
in `certification/` differ.

The skeleton does nothing on the hardware. It never touches the safe
(recovery) slot, never writes flash or OTA data and never confirms an
image: confirmation arrives in chapter 1, after the trial period and all
the checks.

## Requirements

uses-certifier at least the version in `USES_CERTIFIER_MIN` (0.7.0, the
one with C++ analysis and fetch-rules by commit). CMake stops with a clear
message when the installed one is older.

## Partition table

`partitions.csv` is an exact copy of `../firmware/partitions.csv` (16 MB,
dual OTA, rollback enabled); a host test compares them byte by byte.

## Rules version

`RULES_REF` holds the commit SHA (or a `v...` tag) of uses-rules. A branch
name is refused. CMake fetches that commit into `.uses-rules/` with
`uses-certifier fetch-rules --ref` and points the certifier at it.

To update the rules: change `RULES_REF`, run
`uses-certifier certify . --certificate --min-level gold`, then
`uses-certifier stamp .`, check `uses-certifier check` and commit
`RULES_REF` and `certification/` together. `check` fails (exit 3) when the
rules changed and the certificate was not regenerated.

## Build

    git submodule update --init Hardware-v2/third_party/esp-protocols
    git submodule update --init --recursive Hardware-v2/third_party/esp_littlefs
    git submodule update --init Hardware-v2/third_party/tinyusb
    pip install git+https://github.com/manvalan/uses-certifier
    idf.py --preview set-target esp32s31
    idf.py build

The first build step is "Checking code certification".

Third-party components (mdns 1.16.1, esp_littlefs 1.23.4, TinyUSB) come
from `../third_party`, pinned as git submodules, through `EXTRA_COMPONENT_DIRS`. The project sets
`IDF_COMPONENT_MANAGER=0`: no `idf_component.yml`, no registry download,
no `managed_components/` in the certified tree. See `../third_party/README.md`.

## Host tests

    cmake -S host_tests -B /tmp/host-build && cmake --build /tmp/host-build
    ctest --test-dir /tmp/host-build

Build outside the source tree: the dependencies downloaded into a build
folder inside the project would be seen as uncertified sources.

## SigmaStudio+ bridge (port 8086)

Closed by default; nothing opens it at boot or from stored settings.

- Command layer: call `dsp::ISigmaBridge` (`dsp/sigma_bridge.hpp`,
  implemented by `dsp::BridgeController`). `BridgeOpen` opens with
  `BridgeScope::Parameters`, `BridgeOpenProgram` with
  `BridgeScope::Program`; both HTTP POST only, no password. The body names
  the peer, read with `dsp::parseIpv4`. It closes after 15 minutes without
  an admitted request, on a restart, with the analog supply off and when a
  firmware update starts; opening is refused then and while U14 is busy.
- DSP task: after each `DspTaskTick::tick()`, call
  `BridgeTick::serveFor(dsp::kDspServicePeriod)` instead of sleeping. It is
  the only way a bridge request reaches the bus.
- Network task: `sigma_shell::startSigmaTask` runs `dsp::SigmaServer`.
- Still to provide at composition: `dsp::IU14Activity` and `dsp::IU14Trust`
  (self-boot element), and one `dsp::ProgramOriginTracker` shared by the
  DSP service, the task tick, the run state and the bridge.
- In Program scope the firmware cannot stop a downloaded program from
  writing U14 through the DSP's own master port.

## Known limits

- `constexpr const char *` is reported by AD-005 as a mutable global;
  write `constexpr char name[] = "...";` instead.
- Preview target: ESP-IDF 6.1.x and the esp32s31 are not final.
