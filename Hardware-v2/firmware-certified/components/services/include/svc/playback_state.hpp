// uses-cert: stamp-file GOLD 2478-B2FE-20A5-3355
/// @file
/// What the radio was playing: last station, volume and source.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/audio_source.hpp"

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
// uses-cert: stamp GOLD F9B5-EA34-0EA7-1922
class PlaybackState {
public:
    /// Checks the volume and keeps the values when it is in range.
    static std::expected<PlaybackState, PlaybackError> create(
        std::optional<std::uint8_t> lastStation, int volumeDb,
        AudioSource source);

    /// No station, FM and the default volume.
    static PlaybackState defaults();

    /// The same state with the volume not above kStartupVolumeMaxDb.
    [[nodiscard]] PlaybackState atStartupVolume() const;

    /// True when every field is equal.
    friend bool operator==(const PlaybackState&,
                           const PlaybackState&) = default;

    /// Index of the last station, if one was chosen.
    [[nodiscard]] std::optional<std::uint8_t> lastStation() const noexcept;

    /// Volume in dB.
    [[nodiscard]] int volumeDb() const noexcept;

    /// Source of the sound.
    [[nodiscard]] AudioSource source() const noexcept;

private:
    PlaybackState(std::optional<std::uint8_t> lastStation, int volumeDb,
                  AudioSource source);

    std::optional<std::uint8_t> lastStation_;
    int volumeDb_;
    AudioSource source_;
};

}  // namespace svc
