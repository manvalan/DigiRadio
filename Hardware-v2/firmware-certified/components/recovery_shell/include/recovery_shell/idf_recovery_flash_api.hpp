// uses-cert: stamp-file GOLD 9456-8815-73BB-6D93
/// @file
/// ESP-IDF forwarders of the recovery flash seam. Target only.
#pragma once

#include "recovery_shell/esp_recovery_flash_api.hpp"

namespace recovery_shell {

/// esp_partition calls. On its own too, it changes nothing but an OTA slot
/// that is not running.
// uses-cert: stamp GOLD FDF6-BB6E-7FF7-AFB4
class IdfRecoveryFlashApi final : public IEspRecoveryFlashApi {
public:
    /// Erases a range of the slot, never the whole of a partition.
    [[nodiscard]] boot_shell::EspResult<void> erase(
        boot_shell::PartitionRef partition, std::size_t offset,
        std::size_t length) override;

    /// esp_partition_write.
    [[nodiscard]] boot_shell::EspResult<void> write(
        boot_shell::PartitionRef partition, std::size_t offset,
        std::span<const std::byte> data) override;

    /// esp_partition_get_sha256.
    [[nodiscard]] boot_shell::EspResult<DigestBytes> imageDigest(
        boot_shell::PartitionRef partition) const override;
};

}  // namespace recovery_shell
