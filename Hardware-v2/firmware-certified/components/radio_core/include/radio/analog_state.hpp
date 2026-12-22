// uses-cert: stamp-file GOLD 280A-422E-27E7-1D0A
/// @file
/// The questions the radio asks about the analog section of the board.
#pragma once

#include "core/power_epoch.hpp"

namespace radio {

/// Whether the analog section is powered. The radio only reads it: powering
/// the section is the job of the power rails, on an explicit command.
// uses-cert: stamp GOLD 77D0-28EF-C124-8572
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
