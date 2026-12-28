# Third-party code of the certified firmware

Code we did not write stays here, outside `firmware-certified/`, so it is
never certified, excluded or authorized. Each entry is a git submodule
pinned to a release commit; `pins.txt` repeats the commit and CI fails
when the submodule points elsewhere.

| Submodule | Component used | Version | Commit |
|---|---|---|---|
| `esp-protocols` | `components/mdns` | tag `mdns-v1.16.1` | `890f820c0d7768fe561adc9d3e39591a160d86b6` |
| `esp_littlefs` | whole repository (LittleFS for the U3 flash) | tag `v1.23.4` (its own `src/littlefs` submodule: littlefs `v2.11.3`) | `999328e76f1af43e8c12ba5e26dbce48a757eb9c` |
| `tinyusb` | `src`: device core, CDC ACM, DWC2 driver (USB on OTG) | `master` of 28/12/2026 (no release has the full speed forced on the HS PHY of the ESP32-S31 yet: 0.21.0 lacks it) | `c8790dd1638325f01e3d0c36e3ffa27996dd36e1` |

The firmware build takes them through `EXTRA_COMPONENT_DIRS` with the
component manager off (`IDF_COMPONENT_MANAGER=0`, set by the project).

TinyUSB has no ESP-IDF component of its own: `tinyusb_build/` is ours, a
CMake file that compiles the TinyUSB sources the radio needs. It stays
here so that the code it compiles is outside the certified tree; the
configuration it reads, `tusb_config.h`, is ours and certified (component
`usb_stack` of the firmware).

To fetch them after a clone:

    git submodule update --init Hardware-v2/third_party/esp-protocols
    git submodule update --init --recursive Hardware-v2/third_party/esp_littlefs
    git submodule update --init Hardware-v2/third_party/tinyusb

`esp_littlefs` needs `--recursive`: LittleFS itself is a submodule of it,
pinned by the esp_littlefs release commit.

To update one: check out the new release tag inside the submodule, change
the line in `pins.txt` and the table above, commit all three together.
