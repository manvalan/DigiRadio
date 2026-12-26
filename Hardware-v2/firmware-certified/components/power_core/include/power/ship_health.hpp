// uses-cert: stamp-file GOLD 8497-4B91-C01C-6265
/// @file
/// The "ship" member of the power member of the health card.
#pragma once

#include <optional>
#include <string>

#include "power/ship_mode.hpp"

namespace power {

/// The trace as a JSON object: last (battery_shutdown, or
/// battery_shutdown_refused or cancelled when the sequence ended without
/// the cut), reason, state, step, reg09_before, reg09_after, vbus and
/// since_s. It is the last event, at its own instant (since_s of the boot
/// that wrote it), never the present state: nothing clears it. null with
/// no trace, which proves nothing either way.
[[nodiscard]] std::string shipHealthText(
    const std::optional<ShutdownTrace>& trace);

}  // namespace power
