// uses-cert: stamp-file GOLD 79FD-E745-E17B-A7EB
/// @file
/// Delayed writing of the playback state.

#include "svc/playback_memory.hpp"

#include <cstdint>
#include <optional>
#include <vector>

#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

namespace {

/// The state held by the stored bytes, or the defaults.
// uses-cert: stamp GOLD 0C66-92EE-86AA-6158
PlaybackState stateFrom(const std::optional<std::vector<std::uint8_t>>& stored)
{
    if (!stored) {
        return PlaybackState::defaults();
    }
    return PlaybackCodec::decode(*stored).value_or(PlaybackState::defaults());
}

}  // namespace

// uses-cert: stamp GOLD DC0E-3783-5A76-1362
PlaybackMemory::PlaybackMemory(IPlaybackSink& sink)
    : sink_(sink), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD 53D0-0BA6-1ECE-3826
void PlaybackMemory::restore(
    const std::optional<std::vector<std::uint8_t>>& stored)
{
    current_ = stateFrom(stored).atStartupVolume();
    unsavedSinceMs_.reset();
}

// uses-cert: stamp GOLD 521A-1295-CEFF-F700
void PlaybackMemory::change(const PlaybackState& state, std::uint32_t nowMs)
{
    if (state == current_) {
        return;
    }
    current_ = state;
    unsavedSinceMs_ = nowMs;
}

// uses-cert: stamp GOLD ADB6-521F-0B0C-E7DC
void PlaybackMemory::tick(std::uint32_t nowMs)
{
    // Unsigned subtraction stays right when the counter wraps.
    if (!unsavedSinceMs_ ||
        nowMs - *unsavedSinceMs_ < kPlaybackWriteDelayMs) {
        return;
    }
    if (!sink_.write(PlaybackCodec::encode(current_))) {
        unsavedSinceMs_ = nowMs;
        return;
    }
    unsavedSinceMs_.reset();
}

// uses-cert: stamp GOLD A792-502B-5C8F-E1EC
const PlaybackState& PlaybackMemory::current() const noexcept
{
    return current_;
}

}  // namespace svc
