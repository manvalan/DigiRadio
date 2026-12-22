// uses-cert: stamp-file GOLD 3FD8-05B1-C6E7-2C99
/// @file
/// The analog gate as the other chapters see it.
#pragma once

#include "core/monotonic_clock.hpp"
#include "core/power_epoch.hpp"
#include "dsp/analog_power.hpp"
#include "platform/analog_gate.hpp"
#include "svc/source_ports.hpp"

namespace analog_views {

/// Answers the analog ports of the services and of the DSP from the gate, so
/// that there is one rule: on means that the pins may be used now. Off while
/// the domain settles and from the moment a shutdown withdraws the pins. It
/// switches nothing.
// uses-cert: stamp GOLD 4C3F-4858-9C48-F2C8
class AnalogGateView final : public svc::IAnalogStatus,
                             public dsp::IAnalogPower {
public:
    /// Both must outlive the view.
    // uses-cert: stamp GOLD 117E-84A5-A0BE-BD1E
    AnalogGateView(const platform::AnalogGate& gate,
                   const core::IMonotonicClock& clock) noexcept
        : gate_{gate}, clock_{clock}
    {
    }

    /// True when the analog pins may be used now.
    [[nodiscard]] bool analogOn() const override;

    /// The epoch of the last power-up of the domain by the gate.
    [[nodiscard]] core::PowerEpoch powerCycles() const override;

private:
    const platform::AnalogGate& gate_;
    const core::IMonotonicClock& clock_;
};

}  // namespace analog_views
