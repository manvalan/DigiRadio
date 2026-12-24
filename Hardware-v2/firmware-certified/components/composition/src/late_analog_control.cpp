// uses-cert: stamp-file GOLD 415B-87A1-E8AA-C3C3
/// @file
/// The analog control the routes are built over before the start makes the
/// real one.

#include "composition/late_analog_control.hpp"

#include <expected>

namespace composition {

// uses-cert: stamp GOLD AFEA-0B20-EB3B-A2B3
void LateAnalogControl::attach(power::IAnalogControl& control) noexcept
{
    control_ = &control;
}

// uses-cert: stamp GOLD 8790-B445-C09C-C8ED
platform::PlatformStatus LateAnalogControl::turnOn(
    const platform::ExplicitCommand& command, core::Instant<core::ms> now)
{
    if (control_ == nullptr) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return control_->turnOn(command, now);
}

// uses-cert: stamp GOLD F510-075E-DE16-024B
platform::PlatformStatus LateAnalogControl::turnOff(
    const platform::ExplicitCommand& command)
{
    if (control_ == nullptr) {
        return {};
    }
    return control_->turnOff(command);
}

// uses-cert: stamp GOLD E201-2985-1C68-B094
power::AnalogStatus LateAnalogControl::state(
    core::Instant<core::ms> now) const
{
    if (control_ == nullptr) {
        return power::AnalogStatus{.state = power::AnalogState::Off,
                                   .lastRefusal = power::Refusal::None,
                                   .lastOrigin = power::PowerOrigin::None,
                                   .autoPreference =
                                       preference_.current()};
    }
    return control_->state(now);
}

}  // namespace composition
