// uses-cert: stamp-file GOLD E680-3D83-10C3-D12C
/// @file
/// The frequencies the boost of a curve is looked for at. Values only: no
/// function lives here.
#pragma once

#include "core/quantity.hpp"

namespace dsp {

/// Lowest point of the grid.
constexpr core::Frequency<core::Hz> kBoostGridLow{20};

/// Highest point of the grid.
constexpr core::Frequency<core::Hz> kBoostGridHigh{20000};

/// Points of the logarithmic grid in each octave.
constexpr int kBoostPointsPerOctave = 24;

/// Octaves that reach past the highest point, from the lowest.
constexpr int kBoostGridOctaves = 10;

/// Steps of the grid; those past the highest point stay on it.
constexpr int kBoostGridSteps = kBoostGridOctaves * kBoostPointsPerOctave;

/// Excess over a whole tenth of dB that is arithmetic noise, not boost.
constexpr double kBoostRoundingSlackTenths = 0.000001;

}  // namespace dsp
