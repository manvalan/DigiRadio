// uses-cert: stamp-file GOLD F032-16A0-C546-BA52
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

// uses-cert: stamp GOLD 2486-15BA-57AE-7583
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

// uses-cert: stamp GOLD 300A-7547-4BEF-3F4F
platform::PlatformStatus IdfLittleFsApi::read(
    const storage::PartitionHandle& partition, core::FlashOffset at,
    std::span<std::uint8_t> out) const
{
    const esp_partition_t* part = idfPartition(partition);
    if (!onExternalChip(part)) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    return idfStatus(esp_flash_read(
        part->flash_chip, out.data(),
        static_cast<std::uint32_t>(at.fromOrigin().value()),
        static_cast<std::uint32_t>(out.size())));
}

// uses-cert: stamp GOLD 3E92-6D66-C872-0192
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

// uses-cert: stamp GOLD 1BB5-C465-04E8-34A8
platform::PlatformStatus IdfLittleFsApi::mount(
    const storage::PartitionHandle& partition)
{
    esp_vfs_littlefs_conf_t config{};
    config.base_path = kMountPath;
    config.partition = idfPartition(partition);
    config.format_if_mount_failed = false;
    return idfStatus(esp_vfs_littlefs_register(&config));
}

// uses-cert: stamp GOLD CABE-041B-5F91-3348
platform::PlatformStatus IdfLittleFsApi::unmount(
    const storage::PartitionHandle& partition)
{
    return idfStatus(
        esp_vfs_littlefs_unregister_partition(idfPartition(partition)));
}

// uses-cert: stamp GOLD F15B-E1B2-E33C-B85C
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
