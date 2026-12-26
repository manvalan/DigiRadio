// uses-cert: stamp-file GOLD C55F-5811-15D1-81A3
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
#include "storage/format_window.hpp"
#include "storage/fs_job.hpp"
#include "storage/fs_mount.hpp"
#include "storage/fs_state.hpp"
#include "storage/ota_state.hpp"
#include "storage/u3_probe.hpp"

namespace storage {

/// Serialises mount, format and files.
// uses-cert: stamp GOLD 14B1-6AE2-BAA7-6D99
class FsService final : public IFileStore {
public:
    /// What the service works with. All must outlive it.
    // uses-cert: stamp GOLD 5D87-4510-5567-EE9D
    struct Parts {
        /// Decides, mounts and formats.
        FsMount& mount;
        /// The files of the mounted volume.
        FileStore& files;
        /// The volume, for its room.
        const IFsVolume& volume;
        /// Raw files, for the leftovers.
        IFileIo& io;
        /// The update, the power and the trial.
        FsGuards guards;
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

    /// One short step of the fs task: the first one mounts, a later one
    /// hands a requested format over. When the volume of a blank part does
    /// not mount, its format is handed over once, at the first step, that
    /// one too, at which no update, low battery or trial holds it; a
    /// person's format takes its place. It publishes Formatting and
    /// returns: it never waits for an erase. During an update it does
    /// nothing.
    [[nodiscard]] platform::PlatformStatus step();

    /// Runs a handed format, mounts and publishes the result. Only the fs
    /// task calls it, at the given instant: it blocks for as long as the
    /// format takes, and the instant is published as its start.
    [[nodiscard]] platform::PlatformStatus runFormat(
        FsJob job, core::Instant<core::ms> startedAt);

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
    /// Mounts after the recorded probe and clears the leftovers. A blank
    /// part that does not mount is left waiting for its format.
    [[nodiscard]] platform::PlatformStatus mountProbed();

    /// Publishes Formatting and queues the next format, if a person asked
    /// for one or a blank part may start its own; a refused job leaves what
    /// was there before.
    [[nodiscard]] platform::PlatformStatus handOverNext();

    /// Publishes what the mount and the volume say now.
    void publish();

    Parts parts_;
    std::optional<U3Probe> probe_;
    FormatSlot slot_;
    /// Why the part waits for a format without a person, blank or with a
    /// format that was cut, until the format is handed over.
    std::optional<FsReason> blank_;
};

}  // namespace storage
