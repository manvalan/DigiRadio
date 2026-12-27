// uses-cert: stamp-file GOLD 986A-6C24-CEAB-D6D4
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
    /// The charger sees a USB host, an adapter or an input it cannot name,
    /// and calls it good (PG_STAT): it feeds the board.
    Present,
    /// The charger sees no input, runs its own boost output, or sees an
    /// input that is not good: the battery feeds the board.
    Absent,
    /// No reading, or none younger than kExternalPowerFresh: who decides
    /// counts it as a battery once its wait is over.
    Unknown,
};

/// The external supply at that instant, from the reading in the status.
[[nodiscard]] ExternalPower externalPowerOf(
    const PowerStatus& status, core::Instant<core::ms> now) noexcept;

}  // namespace power
