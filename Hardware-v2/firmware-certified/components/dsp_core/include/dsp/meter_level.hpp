// uses-cert: stamp-file GOLD A192-C57D-0DB4-71A8
/// @file
/// The reading of a level meter as a level below full scale.
#pragma once

#include "core/quantity.hpp"
#include "dsp/param_word.hpp"

namespace dsp {

/// The level of the linear 8.24 magnitude a meter cell holds, rounded to a
/// tenth of a dB; the sign is ignored. Never below kMeterFloor, which is
/// also the level of a zero word.
[[nodiscard]] core::Level<core::ddBFS> meterLevel(ParamWord reading);

}  // namespace dsp
