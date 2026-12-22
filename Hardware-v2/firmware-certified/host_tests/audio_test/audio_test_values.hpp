// uses-cert: stamp-file GOLD E920-A839-2028-1167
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

}  // namespace atest::fakes
