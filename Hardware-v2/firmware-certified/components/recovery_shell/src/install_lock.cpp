// uses-cert: stamp-file GOLD 9E03-F5F3-AD57-8154
/// @file
/// Gate and claim, taken and given back together.

#include "recovery_shell/install_lock.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 60EC-EB76-DACB-9DA4
InstallLock::InstallLock(platform::AnalogGate& gate,
                         SlotClaim& claim) noexcept
    : gate_(gate), claim_(claim)
{
}

// uses-cert: stamp GOLD 57BD-EDBD-B00E-0F28
InstallLock::~InstallLock()
{
    release();
}

// uses-cert: stamp GOLD 1995-3890-DE89-3C58
void InstallLock::take() noexcept
{
    if (held_ || gate_.otaLocked() || !claim_.claim(FlashUser::Installer)) {
        return;
    }
    gate_.lockForOta();
    held_ = true;
}

// uses-cert: stamp GOLD F79C-775C-46D5-1B54
void InstallLock::release() noexcept
{
    if (!held_) {
        return;
    }
    gate_.unlockAfterOta();
    claim_.release(FlashUser::Installer);
    held_ = false;
}

// uses-cert: stamp GOLD D5C7-9FDC-EB49-D7CC
bool InstallLock::takenByOthers() const noexcept
{
    return !held_ && (gate_.otaLocked() ||
                      claim_.holder() != FlashUser::Nobody);
}

}  // namespace recovery_shell
