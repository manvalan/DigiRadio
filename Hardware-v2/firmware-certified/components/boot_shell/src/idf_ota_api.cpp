// uses-cert: stamp-file GOLD 2453-570C-7B77-80BF
/// @file
/// ESP-IDF forwarders of the OTA seam. Each method is one ESP-IDF call; no
/// decision is taken here.

#include "boot_shell/idf_ota_api.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "esp_app_format.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace boot_shell {

namespace {

/// Partition pointer that a reference stands for.
// uses-cert: stamp GOLD 3536-5323-A885-32EA
const esp_partition_t* partitionOf(PartitionRef partition) noexcept
{
    return reinterpret_cast<const esp_partition_t*>(partition);
}

}  // namespace

// uses-cert: stamp GOLD 23E5-CCF2-4756-46E4
PartitionRef IdfOtaApi::findOtaPartition(std::uint8_t subtype) const
{
    return reinterpret_cast<PartitionRef>(esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, static_cast<esp_partition_subtype_t>(subtype),
        nullptr));
}

// uses-cert: stamp GOLD D576-2F42-A206-FD66
EspCode IdfOtaApi::describePartition(PartitionRef partition) const
{
    esp_app_desc_t description{};
    return esp_ota_get_partition_description(partitionOf(partition),
                                             &description);
}

// uses-cert: stamp GOLD 2C7A-BFEB-7DFF-7950
EspCode IdfOtaApi::readPartition(PartitionRef partition, std::size_t offset,
                                 std::span<std::uint8_t> out) const
{
    return esp_partition_read(partitionOf(partition), offset, out.data(),
                              out.size());
}

// uses-cert: stamp GOLD 7606-6257-3C5F-9FF4
std::uint8_t IdfOtaApi::runningSubtype() const
{
    return static_cast<std::uint8_t>(
        esp_ota_get_running_partition()->subtype);
}

// uses-cert: stamp GOLD E02B-DD02-AF8E-4BAF
EspResult<OtaSessionId> IdfOtaApi::beginSequentialWrite(
    PartitionRef partition)
{
    OtaSessionId session = 0;
    const EspCode code = esp_ota_begin(
        partitionOf(partition), OTA_WITH_SEQUENTIAL_WRITES, &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD DB02-C47F-3713-7743
EspResult<void> IdfOtaApi::writeBlock(OtaSessionId session,
                                      std::span<const std::uint8_t> block)
{
    return statusOf(esp_ota_write(session, block.data(), block.size()));
}

// uses-cert: stamp GOLD 0C9F-11B2-B100-07CF
EspResult<void> IdfOtaApi::endWrite(OtaSessionId session)
{
    return statusOf(esp_ota_end(session));
}

// uses-cert: stamp GOLD 3A23-41CF-91A6-3C1B
void IdfOtaApi::abortWrite(OtaSessionId session)
{
    static_cast<void>(esp_ota_abort(session));
}

// uses-cert: stamp GOLD E574-D19C-E186-A350
EspResult<void> IdfOtaApi::setBootPartition(PartitionRef partition)
{
    return statusOf(esp_ota_set_boot_partition(partitionOf(partition)));
}

// uses-cert: stamp GOLD DA06-65AC-8CB6-7DCA
EspResult<void> IdfOtaApi::markRunningValid()
{
    return statusOf(esp_ota_mark_app_valid_cancel_rollback());
}

// uses-cert: stamp GOLD 70F1-3173-007A-7DCD
EspResult<void> IdfOtaApi::markRunningInvalidAndReboot()
{
    return statusOf(esp_ota_mark_app_invalid_rollback_and_reboot());
}

}  // namespace boot_shell
