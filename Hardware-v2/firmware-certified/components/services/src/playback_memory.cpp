// uses-cert: stamp-file GOLD 23AC-10B1-A702-273A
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

// uses-cert: stamp GOLD CA95-A0C8-C59A-BA94
PlaybackMemory::PlaybackMemory(IKeyValueStore& store)
    : store_(store), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD 6F7F-1D34-4AB4-4F5C
std::expected<void, PlaybackLoadError> PlaybackMemory::load()
{
    current_ = PlaybackState::defaults();
    dirtySince_.reset();
    const auto stored = store_.read(StoreKey::Playback);
    if (!stored) {
        return refuse(lossOf(stored.error()));
    }
    return adopt(*stored);
}

// uses-cert: stamp GOLD 3404-3B2A-B34A-8BF4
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
    current_ = *state;
    status_.load = PlaybackLoad::Loaded;
    return {};
}

// uses-cert: stamp GOLD 0763-6CD7-5B49-B91F
std::expected<void, PlaybackLoadError> PlaybackMemory::refuse(
    PlaybackLoadError error)
{
    status_.load = conditionOf(error);
    return std::unexpected(error);
}

// uses-cert: stamp GOLD 1E35-69CA-F657-47DC
std::expected<void, PlaybackError> PlaybackMemory::chooseStation(
    const TuneTarget& target, core::Instant<core::ms> now)
{
    return take(current_.withStation(target), now);
}

// uses-cert: stamp GOLD 1775-9615-6050-F7A5
std::expected<void, PlaybackError> PlaybackMemory::chooseVolume(
    core::VolumeLevel volume, core::Instant<core::ms> now)
{
    return take(current_.withVolume(volume), now);
}

// uses-cert: stamp GOLD 8E68-198C-79CB-9A58
std::expected<void, PlaybackError> PlaybackMemory::chooseSource(
    AudioSource source, core::Instant<core::ms> now)
{
    return take(current_.withSource(source), now);
}

// uses-cert: stamp GOLD B40B-967B-1B35-F56F
std::expected<void, PlaybackError> PlaybackMemory::take(
    const std::expected<PlaybackState, PlaybackDecodeError>& next,
    core::Instant<core::ms> now)
{
    if (!next) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    if (*next != current_) {
        current_ = *next;
        dirtySince_ = now;
    }
    return {};
}

// uses-cert: stamp GOLD C607-1B44-C742-4811
std::expected<void, StoreError> PlaybackMemory::tick(
    core::Instant<core::ms> now)
{
    if (!dirtySince_ || now - *dirtySince_ < kPlaybackWriteDelay) {
        return {};
    }
    const auto written =
        store_.write(StoreKey::Playback, PlaybackCodec::encode(current_));
    if (!written) {
        dirtySince_ = now;
        status_.write = PlaybackWrite::Failed;
        return std::unexpected(written.error());
    }
    dirtySince_.reset();
    status_.write = PlaybackWrite::Written;
    return {};
}

// uses-cert: stamp GOLD D5D1-63B8-D2BC-18B7
PlaybackState PlaybackMemory::current() const { return current_; }

// uses-cert: stamp GOLD FB98-D7DA-4E20-2C28
PlaybackStatus PlaybackMemory::status() const { return status_; }

}  // namespace svc
