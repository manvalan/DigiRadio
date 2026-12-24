// uses-cert: stamp-file GOLD E649-65C6-45EB-7DE6
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#pragma once

#include <optional>

#include "boot/wifi_roaming.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/orderly_shutdown.hpp"
#include "core/point.hpp"
#include "power/battery_state.hpp"
#include "power/i_analog_control.hpp"
#include "power/low_battery_tracker.hpp"
#include "power/power_observers.hpp"
#include "power/power_status.hpp"
#include "power/shutdown_policy.hpp"
#include "svc/source_control.hpp"

namespace composition {

/// What the start gives the cut-off. Both outlive the power side.
// uses-cert: stamp GOLD 28CB-07EC-D381-867F
struct CutoffPorts {
    /// The standby every actor uses: it mutes.
    svc::IStandby& standby;
    /// Whether an update is being received.
    const boot::IOtaState& update;
    /// The shutdown on a battery that stays critical; without it the
    /// cut-off only mutes and powers the analog domain down.
    const ShutdownPorts* shutdown = nullptr;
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
/// command. With the shutdown ports it switches the board off once the
/// policy asks for it; the gate is closed during an update and during the
/// first kTrialShutdownGuard of an image in trial. It never powers anything
/// on.
// uses-cert: stamp GOLD 2D5A-BC59-002F-9575
class BatteryCutoff {
public:
    /// Takes its parts without touching them.
    BatteryCutoff(const CutoffPorts& ports, const AnalogOffPath& path,
                  const BatteryListeners& listeners,
                  power::Bq25896& charger) noexcept;

    /// One round over the last status of the monitor.
    void apply(const power::PowerStatus& status, core::Instant<core::ms> now);

private:
    /// Mute, then analog off, unless an update or nothing to shut.
    void shutDown(core::Instant<core::ms> now);

    /// Closes the BATFET on a round with input, gives the round to the
    /// policy and switches off when it asks.
    void switchOffIfDue(const power::PowerStatus& status,
                        power::BatteryState state,
                        core::Instant<core::ms> now);

    /// Open only for a critical battery, without an update, on a confirmed
    /// image or one in trial past kTrialShutdownGuard; the image is asked
    /// last, and any other answer of it closes the gate.
    [[nodiscard]] power::ShutdownGate gate(
        power::BatteryState state, core::Instant<core::ms> now) const;

    CutoffPorts ports_;
    AnalogOffPath path_;
    BatteryListeners listeners_;
    power::BatteryWatch watch_;
    power::ShutdownPolicy policy_;
    std::optional<OrderlyShutdown> orderly_;
};

}  // namespace composition
