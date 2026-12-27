// uses-cert: stamp-file GOLD 71B9-6B6F-70BC-F2B0
/// @file
/// Values of the adapter tests, kept here so that the test sources hold no
/// number.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>

#include "api/audio_views.hpp"
#include "core/eq_stage.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

namespace dsp_ports::test {

/// Digits of the program digest a passed DSP check tells.
constexpr std::size_t kShownHashDigits = 8;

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

/// What the app sees of program v6: the fixed subsonic filter, then five
/// flat bands, to the decimals of the JSON.
constexpr api::EqBandView kShownBands[] = {
    {0, 25, 0.707, true},      {0, 103, 1, false},
    {0, 369, 1, false},     {0, 1128, 1, false},
    {0, 3169, 1, false},    {0, 7414, 1, false}};

/// Level of both enhancements as the program ships them: bypassed.
constexpr std::uint8_t kShownLevel = 0;

/// Reads of the profile made to show that none reaches the bus.
constexpr std::size_t kRepeatedReads = 100;

/// A band of the profile that a test changes: a peaking stage.
constexpr std::size_t kChangedBand = 2;

/// A band of a sound profile, in the units of core and in those of the DSP.
constexpr core::Quantity<core::Hz> kProfileHz{1000};
constexpr core::Quantity<core::percent> kProfileQ{141};
constexpr core::Quantity<core::ddB> kProfileGain{-35};
constexpr double kProfileHzAsked = 1000;
constexpr double kProfileQAsked = 1.41;
constexpr double kProfileGainDb = -3.5;

/// Levels of a source and calibrations of an input, and the trims they give.
constexpr core::Quantity<core::ddB> kSourceLevel{-60};
constexpr double kSourceLevelDb = -6.0;
constexpr core::Quantity<core::ddB> kCalibrationUp{60};
constexpr core::Quantity<core::ddB> kLevelUp{80};
constexpr core::Quantity<core::ddB> kCalibrationDown{-10};
constexpr core::Quantity<core::ddB> kLevelBottom{-240};
constexpr double kTrimTopDb = 12.0;
constexpr double kTrimBottomDb = -24.0;

/// Bass intensity of a source, in percent of the compiled one.
constexpr core::Quantity<core::percent> kSourceBass{150};

/// Stage that holds a free band in the profile of the tests.
constexpr std::uint8_t kFreeBandStage = 7;
constexpr std::uint8_t kProfileBandStage = 3;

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

/// Longest waits agreed for the steps of a change of source: mute, route and
/// unmute each; the profile, inside the 400 ms of its port; the volume.
constexpr std::chrono::milliseconds kAgreedSwitchWait{250};

/// Longest wait the route command is given, the one that crosses.
constexpr std::chrono::milliseconds kAgreedRouteWait{430};
constexpr std::chrono::milliseconds kAgreedProfileWait{380};
constexpr std::chrono::milliseconds kAgreedProfileBound{400};
constexpr std::chrono::milliseconds kAgreedVolumeWait{800};

/// Time the services give the ports of one change of source.
constexpr std::chrono::milliseconds kSourceChangeBudget{2000};

/// How late a waiting thread may wake on a loaded host.
constexpr std::chrono::milliseconds kWakeSlack{100};

/// Words a test leaves in the master volume, to see they are not written.
constexpr std::int32_t kVolumeMarkLeft = 0x00123456;
constexpr std::int32_t kVolumeMarkRight = 0x00234567;

/// Trim cell of the left channel of the ESP32 input.
constexpr std::uint16_t kTrimEsp32LeftCell = 1343;

/// Reapplications raced against changes of source.
constexpr std::size_t kConcurrentReapplies = 20;

/// Wait of one command whose answer comes late, the delay of an answer
/// inside it, and how much past it the call may return on a loaded host.
constexpr std::chrono::milliseconds kReplyWait{200};
constexpr std::chrono::milliseconds kReplyDelay{60};
constexpr std::chrono::milliseconds kReplySlack{300};

/// Readings taken, and periods run, by two tasks at once.
constexpr int kConcurrentReads = 500;

/// The answer of a task that takes most of the provisional 700 ms of the
/// bands; answers still inside the waits of the route (430 ms) and of the
/// volume (800 ms) but past the shorter waits of the other commands; and
/// those past the waits of the route and of the volume, within 900 ms.
constexpr std::chrono::milliseconds kSlowBandsAnswer{550};
constexpr std::chrono::milliseconds kSlowRouteAnswer{350};
constexpr std::chrono::milliseconds kSlowVolumeAnswer{600};
constexpr std::chrono::milliseconds kPastRouteWait{600};
constexpr std::chrono::milliseconds kPastVolumeWait{850};

/// An answer past the wait of a sound command (180 ms) and inside the wait
/// of a switch command (250 ms).
constexpr std::chrono::milliseconds kPastSoundWait{215};

/// An answer past the first wait of a curve command (700 ms).
constexpr std::chrono::milliseconds kPastCurveWait{900};

/// An answer past the first wait of a curve command and the longest second
/// wait of the profile together (1130 ms).
constexpr std::chrono::milliseconds kPastProfileConfirm{1200};

/// Second wait of a test of a late command, and the delay, past kReplyWait,
/// of an answer that comes inside it.
constexpr std::chrono::milliseconds kConfirmPatience{400};
constexpr std::chrono::milliseconds kPastReplyWait{300};

/// Least room the "dsp" health member leaves in its share at its worst.
constexpr std::size_t kDspSectionSpareBytes = 30;

}  // namespace dsp_ports::test
