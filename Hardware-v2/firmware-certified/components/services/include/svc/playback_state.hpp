// uses-cert: stamp-file GOLD 47EF-1530-4022-B858
/// @file
/// What the radio was playing: last station, volume and source.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/unit_ranges.hpp"
#include "svc/audio_source.hpp"
#include "svc/station.hpp"

namespace svc {

/// Why a playback state, or its stored bytes, are refused.
enum class PlaybackDecodeError : std::uint8_t {
    /// The stored bytes have a format version this code does not know.
    UnknownVersion,
    /// The stored bytes are damaged.
    Corrupt,
    /// A value is outside its limits.
    OutOfRange,
};

/// A playback state that is valid by construction.
// uses-cert: stamp GOLD 50D2-C8C2-033D-2E06
class PlaybackState {
public:
    /// Keeps the values when the last station, if any, is a target a station
    /// could have and the source is one that is remembered. Every volume
    /// of core::VolumeLevel is kept.
    static std::expected<PlaybackState, PlaybackDecodeError> create(
        std::optional<TuneTarget> lastStation, core::VolumeLevel volume,
        AudioSource source);

    /// The same state on that station.
    [[nodiscard]] std::expected<PlaybackState, PlaybackDecodeError>
    withStation(const TuneTarget& target) const;

    /// The same state at that volume.
    [[nodiscard]] std::expected<PlaybackState, PlaybackDecodeError>
    withVolume(core::VolumeLevel volume) const;

    /// The same state on that source.
    [[nodiscard]] std::expected<PlaybackState, PlaybackDecodeError>
    withSource(AudioSource source) const;

    /// No station, FM and the default volume.
    static PlaybackState defaults();

    /// The same state with the volume not above kStartupVolumeMax.
    [[nodiscard]] PlaybackState atStartupVolume() const;

    /// True when every field is equal.
    [[nodiscard]] bool operator==(const PlaybackState&) const = default;

    /// What the last station tunes, if one was chosen.
    [[nodiscard]] std::optional<TuneTarget> lastStation() const noexcept;

    /// Volume of the sound.
    [[nodiscard]] core::VolumeLevel volume() const noexcept;

    /// Source of the sound.
    [[nodiscard]] AudioSource source() const noexcept;

private:
    PlaybackState(std::optional<TuneTarget> lastStation,
                  core::VolumeLevel volume, AudioSource source);

    std::optional<TuneTarget> lastStation_;
    core::VolumeLevel volume_;
    AudioSource source_;
};

}  // namespace svc
