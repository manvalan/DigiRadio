// uses-cert: stamp-file GOLD 78BF-4F84-DEEF-83F8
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

/// A chip temperature, in degrees Celsius.
constexpr std::int32_t kChipDegC = 47;

/// The same temperature, in tenths of a degree Celsius.
constexpr std::int32_t kChipDdegC = 470;

/// A load, in milliwatts.
constexpr std::int32_t kLoadMw = 1250;

/// The load twice over.
constexpr std::int32_t kTwoLoadsMw = 2500;

/// A cell charge, in milliampere hours.
constexpr std::int32_t kCellMah = 3000;

/// A cell energy, in milliwatt hours.
constexpr std::int32_t kCellMwh = 11100;

}  // namespace core_test
