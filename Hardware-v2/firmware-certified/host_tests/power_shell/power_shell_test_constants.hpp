// uses-cert: stamp-file GOLD 4F01-79B5-ACAC-1D62
/// @file
/// Values of the power shell tests.
#pragma once

#include <cstdint>
#include <vector>

#include "boot_shell/esp_values.hpp"

namespace power_test {

/// SOC of 91 %, in 1/256 %.
constexpr std::uint16_t kStored91 = 91 * 256;
/// Stored bytes of 100 %, above the plausible window.
const std::vector<std::uint8_t> kStoredOutOfRange{0x00, 0x64, 0x00, 0x00};
/// Stored bytes of 91 % plus 65536: wider than a SOC.
const std::vector<std::uint8_t> kStoredTooWide{0x00, 0x5B, 0x01, 0x00};
/// Two bytes only.
const std::vector<std::uint8_t> kStoredShort{0x00, 0x5B};
/// Any NVS error.
constexpr boot_shell::EspCode kNvsFailure = -1;

}  // namespace power_test
