// uses-cert: stamp-file GOLD A490-5BD8-98D7-D92D
/// @file
/// Port to the power of the optical transmitter, and to nothing else.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/mix_strips.hpp"

namespace dsp::mixer {

/// Reads and writes TX_PWR, the power of the S/PDIF transmitter: off, its pin
/// is held low and the TOSLINK LED is dark. Its only user is ToslinkPower: a
/// host test fails the build for another one.
// uses-cert: stamp GOLD AD6C-8BEF-3EF0-FF85
class IToslinkPinRegister {
public:
    /// Lets the concrete register release its resources.
    virtual ~IToslinkPinRegister() = default;

    /// Whether the transmitter is powered.
    [[nodiscard]] virtual std::expected<OutputPower, DspError> read() = 0;

    /// Powers the transmitter on or off.
    [[nodiscard]] virtual std::expected<void, DspError> write(
        OutputPower power) = 0;
};

}  // namespace dsp::mixer
