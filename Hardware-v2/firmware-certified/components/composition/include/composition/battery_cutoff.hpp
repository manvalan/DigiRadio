// uses-cert: stamp-file GOLD 5843-E65C-4CDC-2D36
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "commands/command_dispatcher.hpp"
#include "core/point.hpp"
#include "power/battery_state.hpp"
#include "power/i_analog_control.hpp"
#include "power/low_battery_tracker.hpp"
#include "power/power_observers.hpp"
#include "power/power_status.hpp"
#include "svc/sleep_ports.hpp"
#include "svc/sound_hold_port.hpp"
#include "svc/source_control.hpp"

namespace composition {

/// What the start gives the cut-off. All outlive the power side.
// uses-cert: stamp GOLD 78C8-74EE-8675-9692
struct CutoffPorts {
    /// The standby every actor uses: it mutes.
    svc::IStandby& standby;
    /// Whether an update is being received.
    const boot::IOtaState& update;
    /// The sleep timer the switch-off ends.
    svc::ISleepControl& sleep;
    /// Holds the sound while the standby is taken, until the user wakes it.
    svc::ISoundHold& standbyHold;
};

/// The way of the analog off command. All outlive the cut-off.
// uses-cert: stamp GOLD 2300-9A2F-5C91-C94A
struct AnalogOffPath {
    /// The command layer, which alone makes the token.
    const commands::CommandDispatcher& dispatcher;
    /// The control the analog routes use too.
    power::IAnalogControl& control;
};

/// Who is told the state of the battery.
// uses-cert: stamp GOLD FBCB-94DB-1A80-71A7
struct BatteryListeners {
    /// Read by the analog control before a power-on.
    power::BatteryLatch& latch;
    /// Told each round, for health; nobody when null.
    power::IBatteryObserver* observer = nullptr;
};

/// Watches the battery each tick. While it is critical and the domain is
/// powered, and no update is running, it mutes and then sends the analog off
/// command. It never powers anything on.
// uses-cert: stamp GOLD ABBA-57FA-806C-F858
class BatteryCutoff {
public:
    /// Takes its parts without touching them.
    // uses-cert: stamp GOLD DBC9-322A-AB2F-09FD
    BatteryCutoff(const CutoffPorts& ports, const AnalogOffPath& path,
                  const BatteryListeners& listeners) noexcept
        : ports_{ports}, path_{path}, listeners_{listeners}
    {
    }

    /// One round over the last status of the monitor.
    void apply(const power::PowerStatus& status, core::Instant<core::ms> now);

private:
    /// Hold the sound, mute, analog off, then end the sleep timer; nothing
    /// during an update or with the domain off.
    void shutDown(core::Instant<core::ms> now);

    CutoffPorts ports_;
    AnalogOffPath path_;
    BatteryListeners listeners_;
    power::BatteryWatch watch_;
};

}  // namespace composition
