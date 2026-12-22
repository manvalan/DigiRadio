// uses-cert: stamp-file GOLD 6121-D9AA-86F8-FEC9
/// @file
/// Timing of the loop of the radio task.
#pragma once

#include "core/quantity.hpp"

namespace radio_shell {

/// Time between two refreshes of the health, commands or not.
constexpr core::Delay<core::ms> kRefreshPeriod{1000};

}  // namespace radio_shell
