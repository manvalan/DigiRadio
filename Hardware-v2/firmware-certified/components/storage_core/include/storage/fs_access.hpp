// uses-cert: stamp-file GOLD 2232-40D9-E072-CB96
/// @file
/// The lock of the files and the published state of the volume, shared by
/// the service and the file ports so that a format never meets a file call.
#pragma once

#include <expected>
#include <mutex>

#include "storage/file_types.hpp"
#include "storage/fs_state.hpp"
#include "storage/snapshot_box.hpp"

namespace storage {

/// One lock for every call that reaches the volume, and the state that
/// tells whether the volume may be reached. Safe between tasks.
// uses-cert: stamp GOLD 24C1-922A-849E-8444
class FsAccess {
public:
    /// Holds the lock of the volume until the result goes.
    // uses-cert: stamp GOLD 37E3-5175-4A21-07B6
    [[nodiscard]] std::unique_lock<std::mutex> hold() const
    {
        return std::unique_lock{lock_};
    }

    /// The published state. It has a lock of its own.
    // uses-cert: stamp GOLD C93A-04CD-0D4D-D7B5
    [[nodiscard]] SnapshotBox& box() const noexcept { return box_; }

    /// Whether a format runs, so the files are out of reach.
    // uses-cert: stamp GOLD C813-7E6B-05A6-A51E
    [[nodiscard]] bool formatting() const
    {
        return box_.read().state == FsState::Formatting;
    }

    /// Whether a volume is mounted and no format runs.
    // uses-cert: stamp GOLD AF2F-1182-01B4-9207
    [[nodiscard]] bool mounted() const
    {
        return box_.read().state == FsState::Mounted;
    }

    /// The result of a file call, with the volume marked when it failed
    /// on the volume.
    template <typename Value>
    // uses-cert: stamp GOLD 79E3-3C33-7532-3C4F
    [[nodiscard]] std::expected<Value, FsFileError> noted(
        const std::expected<Value, FsFileError>& done) const
    {
        if (!done && done.error() == FsFileError::Io) {
            box_.markIoFailed();
        }
        return done;
    }

private:
    mutable std::mutex lock_;
    mutable SnapshotBox box_;
};

}  // namespace storage
