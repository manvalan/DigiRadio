// uses-cert: stamp-file GOLD 04E9-3B96-3F0E-A698
/// @file
/// The latest state, copied in and out under a lock, so that a reader never
/// waits for a mount or a format.
#pragma once

#include <mutex>

#include "storage/fs_state.hpp"

namespace storage {

/// One published FsSnapshot. Safe between tasks.
// uses-cert: stamp GOLD 7F2F-4EBB-9187-37E9
class SnapshotBox {
public:
    /// Replaces the state.
    // uses-cert: stamp GOLD 2528-98D9-A6C0-32B1
    void publish(const FsSnapshot& value)
    {
        const std::lock_guard hold{lock_};
        value_ = value;
    }

    /// Notes when the fs task began the format that runs.
    // uses-cert: stamp GOLD 0428-B2BF-03A3-74FA
    void noteFormatStart(core::Instant<core::ms> at)
    {
        const std::lock_guard hold{lock_};
        value_.format = FormatReport{.startedAt = at, .progress = {}};
    }

    /// Notes how far the format that runs has gone.
    // uses-cert: stamp GOLD 2B9A-38E5-12FA-F235
    void noteProgress(const FormatProgress& progress)
    {
        const std::lock_guard hold{lock_};
        value_.format.progress = progress;
    }

    /// Notes why a format failed; it stays until the next boot.
    // uses-cert: stamp GOLD 2B0C-1A02-48DD-C948
    void noteFormatError(platform::PlatformError error)
    {
        const std::lock_guard hold{lock_};
        formatError_ = error;
    }

    /// Marks that the fs task did not start; no later publish takes the
    /// mark away.
    // uses-cert: stamp GOLD EA4D-EAA3-A25E-4BE1
    void markTaskFailed()
    {
        const std::lock_guard hold{lock_};
        taskFailed_ = true;
    }

    /// Marks that the volume failed; no later publish takes the mark away.
    // uses-cert: stamp GOLD 007E-C977-35D0-5F53
    void markIoFailed()
    {
        const std::lock_guard hold{lock_};
        io_ = VolumeIo::Failed;
    }

    /// A copy of the state.
    // uses-cert: stamp GOLD 7D27-FB3E-0B9A-B492
    [[nodiscard]] FsSnapshot read() const
    {
        const std::lock_guard hold{lock_};
        FsSnapshot now = value_;
        now.io = io_;
        now.formatError = formatError_;
        if (taskFailed_) {
            now.state = FsState::TaskFailed;
        }
        return now;
    }

private:
    mutable std::mutex lock_;
    FsSnapshot value_;
    VolumeIo io_{VolumeIo::Sound};
    std::optional<platform::PlatformError> formatError_;
    bool taskFailed_{false};
};

}  // namespace storage
