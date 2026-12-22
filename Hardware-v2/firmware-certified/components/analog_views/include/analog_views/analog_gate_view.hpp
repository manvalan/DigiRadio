// uses-cert: stamp-file GOLD 4D52-EAF5-EA76-899A
/// @file
/// The analog gate as the other chapters see it.
#pragma once

#include <cstdint>

#include "boot/analog_view.hpp"
#include "core/monotonic_clock.hpp"
#include "dsp/analog_power.hpp"
#include "platform/analog_gate.hpp"
#include "svc/source_ports.hpp"

namespace analog_views {

/// Answers the analog ports of the services, of the DSP and of the boot
/// confirmation from the gate, so that there is one rule: on means that the
/// pins may be used now. Off while the domain settles and from the moment a
/// shutdown withdraws the pins. It switches nothing.
// uses-cert: stamp GOLD 8941-B8DE-689E-D5F4
class AnalogGateView final : public svc::IAnalogStatus,
                             public dsp::IAnalogPower,
                             public boot::IAnalogView {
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

    /// How many times the gate was powered on, for the boot confirmation.
    [[nodiscard]] std::uint32_t powerCycles() const override;

    /// Which power-on of the gate is the current one.
    [[nodiscard]] core::PowerEpoch powerEpoch() const override;

private:
    const platform::AnalogGate& gate_;
    const core::IMonotonicClock& clock_;
};

}  // namespace analog_views
