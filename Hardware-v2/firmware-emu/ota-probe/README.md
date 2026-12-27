# esp-emu OTA probe (ESP32-S31)

Emulation-only probe, never flashed to a board. It boots with the real v2
partition table (`partitions.csv` -> `../../firmware/partitions.csv`) and checks:
partition table, NVS, 16 MB PSRAM, Wi-Fi + DHCP, OTA download to the other
slot, image confirm, bootloader rollback after an unconfirmed image crashes,
and a hard reset in the middle of an OTA write.

Tested 2026-12-20 with ESP-IDF v6.1.1 and esp-emu 1.6.0 (cloud, Linux x86_64).

```sh
. $IDF_PATH/export.sh
idf.py set-target esp32s31 && idf.py build && idf.py merge-bin
PROBE_VER=v2  idf.py -B build-v2  build
PROBE_VER=bad idf.py -B build-bad build
mkdir -p srv && cp build-v2/emu_ota.bin srv/v2.bin && cp build-bad/emu_ota.bin srv/bad.bin
python3 -I tools/ota_server.py srv &          # serves http://127.0.0.1:8000
cp build/merged-binary.bin /tmp/run.bin        # esp-emu may write flash state back
esp-emu --chip esp32s31 --firmware /tmp/run.bin --net "user,net=192.168.4.0/24" \
  --control-tcp 127.0.0.1:5555 --timeout 300 --exit-on "PROBE: DONE"
# optional: during "Writing to <ota_1>", send `reset` to 127.0.0.1:5555
```

Expected: v1 (ota_0) -> OTA v2 (ota_1, PENDING_VERIFY -> CONFIRM) -> OTA bad
(ota_0, aborts before confirm) -> bootloader rolls back to v2 (ota_1, VALID)
-> `PROBE: DONE ver=v2 running=ota_1`. The firmware's gateway 192.168.4.1
is the host's 127.0.0.1.
