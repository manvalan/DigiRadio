// uses-cert: stamp-file GOLD CCD5-E60B-F32C-02A7
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 69C0-2D27-5569-7C74
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::create(
    std::optional<TuneTarget> lastStation, int volumeDb, AudioSource source)
{
    const bool volumeFits =
        volumeDb >= kVolumeMinDb && volumeDb <= kVolumeMaxDb;
    if (!volumeFits || (lastStation && !checkTuneTarget(*lastStation))) {
        return std::unexpected(PlaybackDecodeError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD C307-723D-ACE6-B67F
std::optional<TuneTarget> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD 261D-F93D-33DB-E64A
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD 2275-4712-BBE4-0891
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 9622-35BF-E0A2-C780
PlaybackState::PlaybackState(std::optional<TuneTarget> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

// uses-cert: stamp GOLD 04F4-2269-306E-44EB
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolumeDb, AudioSource::Fm);
}

// uses-cert: stamp GOLD 28EE-96A1-3C46-59AB
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volumeDb_, kStartupVolumeMaxDb), source_);
}

}  // namespace svc
