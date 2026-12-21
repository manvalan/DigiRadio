// uses-cert: stamp-file GOLD D036-11C8-CBC6-8624
/// @file
/// The questions the radio asks about the analog section of the board.
#pragma once

#include <cstdint>

namespace radio {

/// Whether the analog section is powered. The radio only reads it: powering
/// the section is the job of the power rails, on an explicit command.
// uses-cert: stamp GOLD 8B1D-B9AD-A001-F67D
class IAnalogState {
public:
    /// Lets the concrete state release its resources.
    virtual ~IAnalogState() = default;

    /// True while the section is on and settled.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// Grows at every power-on of the section, so that an off and on that
    /// went unseen still shows.
    [[nodiscard]] virtual std::uint32_t powerCycles() const = 0;
};

}  // namespace radio
