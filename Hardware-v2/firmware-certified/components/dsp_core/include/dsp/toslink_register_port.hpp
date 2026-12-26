// uses-cert: stamp-file GOLD 1400-23EC-E066-60C6
/// @file
/// Port to the transmitter enable of the optical output, and to nothing else.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/mix_strips.hpp"

namespace dsp::mixer {

/// Reads and writes SPDIF_TX_EN. Its only user is ToslinkPower: a host test
/// fails the build for another one.
// uses-cert: stamp GOLD D390-4FA2-8582-A5A6
class IToslinkEnableRegister {
public:
    /// Lets the concrete register release its resources.
    virtual ~IToslinkEnableRegister() = default;

    /// Whether the transmitter is enabled.
    [[nodiscard]] virtual std::expected<OutputPower, DspError> read() = 0;

    /// Enables or disables the transmitter.
    [[nodiscard]] virtual std::expected<void, DspError> write(
        OutputPower power) = 0;
};

}  // namespace dsp::mixer
