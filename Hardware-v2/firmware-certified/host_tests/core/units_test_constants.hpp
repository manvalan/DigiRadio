// uses-cert: stamp-file GOLD 1E2E-0892-85D5-2977
/// @file
/// Values used only by the tests of the quantities.
#pragma once

#include <cstdint>

namespace core_test {

/// A short delay, in milliseconds.
constexpr std::int64_t kShortMs = 250;

/// A longer delay, in milliseconds.
constexpr std::int64_t kLongMs = 1500;

/// Sum of the short and long delays.
constexpr std::int64_t kShortPlusLongMs = 1750;

/// Long delay less the short one.
constexpr std::int64_t kLongLessShortMs = 1250;

/// The short delay doubled.
constexpr std::int64_t kDoubleShortMs = 500;

/// Whole seconds.
constexpr std::int64_t kSeconds = 3;

/// The same time in milliseconds.
constexpr std::int64_t kSecondsInMs = 3000;

/// A delay that is not a whole number of seconds.
constexpr std::int64_t kUnevenMs = 2999;

/// The uneven delay truncated to seconds.
constexpr std::int64_t kUnevenSeconds = 2;

/// An FM frequency in kilohertz.
constexpr std::int32_t kStationKhz = 108000;

/// The same frequency in hertz.
constexpr std::int32_t kStationHz = 108000000;

/// A gain in decibels.
constexpr std::int32_t kGainDb = -12;

/// The same gain in tenths of a decibel.
constexpr std::int32_t kGainDdb = -120;

}  // namespace core_test
