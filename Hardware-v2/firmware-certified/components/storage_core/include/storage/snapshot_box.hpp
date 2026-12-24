// uses-cert: stamp-file GOLD CD14-A680-7E1D-9A98
/// @file
/// The latest state, copied in and out under a lock, so that a reader never
/// waits for a mount or a format.
#pragma once

#include <mutex>

#include "storage/fs_state.hpp"

namespace storage {

/// One published FsSnapshot. Safe between tasks.
// uses-cert: stamp GOLD 658E-A74C-2D41-D5EE
class SnapshotBox {
public:
    /// Replaces the state.
    // uses-cert: stamp GOLD 2528-98D9-A6C0-32B1
    void publish(const FsSnapshot& value)
    {
        const std::lock_guard hold{lock_};
        value_ = value;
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
