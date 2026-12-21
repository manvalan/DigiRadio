// uses-cert: stamp-file GOLD 641D-B5FB-CD17-513B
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

// uses-cert: stamp GOLD 0AD7-E0C2-B376-43D9
platform::PlatformStatus AnalogControl::turnOn(
    const platform::ExplicitCommand& command, std::uint32_t nowMs)
{
    const std::lock_guard held{commands_};
    const Refusal barrier = barrierTo(command.source());
    if (barrier != Refusal::None) {
        lastRefusal_ = barrier;
        return std::unexpected(errorOf(barrier));
    }
    const platform::PlatformStatus answer = enableThroughGate(command, nowMs);
    lastRefusal_ = refusalOf(answer);
    return answer;
}

// uses-cert: stamp GOLD E287-4B8D-B347-93F9
Refusal AnalogControl::barrierTo(platform::CommandSource source) const noexcept
{
    if (charge_.failure()) {
        return Refusal::ChargeNotSafe;
    }
    const bool overPreset =
        source == platform::CommandSource::UserPreset && preset_.latch.spent();
    return overPreset ? Refusal::PresetSpent : Refusal::None;
}

// uses-cert: stamp GOLD 6241-0273-2C5B-0C89
platform::PlatformStatus AnalogControl::enableThroughGate(
    const platform::ExplicitCommand& command, std::uint32_t nowMs)
{
    const platform::PlatformResult<platform::PowerChange> answer =
        gate_.enableAnalog(command, nowMs);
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

// uses-cert: stamp GOLD 3645-CC32-E92F-C865
platform::PlatformStatus AnalogControl::turnOff(
    const platform::ExplicitCommand& command)
{
    const std::lock_guard held{commands_};
    if (platform::isPersonCommand(command.source())) {
        preset_.latch.spend();
    }
    return gate_.shutDown();
}

// uses-cert: stamp GOLD D387-D438-E633-AF29
AnalogStatus AnalogControl::state(std::uint32_t nowMs) const
{
    return AnalogStatus{powerAt(nowMs), lastRefusal_, lastOrigin_,
                        preset_.preference.current()};
}

// uses-cert: stamp GOLD 1EB6-5403-8BD1-52E1
AnalogState AnalogControl::powerAt(std::uint32_t nowMs) const noexcept
{
    if (!gate_.analogEnabled()) {
        return AnalogState::Off;
    }
    return gate_.mayUseAnalogPins(nowMs) ? AnalogState::On
                                         : AnalogState::Settling;
}

}  // namespace power
