// uses-cert: stamp-file GOLD F9B5-7A56-334F-8C07
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD D95A-3676-F595-1B81
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::create(
    std::optional<TuneTarget> lastStation, core::VolumeLevel volume,
    AudioSource source)
{
    const bool sourceKept = source <= AudioSource::Esp32;
    if (!sourceKept || (lastStation && !checkTuneTarget(*lastStation))) {
        return std::unexpected(PlaybackDecodeError::OutOfRange);
    }
    return PlaybackState(lastStation, volume, source);
}

// uses-cert: stamp GOLD 22FD-FF3F-C8FA-3A67
std::optional<TuneTarget> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD C87B-97FB-D150-F008
core::VolumeLevel PlaybackState::volume() const noexcept
{
    return volume_;
}

// uses-cert: stamp GOLD 68F3-CEF0-B5AE-1E30
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 025B-5CAF-949B-3D17
PlaybackState::PlaybackState(std::optional<TuneTarget> lastStation,
                             core::VolumeLevel volume, AudioSource source)
    : lastStation_(lastStation), volume_(volume), source_(source)
{
}

// uses-cert: stamp GOLD 06C9-525D-360F-0640
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolume, AudioSource::Fm);
}

// uses-cert: stamp GOLD 594A-D596-04F5-768C
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volume_, kStartupVolumeMax), source_);
}

// uses-cert: stamp GOLD 6E42-88DC-11C6-0772
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withStation(
    const TuneTarget& target) const
{
    return create(target, volume_, source_);
}

// uses-cert: stamp GOLD 0746-CD04-CB5C-96D7
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withVolume(
    core::VolumeLevel volume) const
{
    return create(lastStation_, volume, source_);
}

// uses-cert: stamp GOLD 7F0F-C811-313C-B9FD
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withSource(
    AudioSource source) const
{
    return create(lastStation_, volume_, source);
}

}  // namespace svc
