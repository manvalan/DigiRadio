// uses-cert: stamp-file GOLD 1F85-8298-81C0-540E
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

}  // namespace dsp_ports::test
