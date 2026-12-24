// uses-cert: stamp-file GOLD 1403-F780-DFEB-18CD
/// @file
/// ILittleFsApi over esp_littlefs and esp_flash. Compiled for the target
/// only; formatEmpty is in littlefs_volume.cpp.
#pragma once

#include "storage_shell/littlefs_api.hpp"

namespace storage_shell {

/// The calls as ESP-IDF and esp_littlefs offer them.
// uses-cert: stamp GOLD 83CA-ACB4-102A-0468
class IdfLittleFsApi final : public ILittleFsApi {
public:
    [[nodiscard]] platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle& partition) const override;

    [[nodiscard]] platform::PlatformStatus read(
        const storage::PartitionHandle& partition, core::FlashOffset at,
        std::span<std::uint8_t> out) const override;

    [[nodiscard]] platform::PlatformStatus erase(
        const storage::PartitionHandle& partition,
        const core::FlashRegion& block) override;

    [[nodiscard]] platform::PlatformStatus formatEmpty(
        const storage::PartitionHandle& partition) override;

    [[nodiscard]] platform::PlatformStatus mount(
        const storage::PartitionHandle& partition) override;

    [[nodiscard]] platform::PlatformStatus unmount(
        const storage::PartitionHandle& partition) override;

    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage(
        const storage::PartitionHandle& partition) const override;
};

}  // namespace storage_shell
