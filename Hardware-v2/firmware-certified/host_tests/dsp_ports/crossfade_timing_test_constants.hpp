// uses-cert: stamp-file GOLD 8DEA-E762-317F-3B6B
/// @file
/// Gains and times of the tests of the duration of a crossfade. Values only:
/// no function lives here.
#pragma once

#include <chrono>
#include <string_view>

#include "core/quantity.hpp"

namespace dsp_ports::test {

/// The gain of a strip at its highest boost.
constexpr core::Level<core::ddB> kLoudestStrip{120};

/// How the fake delay logs a wait in milliseconds, before the number.
constexpr std::string_view kLoggedWaitMs = "delay.wait ";

/// What Radio to Bluetooth at 0 dB waits in all: 27 steps of four cells of
/// one millisecond each, and one millisecond between two steps.
constexpr std::chrono::milliseconds kUnityCrossfadeWaits{134};

/// The longest single wait of a crossfade: the settling of one safeload, or
/// the gap between two steps.
constexpr std::chrono::milliseconds kLongestFadeWait{1};

/// Time allowed for one transfer on the bus beside the waits: the longest
/// frame of a safeload is 7 bytes, 22 us at kAdauSpiClock, and as much again
/// for the driver. Not measured on a board.
constexpr std::chrono::microseconds kTransferAllowance{45};

/// Left for the command to reach the task and for the answer to come back:
/// one kDspServicePeriod of the tick that takes it.
constexpr std::chrono::milliseconds kTaskMargin{50};

/// The timeout is not larger than the need by more than this.
constexpr std::chrono::milliseconds kTimeoutSlack{20};

}  // namespace dsp_ports::test
