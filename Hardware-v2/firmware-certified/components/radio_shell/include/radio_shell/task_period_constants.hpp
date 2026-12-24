// uses-cert: stamp-file GOLD 7FD3-5E45-BD5D-7B5F
/// @file
/// Timing of the loop of the radio task.
#pragma once

#include "core/quantity.hpp"

namespace radio_shell {

/// Time between two refreshes of the health, commands or not.
constexpr core::Delay<core::ms> kRefreshPeriod{1000};

}  // namespace radio_shell
