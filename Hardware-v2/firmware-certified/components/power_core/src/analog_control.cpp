// uses-cert: stamp-file GOLD 2E56-FF25-FD4A-E556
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

}  // namespace

// uses-cert: stamp GOLD F274-368B-F926-B6BC
platform::PlatformStatus AnalogControl::turnOn(
    const platform::ExplicitCommand& command, std::uint32_t nowMs)
{
    if (charge_.failure()) {
        lastRefusal_ = Refusal::ChargeNotSafe;
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    const platform::PlatformStatus answer =
        gate_.enableAnalog(command, nowMs);
    lastRefusal_ = refusalOf(answer);
    return answer;
}

// uses-cert: stamp GOLD 7D65-6702-1958-E13E
platform::PlatformStatus AnalogControl::turnOff(
    const platform::ExplicitCommand& /*proof*/)
{
    return gate_.shutDown();
}

// uses-cert: stamp GOLD 99CC-4DF4-270B-207F
AnalogStatus AnalogControl::state(std::uint32_t nowMs) const
{
    return AnalogStatus{powerAt(nowMs), lastRefusal_};
}

// uses-cert: stamp GOLD C964-FCDD-F169-0C55
AnalogState AnalogControl::powerAt(std::uint32_t nowMs) const noexcept
{
    if (!gate_.analogEnabled()) {
        return AnalogState::Off;
    }
    return gate_.mayUseAnalogPins(nowMs) ? AnalogState::On
                                         : AnalogState::Settling;
}

}  // namespace power
