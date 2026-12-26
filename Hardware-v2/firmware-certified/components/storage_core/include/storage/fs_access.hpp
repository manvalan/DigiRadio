// uses-cert: stamp-file GOLD 7CF0-EDD4-A876-4EA7
/// @file
/// The lock of the files and the published state of the volume, shared by
/// the service and the file ports so that a format never meets a file call.
#pragma once

#include <expected>
#include <mutex>

#include "storage/file_types.hpp"
#include "storage/format_progress.hpp"
#include "storage/fs_state.hpp"
#include "storage/snapshot_box.hpp"

namespace storage {

/// One lock for every call that reaches the volume, and the state that
/// tells whether the volume may be reached. Safe between tasks.
// uses-cert: stamp GOLD 66FE-95DA-A0B0-F878
class FsAccess final : public IFormatProgressSink {
public:
    /// Holds the lock of the volume until the result goes.
    // uses-cert: stamp GOLD 2697-40F0-285F-F524
    [[nodiscard]] std::unique_lock<std::mutex> hold() const
    {
        return std::unique_lock{lock_};
    }

    /// The published state. It has a lock of its own.
    // uses-cert: stamp GOLD F33C-A7D5-E0BB-ED30
    [[nodiscard]] SnapshotBox& box() const noexcept { return box_; }

    /// Whether a format runs, so the files are out of reach.
    // uses-cert: stamp GOLD 550C-E7B0-E150-C77A
    [[nodiscard]] bool formatting() const
    {
        return box_.read().state == FsState::Formatting;
    }

    /// Whether a volume is mounted and no format runs.
    // uses-cert: stamp GOLD ADF6-B391-E7B3-358F
    [[nodiscard]] bool mounted() const
    {
        return box_.read().state == FsState::Mounted;
    }

    /// The result of a file call, with the volume marked when it failed
    /// on the volume.
    template <typename Value>
    // uses-cert: stamp GOLD 8095-E768-9E35-14E8
    [[nodiscard]] std::expected<Value, FsFileError> noted(
        const std::expected<Value, FsFileError>& done) const
    {
        if (!done && done.error() == FsFileError::Io) {
            box_.markIoFailed();
        }
        return done;
    }

    /// Publishes how far the format that runs has gone.
    // uses-cert: stamp GOLD 2202-6312-6BB0-99BF
    void reached(const FormatProgress& progress) override
    {
        box_.noteProgress(progress);
    }

private:
    mutable std::mutex lock_;
    mutable SnapshotBox box_;
};

}  // namespace storage
