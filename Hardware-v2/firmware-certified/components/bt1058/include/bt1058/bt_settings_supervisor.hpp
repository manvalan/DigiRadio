// uses-cert: stamp-file GOLD 4D1C-A6DF-92AA-1140
/// @file
/// The reconciliation of the settings of the BT1058, with its waits.
#pragma once

#include <cstdint>
#include <string_view>

#include "bt1058/bt_backoff.hpp"
#include "bt1058/bt_command_channel.hpp"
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
// uses-cert: stamp GOLD D32E-F324-93DD-F68D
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
    /// that follows no answer. To be called only while the module is ready.
    void tick(core::Instant<core::ms> now) noexcept;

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
};

}  // namespace bt1058
