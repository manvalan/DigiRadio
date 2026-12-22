// uses-cert: stamp-file GOLD 6642-432F-B9A2-81C7
/// @file
/// Values used by the tests of the composition of the services.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace compose_test {

/// The instant of the first choice of the listener.
inline constexpr core::Delay<core::ms> kChoiceAt{1000};

/// The last instant at which that choice is still too young to be written.
inline constexpr core::Delay<core::ms> kTooEarlyToWrite{10999};

/// The instant at which it is written.
inline constexpr core::Delay<core::ms> kWriteDue{11000};

/// A chosen volume below the start-up ceiling, in dB.
inline constexpr int kChosenVolumeDb = -42;

/// The FM frequency of the last station, in kHz.
inline constexpr std::uint32_t kStationKhz = 101500;

}  // namespace compose_test
