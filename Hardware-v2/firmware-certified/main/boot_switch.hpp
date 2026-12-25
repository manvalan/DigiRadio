// uses-cert: stamp-file GOLD 76A7-CF8E-6472-6C89
/// @file
/// The boot control with the read-only view of its pending restart.
#pragma once

#include "boot/boot_restart_pending.hpp"
#include "boot/rollback_note.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_restart_api.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "boot_shell/idf_rolled_back_image.hpp"
#include "boot_shell/nvs_rollback_seen.hpp"
#include "boot_shell/nvs_safe_switch_note.hpp"

namespace firmware {

/// What tells a rollback of the other slot, once for each image.
// uses-cert: stamp GOLD 8674-FBBD-8253-4250
struct RollbackWatch {
    /// The rolled back image, if any.
    boot_shell::IdfRolledBackImage other{};
    /// The last one noted.
    boot_shell::NvsRollbackSeen seen;
};

/// The boot control, the view of the restart it has been asked for and the
/// note of the switches to the safe image.
// uses-cert: stamp GOLD D707-9CFF-431C-9299
struct BootSwitch {
    /// Builds the control over the seams and the view over the control.
    // uses-cert: stamp GOLD 2DB5-10DB-736F-301A
    BootSwitch(boot_shell::IEspOtaApi& ota,
               boot_shell::IEspDeferredRestart& restart,
               boot_shell::IEspNvsApi& nvs) noexcept
        : control(ota, restart),
          switchNote(nvs),
          rollback{.seen = boot_shell::NvsRollbackSeen{nvs}}
    {
    }

    /// Notes a rollback of the other slot, once for each image.
    // uses-cert: stamp GOLD D855-A5FC-D8A6-F20C
    void noteRollback()
    {
        boot::noteRollback({rollback.other, rollback.seen, switchNote});
    }

    /// Boot control: select, confirm, reject, restart.
    boot_shell::IdfBootControl control;
    /// Whether the board is about to reboot, asked before anything starts.
    boot::BootRestartPending restartPending{control};
    /// Why production last switched to the safe image.
    boot_shell::NvsSafeSwitchNote switchNote;
    /// The rollback of the other slot.
    RollbackWatch rollback;
};

}  // namespace firmware
