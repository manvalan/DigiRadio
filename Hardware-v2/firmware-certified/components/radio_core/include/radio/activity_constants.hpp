// uses-cert: stamp-file GOLD 1867-182A-05D4-5E48
/// @file
/// Periods of the jobs of the radio task.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace radio {

/// Time between two reads of the data queue of the chip.
constexpr core::Delay<core::ms> kDataPollPeriod{100};

/// Time between two reads of the RDS FIFO: its 25 groups fill in about
/// 2.2 s of broadcast.
constexpr core::Delay<core::ms> kRdsPollPeriod{1000};

/// How many periodic jobs there are.
constexpr std::size_t kPeriodicJobs = 3;

}  // namespace radio
