// uses-cert: stamp-file GOLD ACCB-9502-611A-4A86
/// @file
/// Values of the host tests of the checks of the board.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace diag_test {

/// Uptime of a first reading.
inline constexpr core::Delay<core::ms> kFirstReadAt{5000};
/// The same uptime as a reading keeps it.
inline constexpr std::uint32_t kFirstReadMs = 5000;
/// Uptime of a later reading.
inline constexpr std::uint32_t kLaterReadMs = 6000;

/// A fault byte of REG0C with BAT_FAULT and an input charge fault.
inline constexpr std::uint8_t kBatteryAndInputFault = 0x18;
/// A fault byte of REG0C with the watchdog and boost faults.
inline constexpr std::uint8_t kWatchdogAndBoostFault = 0xC0;

}  // namespace diag_test
