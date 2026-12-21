// uses-cert: stamp-file GOLD AC8D-63CF-FCCC-A12A
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 3ACA-134F-5DF9-041E
std::expected<PlaybackState, PlaybackError> PlaybackState::create(
    std::optional<std::uint8_t> lastStation, int volumeDb, AudioSource source)
{
    if (volumeDb < kVolumeMinDb || volumeDb > kVolumeMaxDb) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD BD33-BBA4-0CD8-8EB9
std::optional<std::uint8_t> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD F172-359B-9D95-ACC2
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD 4CCA-0A85-F547-8041
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 106F-45E2-B185-FD9A
PlaybackState::PlaybackState(std::optional<std::uint8_t> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

// uses-cert: stamp GOLD BF1B-D6F1-6B79-8E63
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolumeDb, AudioSource::Fm);
}

}  // namespace svc
