// uses-cert: stamp-file GOLD 998D-F762-4A40-372F
/// @file
/// Values of the tests of service following, written by hand.
#pragma once

#include <array>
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

namespace radio_test {

/// Hard links: DAB service 0x0A01 and the FM PI 0x5201.
constexpr std::array<std::uint8_t, 25> kHomeLinking = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x14, 0x00, 0x02, 0x00, 0x01, 0x00, 0x82,
    0x01, 0x01, 0x0A, 0x00, 0x00, 0x02, 0x00, 0x92, 0x01, 0x01, 0x52, 0x00,
    0x00};

/// A hard link to the FM PI 0x5201 alone.
constexpr std::array<std::uint8_t, 17> kFmOnlyLinking = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x01, 0x00, 0x02, 0x00, 0x92,
    0x01, 0x01, 0x52, 0x00, 0x00};

/// No other ensemble carries the service.
constexpr std::array<std::uint8_t, 9> kNoEnsembles = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00};

/// The ensemble of channel 10 and FM 99.0 MHz.
constexpr std::array<std::uint8_t, 33> kAwayFrequencies = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x50, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x01, 0x52, 0x00,
    0x00, 0xC0, 0x9E, 0xE6, 0x05, 0xFF, 0x08, 0x00, 0x00};

/// Service of the fake band on the home channel.
constexpr std::uint32_t kHomeSid = 0x0501;
constexpr std::uint32_t kLinkedAwaySid = 0x0A01;

/// FIC qualities: lost, usable, good enough to return.
constexpr std::uint8_t kLostFic = 10;
constexpr std::uint8_t kUsableFic = 40;
constexpr std::uint8_t kFineFic = 90;

/// Turns of one second while listening, and of a step while searching.
constexpr std::size_t kListenTurns = 12;
constexpr std::size_t kHuntTurns = 80;

/// The opcodes of the three linking commands.
constexpr std::uint8_t kSeenLinking = 0xB7;
constexpr std::uint8_t kSeenOeServices = 0xC1;
constexpr std::uint8_t kSeenFreqInfo = 0xBF;

}  // namespace radio_test
