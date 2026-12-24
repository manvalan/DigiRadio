// uses-cert: stamp-file GOLD 051E-1563-C031-ECA6
/// @file
/// The boot control with the read-only view of its pending restart.
#pragma once

#include "boot/boot_restart_pending.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_restart_api.hpp"
#include "boot_shell/idf_boot_control.hpp"

namespace firmware {

/// The boot control and the view of the restart it has been asked for.
// uses-cert: stamp GOLD 07FC-AA1D-EDEB-87C1
struct BootSwitch {
    /// Builds the control over the seams and the view over the control.
    // uses-cert: stamp GOLD D5C0-E020-65F4-7E6A
    BootSwitch(boot_shell::IEspOtaApi& ota,
               boot_shell::IEspDeferredRestart& restart) noexcept
        : control(ota, restart)
    {
    }

    /// Boot control: select, confirm, reject, restart.
    boot_shell::IdfBootControl control;
    /// Whether the board is about to reboot, asked before anything starts.
    boot::BootRestartPending restartPending{control};
};

}  // namespace firmware
