// uses-cert: stamp-file GOLD 805F-8FD9-8EED-8D15
/// @file
/// The latest state, copied in and out under a lock, so that a reader never
/// waits for a mount or a format.
#pragma once

#include <mutex>

#include "storage/fs_state.hpp"

namespace storage {

/// One published FsSnapshot. Safe between tasks.
// uses-cert: stamp GOLD B2E7-54F0-DD7D-3467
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

    /// Marks that the volume failed; no later publish takes the mark away.
    // uses-cert: stamp GOLD 007E-C977-35D0-5F53
    void markIoFailed()
    {
        const std::lock_guard hold{lock_};
        io_ = VolumeIo::Failed;
    }

    /// A copy of the state.
    // uses-cert: stamp GOLD E65D-BE47-D8AD-1354
    [[nodiscard]] FsSnapshot read() const
    {
        const std::lock_guard hold{lock_};
        FsSnapshot now = value_;
        now.io = io_;
        return now;
    }

private:
    mutable std::mutex lock_;
    FsSnapshot value_;
    VolumeIo io_{VolumeIo::Sound};
};

}  // namespace storage
