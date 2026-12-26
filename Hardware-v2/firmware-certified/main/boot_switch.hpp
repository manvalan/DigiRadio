// uses-cert: stamp-file GOLD 9905-0B8F-0C3B-485B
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
#include "composition/late_sound_hold.hpp"
#include "composition/sound_holding_boot_control.hpp"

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
// uses-cert: stamp GOLD C7AD-0955-EE59-50AD
struct BootSwitch {
    /// Builds the control over the seams and the view over the control.
    // uses-cert: stamp GOLD 0919-53AC-6D4A-07FF
    BootSwitch(boot_shell::IEspOtaApi& ota,
               boot_shell::IEspDeferredRestart& restart,
               boot_shell::IEspNvsApi& nvs) noexcept
        : board(ota, restart),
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

    /// The boot control of the chip; only the holding one calls it.
    boot_shell::IdfBootControl board;
    /// Holds the sound for the restart; the audio side attaches the gate.
    composition::LateSoundHold restartHold{};
    /// Boot control: select, confirm, reject, restart. The sound is held
    /// before the two that restart the board.
    composition::SoundHoldingBootControl control{board, restartHold};
    /// Whether the board is about to reboot, asked before anything starts.
    boot::BootRestartPending restartPending{control};
    /// Why production last switched to the safe image.
    boot_shell::NvsSafeSwitchNote switchNote;
    /// The rollback of the other slot.
    RollbackWatch rollback;
};

}  // namespace firmware
