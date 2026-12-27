// uses-cert: stamp-file GOLD 175A-5EAF-9CE1-9959
/// @file
/// The analog supply as the wake sequence of an alarm drives it: the policy
/// of the power-on of an alarm, its token and the control of the domain.
#pragma once

#include <expected>
#include <optional>

#include "commands/command_dispatcher.hpp"
#include "core/monotonic_clock.hpp"
#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "power/i_analog_auto_policy.hpp"
#include "power/i_analog_control.hpp"
#include "svc/alarm_wake_ports.hpp"

namespace composition {

/// What the supply of an alarm acts through. All of it outlives the supply.
// uses-cert: stamp GOLD DC9D-7315-3744-57FF
struct WakeSupplyParts {
    /// Gives the token of the alarm.
    const commands::CommandDispatcher& dispatcher;
    /// Whether an alarm may power the domain on.
    const power::IAnalogAutoPolicy& policy;
    /// The analog domain.
    power::IAnalogControl& control;
    /// The gate, for the OTA lock the policy also reads.
    const platform::AnalogGate& gate;
    /// The clock of the board, for where the domain stands.
    const core::IMonotonicClock& clock;
};

/// The supply of the wake sequence. Who switches it on switches it off:
/// only a power-on of the domain from Off made here is given back, with the
/// same token; a domain already powered, or powered again since by somebody
/// else, is never switched off. Only the services task calls powerOn and
/// release; any task may call the queries.
// uses-cert: stamp GOLD F10A-17EC-3D72-C5AF
class AlarmWakeSupply final : public svc::IWakeSupply {
public:
    /// Takes the parts; touches nothing.
    explicit AlarmWakeSupply(const WakeSupplyParts& parts) noexcept;

    /// Where the domain stands now.
    [[nodiscard]] svc::WakeSupplyState state() const override;

    /// Nothing when the policy lets an alarm power the domain on. Otherwise
    /// Updating while an OTA locks the gate, else Forbidden.
    [[nodiscard]] std::expected<void, svc::WakeSupplyRefusal> mayPowerOn(
        core::Instant<core::ms> now) const override;

    /// Switches the domain on with the token of the alarm, and keeps the
    /// token when the domain was Off. Failed without a token, or when the
    /// control refuses.
    [[nodiscard]] std::expected<void, svc::WakeSupplyError> powerOn(
        core::Instant<core::ms> now) override;

    /// Switches off the power-on kept here, if the domain is still the
    /// one the alarm powered; otherwise touches nothing and gives the token
    /// back. Failed when the control could not switch off: the token is
    /// kept, so a later release tries again.
    [[nodiscard]] std::expected<void, svc::WakeSupplyError> release()
        override;

    /// The radio the alarm woke is now the person's (TookOver): gives the
    /// token back without touching the domain, so no release switches the
    /// person's radio off. Becomes an override when the port has it (N6).
    void handOver() noexcept;

private:
    /// Whether the domain the alarm powered is still powered by it.
    [[nodiscard]] bool stillOurs(core::Instant<core::ms> now) const;

    WakeSupplyParts parts_;
    /// The token of the power-on made here, until it is given back.
    std::optional<platform::ExplicitCommand> owned_;
};

}  // namespace composition
