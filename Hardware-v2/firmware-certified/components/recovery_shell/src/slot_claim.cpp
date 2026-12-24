// uses-cert: stamp-file GOLD 6368-BE2F-82D9-8615
/// @file
/// One atomic cell.

#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 75BC-5C12-B180-6928
bool SlotClaim::claim(FlashUser user) noexcept
{
    FlashUser free = FlashUser::Nobody;
    return holder_.compare_exchange_strong(free, user);
}

// uses-cert: stamp GOLD D377-9861-0758-8269
void SlotClaim::release(FlashUser user) noexcept
{
    holder_.compare_exchange_strong(user, FlashUser::Nobody);
}

// uses-cert: stamp GOLD 52CE-A7C4-387F-2C25
FlashUser SlotClaim::holder() const noexcept
{
    return holder_.load();
}

}  // namespace recovery_shell
