// uses-cert: stamp-file GOLD 4463-F449-AF20-E004
/// @file
/// Values used by the tests of the composition in main/.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

namespace glue_test {

/// Wait between two rounds of the services loop in the tests.
constexpr core::Delay<core::ms> kRound{500};

/// Rounds that cover the ten seconds before the analog power-on.
constexpr int kRoundsBeforeAnalog = 20;

/// Rounds many more than a restore needs to end or give up.
constexpr int kManyRounds = 40;

/// Rounds many more than every attempt at an unreachable ensemble takes.
constexpr int kRoundsToGiveUp = 400;

/// Rounds a cold DAB tune lasts in the tests, well within one attempt.
constexpr int kRoundsColdTune = 10;

/// Rounds the DSP and the radio take to be ready in the tests.
constexpr int kRoundsNotReady = 3;

/// The saved ensemble of the DAB station.
constexpr std::uint8_t kEnsemble = 12;

/// Its service and component.
constexpr std::uint32_t kService = 0x5201;
constexpr std::uint32_t kComponent = 4;

/// The FM station, in kHz.
constexpr std::uint32_t kFmKhz = 101500;

/// Another FM station, in kHz.
constexpr std::uint32_t kOtherFmKhz = 95500;

/// A channel a full FM scan is looking at.
constexpr std::uint32_t kScanChannelKhz = 87500;

/// A volume below the start-up ceiling and one above it, in dB.
constexpr double kQuietDb = -42.0;
constexpr double kLoudDb = -6.0;

/// The same as the levels the DSP is asked for.
constexpr auto kQuietLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-420});
constexpr auto kLoudLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-60});

/// How close the volume read back from the chip is to the one asked, in dB.
constexpr double kShownTolerance = 0.01;

/// The start-up ceiling.
constexpr auto kCeiling =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-300});

}  // namespace glue_test
