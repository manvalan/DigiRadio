// uses-cert: stamp-file GOLD F51F-2531-747B-A583
/// @file
/// The question the radio asks about the analog section of the board.
#pragma once

namespace radio {

/// Whether the analog section is powered. The radio only reads it: powering
/// the section is the job of the power rails, on an explicit command.
// uses-cert: stamp GOLD 18F0-8150-0869-C606
class IAnalogState {
public:
    /// Lets the concrete state release its resources.
    virtual ~IAnalogState() = default;

    /// True while the section is on and settled.
    [[nodiscard]] virtual bool analogOn() const = 0;
};

}  // namespace radio
