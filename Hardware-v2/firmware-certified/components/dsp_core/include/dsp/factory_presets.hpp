// uses-cert: stamp-file GOLD AA8C-ABB1-8F7B-AC6D
/// @file
/// The presets the radio ships with. Pure functions.
#pragma once

#include "dsp/eq_preset.hpp"

namespace dsp {

/// The curve of that factory preset: a low shelf, eight peaks and a high
/// shelf at the ISO octave centres.
[[nodiscard]] EqCurve factoryCurve(FactoryPreset which);

/// That factory preset with its fixed name.
[[nodiscard]] EqPreset factoryPreset(FactoryPreset which);

}  // namespace dsp
