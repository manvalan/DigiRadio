// uses-cert: stamp-file GOLD 329E-3704-6BDB-EF81
/// @file
/// USB or battery, as the last reading of the charger says.
#pragma once

#include "power/listening_types.hpp"
#include "power/power_status.hpp"

namespace composition {

/// Battery only when no signal of the charger says that something feeds
/// the board: VBUS_STAT names no input (or OTG), PG_STAT is not good and
/// VBUS_GD is read clear. A charger not read, or VBUS_GD not read, counts
/// as USB, so that nothing is switched off on a guess. VBUS_STAT alone can
/// read 000 with an adapter attached (Verifica 1, PR 327).
[[nodiscard]] power::SupplyKind supplyOf(
    const power::PowerStatus& status) noexcept;

}  // namespace composition
