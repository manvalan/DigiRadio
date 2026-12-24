// uses-cert: stamp-file GOLD F8B9-1C54-AAE5-7104
/// @file
/// Port that tells whether the analog supply of the board is on.
#pragma once

namespace dsp {

/// State of the analog supply. It is a query only: the DSP code never
/// switches that supply on.
// uses-cert: stamp GOLD 4307-0FF1-C1ED-82BD
class IAnalogPower {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IAnalogPower() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;
};

}  // namespace dsp
