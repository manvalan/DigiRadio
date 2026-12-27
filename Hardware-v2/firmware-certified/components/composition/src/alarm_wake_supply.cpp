// uses-cert: stamp-file GOLD 328C-8433-566E-D07D
/// @file
/// The power-on of an alarm and its giving back.

#include "composition/alarm_wake_supply.hpp"

namespace composition {

// uses-cert: stamp GOLD 6F34-CB41-765E-7DE7
AlarmWakeSupply::AlarmWakeSupply(const WakeSupplyParts& parts) noexcept
    : parts_{parts}
{
}

// uses-cert: stamp GOLD CEDE-170C-8480-A65E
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

// uses-cert: stamp GOLD 3DAC-7EEF-42A1-CFCC
std::expected<void, svc::WakeSupplyRefusal> AlarmWakeSupply::mayPowerOn(
    core::Instant<core::ms> now) const
{
    if (parts_.policy.mayAlarmPowerOn(now)) {
        return {};
    }
    // The OTA lock is read from the gate, the source the policy reads. The
    // sound view's Ota reads the update state instead; should the two ever
    // disagree, this answer wins, because step 1 comes before the sound.
    // The policy answers only yes or no: the OTA lock is the one reason told
    // apart here. Delay, charge, guard and battery become Forbidden until A
    // gives the policy its reasons (AlarmPowerRefusal, approved 26/12).
    return std::unexpected(parts_.gate.otaLocked()
                               ? svc::WakeSupplyRefusal::Updating
                               : svc::WakeSupplyRefusal::Forbidden);
}

// uses-cert: stamp GOLD 9D0B-9370-F007-55AD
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

// uses-cert: stamp GOLD 4BA3-D6CD-E53A-4880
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

// uses-cert: stamp GOLD EC12-A305-F4F0-1570
void AlarmWakeSupply::handOver() noexcept
{
    owned_.reset();
}

// uses-cert: stamp GOLD 1EFC-CA3F-F05A-38B9
bool AlarmWakeSupply::stillOurs(core::Instant<core::ms> now) const
{
    // The origin changes only when the domain goes from off to on: another
    // origin means somebody else powered it after the alarm.
    const power::AnalogStatus domain = parts_.control.state(now);
    return domain.state != power::AnalogState::Off
        && domain.lastOrigin == power::PowerOrigin::Alarm;
}

}  // namespace composition
