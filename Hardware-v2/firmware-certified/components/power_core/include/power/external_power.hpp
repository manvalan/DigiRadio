// uses-cert: stamp-file GOLD 1549-14F9-4632-FC4B
/// @file
/// Whether an external supply feeds the board, as the last fresh reading of
/// the charger says (tasto-lungo-sonno.md, section 3, point 2).
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "power/power_status.hpp"

namespace power {

/// What is known of the external supply.
enum class ExternalPower : std::uint8_t {
    /// The charger sees a USB host, an adapter or an input it cannot name.
    Present,
    /// The charger sees no input, or runs its own boost output.
    Absent,
    /// No reading, or none younger than kExternalPowerFresh: who decides
    /// counts it as a battery once its wait is over.
    Unknown,
};

/// The external supply at that instant, from the reading in the status.
[[nodiscard]] ExternalPower externalPowerOf(
    const PowerStatus& status, core::Instant<core::ms> now) noexcept;

}  // namespace power
