// uses-cert: stamp-file GOLD 61E0-FB69-8AC1-8A87
/// @file
/// Port through which the command layer switches the analog domain.
#pragma once

#include "core/point.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/analog_status.hpp"

namespace power {

/// Switch of the analog domain that only a command token can operate.
// uses-cert: stamp GOLD 0C0E-7496-E35C-9218
class IAnalogControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~IAnalogControl() = default;

    /// Powers the analog domain on, or says why it may not.
    [[nodiscard]] virtual platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now) = 0;

    /// Powers the analog domain off. Never refused.
    [[nodiscard]] virtual platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) = 0;

    /// State of the domain, last refusal and origin, and the preference.
    /// Changes nothing.
    [[nodiscard]] virtual AnalogStatus state(
        core::Instant<core::ms> now) const = 0;

protected:
    /// Only concrete controls are built; a control is not copied.
    IAnalogControl() = default;
    IAnalogControl(const IAnalogControl&) = delete;
    IAnalogControl& operator=(const IAnalogControl&) = delete;
};

}  // namespace power
