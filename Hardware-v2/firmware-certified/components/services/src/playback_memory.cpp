// uses-cert: stamp-file GOLD D280-95E4-9C64-50F8
/// @file
/// Delayed writing of the playback state.

#include "svc/playback_memory.hpp"

#include <cstdint>
#include <optional>

#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD D17D-DE3B-1B67-8BCB
PlaybackMemory::PlaybackMemory(IPlaybackSink& sink)
    : sink_(sink), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD E2AA-A3E9-F67B-EFB2
void PlaybackMemory::change(const PlaybackState& state, std::uint32_t nowMs)
{
    current_ = state;
    unsavedSinceMs_ = nowMs;
}

// uses-cert: stamp GOLD B9C4-A647-B5A9-406B
void PlaybackMemory::tick(std::uint32_t nowMs)
{
    // Unsigned subtraction stays right when the counter wraps.
    if (!unsavedSinceMs_ ||
        nowMs - *unsavedSinceMs_ < kPlaybackWriteDelayMs) {
        return;
    }
    if (sink_.write(PlaybackCodec::encode(current_))) {
        unsavedSinceMs_.reset();
    }
}

// uses-cert: stamp GOLD F981-A7B1-6517-DED4
const PlaybackState& PlaybackMemory::current() const noexcept
{
    return current_;
}

}  // namespace svc
