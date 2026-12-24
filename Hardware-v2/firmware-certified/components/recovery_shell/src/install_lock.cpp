// uses-cert: stamp-file GOLD 288A-0AF6-7F4E-652E
/// @file
/// Gate and claim, taken and given back together.

#include "recovery_shell/install_lock.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 66F6-C646-D5F7-19AC
InstallLock::InstallLock(platform::AnalogGate& gate,
                         SlotClaim& claim) noexcept
    : gate_(gate), claim_(claim)
{
}

// uses-cert: stamp GOLD 2581-35A7-0282-2242
InstallLock::~InstallLock()
{
    release();
}

// uses-cert: stamp GOLD 2F82-8814-A7CC-EC73
void InstallLock::take() noexcept
{
    if (held_ || gate_.otaLocked() || !claim_.claim(FlashUser::Installer)) {
        return;
    }
    gate_.lockForOta();
    held_ = true;
}

// uses-cert: stamp GOLD 7AC5-947A-953B-7A60
void InstallLock::release() noexcept
{
    if (!held_) {
        return;
    }
    gate_.unlockAfterOta();
    claim_.release(FlashUser::Installer);
    held_ = false;
}

// uses-cert: stamp GOLD 5D91-C5FE-BE4E-4B55
void InstallLock::announce() noexcept
{
    claim_.announceInstaller();
}

// uses-cert: stamp GOLD BDC3-9497-867D-BF72
void InstallLock::withdraw() noexcept
{
    claim_.withdrawInstaller();
}

// uses-cert: stamp GOLD A5FC-4008-6F8D-4810
bool InstallLock::takenByOthers() const noexcept
{
    return !held_ && (gate_.otaLocked() ||
                      claim_.holder() != FlashUser::Nobody);
}

}  // namespace recovery_shell
