// uses-cert: stamp-file GOLD C99A-C1D0-74E5-6FD5
/// @file
/// Gate and claim, taken and given back together.

#include "recovery_shell/install_lock.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD CDA3-9D70-80D6-2F92
InstallLock::InstallLock(platform::AnalogGate& gate,
                         SlotClaim& claim) noexcept
    : gate_(gate), claim_(claim)
{
}

// uses-cert: stamp GOLD 3AB4-A1DB-FA2A-1238
InstallLock::~InstallLock()
{
    release();
}

// uses-cert: stamp GOLD 2BD5-BAF1-27EE-B8DC
void InstallLock::take() noexcept
{
    if (held_ || gate_.otaLocked() || !claim_.claim(FlashUser::Installer)) {
        return;
    }
    gate_.lockForOta();
    held_ = true;
}

// uses-cert: stamp GOLD 727D-63FB-B222-B7CF
void InstallLock::release() noexcept
{
    if (!held_) {
        return;
    }
    gate_.unlockAfterOta();
    claim_.release(FlashUser::Installer);
    held_ = false;
}

// uses-cert: stamp GOLD EFD6-9AB9-946C-B105
bool InstallLock::takenByOthers() const noexcept
{
    return !held_ && (gate_.otaLocked() ||
                      claim_.holder() != FlashUser::Nobody);
}

}  // namespace recovery_shell
