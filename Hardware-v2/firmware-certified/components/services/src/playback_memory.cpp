// uses-cert: stamp-file GOLD 6C7A-5B6F-CED9-69EC
/// @file
/// Delayed writing of the playback state.

#include "svc/playback_memory.hpp"

#include <cstdint>
#include <optional>

#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD FDD5-3A70-7E18-730D
PlaybackMemory::PlaybackMemory(IPlaybackSink& sink)
    : sink_(sink), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD 6B88-4D9E-6A30-93B6
void PlaybackMemory::change(const PlaybackState& state, std::uint32_t nowMs)
{
    current_ = state;
    unsavedSinceMs_ = nowMs;
}

// uses-cert: stamp GOLD BFAE-2B38-C1F0-2645
const PlaybackState& PlaybackMemory::current() const noexcept
{
    return current_;
}

}  // namespace svc
