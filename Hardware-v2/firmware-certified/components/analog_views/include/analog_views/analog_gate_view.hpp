// uses-cert: stamp-file GOLD C4D5-C10D-416D-8FD4
/// @file
/// The analog gate as the other chapters see it.
#pragma once

#include "boot/analog_view.hpp"
#include "core/monotonic_clock.hpp"
#include "core/power_epoch.hpp"
#include "dsp/analog_power.hpp"
#include "platform/analog_gate.hpp"
#include "platform/power_epoch_source.hpp"
#include "svc/source_ports.hpp"

namespace analog_views {

/// Answers the analog ports of the services, of the DSP, of the boot
/// confirmation and of the shared SPI host from the gate, so that there is
/// one rule: on means that the pins may be used now. Off while the domain
/// settles and from the moment a shutdown withdraws the pins. It switches
/// nothing.
// uses-cert: stamp GOLD 242E-A1F2-B355-D67B
class AnalogGateView final : public svc::IAnalogStatus,
                             public dsp::IAnalogPower,
                             public boot::IAnalogView,
                             public platform::IPowerEpochSource {
public:
    /// Both must outlive the view.
    // uses-cert: stamp GOLD DAFF-F5B2-715E-0734
    AnalogGateView(const platform::AnalogGate& gate,
                   const core::IMonotonicClock& clock) noexcept
        : gate_{gate}, clock_{clock}
    {
    }

    /// True when the analog pins may be used now.
    [[nodiscard]] bool analogOn() const override;

    /// Which power-on of the gate is the current one, for the services and the
    /// boot confirmation.
    [[nodiscard]] core::PowerEpoch powerEpoch() const override;

private:
    const platform::AnalogGate& gate_;
    const core::IMonotonicClock& clock_;
};

}  // namespace analog_views
