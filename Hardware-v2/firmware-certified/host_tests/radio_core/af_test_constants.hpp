// uses-cert: stamp-file GOLD 98A3-A173-6634-D8BE
/// @file
/// Values of the tests of the settings of following.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/quantity.hpp"

namespace radio_test {

/// Minutes chosen by the user.
constexpr std::uint16_t kChosenMinutes = 30;

/// Rounds of the two threads.
constexpr std::size_t kRaceRounds = 200;

/// The FM frequencies of a counted change.
constexpr core::Frequency<core::kHz> kHopFrom{98000};
constexpr core::Frequency<core::kHz> kHopTo{99000};

}  // namespace radio_test
