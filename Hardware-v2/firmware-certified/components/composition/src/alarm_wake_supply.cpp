// uses-cert: stamp-file GOLD 5288-7588-B3E7-AB99
/// @file
/// The power-on of an alarm and its giving back.

#include "composition/alarm_wake_supply.hpp"

namespace composition {

// uses-cert: stamp GOLD C2FF-D46B-D16A-BE71
AlarmWakeSupply::AlarmWakeSupply(const WakeSupplyParts& parts) noexcept
    : parts_{parts}
{
}

// uses-cert: stamp GOLD 2F2F-80E0-B0B5-B90E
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

// uses-cert: stamp GOLD D670-7767-B84B-6807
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

// uses-cert: stamp GOLD AE07-13C5-9A90-65CF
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

// uses-cert: stamp GOLD 76F0-2D8F-9A3A-F661
std::expected<void, svc::WakeSupplyError> AlarmWakeSupply::release()
{
    if (!owned_ || !stillOurs(parts_.clock.now())) {
        owned_.reset();
        return {};
    }
    // The token stays until the domain is off, so that a second release
    // tries again (condition 11.1: the analog returns as it was).
    if (!parts_.control.turnOff(*owned_)) {
        return std::unexpected(svc::WakeSupplyError::Failed);
    }
    owned_.reset();
    return {};
}

// uses-cert: stamp GOLD 06E2-F94F-92A6-BC9B
void AlarmWakeSupply::handOver() noexcept
{
    owned_.reset();
}

// uses-cert: stamp GOLD 6056-45C9-8032-B41E
bool AlarmWakeSupply::stillOurs(core::Instant<core::ms> now) const
{
    // The origin changes only when the domain goes from off to on: another
    // origin means somebody else powered it after the alarm.
    const power::AnalogStatus domain = parts_.control.state(now);
    return domain.state != power::AnalogState::Off
        && domain.lastOrigin == power::PowerOrigin::Alarm;
}

}  // namespace composition
