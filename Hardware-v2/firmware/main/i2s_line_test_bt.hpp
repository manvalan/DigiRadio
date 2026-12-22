/**
 * @file    i2s_line_test_bt.hpp
 * @brief   Line-test image only: the BT1058 lines (DSP OUT0 -> BT1058 and
 *          BT1058 -> DSP IN1) proved with the ESP32-S31's own Bluetooth
 *          Classic as the far end (A2DP sink, then A2DP source), and the
 *          S/PDIF output. No phone and no speaker.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "i2s_line_test.hpp"

#include <vector>

namespace i2s_line_test {

/**
 * Lines 4 and 5 with the ADAU1452 already running, then line 6. Puts the
 * BT1058 settings it changed (MODCFG) back as it found them, forgets the
 * pairing on both sides and switches the ESP32 Bluetooth off again.
 */
void lineBtAndToslink(std::vector<LineVerdict>& out);

/**
 * Line 5 with a real phone, the ADAU1452 already running: the BT1058 as a
 * visible receiver with its I2S output on for `seconds`; whoever connects a
 * phone and plays music makes the BT meters (IN1) move. Levels every
 * second, kept as max and a line every 10 s. Settings put back at the end,
 * the phone's pairing removed from the BT1058.
 */
void phoneToDsp(std::vector<LineVerdict>& out, int seconds);

/** BT1058 V2.1.2: AT+PROFILE value tried first for the source role (line
 *  4), before the built-in 343, 203, 331; 0 = none. Back to the starting
 *  value at the end in every case. */
void chooseSourceProfile(int profile);

/** Line 4 to a real speaker: BT1058 as source, AT+SCAN=1, AT+A2DPCONN=mac,
 *  DSP tone at low level for 10 s; PASS when the module reports
 *  +A2DPSTAT=5 (streaming). The module's role, settings, name and the
 *  speaker's pairing are put back as at the start. */
void dspToSpeaker(std::vector<LineVerdict>& out, const std::string& mac);

/** True for 12 hex digits, ':' or '-' between them allowed; "%3A" not. */
[[nodiscard]] bool isSpeakerMac(const std::string& mac);

/**
 * Bluetooth devices nearby, without connecting or pairing: ESP32 Classic
 * inquiry (about 13 s, no analog side needed), and with viaBt1058 also the
 * BT1058's own AT+SCAN (needs the analog side already on).
 *
 * @return  One line per device: address, name, RSSI, class; then the raw
 *          BT1058 lines.
 */
[[nodiscard]] std::string scanNearby(bool viaBt1058);

/**
 * While the test runs: the BT1058 settings found before any change (name,
 * MODCFG, AUXCFG, I2SCFG), so they can be put back by hand if the test
 * stops half way. Empty until they are read.
 */
[[nodiscard]] const char* btSettingsFound();

/**
 * Puts the BT1058 back to the values an interrupted /api/i2s/run saved in
 * NVS before changing them (analog side must be on), then forgets them.
 */
[[nodiscard]] std::string restoreBt1058();

} // namespace i2s_line_test
