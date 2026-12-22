// uses-cert: stamp-file GOLD 6665-1F44-1B6E-DE00
/// @file
/// Seam over the ESP-IDF calls on the filesystem partition of U3.
#pragma once

#include "core/flash_region.hpp"
#include "platform/platform_error.hpp"
#include "storage/flash_attach.hpp"
#include "storage/fs_volume.hpp"

namespace storage_shell {

/// LittleFS and the flash below it, on one registered partition.
// uses-cert: stamp GOLD 4635-00D9-5588-1E4B
class ILittleFsApi {
public:
    /// Implementations are released through this interface.
    virtual ~ILittleFsApi() = default;

    /// The addresses of U3 that the partition covers. A partition of the
    /// flash of the chip is Denied.
    [[nodiscard]] virtual platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle& partition) const = 0;

    /// Erases one block of U3, given in its addresses.
    [[nodiscard]] virtual platform::PlatformStatus erase(
        const storage::PartitionHandle& partition,
        const core::FlashRegion& block) = 0;

    /// Writes an empty filesystem on the partition, without mounting it.
    [[nodiscard]] virtual platform::PlatformStatus formatEmpty(
        const storage::PartitionHandle& partition) = 0;

    /// Mounts the partition. A failed mount writes nothing.
    [[nodiscard]] virtual platform::PlatformStatus mount(
        const storage::PartitionHandle& partition) = 0;

    /// Takes the mounted partition away.
    [[nodiscard]] virtual platform::PlatformStatus unmount(
        const storage::PartitionHandle& partition) = 0;

    /// Room of the mounted partition.
    [[nodiscard]] virtual platform::PlatformResult<storage::FsUsage> usage(
        const storage::PartitionHandle& partition) const = 0;
};

}  // namespace storage_shell
