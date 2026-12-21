// uses-cert: stamp-file GOLD 5B18-25D0-E8FB-8A73
/// @file
/// Port to the pins that control the ADAU1452 start.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Reset and SELFBOOT lines of the chip.
// uses-cert: stamp GOLD 8C61-81B8-D4F4-83FB
class IDspPins {
public:
    /// Lets the concrete pins release their resources.
    virtual ~IDspPins() = default;

    /// Drives the reset line so that the chip is held in reset.
    virtual std::expected<void, DspError> holdReset() = 0;

    /// Lets the chip leave reset.
    virtual std::expected<void, DspError> releaseReset() = 0;

    /// Drives SELFBOOT low, so that the chip waits for SPI and does not load
    /// itself from an EEPROM.
    virtual std::expected<void, DspError> holdSelfBootLow() = 0;
};

}  // namespace dsp
