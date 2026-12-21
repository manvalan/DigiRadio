// uses-cert: stamp-file GOLD BB1C-A194-5C37-BEA8
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 62CB-ECFE-5741-324E
std::expected<PlaybackState, PlaybackError> PlaybackState::create(
    std::optional<std::uint8_t> lastStation, int volumeDb, AudioSource source)
{
    if (volumeDb < kVolumeMinDb || volumeDb > kVolumeMaxDb) {
        return std::unexpected(PlaybackError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD BE54-90A8-3BF2-F8B5
std::optional<std::uint8_t> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD C851-0424-4017-05D6
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD C6E9-9BC0-025F-EBD3
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD FD95-0CE8-432A-61C4
PlaybackState::PlaybackState(std::optional<std::uint8_t> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

}  // namespace svc
