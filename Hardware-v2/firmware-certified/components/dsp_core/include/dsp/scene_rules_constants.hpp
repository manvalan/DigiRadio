// uses-cert: stamp-file GOLD 5A2A-F79C-6D1E-0DB0
/// @file
/// Limits of the changes of a v6 scene. Values only: no function lives here.
#pragma once

#include "core/quantity.hpp"

namespace dsp::mixer::scene {

/// Highest level a request may give the speaker: the plan keeps its ceiling
/// at 0 dB, below the range of a strip and of core::VolumeRange.
constexpr core::Level<core::ddB> kSpeakerCeiling{0};

}  // namespace dsp::mixer::scene
