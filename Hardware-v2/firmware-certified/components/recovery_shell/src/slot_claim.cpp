// uses-cert: stamp-file GOLD 3629-5CE6-0B47-F702
/// @file
/// Two atomic cells.

#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD F7FF-60D6-CBE5-04A0
bool SlotClaim::claim(FlashUser user) noexcept
{
    FlashUser free = FlashUser::Nobody;
    return holder_.compare_exchange_strong(free, user);
}

// uses-cert: stamp GOLD DE95-74B6-E5A1-2D3D
void SlotClaim::release(FlashUser user) noexcept
{
    holder_.compare_exchange_strong(user, FlashUser::Nobody);
}

// uses-cert: stamp GOLD 952D-8086-A00A-F1DD
FlashUser SlotClaim::holder() const noexcept
{
    return holder_.load();
}

// uses-cert: stamp GOLD 2D2E-43D1-9330-705C
void SlotClaim::announceInstaller() noexcept
{
    announced_.store(true);
}

// uses-cert: stamp GOLD 6510-738F-BED2-A681
void SlotClaim::withdrawInstaller() noexcept
{
    announced_.store(false);
}

// uses-cert: stamp GOLD 7AAF-5CE2-8BB5-CA46
bool SlotClaim::installing() const noexcept
{
    return announced_.load() || holder() == FlashUser::Installer;
}

}  // namespace recovery_shell
