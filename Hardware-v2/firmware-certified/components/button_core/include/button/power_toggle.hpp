// uses-cert: stamp-file GOLD 38D2-44E0-EEBB-DFB8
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
#include "power/listening_types.hpp"

namespace button {

/// What a touch acts through. All of it outlives the toggle.
// uses-cert: stamp GOLD 9EC2-E9B6-4854-ECC9
struct TogglePorts {
    /// The start of a listening command.
    api::IListenStart& start;
    /// The stop of a person.
    api::IListenStop& stop;
    /// The analog domain, only asked.
    const power::IAnalogControl& analog;
    /// Whether an update is being received.
    const boot::IOtaState& update;
    /// Where the listening stands, only asked.
    const power::IListeningView& listening;
};

/// Turns a touch into the same stop or start the app asks. It has no
/// sequence of its own.
// uses-cert: stamp GOLD 337A-1B4C-3561-B254
class PowerToggle {
public:
    /// Takes the ports; touches nothing.
    explicit PowerToggle(const TogglePorts& ports) noexcept;

    /// Drops the touch during an update. With the domain on it asks the
    /// stop; off, settling or muting to stop, the start of the last
    /// station: the last request wins.
    [[nodiscard]] ToggleOutcome onTap(core::Instant<core::ms> now);

private:
    /// Whether the touch means off: the domain on, with no stop under way.
    [[nodiscard]] bool wantsOff(core::Instant<core::ms> now) const;

    /// Asks the start of the last station.
    [[nodiscard]] ToggleOutcome switchOn(core::Instant<core::ms> now);

    /// Asks the stop.
    [[nodiscard]] ToggleOutcome switchOff(core::Instant<core::ms> now);

    TogglePorts ports_;
};

}  // namespace button
