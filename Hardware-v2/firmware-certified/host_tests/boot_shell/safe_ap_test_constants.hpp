// uses-cert: stamp-file GOLD 7415-BA9C-BA0F-5ADC
/// @file
/// Values used only by the safe access point name tests.
#pragma once

#include <array>
#include <cstdint>

#include "core/ids.hpp"

namespace boot_shell_test {

/// Raw MAC address.
using RawMac = std::array<std::uint8_t, core::MacAddressTag::kLength>;

/// A MAC whose last two bytes need a leading zero.
constexpr RawMac kFirstMac{0x24, 0x6f, 0x28, 0x11, 0x0a, 0x0f};

/// A MAC whose last two bytes are letters only.
constexpr RawMac kLetterMac{0x00, 0x00, 0x00, 0x00, 0xab, 0xcd};

/// Any failure code of the chip.
constexpr std::int32_t kMacFailure = -1;

}  // namespace boot_shell_test
