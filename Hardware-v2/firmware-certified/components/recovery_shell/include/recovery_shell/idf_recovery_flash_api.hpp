// uses-cert: stamp-file GOLD 0215-8E30-ADB7-57E5
/// @file
/// ESP-IDF forwarders of the recovery flash seam. Target only.
#pragma once

#include "recovery_shell/esp_recovery_flash_api.hpp"

namespace recovery_shell {

/// esp_partition calls. On its own too, it changes nothing but the OTA slot
/// that is not running and that RecoveryTarget named.
// uses-cert: stamp GOLD CF52-E232-5A60-C5B3
class IdfRecoveryFlashApi final : public IEspRecoveryFlashApi {
public:
    /// Erases a range of the slot, never the whole of a partition.
    [[nodiscard]] boot_shell::EspResult<void> erase(
        const AimedPartition& aimed, std::size_t offset,
        std::size_t length) override;

    /// esp_partition_write.
    [[nodiscard]] boot_shell::EspResult<void> write(
        const AimedPartition& aimed, std::size_t offset,
        std::span<const std::byte> data) override;

    /// esp_partition_get_sha256.
    [[nodiscard]] boot_shell::EspResult<DigestBytes> imageDigest(
        boot_shell::PartitionRef partition) const override;
};

}  // namespace recovery_shell
