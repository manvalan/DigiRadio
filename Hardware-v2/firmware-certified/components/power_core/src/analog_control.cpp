// uses-cert: stamp-file GOLD 5CA0-BE71-BFD9-7EA3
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

}  // namespace

// uses-cert: stamp GOLD 1077-4E0F-9F7B-E3D1
platform::PlatformStatus AnalogControl::turnOn(
    const platform::ExplicitCommand& command, std::uint32_t nowMs)
{
    if (charge_.failure()) {
        lastRefusal_ = Refusal::ChargeNotSafe;
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    const platform::PlatformStatus answer = enableThroughGate(command, nowMs);
    lastRefusal_ = refusalOf(answer);
    return answer;
}

// uses-cert: stamp GOLD 7A31-7AEE-AD03-1355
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

// uses-cert: stamp GOLD 7CC2-B374-39EA-4B09
platform::PlatformStatus AnalogControl::turnOff(
    const platform::ExplicitCommand& /*proof*/)
{
    return gate_.shutDown();
}

// uses-cert: stamp GOLD 8E42-3C08-8EBE-73F2
AnalogStatus AnalogControl::state(std::uint32_t nowMs) const
{
    return AnalogStatus{powerAt(nowMs), lastRefusal_, lastOrigin_,
                        preference_.current()};
}

// uses-cert: stamp GOLD 2D66-1DF6-62B4-BE7B
AnalogState AnalogControl::powerAt(std::uint32_t nowMs) const noexcept
{
    if (!gate_.analogEnabled()) {
        return AnalogState::Off;
    }
    return gate_.mayUseAnalogPins(nowMs) ? AnalogState::On
                                         : AnalogState::Settling;
}

}  // namespace power
