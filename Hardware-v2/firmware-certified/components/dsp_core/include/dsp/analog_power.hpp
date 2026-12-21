// uses-cert: stamp-file GOLD 43DB-2DB0-C92E-C98C
/// @file
/// Port that tells whether the analog supply of the board is on.
#pragma once

namespace dsp {

/// State of the analog supply. It is a query only: the DSP code never
/// switches that supply on.
// uses-cert: stamp GOLD 43C4-0991-AE6E-6309
class IAnalogPower {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IAnalogPower() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;
};

}  // namespace dsp
