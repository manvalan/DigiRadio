// uses-cert: stamp-file GOLD D4CC-192C-3CC7-B22B
/// @file
/// Brings the BT1058 to the settings the board needs: asks first, writes
/// only what differs, reboots at most once for each power-up.
#pragma once

#include <cstddef>
#include <string_view>

#include "bt1058/bt_event.hpp"
#include "bt1058/bt_module_firmware.hpp"
#include "bt1058/bt_role_setting.hpp"

namespace bt1058 {

/// What the caller has to do now.
enum class ReconcileAction {
    /// Write the line of lineToSend(), then call markSent().
    Send,
    /// Pass the lines of the module to onEvent().
    AwaitReply,
    /// Wait until the module is alive, then call begin().
    AwaitRestart,
    /// Every setting is as the board needs it.
    Done,
    /// The settings could not be reached; see failure().
    Failed,
};

/// Why the reconciliation failed.
enum class ReconcileFailure {
    /// It did not fail.
    None,
    /// The module did not answer in time.
    NoAnswer,
    /// The module answered ERROR.
    Refused,
    /// A setting is still wrong after the reboot of this power-up.
    NotPersisted,
    /// The module refused every command of the role; the other settings
    /// were aligned.
    RoleUnsupported,
};

/// Whether this power-up already had its write of PROFILE, which stays in
/// the module.
enum class ProfileWrite { Available, Spent };

/// Pure state machine over the three settings: no input or output and no
/// time. The caller writes the lines and tells it what came back. The first
/// setting is the role, with the command of the firmware given to begin().
/// PROFILE is written only after a read with a value, once for each power-up:
/// without a value, or with a wrong one after the write, the role is
/// unsupported.
// uses-cert: stamp GOLD 1BB8-6B19-F1F7-4870
class BtSettingsReconciler {
public:
    /// Starts, or starts again, from the first setting. The reboot already
    /// spent in this power-up stays spent, and a reboot owed by a write of an
    /// earlier round that failed is still owed. An unknown firmware is
    /// tried with every role command.
    void begin(const ModuleFirmware& firmware = UnknownFirmware{}) noexcept;

    /// The caller wrote the line of lineToSend(). The OK of an earlier query
    /// not heard yet is not awaited any more.
    void markSent() noexcept;

    /// Takes what one line of the module says.
    void onEvent(const BtEvent& event);

    /// The awaited answer, or the restart, did not come in time.
    void onTimeout() noexcept;

    /// The module was powered up again: forgets all, the reboot included.
    void newPowerUp() noexcept;

    /// What to do now.
    [[nodiscard]] ReconcileAction action() const noexcept;

    /// The line to write when action() is Send, otherwise empty.
    [[nodiscard]] std::string_view lineToSend() const noexcept;

    /// Why it failed; None unless action() is Failed.
    [[nodiscard]] ReconcileFailure failure() const noexcept;

private:
    /// What the line in hand is for.
    enum class Step { Query, Write, Reboot };
    /// Whether a setting had to be written in this round.
    enum class Changes { None, Some };
    /// Whether the OK that closes the answer to a query is still to come.
    enum class QueryOk { NotDue, Due };
    /// Progress of one pass over the settings.
    // uses-cert: stamp GOLD DC39-5B68-0972-45F4
    struct Round {
        /// Setting in hand.
        std::size_t setting = 0;
        /// What the line in hand is for.
        Step step = Step::Query;
        /// Whether something was written and its reboot not sent yet.
        Changes changes = Changes::None;
        /// Whether an OK of a query is owed.
        QueryOk queryOk = QueryOk::NotDue;
    };

    /// Writes that stay in the module, so never repeated in a loop.
    // uses-cert: stamp GOLD 4E63-AE20-6463-5437
    struct SpentOnce {
        /// The AT+REBOOT, for a value that does not persist.
        RestartUse reboot = RestartUse::Available;
        /// The write of PROFILE.
        ProfileWrite profile = ProfileWrite::Available;
    };

    void takeReply(const BtEvent& event);
    void takeValue(const BtSetting& setting, std::string_view value) noexcept;
    void takeRefusal() noexcept;
    void advance() noexcept;

    Round round_;
    ReconcileAction action_ = ReconcileAction::AwaitRestart;
    ReconcileFailure failure_ = ReconcileFailure::None;
    /// What each power-up does once.
    SpentOnce spent_;
    BtRoleSetting role_;
};

}  // namespace bt1058
