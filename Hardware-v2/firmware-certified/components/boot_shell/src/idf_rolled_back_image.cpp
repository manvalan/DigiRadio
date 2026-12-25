// uses-cert: stamp-file GOLD 7A37-A0EC-D93E-8271
/// @file
/// ESP-IDF forwarder of the rolled back image.

#include "boot_shell/idf_rolled_back_image.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "esp_app_desc.h"
#include "esp_ota_ops.h"

namespace boot_shell {

// uses-cert: stamp GOLD B679-665D-4D62-0A05
std::optional<core::Sha256Digest> IdfRolledBackImage::rolledBack() const
{
    const esp_partition_t* slot = esp_ota_get_last_invalid_partition();
    esp_app_desc_t description{};
    if (slot == nullptr ||
        esp_ota_get_partition_description(slot, &description) != ESP_OK) {
        return std::nullopt;
    }
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    static_assert(sizeof(esp_app_desc_t::app_elf_sha256) ==
                  core::Sha256Tag::kLength);
    std::ranges::copy(description.app_elf_sha256, raw.begin());
    return core::Sha256Digest{raw};
}

}  // namespace boot_shell
