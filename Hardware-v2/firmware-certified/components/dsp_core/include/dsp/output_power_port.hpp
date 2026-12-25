// uses-cert: stamp-file GOLD A208-46B1-8BC7-F641
/// @file
/// Port that powers an output; only the optical one can be off.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"

namespace dsp::mixer {

/// Switches the power of an output.
// uses-cert: stamp GOLD 76F2-1768-6527-2812
class IOutputPowerSwitch {
public:
    /// Lets the concrete switch release its resources.
    virtual ~IOutputPowerSwitch() = default;

    /// Powers the output on or off.
    [[nodiscard]] virtual std::expected<void, DspError> set(
        MixerOutput output, OutputPower power) = 0;
};

}  // namespace dsp::mixer
