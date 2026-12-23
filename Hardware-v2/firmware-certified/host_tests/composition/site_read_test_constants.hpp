// uses-cert: stamp-file GOLD 508E-EAB4-E4D9-167A
/// @file
/// Instants of the tests of the read of the release site. Values only.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace composition_test {

/// The instant of the first turn.
constexpr core::Delay<core::ms> kFirstTurn{5000};

/// The period of the services loop, one turn later.
constexpr core::Delay<core::ms> kNextTurn{50};

/// The waits after each read of an unreachable site, in order: 1, 5 and 15
/// minutes, then 15 minutes again.
constexpr std::array<core::Delay<core::ms>, 5> kExpectedWaits{
    core::Delay<core::ms>{60000}, core::Delay<core::ms>{300000},
    core::Delay<core::ms>{900000}, core::Delay<core::ms>{900000},
    core::Delay<core::ms>{900000}};

/// A time well past every wait.
constexpr core::Delay<core::ms> kLongAfter{36000000};

/// Reads of the cell made while the job runs.
constexpr int kCellReads = 1000;

}  // namespace composition_test
