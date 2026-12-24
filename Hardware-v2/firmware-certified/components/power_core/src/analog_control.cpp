// uses-cert: stamp-file GOLD AE2A-7550-79D5-479B
/// @file
/// Rules of the explicit switching of the analog domain.
#include "power/analog_control.hpp"

namespace power {

namespace {

/// Why the gate refused to power the domain on.
// uses-cert: stamp GOLD DF86-93AA-6B24-FA31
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
// uses-cert: stamp GOLD 83DF-DBF1-0EAE-A5A0
PowerOrigin originOf(platform::CommandSource source) noexcept
{
    if (platform::isPersonCommand(source)) {
        return PowerOrigin::Command;
    }
    return source == platform::CommandSource::Alarm ? PowerOrigin::Alarm
                                                    : PowerOrigin::UserPreset;
}

/// The error a turn-on stopped before the gate answers with.
// uses-cert: stamp GOLD F61D-4F51-CB9B-D662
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

// uses-cert: stamp GOLD 9B42-1A3E-0377-5541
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

// uses-cert: stamp GOLD 4701-A279-4238-AF83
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

// uses-cert: stamp GOLD E39D-BDB8-553E-4768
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

// uses-cert: stamp GOLD 6332-4235-441D-3889
platform::PlatformStatus AnalogControl::turnOff(
    const platform::ExplicitCommand& command)
{
    const std::lock_guard held{commands_};
    if (platform::isPersonCommand(command.source())) {
        preset_.latch.spend();
    }
    return gate_.shutDown();
}

// uses-cert: stamp GOLD 3440-5E73-CB35-5351
AnalogStatus AnalogControl::state(core::Instant<core::ms> now) const
{
    return AnalogStatus{powerAt(now), lastRefusal_, lastOrigin_,
                        preset_.preference.current()};
}

// uses-cert: stamp GOLD CD72-B7D3-69CC-CCF6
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
