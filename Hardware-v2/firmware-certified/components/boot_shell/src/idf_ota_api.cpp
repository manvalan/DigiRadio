// uses-cert: stamp-file GOLD 6EB2-FC25-ABDF-A4D8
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
// uses-cert: stamp GOLD FEE6-6E92-22FC-6C5A
const esp_partition_t* partitionOf(PartitionRef partition) noexcept
{
    return reinterpret_cast<const esp_partition_t*>(partition);
}

}  // namespace

// uses-cert: stamp GOLD 3CAB-8FF1-B236-71B1
PartitionRef IdfOtaApi::findOtaPartition(std::uint8_t subtype) const
{
    return reinterpret_cast<PartitionRef>(esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, static_cast<esp_partition_subtype_t>(subtype),
        nullptr));
}

// uses-cert: stamp GOLD 7D6E-9896-7181-D83C
EspCode IdfOtaApi::describePartition(PartitionRef partition) const
{
    esp_app_desc_t description{};
    return esp_ota_get_partition_description(partitionOf(partition),
                                             &description);
}

// uses-cert: stamp GOLD 2855-ED8C-D1B4-CBFE
EspCode IdfOtaApi::readPartition(PartitionRef partition, std::size_t offset,
                                 std::span<std::uint8_t> out) const
{
    return esp_partition_read(partitionOf(partition), offset, out.data(),
                              out.size());
}

// uses-cert: stamp GOLD 8180-7CE3-1AAF-47DF
std::uint8_t IdfOtaApi::runningSubtype() const
{
    return static_cast<std::uint8_t>(
        esp_ota_get_running_partition()->subtype);
}

// uses-cert: stamp GOLD 24DC-8786-7E7F-421B
EspResult<OtaSessionId> IdfOtaApi::beginSequentialWrite(
    PartitionRef partition)
{
    OtaSessionId session = 0;
    const EspCode code = esp_ota_begin(
        partitionOf(partition), OTA_WITH_SEQUENTIAL_WRITES, &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD E5F3-A068-58D2-688C
EspResult<void> IdfOtaApi::writeBlock(OtaSessionId session,
                                      std::span<const std::uint8_t> block)
{
    return statusOf(esp_ota_write(session, block.data(), block.size()));
}

// uses-cert: stamp GOLD 6763-4820-3343-4E94
EspResult<void> IdfOtaApi::endWrite(OtaSessionId session)
{
    return statusOf(esp_ota_end(session));
}

// uses-cert: stamp GOLD EEE4-8483-B72D-B785
void IdfOtaApi::abortWrite(OtaSessionId session)
{
    static_cast<void>(esp_ota_abort(session));
}

// uses-cert: stamp GOLD F9A7-A4F2-7646-5A4C
EspResult<void> IdfOtaApi::setBootPartition(PartitionRef partition)
{
    return statusOf(esp_ota_set_boot_partition(partitionOf(partition)));
}

// uses-cert: stamp GOLD F2B1-8D1E-62F0-04AD
EspResult<void> IdfOtaApi::markRunningValid()
{
    return statusOf(esp_ota_mark_app_valid_cancel_rollback());
}

// uses-cert: stamp GOLD 3449-A182-EE04-3075
EspResult<void> IdfOtaApi::markRunningInvalidAndReboot()
{
    return statusOf(esp_ota_mark_app_invalid_rollback_and_reboot());
}

// uses-cert: stamp GOLD D75F-A77B-1309-7EC9
EspResult<EspCode> IdfOtaApi::runningImageState() const
{
    esp_ota_img_states_t state{};
    const EspCode code = esp_ota_get_state_partition(
        esp_ota_get_running_partition(), &state);
    return valueOf(code, static_cast<EspCode>(state));
}

}  // namespace boot_shell
