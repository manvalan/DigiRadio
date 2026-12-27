// uses-cert: stamp-file GOLD 8EF3-F594-08C5-AB68
/// @file
/// What is known of the power parts after a round of readings.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "power/charger_measurements.hpp"
#include "power/charger_status.hpp"
#include "power/i_battery_fitment.hpp"
#include "power/max17048.hpp"
#include "power/power_alert.hpp"

namespace power {

/// What is known of the charger.
enum class ChargerHealth : std::uint8_t {
    /// Its status was read and holds no present fault; a fault that was
    /// only latched does not count.
    Ok,
    /// Its status was read and holds a present fault.
    Fault,
    /// It was not read.
    Unknown,
};

/// What a round read of a charger that answered.
// uses-cert: stamp GOLD 6F89-ACC1-FC0F-3F55
struct ChargerReading {
    /// Charge phase, input and faults.
    ChargerStatus status;
    /// VBUS_GD; nothing when it could not be read.
    std::optional<VbusPresence> vbus{};
    /// Results of the conversion of the round before; nothing while there
    /// is none, or when it could not be read.
    std::optional<ChargerMeasurements> measured{};
    /// Thermal regulation and input limits; nothing when not read.
    std::optional<ChargerRegulation> regulation{};
    /// The instant of the round that read it, so that a reader can tell an
    /// old reading from a fresh one.
    core::Instant<core::ms> takenAt{core::Delay<core::ms>{0}};
};

/// State of the power parts at the last poll. Before the first one,
/// everything is Unknown.
// uses-cert: stamp GOLD 646F-7F57-442D-219B
struct PowerStatus {
    /// Health of the charger.
    ChargerHealth charger{ChargerHealth::Unknown};
    /// What is known of the gauge.
    GaugePresence gauge{GaugePresence::Unknown};
    /// Why the gauge was not read; None before the first poll too.
    GaugeFault gaugeFault{GaugeFault::None};
    /// Battery level; only a Present gauge gives one.
    std::optional<BatteryLevel> level{};
    /// State of PWR_ALERT.
    AlertState alert{AlertState::Unknown};
    /// What the charger said; nothing while it is Unknown.
    std::optional<ChargerReading> reading{};
    /// Declared battery, as the charger follows it.
    BatteryFitted battery{BatteryFitted::No};
};

}  // namespace power
