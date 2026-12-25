// uses-cert: stamp-file GOLD 3895-F7DB-D8C5-64E7
/// @file
/// The boot control with the read-only view of its pending restart.
#pragma once

#include "boot/boot_restart_pending.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_restart_api.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "boot_shell/nvs_safe_switch_note.hpp"

namespace firmware {

/// The boot control, the view of the restart it has been asked for and the
/// note of the switches to the safe image.
// uses-cert: stamp GOLD 75E7-365B-E067-22B4
struct BootSwitch {
    /// Builds the control over the seams and the view over the control.
    // uses-cert: stamp GOLD 5191-FD90-51C2-5C32
    BootSwitch(boot_shell::IEspOtaApi& ota,
               boot_shell::IEspDeferredRestart& restart,
               boot_shell::IEspNvsApi& nvs) noexcept
        : control(ota, restart), switchNote(nvs)
    {
    }

    /// Boot control: select, confirm, reject, restart.
    boot_shell::IdfBootControl control;
    /// Whether the board is about to reboot, asked before anything starts.
    boot::BootRestartPending restartPending{control};
    /// Why production last switched to the safe image.
    boot_shell::NvsSafeSwitchNote switchNote;
};

}  // namespace firmware
