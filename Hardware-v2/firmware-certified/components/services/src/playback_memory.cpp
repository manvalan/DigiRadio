// uses-cert: stamp-file GOLD D59A-2E91-32F9-3C7C
/// @file
/// Loading and delayed writing of the playback state.

#include "svc/playback_memory.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

namespace {

/// Why a value the store could not give is lost.
// uses-cert: stamp GOLD A45E-2E8C-4902-9585
PlaybackLoadError lossOf(StoreError error)
{
    return error == StoreError::TooLarge ? PlaybackLoadError::Corrupt
                                         : PlaybackLoadError::ReadFailed;
}

/// Why bytes the codec refused are lost.
// uses-cert: stamp GOLD B81F-E84E-6323-6EB2
PlaybackLoadError lossOf(PlaybackDecodeError error)
{
    return error == PlaybackDecodeError::UnknownVersion
               ? PlaybackLoadError::UnknownVersion
               : PlaybackLoadError::Corrupt;
}

/// The condition reported for a loss.
// uses-cert: stamp GOLD 4A1F-692B-877C-240B
PlaybackLoad conditionOf(PlaybackLoadError error)
{
    switch (error) {
    case PlaybackLoadError::ReadFailed:
        return PlaybackLoad::ReadFailed;
    case PlaybackLoadError::UnknownVersion:
        return PlaybackLoad::UnknownVersion;
    case PlaybackLoadError::Corrupt:
        break;
    }
    return PlaybackLoad::Corrupt;
}

}  // namespace

// uses-cert: stamp GOLD 5FA3-9832-7088-341C
PlaybackMemory::PlaybackMemory(IKeyValueStore& store)
    : store_(store), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD 1D11-D28D-61A3-D72E
std::expected<void, PlaybackLoadError> PlaybackMemory::load()
{
    current_ = PlaybackState::defaults();
    dirtySinceMs_.reset();
    const auto stored = store_.read(kPlaybackKey);
    if (!stored) {
        return refuse(lossOf(stored.error()));
    }
    return adopt(*stored);
}

// uses-cert: stamp GOLD E351-5861-0627-44BF
std::expected<void, PlaybackLoadError> PlaybackMemory::adopt(
    const std::optional<std::vector<std::uint8_t>>& stored)
{
    if (!stored) {
        status_.load = PlaybackLoad::Empty;
        return {};
    }
    const auto state = PlaybackCodec::decode(*stored);
    if (!state) {
        return refuse(lossOf(state.error()));
    }
    current_ = state->atStartupVolume();
    status_.load = PlaybackLoad::Loaded;
    return {};
}

// uses-cert: stamp GOLD D973-E270-882B-3289
std::expected<void, PlaybackLoadError> PlaybackMemory::refuse(
    PlaybackLoadError error)
{
    status_.load = conditionOf(error);
    return std::unexpected(error);
}

// uses-cert: stamp GOLD E149-B4F2-37ED-4823
void PlaybackMemory::change(const PlaybackState& state, std::uint32_t nowMs)
{
    if (state == current_) {
        return;
    }
    current_ = state;
    dirtySinceMs_ = nowMs;
}

// uses-cert: stamp GOLD 09F7-1B34-EA86-E27B
std::expected<void, StoreError> PlaybackMemory::tick(
    std::uint32_t nowMs)
{
    // Unsigned subtraction stays right when the counter wraps.
    if (!dirtySinceMs_ || nowMs - *dirtySinceMs_ < kPlaybackWriteDelayMs) {
        return {};
    }
    const auto written =
        store_.write(kPlaybackKey, PlaybackCodec::encode(current_));
    if (!written) {
        dirtySinceMs_ = nowMs;
        status_.write = PlaybackWrite::Failed;
        return std::unexpected(written.error());
    }
    dirtySinceMs_.reset();
    status_.write = PlaybackWrite::Written;
    return {};
}

// uses-cert: stamp GOLD 08CF-6D14-F2CD-20B3
const PlaybackState& PlaybackMemory::current() const noexcept
{
    return current_;
}

// uses-cert: stamp GOLD 087E-3062-4E41-5D75
PlaybackStatus PlaybackMemory::status() const noexcept { return status_; }

}  // namespace svc
