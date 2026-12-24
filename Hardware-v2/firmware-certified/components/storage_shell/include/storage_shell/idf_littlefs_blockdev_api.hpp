// uses-cert: stamp-file GOLD 7FC8-E4EA-E4CC-633D
/// @file
/// ILittleFsApi over esp_littlefs on the block device of U3, with no
/// esp_flash and no SPI peripheral. Target only.
#pragma once

#include "storage_shell/littlefs_api.hpp"
#include "storage_shell/u3_block_device.hpp"
#include "storage_shell/u3_block_ops.hpp"

namespace storage_shell {

/// The calls of the volume on the one block device of U3. Any other
/// partition handle is Denied.
// uses-cert: stamp GOLD E5FA-EBFD-D0B2-5DB7
class IdfLittleFsBlockdevApi final : public ILittleFsApi {
public:
    /// Both must outlive the calls.
    // uses-cert: stamp GOLD 66ED-E7F0-9AB1-06C1
    IdfLittleFsBlockdevApi(U3BlockDevice& device, U3BlockOps& ops) noexcept
        : device_{device}, ops_{ops}
    {
    }

    /// kU3FsRegion, for the block device of U3.
    [[nodiscard]] platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle& partition) const override;

    /// Reads through the block operations.
    [[nodiscard]] platform::PlatformStatus read(
        const storage::PartitionHandle& partition, core::FlashOffset at,
        std::span<std::uint8_t> out) const override;

    /// Erases the block sector by sector, each read back.
    [[nodiscard]] platform::PlatformStatus erase(
        const storage::PartitionHandle& partition,
        const core::FlashRegion& block) override;

    /// Writes an empty volume through the library; only LittleFsVolume
    /// calls it, after its own erase.
    [[nodiscard]] platform::PlatformStatus formatEmpty(
        const storage::PartitionHandle& partition) override;

    /// esp_vfs_littlefs_register with conf.blockdev; never formats.
    [[nodiscard]] platform::PlatformStatus mount(
        const storage::PartitionHandle& partition) override;

    /// esp_vfs_littlefs_unregister_blockdev.
    [[nodiscard]] platform::PlatformStatus unmount(
        const storage::PartitionHandle& partition) override;

    /// esp_littlefs_blockdev_info.
    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage(
        const storage::PartitionHandle& partition) const override;

private:
    /// Denied unless the handle is the block device of U3.
    [[nodiscard]] platform::PlatformStatus ours(
        const storage::PartitionHandle& partition) const;

    U3BlockDevice& device_;
    U3BlockOps& ops_;
};

}  // namespace storage_shell
