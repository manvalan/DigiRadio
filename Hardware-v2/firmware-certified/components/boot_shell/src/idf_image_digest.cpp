// uses-cert: stamp-file GOLD 5AB4-5E27-BD43-3E49
/// @file
/// ESP-IDF forwarder of the running image port.

#include "boot_shell/idf_image_digest.hpp"

#include <array>
#include <cstdint>

#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace boot_shell {

std::expected<core::Sha256Digest, boot::BootError>
// uses-cert: stamp GOLD C709-D0F5-E37C-01E7
IdfImageDigest::appendedDigest() const
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    const esp_err_t read = esp_partition_get_sha256(
        esp_ota_get_running_partition(), raw.data());
    if (read != ESP_OK) {
        return std::unexpected(boot::BootError::SlotReadFailed);
    }
    return core::Sha256Digest{raw};
}

}  // namespace boot_shell
