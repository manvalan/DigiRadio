// uses-cert: stamp-file GOLD 20DA-3EC3-AA89-F918
/// @file
/// ESP-IDF forwarder of the running image port.

#include "boot_shell/idf_image_digest.hpp"

#include <array>
#include <cstdint>

#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace boot_shell {

std::expected<core::Sha256Digest, boot::BootError>
// uses-cert: stamp GOLD ABAD-1414-4D47-86C6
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
