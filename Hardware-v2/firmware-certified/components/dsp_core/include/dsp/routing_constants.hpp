// uses-cert: stamp-file GOLD 5478-2A87-21A6-7724
/// @file
/// The shares of an input that reach an output. Values only: no function
/// lives here.
#pragma once

#include "core/quantity.hpp"

namespace dsp::mixer {

/// Nothing of the input.
constexpr core::Ratio<core::percent> kShareOfNone{0};

/// Half of the input.
constexpr core::Ratio<core::percent> kShareOfHalf{50};

/// All of the input.
constexpr core::Ratio<core::percent> kShareOfWhole{100};

}  // namespace dsp::mixer
