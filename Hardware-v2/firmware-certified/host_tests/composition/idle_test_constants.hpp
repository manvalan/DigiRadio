// uses-cert: stamp-file GOLD 176E-32D3-DA76-B9C5
/// @file
/// Times of the idle and stop tests. Values only.
#pragma once

#include "core/point.hpp"
#include "power/listening_constants.hpp"

namespace idle_test {

/// Time between two rounds of the keeper in these tests.
inline constexpr core::Delay<core::ms> kRound{1000};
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
