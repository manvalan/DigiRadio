// uses-cert: stamp-file GOLD 6855-A8B9-3BBC-BA01
/// @file
/// The one owner of the filesystem: it mounts and formats on the step of a
/// task, and serves files and state to every task.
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
#include "storage/fs_mount.hpp"
#include "storage/fs_state.hpp"
#include "storage/ota_state.hpp"
#include "storage/snapshot_box.hpp"
#include "storage/u3_probe.hpp"

namespace storage {

/// Serialises mount, format and files.
// uses-cert: stamp GOLD E14C-8D7A-CF2A-1691
class FsService final : public IFileStore {
public:
    /// What the service works with. All must outlive it.
    // uses-cert: stamp GOLD 97F0-B2B4-4BB9-C063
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
    };

    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 83E7-92B6-51B5-E757
    explicit FsService(const Parts& parts) noexcept : parts_{parts} {}

    /// Records the probe of U3. It calls no volume, so the boot may call it.
    void start(const U3Probe& probe);

    /// One step of the services cycle, after the boot: the first one mounts,
    /// a later one runs a requested format. When the volume of a blank part
    /// does not mount, the first step also formats it, once, and mounts it;
    /// it publishes Formatting meanwhile. It blocks for as long as all that
    /// takes. During an update it does nothing.
    [[nodiscard]] platform::PlatformStatus step();

    /// Asks the next step to format a missing volume. It does not block on
    /// a mount or a format.
    [[nodiscard]] std::expected<void, FsRequestError> requestFormat(
        const platform::ExplicitCommand& command);

    /// The latest state. It does not block on a mount or a format.
    // uses-cert: stamp GOLD 2635-5AB8-DAEB-7057
    [[nodiscard]] FsSnapshot snapshot() const { return box_.read(); }

    [[nodiscard]] std::expected<ReplaceOutcome, FsFileError> replace(
        const FileName& name, std::span<const std::uint8_t> data) override;

    [[nodiscard]] std::expected<core::Size<core::bytes>, FsFileError> read(
        const FileName& name, std::span<std::uint8_t> out) const override;

    [[nodiscard]] std::expected<void, FsFileError> remove(
        const FileName& name) override;

private:
    /// Mounts after the recorded probe and clears the leftovers.
    [[nodiscard]] platform::PlatformStatus mountProbed();

    /// Formats the blank part, unless an update has started: then the
    /// probe is kept and the next step begins again.
    [[nodiscard]] platform::PlatformStatus formatBlank();

    /// Runs the waiting format, if any.
    [[nodiscard]] platform::PlatformStatus formatRequested();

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
