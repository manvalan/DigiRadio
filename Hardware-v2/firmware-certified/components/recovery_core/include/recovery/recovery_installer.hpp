// uses-cert: stamp-file GOLD 6072-F6AC-125B-26E4
/// @file
/// The installer of the recovery image, one move at a time.
#pragma once

#include <expected>
#include <optional>

#include "core/point.hpp"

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
/// starts from the conditions and finds where things are. A failed download,
/// or a wrong image, costs no try but a wait of kFetchRetry, which a restart
/// forgets.
// uses-cert: stamp GOLD 2501-F169-60E2-2D1F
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
    std::optional<core::Instant<core::ms>> retryAt_;
};

}  // namespace recovery
