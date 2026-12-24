// uses-cert: stamp-file GOLD 58A1-35E4-C3E1-F4D6
/// @file
/// Physical presence: a power-on boot, and the window right after it.

#include "ble_maint/physical_presence.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 5CD4-AECE-2592-5E8A
PhysicalPresence::PhysicalPresence(const boot::IResetHistory& resets) noexcept
    : resets_(resets)
{
}

// uses-cert: stamp GOLD B076-7D64-6AAE-BDDD
bool PhysicalPresence::isPresent(core::Instant<core::ms> now) const noexcept
{
    return resets_.lastReset() == boot::ResetKind::PowerOn &&
           now.fromOrigin() < kRecoveryWindow;
}

}  // namespace ble_maint
