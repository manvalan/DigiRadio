// uses-cert: stamp-file GOLD 2EB3-564F-5D82-D624
/// @file
/// Rules of the explicit switching of the analog domain.
#include "power/analog_control.hpp"

namespace power {

namespace {

/// Why the gate refused to power the domain on.
// uses-cert: stamp GOLD 47ED-7417-4C2F-A97A
Refusal refusalOf(const platform::PlatformStatus& answer) noexcept
{
    if (answer.has_value()) {
        return Refusal::None;
    }
    return answer.error() == platform::PlatformError::OtaInProgress
        ? Refusal::Ota
        : Refusal::PinError;
}

/// The origin health reports for a power-on from this source.
// uses-cert: stamp GOLD DDD3-C7B0-598D-1AD4
PowerOrigin originOf(platform::CommandSource source) noexcept
{
    if (platform::isPersonCommand(source)) {
        return PowerOrigin::Command;
    }
    return source == platform::CommandSource::Alarm ? PowerOrigin::Alarm
                                                    : PowerOrigin::UserPreset;
}

/// The error a turn-on stopped before the gate answers with.
// uses-cert: stamp GOLD F5FF-8414-6A50-D2C7
platform::PlatformError errorOf(Refusal barrier) noexcept
{
    return barrier == Refusal::ChargeNotSafe
        ? platform::PlatformError::NotPowered
        : platform::PlatformError::Denied;
}

}  // namespace

// uses-cert: stamp GOLD 2663-F743-E9C8-C075
platform::PlatformStatus AnalogControl::turnOn(
    const platform::ExplicitCommand& command, std::uint32_t nowMs)
{
    const Refusal barrier = barrierTo(command.source());
    if (barrier != Refusal::None) {
        lastRefusal_ = barrier;
        return std::unexpected(errorOf(barrier));
    }
    const platform::PlatformStatus answer = enableThroughGate(command, nowMs);
    lastRefusal_ = refusalOf(answer);
    if (answer.has_value()
        && command.source() == platform::CommandSource::UserPreset) {
        preset_.latch.spend();
    }
    return answer;
}

// uses-cert: stamp GOLD 529B-9B40-8993-6256
Refusal AnalogControl::barrierTo(platform::CommandSource source) const noexcept
{
    if (charge_.failure()) {
        return Refusal::ChargeNotSafe;
    }
    const bool overPreset =
        source == platform::CommandSource::UserPreset && preset_.latch.spent();
    return overPreset ? Refusal::PresetSpent : Refusal::None;
}

// uses-cert: stamp GOLD 5BBE-30E4-D366-DE3C
platform::PlatformStatus AnalogControl::enableThroughGate(
    const platform::ExplicitCommand& command, std::uint32_t nowMs)
{
    const bool wasOn = gate_.analogEnabled();
    const platform::PlatformStatus answer =
        gate_.enableAnalog(command, nowMs);
    if (answer.has_value() && !wasOn) {
        lastOrigin_ = originOf(command.source());
    }
    return answer;
}

// uses-cert: stamp GOLD E232-503E-A127-D868
platform::PlatformStatus AnalogControl::turnOff(
    const platform::ExplicitCommand& command)
{
    if (platform::isPersonCommand(command.source())) {
        preset_.latch.spend();
    }
    return gate_.shutDown();
}

// uses-cert: stamp GOLD 25CB-5C12-CCA3-85BC
AnalogStatus AnalogControl::state(std::uint32_t nowMs) const
{
    return AnalogStatus{powerAt(nowMs), lastRefusal_, lastOrigin_,
                        preset_.preference.current()};
}

// uses-cert: stamp GOLD 0E61-71CD-A499-3A1F
AnalogState AnalogControl::powerAt(std::uint32_t nowMs) const noexcept
{
    if (!gate_.analogEnabled()) {
        return AnalogState::Off;
    }
    return gate_.mayUseAnalogPins(nowMs) ? AnalogState::On
                                         : AnalogState::Settling;
}

}  // namespace power
