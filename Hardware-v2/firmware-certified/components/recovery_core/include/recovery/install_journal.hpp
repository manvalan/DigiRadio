// uses-cert: stamp-file GOLD 2F15-4DDC-7CD4-0A34
/// @file
/// The record of the installation of one digest.
#pragma once

#include <expected>

#include "core/ids.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"

namespace recovery {

/// Reads and writes the record as the installer of one digest sees it: the
/// record of another digest counts no tries.
// uses-cert: stamp GOLD FE85-C0D1-B489-E5D1
class InstallJournal {
public:
    /// The journal of this digest, which outlives it.
    InstallJournal(IInstallRecord& record,
                   const core::Sha256Digest& digest) noexcept;

    /// Tries spent on the digest.
    [[nodiscard]] InstallAttempts spent() const;

    /// True when every try allowed is spent.
    [[nodiscard]] bool exhausted() const;

    /// Counts one more try, before the flash is touched.
    [[nodiscard]] std::expected<void, InstallRefusal> spendOne();

    /// Records where the installation ended, unless it says so already.
    [[nodiscard]] std::expected<void, InstallRefusal> close(
        InstallStage end);

private:
    [[nodiscard]] std::expected<void, InstallRefusal> save(
        InstallAttempts attempts, InstallStage stage);

    IInstallRecord* record_;
    const core::Sha256Digest* digest_;
};

}  // namespace recovery
