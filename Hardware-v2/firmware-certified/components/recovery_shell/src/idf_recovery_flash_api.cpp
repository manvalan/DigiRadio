// uses-cert: stamp-file GOLD 2C3A-CE17-6D8F-7AA4
/// @file
/// ESP-IDF forwarders of the recovery flash seam.

#include "recovery_shell/idf_recovery_flash_api.hpp"

#include <cstdint>
#include <string_view>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"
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

/// True when both entries are the same place of the partition table.
// uses-cert: stamp GOLD F660-0A4E-90F0-6523
bool isSame(const esp_partition_t& one, const esp_partition_t& two) noexcept
{
    return one.address == two.address &&
           std::string_view(one.label) == two.label;
}

/// The table entry of the OTA slot the rule named, if the table has it.
// uses-cert: stamp GOLD 668E-9DBF-0FF4-948D
const esp_partition_t* entryOf(const recovery::RecoverySlot& slot)
{
    const std::uint8_t subtype =
        boot_shell::subtypeOfSlot(slot.index().value().value());
    return esp_partition_find_first(
        ESP_PARTITION_TYPE_APP,
        static_cast<esp_partition_subtype_t>(subtype), nullptr);
}

/// True for an application entry that is the named one and does not run.
// uses-cert: stamp GOLD E09A-14A4-0638-8E00
bool isWritable(const esp_partition_t& target, const esp_partition_t& named)
{
    return target.type == ESP_PARTITION_TYPE_APP && isSame(target, named) &&
           !isSame(target, *esp_ota_get_running_partition());
}

/// The partition, if it is the named slot and it is not running.
// uses-cert: stamp GOLD 9595-37D0-FC3D-1914
boot_shell::EspResult<const esp_partition_t*> writable(
    const AimedPartition& aimed)
{
    const esp_partition_t* target = partitionOf(aimed.partition);
    const esp_partition_t* named = entryOf(aimed.slot);
    if (target == nullptr || named == nullptr ||
        !isWritable(*target, *named)) {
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

// uses-cert: stamp GOLD A76F-EFC2-CAA3-E76D
boot_shell::EspResult<void> IdfRecoveryFlashApi::erase(
    const AimedPartition& aimed, std::size_t offset,
    std::size_t length)
{
    return writable(aimed).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_erase_range(slot, offset, length));
    });
}

// uses-cert: stamp GOLD A10F-6972-0A4A-BDEB
boot_shell::EspResult<void> IdfRecoveryFlashApi::write(
    const AimedPartition& aimed, std::size_t offset,
    std::span<const std::byte> data)
{
    return writable(aimed).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_write(slot, offset, data.data(),
                                            data.size()));
    });
}

// uses-cert: stamp GOLD 0608-27F6-8788-D484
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
