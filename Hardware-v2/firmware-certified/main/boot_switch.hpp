// uses-cert: stamp-file GOLD F9CD-CD43-0947-7B34
/// @file
/// The boot control with the read-only view of its pending restart.
#pragma once

#include "boot/boot_restart_pending.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_restart_api.hpp"
#include "boot_shell/idf_boot_control.hpp"

namespace firmware {

/// The boot control and the view of the restart it has been asked for.
// uses-cert: stamp GOLD 7657-FE68-113C-FA79
struct BootSwitch {
    /// Builds the control over the seams and the view over the control.
    // uses-cert: stamp GOLD 81CB-8C9B-FB72-4F90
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
