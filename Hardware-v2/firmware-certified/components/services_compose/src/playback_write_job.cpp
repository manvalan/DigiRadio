// uses-cert: stamp-file GOLD C02B-C891-FD1D-A7D9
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

// uses-cert: stamp GOLD AC54-0DDD-6136-0B62
void PlaybackWriteJob::tick(core::Instant<core::ms> now)
{
    // The outcome is in memory_.status(); the memory retries by itself.
    static_cast<void>(memory_.tick(wrappedMillis(now)));
}

}  // namespace compose
