// uses-cert: stamp-file GOLD 58A5-DD10-8771-3EF1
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
#include "svc/source_control.hpp"

namespace composition {

/// What the start gives the cut-off. Both outlive the power side.
// uses-cert: stamp GOLD 1298-2DBE-16E4-42E1
struct CutoffPorts {
    /// The standby every actor uses: it mutes.
    svc::IStandby& standby;
    /// Whether an update is being received.
    const boot::IOtaState& update;
};

/// The way of the analog off command. All outlive the cut-off.
// uses-cert: stamp GOLD E32C-9745-092D-ACB5
struct AnalogOffPath {
    /// The command layer, which alone makes the token.
    const commands::CommandDispatcher& dispatcher;
    /// The control the analog routes use too.
    power::IAnalogControl& control;
};

/// Who is told the state of the battery.
// uses-cert: stamp GOLD 70C0-DEBE-6E20-55DA
struct BatteryListeners {
    /// Read by the analog control before a power-on.
    power::BatteryLatch& latch;
    /// Told each round, for health; nobody when null.
    power::IBatteryObserver* observer = nullptr;
};

/// Watches the battery each tick. While it is critical and the domain is
/// powered, and no update is running, it mutes and then sends the analog off
/// command. It never powers anything on.
// uses-cert: stamp GOLD EFC3-E8E2-BB5C-ADBC
class BatteryCutoff {
public:
    /// Takes its parts without touching them.
    // uses-cert: stamp GOLD B91E-C6BE-3675-F524
    BatteryCutoff(const CutoffPorts& ports, const AnalogOffPath& path,
                  const BatteryListeners& listeners) noexcept
        : ports_{ports}, path_{path}, listeners_{listeners}
    {
    }

    /// One round over the last status of the monitor.
    void apply(const power::PowerStatus& status, core::Instant<core::ms> now);

private:
    /// Mute, then analog off, unless an update or nothing to shut.
    void shutDown(core::Instant<core::ms> now);

    CutoffPorts ports_;
    AnalogOffPath path_;
    BatteryListeners listeners_;
    power::BatteryWatch watch_;
};

}  // namespace composition
