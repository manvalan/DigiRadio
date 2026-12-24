// uses-cert: stamp-file GOLD 9993-8CAC-7065-4F49
/// @file
/// The conditions of an installation, read from the radio.
#pragma once

#include <expected>
#include <optional>

#include "core/ids.hpp"
#include "recovery/install_preconditions.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// Reads what the conditions and the rule of the slot need, and judges them.
// uses-cert: stamp GOLD 6AA0-F64A-90C5-FB7E
class InstallGate {
public:
    /// Nothing, or the first condition that does not hold. The board is
    /// asked first, so the flash is read only when it may be written.
    [[nodiscard]] static std::expected<void, InstallRefusal> pass(
        const InstallerPorts& ports, const RecoveryEntry& entry);

    /// What the slot that does not run holds, if it can be read.
    [[nodiscard]] static std::optional<boot::SlotContent> targetContent(
        boot::ISlotTable& slots);

private:
    [[nodiscard]] static SlotState stateOf(const InstallerPorts& ports);
    [[nodiscard]] static std::expected<void, InstallRefusal> checkTarget(
        boot::ISlotTable& slots);
    [[nodiscard]] static std::optional<core::Sha256Digest> slotDigest(
        const ISlotFlash& flash, ImageSize length);
};

}  // namespace recovery
