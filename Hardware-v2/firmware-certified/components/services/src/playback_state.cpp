// uses-cert: stamp-file GOLD F031-3762-1E63-009C
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD A377-35B8-6E1E-C2EE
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

// uses-cert: stamp GOLD 4528-8873-8373-A02E
std::optional<TuneTarget> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD B8C9-89FD-AA06-74E5
core::VolumeLevel PlaybackState::volume() const noexcept
{
    return volume_;
}

// uses-cert: stamp GOLD F656-4333-2FE9-9F81
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 75D6-896C-FCE7-5C4C
PlaybackState::PlaybackState(std::optional<TuneTarget> lastStation,
                             core::VolumeLevel volume, AudioSource source)
    : lastStation_(lastStation), volume_(volume), source_(source)
{
}

// uses-cert: stamp GOLD 9517-0E40-B477-E003
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolume, AudioSource::Fm);
}

// uses-cert: stamp GOLD 922C-FA9D-70F0-D18B
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volume_, kStartupVolumeMax), source_);
}

// uses-cert: stamp GOLD 0C7C-B5DC-238A-DF9A
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withStation(
    const TuneTarget& target) const
{
    return create(target, volume_, source_);
}

// uses-cert: stamp GOLD 2F2B-3930-0205-927C
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withVolume(
    core::VolumeLevel volume) const
{
    return create(lastStation_, volume, source_);
}

// uses-cert: stamp GOLD 0B61-B4B9-B831-5DE3
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withSource(
    AudioSource source) const
{
    return create(lastStation_, volume_, source);
}

}  // namespace svc
