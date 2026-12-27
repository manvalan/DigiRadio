// uses-cert: stamp-file GOLD FEB8-78AB-DE34-0720
/// @file
/// The volume of the filesystem over esp_littlefs on U3.
#pragma once

#include <atomic>
#include <optional>

#include "storage/external_flash_identity.hpp"
#include "storage/flash_attach.hpp"
#include "storage/format_progress.hpp"
#include "storage/fs_volume.hpp"
#include "storage/heartbeat.hpp"
#include "storage/ota_state.hpp"
#include "storage/u3_probe.hpp"
#include "storage/yield.hpp"
#include "storage_shell/littlefs_api.hpp"

namespace storage_shell {

/// What the volume works with; all must outlive it.
// uses-cert: stamp GOLD D27B-DFD9-F1EF-AC0C
struct LittleFsParts {
    /// Makes U3 a partition.
    storage::IFlashAttach& flash;
    /// The library and the flash.
    ILittleFsApi& calls;
    /// Gives the processor away between erases.
    storage::IYield& yield;
    /// Whether an update is being received.
    const storage::IOtaState& ota;
    /// Beats for the task that formats, after each erased block.
    storage::IHeartbeat& heart;
    /// Told how far the format has gone, after each erased block.
    storage::IFormatProgressSink& progress;
};

/// IFsVolume on U3. Calls are serialised by the caller (FsService). It
/// never formats on its own. activity() may be asked by any task.
// uses-cert: stamp GOLD 3F4C-59C3-FDD7-07BD
class LittleFsVolume final : public storage::IFsVolume,
                             public storage::IU3Activity {
public:
    /// Build it after the probe: only an ID read from an idle U3 is kept,
    /// and without one nothing is attached.
    LittleFsVolume(const LittleFsParts& parts,
                   const storage::U3Probe& probe) noexcept;

    [[nodiscard]] platform::PlatformStatus mount(
        storage::FsTarget target) override;

    /// Erases the region of U3 block by block, beating and yielding after
    /// each one, then writes an empty filesystem. An update stops it with
    /// OtaInProgress, also between two blocks.
    [[nodiscard]] platform::PlatformStatus format(
        storage::FsTarget target) override;

    /// Samples U3 as storage::sampledContent says.
    [[nodiscard]] platform::PlatformResult<storage::FsContent> content(
        storage::FsTarget target) override;

    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage()
        const override;

    /// Erasing for as long as a format() runs.
    // uses-cert: stamp GOLD 27DB-CA96-BDA4-7D56
    [[nodiscard]] storage::U3Activity activity() const override
    {
        return activity_.load();
    }

private:
    /// The partition of the target, attached with the probed ID.
    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    partitionFor(storage::FsTarget target);

    /// OtaInProgress while an update is being received.
    [[nodiscard]] platform::PlatformStatus updateGuard() const;

    [[nodiscard]] platform::PlatformStatus unmountIfMounted();

    /// Erases the partition and writes an empty filesystem on it, showing
    /// U3 as erasing meanwhile.
    [[nodiscard]] platform::PlatformStatus wipe(
        const storage::PartitionHandle& partition);

    /// Erases the partition, only when it lies in kU3FsRegion.
    [[nodiscard]] platform::PlatformStatus eraseAll(
        const storage::PartitionHandle& partition);

    /// Erases the region block by block, forward from its start, and tells
    /// the progress after each block.
    [[nodiscard]] platform::PlatformStatus eraseBlocks(
        const storage::PartitionHandle& partition,
        const core::FlashRegion& region);

    LittleFsParts parts_;
    std::optional<storage::JedecId> probed_;
    std::optional<storage::PartitionHandle> mounted_;
    std::atomic<storage::U3Activity> activity_{storage::U3Activity::Idle};
};

}  // namespace storage_shell
