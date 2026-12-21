// uses-cert: stamp-file GOLD AC8D-63CF-FCCC-A12A
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 918A-6D6F-8017-0037
std::expected<PlaybackState, PlaybackError> PlaybackState::create(
    std::optional<std::uint8_t> lastStation, int volumeDb, AudioSource source)
{
    if (volumeDb < kVolumeMinDb || volumeDb > kVolumeMaxDb) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD D80D-E7E3-D035-5CDA
std::optional<std::uint8_t> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD 2506-2CFA-D9DD-2E35
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD DD9C-8D72-9622-1F92
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD D85D-AF96-DFB1-E655
PlaybackState::PlaybackState(std::optional<std::uint8_t> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

// uses-cert: stamp GOLD 4FBA-4BB5-DAB5-EF1D
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolumeDb, AudioSource::Fm);
}

}  // namespace svc
