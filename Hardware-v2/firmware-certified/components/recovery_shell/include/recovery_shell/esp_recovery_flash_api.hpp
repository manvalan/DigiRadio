// uses-cert: stamp-file GOLD 341F-9F85-24C1-69F9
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
// uses-cert: stamp GOLD A132-0EC3-9465-94CD
struct AimedPartition {
    /// The slot RecoveryTarget named.
    recovery::RecoverySlot slot;
    /// The partition asked for.
    boot_shell::PartitionRef partition;
};

/// Erases and writes a partition that is not running.
// uses-cert: stamp GOLD 8821-B72E-D3C9-E6A3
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
