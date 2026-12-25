// uses-cert: stamp-file GOLD 8A31-46E0-F28C-2F68
/// @file
/// One atomic cell.

#include "boot/safe_slot_arbiter.hpp"

namespace boot {

// uses-cert: stamp GOLD 2C72-A779-654A-81AD
bool SafeSlotArbiter::claim(SafeSlotUse use) noexcept
{
    SafeSlotUse free = SafeSlotUse::Free;
    return use_.compare_exchange_strong(free, use);
}

// uses-cert: stamp GOLD 034E-2EF8-D0FB-23FB
void SafeSlotArbiter::release(SafeSlotUse use) noexcept
{
    use_.compare_exchange_strong(use, SafeSlotUse::Free);
}

}  // namespace boot
