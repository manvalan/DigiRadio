// uses-cert: stamp-file GOLD 283D-E1C8-A967-5F59
/// @file
/// The pending restart read from the boot control.

#include "boot/boot_restart_pending.hpp"

namespace boot {

// uses-cert: stamp GOLD B40B-A2C5-7486-36B1
BootRestartPending::BootRestartPending(const IBootControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD B888-DCF9-5CFF-CC28
RestartPending BootRestartPending::pending() const noexcept
{
    return control_.restartState() == RestartState::Idle ? RestartPending::No
                                                        : RestartPending::Yes;
}

}  // namespace boot
