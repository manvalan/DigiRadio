// uses-cert: stamp-file GOLD 40F3-390C-46EF-5954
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
// uses-cert: stamp GOLD 7088-6618-1280-21F2
platform::PlatformError errorOf(Refusal barrier) noexcept
{
    if (barrier == Refusal::BatteryCritical) {
        return platform::PlatformError::BatteryCritical;
    }
    return barrier == Refusal::ChargeNotSafe
        ? platform::PlatformError::NotPowered
        : platform::PlatformError::Denied;
}

}  // namespace

// uses-cert: stamp GOLD AF79-2C8E-2327-18D3
platform::PlatformStatus AnalogControl::turnOn(
    const platform::ExplicitCommand& command, core::Instant<core::ms> now)
{
    const std::lock_guard held{commands_};
    const Refusal barrier = barrierTo(command.source());
    if (barrier != Refusal::None) {
        lastRefusal_ = barrier;
        return std::unexpected(errorOf(barrier));
    }
    const platform::PlatformStatus answer = enableThroughGate(command, now);
    lastRefusal_ = refusalOf(answer);
    return answer;
}

// uses-cert: stamp GOLD D184-1D45-7FC9-0645
Refusal AnalogControl::barrierTo(platform::CommandSource source) const noexcept
{
    if (charge_.failure()) {
        return Refusal::ChargeNotSafe;
    }
    if (preset_.battery.holdsAnalog()) {
        return Refusal::BatteryCritical;
    }
    const bool overPreset =
        source == platform::CommandSource::UserPreset && preset_.latch.spent();
    return overPreset ? Refusal::PresetSpent : Refusal::None;
}

// uses-cert: stamp GOLD A266-9056-FCA3-F886
platform::PlatformStatus AnalogControl::enableThroughGate(
    const platform::ExplicitCommand& command, core::Instant<core::ms> now)
{
    const platform::PlatformResult<platform::PowerChange> answer =
        gate_.enableAnalog(command, now);
    if (!answer.has_value()) {
        return std::unexpected(answer.error());
    }
    if (*answer == platform::PowerChange::PoweredOn) {
        lastOrigin_ = originOf(command.source());
    }
    if (command.source() == platform::CommandSource::UserPreset) {
        preset_.latch.spend();
    }
    return {};
}

// uses-cert: stamp GOLD 65D9-44F1-41C6-9F69
platform::PlatformStatus AnalogControl::turnOff(
    const platform::ExplicitCommand& command)
{
    const std::lock_guard held{commands_};
    if (platform::isPersonCommand(command.source())) {
        preset_.latch.spend();
    }
    return gate_.shutDown();
}

// uses-cert: stamp GOLD CF5B-48EC-B3DA-BA84
AnalogStatus AnalogControl::state(core::Instant<core::ms> now) const
{
    return AnalogStatus{powerAt(now), lastRefusal_, lastOrigin_,
                        preset_.preference.current()};
}

// uses-cert: stamp GOLD 5889-2FCF-2E2D-62C2
AnalogState AnalogControl::powerAt(
    core::Instant<core::ms> now) const noexcept
{
    if (!gate_.analogEnabled()) {
        return AnalogState::Off;
    }
    return gate_.mayUseAnalogPins(now) ? AnalogState::On
                                         : AnalogState::Settling;
}

}  // namespace power
