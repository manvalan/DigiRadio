// uses-cert: stamp-file GOLD AA29-FFD3-75A7-0272
/// @file
/// What the loader sends in place of parts of the DSP program image.
#pragma once

#include <optional>

#include "dsp/register_override.hpp"

namespace dsp {

/// The changes of one download. The values of the image they replace never
/// reach the chip.
// uses-cert: stamp GOLD 83D3-36CF-A852-ED97
struct ImagePatch {
    /// Register value this board needs, if any.
    std::optional<RegisterOverride> registerValue;
};

}  // namespace dsp
