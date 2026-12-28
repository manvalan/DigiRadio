// uses-cert: stamp-file GOLD 534B-EBC5-2A1F-CF62
/// @file
/// Values of the tests of the crystal job.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace radio_test {

/// Time enough for any crystal job of the tests, and a bound of its turns.
constexpr core::Delay<core::ms> kCrystalJobBudget{600000};
constexpr std::size_t kCrystalJobTurns = 5000;

/// A budget that ends during the readings of the first station.
constexpr core::Delay<core::ms> kShortCrystalBudget{3000};

/// Turns given before a cancel or a takeover: inside the readings.
constexpr std::size_t kTurnsBeforeCancel = 8;

/// Longest wait of one turn: a reading and its pause (kSamplePeriod), or
/// a slice of the settle, plus the waits of a tune on the fake chip.
constexpr std::int64_t kLongestTurnWaitMs = 400;

/// The chip units of the middle station of the FM tests.
constexpr std::uint32_t kMidUnits = 10000;

/// Place of CTUN in POWER_UP.
constexpr std::size_t kPowerUpTrimAt = 8;

/// The CTUN of the search and the end of the range.
constexpr std::uint8_t kTrim4 = 4;
constexpr std::uint8_t kTrim8 = 8;
constexpr std::uint8_t kTrim60 = 60;

/// FREQOFF steps (2 ppm each) of the curves of the search tests.
/// A crystal that runs low and goes lower with CTUN: -14, -16, -18 ppm.
constexpr std::int8_t kLowSteps = -7;
/// One step less every this many CTUN.
constexpr std::uint8_t kTrimPerStep = 4;
/// A crystal that runs high and crosses zero at CTUN 8: +10, +4, -2 ppm.
constexpr std::int8_t kHighSteps = 5;
constexpr std::int32_t kCrossingSlope = 3;
/// A crystal far off that comes closer at every CTUN: +80 ppm at 0,
/// +20 ppm at 60.
constexpr std::int8_t kComingSteps = 40;
constexpr std::uint8_t kTrimPerComingStep = 2;
/// A crystal 60 ppm off whatever the CTUN.
constexpr std::int8_t kOutSteps = 30;

/// Trials of the low crystal: 0, 4 and 8.
constexpr std::size_t kLowTrials = 3;

/// Errors of the pure tests, in ppm.
constexpr std::int32_t kErrorBig = 13;
constexpr std::int32_t kErrorSmall = 3;
constexpr std::int32_t kErrorWithin = 50;
constexpr std::int32_t kErrorPast = 51;

}  // namespace radio_test
