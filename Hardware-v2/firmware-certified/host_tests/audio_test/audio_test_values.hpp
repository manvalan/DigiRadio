// uses-cert: stamp-file GOLD BF91-1B26-A245-62AE
/// @file
/// Values of the audio test tests. Values only.
#pragma once

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

namespace atest::fakes {

constexpr core::VolumeLevel kUserVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-200});
constexpr core::Level<core::ddBFS> kLoud{-40};
constexpr core::Level<core::ddBFS> kQuiet{-960};
/// Loud enough, but too little above the silence.
constexpr core::Level<core::ddBFS> kShallowQuiet{-300};
constexpr core::Level<core::ddBFS> kTooFaint{-500};

/// Just under the threshold of the speaker output.
constexpr std::int32_t kBelowSpeaker = -810;
/// Answer of the module after the settle and some polls.
constexpr core::Delay<core::ms> kLateReading{500};

/// What the ESP32 hears.
constexpr core::Level<core::ddBFS> kHeardRms{-230};
constexpr core::Level<core::ddBFS> kHeardTone{-200};

/// A volume a test starts from, other than kUserVolume.
constexpr core::VolumeLevel kOtherVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-550});
/// The quietest volume, as a downloaded program holds it.
constexpr core::VolumeLevel kSilentVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-800});
/// A signal that no retry puts back.
constexpr std::size_t kStuckForGood = 1000;
/// Looks at a program that takes a while to come back.
constexpr std::size_t kSomeLooks = 3;
/// More than the whole test may take.
constexpr core::Delay<core::ms> kTooLong{31000};
/// Meters armed by a run with every line: two, two, two and none.
constexpr std::size_t kMeasuresOfAFullRun = 6;

}  // namespace atest::fakes
