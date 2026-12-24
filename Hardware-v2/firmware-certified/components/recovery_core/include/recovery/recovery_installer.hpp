// uses-cert: stamp-file GOLD 734F-09DD-B1D2-B0FE
/// @file
/// The installer of the recovery image, one move at a time.
#pragma once

#include <expected>
#include <optional>

#include "recovery/install_journal.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/install_timer.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/slot_image_writer.hpp"

namespace recovery {

/// Installs the image of one entry: conditions, download and checks, one
/// more try recorded, the slot written, the end recorded. Each tick makes
/// one move, so the caller gives its heartbeat between two.
///
/// Before the first erase the old image is copied into the backup. A last
/// failed try writes it back and reads it; only then is the end Failed. A
/// slot that stays touched, or empty, is tried again after kTouchedRetry,
/// with no last try.
///
/// An installation that lasts longer than kInstallDeadline stops as a failed
/// move would, before its next move; one whose slot read back right is
/// recorded all the same.
///
/// What it must remember across a restart is in the record: a new installer
/// starts from the conditions and finds where things are. A failed download,
/// or a wrong image, costs no try but a wait of kFetchRetry, which a restart
/// forgets.
// uses-cert: stamp GOLD CA9E-BC19-6DBA-9CAB
class RecoveryInstaller {
public:
    /// The ports and the entry, which outlive the installer.
    RecoveryInstaller(const InstallerPorts& ports,
                      const RecoveryEntry& entry) noexcept;

    /// Makes one move: the stage that comes next, or why it stopped.
    [[nodiscard]] std::expected<InstallStage, InstallRefusal> tick();

    /// The stage that comes next.
    // uses-cert: stamp GOLD A812-C71D-754D-E366
    [[nodiscard]] InstallStage stage() const noexcept { return stage_; }

private:
    /// Why the installer stops.
    // uses-cert: stamp GOLD A344-68F0-2EB0-6A20
    struct Refusals {
        /// Why the move under way stopped, if it did.
        std::optional<InstallRefusal> move;
    };

    void move();
    void open();
    void commit();
    void write();
    void abandon(InstallRefusal refusal);
    void restore();
    void halt(InstallRefusal refusal);
    void interrupt();
    void settle(const std::expected<InstallStage, InstallRefusal>& moved);

    InstallerPorts ports_;
    const RecoveryEntry* entry_;
    InstallJournal journal_;
    InstallStage stage_ = InstallStage::Idle;
    std::optional<SlotImageWriter> writer_;
    Refusals refusals_;
    InstallTimer timer_;
};

}  // namespace recovery
