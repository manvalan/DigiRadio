// uses-cert: stamp-file GOLD FB1A-9213-2A71-DD8B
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

/// The waits after each read, in order: 1, 2, 5, 10, 15, 15, 15, 30 and 60
/// minutes, then 60 minutes again.
constexpr std::array<core::Delay<core::ms>, 11> kExpectedWaits{
    core::Delay<core::ms>{60000},   core::Delay<core::ms>{120000},
    core::Delay<core::ms>{300000},  core::Delay<core::ms>{600000},
    core::Delay<core::ms>{900000},  core::Delay<core::ms>{900000},
    core::Delay<core::ms>{900000},  core::Delay<core::ms>{1800000},
    core::Delay<core::ms>{3600000}, core::Delay<core::ms>{3600000},
    core::Delay<core::ms>{3600000}};

/// A time well past every wait.
constexpr core::Delay<core::ms> kLongAfter{36000000};

/// Runs of the job whose answer changes, while the cell is read.
constexpr int kAnswerChanges = 51;

/// Reads of the cell made while the job runs.
constexpr int kCellReads = 1000;

}  // namespace composition_test
