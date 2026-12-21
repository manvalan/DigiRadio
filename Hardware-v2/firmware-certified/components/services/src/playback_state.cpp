// uses-cert: stamp-file GOLD B2DC-64AC-CE0A-74A4
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD A4D4-2B41-047F-22A7
std::expected<PlaybackState, PlaybackError> PlaybackState::create(
    std::optional<TuneTarget> lastStation, int volumeDb, AudioSource source)
{
    const bool volumeFits =
        volumeDb >= kVolumeMinDb && volumeDb <= kVolumeMaxDb;
    if (!volumeFits || (lastStation && !checkTuneTarget(*lastStation))) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD F01E-E288-78DA-B41D
std::optional<TuneTarget> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD 567A-252F-A560-5C5E
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD 9B54-B2BB-7F26-FC6D
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 37FC-C97D-E8CB-17D8
PlaybackState::PlaybackState(std::optional<TuneTarget> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

// uses-cert: stamp GOLD F19A-B85A-6B54-3DDE
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolumeDb, AudioSource::Fm);
}

// uses-cert: stamp GOLD 691A-7A6F-A712-AEAD
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volumeDb_, kStartupVolumeMaxDb), source_);
}

}  // namespace svc
