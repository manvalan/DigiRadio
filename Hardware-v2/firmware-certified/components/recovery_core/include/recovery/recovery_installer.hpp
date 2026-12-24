// uses-cert: stamp-file GOLD 5F19-6D85-2609-A737
/// @file
/// The installer of the recovery image, one move at a time.
#pragma once

#include <expected>
#include <optional>

#include "recovery/install_journal.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/slot_image_writer.hpp"

namespace recovery {

/// Installs the image of one entry: conditions, download and checks, one
/// more try recorded, the slot written, the end recorded. Each tick makes
/// one move, so the caller gives its heartbeat between two.
///
/// What it must remember across a restart is in the record: a new installer
/// starts from the conditions and finds where things are.
// uses-cert: stamp GOLD 7D77-F97A-666D-0226
class RecoveryInstaller {
public:
    /// The ports and the entry, which outlive the installer.
    RecoveryInstaller(const InstallerPorts& ports,
                      const RecoveryEntry& entry) noexcept;

    /// Makes one move: the stage that comes next, or why it stopped.
    [[nodiscard]] std::expected<InstallStage, InstallRefusal> tick();

    /// The stage that comes next.
    // uses-cert: stamp GOLD 426F-2B1B-82AA-8172
    [[nodiscard]] InstallStage stage() const noexcept { return stage_; }

private:
    [[nodiscard]] InstallStage restingStage(InstallRefusal refusal) const;
    void move();
    void open();
    void fetch();
    void commit();
    void write();
    void record();
    void halt(InstallRefusal refusal);
    void release();

    InstallerPorts ports_;
    const RecoveryEntry* entry_;
    InstallJournal journal_;
    InstallStage stage_ = InstallStage::Idle;
    std::optional<SlotImageWriter> writer_;
    std::optional<InstallRefusal> failure_;
};

}  // namespace recovery
