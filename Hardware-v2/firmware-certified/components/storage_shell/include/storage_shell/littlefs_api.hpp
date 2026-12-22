// uses-cert: stamp-file GOLD 33D4-7A16-58C9-0EBE
/// @file
/// Seam over the ESP-IDF calls on the filesystem partition of U3.
#pragma once

#include <cstdint>
#include <span>

#include "core/flash_region.hpp"
#include "platform/platform_error.hpp"
#include "storage/flash_attach.hpp"
#include "storage/fs_volume.hpp"

namespace storage_shell {

/// LittleFS and the flash below it, on one registered partition.
// uses-cert: stamp GOLD 76B8-7518-B785-68D0
class ILittleFsApi {
public:
    /// Implementations are released through this interface.
    virtual ~ILittleFsApi() = default;

    /// The addresses of U3 that the partition covers. A partition of the
    /// flash of the chip is Denied.
    [[nodiscard]] virtual platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle& partition) const = 0;

    /// Reads U3 from the address on, filling all of out.
    [[nodiscard]] virtual platform::PlatformStatus read(
        const storage::PartitionHandle& partition, core::FlashOffset at,
        std::span<std::uint8_t> out) const = 0;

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
