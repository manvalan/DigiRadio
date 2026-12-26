// uses-cert: stamp-file GOLD 22B4-DC39-A89B-0DD4
/// @file
/// USB or battery, as the last reading of the charger says.
#pragma once

#include "power/listening_types.hpp"
#include "power/power_status.hpp"

namespace composition {

/// Battery only when the charger says nothing feeds the board; a charger
/// that was not read counts as USB, so that nothing is switched off on a
/// guess.
[[nodiscard]] power::SupplyKind supplyOf(
    const power::PowerStatus& status) noexcept;

}  // namespace composition
