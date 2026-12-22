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

} // namespace i2s_line_test
