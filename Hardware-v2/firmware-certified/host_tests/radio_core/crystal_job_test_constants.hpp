// uses-cert: stamp-file GOLD 1944-8C10-4525-E39F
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

}  // namespace radio_test
