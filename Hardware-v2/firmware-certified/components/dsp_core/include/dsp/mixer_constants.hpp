// uses-cert: stamp-file GOLD 57F6-C317-2223-23FF
/// @file
/// Sizes and fixed levels of the mixer. Values only: no function lives here.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace dsp {

/// Inputs of the mixer, and also its outputs.
constexpr std::size_t kMixerStripCount = 3;

/// Level an output of fixed level plays at.
constexpr core::Level<core::ddB> kFixedOutputLevel{0};

}  // namespace dsp
