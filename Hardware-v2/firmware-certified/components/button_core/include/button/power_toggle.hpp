// uses-cert: stamp-file GOLD 1BFA-7EC3-F1AC-9B0E
/// @file
/// What a touch of the button does: the stop or the start of a person, by
/// where the analog domain stands.
#pragma once

#include <expected>

#include "api/listen_start.hpp"
#include "api/listen_stop.hpp"
#include "boot/wifi_roaming.hpp"
#include "button/button_types.hpp"
#include "platform/platform_error.hpp"
#include "power/i_analog_control.hpp"
#include "power/listening_types.hpp"

namespace button {

/// The standby an app may hold the radio in, as a touch sees it: the radio
/// is on and silent by a person's choice.
// uses-cert: stamp GOLD 484D-7DF1-19C5-02A7
class IStandbyWake {
public:
    /// Lets the concrete standby release its resources.
    virtual ~IStandbyWake() = default;

    /// Whether the radio is held in standby; changes nothing.
    [[nodiscard]] virtual bool held() const = 0;

    /// Leaves the standby, or says why it stays.
    [[nodiscard]] virtual std::expected<void, WakeRefusal> wake() = 0;

protected:
    /// Only concrete standbys are built; one is not copied.
    IStandbyWake() = default;
    IStandbyWake(const IStandbyWake&) = delete;
    IStandbyWake& operator=(const IStandbyWake&) = delete;
};

/// What a touch acts through. All of it outlives the toggle.
// uses-cert: stamp GOLD 81B3-3BD5-0111-F530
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
    /// The standby of the app.
    IStandbyWake& standby;
};

/// Turns a touch into the same stop or start the app asks. It has no
/// sequence of its own.
// uses-cert: stamp GOLD 0F2B-CDA8-4D03-1E36
class PowerToggle {
public:
    /// Takes the ports; touches nothing.
    explicit PowerToggle(const TogglePorts& ports) noexcept;

    /// Drops the touch during an update. A radio held in standby by the app
    /// wakes and plays. With the domain on it asks the stop; off, settling
    /// or muting to stop, the start of the last station: the last request
    /// wins.
    [[nodiscard]] ToggleOutcome onTap(core::Instant<core::ms> now);

private:
    /// Whether the touch means off: the domain on, with no stop under way.
    [[nodiscard]] bool wantsOff(core::Instant<core::ms> now) const;

    /// Whether the app, and not the mute of a stop, holds the standby.
    [[nodiscard]] bool heldByTheApp(core::Instant<core::ms> now) const;

    /// Asks the start, which a restart may refuse, then leaves the standby
    /// of the app.
    [[nodiscard]] ToggleOutcome wake(core::Instant<core::ms> now);

    /// Asks the start of the last station.
    [[nodiscard]] ToggleOutcome switchOn(core::Instant<core::ms> now);

    /// Asks the stop.
    [[nodiscard]] ToggleOutcome switchOff(core::Instant<core::ms> now);

    TogglePorts ports_;
};

}  // namespace button
