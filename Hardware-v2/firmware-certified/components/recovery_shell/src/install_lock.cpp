// uses-cert: stamp-file GOLD C99A-C1D0-74E5-6FD5
/// @file
/// Gate and claim, taken and given back together.

#include "recovery_shell/install_lock.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 3D89-57E4-0A3F-3B15
InstallLock::InstallLock(platform::AnalogGate& gate,
                         SlotClaim& claim) noexcept
    : gate_(gate), claim_(claim)
{
}

// uses-cert: stamp GOLD 5695-33E8-35DC-2C18
InstallLock::~InstallLock()
{
    release();
}

// uses-cert: stamp GOLD 3141-0468-A1F6-220C
void InstallLock::take() noexcept
{
    if (held_ || gate_.otaLocked() || !claim_.claim(FlashUser::Installer)) {
        return;
    }
    gate_.lockForOta();
    held_ = true;
}

// uses-cert: stamp GOLD F88A-4AAF-28FF-0CF4
void InstallLock::release() noexcept
{
    if (!held_) {
        return;
    }
    gate_.unlockAfterOta();
    claim_.release(FlashUser::Installer);
    held_ = false;
}

// uses-cert: stamp GOLD C54A-7F76-301D-C865
bool InstallLock::takenByOthers() const noexcept
{
    return !held_ && (gate_.otaLocked() ||
                      claim_.holder() != FlashUser::Nobody);
}

}  // namespace recovery_shell
