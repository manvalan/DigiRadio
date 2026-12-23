// uses-cert: stamp-file GOLD 2960-0A1B-33BD-7D9E
/// @file
/// ESP-IDF forwarder of the running image port.

#include "boot_shell/idf_image_digest.hpp"

#include <array>
#include <cstdint>

#include "boot_shell/ota_subtypes.hpp"
#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace boot_shell {

namespace {

/// The appended digest of a partition; none of a missing partition.
// uses-cert: stamp GOLD A327-179C-0A48-984A
std::expected<core::Sha256Digest, boot::BootError> digestOfPartition(
    const esp_partition_t* partition)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    if (partition == nullptr ||
        esp_partition_get_sha256(partition, raw.data()) != ESP_OK) {
        return std::unexpected(boot::BootError::SlotReadFailed);
    }
    return core::Sha256Digest{raw};
}

}  // namespace

std::expected<core::Sha256Digest, boot::BootError>
// uses-cert: stamp GOLD DB7E-041D-94D3-A383
IdfImageDigest::appendedDigest() const
{
    return digestOfPartition(esp_ota_get_running_partition());
}

// uses-cert: stamp GOLD 96E9-44F7-013C-1105
std::expected<core::Sha256Digest, boot::BootError> IdfSlotDigest::digestOf(
    core::SlotIndex slot) const
{
    const auto subtype = static_cast<esp_partition_subtype_t>(
        subtypeOfSlot(slot.value().value()));
    return digestOfPartition(esp_partition_find_first(ESP_PARTITION_TYPE_APP,
                                                      subtype, nullptr));
}

}  // namespace boot_shell
