// uses-cert: stamp-file GOLD 1CD1-9E2F-C0BF-1002
/// @file
/// The switch-off of a board without a gauge that runs on battery alone.
#pragma once

#include <optional>

#include "composition/quiet_sequence.hpp"
#include "core/periodic.hpp"
#include "power/gauge_at_start.hpp"
#include "power/power_status_cell.hpp"

namespace composition {

/// What the switch-off only reads. Both outlive it.
// uses-cert: stamp GOLD F340-8BF2-1429-3704
struct UnmanagedSensors {
    /// Whether the gauge answered since the boot.
    const power::GaugeAtStart& gauge;
    /// The charger reading of the last round: USB or battery.
    const power::PowerStatusCell& power;
};

/// Nothing watches the cell of a board whose gauge never answered, so no
/// low battery can be seen: after kUnmanagedOnBattery on battery alone the
/// radio goes off through the ordered switch-off, with the cause
/// BatteryUnmanaged. The preference stays, so a key or a play opens it
/// again; it acts once each time the input goes away.
// uses-cert: stamp GOLD F9D8-64D5-49DD-E609
class UnmanagedBatteryOff final : public core::IPeriodic {
public:
    /// Both outlive the switch-off.
    // uses-cert: stamp GOLD 1879-2E31-4F13-1047
    UnmanagedBatteryOff(const UnmanagedSensors& sensors,
                        QuietSequence& quiet) noexcept
        : sensors_{sensors}, quiet_{quiet}
    {
    }

    /// Reads once and begins the switch-off when the minute is over.
    void tick(core::Instant<core::ms> now) override;

private:
    /// True on battery alone, on a board that never saw its gauge.
    [[nodiscard]] bool unmanagedOnBattery() const;

    UnmanagedSensors sensors_;
    QuietSequence& quiet_;
    /// Since when the board runs unmanaged on battery; nothing on USB.
    std::optional<core::Instant<core::ms>> since_{};
    /// Whether this time on battery was already acted on.
    bool acted_{false};
};

}  // namespace composition
