// uses-cert: stamp-file GOLD 740F-8A6C-7BE0-E0A4
/// @file
/// Values of the adapter tests, kept here so that the test sources hold no
/// number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "api/audio_views.hpp"
#include "core/unit_ranges.hpp"

namespace dsp_ports::test {

/// Volumes of a profile: the one asked, another for the second channel and
/// one above the range of the app.
constexpr double kAskedDb = -30.0;
constexpr double kOtherDb = -20.0;
constexpr double kTopDb = 12.0;
constexpr double kTooLoudDb = 12.1;

/// Silence as the chip reads it and as the app is shown it.
constexpr double kChipSilenceDb = -81.0;
constexpr double kShownSilenceDb = -96.0;

/// Differences from the shown sound: within and beyond what is tolerated.
constexpr double kToleratedOffset = 0.01;
constexpr double kRefusedOffset = 0.011;

/// Values that differ from the fixed equalizer and enhancements.
constexpr double kOtherGainDb = 3.0;
constexpr std::uint32_t kOtherCenterHz = 500;
constexpr double kOtherQ = 0.5;
constexpr std::uint8_t kSomeLevel = 40;

/// What the app sees of program v5: stage 0 high pass, stages 1 to 5
/// peaking, to the decimals of the JSON.
constexpr api::EqBandView kShownBands[] = {
    {0, 20, 0.705, true},      {-1.01, 103, 1, false},
    {0.13, 369, 1, false},     {-0.63, 1128, 1, false},
    {0.13, 3169, 1, false},    {0.5, 7414, 1, false}};

/// Level of both enhancements as the program runs them.
constexpr std::uint8_t kShownLevel = 100;

/// Reads of the profile made to show that none reaches the bus.
constexpr std::size_t kRepeatedReads = 100;

/// A level on a tenth of a dB, as the volume port takes it, the same in dB,
/// and the 8.24 word a volume cell holds for it.
constexpr core::VolumeLevel kAskedLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-305});
constexpr double kAskedLevelDb = -30.5;
constexpr std::int32_t kAskedLevelWord = 500864;

/// The quietest level of the radio and full scale, as levels and in dB.
constexpr core::VolumeLevel kQuietestLevel =
    core::VolumeLevel::fixed(core::VolumeRange::kMin);
constexpr core::VolumeLevel kFullScaleLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{0});
constexpr double kQuietestDb = -80.0;
constexpr double kFullScaleDb = 0.0;

/// Times each of two tasks sets the volume while the other does.
constexpr std::size_t kConcurrentSets = 20;

}  // namespace dsp_ports::test
