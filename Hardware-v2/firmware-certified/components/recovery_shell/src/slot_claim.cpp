// uses-cert: stamp-file GOLD F2FB-F658-E35E-DDD3
/// @file
/// One atomic cell.

#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 2F68-63A3-5857-0019
bool SlotClaim::claim(FlashUser user) noexcept
{
    FlashUser free = FlashUser::Nobody;
    return holder_.compare_exchange_strong(free, user);
}

// uses-cert: stamp GOLD BB56-5F15-D5E8-5214
void SlotClaim::release(FlashUser user) noexcept
{
    holder_.compare_exchange_strong(user, FlashUser::Nobody);
}

// uses-cert: stamp GOLD F8E2-84BA-FCFA-E6D1
FlashUser SlotClaim::holder() const noexcept
{
    return holder_.load();
}

}  // namespace recovery_shell
