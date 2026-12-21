// uses-cert: stamp-file GOLD 30E6-40C3-8B7B-2C4F
/// @file
/// The analog gate as the other chapters see it.
#pragma once

#include "boot/clock.hpp"
#include "dsp/analog_power.hpp"
#include "platform/analog_gate.hpp"
#include "svc/source_ports.hpp"

namespace analog_views {

/// Answers the analog ports of the services and of the DSP from the gate, so
/// that there is one rule: on means that the pins may be used now. Off while
/// the domain settles and from the moment a shutdown withdraws the pins. It
/// switches nothing.
// uses-cert: stamp GOLD 34F6-0A9C-98AF-16D2
class AnalogGateView final : public svc::IAnalogStatus,
                             public dsp::IAnalogPower {
public:
    /// Both must outlive the view.
    // uses-cert: stamp GOLD 4303-C014-65F4-51D3
    AnalogGateView(const platform::AnalogGate& gate,
                   const boot::IClock& clock) noexcept
        : gate_{gate}, clock_{clock}
    {
    }

    /// True when the analog pins may be used now.
    [[nodiscard]] bool analogOn() const override;

private:
    const platform::AnalogGate& gate_;
    const boot::IClock& clock_;
};

}  // namespace analog_views
