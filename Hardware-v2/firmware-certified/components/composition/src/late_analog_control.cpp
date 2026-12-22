// uses-cert: stamp-file GOLD B2FB-F3E6-21FF-8C31
/// @file
/// The analog control the routes are built over before the start makes the
/// real one.

#include "composition/late_analog_control.hpp"

#include <expected>

namespace composition {

// uses-cert: stamp GOLD DED7-5B52-1CC4-18E6
void LateAnalogControl::attach(power::IAnalogControl& control) noexcept
{
    control_ = &control;
}

// uses-cert: stamp GOLD A6A3-0BCA-5DFB-E286
platform::PlatformStatus LateAnalogControl::turnOn(
    const platform::ExplicitCommand& command, core::Instant<core::ms> now)
{
    if (control_ == nullptr) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return control_->turnOn(command, now);
}

// uses-cert: stamp GOLD 8FB7-493A-C19E-C17C
platform::PlatformStatus LateAnalogControl::turnOff(
    const platform::ExplicitCommand& command)
{
    if (control_ == nullptr) {
        return {};
    }
    return control_->turnOff(command);
}

// uses-cert: stamp GOLD 3355-00CA-BE1F-1E6A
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
