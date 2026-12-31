# Third-party code of the certified firmware

Code we did not write stays here, outside `firmware-certified/`, so it is
never certified, excluded or authorized. Each entry is a git submodule
pinned to a release commit; `pins.txt` repeats the commit and CI fails
when the submodule points elsewhere.

| Submodule | Component used | Version | Commit |
|---|---|---|---|
| `esp-protocols` | `components/mdns` | tag `mdns-v1.16.1` | `890f820c0d7768fe561adc9d3e39591a160d86b6` |
| `esp_littlefs` | whole repository (LittleFS for the U3 flash) | tag `v1.23.4` (its own `src/littlefs` submodule: littlefs `v2.11.3`) | `999328e76f1af43e8c12ba5e26dbce48a757eb9c` |
| `esp-usb` | `device/esp_tinyusb`: esp_tinyusb 3.0.1 with its own TinyUSB 0.21.0 (Espressif fork, its submodule `device/esp_tinyusb/tinyusb` at `ab2826e0a23c14545e82aba1f3d4c68828937d91`): device core, CDC ACM, DWC2 driver, USB on OTG at high speed | esp_tinyusb `3.0.1`, merge of the branch `release/esp_tinyusb_v3.0.1` (no tag; the version that enumerated at 480 Mbit/s on board 2, image a39c4db3, 29/12/2026) | `886f674726249a3a44fbfbdef8657c8385e1dd4e` |

The firmware build takes them through `EXTRA_COMPONENT_DIRS` with the
component manager off (`IDF_COMPONENT_MANAGER=0`, set by the project).

`esp-usb` is used as Espressif ships it, not modified: the build takes
the component `device/esp_tinyusb` (it installs the PHY, starts the
TinyUSB task and forces high speed on the ESP32-S31) and its
`tusb_config.h`. Our values of it (one CDC port, 512-byte buffers,
Espressif VID, the "DigiRadio" strings) are in `sdkconfig.defaults` of
the firmware, and the certified component `usb_shell` checks them at
compile time.

To fetch them after a clone:

    git submodule update --init Hardware-v2/third_party/esp-protocols
    git submodule update --init --recursive Hardware-v2/third_party/esp_littlefs
    git submodule update --init --recursive Hardware-v2/third_party/esp-usb

`esp_littlefs` and `esp-usb` need `--recursive`: LittleFS and TinyUSB are
submodules of them, pinned by their own commits.

To update one: check out the new release tag inside the submodule, change
the line in `pins.txt` and the table above, commit all three together.
