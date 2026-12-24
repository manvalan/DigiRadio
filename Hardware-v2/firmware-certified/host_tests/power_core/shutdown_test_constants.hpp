// uses-cert: stamp-file GOLD 47DC-661E-DABD-756F
/// @file
/// Register bytes and times of the ship mode and shutdown tests. Values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace power_test {

/// REG09 at its reset value: TMR2X_EN and BATFET_RST_EN set (p.42).
constexpr std::uint8_t kMiscResetByte = 0x44;
/// REG09 once a delayed ship mode is armed over the reset value.
constexpr std::uint8_t kMiscDelayedShipByte = 0x6C;
/// REG09 once an immediate ship mode is armed over the reset value.
constexpr std::uint8_t kMiscImmediateShipByte = 0x64;
/// REG09 once a delayed ship mode was called off: the delay stays.
constexpr std::uint8_t kMiscDelayKeptByte = 0x4C;

/// One second short of the grace of the shutdown.
constexpr core::Delay<core::ms> kJustBeforeGrace{59000};
/// The grace of the shutdown.
constexpr core::Delay<core::ms> kGrace{60000};
/// A start that is past the trial guard of ten minutes.
constexpr core::Delay<core::ms> kAfterTrialGuard{600000};
/// Ticks after the fall that do not yet switch off: the 30 s that make the
/// battery critical and the 60 s of grace, from the first critical sample.
constexpr int kSecondsBeforeShutdown = 90;

}  // namespace power_test
