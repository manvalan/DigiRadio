// uses-cert: stamp-file GOLD 3776-C3B0-92EB-19BB
/// @file
/// What the radio was playing: last station, volume and source.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/audio_source.hpp"
#include "svc/station.hpp"

namespace svc {

/// Failures of the playback memory.
enum class PlaybackError {
    /// The stored bytes have a format version this code does not know.
    UnknownVersion,
    /// The stored bytes are damaged.
    Corrupt,
    /// A value is outside its limits.
    OutOfRange,
    /// The state could not be written.
    WriteFailed,
};

/// A playback state that is valid by construction.
// uses-cert: stamp GOLD 4D4E-5EF8-B8BB-D5DB
class PlaybackState {
public:
    /// Keeps the values when the volume is in range and the last station,
    /// if any, is a target a station could have.
    static std::expected<PlaybackState, PlaybackError> create(
        std::optional<TuneTarget> lastStation, int volumeDb,
        AudioSource source);

    /// No station, FM and the default volume.
    static PlaybackState defaults();

    /// The same state with the volume not above kStartupVolumeMaxDb.
    [[nodiscard]] PlaybackState atStartupVolume() const;

    /// True when every field is equal.
    friend bool operator==(const PlaybackState&,
                           const PlaybackState&) = default;

    /// What the last station tunes, if one was chosen.
    [[nodiscard]] std::optional<TuneTarget> lastStation() const noexcept;

    /// Volume in dB.
    [[nodiscard]] int volumeDb() const noexcept;

    /// Source of the sound.
    [[nodiscard]] AudioSource source() const noexcept;

private:
    PlaybackState(std::optional<TuneTarget> lastStation, int volumeDb,
                  AudioSource source);

    std::optional<TuneTarget> lastStation_;
    int volumeDb_;
    AudioSource source_;
};

}  // namespace svc
