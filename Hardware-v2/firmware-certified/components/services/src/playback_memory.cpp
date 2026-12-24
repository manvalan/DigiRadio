// uses-cert: stamp-file GOLD 9E3E-3D3C-674F-47AD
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
// uses-cert: stamp GOLD 4909-4CCF-54D1-A081
PlaybackLoadError lossOf(StoreError error)
{
    return error == StoreError::TooLarge ? PlaybackLoadError::Corrupt
                                         : PlaybackLoadError::ReadFailed;
}

/// Why bytes the codec refused are lost.
// uses-cert: stamp GOLD 511E-DF99-A384-4828
PlaybackLoadError lossOf(PlaybackDecodeError error)
{
    return error == PlaybackDecodeError::UnknownVersion
               ? PlaybackLoadError::UnknownVersion
               : PlaybackLoadError::Corrupt;
}

/// The condition reported for a loss.
// uses-cert: stamp GOLD ECFE-065C-D632-D1AD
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

// uses-cert: stamp GOLD 1267-0050-9B04-7FB2
PlaybackMemory::PlaybackMemory(IKeyValueStore& store)
    : store_(store), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD 5568-A8DE-5034-31CF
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

// uses-cert: stamp GOLD C8B0-0E2F-8034-93FD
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

// uses-cert: stamp GOLD D97C-86B8-8F92-A0D2
std::expected<void, PlaybackLoadError> PlaybackMemory::refuse(
    PlaybackLoadError error)
{
    status_.load = conditionOf(error);
    return std::unexpected(error);
}

// uses-cert: stamp GOLD 9CCC-89DE-1C94-2BCF
std::expected<void, PlaybackError> PlaybackMemory::chooseStation(
    const TuneTarget& target, core::Instant<core::ms> now)
{
    return take(current_.withStation(target), now);
}

// uses-cert: stamp GOLD EF4E-D460-A346-31A4
std::expected<void, PlaybackError> PlaybackMemory::chooseVolume(
    core::VolumeLevel volume, core::Instant<core::ms> now)
{
    return take(current_.withVolume(volume), now);
}

// uses-cert: stamp GOLD A193-BD51-4FD5-E61C
std::expected<void, PlaybackError> PlaybackMemory::chooseSource(
    AudioSource source, core::Instant<core::ms> now)
{
    return take(current_.withSource(source), now);
}

// uses-cert: stamp GOLD 3106-E288-EF1A-F593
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

// uses-cert: stamp GOLD 5779-DBE1-E7D5-7A21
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

// uses-cert: stamp GOLD E86C-BBAE-6007-ACF3
PlaybackState PlaybackMemory::current() const { return current_; }

// uses-cert: stamp GOLD 95C0-270A-912A-22B1
PlaybackStatus PlaybackMemory::status() const { return status_; }

}  // namespace svc
