// uses-cert: stamp-file GOLD A9AC-8569-2EE0-3A97
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD B2D9-E422-8C2A-BA79
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::create(
    std::optional<TuneTarget> lastStation, int volumeDb, AudioSource source)
{
    const bool volumeFits =
        volumeDb >= kVolumeMinDb && volumeDb <= kVolumeMaxDb;
    const bool sourceKept = source <= AudioSource::Esp32;
    if (!volumeFits || !sourceKept ||
        (lastStation && !checkTuneTarget(*lastStation))) {
        return std::unexpected(PlaybackDecodeError::OutOfRange);
    }
    return PlaybackState(lastStation, volumeDb, source);
}

// uses-cert: stamp GOLD 2823-44FE-10DE-393B
std::optional<TuneTarget> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD 9920-2F2F-91DE-49C9
int PlaybackState::volumeDb() const noexcept { return volumeDb_; }

// uses-cert: stamp GOLD C958-8430-961B-F706
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 735F-A54D-C19B-706D
PlaybackState::PlaybackState(std::optional<TuneTarget> lastStation,
                             int volumeDb, AudioSource source)
    : lastStation_(lastStation), volumeDb_(volumeDb), source_(source)
{
}

// uses-cert: stamp GOLD 1B0F-CF11-31F5-4E5D
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolumeDb, AudioSource::Fm);
}

// uses-cert: stamp GOLD 3D96-2EF8-244B-26D9
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volumeDb_, kStartupVolumeMaxDb), source_);
}

// uses-cert: stamp GOLD 6BDF-CC3A-78B4-6A44
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withStation(
    const TuneTarget& target) const
{
    return create(target, volumeDb_, source_);
}

// uses-cert: stamp GOLD CA7D-EBC4-C69E-A765
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withVolume(
    int volumeDb) const
{
    return create(lastStation_, volumeDb, source_);
}

// uses-cert: stamp GOLD F2F2-E544-2070-F5F1
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withSource(
    AudioSource source) const
{
    return create(lastStation_, volumeDb_, source);
}

}  // namespace svc
