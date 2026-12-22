// uses-cert: stamp-file GOLD 484C-0D8D-FED2-7329
/// @file
/// The latest state, copied in and out under a lock, so that a reader never
/// waits for a mount or a format.
#pragma once

#include <mutex>

#include "storage/fs_state.hpp"

namespace storage {

/// One published FsSnapshot. Safe between tasks.
// uses-cert: stamp GOLD E589-D676-1EC8-E495
class SnapshotBox {
public:
    /// Replaces the state.
    // uses-cert: stamp GOLD BB89-24B9-4E28-413C
    void publish(const FsSnapshot& value)
    {
        const std::lock_guard hold{lock_};
        value_ = value;
    }

    /// Marks that the volume failed; no later publish takes the mark away.
    // uses-cert: stamp GOLD 1610-37A1-3BB6-12BA
    void markIoFailed()
    {
        const std::lock_guard hold{lock_};
        io_ = VolumeIo::Failed;
    }

    /// A copy of the state.
    // uses-cert: stamp GOLD 524B-7A6A-DBA2-5CDB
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
