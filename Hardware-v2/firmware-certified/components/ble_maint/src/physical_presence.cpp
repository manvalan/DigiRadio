// uses-cert: stamp-file GOLD 0248-A471-5CA8-3E76
/// @file
/// Physical presence: a power-on boot, and the window right after it.

#include "ble_maint/physical_presence.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD E3DE-CAAA-7408-453B
PhysicalPresence::PhysicalPresence(const boot::IResetHistory& resets) noexcept
    : resets_(resets)
{
}

// uses-cert: stamp GOLD D9C9-F9AA-9D06-F154
bool PhysicalPresence::isPresent(std::uint64_t nowMs) const noexcept
{
    return resets_.lastReset() == boot::ResetKind::PowerOn &&
           nowMs < kRecoveryWindowMs;
}

}  // namespace ble_maint
