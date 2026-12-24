// uses-cert: stamp-file GOLD C9A0-0677-F0A5-231A
/// @file
/// ILittleFsApi over esp_littlefs on the block device of U3. Target only.

#include "storage_shell/idf_littlefs_blockdev_api.hpp"

#include <cstddef>
#include <cstdint>

#include "esp_littlefs.h"

#include "storage/fs_region.hpp"
#include "storage_shell/idf_status.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

namespace {

/// The byte of the block device at an offset of U3.
// uses-cert: stamp GOLD 5129-E148-5BAB-40CD
std::uint64_t deviceAddress(core::FlashOffset at)
{
    return static_cast<std::uint64_t>(
        (at - storage::kU3FsRegion.start()).value());
}

}  // namespace

// uses-cert: stamp GOLD 2AE2-C898-70F5-7BE1
platform::PlatformResult<core::FlashRegion> IdfLittleFsBlockdevApi::extent(
    const storage::PartitionHandle& partition) const
{
    return ours(partition).transform([] { return storage::kU3FsRegion; });
}

// uses-cert: stamp GOLD 3AD7-E839-D8E4-B63A
platform::PlatformStatus IdfLittleFsBlockdevApi::read(
    const storage::PartitionHandle& partition, core::FlashOffset at,
    std::span<std::uint8_t> out) const
{
    return ours(partition).and_then(
        [&] { return ops_.read(deviceAddress(at), out); });
}

// uses-cert: stamp GOLD A021-FB55-C23A-0257
platform::PlatformStatus IdfLittleFsBlockdevApi::erase(
    const storage::PartitionHandle& partition, const core::FlashRegion& block)
{
    return ours(partition).and_then([&] {
        return ops_.erase(deviceAddress(block.start()),
                          static_cast<std::size_t>(block.length().value()));
    });
}

// uses-cert: stamp GOLD 10A1-3A09-FB78-390A
platform::PlatformStatus IdfLittleFsBlockdevApi::formatEmpty(
    const storage::PartitionHandle& partition)
{
    return ours(partition).and_then([&] {
        return idfStatus(esp_littlefs_format_blockdev(device_.blockdev()));
    });
}

// uses-cert: stamp GOLD 42F3-89A6-1242-9E95
platform::PlatformStatus IdfLittleFsBlockdevApi::mount(
    const storage::PartitionHandle& partition)
{
    return ours(partition).and_then([&] {
        esp_vfs_littlefs_conf_t config{};
        config.base_path = kMountPath;
        config.blockdev = device_.blockdev();
        config.format_if_mount_failed = false;
        return idfStatus(esp_vfs_littlefs_register(&config));
    });
}

// uses-cert: stamp GOLD 6296-5A05-D6A9-8EAF
platform::PlatformStatus IdfLittleFsBlockdevApi::unmount(
    const storage::PartitionHandle& partition)
{
    return ours(partition).and_then([&] {
        return idfStatus(
            esp_vfs_littlefs_unregister_blockdev(device_.blockdev()));
    });
}

// uses-cert: stamp GOLD F637-569A-461A-B1B5
platform::PlatformResult<storage::FsUsage> IdfLittleFsBlockdevApi::usage(
    const storage::PartitionHandle& partition) const
{
    std::size_t total = 0;
    std::size_t used = 0;
    const auto read = ours(partition).and_then([&] {
        return idfStatus(
            esp_littlefs_blockdev_info(device_.blockdev(), &total, &used));
    });
    if (!read) {
        return std::unexpected{read.error()};
    }
    const auto usage = storage::FsUsage::make(
        core::Size<core::bytes>{static_cast<std::int64_t>(total)},
        core::Size<core::bytes>{static_cast<std::int64_t>(used)});
    if (!usage) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return *usage;
}

// uses-cert: stamp GOLD 64B6-6095-158D-4FCA
platform::PlatformStatus IdfLittleFsBlockdevApi::ours(
    const storage::PartitionHandle& partition) const
{
    if (partition.get() != device_.blockdev()) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    return {};
}

}  // namespace storage_shell
