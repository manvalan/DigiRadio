// uses-cert: stamp-file GOLD B92C-714A-B755-55BF
/// @file
/// The reconciliation of the settings of the BT1058, with its waits.
#pragma once

#include <cstdint>
#include <string_view>

#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_settings_reconciler.hpp"

namespace bt1058 {

/// Gives the reconciler the time it does not have: how long a restart may
/// take, and the pause before trying again after no answer. A refusal or a
/// setting that does not persist is final until begin() or newPowerUp().
// uses-cert: stamp GOLD BCD1-B3C4-315E-2CE1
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
    void onAnswer(BtAnswerOutcome outcome, std::uint32_t nowMs);

    /// Records that the line of lineToSend() was written.
    void markSent(std::uint32_t nowMs) noexcept;

    /// Ends a restart that takes too long, and starts again after the pause
    /// that follows no answer. To be called only while the module is ready.
    void tick(std::uint32_t nowMs) noexcept;

    /// What to do now.
    [[nodiscard]] ReconcileAction action() const noexcept;

    /// Why it failed; None unless action() is Failed.
    [[nodiscard]] ReconcileFailure failure() const noexcept;

    /// The line to write when action() is Send, otherwise empty.
    [[nodiscard]] std::string_view lineToSend() const noexcept;

private:
    void giveUp(std::uint32_t nowMs) noexcept;

    BtSettingsReconciler reconciler_;
    /// When the reboot was written, or when the answer was given up.
    std::uint32_t sinceMs_ = 0;
};

}  // namespace bt1058
