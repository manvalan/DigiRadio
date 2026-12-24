// uses-cert: stamp-file GOLD 7038-9A30-E5E9-8253
/// @file
/// ESP-IDF forwarders of the recovery flash seam. Target only.
#pragma once

#include "recovery_shell/esp_recovery_flash_api.hpp"

namespace recovery_shell {

/// esp_partition calls. It refuses the running partition on its own too.
// uses-cert: stamp GOLD C6D3-AC96-52BE-18A1
class IdfRecoveryFlashApi final : public IEspRecoveryFlashApi {
public:
    /// esp_partition_erase_range.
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
