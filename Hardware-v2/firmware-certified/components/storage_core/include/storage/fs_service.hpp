// uses-cert: stamp-file GOLD 9F0C-ED97-A6C4-DDB9
/// @file
/// The one owner of the filesystem: it mounts on the step of the services,
/// formats on the fs task, and serves files and state to every task.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "storage/file_store.hpp"
#include "storage/fs_access.hpp"
#include "storage/format_slot.hpp"
#include "storage/fs_job.hpp"
#include "storage/fs_mount.hpp"
#include "storage/fs_state.hpp"
#include "storage/ota_state.hpp"
#include "storage/u3_probe.hpp"

namespace storage {

/// Serialises mount, format and files.
// uses-cert: stamp GOLD C685-5E92-7D24-ED4C
class FsService final : public IFileStore {
public:
    /// What the service works with. All must outlive it.
    // uses-cert: stamp GOLD 3588-17E0-0177-14B3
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
        /// The lock and the state, shared with the file ports.
        FsAccess& access;
    };

    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 9490-C78C-F4DA-FF8D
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

    /// The latest state. It does not block on a mount or a format.
    // uses-cert: stamp GOLD 3B43-058D-83C2-1A77
    [[nodiscard]] FsSnapshot snapshot() const {
        return parts_.access.box().read();
    }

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
    std::optional<U3Probe> probe_;
    FormatSlot slot_;
};

}  // namespace storage
