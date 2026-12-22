// uses-cert: stamp-file GOLD C061-6669-69FE-A616
/// @file
/// Values of the tests of service following, written by hand.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace radio_test {

/// The FM station the user listens to and two alternatives, in kHz.
constexpr core::Frequency<core::kHz> kHomeFm{98000};
constexpr core::Frequency<core::kHz> kBetterFm{99000};
constexpr core::Frequency<core::kHz> kOtherFm{100000};

/// The same, in the units of the chip.
constexpr std::uint16_t kHomeUnits = 9800;
constexpr std::uint16_t kBetterUnits = 9900;
constexpr std::uint16_t kOtherUnits = 10000;

/// A DAB channel and a service of the fake band on it.
constexpr std::size_t kHomeChannel = 5;
constexpr std::size_t kAwayChannel = 10;
constexpr std::uint32_t kAbsentSid = 0x9999;

}  // namespace radio_test
