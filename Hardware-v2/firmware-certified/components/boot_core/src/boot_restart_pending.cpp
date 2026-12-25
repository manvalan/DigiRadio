// uses-cert: stamp-file GOLD D5A2-E13F-27E5-8707
/// @file
/// The pending restart read from the boot control.

#include "boot/boot_restart_pending.hpp"

namespace boot {

// uses-cert: stamp GOLD 32D2-7E8A-7CB6-B54B
BootRestartPending::BootRestartPending(const IBootControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD 93AD-E291-BC5E-3B4E
core::RestartPending BootRestartPending::pending() const noexcept
{
    const bool idle = control_.restartState() == RestartState::Idle;
    return idle ? core::RestartPending::No : core::RestartPending::Yes;
}

}  // namespace boot
