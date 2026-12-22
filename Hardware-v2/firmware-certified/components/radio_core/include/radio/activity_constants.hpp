// uses-cert: stamp-file GOLD 13D5-5BD4-EEDD-3DE4
/// @file
/// Periods of the jobs of the radio task.
#pragma once

#include "core/quantity.hpp"

namespace radio {

/// Time between two reads of the data queue of the chip.
constexpr core::Delay<core::ms> kDataPollPeriod{100};

}  // namespace radio
