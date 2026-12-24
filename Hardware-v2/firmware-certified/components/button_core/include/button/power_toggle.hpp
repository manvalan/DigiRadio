// uses-cert: stamp-file GOLD C421-A7DE-6716-5BD9
/// @file
/// What a touch of the button does: the stop or the start of a person, by
/// where the analog domain stands.
#pragma once

#include "api/listen_start.hpp"
#include "api/listen_stop.hpp"
#include "boot/wifi_roaming.hpp"
#include "button/button_types.hpp"
#include "platform/platform_error.hpp"
#include "power/i_analog_control.hpp"

namespace button {

/// What a touch acts through. All of it outlives the toggle.
// uses-cert: stamp GOLD AFAC-F662-80D4-0C15
struct TogglePorts {
    /// The start of a listening command.
    api::IListenStart& start;
    /// The stop of a person.
    api::IListenStop& stop;
    /// The analog domain, only asked.
    const power::IAnalogControl& analog;
    /// Whether an update is being received.
    const boot::IOtaState& update;
};

/// Turns a touch into the same stop or start the app asks. It has no
/// sequence of its own.
// uses-cert: stamp GOLD 8373-5A7C-0321-617D
class PowerToggle {
public:
    /// Takes the ports; touches nothing.
    explicit PowerToggle(const TogglePorts& ports) noexcept;

    /// Drops the touch during an update. With the domain on it asks the
    /// stop; off or settling, the start of the last station.
    [[nodiscard]] ToggleOutcome onTap(core::Instant<core::ms> now);

private:
    /// Asks the start of the last station.
    [[nodiscard]] ToggleOutcome switchOn(core::Instant<core::ms> now);

    /// Asks the stop.
    [[nodiscard]] ToggleOutcome switchOff(core::Instant<core::ms> now);

    TogglePorts ports_;
};

}  // namespace button
