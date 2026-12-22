// uses-cert: stamp-file GOLD 6833-F0BE-7BBC-3B40
/// @file
/// Timing of the loop of the radio task.
#pragma once

#include "radio/wait_time.hpp"

namespace radio_shell {

/// Time between two refreshes of the health, commands or not.
constexpr radio::WaitMs kRefreshPeriod{1000};

}  // namespace radio_shell
