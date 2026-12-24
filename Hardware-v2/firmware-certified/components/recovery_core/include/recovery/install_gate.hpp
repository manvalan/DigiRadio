// uses-cert: stamp-file GOLD 9068-FC9C-B4B0-CE5D
/// @file
/// The conditions of an installation, read from the radio.
#pragma once

#include <expected>
#include <optional>

#include "core/ids.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery/recovery_entry.hpp"

namespace recovery {

/// Reads what the conditions and the rule of the slot need, and judges them.
// uses-cert: stamp GOLD 43F5-ADCF-08FA-BDEA
class InstallGate {
public:
    /// Nothing, or the first condition that does not hold. The board is
    /// asked first, so the flash is read only when it may be written.
    [[nodiscard]] static std::expected<void, InstallRefusal> pass(
        const InstallerPorts& ports, const RecoveryEntry& entry);

private:
    [[nodiscard]] static std::expected<void, InstallRefusal> checkTarget(
        boot::ISlotTable& slots);
    [[nodiscard]] static std::optional<core::Sha256Digest> slotDigest(
        const ISlotFlash& flash, ImageSize length);
};

}  // namespace recovery
