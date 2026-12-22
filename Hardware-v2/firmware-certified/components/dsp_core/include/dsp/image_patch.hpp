// uses-cert: stamp-file GOLD 5558-A49E-5F47-5C90
/// @file
/// What the loader sends in place of parts of the DSP program image.
#pragma once

#include <optional>

#include "dsp/cell_override.hpp"
#include "dsp/register_override.hpp"

namespace dsp {

/// The changes of one download. The values of the image they replace never
/// reach the chip.
// uses-cert: stamp GOLD 1C23-8BFE-4516-7B13
struct ImagePatch {
    /// Register value this board needs, if any.
    std::optional<RegisterOverride> registerValue;
    /// Start word of a pair of parameter cells, if it is not the image's.
    std::optional<CellOverride> cells{};
};

}  // namespace dsp
