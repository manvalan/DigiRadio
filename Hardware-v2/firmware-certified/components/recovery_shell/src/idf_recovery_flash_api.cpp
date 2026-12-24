// uses-cert: stamp-file GOLD D84D-94CE-8285-2F81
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
// uses-cert: stamp GOLD 0FA6-24A8-FCFE-E934
const esp_partition_t* partitionOf(
    boot_shell::PartitionRef partition) noexcept
{
    return reinterpret_cast<const esp_partition_t*>(partition);
}

/// True when both entries are the same place of the partition table.
// uses-cert: stamp GOLD 940E-5E16-F024-6424
bool isSame(const esp_partition_t& one, const esp_partition_t& two) noexcept
{
    return one.address == two.address &&
           std::string_view(one.label) == two.label;
}

/// The table entry of the OTA slot the rule named, if the table has it.
// uses-cert: stamp GOLD 2662-6C89-5F1B-83DD
const esp_partition_t* entryOf(const recovery::RecoverySlot& slot)
{
    const std::uint8_t subtype =
        boot_shell::subtypeOfSlot(slot.index().value().value());
    return esp_partition_find_first(
        ESP_PARTITION_TYPE_APP,
        static_cast<esp_partition_subtype_t>(subtype), nullptr);
}

/// True for an application entry that is the named one and does not run.
// uses-cert: stamp GOLD 2522-4F14-B998-E471
bool isWritable(const esp_partition_t& target, const esp_partition_t& named)
{
    return target.type == ESP_PARTITION_TYPE_APP && isSame(target, named) &&
           !isSame(target, *esp_ota_get_running_partition());
}

/// The partition, if it is the named slot and it is not running.
// uses-cert: stamp GOLD 2E89-653D-AFA2-6E4C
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
// uses-cert: stamp GOLD D7B8-173A-DEC2-7C81
boot_shell::EspResult<void> resultOf(esp_err_t code)
{
    if (code != ESP_OK) {
        return std::unexpected(code);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 8E98-85EC-6EA3-0EEA
boot_shell::EspResult<void> IdfRecoveryFlashApi::erase(
    const AimedPartition& aimed, std::size_t offset,
    std::size_t length)
{
    return writable(aimed).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_erase_range(slot, offset, length));
    });
}

// uses-cert: stamp GOLD 079F-33B9-AC71-B7F8
boot_shell::EspResult<void> IdfRecoveryFlashApi::write(
    const AimedPartition& aimed, std::size_t offset,
    std::span<const std::byte> data)
{
    return writable(aimed).and_then([=](const esp_partition_t* slot) {
        return resultOf(esp_partition_write(slot, offset, data.data(),
                                            data.size()));
    });
}

// uses-cert: stamp GOLD ED12-BA4D-F4D6-A868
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
