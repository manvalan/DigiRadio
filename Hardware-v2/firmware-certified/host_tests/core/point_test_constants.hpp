// uses-cert: stamp-file GOLD 8BD4-FE8A-5872-41CE
/// @file
/// Values used only by the tests of the positions.
#pragma once

#include <cstdint>

namespace core_test {

/// An early reading of the clock, in milliseconds.
constexpr std::int64_t kEarlyMs = 1000;

/// A later reading of the clock, in milliseconds.
constexpr std::int64_t kLateMs = 4000;

/// Time from the early to the late reading.
constexpr std::int64_t kElapsedMs = 3000;

/// A reading after the 32 bit millisecond counter would have wrapped.
constexpr std::int64_t kPastWrapMs = 5000000000;

/// An address in flash.
constexpr std::int64_t kImageAddress = 65536;

/// Length of a block of flash.
constexpr std::int64_t kBlockBytes = 4096;

/// The address one block ahead.
constexpr std::int64_t kNextAddress = 69632;

/// A cold chip, in tenths of a degree Celsius.
constexpr std::int32_t kColdDdegC = 250;

/// The same chip warmed up, in tenths of a degree Celsius.
constexpr std::int32_t kWarmDdegC = 470;

/// How much the chip warmed up, in tenths of a degree Celsius.
constexpr std::int32_t kWarmingDdegC = 220;

}  // namespace core_test
