// uses-cert: stamp-file GOLD 4C25-C335-90B1-2AD1
/// @file
/// The old image of the slot, kept before the first erase.
#pragma once

#include <expected>
#include <optional>

#include "recovery/install_journal.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"

namespace recovery {

/// Copies the image of a slot nothing has touched into the backup, so that a
/// last failed try can put it back.
// uses-cert: stamp GOLD 4B7A-68AC-4549-D3A6
class SlotPreservation {
public:
    /// True when the slot starts with this file, byte for byte.
    [[nodiscard]] static bool holds(const ISlotFlash& flash,
                                    const OldImage& image);

    /// What the record is to remember of the old image. A touched slot keeps
    /// what was remembered, an empty one has nothing; otherwise the image is
    /// copied, and no erase may follow a copy that failed.
    [[nodiscard]] static std::expected<std::optional<OldImage>,
                                       InstallRefusal>
    preserve(const InstallerPorts& ports, const InstallJournal& journal);

private:
    [[nodiscard]] static std::expected<std::optional<OldImage>,
                                       InstallRefusal>
    copy(const InstallerPorts& ports);
};

}  // namespace recovery
