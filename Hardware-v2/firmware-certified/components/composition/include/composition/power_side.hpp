// uses-cert: stamp-file GOLD A675-EFCE-F0E9-2DCF
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.
#pragma once

#include <optional>

#include "boot/boot_loop_guard.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/late_analog_control.hpp"
#include "core/periodic.hpp"
#include "platform/analog_gate.hpp"
#include "power/power_observers.hpp"
#include "power/analog_auto_policy.hpp"
#include "power/analog_control.hpp"
#include "power/boot_preset.hpp"
#include "power/charge_keeper.hpp"
#include "power/i_battery_fitment.hpp"
#include "power/max17048.hpp"
#include "power/power_alert.hpp"
#include "power/power_monitor.hpp"
#include "power/power_snapshot.hpp"

namespace composition {

/// The drivers and stores the power side is built over. All outlive it.
// uses-cert: stamp GOLD 1E5B-D660-AEE1-BACF
struct PowerParts {
    /// The charger, configured by the start-up.
    power::Bq25896& charger;
    /// The fuel gauge.
    power::Max17048& gauge;
    /// The alert line of the charger and the gauge.
    power::PowerAlert& alert;
    /// The declared battery.
    const power::IBatteryFitment& fitment;
    /// The enable of the analog domain.
    platform::AnalogGate& gate;
    /// The stored automatic power-on preference.
    const power::IAnalogPreference& preference;
    /// Where each tick publishes the power state.
    power::PowerSnapshotCell& snapshot;
};

/// What the start knows when the power side is built.
// uses-cert: stamp GOLD 350A-1D04-040D-1FA1
struct StartFacts {
    /// How the charger start-up ended.
    power::ChargeSafety charge;
    /// Verdict of the boot-loop guard.
    boot::GuardAction guard;
    /// Who is told every reading of the charger and of the gauge: the
    /// checks of the diagnostics. Nobody by default.
    power::PowerObservers observers{};
};

/// The parts that need the outcome of the start-up.
// uses-cert: stamp GOLD AF48-5317-A07C-81D6
struct PowerRuntime {
    /// Builds the keeper, the monitor and the control over the parts.
    PowerRuntime(const PowerParts& parts, power::BootPresetLatch& latch,
                 const StartFacts& facts) noexcept;

    /// Charges a declared battery only, and only after a safe start-up.
    power::ChargeKeeper keeper;
    /// Reads the charger and the gauge; runs the keeper first.
    power::PowerMonitor monitor;
    /// Switches the analog domain on a command or the boot preset.
    power::AnalogControl control;
    /// When the stored preference may power the domain on by itself.
    power::AnalogAutoPolicy autoPolicy;
};

/// The power side of the board: the routes are built over control() before
/// the start; start() builds the runtime once the charger start-up ended;
/// each tick of the services task polls the chips and applies the boot
/// preset when the policy allows it, once.
// uses-cert: stamp GOLD 1497-678A-0160-A769
class PowerSide final : public core::IPeriodic {
public:
    /// Takes the parts and the dispatcher; touches nothing.
    PowerSide(const PowerParts& parts,
              const commands::CommandDispatcher& dispatcher) noexcept;

    /// Builds the runtime from what the start knows and attaches the control
    /// of the routes to it. Called once, before the services task starts.
    void start(const StartFacts& facts);

    /// Records the end of the boot for the preset policy. Driver before
    /// start().
    [[nodiscard]] platform::PlatformStatus markBootComplete(
        core::Instant<core::ms> now);

    /// The analog control the routes use, valid before start().
    [[nodiscard]] power::IAnalogControl& control() noexcept;

    /// The power state for the health card and for the GET routes of the
    /// app: a whole copy per call, from any task. Valid before start().
    [[nodiscard]] const power::IPowerSnapshotSource& snapshots()
        const noexcept;

    /// Polls the chips, publishes the power state, then applies the boot
    /// preset if the policy allows it. Does nothing before start().
    void tick(core::Instant<core::ms> now) override;

private:
    /// Powers the domain on when the policy gives the boot preset token.
    void applyBootPreset(core::Instant<core::ms> now);

    PowerParts parts_;
    const commands::CommandDispatcher& dispatcher_;
    power::BootPresetLatch latch_;
    LateAnalogControl late_;
    std::optional<PowerRuntime> runtime_;
};

}  // namespace composition
