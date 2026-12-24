// uses-cert: stamp-file GOLD 5461-93AC-DAC1-2821
/// @file
/// Addresses used by the tests of the advertised name.
#pragma once

#include "ble_maint/device_name.hpp"

namespace ble_test {

/// An address whose last two bytes show a leading zero and letters.
constexpr ble_maint::BoardMac kBoardMac{0x30, 0xED, 0xA0, 0x11, 0x0A, 0xBF};

/// The same address with another last byte.
constexpr ble_maint::BoardMac kOtherBoardMac{0x30, 0xED, 0xA0,
                                             0x11, 0x0A, 0xC0};

}  // namespace ble_test
