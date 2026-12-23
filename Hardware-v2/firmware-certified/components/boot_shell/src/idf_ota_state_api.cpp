// uses-cert: stamp-file GOLD 8C7A-687B-C493-5432
/// @file
/// ESP-IDF forwarders of the read-only seam over the OTA data.

#include "boot_shell/idf_ota_state_api.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace boot_shell {

// uses-cert: stamp GOLD 349B-620A-5AE5-A701
EspResult<EspCode> IdfOtaStateApi::slotState(std::uint8_t subtype) const
{
    const esp_partition_t* partition = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, static_cast<esp_partition_subtype_t>(subtype),
        nullptr);
    if (partition == nullptr) {
        return std::unexpected(kEspErrNotFound);
    }
    esp_ota_img_states_t state{};
    const EspCode code = esp_ota_get_state_partition(partition, &state);
    return valueOf(code, static_cast<EspCode>(state));
}

// uses-cert: stamp GOLD 7F62-6FE0-A46E-2D99
std::optional<std::uint8_t> IdfOtaStateApi::bootSubtype() const
{
    const esp_partition_t* boot = esp_ota_get_boot_partition();
    if (boot == nullptr) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>(boot->subtype);
}

}  // namespace boot_shell
