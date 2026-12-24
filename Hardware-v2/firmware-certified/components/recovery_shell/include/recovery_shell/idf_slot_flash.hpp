// uses-cert: stamp-file GOLD 7600-AD20-CA42-2EFD
/// @file
/// The other OTA slot as the installer writes it.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "boot_shell/esp_ota_api.hpp"
#include "recovery/slot_flash.hpp"
#include "recovery_shell/esp_hash_api.hpp"
#include "recovery_shell/esp_recovery_flash_api.hpp"

namespace recovery_shell {

/// What the slot is reached through; all of it outlives the slot.
// uses-cert: stamp GOLD 7A4C-DCB8-3D95-26DB
struct SlotFlashParts {
    /// Finds and reads the OTA partitions and names the running one.
    const boot_shell::IEspOtaApi& ota;
    /// Erases and writes.
    IEspRecoveryFlashApi& flash;
    /// Computes the digest of the file.
    IEspHashApi& hash;
};

/// The OTA slot that is not running. No operation can reach the running
/// one, nor bytes past the end of a slot.
// uses-cert: stamp GOLD 097D-8233-9B85-3D91
class IdfSlotFlash final : public recovery::ISlotFlash {
public:
    /// Works through the parts.
    // uses-cert: stamp GOLD E304-B73B-09E7-5881
    explicit IdfSlotFlash(SlotFlashParts parts) noexcept : parts_(parts) {}

    /// Erases one block of the other slot.
    [[nodiscard]] Result erase(recovery::SlotOffset at,
                               recovery::EraseChunk chunk) override;

    /// Writes the bytes into an erased place of the other slot.
    [[nodiscard]] Result write(recovery::SlotOffset at,
                               std::span<const std::byte> data) override;

    /// SHA-256 of the first bytes of the other slot.
    [[nodiscard]] std::expected<core::Sha256Digest, recovery::SlotFlashError>
    fileDigest(recovery::ImageSize length) const override;

    /// The digest of the image in the other slot.
    [[nodiscard]] std::expected<core::Sha256Digest, recovery::SlotFlashError>
    imageDigest() const override;

private:
    [[nodiscard]] std::optional<boot_shell::PartitionRef> other() const;
    [[nodiscard]] std::optional<boot_shell::PartitionRef> reach(
        recovery::SlotOffset at, std::size_t length) const;
    [[nodiscard]] bool feed(boot_shell::PartitionRef slot,
                            std::size_t length) const;
    [[nodiscard]] bool feedBlock(boot_shell::PartitionRef slot,
                                 std::size_t offset,
                                 std::span<std::uint8_t> block) const;

    SlotFlashParts parts_;
};

}  // namespace recovery_shell
