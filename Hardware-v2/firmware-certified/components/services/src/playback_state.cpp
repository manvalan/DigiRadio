// uses-cert: stamp-file GOLD 7102-A369-0B35-58C7
/// @file
/// Checks and accessors of the playback state.

#include "svc/playback_state.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

#include "svc/playback_constants.hpp"

namespace svc {

namespace {

/// A state holds whole decibels, as its stored byte does, up to 0 dB.
// uses-cert: stamp GOLD C591-73F3-D0A1-DBC1
bool volumeFits(core::VolumeLevel volume)
{
    const auto whole = core::truncateTo<core::dB>(volume.value());
    return volume <= kPlaybackMaxVolume &&
           core::convertTo<core::ddB>(whole) == volume.value();
}

}  // namespace

// uses-cert: stamp GOLD 3AEE-E332-66D5-DDFA
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::create(
    std::optional<TuneTarget> lastStation, core::VolumeLevel volume,
    AudioSource source)
{
    const bool sourceKept = source <= AudioSource::Esp32;
    if (!volumeFits(volume) || !sourceKept ||
        (lastStation && !checkTuneTarget(*lastStation))) {
        return std::unexpected(PlaybackDecodeError::OutOfRange);
    }
    return PlaybackState(lastStation, volume, source);
}

// uses-cert: stamp GOLD B965-98C6-9D3A-7EC5
std::optional<TuneTarget> PlaybackState::lastStation() const noexcept
{
    return lastStation_;
}

// uses-cert: stamp GOLD 68BB-1171-3FAC-24AC
core::VolumeLevel PlaybackState::volume() const noexcept
{
    return volume_;
}

// uses-cert: stamp GOLD 76C8-D66F-A9DB-DD1D
AudioSource PlaybackState::source() const noexcept { return source_; }

// uses-cert: stamp GOLD 788A-FC86-2A7F-B1E4
PlaybackState::PlaybackState(std::optional<TuneTarget> lastStation,
                             core::VolumeLevel volume, AudioSource source)
    : lastStation_(lastStation), volume_(volume), source_(source)
{
}

// uses-cert: stamp GOLD 2398-A186-0368-1039
PlaybackState PlaybackState::defaults()
{
    return PlaybackState(std::nullopt, kDefaultVolume, AudioSource::Fm);
}

// uses-cert: stamp GOLD BBAA-AA75-0FEE-CCAB
PlaybackState PlaybackState::atStartupVolume() const
{
    return PlaybackState(lastStation_,
                         std::min(volume_, kStartupVolumeMax), source_);
}

// uses-cert: stamp GOLD 4257-0D2B-3BAD-D797
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withStation(
    const TuneTarget& target) const
{
    return create(target, volume_, source_);
}

// uses-cert: stamp GOLD A02E-817B-CF61-394B
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withVolume(
    core::VolumeLevel volume) const
{
    return create(lastStation_, volume, source_);
}

// uses-cert: stamp GOLD 5C2F-2EBC-D6B6-CDFC
std::expected<PlaybackState, PlaybackDecodeError> PlaybackState::withSource(
    AudioSource source) const
{
    return create(lastStation_, volume_, source);
}

}  // namespace svc
