// uses-cert: stamp-file GOLD 1F69-D1A2-A8E6-B874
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

namespace recovery_shell {

/// The bytes of a SHA-256.
using DigestBytes = std::array<std::uint8_t, core::Sha256Tag::kLength>;

/// Erases and writes a partition that is not running.
// uses-cert: stamp GOLD FAD7-3384-7A4D-5770
class IEspRecoveryFlashApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRecoveryFlashApi() = default;

    /// Erases a range of whole sectors of the partition.
    [[nodiscard]] virtual boot_shell::EspResult<void> erase(
        boot_shell::PartitionRef partition, std::size_t offset,
        std::size_t length) = 0;

    /// Writes into an erased range of the partition.
    [[nodiscard]] virtual boot_shell::EspResult<void> write(
        boot_shell::PartitionRef partition, std::size_t offset,
        std::span<const std::byte> data) = 0;

    /// The digest of the image of the partition, as
    /// esp_partition_get_sha256 gives it.
    [[nodiscard]] virtual boot_shell::EspResult<DigestBytes> imageDigest(
        boot_shell::PartitionRef partition) const = 0;
};

}  // namespace recovery_shell
