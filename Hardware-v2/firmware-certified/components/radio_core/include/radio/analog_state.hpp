// uses-cert: stamp-file GOLD 4B03-4CCD-2315-A738
/// @file
/// The questions the radio asks about the analog section of the board.
#pragma once

#include "core/power_epoch.hpp"

namespace radio {

/// Whether the analog section is powered. The radio only reads it: powering
/// the section is the job of the power rails, on an explicit command.
// uses-cert: stamp GOLD 7B40-4B43-AA3A-C171
class IAnalogState {
public:
    /// Lets the concrete state release its resources.
    virtual ~IAnalogState() = default;

    /// True while the section is on and settled.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// Grows at every power-on of the section, so that an off and on that
    /// went unseen still shows.
    [[nodiscard]] virtual core::PowerEpoch powerCycles() const = 0;
};

}  // namespace radio
