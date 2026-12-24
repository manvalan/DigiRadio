// uses-cert: stamp-file GOLD D2C5-D61E-AD6A-B4B2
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
// uses-cert: stamp GOLD 362A-2DD1-6222-8E60
bool onExternalChip(const esp_partition_t* partition) noexcept
{
    return partition->flash_chip != nullptr &&
           partition->flash_chip != esp_flash_default_chip;
}

}  // namespace

// uses-cert: stamp GOLD EF55-25EC-65C9-9610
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

// uses-cert: stamp GOLD 1B6C-73F8-E72E-4533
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

// uses-cert: stamp GOLD 57B3-0402-78DD-EE15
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

// uses-cert: stamp GOLD 5F65-5502-C78C-32DD
platform::PlatformStatus IdfLittleFsApi::mount(
    const storage::PartitionHandle& partition)
{
    esp_vfs_littlefs_conf_t config{};
    config.base_path = kMountPath;
    config.partition = idfPartition(partition);
    config.format_if_mount_failed = false;
    return idfStatus(esp_vfs_littlefs_register(&config));
}

// uses-cert: stamp GOLD 2CAC-2B79-600E-823C
platform::PlatformStatus IdfLittleFsApi::unmount(
    const storage::PartitionHandle& partition)
{
    return idfStatus(
        esp_vfs_littlefs_unregister_partition(idfPartition(partition)));
}

// uses-cert: stamp GOLD 4D9B-F0BA-7D4A-9F28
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
