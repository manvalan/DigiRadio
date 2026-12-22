// uses-cert: stamp-file GOLD 7CF0-6D68-E3E5-3805
/// @file
/// The volume of the filesystem over esp_littlefs on U3.
#pragma once

#include <optional>

#include "storage/flash_attach.hpp"
#include "storage/fs_volume.hpp"
#include "storage/ota_state.hpp"
#include "storage/u3_probe.hpp"
#include "storage/yield.hpp"
#include "storage_shell/littlefs_api.hpp"

namespace storage_shell {

/// What the volume works with; all must outlive it.
// uses-cert: stamp GOLD B364-2E4D-6BF2-0CAF
struct LittleFsParts {
    /// Makes U3 a partition.
    storage::IFlashAttach& flash;
    /// The library and the flash.
    ILittleFsApi& calls;
    /// Gives the processor away between erases.
    storage::IYield& yield;
    /// Whether an update is being received.
    const storage::IOtaState& ota;
};

/// IFsVolume on U3. Calls are serialised by the caller (FsService). It
/// never formats on its own.
// uses-cert: stamp GOLD E5E1-B8CC-746F-2BA6
class LittleFsVolume final : public storage::IFsVolume {
public:
    /// Build it after the probe: only an ID read from an idle U3 is kept,
    /// and without one nothing is attached.
    LittleFsVolume(const LittleFsParts& parts,
                   const storage::U3Probe& probe) noexcept;

    [[nodiscard]] platform::PlatformStatus mount(
        storage::FsTarget target) override;

    /// Erases the region of U3 block by block, yielding after each one,
    /// then writes an empty filesystem. An update stops it with
    /// OtaInProgress, also between two blocks.
    [[nodiscard]] platform::PlatformStatus format(
        storage::FsTarget target) override;

    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage()
        const override;

private:
    /// The partition of the target, attached with the probed ID.
    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    partitionFor(storage::FsTarget target);

    /// OtaInProgress while an update is being received.
    [[nodiscard]] platform::PlatformStatus updateGuard() const;

    [[nodiscard]] platform::PlatformStatus unmountIfMounted();

    /// Erases the partition, only when it lies in kU3FsRegion.
    [[nodiscard]] platform::PlatformStatus eraseAll(
        const storage::PartitionHandle& partition);

    [[nodiscard]] platform::PlatformStatus eraseBlocks(
        const storage::PartitionHandle& partition,
        const core::FlashRegion& region);

    LittleFsParts parts_;
    std::optional<storage::JedecId> probed_;
    std::optional<storage::PartitionHandle> mounted_;
};

}  // namespace storage_shell
