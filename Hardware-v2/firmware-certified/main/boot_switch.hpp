// uses-cert: stamp-file GOLD 960B-535D-4A91-890D
/// @file
/// The boot control with the read-only view of its pending restart.
#pragma once

#include "boot/boot_restart_pending.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_restart_api.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "composition/late_sound_hold.hpp"
#include "composition/sound_holding_boot_control.hpp"

namespace firmware {

/// The boot control and the view of the restart it has been asked for.
// uses-cert: stamp GOLD 0DB8-1F65-F8E9-B70C
struct BootSwitch {
    /// Builds the control over the seams and the view over the control.
    // uses-cert: stamp GOLD E83C-77A5-DB37-D109
    BootSwitch(boot_shell::IEspOtaApi& ota,
               boot_shell::IEspDeferredRestart& restart) noexcept
        : board(ota, restart)
    {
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
};

}  // namespace firmware
