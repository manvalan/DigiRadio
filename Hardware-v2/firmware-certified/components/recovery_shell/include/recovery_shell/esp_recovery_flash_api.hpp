// uses-cert: stamp-file GOLD D228-7E7C-BEBA-56DB
/// @file
/// Seam over the ESP-IDF calls that change the recovery slot. Each method
/// forwards one call; the slot is chosen by the classes that receive it.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_values.hpp"
#include "core/ids.hpp"
#include "recovery/recovery_target.hpp"

namespace recovery_shell {

/// The bytes of a SHA-256.
using DigestBytes = std::array<std::uint8_t, core::Sha256Tag::kLength>;

/// A partition to change, with the slot the rule named for the recovery
/// image: an adapter changes it only if it is that slot.
// uses-cert: stamp GOLD F0C2-6A4C-9FB1-1C9D
struct AimedPartition {
    /// The slot RecoveryTarget named.
    recovery::RecoverySlot slot;
    /// The partition asked for.
    boot_shell::PartitionRef partition;
};

/// Erases and writes a partition that is not running.
// uses-cert: stamp GOLD 9994-0AF7-9599-88F4
class IEspRecoveryFlashApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRecoveryFlashApi() = default;

    /// Erases a range of whole sectors of the partition.
    [[nodiscard]] virtual boot_shell::EspResult<void> erase(
        const AimedPartition& aimed, std::size_t offset,
        std::size_t length) = 0;

    /// Writes into an erased range of the partition.
    [[nodiscard]] virtual boot_shell::EspResult<void> write(
        const AimedPartition& aimed, std::size_t offset,
        std::span<const std::byte> data) = 0;

    /// The digest of the image of the partition, as
    /// esp_partition_get_sha256 gives it.
    [[nodiscard]] virtual boot_shell::EspResult<DigestBytes> imageDigest(
        boot_shell::PartitionRef partition) const = 0;
};

}  // namespace recovery_shell
