// uses-cert: stamp-file GOLD 8500-9FBA-4DCF-F2AD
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

}  // namespace atest::fakes
