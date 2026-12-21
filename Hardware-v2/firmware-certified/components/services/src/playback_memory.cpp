// uses-cert: stamp-file GOLD F862-1C97-FC96-003E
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

// uses-cert: stamp GOLD CA07-82A7-FE04-3C99
void PlaybackMemory::change(const PlaybackState& state, std::uint32_t nowMs)
{
    if (state == current_) {
        return;
    }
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
