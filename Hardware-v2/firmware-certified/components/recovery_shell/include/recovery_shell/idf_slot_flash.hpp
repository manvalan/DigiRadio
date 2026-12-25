// uses-cert: stamp-file GOLD BAED-E4A0-5865-31B5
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
// uses-cert: stamp GOLD 56BC-54B7-CAE9-AF42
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
// uses-cert: stamp GOLD 5BDF-7933-7143-FB6E
class IdfSlotFlash final : public recovery::ISlotFlash {
public:
    /// Works through the parts.
    // uses-cert: stamp GOLD B519-7986-861B-E733
    explicit IdfSlotFlash(SlotFlashParts parts) noexcept : parts_(parts) {}

    /// Keeps the slot the rule named; without one nothing is changed.
    void aim(const std::optional<recovery::RecoverySlot>& slot) override;

    /// Erases one block of the other slot.
    [[nodiscard]] Result erase(recovery::SlotOffset at,
                               recovery::EraseChunk chunk) override;

    /// Writes the bytes into an erased place of the other slot.
    [[nodiscard]] Result write(recovery::SlotOffset at,
                               std::span<const std::byte> data) override;

    /// Reads bytes of the other slot.
    [[nodiscard]] Result read(recovery::SlotOffset at,
                              std::span<std::byte> into) const override;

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
    [[nodiscard]] std::optional<AimedPartition> changeable(
        recovery::SlotOffset at, std::size_t length) const;
    [[nodiscard]] bool feed(boot_shell::PartitionRef slot,
                            std::size_t length) const;
    [[nodiscard]] bool feedBlock(boot_shell::PartitionRef slot,
                                 std::size_t offset,
                                 std::span<std::uint8_t> block) const;

    SlotFlashParts parts_;
    std::optional<recovery::RecoverySlot> aimed_;
};

}  // namespace recovery_shell
