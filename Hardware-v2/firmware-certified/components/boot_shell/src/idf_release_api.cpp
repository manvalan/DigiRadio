// uses-cert: stamp-file GOLD 9D9B-9BBA-EF6D-E609
/// @file
/// ESP-IDF forwarders of the release seam.

#include "boot_shell/idf_release_api.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "boot_shell/esp_constants.hpp"
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace boot_shell {

namespace {

/// The text of a descriptor field, which may fill it without terminator.
template <std::size_t Size>
// uses-cert: stamp GOLD 63C6-00BB-6D8E-87A5
std::string fieldText(const char (&field)[Size])
{
    return std::string(field, strnlen(field, Size));
}

/// Bytes of the image in the partition, its appended digest included.
// uses-cert: stamp GOLD E457-C75C-08C9-EB5C
EspResult<std::uint32_t> imageLength(const esp_partition_t& partition)
{
    const esp_partition_pos_t position{partition.address, partition.size};
    esp_image_metadata_t metadata{};
    const EspCode code = esp_image_get_metadata(&position, &metadata);
    if (code != kEspOk) {
        return std::unexpected(code);
    }
    return metadata.image_len;
}

/// SHA-256 of the first bytes of the partition. esp_partition_get_sha256
/// answers an application partition with the digest appended to the image,
/// which does not cover the whole file; described as data, the same bytes
/// are all hashed.
// uses-cert: stamp GOLD C27D-0553-34AF-41FF
EspResult<core::Sha256Digest> digestOfBytes(esp_partition_t partition,
                                            std::uint32_t length)
{
    partition.type = ESP_PARTITION_TYPE_DATA;
    partition.size = length;
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    const EspCode code = esp_partition_get_sha256(&partition, raw.data());
    if (code != kEspOk) {
        return std::unexpected(code);
    }
    return core::Sha256Digest{raw};
}

}  // namespace

// uses-cert: stamp GOLD 3E95-216E-3617-B2AA
EspAppNames IdfReleaseApi::runningNames() const
{
    const esp_app_desc_t* description = esp_app_get_description();
    return {fieldText(description->project_name),
            fieldText(description->version)};
}

// uses-cert: stamp GOLD 66AC-64F5-4BCE-86CA
core::Sha256Digest IdfReleaseApi::runningElfSha256() const
{
    return core::Sha256Digest{
        std::to_array(esp_app_get_description()->app_elf_sha256)};
}

// uses-cert: stamp GOLD CDE1-D6E2-EAFC-39A8
EspResult<core::Sha256Digest> IdfReleaseApi::runningImageSha256() const
{
    const esp_partition_t* running = esp_ota_get_running_partition();
    return imageLength(*running).and_then([running](std::uint32_t length) {
        return digestOfBytes(*running, length);
    });
}

}  // namespace boot_shell
