// uses-cert: stamp-file GOLD 326A-43E8-52F3-3606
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

/// True for the two OTA slots, never for NVS or any other data.
// uses-cert: stamp GOLD F639-EE5C-BA48-6D20
bool isOtaSlot(const esp_partition_t& partition) noexcept
{
    return partition.type == ESP_PARTITION_TYPE_APP &&
           (partition.subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0 ||
            partition.subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1);
}

/// The partition, if it is an OTA slot that is not running.
// uses-cert: stamp GOLD 299F-EF8D-F4F6-5D87
boot_shell::EspResult<const esp_partition_t*> writable(
    boot_shell::PartitionRef partition)
{
    const esp_partition_t* target = partitionOf(partition);
    if (target == nullptr || !isOtaSlot(*target) ||
        target == esp_ota_get_running_partition()) {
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

// uses-cert: stamp GOLD EBFB-2BBC-8C80-112F
boot_shell::EspResult<void> IdfRecoveryFlashApi::erase(
    boot_shell::PartitionRef partition, std::size_t offset,
    std::size_t length)
{
    return writable(partition).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_erase_range(slot, offset, length));
    });
}

// uses-cert: stamp GOLD BA1A-2950-70E9-EE8A
boot_shell::EspResult<void> IdfRecoveryFlashApi::write(
    boot_shell::PartitionRef partition, std::size_t offset,
    std::span<const std::byte> data)
{
    return writable(partition).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_write(slot, offset, data.data(),
                                            data.size()));
    });
}

// uses-cert: stamp GOLD 0E0F-D663-3700-D9D2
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
