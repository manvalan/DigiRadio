// uses-cert: stamp-file GOLD DA44-EF01-36B9-E685
/// @file
/// The esp_littlefs and esp_flash calls of the volume.
///
/// The erase goes to esp_flash on the chip of the partition and refuses the
/// flash of the module, so no erase of this file can reach the NVS or the
/// firmware.
#include "storage_shell/idf_littlefs_api.hpp"

#include <cstddef>
#include <cstdint>

#include "esp_flash.h"
#include "esp_littlefs.h"

#include "storage_shell/idf_partition.hpp"
#include "storage_shell/idf_status.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {
namespace {

/// Whether the partition is on a chip other than the one of the module.
// uses-cert: stamp GOLD AE1B-14F2-29FA-746D
bool onExternalChip(const esp_partition_t* partition) noexcept
{
    return partition->flash_chip != nullptr &&
           partition->flash_chip != esp_flash_default_chip;
}

}  // namespace

// uses-cert: stamp GOLD E02D-927D-4313-0102
platform::PlatformResult<core::FlashRegion> IdfLittleFsApi::extent(
    const storage::PartitionHandle& partition) const
{
    const esp_partition_t* part = idfPartition(partition);
    if (!onExternalChip(part)) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    const auto region = core::FlashRegion::make(
        core::FlashOffset{core::Size<core::bytes>{part->address}},
        core::Size<core::bytes>{part->size});
    if (!region) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return *region;
}

// uses-cert: stamp GOLD 0EB8-08B1-D6C8-73FB
platform::PlatformStatus IdfLittleFsApi::erase(
    const storage::PartitionHandle& partition, const core::FlashRegion& block)
{
    const esp_partition_t* part = idfPartition(partition);
    if (!onExternalChip(part)) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    return idfStatus(esp_flash_erase_region(
        part->flash_chip,
        static_cast<std::uint32_t>(block.start().fromOrigin().value()),
        static_cast<std::uint32_t>(block.length().value())));
}

// uses-cert: stamp GOLD BABC-9AC7-1E54-3F4F
platform::PlatformStatus IdfLittleFsApi::mount(
    const storage::PartitionHandle& partition)
{
    esp_vfs_littlefs_conf_t config{};
    config.base_path = kMountPath;
    config.partition = idfPartition(partition);
    config.format_if_mount_failed = false;
    return idfStatus(esp_vfs_littlefs_register(&config));
}

// uses-cert: stamp GOLD 0CA7-D476-5498-DCF8
platform::PlatformStatus IdfLittleFsApi::unmount(
    const storage::PartitionHandle& partition)
{
    return idfStatus(
        esp_vfs_littlefs_unregister_partition(idfPartition(partition)));
}

// uses-cert: stamp GOLD 20CF-E615-5BD8-13D8
platform::PlatformResult<storage::FsUsage> IdfLittleFsApi::usage(
    const storage::PartitionHandle& partition) const
{
    std::size_t total = 0;
    std::size_t used = 0;
    const auto read = idfStatus(esp_littlefs_partition_info(
        idfPartition(partition), &total, &used));
    if (!read) {
        return std::unexpected{read.error()};
    }
    const auto usage = storage::FsUsage::make(
        core::Size<core::bytes>{total}, core::Size<core::bytes>{used});
    if (!usage) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return *usage;
}

}  // namespace storage_shell
