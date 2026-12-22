// uses-cert: stamp-file GOLD BE36-31F2-6A36-084A
/// @file
/// Physical presence: a power-on boot, and the window right after it.

#include "ble_maint/physical_presence.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 7F15-69E2-1752-CD27
PhysicalPresence::PhysicalPresence(const boot::IResetHistory& resets) noexcept
    : resets_(resets)
{
}

// uses-cert: stamp GOLD 49CF-A566-DBE4-76D8
bool PhysicalPresence::isPresent(core::Instant<core::ms> now) const noexcept
{
    return resets_.lastReset() == boot::ResetKind::PowerOn &&
           now.fromOrigin() < kRecoveryWindow;
}

}  // namespace ble_maint
