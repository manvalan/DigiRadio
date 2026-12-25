// uses-cert: stamp-file GOLD A8D6-1891-FB7D-42BE
/// @file
/// Port to the stored automatic power-on preference of the analog domain.
#pragma once

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/analog_status.hpp"

namespace power {

/// The person's automatic power-on preference. It is Off unless a person's
/// command stored On.
// uses-cert: stamp GOLD 4FA7-18F1-B2D3-8ACE
class IAnalogPreference {
public:
    /// Lets the concrete store release its resources.
    virtual ~IAnalogPreference() = default;

    /// The stored preference; Off when none is stored or it cannot be read.
    /// Changes nothing.
    [[nodiscard]] virtual AutoPreference current() const = 0;

    /// Stores the preference. Denied unless a person is sending the command:
    /// On only over HTTP or at the button, Off also over BLE.
    [[nodiscard]] virtual platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        AutoPreference preference) = 0;

protected:
    /// Only concrete stores are built; a store is not copied.
    IAnalogPreference() = default;
    IAnalogPreference(const IAnalogPreference&) = delete;
    IAnalogPreference& operator=(const IAnalogPreference&) = delete;
};

}  // namespace power
