// uses-cert: stamp-file GOLD 3BA6-88F8-F70C-5F93
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 52A5-B3DD-6B1D-1D13
std::expected<PlaybackState, PlaybackError> PlaybackState::create(
    std::optional<std::uint8_t> lastStation, int volumeDb, AudioSource source)
{
    if (volumeDb < kVolumeMinDb || volumeDb > kVolumeMaxDb) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD F621-E763-68FB-E37C
std::optional<std::uint8_t> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD D467-F135-4FA5-DF72
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD 3086-B2BB-8FFE-39F8
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 3B4D-4E15-1FE6-DDCC
PlaybackState::PlaybackState(std::optional<std::uint8_t> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

// uses-cert: stamp GOLD 6EF6-5E93-6632-9FD9
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolumeDb, AudioSource::Fm);
}

// uses-cert: stamp GOLD 46CB-676A-4282-DD47
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volumeDb_, kStartupVolumeMaxDb), source_);
}

}  // namespace svc
