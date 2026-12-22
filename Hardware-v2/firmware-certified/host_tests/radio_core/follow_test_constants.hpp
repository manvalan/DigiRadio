// uses-cert: stamp-file GOLD F2F8-626C-6665-23AC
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
namespace radio_test {

/// PI of the user's station and of another programme.
constexpr std::uint16_t kHomePi = 0x5201;
constexpr std::uint16_t kForeignPi = 0x5999;

/// AF codes of 99.0 and 100.0 MHz in one block: (kHz - 87500) / 100.
constexpr std::uint16_t kAfBoth = 0x737D;

/// Strengths in dBuV: weak station, too little gain, a good alternative.
constexpr std::uint8_t kWeakLevel = 9;
constexpr std::uint8_t kSmallGainLevel = 13;
constexpr std::uint8_t kGoodLevel = 30;
constexpr std::uint8_t kBestLevel = 40;

/// Turns enough to end any search.
constexpr std::size_t kSearchTurns = 20;

}  // namespace radio_test

namespace radio_test {

/// AUDIO_MUTE with both channels muted.
constexpr std::uint8_t kMutedValue = 3;

}  // namespace radio_test
