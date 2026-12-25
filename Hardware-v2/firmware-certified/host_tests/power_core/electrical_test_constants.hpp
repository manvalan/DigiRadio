// uses-cert: stamp-file GOLD 0F2B-0F88-E63B-A57D
/// @file
/// Values of the tests of the history and of the estimates of the power.
#pragma once

#include <cstddef>
#include <cstdint>

namespace power_test {

/// The minute the histories of the tests start at.
constexpr std::uint32_t kFirstMinute = 10;

/// Pushes past the capacity of the ring.
constexpr std::size_t kExtraPushes = 5;

/// A minute past 65535, where the two bytes of a sample wrap.
constexpr std::uint32_t kWrapStartMinute = 65530;

/// Minutes pushed across the wrap.
constexpr std::uint32_t kWrapMinutes = 12;

/// A few minutes of history.
constexpr std::uint32_t kFewMinutes = 4;

/// A charge, in steps of 1/256 %: 50 %.
constexpr std::uint16_t kHalfCharge = 12800;

/// Milliseconds between two rounds.
constexpr std::int64_t kRoundMs = 1000;

/// Milliseconds in a minute.
constexpr std::int64_t kMinuteMs = 60000;

/// Minutes the clock jumps ahead.
constexpr std::uint32_t kJumpMinutes = 7;

/// VCELL of the samples, in millivolts.
constexpr std::int32_t kCellMv = 3800;

/// VBAT of the ADC, in millivolts.
constexpr std::int32_t kBatteryAdcMv = 3804;

/// VSYS of the ADC, in millivolts.
constexpr std::int32_t kSystemMv = 3884;

/// VBUS of the ADC, in millivolts.
constexpr std::int32_t kInputMv = 5000;

/// CRATE of -48 steps: -9.984 %/h.
constexpr std::int16_t kDrainRate = -48;

}  // namespace power_test
