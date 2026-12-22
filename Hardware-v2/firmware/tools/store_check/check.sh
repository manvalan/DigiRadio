#!/bin/sh
# Compiles store_check against the v1 store code and the certified reader in
# this repository, then runs it. Without arguments it uses the local Si4684
# images; arguments are those of store_check. CXX must speak C++23.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
repo=$here/../../../..
v1=$repo/Software/components/core
cert=$repo/Hardware-v2/firmware-certified/components
radio=$cert/radio_core
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++23 -O1 -Wall -Wextra \
    -I"$v1/include" -I"$cert/core/include" -I"$radio/include" \
    "$here/store_check.cpp" "$v1/src/BlobStore.cpp" \
    "$cert/core/src/"*.cpp \
    "$radio/src/image_store_header.cpp" "$radio/src/image_crc32.cpp" \
    "$radio/src/store_image_source.cpp" "$radio/src/image_verifier.cpp" \
    "$radio/src/store_inspector.cpp" \
    -o "$out/store_check"
if [ $# -eq 0 ]; then
    images=$repo/Software/Firmware/Si4684-Firmware
    set -- "$images/rom_patch_016.bin" "$images/dab_firmware.bin" \
        "$images/fm_firmware.bin"
fi
"$out/store_check" "$@"
