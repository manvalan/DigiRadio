// uses-cert: stamp-file GOLD D7E6-11A1-723E-1B80
/// @file
/// Keeps the charge off while a fault is present and for a while after.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "power/charge_decision.hpp"
#include "power/charger_status.hpp"

namespace power {

/// Whether a fault that forbids the charge is present.
enum class FaultPresence : std::uint8_t {
    /// The faults were read and none forbids the charge.
    Absent,
    /// One is present, or the faults could not be read.
    Present,
};

/// Looks at the present faults only: a thermal or safety-timer CHRG_FAULT,
/// BAT_FAULT, an NTC that is not normal and the watchdog. No reading, after
/// a failed bus transfer, counts as a fault.
[[nodiscard]] FaultPresence chargeFaultPresence(
    const std::optional<FaultReading>& faults) noexcept;

/// Remembers a fault for kFaultCooling after the first reading without it.
// uses-cert: stamp GOLD 8B60-0E69-C3D6-A4BE
class FaultHold {
public:
    /// Takes the reading of one round. A clock that went back starts the
    /// cooling again.
    void observe(FaultPresence presence, core::Instant<core::ms> now) noexcept;

    /// Whether the last reading still holds the charge at this time: Fault,
    /// FaultCooling or None.
    [[nodiscard]] ChargeHoldReason holdAt(
        core::Instant<core::ms> now) const noexcept;

private:
    /// Whether the previous round saw a fault.
    FaultPresence last_{FaultPresence::Absent};
    /// First round without the fault; empty when nothing is cooling.
    std::optional<core::Instant<core::ms>> clearedAt_{};
};

}  // namespace power
