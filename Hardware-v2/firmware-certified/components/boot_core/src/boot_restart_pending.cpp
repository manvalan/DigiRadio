// uses-cert: stamp-file GOLD 9162-5CD3-E802-FC06
/// @file
/// The pending restart read from the boot control.

#include "boot/boot_restart_pending.hpp"

namespace boot {

// uses-cert: stamp GOLD 230B-59A5-998E-8EAC
BootRestartPending::BootRestartPending(const IBootControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD 18A1-3A24-488F-85BD
RestartPending BootRestartPending::pending() const noexcept
{
    return control_.restartState() == RestartState::Idle ? RestartPending::No
                                                        : RestartPending::Yes;
}

}  // namespace boot
