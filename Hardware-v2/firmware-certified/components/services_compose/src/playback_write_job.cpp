// uses-cert: stamp-file GOLD 3B0D-7A4A-3624-54C5
/// @file
/// The delayed write of the playback state.

#include "compose/playback_write_job.hpp"

namespace compose {

// uses-cert: stamp GOLD F40D-63D8-FDD3-293B
PlaybackWriteJob::PlaybackWriteJob(
    svc_shell::LockedPlaybackMemory& memory) noexcept
    : memory_(memory)
{
}

// uses-cert: stamp GOLD 3445-38E8-53E5-C956
void PlaybackWriteJob::tick(core::Instant<core::ms> now)
{
    // The outcome is in memory_.status(); the memory retries by itself.
    static_cast<void>(memory_.tick(now));
}

}  // namespace compose
