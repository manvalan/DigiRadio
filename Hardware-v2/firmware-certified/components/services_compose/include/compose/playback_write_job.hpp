// uses-cert: stamp-file GOLD 6246-ACB0-BE29-33A9
/// @file
/// Work of the loop that writes the playback state when it is due.
#pragma once

#include "compose/wrapped_millis.hpp"
#include "core/periodic.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace compose {

/// Lets the memory write a change that has been quiet long enough. A failed
/// write stays in the status of the memory, for the health card.
// uses-cert: stamp GOLD 7ED7-38B4-FB8E-BE43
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
