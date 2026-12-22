// uses-cert: stamp-file GOLD 1C62-0A87-5DD1-D4D2
/// @file
/// The latest state, copied in and out under a lock, so that a reader never
/// waits for a mount or a format.
#pragma once

#include <mutex>

#include "storage/fs_state.hpp"

namespace storage {

/// One published FsSnapshot. Safe between tasks.
// uses-cert: stamp GOLD CFFE-99A4-CBA7-14C2
class SnapshotBox {
public:
    /// Replaces the state.
    // uses-cert: stamp GOLD BB89-24B9-4E28-413C
    void publish(const FsSnapshot& value)
    {
        const std::lock_guard hold{lock_};
        value_ = value;
    }

    /// A copy of the state.
    // uses-cert: stamp GOLD E799-7489-251F-8A33
    [[nodiscard]] FsSnapshot read() const
    {
        const std::lock_guard hold{lock_};
        return value_;
    }

private:
    mutable std::mutex lock_;
    FsSnapshot value_;
};

}  // namespace storage
