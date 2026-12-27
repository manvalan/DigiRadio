// uses-cert: stamp-file GOLD 91D9-AC2E-D56D-0D84
/// @file
/// The power-on of an alarm and its giving back.

#include "composition/alarm_wake_supply.hpp"

namespace composition {

// uses-cert: stamp GOLD D108-8D40-FBA8-87DC
AlarmWakeSupply::AlarmWakeSupply(const WakeSupplyParts& parts) noexcept
    : parts_{parts}
{
}

// uses-cert: stamp GOLD C256-4E29-EF31-360E
svc::WakeSupplyState AlarmWakeSupply::state() const
{
    const power::AnalogState domain =
        parts_.control.state(parts_.clock.now()).state;
    if (domain == power::AnalogState::On) {
        return svc::WakeSupplyState::On;
    }
    return domain == power::AnalogState::Settling
        ? svc::WakeSupplyState::Settling
        : svc::WakeSupplyState::Off;
}

// uses-cert: stamp GOLD 684A-DFF5-5A73-1042
std::expected<void, svc::WakeSupplyRefusal> AlarmWakeSupply::mayPowerOn(
    core::Instant<core::ms> now) const
{
    if (parts_.policy.mayAlarmPowerOn(now)) {
        return {};
    }
    // The policy answers only yes or no: the OTA lock is the one reason told
    // apart here. Delay, charge, guard and battery become Forbidden until A
    // gives the policy its reasons (AlarmPowerRefusal, approved 26/12).
    return std::unexpected(parts_.gate.otaLocked()
                               ? svc::WakeSupplyRefusal::Updating
                               : svc::WakeSupplyRefusal::Forbidden);
}

// uses-cert: stamp GOLD 1A85-8CD5-8BCA-FBE5
std::expected<void, svc::WakeSupplyError> AlarmWakeSupply::powerOn(
    core::Instant<core::ms> now)
{
    const bool wasOff =
        parts_.control.state(now).state == power::AnalogState::Off;
    const auto token = parts_.dispatcher.alarmPowerToken(parts_.policy, now);
    if (!token || !parts_.control.turnOn(*token, now)) {
        return std::unexpected(svc::WakeSupplyError::Failed);
    }
    if (wasOff && stillOurs(now)) {
        owned_ = token;
    }
    return {};
}

// uses-cert: stamp GOLD 25FB-0BD6-50AD-F14B
std::expected<void, svc::WakeSupplyError> AlarmWakeSupply::release()
{
    const std::optional<platform::ExplicitCommand> token = owned_;
    owned_.reset();
    if (!token || !stillOurs(parts_.clock.now())) {
        return {};
    }
    if (!parts_.control.turnOff(*token)) {
        return std::unexpected(svc::WakeSupplyError::Failed);
    }
    return {};
}

// uses-cert: stamp GOLD 4C05-042E-C221-D8A6
bool AlarmWakeSupply::stillOurs(core::Instant<core::ms> now) const
{
    // The origin changes only when the domain goes from off to on: another
    // origin means somebody else powered it after the alarm.
    const power::AnalogStatus domain = parts_.control.state(now);
    return domain.state != power::AnalogState::Off
        && domain.lastOrigin == power::PowerOrigin::Alarm;
}

}  // namespace composition
