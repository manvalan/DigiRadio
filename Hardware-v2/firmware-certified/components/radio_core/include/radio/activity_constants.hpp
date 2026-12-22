// uses-cert: stamp-file GOLD 6E43-C504-8B97-F975
/// @file
/// Periods of the jobs of the radio task.
#pragma once

#include "core/quantity.hpp"

namespace radio {

/// Time between two reads of the data queue of the chip.
constexpr core::Delay<core::ms> kDataPollPeriod{100};

/// Time between two reads of the RDS FIFO: its 25 groups fill in about
/// 2.2 s of broadcast.
constexpr core::Delay<core::ms> kRdsPollPeriod{1000};

}  // namespace radio
