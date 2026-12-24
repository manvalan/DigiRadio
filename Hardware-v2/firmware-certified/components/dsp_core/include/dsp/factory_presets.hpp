// uses-cert: stamp-file GOLD E81C-C8B9-D795-1061
/// @file
/// The presets the radio ships with. Pure functions.
#pragma once

#include "dsp/eq_preset.hpp"

namespace dsp {

/// The curve of that factory preset: ten peaks at the ISO octave centres.
[[nodiscard]] EqCurve factoryCurve(FactoryPreset which);

/// That factory preset with its fixed name.
[[nodiscard]] EqPreset factoryPreset(FactoryPreset which);

}  // namespace dsp
