// uses-cert: stamp-file GOLD A0E4-D93F-0FF9-7199
/// @file
/// The one owner of the filesystem: it mounts on the step of the services,
/// formats on the fs task, and serves files and state to every task.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>
#include <span>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "storage/file_store.hpp"
#include "storage/format_slot.hpp"
#include "storage/fs_job.hpp"
#include "storage/fs_mount.hpp"
#include "storage/fs_state.hpp"
#include "storage/fs_timing_recorder.hpp"
#include "storage/ota_state.hpp"
#include "storage/snapshot_box.hpp"
#include "storage/u3_probe.hpp"

namespace storage {

/// Serialises mount, format and files.
// uses-cert: stamp GOLD CE2C-C98D-1567-7A09
class FsService final : public IFileStore, public IFsStateSource {
public:
    /// What the service works with. All must outlive it.
    // uses-cert: stamp GOLD E427-53B2-89BA-9BCD
    struct Parts {
        /// Decides, mounts and formats.
        FsMount& mount;
        /// The files of the mounted volume.
        FileStore& files;
        /// The volume, for its room.
        const IFsVolume& volume;
        /// Raw files, for the leftovers.
        IFileIo& io;
        /// The firmware update.
        const IOtaState& ota;
        /// Carries a format to the fs task.
        IFsJobQueue& jobs;
        /// The measures of this boot.
        FsTimingRecorder& timing;
    };

    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 83E7-92B6-51B5-E757
    explicit FsService(const Parts& parts) noexcept : parts_{parts} {}

    /// Records the probe of U3. It calls no volume, so the boot may call it.
    void start(const U3Probe& probe);

    /// One short step of the services cycle, after the boot: the first one
    /// mounts, a later one hands a requested format to the fs task. When
    /// the volume of a blank part does not mount, the first step hands its
    /// format over too, once. It publishes Formatting and returns: it never
    /// waits for an erase. During an update it does nothing.
    [[nodiscard]] platform::PlatformStatus step();

    /// Runs a handed format, mounts and publishes the result. Only the fs
    /// task calls it: it blocks for as long as the format takes.
    [[nodiscard]] platform::PlatformStatus runFormat(FsJob job);

    /// Asks the next step to format a missing volume. It does not block on
    /// a mount or a format.
    [[nodiscard]] std::expected<void, FsRequestError> requestFormat(
        const platform::ExplicitCommand& command);

    /// The latest state, with the measures as they are now. It does not
    /// block on a mount or a format.
    [[nodiscard]] FsSnapshot snapshot() const override;

    [[nodiscard]] std::expected<ReplaceOutcome, FsFileError> replace(
        const FileName& name, std::span<const std::uint8_t> data) override;

    [[nodiscard]] std::expected<core::Size<core::bytes>, FsFileError> read(
        const FileName& name, std::span<std::uint8_t> out) const override;

    [[nodiscard]] std::expected<void, FsFileError> remove(
        const FileName& name) override;

private:
    /// Mounts after the recorded probe and clears the leftovers, or hands
    /// over the format of a blank part that does not mount. When it cannot
    /// hand it over, also because an update has started, the probe is kept
    /// and the next step begins again.
    [[nodiscard]] platform::PlatformStatus mountProbed();

    /// Publishes Formatting and queues the job; a refused job leaves what
    /// was there before.
    [[nodiscard]] platform::PlatformStatus handOver(FsJob job);

    /// Publishes what the mount and the volume say now.
    void publish();

    Parts parts_;
    mutable std::mutex lock_;
    std::optional<U3Probe> probe_;
    FormatSlot slot_;
    /// Mutable: a failed read marks it.
    mutable SnapshotBox box_;
};

}  // namespace storage
