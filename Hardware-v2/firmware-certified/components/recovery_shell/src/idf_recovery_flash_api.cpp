// uses-cert: stamp-file GOLD 33F0-6C2F-4E99-9F23
/// @file
/// ESP-IDF forwarders of the recovery flash seam.

#include "recovery_shell/idf_recovery_flash_api.hpp"

#include "boot_shell/esp_constants.hpp"
#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace recovery_shell {

namespace {

/// Partition pointer that a reference stands for.
// uses-cert: stamp GOLD EA33-C1A6-D487-2E3E
const esp_partition_t* partitionOf(
    boot_shell::PartitionRef partition) noexcept
{
    return reinterpret_cast<const esp_partition_t*>(partition);
}

/// The partition, unless it is the running one.
// uses-cert: stamp GOLD C435-BE89-03BE-BB2A
boot_shell::EspResult<const esp_partition_t*> writable(
    boot_shell::PartitionRef partition)
{
    const esp_partition_t* target = partitionOf(partition);
    if (target == nullptr || target == esp_ota_get_running_partition()) {
        return std::unexpected(boot_shell::kEspFail);
    }
    return target;
}

/// The code of a call as a result.
// uses-cert: stamp GOLD 3532-1706-69C7-6282
boot_shell::EspResult<void> resultOf(esp_err_t code)
{
    if (code != ESP_OK) {
        return std::unexpected(code);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD D9DC-8800-13F6-25B2
boot_shell::EspResult<void> IdfRecoveryFlashApi::erase(
    boot_shell::PartitionRef partition, std::size_t offset,
    std::size_t length)
{
    return writable(partition).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_erase_range(slot, offset, length));
    });
}

// uses-cert: stamp GOLD 4925-CFE7-5BFA-FC11
boot_shell::EspResult<void> IdfRecoveryFlashApi::write(
    boot_shell::PartitionRef partition, std::size_t offset,
    std::span<const std::byte> data)
{
    return writable(partition).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_write(slot, offset, data.data(),
                                            data.size()));
    });
}

// uses-cert: stamp GOLD BFD6-CFA1-C473-93F0
boot_shell::EspResult<DigestBytes> IdfRecoveryFlashApi::imageDigest(
    boot_shell::PartitionRef partition) const
{
    DigestBytes digest{};
    const esp_err_t code =
        esp_partition_get_sha256(partitionOf(partition), digest.data());
    if (code != ESP_OK) {
        return std::unexpected(code);
    }
    return digest;
}

}  // namespace recovery_shell
