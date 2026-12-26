// uses-cert: stamp-file GOLD CA9D-875A-7995-989D
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.
#pragma once

#include <optional>

#include "boot/boot_loop_guard.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/battery_cutoff.hpp"
#include "composition/late_analog_control.hpp"
#include "core/periodic.hpp"
#include "platform/analog_gate.hpp"
#include "power/power_observers.hpp"
#include "power/analog_auto_policy.hpp"
#include "power/analog_control.hpp"
#include "power/boot_preset.hpp"
#include "power/charge_keeper.hpp"
#include "power/charge_temperature.hpp"
#include "power/full_charge.hpp"
#include "power/full_mark.hpp"
#include "power/i_battery_fitment.hpp"
#include "power/gauge_at_start.hpp"
#include "power/gauge_keeper.hpp"
#include "power/die_calibration.hpp"
#include "power/max17048.hpp"
#include "power/power_alert.hpp"
#include "power/power_monitor.hpp"

namespace composition {

/// What the charge follows besides the faults. All outlive the power side.
// uses-cert: stamp GOLD E06D-2C9E-43DB-0608
struct ChargeConditions {
    /// The declared battery.
    const power::IBatteryFitment& fitment;
    /// The die of the ESP32, which stands in for the cell temperature.
    power::ICoreTemperature& temperature;
    /// The stored full charge.
    power::IFullChargeStore& fullCharge;
    /// Whether the gauge answered since the boot; told each round.
    power::GaugeAtStart& gaugeSeen;
    /// The factory calibration of the die, read once before the start.
    power::DieCalibration calibration{};
};

/// The drivers and stores the power side is built over. All outlive it.
// uses-cert: stamp GOLD A754-4195-31F1-A9CB
struct PowerParts {
    /// The charger, configured by the start-up.
    power::Bq25896& charger;
    /// The charge current the start-up asked for.
    power::ChargeLimit limit;
    /// The fuel gauge.
    power::Max17048& gauge;
    /// The alert line of the charger and the gauge.
    power::PowerAlert& alert;
    /// The declared battery and the die temperature.
    ChargeConditions conditions;
    /// The enable of the analog domain.
    platform::AnalogGate& gate;
    /// The stored automatic power-on preference.
    const power::IAnalogPreference& preference;
};

/// What the start knows when the power side is built.
// uses-cert: stamp GOLD F20D-1668-FC6E-FB73
struct StartFacts {
    /// How the charger start-up ended.
    power::ChargeSafety charge;
    /// Verdict of the boot-loop guard.
    boot::GuardAction guard;
    /// What a critical battery mutes, and the update it waits for.
    CutoffPorts cutoff;
    /// Who is told every reading of the charger and of the gauge: the
    /// checks of the diagnostics. Nobody by default.
    power::PowerObservers observers{};
};

/// What the power side remembers for the control it builds.
// uses-cert: stamp GOLD 9A67-4E2D-BFB8-DB8A
struct PowerLatches {
    /// Whether the boot preset is over.
    power::BootPresetLatch preset;
    /// Whether the battery holds the analog domain off.
    power::BatteryLatch battery;
};

/// The full mark of the power side and who is told its value.
// uses-cert: stamp GOLD 8C26-1935-A995-42BE
struct FullMarkWatch {
    /// Records the charge at each end of a charge.
    power::FullMark mark;
    /// Told the value at each tick; nobody by default.
    power::IFullChargeObserver* listener{nullptr};
};

/// The parts that need the outcome of the start-up.
// uses-cert: stamp GOLD AEBE-9A32-A9CE-1000
struct PowerRuntime {
    /// Builds the keeper, the monitor and the control over the parts.
    PowerRuntime(const PowerParts& parts, PowerLatches& latches,
                 const StartFacts& facts,
                 const commands::CommandDispatcher& dispatcher) noexcept;

    /// Charges a declared battery only, and only after a safe start-up.
    power::ChargeKeeper keeper;
    /// Keeps the gauge configured and its alert line free.
    power::GaugeKeeper gaugeKeeper;
    /// Reads the charger and the gauge; runs the keeper first.
    power::PowerMonitor monitor;
    /// Switches the analog domain on a command or the boot preset.
    power::AnalogControl control;
    /// When the stored preference may power the domain on by itself.
    power::AnalogAutoPolicy autoPolicy;
    /// Shuts the domain down while the battery is critical.
    BatteryCutoff cutoff;
    /// Reads the die once a round and keeps the verdict that holds the
    /// charge.
    power::DieWatch die;
};

/// The power side of the board: the routes are built over control() before
/// the start; start() builds the runtime once the charger start-up ended;
/// each tick of the services task reads the die temperature, polls the
/// chips, acts on a critical battery and applies the boot preset when the
/// policy allows it, once.
// uses-cert: stamp GOLD 6B5D-A4CD-9B0A-2FD2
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

    /// The battery latch, valid before start(): Unknown until the first
    /// round.
    [[nodiscard]] const power::BatteryLatch& battery() const noexcept;

    /// Polls the chips, acts on the battery, then applies the boot preset
    /// if the policy allows it. Does nothing before start().
    void tick(core::Instant<core::ms> now) override;

private:
    /// Gives the round of the monitor to the full mark and tells its value.
    void noteFullCharge();

    /// Reads the die once a round and tells the keeper, before it runs.
    void noteTemperature(core::Instant<core::ms> now);

    /// Powers the domain on when the policy gives the boot preset token.
    void applyBootPreset(core::Instant<core::ms> now);

    PowerParts parts_;
    const commands::CommandDispatcher& dispatcher_;
    PowerLatches latches_;
    LateAnalogControl late_;
    std::optional<PowerRuntime> runtime_;
    FullMarkWatch full_;
};

}  // namespace composition
