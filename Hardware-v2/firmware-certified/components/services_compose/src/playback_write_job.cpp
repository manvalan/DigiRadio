// uses-cert: stamp-file GOLD C337-1847-67D9-55CE
/// @file
/// The delayed write of the playback state.

#include "compose/playback_write_job.hpp"

namespace compose {

// uses-cert: stamp GOLD E22C-8991-3E42-56CF
PlaybackWriteJob::PlaybackWriteJob(
    svc_shell::LockedPlaybackMemory& memory) noexcept
    : memory_(memory)
{
}

// uses-cert: stamp GOLD 59C4-8F26-7B1F-2B62
void PlaybackWriteJob::tick(core::Instant<core::ms> now)
{
    // The outcome is in memory_.status(); the memory retries by itself.
    static_cast<void>(memory_.tick(now));
}

}  // namespace compose
