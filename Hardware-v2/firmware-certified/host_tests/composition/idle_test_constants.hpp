// uses-cert: stamp-file GOLD 3ADF-08D2-1D5A-BEAD
/// @file
/// Times of the idle and stop tests. Values only.
#pragma once

#include "core/point.hpp"
#include "power/listening_constants.hpp"

namespace idle_test {

/// Time between two rounds of the keeper in these tests.
inline constexpr core::Delay<core::ms> kRound{1000};
/// Time between two rounds of the services loop of the board.
inline constexpr core::Delay<core::ms> kBoardRound{100};
/// A few rounds.
inline constexpr core::Delay<core::ms> kFewRounds{3000};
/// When the stop of these tests arrives.
inline constexpr core::Instant<core::ms> kStop{kRound};
/// When the mute of that stop has settled.
inline constexpr core::Instant<core::ms> kQuiet =
    kStop + power::kQuietSettle;
/// The time of a radio left alone in the tests of the shipped rule.
inline constexpr core::Delay<core::ms> kOneHour{3600000};
/// Long after the boot.
inline constexpr core::Instant<core::ms> kLater{
    core::Delay<core::ms>{100000}};

}  // namespace idle_test
