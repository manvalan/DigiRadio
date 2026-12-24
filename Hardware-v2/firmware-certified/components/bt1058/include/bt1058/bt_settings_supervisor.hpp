// uses-cert: stamp-file GOLD 8826-7013-2AA6-50F2
/// @file
/// The reconciliation of the settings of the BT1058, with its waits.
#pragma once

#include <cstdint>
#include <string_view>

#include "bt1058/bt_backoff.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_dsp_clock_view.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_module_identity.hpp"
#include "bt1058/bt_settings_reconciler.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// Every pass starts by asking the firmware, so that the reconciler uses its
/// role command. Gives the reconciler the time it does not have: how long a
/// restart may take, and the growing pauses before trying again after no
/// answer. A refusal or a setting that does not persist is final until
/// begin() or newPowerUp().
// uses-cert: stamp GOLD 2426-17DC-009A-1222
class BtSettingsSupervisor {
public:
    /// Starts a pass over the settings; see BtSettingsReconciler::begin().
    void begin() noexcept;

    /// The supply was cut: forgets all, the reboot of this power-up too.
    void newPowerUp() noexcept;

    /// Takes a line that is not OK or ERROR; only an awaited reply counts.
    void onLine(const BtEvent& event);

    /// Takes the end of a command of the settings. While a restart is
    /// awaited, no answer to AT+REBOOT is not a failure.
    void onAnswer(BtAnswerOutcome outcome, core::Instant<core::ms> now);

    /// Records that the line of lineToSend() was written.
    void markSent(core::Instant<core::ms> now) noexcept;

    /// Ends a restart that takes too long, and starts again after the pause
    /// that follows no answer. Keeps the audio clock of the DSP. To be called
    /// only while the module is ready.
    void tick(core::Instant<core::ms> now, DspClock clock) noexcept;

    /// Whether the line to write waits for the audio clock of the DSP.
    [[nodiscard]] bool isHeld() const noexcept;

    /// What to do now.
    [[nodiscard]] ReconcileAction action() const noexcept;

    /// Why it failed; None unless action() is Failed.
    [[nodiscard]] ReconcileFailure failure() const noexcept;

    /// The line to write when action() is Send, otherwise empty.
    [[nodiscard]] std::string_view lineToSend() const noexcept;

private:
    void giveUp(core::Instant<core::ms> now) noexcept;

    [[nodiscard]] bool isAsking() const noexcept;

    BtModuleIdentity identity_;
    BtSettingsReconciler reconciler_;
    BtBackoff backoff_;
    /// When the reboot was written, or when the answer was given up.
    core::Instant<core::ms> since_{core::Delay<core::ms>{0}};
    /// The clock of the last tick; Absent before the first.
    DspClock clock_ = DspClock::Absent;
};

}  // namespace bt1058
