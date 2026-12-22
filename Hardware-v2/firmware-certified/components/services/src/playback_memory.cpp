// uses-cert: stamp-file GOLD B110-4BD7-23B3-AF35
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

// uses-cert: stamp GOLD 5322-5229-8E8C-0EEC
PlaybackMemory::PlaybackMemory(IKeyValueStore& store)
    : store_(store), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD E043-853E-2D38-F204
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

// uses-cert: stamp GOLD 387D-842E-8CBF-7A03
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

// uses-cert: stamp GOLD A5B8-6CD3-D445-7F13
std::expected<void, PlaybackLoadError> PlaybackMemory::refuse(
    PlaybackLoadError error)
{
    status_.load = conditionOf(error);
    return std::unexpected(error);
}

// uses-cert: stamp GOLD BE93-76F5-02D9-C000
std::expected<void, PlaybackError> PlaybackMemory::chooseStation(
    const TuneTarget& target, core::Instant<core::ms> now)
{
    return take(current_.withStation(target), now);
}

// uses-cert: stamp GOLD 4CE0-4D22-A9BA-3F88
std::expected<void, PlaybackError> PlaybackMemory::chooseVolume(
    core::VolumeLevel volume, core::Instant<core::ms> now)
{
    return take(current_.withVolume(volume), now);
}

// uses-cert: stamp GOLD BF4A-8493-1542-72A5
std::expected<void, PlaybackError> PlaybackMemory::chooseSource(
    AudioSource source, core::Instant<core::ms> now)
{
    return take(current_.withSource(source), now);
}

// uses-cert: stamp GOLD 6A57-686C-878E-9B9F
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

// uses-cert: stamp GOLD C562-5775-7FF8-96B4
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

// uses-cert: stamp GOLD AD01-25A2-D323-9EAD
PlaybackState PlaybackMemory::current() const { return current_; }

// uses-cert: stamp GOLD ED9E-73DA-12D6-5EEA
PlaybackStatus PlaybackMemory::status() const { return status_; }

}  // namespace svc
