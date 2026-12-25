// uses-cert: stamp-file GOLD 3881-F695-9590-FEC2
/// @file
/// Names and digits of the "power" member of the health card. This file
/// holds values only, so that every number has one name.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace power {

/// Name of the section.
constexpr std::string_view kPowerSectionName = "power";

/// Text before the hexadecimal byte of the faults.
constexpr std::string_view kHexPrefix = "0x";

/// Bits of one hexadecimal digit.
constexpr std::uint8_t kHexDigitBits = 4;

/// Bits of the lower hexadecimal digit of a byte.
constexpr std::uint8_t kLowDigitMask = 0x0F;

/// Tenths in one percent, for the full charge with one decimal.
constexpr std::uint32_t kTenthsPerPercent = 10;

/// Words of ListeningState, in its order.
inline constexpr auto kListeningWords = std::to_array<std::string_view>(
    {"off", "starting", "listening", "idle", "stopping"});

}  // namespace power
