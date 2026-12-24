// uses-cert: stamp-file GOLD 6048-402F-7676-1CD3
/// @file
/// The record of the installation of one digest.
#pragma once

#include <expected>
#include <optional>

#include "core/ids.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"

namespace recovery {

/// Reads and writes the record as the installer of one digest sees it: the
/// record of another digest counts no tries.
// uses-cert: stamp GOLD 5C69-F89A-0F9A-5246
class InstallJournal {
public:
    /// The journal of this digest, which outlives it.
    InstallJournal(IInstallRecord& record,
                   const core::Sha256Digest& digest) noexcept;

    /// Tries spent on the digest.
    [[nodiscard]] InstallAttempts spent() const;

    /// True when every try allowed is spent.
    [[nodiscard]] bool exhausted() const;

    /// True when the record says an installation that did not end has
    /// touched the slot, whatever its digest.
    [[nodiscard]] bool touched() const;

    /// What the slot held before it was touched, whatever the digest.
    [[nodiscard]] std::optional<OldImage> previous() const;

    /// Records that the slot is about to be touched, unless it says so.
    [[nodiscard]] std::expected<void, InstallRefusal> markTouched();

    /// Counts one more try, up to the last one, before the flash is touched,
    /// and remembers the old image. A slot already marked as touched stays
    /// so.
    [[nodiscard]] std::expected<void, InstallRefusal> spendOne(
        const std::optional<OldImage>& old);

    /// Records where the installation ended, unless it says so already.
    [[nodiscard]] std::expected<void, InstallRefusal> close(
        InstallStage end);

private:
    [[nodiscard]] std::expected<void, InstallRefusal> save(
        InstallAttempts attempts, InstallStage stage,
        const std::optional<OldImage>& old);

    IInstallRecord* record_;
    const core::Sha256Digest* digest_;
};

}  // namespace recovery
