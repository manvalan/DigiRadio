// uses-cert: stamp-file GOLD F25E-0739-4885-B08B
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

// uses-cert: stamp GOLD 5F17-EAF2-7AA3-5024
PartitionRef IdfOtaApi::findOtaPartition(std::uint8_t subtype) const
{
    return reinterpret_cast<PartitionRef>(esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, static_cast<esp_partition_subtype_t>(subtype),
        nullptr));
}

// uses-cert: stamp GOLD ACC9-7539-91E3-237D
EspCode IdfOtaApi::describePartition(PartitionRef partition) const
{
    esp_app_desc_t description{};
    return esp_ota_get_partition_description(partitionOf(partition),
                                             &description);
}

// uses-cert: stamp GOLD 014B-3BD5-7797-CBEE
EspCode IdfOtaApi::readPartition(PartitionRef partition, std::size_t offset,
                                 std::span<std::uint8_t> out) const
{
    return esp_partition_read(partitionOf(partition), offset, out.data(),
                              out.size());
}

// uses-cert: stamp GOLD 03B7-7E88-08C4-4310
std::uint8_t IdfOtaApi::runningSubtype() const
{
    return static_cast<std::uint8_t>(
        esp_ota_get_running_partition()->subtype);
}

// uses-cert: stamp GOLD DEEE-D105-459F-1EDE
EspResult<OtaSessionId> IdfOtaApi::beginSequentialWrite(
    PartitionRef partition)
{
    OtaSessionId session = 0;
    const EspCode code = esp_ota_begin(
        partitionOf(partition), OTA_WITH_SEQUENTIAL_WRITES, &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD 4296-6F7A-8872-A48B
EspResult<void> IdfOtaApi::writeBlock(OtaSessionId session,
                                      std::span<const std::uint8_t> block)
{
    return statusOf(esp_ota_write(session, block.data(), block.size()));
}

// uses-cert: stamp GOLD B643-7C5D-3CA4-1344
EspResult<void> IdfOtaApi::endWrite(OtaSessionId session)
{
    return statusOf(esp_ota_end(session));
}

// uses-cert: stamp GOLD 365D-3051-53ED-BDAD
void IdfOtaApi::abortWrite(OtaSessionId session)
{
    static_cast<void>(esp_ota_abort(session));
}

// uses-cert: stamp GOLD 4105-22C9-82DA-7337
EspResult<void> IdfOtaApi::setBootPartition(PartitionRef partition)
{
    return statusOf(esp_ota_set_boot_partition(partitionOf(partition)));
}

// uses-cert: stamp GOLD FBE8-C8D0-9672-3749
EspResult<void> IdfOtaApi::markRunningValid()
{
    return statusOf(esp_ota_mark_app_valid_cancel_rollback());
}

// uses-cert: stamp GOLD 83FE-2131-1D05-1B46
EspResult<void> IdfOtaApi::markRunningInvalidAndReboot()
{
    return statusOf(esp_ota_mark_app_invalid_rollback_and_reboot());
}

// uses-cert: stamp GOLD 06A0-7421-9EE0-5E86
EspResult<EspCode> IdfOtaApi::runningImageState() const
{
    esp_ota_img_states_t state{};
    const EspCode code = esp_ota_get_state_partition(
        esp_ota_get_running_partition(), &state);
    return valueOf(code, static_cast<EspCode>(state));
}

}  // namespace boot_shell
