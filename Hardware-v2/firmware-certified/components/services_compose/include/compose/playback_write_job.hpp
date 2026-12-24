// uses-cert: stamp-file GOLD 82B2-09EC-F402-C560
/// @file
/// Work of the loop that writes the playback state when it is due.
#pragma once

#include "core/periodic.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace compose {

/// Lets the memory write a change that has been quiet long enough. A failed
/// write stays in the status of the memory, for the health card.
// uses-cert: stamp GOLD F840-C9C7-1C07-E453
class PlaybackWriteJob final : public core::IPeriodic {
public:
    /// The memory must outlive the job.
    explicit PlaybackWriteJob(
        svc_shell::LockedPlaybackMemory& memory) noexcept;

    /// Writes what is due at this instant.
    void tick(core::Instant<core::ms> now) override;

private:
    svc_shell::LockedPlaybackMemory& memory_;
};

}  // namespace compose
