// uses-cert: stamp-file GOLD 0482-6144-719A-D7F0
/// @file
/// The cable from the reading of the charger.
#pragma once

#include "power/power_status.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// The cable from VBUS_GD of the last round of the power task: Unknown
/// when the charger or VBUS_GD was not read. Pure.
[[nodiscard]] CableState cableOf(const power::PowerStatus& status) noexcept;

}  // namespace usb
