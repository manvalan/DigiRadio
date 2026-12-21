// uses-cert: stamp-file GOLD E1B0-75AC-6E2D-74EB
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

// uses-cert: stamp GOLD CBE9-07F0-B79E-AC3E
PlaybackMemory::PlaybackMemory(IKeyValueStore& store)
    : store_(store), current_(PlaybackState::defaults())
{
}

// uses-cert: stamp GOLD 9B5C-4A46-C44D-AC14
std::expected<void, PlaybackLoadError> PlaybackMemory::load()
{
    current_ = PlaybackState::defaults();
    dirtySinceMs_.reset();
    const auto stored = store_.read(StoreKey::Playback);
    if (!stored) {
        return refuse(lossOf(stored.error()));
    }
    return adopt(*stored);
}

// uses-cert: stamp GOLD 1CD4-A5D3-4FC5-7497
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

// uses-cert: stamp GOLD 6A4B-CEDE-606B-7693
std::expected<void, PlaybackLoadError> PlaybackMemory::refuse(
    PlaybackLoadError error)
{
    status_.load = conditionOf(error);
    return std::unexpected(error);
}

// uses-cert: stamp GOLD 1630-ACFE-2700-46B4
std::expected<void, PlaybackError> PlaybackMemory::chooseStation(
    const TuneTarget& target, std::uint32_t nowMs)
{
    return take(current_.withStation(target), nowMs);
}

// uses-cert: stamp GOLD 1EC1-C505-B217-2744
std::expected<void, PlaybackError> PlaybackMemory::chooseVolume(
    int volumeDb, std::uint32_t nowMs)
{
    return take(current_.withVolume(volumeDb), nowMs);
}

// uses-cert: stamp GOLD 6453-A003-1848-DD3C
std::expected<void, PlaybackError> PlaybackMemory::chooseSource(
    AudioSource source, std::uint32_t nowMs)
{
    return take(current_.withSource(source), nowMs);
}

// uses-cert: stamp GOLD D9A4-9B3C-37FC-6F33
std::expected<void, PlaybackError> PlaybackMemory::take(
    const std::expected<PlaybackState, PlaybackDecodeError>& next,
    std::uint32_t nowMs)
{
    if (!next) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    if (*next != current_) {
        current_ = *next;
        dirtySinceMs_ = nowMs;
    }
    return {};
}

// uses-cert: stamp GOLD ED17-6EED-7AC9-9ACF
std::expected<void, StoreError> PlaybackMemory::tick(
    std::uint32_t nowMs)
{
    // Unsigned subtraction stays right when the counter wraps.
    if (!dirtySinceMs_ || nowMs - *dirtySinceMs_ < kPlaybackWriteDelayMs) {
        return {};
    }
    const auto written =
        store_.write(StoreKey::Playback, PlaybackCodec::encode(current_));
    if (!written) {
        dirtySinceMs_ = nowMs;
        status_.write = PlaybackWrite::Failed;
        return std::unexpected(written.error());
    }
    dirtySinceMs_.reset();
    status_.write = PlaybackWrite::Written;
    return {};
}

// uses-cert: stamp GOLD 8881-9C47-937A-BC6D
PlaybackState PlaybackMemory::current() const { return current_; }

// uses-cert: stamp GOLD 90EB-D4E9-DBEC-9792
PlaybackStatus PlaybackMemory::status() const { return status_; }

}  // namespace svc
