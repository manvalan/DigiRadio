// uses-cert: stamp-file GOLD 2821-EAA2-2DD6-8EA4
/// @file
/// Follows VBUS with the sleep of the Wi-Fi station: awake on an external
/// supply, the modem sleep on battery (R2b in elementi/rete-lenta-scheda1.md).
#pragma once

#include <optional>

#include "boot/station_power_save.hpp"
#include "core/periodic.hpp"
#include "power/charger_measurements.hpp"
#include "power/power_status.hpp"
#include "power/power_status_cell.hpp"

namespace composition {

/// The supply as the Wi-Fi sleep reads it from VBUS: External when present,
/// Battery when absent, nothing when the charger or VBUS was not read. Pure.
[[nodiscard]] std::optional<boot::SupplyKind> supplyOf(
    const power::PowerStatus& status) noexcept;

/// A step of the services loop, after the power side: reads the last round
/// of the charger and asks the station the sleep of that supply, only when
/// it changes. A refusal is asked again at the next step; the health reads
/// the sleep the driver holds.
// uses-cert: stamp GOLD 0B7C-ACFD-5898-EE86
class WifiSleepKeeper final : public core::IPeriodic {
public:
    /// Both outlive the keeper; nothing is asked yet.
    WifiSleepKeeper(const power::PowerStatusCell& power,
                    boot::IStationPowerSave& station) noexcept;

    /// Reads VBUS once and follows it.
    void tick(core::Instant<core::ms> now) override;

private:
    const power::PowerStatusCell& power_;
    boot::PowerSaveFollower follower_;
};

}  // namespace composition
