// uses-cert: stamp-file GOLD 9FE8-3678-0E81-E64D
/// @file
/// Port to the pins that control the ADAU1452 start.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Reset and SELFBOOT lines of the chip.
// uses-cert: stamp GOLD E47C-999C-795A-9B99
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

    /// Stops driving SELFBOOT, so that the board pull-up sets it.
    virtual std::expected<void, DspError> releaseSelfBoot() = 0;

    /// Puts reset and SELFBOOT back to input without pull (high impedance),
    /// for a board whose chip supply is off: no 3.3 V is driven into it. The
    /// SPI lines belong to the shared bus and to the analog gate of the
    /// board, and are not handled here.
    virtual std::expected<void, DspError> releaseAll() = 0;
};

}  // namespace dsp
